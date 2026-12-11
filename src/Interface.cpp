#include "Interface.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>

namespace
{
    bool isGridField(Control control)
    {
        return control == Control::GridX ||
               control == Control::GridY ||
               control == Control::GridZ;
    }

    bool isAtomField(Control control)
    {
        return control == Control::AtomSpecies ||
               control == Control::AtomX ||
               control == Control::AtomY ||
               control == Control::AtomZ;
    }

    bool isShiftPressed(GLFWwindow* window)
    {
        return glfwGetKey(
                   window,
                   GLFW_KEY_LEFT_SHIFT
               ) == GLFW_PRESS ||
               glfwGetKey(
                   window,
                   GLFW_KEY_RIGHT_SHIFT
               ) == GLFW_PRESS;
    }
}

Interface::Interface(
    GLFWwindow* window,
    const AtomicCatalog& catalog
)
    : window(window),
      mainPanel(catalog),
      atomSettings(catalog)
{
}

Interface::~Interface()
{
    if (window &&
        glfwGetWindowUserPointer(window) == this)
    {
        glfwSetScrollCallback(window, nullptr);
        glfwSetCharCallback(window, nullptr);
        glfwSetKeyCallback(window, nullptr);

        glfwSetWindowUserPointer(window, nullptr);
        glfwSetCursor(window, nullptr);
    }

    if (defaultCursor)
        glfwDestroyCursor(defaultCursor);

    if (handCursor)
        glfwDestroyCursor(handCursor);

    if (textCursor)
        glfwDestroyCursor(textCursor);
}

bool Interface::initialize(
    const std::string& geometryPath
)
{
    if (initialized)
        return true;

    if (!window)
        return false;

    if (!textRenderer.initialize(PROTEIN_FONT_PATH))
    {
        std::cerr
            << "Text initialization failed.\n";

        return false;
    }

    if (!mainPanel.initialize(geometryPath))
    {
        std::cerr
            << "Scene initialization failed.\n";

        return false;
    }

    gridSettings.load(
        mainPanel.getGridDimensions()
    );

    gridSettings.loadVisibility(
        mainPanel.getGridVisibility()
    );

    visualizationSettings.load(
        mainPanel.getAtomicRenderSettings()
    );

    defaultCursor =
        glfwCreateStandardCursor(GLFW_ARROW_CURSOR);

    handCursor =
        glfwCreateStandardCursor(GLFW_HAND_CURSOR);

    textCursor =
        glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);

    previousLeftPressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    previousMiddlePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_MIDDLE
        ) == GLFW_PRESS;

    int width = 0;
    int height = 0;

    glfwGetFramebufferSize(
        window,
        &width,
        &height
    );

    getMousePosition(
        width,
        height,
        previousMouseX,
        previousMouseY
    );

    glfwSetWindowUserPointer(window, this);

    glfwSetScrollCallback(
        window,
        scrollCallback
    );

    glfwSetCharCallback(
        window,
        characterCallback
    );

    glfwSetKeyCallback(
        window,
        keyCallback
    );

    initialized = true;

    return true;
}

bool Interface::isValidFramebuffer(
    int width,
    int height
) const
{
    return width >
               SidePanel::EXPANDED_WIDTH + PANEL_GAP &&
           height >
               TopPanel::EXPANDED_HEIGHT +
               BottomPanel::EXPANDED_HEIGHT +
               2 * PANEL_GAP;
}

Interface::Layout Interface::calculateLayout(
    int width,
    int height
) const
{
    Layout layout{};

    const int topHeight =
        topPanel.getHeight();

    const int bottomHeight =
        bottomPanel.getHeight();

    const int sideWidth =
        sidePanel.getWidth();

    const int middleY =
        bottomHeight + PANEL_GAP;

    const int middleHeight =
        height -
        topHeight -
        bottomHeight -
        2 * PANEL_GAP;

    layout.top =
    {
        0,
        height - topHeight,
        width,
        topHeight
    };

    layout.bottom =
    {
        0,
        0,
        width,
        bottomHeight
    };

    if (sidePanel.isOnLeft())
    {
        layout.side =
        {
            0,
            middleY,
            sideWidth,
            middleHeight
        };

        layout.main =
        {
            sideWidth + PANEL_GAP,
            middleY,
            width - sideWidth - PANEL_GAP,
            middleHeight
        };
    }
    else
    {
        layout.side =
        {
            width - sideWidth,
            middleY,
            sideWidth,
            middleHeight
        };

        layout.main =
        {
            0,
            middleY,
            width - sideWidth - PANEL_GAP,
            middleHeight
        };
    }

    return layout;
}

