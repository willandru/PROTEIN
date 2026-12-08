#include "Interface.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

Interface::Interface(GLFWwindow* window)
    : window(window)
{
    defaultCursor =
        glfwCreateStandardCursor(
            GLFW_ARROW_CURSOR
        );

    handCursor =
        glfwCreateStandardCursor(
            GLFW_HAND_CURSOR
        );

    previousMousePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;
}

Interface::~Interface()
{
    glfwSetCursor(window, nullptr);

    if (defaultCursor)
    {
        glfwDestroyCursor(defaultCursor);
    }

    if (handCursor)
    {
        glfwDestroyCursor(handCursor);
    }
}

bool Interface::isValidFramebuffer(
    int width,
    int height) const
{
    constexpr int minimumWidth =
        SidePanel::EXPANDED_WIDTH
        + PANEL_GAP + 1;

    constexpr int minimumHeight =
        TopPanel::EXPANDED_HEIGHT
        + BottomPanel::EXPANDED_HEIGHT
        + 2 * PANEL_GAP
        + SidePanel::HANDLE_HEIGHT
        + SidePanel::HANDLE_MARGIN;

    return width >= minimumWidth &&
           height >= minimumHeight;
}

Interface::Layout Interface::calculateLayout(
    int width,
    int height) const
{
    Layout layout{};

    const int topHeight =
        topPanel.getHeight();

    const int bottomHeight =
        bottomPanel.getHeight();

    const int sideWidth =
        sidePanel.getWidth();

    const int centralY =
        bottomHeight + PANEL_GAP;

    const int centralHeight =
        height - topHeight
        - bottomHeight - 2 * PANEL_GAP;

    const int centralWidth =
        width - sideWidth - PANEL_GAP;

    const bool sideOnLeft =
        sidePanel.isOnLeft();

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

    layout.side =
    {
        sideOnLeft ? 0 : width - sideWidth,
        centralY,
        sideWidth,
        centralHeight
    };

    layout.main =
    {
        sideOnLeft ? sideWidth + PANEL_GAP : 0,
        centralY,
        centralWidth,
        centralHeight
    };

    return layout;
}

bool Interface::getMousePosition(
    int framebufferWidth,
    int framebufferHeight,
    double& mouseX,
    double& mouseY) const
{
    int windowWidth = 0;
    int windowHeight = 0;

    glfwGetWindowSize(
        window,
        &windowWidth,
        &windowHeight
    );

    if (windowWidth <= 0 ||
        windowHeight <= 0 ||
        framebufferWidth <= 0 ||
        framebufferHeight <= 0)
    {
        return false;
    }

    glfwGetCursorPos(
        window,
        &mouseX,
        &mouseY
    );

    mouseX *=
        static_cast<double>(framebufferWidth)
        / windowWidth;

    mouseY *=
        static_cast<double>(framebufferHeight)
        / windowHeight;

    mouseY = framebufferHeight - mouseY;

    return true;
}

Control Interface::detectControl(
    const Layout& layout,
    double mouseX,
    double mouseY) const
{
    if (topPanel.getToggleRect(layout.top)
        .contains(mouseX, mouseY))
    {
        return Control::TopToggle;
    }

    if (bottomPanel.getToggleRect(layout.bottom)
        .contains(mouseX, mouseY))
    {
        return Control::BottomToggle;
    }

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

    return Control::None;
}

void Interface::activateControl(
    Control control)
{
    switch (control)
    {
        case Control::TopToggle:
            topPanel.toggle();
            break;

        case Control::BottomToggle:
            bottomPanel.toggle();
            break;

        case Control::SideToggle:
            sidePanel.toggle();
            break;

        default:
            break;
    }
}

void Interface::cancelInteraction()
{
    dragging = false;

    controls.hovered = Control::None;
    controls.pressed = Control::None;

    previousMousePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    glfwSetCursor(
        window,
        defaultCursor
    );
}

void Interface::processInput(
    int width,
    int height)
{
    if (!glfwGetWindowAttrib(
        window,
        GLFW_FOCUSED))
    {
        cancelInteraction();
        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;

    if (!getMousePosition(
        width,
        height,
        mouseX,
        mouseY))
    {
        cancelInteraction();
        return;
    }

    const bool mousePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    const Layout layout =
        calculateLayout(width, height);

    controls.hovered =
        detectControl(
            layout,
            mouseX,
            mouseY
        );

    // Mouse press

    if (mousePressed &&
        !previousMousePressed)
    {
        controls.pressed = controls.hovered;

        if (controls.pressed ==
            Control::DragHandle)
        {
            dragging = true;
        }
    }

    // Side panel dragging

    if (dragging && mousePressed)
    {
        sidePanel.setPosition(
            mouseX < width / 2.0
            ? SidePosition::Left
            : SidePosition::Right
        );
    }

    // Mouse release

    if (!mousePressed &&
        previousMousePressed)
    {
        if (!dragging &&
            controls.pressed == controls.hovered)
        {
            activateControl(
                controls.pressed
            );
        }

        dragging = false;
        controls.pressed = Control::None;
    }

    // Update controls after layout changes

    const Layout updatedLayout =
        calculateLayout(width, height);

    controls.hovered =
        detectControl(
            updatedLayout,
            mouseX,
            mouseY
        );

    const bool interactive =
        dragging ||
        controls.hovered != Control::None;

    glfwSetCursor(
        window,
        interactive
        ? handCursor
        : defaultCursor
    );

    previousMousePressed = mousePressed;
}

void Interface::render(
    int width,
    int height) const
{
    const Layout layout =
        calculateLayout(width, height);

    glViewport(
        0,
        0,
        width,
        height
    );

    glDisable(GL_SCISSOR_TEST);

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
        controls
    );

    bottomPanel.render(
        layout.bottom,
        controls
    );

    sidePanel.render(
        layout.side,
        controls
    );

    mainPanel.render(
        layout.main
    );

    glDisable(GL_SCISSOR_TEST);
}