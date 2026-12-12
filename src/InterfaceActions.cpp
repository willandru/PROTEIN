#include "Interface.h"

#include <GLFW/glfw3.h>

// ============================================================
// TOOL CLASSIFICATION
// ============================================================

bool Interface::isAtomTool(Tool tool) noexcept
{
    return tool == Tool::AddAtom ||
           tool == Tool::EditAtom;
}

// ============================================================
// SCENE SELECTION
// ============================================================

void Interface::synchronizeSelection(bool openEditor)
{
    const auto* instance =
        mainPanel.getScene().getSelectedAtom();

    synchronizeVisualizationSpecies();

    if (instance)
    {
        if (openEditor)
        {
            clearFocus();

            tools.selectEditAtom();

            atomSettings.beginEdit(*instance);

            sidePanel.expand();
        }
        else if (
            tools.selected == Tool::EditAtom &&
            atomSettings.getEditingId() !=
                instance->instance_id
        )
        {
            atomSettings.beginEdit(*instance);
        }
    }
    else
    {
        if (tools.selected == Tool::EditAtom)
        {
            atomSettings.beginAdd();

            tools.clearTool();
        }
    }

    int width = 0;
    int height = 0;

    glfwGetFramebufferSize(
        window,
        &width,
        &height
    );

    if (!isValidFramebuffer(width, height))
        return;

    bottomPanel.revealSelected(
        calculateLayout(width, height).bottom,
        mainPanel.getScene()
    );
}

// ============================================================
// DELETE SELECTED ATOM
// ============================================================

void Interface::deleteSelected()
{
    auto& scene = mainPanel.getScene();

    const std::uint64_t id =
        scene.getSelectedId();

    if (id == 0)
        return;

    resetMouseInteraction();

    clearFocus();

    scene.removeAtom(id);

    synchronizeSelection();
}

// ============================================================
// CONTROL ACTIVATION
// ============================================================

