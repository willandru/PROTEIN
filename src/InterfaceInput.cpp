#include "Interface.h"

#include <GLFW/glfw3.h>

#include <cmath>

namespace
{
    bool isShiftPressed(GLFWwindow* window)
    {
        return
            glfwGetKey(
                window,
                GLFW_KEY_LEFT_SHIFT
            ) == GLFW_PRESS ||

            glfwGetKey(
                window,
                GLFW_KEY_RIGHT_SHIFT
            ) == GLFW_PRESS;
    }
}

// ============================================================
// CONTROL CLASSIFICATION
// ============================================================

bool Interface::isGridField(Control control) noexcept
{
    return
        control == Control::GridX ||
        control == Control::GridY ||
        control == Control::GridZ;
}

bool Interface::isAtomField(Control control) noexcept
{
    return
        control == Control::AtomSpecies ||
        control == Control::AtomX ||
        control == Control::AtomY ||
        control == Control::AtomZ;
}

// ============================================================
// INPUT FOCUS
// ============================================================

void Interface::clearFocus()
{
    gridSettings.clearFocus();

    atomSettings.clearFocus();
}

// ============================================================
// MOUSE POSITION
// ============================================================

bool Interface::getMousePosition(
    int framebufferWidth,
    int framebufferHeight,
    double& mouseX,
    double& mouseY
) const
{
    if (
        !window ||
        framebufferWidth <= 0 ||
        framebufferHeight <= 0
    )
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

    if (!std::isfinite(x) || !std::isfinite(y))
        return false;

    mouseX =
        x *
        static_cast<double>(framebufferWidth) /
        static_cast<double>(width);

    mouseY =
        static_cast<double>(framebufferHeight) -
        y *
        static_cast<double>(framebufferHeight) /
        static_cast<double>(height);

    return true;
}

// ============================================================
// INTERACTION MANAGEMENT
// ============================================================