Control Interface::detectControl(
    const Layout& layout,
    double mouseX,
    double mouseY
) const
{
    if (layout.top.contains(mouseX, mouseY))
    {
        return topPanel.detectControl(
            layout.top,
            tools,
            mouseX,
            mouseY
        );
    }

    if (layout.bottom.contains(mouseX, mouseY))
    {
        return bottomPanel.detectControl(
            layout.bottom,
            mainPanel.getScene(),
            mouseX,
            mouseY
        );
    }

    if (!layout.side.contains(mouseX, mouseY))
        return Control::None;

    if (sidePanel.getToggleRect(layout.side)
        .contains(mouseX, mouseY))
    {
        return Control::SideToggle;
    }

    if (sidePanel.getHandleRect(layout.side)
        .contains(mouseX, mouseY))
    {
        return Control::DragHandle;
    }

    if (sidePanel.isCollapsed())
        return Control::None;

    switch (tools.selected)
    {
        case Tool::Grid:

            return gridSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );

        case Tool::Visualization:

            return visualizationSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );

        case Tool::AddAtom:
        case Tool::EditAtom:

            return atomSettings.detectControl(
                layout.side,
                tools.selected,
                mouseX,
                mouseY
            );

        default:

            return Control::None;
    }
}

void Interface::clearFocus()
{
    gridSettings.clearFocus();
    atomSettings.clearFocus();
}