void Interface::activateControl(Control control)
{
    if (control == Control::None)
        return;

    // ========================================================
    // DYNAMIC VISUALIZATION CONTROLS
    // ========================================================

    if (
        VisualizationSettings::isVisualizationControl(
            control
        )
    )
    {
        if (
            tools.selected != Tool::Visualization ||
            sidePanel.isCollapsed()
        )
        {
            return;
        }

        clearFocus();

        if (visualizationSettings.activate(control))
        {
            mainPanel.setAtomicRenderSettings(
                visualizationSettings.getSettings()
            );

            visualizationSettings.load(
                mainPanel.getAtomicRenderSettings()
            );
        }

        return;
    }

    // ========================================================
    // ATOM MOVEMENT
    // ========================================================

    if (AtomSettings::isMovementControl(control))
    {
        moveAtomPosition(control);

        return;
    }

    // ========================================================
    // ATOM MOVEMENT STEP
    // ========================================================

    if (AtomSettings::isStepControl(control))
    {
        if (isAtomTool(tools.selected))
        {
            gridSettings.clearFocus();

            atomSettings.activate(control);
        }

        return;
    }

    // ========================================================
    // STATIC CONTROLS
    // ========================================================

    switch (control)
    {
        // ====================================================
        // PANELS
        // ====================================================

        case Control::TopToggle:

            topPanel.toggle();

            break;

        case Control::BottomToggle:

            bottomPanel.toggle();

            synchronizeSelection();

            break;

        case Control::SideToggle:

            sidePanel.toggle();

            clearFocus();

            break;

        // ====================================================
        // TOOL GROUPS
        // ====================================================

        case Control::SpaceTool:

            clearFocus();

            tools.toggleSpace();

            break;

        case Control::AtomsTool:

            clearFocus();

            tools.toggleAtoms();

            break;

        // ====================================================
        // GRID TOOL
        // ====================================================

        case Control::GridTool:

            clearFocus();

            tools.selectGrid();

            sidePanel.expand();

            gridSettings.load(
                mainPanel.getGridDimensions()
            );

            gridSettings.loadVisibility(
                mainPanel.getGridVisibility()
            );

            break;

        // ====================================================
        // GRID DIMENSIONS
        // ====================================================

        case Control::GridX:
        case Control::GridY:
        case Control::GridZ:

        case Control::GridXDecrease:
        case Control::GridXIncrease:

        case Control::GridYDecrease:
        case Control::GridYIncrease:

        case Control::GridZDecrease:
        case Control::GridZIncrease:

        case Control::GridPreset10:
        case Control::GridPreset20:
        case Control::GridPreset50:
        case Control::GridPreset100:

            atomSettings.clearFocus();

            gridSettings.activate(control);

            break;

        // ====================================================
        // GRID VISIBILITY
        // ====================================================

        case Control::GridShowAxes:
        case Control::GridShowCenter:
        case Control::GridShowGrid:
        case Control::GridShowPoints:
        case Control::GridReset:

            atomSettings.clearFocus();

            gridSettings.activate(control);

            mainPanel.setGridVisibility(
                gridSettings.getVisibility()
            );

            break;

        case Control::GridApply:

            applyGridSettings();

            break;

        // ====================================================
        // ADD ATOM TOOL
        // ====================================================

        case Control::AddAtomTool:

            clearFocus();

            mainPanel.getScene().clearSelection();

            tools.selectAddAtom();

            atomSettings.beginAdd();

            sidePanel.expand();

            synchronizeSelection();

            break;

        // ====================================================
        // VISUALIZATION TOOL
        // ====================================================

        case Control::VisualizationTool:

            clearFocus();

            tools.selectVisualization();

            visualizationSettings.load(
                mainPanel.getAtomicRenderSettings()
            );

            synchronizeVisualizationSpecies();

            visualizationSettings.resetScroll();

            sidePanel.expand();

            break;

        // ====================================================
        // SCENE MANAGEMENT
        // ====================================================

        case Control::SceneDelete:

            deleteSelected();

            break;

        case Control::SceneRow:
        {
            if (pressedInstance == 0)
                break;

            clearFocus();

            if (
                mainPanel.getScene().selectAtom(
                    pressedInstance
                )
            )
            {
                const bool openEditor =
                    tools.selected != Tool::Visualization;

                synchronizeSelection(openEditor);
            }

            break;
        }

        // ====================================================
        // ATOMIC SETTINGS
        // ====================================================

        case Control::AtomPrevious:
        case Control::AtomNext:
        case Control::AtomSpecies:

        case Control::AtomX:
        case Control::AtomY:
        case Control::AtomZ:

        case Control::AtomEditTab:
        case Control::AtomElectronicTab:

            if (isAtomTool(tools.selected))
            {
                gridSettings.clearFocus();

                atomSettings.activate(control);
            }

            break;

        case Control::AtomResetPosition:

            resetAtomPosition();

            break;

        case Control::AtomAdd:
        case Control::AtomApply:

            applyAtomSettings();

            break;

        default:

            break;
    }
}

// ============================================================
// APPLY GRID SETTINGS
// ============================================================

void Interface::applyGridSettings()
{
    if (tools.selected != Tool::Grid)
        return;

    GridDimensions dimensions{};

    gridSettings.clearFocus();

    if (!gridSettings.getDimensions(dimensions))
    {
        gridSettings.setStatus(
            "Invalid dimensions or point limit.",
            true
        );

        return;
    }

    if (!mainPanel.setGridDimensions(dimensions))
    {
        gridSettings.setStatus(
            "Grid update rejected.",
            true
        );

        return;
    }

    gridSettings.load(
        mainPanel.getGridDimensions()
    );

    gridSettings.loadVisibility(
        mainPanel.getGridVisibility()
    );

    gridSettings.setStatus(
        "Grid updated.",
        false
    );
}

// ============================================================
// APPLY ATOM SETTINGS
// ============================================================