void Interface::resetMouseInteraction()
{
    interaction = MouseInteraction::None;

    pressedInstance = 0;

    nextMovementTime = 0.0;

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

// ============================================================
// MAIN INPUT PROCESSING
// ============================================================

void Interface::processInput(
    int framebufferWidth,
    int framebufferHeight
)
{
    if (!initialized)
        return;

    if (
        !isValidFramebuffer(
            framebufferWidth,
            framebufferHeight
        ) ||
        !glfwGetWindowAttrib(
            window,
            GLFW_FOCUSED
        )
    )
    {
        cancelInteraction();

        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;

    if (
        !getMousePosition(
            framebufferWidth,
            framebufferHeight,
            mouseX,
            mouseY
        )
    )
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
        leftPressed &&
        !previousLeftPressed;

    const bool middleStarted =
        middlePressed &&
        !previousMiddlePressed;

    const bool shiftPressed =
        isShiftPressed(window);

    const bool insideMain =
        layout.main.contains(
            mouseX,
            mouseY
        );

    const double currentTime =
        glfwGetTime();

    const double deltaX =
        mouseX - previousMouseX;

    const double deltaY =
        previousMouseY - mouseY;

    controls.hovered = detectControl(
        layout,
        mouseX,
        mouseY
    );

    // ========================================================
    // START NEW INTERACTION
    // ========================================================

    if (interaction == MouseInteraction::None)
    {
        // ----------------------------------------------------
        // CAMERA ROTATION
        // ----------------------------------------------------

        if (
            middleStarted &&
            insideMain &&
            !leftPressed
        )
        {
            clearFocus();

            interaction =
                MouseInteraction::CameraRotation;
        }

        // ----------------------------------------------------
        // LEFT MOUSE BUTTON
        // ----------------------------------------------------

        else if (
            leftStarted &&
            !middlePressed
        )
        {
            if (insideMain)
            {
                clearFocus();

                // --------------------------------------------
                // CAMERA PAN
                // --------------------------------------------

                if (shiftPressed)
                {
                    interaction =
                        MouseInteraction::CameraPan;
                }

                // --------------------------------------------
                // ATOMIC SELECTION
                // --------------------------------------------

                else
                {
                    const bool selected =
                        mainPanel.selectAtomAt(
                            layout.main,
                            mouseX,
                            mouseY
                        );

                    // Keep the visualization panel open
                    // while inspecting different atoms.

                    const bool openEditor =
                        selected &&
                        tools.selected !=
                            Tool::Visualization;

                    synchronizeSelection(
                        openEditor
                    );
                }
            }

            // ------------------------------------------------
            // INTERFACE CONTROLS
            // ------------------------------------------------

            else
            {
                controls.pressed =
                    controls.hovered;

                if (
                    !isGridField(controls.pressed) &&
                    !isAtomField(controls.pressed)
                )
                {
                    clearFocus();
                }

                // --------------------------------------------
                // SCENE TABLE ROW
                // --------------------------------------------

                if (
                    controls.pressed ==
                        Control::SceneRow
                )
                {
                    pressedInstance =
                        bottomPanel.getRowInstance(
                            layout.bottom,
                            mainPanel.getScene(),
                            mouseX,
                            mouseY
                        );
                }

                // --------------------------------------------
                // SIDE PANEL DRAG
                // --------------------------------------------

                if (
                    controls.pressed ==
                        Control::DragHandle
                )
                {
                    interaction =
                        MouseInteraction::PanelDrag;
                }

                // --------------------------------------------
                // ATOM POSITION CONTROLS
                // --------------------------------------------

                else if (
                    AtomSettings::isMovementControl(
                        controls.pressed
                    )
                )
                {
                    interaction =
                        MouseInteraction::AtomMovement;

                    moveAtomPosition(
                        controls.pressed
                    );

                    nextMovementTime =
                        currentTime +
                        MOVEMENT_INITIAL_DELAY;
                }

                // --------------------------------------------
                // STANDARD AND DYNAMIC CONTROLS
                // --------------------------------------------

                else if (
                    controls.pressed !=
                        Control::None
                )
                {
                    interaction =
                        MouseInteraction::ControlPress;
                }
            }
        }
    }

    // ========================================================
    // UPDATE ACTIVE INTERACTION
    // ========================================================

    switch (interaction)
    {
        // ====================================================
        // CAMERA ROTATION
        // ====================================================

        case MouseInteraction::CameraRotation:
        {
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
        }

        // ====================================================
        // CAMERA PAN
        // ====================================================

        case MouseInteraction::CameraPan:
        {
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
        }

        // ====================================================
        // PANEL DRAG
        // ====================================================

        case MouseInteraction::PanelDrag:
        {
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
        }

        // ====================================================
        // ATOM MOVEMENT
        // ====================================================

        case MouseInteraction::AtomMovement:
        {
            if (
                !leftPressed ||
                !isAtomTool(tools.selected) ||
                sidePanel.isCollapsed() ||
                atomSettings.getTab() !=
                    AtomSettings::Tab::Edit
            )
            {
                resetMouseInteraction();

                break;
            }

            if (
                controls.hovered !=
                    controls.pressed
            )
            {
                nextMovementTime =
                    currentTime +
                    MOVEMENT_INITIAL_DELAY;

                break;
            }

            if (currentTime >= nextMovementTime)
            {
                moveAtomPosition(
                    controls.pressed
                );

                nextMovementTime =
                    currentTime +
                    MOVEMENT_REPEAT_INTERVAL;
            }

            break;
        }

        // ====================================================
        // CONTROL PRESS AND RELEASE
        // ====================================================

        case MouseInteraction::ControlPress:
        {
            if (!leftPressed)
            {
                if (
                    controls.pressed ==
                        controls.hovered
                )
                {
                    bool valid = true;

                    // ----------------------------------------
                    // VALIDATE SCENE ROW IDENTITY
                    // ----------------------------------------

                    if (
                        controls.pressed ==
                            Control::SceneRow
                    )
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

                    // ----------------------------------------
                    // VALIDATE VISUALIZATION CONTROLS
                    // ----------------------------------------

                    else if (
                        VisualizationSettings::
                            isVisualizationControl(
                                controls.pressed
                            )
                    )
                    {
                        valid =
                            tools.selected ==
                                Tool::Visualization &&

                            !sidePanel.isCollapsed() &&

                            layout.side.contains(
                                mouseX,
                                mouseY
                            );
                    }

                    // ----------------------------------------
                    // EXECUTE CONTROL
                    // ----------------------------------------

                    if (valid)
                    {
                        activateControl(
                            controls.pressed
                        );
                    }
                }

                resetMouseInteraction();
            }

            break;
        }

        case MouseInteraction::None:

            break;
    }

    // ========================================================
    // UPDATE LAYOUT
    // ========================================================

    layout = calculateLayout(
        framebufferWidth,
        framebufferHeight
    );

    controls.hovered = detectControl(
        layout,
        mouseX,
        mouseY
    );

    // ========================================================
    // CURSOR MANAGEMENT
    // ========================================================

    GLFWcursor* cursor = defaultCursor;

    if (
        interaction ==
            MouseInteraction::CameraRotation ||

        interaction ==
            MouseInteraction::CameraPan ||

        interaction ==
            MouseInteraction::PanelDrag ||

        interaction ==
            MouseInteraction::AtomMovement
    )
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

    else if (
        controls.hovered != Control::None
    )
    {
        cursor = handCursor;
    }

    glfwSetCursor(
        window,
        cursor ? cursor : defaultCursor
    );

    // ========================================================
    // STORE INPUT STATE
    // ========================================================

    previousLeftPressed =
        leftPressed;

    previousMiddlePressed =
        middlePressed;

    previousMouseX =
        mouseX;

    previousMouseY =
        mouseY;
}

// ============================================================
// SCROLL CALLBACK
// ============================================================

void Interface::scrollCallback(
    GLFWwindow* window,
    double,
    double yOffset
)
{
    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (
        !self ||
        !self->initialized ||
        !std::isfinite(yOffset) ||
        yOffset == 0.0 ||

        self->interaction !=
            MouseInteraction::None ||

        !glfwGetWindowAttrib(
            window,
            GLFW_FOCUSED
        )
    )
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

    if (
        !self->isValidFramebuffer(
            width,
            height
        )
    )
    {
        return;
    }

    double x = 0.0;
    double y = 0.0;

    if (
        !self->getMousePosition(
            width,
            height,
            x,
            y
        )
    )
    {
        return;
    }

    const Layout layout =
        self->calculateLayout(
            width,
            height
        );

    // ========================================================
    // MAIN PANEL: CAMERA ZOOM
    // ========================================================

    if (layout.main.contains(x, y))
    {
        self->mainPanel.zoomCamera(
            yOffset
        );

        return;
    }

    // ========================================================
    // BOTTOM PANEL: SCENE TABLE SCROLL
    // ========================================================

    if (layout.bottom.contains(x, y))
    {
        self->bottomPanel.scroll(
            yOffset,
            layout.bottom,
            self->mainPanel.getScene()
        );

        return;
    }

    // ========================================================
    // SIDE PANEL: VISUALIZATION SCROLL
    // ========================================================

    if (
        layout.side.contains(x, y) &&
        !self->sidePanel.isCollapsed() &&
        self->tools.selected ==
            Tool::Visualization
    )
    {
        self->visualizationSettings.scroll(
            yOffset,
            layout.side
        );

        self->controls.hovered =
            self->detectControl(
                layout,
                x,
                y
            );
    }
}

// ============================================================
// CHARACTER CALLBACK
// ============================================================

void Interface::characterCallback(
    GLFWwindow* window,
    unsigned int codepoint
)
{
    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (
        !self ||
        !self->initialized ||
        self->sidePanel.isCollapsed() ||

        self->interaction ==
            MouseInteraction::AtomMovement ||

        !glfwGetWindowAttrib(
            window,
            GLFW_FOCUSED
        )
    )
    {
        return;
    }

    switch (self->tools.selected)
    {
        // ====================================================
        // GRID INPUT
        // ====================================================

        case Tool::Grid:

            if (self->gridSettings.hasFocus())
            {
                self->gridSettings.insertCharacter(
                    codepoint
                );
            }

            break;

        // ====================================================
        // ATOMIC INPUT
        // ====================================================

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

// ============================================================
// KEYBOARD CALLBACK
// ============================================================

void Interface::keyCallback(
    GLFWwindow* window,
    int key,
    int,
    int action,
    int
)
{
    if (
        action != GLFW_PRESS &&
        action != GLFW_REPEAT
    )
    {
        return;
    }

    auto* self = static_cast<Interface*>(
        glfwGetWindowUserPointer(window)
    );

    if (
        !self ||
        !self->initialized ||

        !glfwGetWindowAttrib(
            window,
            GLFW_FOCUSED
        )
    )
    {
        return;
    }

    // ========================================================
    // ESCAPE
    // ========================================================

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

    // Prevent keyboard actions from modifying the scene
    // while a mouse interaction is active.

    if (
        self->interaction !=
            MouseInteraction::None
    )
    {
        return;
    }

    const bool enter =
        key == GLFW_KEY_ENTER ||
        key == GLFW_KEY_KP_ENTER;

    // ========================================================
    // TEXT INPUT
    // ========================================================

    if (!self->sidePanel.isCollapsed())
    {
        // ----------------------------------------------------
        // GRID FIELDS
        // ----------------------------------------------------

        if (
            self->tools.selected == Tool::Grid &&
            self->gridSettings.hasFocus()
        )
        {
            if (key == GLFW_KEY_BACKSPACE)
            {
                self->gridSettings.backspace();
            }

            if (
                action == GLFW_PRESS &&
                enter
            )
            {
                self->applyGridSettings();
            }

            return;
        }

        // ----------------------------------------------------
        // ATOMIC FIELDS
        // ----------------------------------------------------

        if (
            isAtomTool(self->tools.selected) &&
            self->atomSettings.hasFocus()
        )
        {
            if (key == GLFW_KEY_BACKSPACE)
            {
                self->atomSettings.backspace();
            }

            if (
                action == GLFW_PRESS &&
                enter
            )
            {
                self->applyAtomSettings();
            }

            return;
        }
    }

    // ========================================================
    // SINGLE-PRESS SHORTCUTS
    // ========================================================

    if (action != GLFW_PRESS)
        return;

    // --------------------------------------------------------
    // RESET CAMERA
    // --------------------------------------------------------

    if (key == GLFW_KEY_R)
    {
        self->mainPanel.resetCamera();
    }

    // --------------------------------------------------------
    // DELETE SELECTED ATOM
    // --------------------------------------------------------

    else if (key == GLFW_KEY_DELETE)
    {
        self->deleteSelected();
    }
}