void Interface::synchronizeSelection(
    bool openEditor
)
{
    const auto* instance =
        mainPanel.getScene().getSelectedAtom();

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
    else if (tools.selected == Tool::EditAtom)
    {
        atomSettings.beginAdd();

        tools.clearTool();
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

void Interface::deleteSelected()
{
    auto& scene = mainPanel.getScene();

    const std::uint64_t id =
        scene.getSelectedId();

    if (id == 0)
        return;

    clearFocus();

    scene.removeAtom(id);

    synchronizeSelection();
}

void Interface::activateControl(
    Control control
)
{
    switch (control)
    {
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

        case Control::SpaceTool:

            clearFocus();

            tools.toggleSpace();

            break;

        case Control::AtomsTool:

            clearFocus();

            tools.toggleAtoms();

            break;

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

        case Control::AddAtomTool:

            clearFocus();

            mainPanel.getScene().clearSelection();

            tools.selectAddAtom();

            atomSettings.beginAdd();

            sidePanel.expand();

            synchronizeSelection();

            break;

        case Control::VisualizationTool:

            clearFocus();

            tools.selectVisualization();

            visualizationSettings.load(
                mainPanel.getAtomicRenderSettings()
            );

            sidePanel.expand();

            break;

        case Control::VisualAtomicSphere:
        case Control::VisualShells:
        case Control::VisualSubshells:
        case Control::VisualOrbitals:
        case Control::VisualProbabilityCloud:
        case Control::VisualTotalDensity:

        case Control::VisualRadiusMean:
        case Control::VisualRadius90:
        case Control::VisualRadius95:
        case Control::VisualRadius99:
        case Control::VisualRadiusCovalent:
        case Control::VisualRadiusVanDerWaals:

        case Control::VisualShowNucleus:
        case Control::VisualShowElectronMarkers:
        case Control::VisualShowVacantOrbitals:
        case Control::VisualShowSelection:

        case Control::VisualNuclearScaleDecrease:
        case Control::VisualNuclearScaleIncrease:

        case Control::VisualSurfaceOpacityDecrease:
        case Control::VisualSurfaceOpacityIncrease:

        case Control::VisualCloudOpacityDecrease:
        case Control::VisualCloudOpacityIncrease:

        case Control::VisualPointSizeDecrease:
        case Control::VisualPointSizeIncrease:

        case Control::VisualReset:

            if (tools.selected == Tool::Visualization &&
                visualizationSettings.activate(control))
            {
                mainPanel.setAtomicRenderSettings(
                    visualizationSettings.getSettings()
                );

                visualizationSettings.load(
                    mainPanel.getAtomicRenderSettings()
                );
            }

            break;

        case Control::SceneDelete:

            deleteSelected();

            break;

        case Control::AtomPrevious:
        case Control::AtomNext:
        case Control::AtomSpecies:
        case Control::AtomX:
        case Control::AtomY:
        case Control::AtomZ:

            gridSettings.clearFocus();

            atomSettings.activate(control);

            break;

        case Control::AtomAdd:
        case Control::AtomApply:

            applyAtomSettings();

            break;

        case Control::SceneRow:

            if (pressedInstance != 0)
            {
                clearFocus();

                if (mainPanel.getScene().selectAtom(
                    pressedInstance
                ))
                {
                    synchronizeSelection(true);
                }
            }

            break;

        default:

            break;
    }
}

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

void Interface::applyAtomSettings()
{
    if (tools.selected != Tool::AddAtom &&
        tools.selected != Tool::EditAtom)
    {
        return;
    }

    int speciesId = 0;

    glm::dvec3 position(0.0);

    atomSettings.clearFocus();

    if (!atomSettings.getAtom(
        speciesId,
        position
    ))
    {
        atomSettings.setStatus(
            "Invalid species or position.",
            true
        );

        return;
    }

    const bool editing =
        tools.selected == Tool::EditAtom;

    bool success = false;

    if (editing)
    {
        success = mainPanel.updateAtom(
            atomSettings.getEditingId(),
            speciesId,
            position
        );
    }
    else
    {
        success = mainPanel.addAtom(
            speciesId,
            position
        );
    }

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
            atomSettings.beginEdit(*instance);
    }

    synchronizeSelection();

    atomSettings.setStatus(
        editing ? "Atom updated." : "Atom added.",
        false
    );
}

bool Interface::getMousePosition(
    int framebufferWidth,
    int framebufferHeight,
    double& mouseX,
    double& mouseY
) const
{
    if (!window ||
        framebufferWidth <= 0 ||
        framebufferHeight <= 0)
    {
        return false;
    }

    int width = 0;
    int height = 0;

    glfwGetWindowSize(
        window,
        &width,
        &height
    );

    if (width <= 0 || height <= 0)
        return false;

    double x = 0.0;
    double y = 0.0;

    glfwGetCursorPos(
        window,
        &x,
        &y
    );

    if (!std::isfinite(x) ||
        !std::isfinite(y))
    {
        return false;
    }

    mouseX =
        x * static_cast<double>(framebufferWidth) /
        static_cast<double>(width);

    mouseY =
        static_cast<double>(framebufferHeight) -
        y * static_cast<double>(framebufferHeight) /
        static_cast<double>(height);

    return true;
}

void Interface::resetMouseInteraction()
{
    interaction = MouseInteraction::None;

    pressedInstance = 0;

    controls.pressed = Control::None;
}

void Interface::cancelInteraction()
{
    resetMouseInteraction();

    controls.hovered = Control::None;

    clearFocus();

    if (!window)
        return;

    previousLeftPressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    previousMiddlePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_MIDDLE
        ) == GLFW_PRESS;

    int width = 0;
    int height = 0;

    glfwGetFramebufferSize(
        window,
        &width,
        &height
    );

    getMousePosition(
        width,
        height,
        previousMouseX,
        previousMouseY
    );

    glfwSetCursor(
        window,
        defaultCursor
    );
}

