#include "Interface.h"

#include <GLFW/glfw3.h>

#include <cmath>

namespace
{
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

bool Interface::isGridField(Control control) noexcept
{
    return control == Control::GridX ||
           control == Control::GridY ||
           control == Control::GridZ;
}

bool Interface::isAtomField(Control control) noexcept
{
    return control == Control::AtomSpecies ||
           control == Control::AtomX ||
           control == Control::AtomY ||
           control == Control::AtomZ;
}

void Interface::clearFocus()
{
    gridSettings.clearFocus();
    atomSettings.clearFocus();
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

    glfwGetWindowSize(window, &width, &height);

    if (width <= 0 || height <= 0)
        return false;

    double x = 0.0;
    double y = 0.0;

    glfwGetCursorPos(window, &x, &y);

    if (!std::isfinite(x) || !std::isfinite(y))
        return false;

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

    glfwGetFramebufferSize(window, &width, &height);

    getMousePosition(
        width,
        height,
        previousMouseX,
        previousMouseY
    );

    glfwSetCursor(window, defaultCursor);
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
        layout.main.contains(mouseX, mouseY);

    const double currentTime = glfwGetTime();

    const double deltaX =
        mouseX - previousMouseX;

    const double deltaY =
        previousMouseY - mouseY;

    controls.hovered = detectControl(
        layout,
        mouseX,
        mouseY
    );

    // Start a new interaction.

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
                controls.pressed = controls.hovered;

                if (!isGridField(controls.pressed) &&
                    !isAtomField(controls.pressed))
                {
                    clearFocus();
                }

                if (controls.pressed == Control::SceneRow)
                {
                    pressedInstance =
                        bottomPanel.getRowInstance(
                            layout.bottom,
                            mainPanel.getScene(),
                            mouseX,
                            mouseY
                        );
                }

                if (controls.pressed == Control::DragHandle)
                {
                    interaction =
                        MouseInteraction::PanelDrag;
                }
                else if (
                    AtomSettings::isMovementControl(
                        controls.pressed
                    )
                )
                {
                    interaction =
                        MouseInteraction::AtomMovement;

                    moveAtomPosition(controls.pressed);

                    nextMovementTime =
                        currentTime + MOVEMENT_INITIAL_DELAY;
                }
                else if (controls.pressed != Control::None)
                {
                    interaction =
                        MouseInteraction::ControlPress;
                }
            }
        }
    }

    // Update the current interaction.

    switch (interaction)
    {
        case MouseInteraction::CameraRotation:

            if (!middlePressed)
            {
                resetMouseInteraction();
            }
            else if (!middleStarted)
            {
                mainPanel.rotateCamera(deltaX, deltaY);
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
                    mouseX < framebufferWidth * 0.5
                        ? SidePosition::Left
                        : SidePosition::Right
                );
            }

            break;

        case MouseInteraction::AtomMovement:

            if (!leftPressed ||
                !isAtomTool(tools.selected) ||
                sidePanel.isCollapsed() ||
                atomSettings.getTab() != AtomSettings::Tab::Edit)
            {
                resetMouseInteraction();
                break;
            }

            if (controls.hovered != controls.pressed)
            {
                nextMovementTime =
                    currentTime + MOVEMENT_INITIAL_DELAY;

                break;
            }

            if (currentTime >= nextMovementTime)
            {
                moveAtomPosition(controls.pressed);

                nextMovementTime =
                    currentTime + MOVEMENT_REPEAT_INTERVAL;
            }

            break;

        case MouseInteraction::ControlPress:

            if (!leftPressed)
            {
                if (controls.pressed == controls.hovered)
                {
                    bool valid = true;

                    if (controls.pressed == Control::SceneRow)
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

    // Update layout and cursor after interaction.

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

    if (interaction == MouseInteraction::CameraRotation ||
        interaction == MouseInteraction::CameraPan ||
        interaction == MouseInteraction::PanelDrag ||
        interaction == MouseInteraction::AtomMovement)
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

    glfwGetFramebufferSize(window, &width, &height);

    if (!self->isValidFramebuffer(width, height))
        return;

    double x = 0.0;
    double y = 0.0;

    if (!self->getMousePosition(width, height, x, y))
        return;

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
        self->interaction == MouseInteraction::AtomMovement ||
        !glfwGetWindowAttrib(window, GLFW_FOCUSED))
    {
        return;
    }

    switch (self->tools.selected)
    {
        case Tool::Grid:

            if (self->gridSettings.hasFocus())
            {
                self->gridSettings.insertCharacter(codepoint);
            }

            break;

        case Tool::AddAtom:
        case Tool::EditAtom:

            // Species editing is available in both tabs.

            if (self->atomSettings.hasFocus())
            {
                self->atomSettings.insertCharacter(codepoint);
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
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        return;
    }

    if (self->interaction == MouseInteraction::AtomMovement)
        return;

    const bool enter =
        key == GLFW_KEY_ENTER ||
        key == GLFW_KEY_KP_ENTER;

    if (!self->sidePanel.isCollapsed())
    {
        if (self->tools.selected == Tool::Grid &&
            self->gridSettings.hasFocus())
        {
            if (key == GLFW_KEY_BACKSPACE)
                self->gridSettings.backspace();

            if (action == GLFW_PRESS && enter)
                self->applyGridSettings();

            return;
        }

        if (isAtomTool(self->tools.selected) &&
            self->atomSettings.hasFocus())
        {
            if (key == GLFW_KEY_BACKSPACE)
                self->atomSettings.backspace();

            if (action == GLFW_PRESS && enter)
                self->applyAtomSettings();

            return;
        }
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