void Interface::applyAtomSettings()
{
    if (!isAtomTool(tools.selected))
        return;

    int speciesId = 0;

    glm::dvec3 position(0.0);

    atomSettings.clearFocus();

    if (!atomSettings.getAtom(speciesId, position))
    {
        atomSettings.setStatus(
            "Invalid species or position.",
            true
        );

        return;
    }

    const bool editing =
        tools.selected == Tool::EditAtom;

    const bool success =
        editing
            ? mainPanel.updateAtom(
                atomSettings.getEditingId(),
                speciesId,
                position
            )
            : mainPanel.addAtom(
                speciesId,
                position
            );

    if (!success)
    {
        atomSettings.setStatus(
            "Invalid atom or position outside grid.",
            true
        );

        return;
    }

    if (editing)
    {
        const auto* instance =
            mainPanel.getScene().findAtom(
                atomSettings.getEditingId()
            );

        if (instance)
        {
            atomSettings.beginEdit(*instance);
        }
    }

    synchronizeSelection();

    atomSettings.setStatus(
        editing
            ? "Atom updated."
            : "Atom added.",
        false
    );
}

// ============================================================
// ATOM MOVEMENT
// ============================================================

bool Interface::moveAtomPosition(Control control)
{
    if (
        !isAtomTool(tools.selected) ||
        sidePanel.isCollapsed() ||
        atomSettings.getTab() != AtomSettings::Tab::Edit ||
        !AtomSettings::isMovementControl(control)
    )
    {
        return false;
    }

    int speciesId = 0;

    glm::dvec3 previousPosition(0.0);

    if (
        !atomSettings.getAtom(
            speciesId,
            previousPosition
        )
    )
    {
        atomSettings.setStatus(
            "Invalid species or position.",
            true
        );

        return false;
    }

    clearFocus();

    if (!atomSettings.movePosition(control))
        return false;

    return commitAtomPosition(previousPosition);
}

// ============================================================
// RESET ATOM POSITION
// ============================================================

bool Interface::resetAtomPosition()
{
    if (
        !isAtomTool(tools.selected) ||
        sidePanel.isCollapsed() ||
        atomSettings.getTab() != AtomSettings::Tab::Edit
    )
    {
        return false;
    }

    int speciesId = 0;

    glm::dvec3 previousPosition(0.0);

    const bool previousValid =
        atomSettings.getAtom(
            speciesId,
            previousPosition
        );

    if (
        !previousValid &&
        tools.selected == Tool::EditAtom
    )
    {
        const auto* instance =
            mainPanel.getScene().findAtom(
                atomSettings.getEditingId()
            );

        if (!instance)
        {
            atomSettings.setStatus(
                "Atom not available.",
                true
            );

            return false;
        }

        previousPosition = instance->position;
    }

    clearFocus();

    atomSettings.resetPosition();

    if (tools.selected == Tool::AddAtom)
    {
        atomSettings.setStatus(
            "Position reset.",
            false
        );

        return true;
    }

    return commitAtomPosition(previousPosition);
}

// ============================================================
// COMMIT ATOM POSITION
// ============================================================

bool Interface::commitAtomPosition(
    const glm::dvec3& previousPosition
)
{
    int speciesId = 0;

    glm::dvec3 position(0.0);

    if (!atomSettings.getAtom(speciesId, position))
    {
        atomSettings.restorePosition(
            previousPosition
        );

        atomSettings.setStatus(
            "Invalid species or position.",
            true
        );

        return false;
    }

    if (tools.selected == Tool::AddAtom)
    {
        atomSettings.setStatus("", false);

        return true;
    }

    if (tools.selected != Tool::EditAtom)
        return false;

    const std::uint64_t id =
        atomSettings.getEditingId();

    const auto* instance =
        mainPanel.getScene().findAtom(id);

    if (!instance)
    {
        atomSettings.restorePosition(
            previousPosition
        );

        atomSettings.setStatus(
            "Atom not available.",
            true
        );

        return false;
    }

    const int currentSpeciesId =
        instance->species_id;

    const glm::dvec3 currentPosition =
        instance->position;

    if (
        !mainPanel.updateAtom(
            id,
            currentSpeciesId,
            position
        )
    )
    {
        atomSettings.restorePosition(
            currentPosition
        );

        atomSettings.setStatus(
            "Position outside grid.",
            true
        );

        return false;
    }

    atomSettings.setStatus("", false);

    return true;
}