void Interface::processInput(
    int framebufferWidth,
    int framebufferHeight
)
{
    if (!initialized)
        return;

    if (!isValidFramebuffer(
        framebufferWidth,
        framebufferHeight
    ) ||
        !glfwGetWindowAttrib(window, GLFW_FOCUSED))
    {
        cancelInteraction();

        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;

    if (!getMousePosition(
        framebufferWidth,
        framebufferHeight,
        mouseX,
        mouseY
    ))
    {
        cancelInteraction();

        return;
    }

    Layout layout = calculateLayout(
        framebufferWidth,
        framebufferHeight
    );

    const bool leftPressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    const bool middlePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_MIDDLE
        ) == GLFW_PRESS;

    const bool leftStarted =
        leftPressed && !previousLeftPressed;

    const bool middleStarted =
        middlePressed && !previousMiddlePressed;

    const bool shiftPressed =
        isShiftPressed(window);

    const bool insideMain =
        layout.main.contains(
            mouseX,
            mouseY
        );

    controls.hovered = detectControl(
        layout,
        mouseX,
        mouseY
    );

    const double deltaX =
        mouseX - previousMouseX;

    const double deltaY =
        previousMouseY - mouseY;

    if (interaction == MouseInteraction::None)
    {
        if (middleStarted &&
            insideMain &&
            !leftPressed)
        {
            clearFocus();

            interaction =
                MouseInteraction::CameraRotation;
        }
        else if (leftStarted && !middlePressed)
        {
            if (insideMain)
            {
                clearFocus();

                if (shiftPressed)
                {
                    interaction =
                        MouseInteraction::CameraPan;
                }
                else
                {
                    const bool selected =
                        mainPanel.selectAtomAt(
                            layout.main,
                            mouseX,
                            mouseY
                        );

                    synchronizeSelection(selected);
                }
            }
            else
            {
                controls.pressed =
                    controls.hovered;

                if (!isGridField(controls.pressed) &&
                    !isAtomField(controls.pressed))
                {
                    clearFocus();
                }

                if (controls.pressed ==
                    Control::SceneRow)
                {
                    pressedInstance =
                        bottomPanel.getRowInstance(
                            layout.bottom,
                            mainPanel.getScene(),
                            mouseX,
                            mouseY
                        );
                }

                if (controls.pressed ==
                    Control::DragHandle)
                {
                    interaction =
                        MouseInteraction::PanelDrag;
                }
                else if (controls.pressed !=
                         Control::None)
                {
                    interaction =
                        MouseInteraction::ControlPress;
                }
            }
        }
    }

    switch (interaction)
    {
        case MouseInteraction::CameraRotation:

            if (!middlePressed)
            {
                resetMouseInteraction();
            }
            else if (!middleStarted)
            {
                mainPanel.rotateCamera(
                    deltaX,
                    deltaY
                );
            }

            break;

        case MouseInteraction::CameraPan:

            if (!leftPressed)
            {
                resetMouseInteraction();
            }
            else if (!leftStarted)
            {
                mainPanel.panCamera(
                    deltaX,
                    deltaY,
                    layout.main.height
                );
            }

            break;

        case MouseInteraction::PanelDrag:

            if (!leftPressed)
            {
                resetMouseInteraction();
            }
            else
            {
                sidePanel.setPosition(
                    mouseX <
                        framebufferWidth * 0.5
                    ? SidePosition::Left
                    : SidePosition::Right
                );
            }

            break;

        case MouseInteraction::ControlPress:

            if (!leftPressed)
            {
                if (controls.pressed ==
                    controls.hovered)
                {
                    bool valid = true;

                    if (controls.pressed ==
                        Control::SceneRow)
                    {
                        const std::uint64_t released =
                            bottomPanel.getRowInstance(
                                layout.bottom,
                                mainPanel.getScene(),
                                mouseX,
                                mouseY
                            );

                        valid =
                            pressedInstance != 0 &&
                            pressedInstance == released;
                    }

                    if (valid)
                        activateControl(controls.pressed);
                }

                resetMouseInteraction();
            }

            break;

        case MouseInteraction::None:

            break;
    }

    layout = calculateLayout(
        framebufferWidth,
        framebufferHeight
    );

    controls.hovered = detectControl(
        layout,
        mouseX,
        mouseY
    );

    GLFWcursor* cursor = defaultCursor;

    if (interaction ==
            MouseInteraction::CameraRotation ||
        interaction ==
            MouseInteraction::CameraPan ||
        interaction ==
            MouseInteraction::PanelDrag)
    {
        cursor = handCursor;
    }
    else if (
        isGridField(controls.hovered) ||
        isAtomField(controls.hovered)
    )
    {
        cursor = textCursor;
    }
    else if (controls.hovered != Control::None)
    {
        cursor = handCursor;
    }

    glfwSetCursor(
        window,
        cursor ? cursor : defaultCursor
    );

    previousLeftPressed = leftPressed;
    previousMiddlePressed = middlePressed;

    previousMouseX = mouseX;
    previousMouseY = mouseY;
}

void Interface::scrollCallback(
    GLFWwindow* window,
    double,
    double yOffset
)
{
    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (!self ||
        !self->initialized ||
        !std::isfinite(yOffset) ||
        self->interaction != MouseInteraction::None ||
        !glfwGetWindowAttrib(window, GLFW_FOCUSED))
    {
        return;
    }

    int width = 0;
    int height = 0;

    glfwGetFramebufferSize(
        window,
        &width,
        &height
    );

    if (!self->isValidFramebuffer(width, height))
        return;

    double x = 0.0;
    double y = 0.0;

    if (!self->getMousePosition(
        width,
        height,
        x,
        y
    ))
    {
        return;
    }

    const Layout layout =
        self->calculateLayout(width, height);

    if (layout.main.contains(x, y))
    {
        self->mainPanel.zoomCamera(yOffset);
    }
    else if (layout.bottom.contains(x, y))
    {
        self->bottomPanel.scroll(
            yOffset,
            layout.bottom,
            self->mainPanel.getScene()
        );
    }
}

void Interface::characterCallback(
    GLFWwindow* window,
    unsigned int codepoint
)
{
    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (!self ||
        !self->initialized ||
        self->sidePanel.isCollapsed() ||
        !glfwGetWindowAttrib(window, GLFW_FOCUSED))
    {
        return;
    }

    switch (self->tools.selected)
    {
        case Tool::Grid:

            if (self->gridSettings.hasFocus())
            {
                self->gridSettings.insertCharacter(
                    codepoint
                );
            }

            break;

        case Tool::AddAtom:
        case Tool::EditAtom:

            if (self->atomSettings.hasFocus())
            {
                self->atomSettings.insertCharacter(
                    codepoint
                );
            }

            break;

        default:

            break;
    }
}

void Interface::keyCallback(
    GLFWwindow* window,
    int key,
    int,
    int action,
    int
)
{
    if (action != GLFW_PRESS &&
        action != GLFW_REPEAT)
    {
        return;
    }

    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (!self ||
        !self->initialized ||
        !glfwGetWindowAttrib(window, GLFW_FOCUSED))
    {
        return;
    }

    if (key == GLFW_KEY_ESCAPE)
    {
        if (action == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(
                window,
                GLFW_TRUE
            );
        }

        return;
    }

    const bool enter =
        key == GLFW_KEY_ENTER ||
        key == GLFW_KEY_KP_ENTER;

    if (self->tools.selected == Tool::Grid &&
        self->gridSettings.hasFocus())
    {
        if (key == GLFW_KEY_BACKSPACE)
            self->gridSettings.backspace();

        if (action == GLFW_PRESS && enter)
            self->applyGridSettings();

        return;
    }

    if (
        (self->tools.selected == Tool::AddAtom ||
         self->tools.selected == Tool::EditAtom) &&
        self->atomSettings.hasFocus()
    )
    {
        if (key == GLFW_KEY_BACKSPACE)
            self->atomSettings.backspace();

        if (action == GLFW_PRESS && enter)
            self->applyAtomSettings();

        return;
    }

    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_R)
    {
        self->mainPanel.resetCamera();
    }
    else if (key == GLFW_KEY_DELETE)
    {
        self->deleteSelected();
    }
}

void Interface::render(
    int framebufferWidth,
    int framebufferHeight
) const
{
    if (!initialized ||
        !isValidFramebuffer(
            framebufferWidth,
            framebufferHeight
        ))
    {
        return;
    }

    const Layout layout = calculateLayout(
        framebufferWidth,
        framebufferHeight
    );

    glViewport(
        0,
        0,
        framebufferWidth,
        framebufferHeight
    );

    glDisable(GL_SCISSOR_TEST);

    glDisable(GL_DEPTH_TEST);

    glDepthMask(GL_TRUE);

    glClearColor(
        0.25f,
        0.25f,
        0.25f,
        1.0f
    );

    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_SCISSOR_TEST);

    topPanel.render(
        layout.top,
        controls,
        tools,
        textRenderer,
        framebufferWidth,
        framebufferHeight
    );

    bottomPanel.render(
        layout.bottom,
        controls,
        mainPanel.getScene(),
        textRenderer,
        framebufferWidth,
        framebufferHeight
    );

    sidePanel.render(
        layout.side,
        controls,
        tools,
        gridSettings,
        atomSettings,
        visualizationSettings,
        mainPanel.getScene(),
        textRenderer,
        framebufferWidth,
        framebufferHeight
    );

    mainPanel.render(
        layout.main
    );

    glDisable(GL_SCISSOR_TEST);
}