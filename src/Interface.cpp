#include "Interface.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>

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

    textCursor =
        glfwCreateStandardCursor(
            GLFW_IBEAM_CURSOR
        );

    previousMousePressed =
        glfwGetMouseButton(
            window,
            GLFW_MOUSE_BUTTON_LEFT
        ) == GLFW_PRESS;

    glfwSetWindowUserPointer(
        window,
        this
    );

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
}

Interface::~Interface()
{
    glfwSetScrollCallback(window, nullptr);
    glfwSetCharCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);

    glfwSetWindowUserPointer(window, nullptr);

    glfwSetCursor(window, nullptr);

    if (defaultCursor)
        glfwDestroyCursor(defaultCursor);

    if (handCursor)
        glfwDestroyCursor(handCursor);

    if (textCursor)
        glfwDestroyCursor(textCursor);
}

bool Interface::initialize()
{
    if (!textRenderer.initialize(
        PROTEIN_FONT_PATH))
    {
        std::cerr
            << "Text initialization failed.\n";

        return false;
    }

    if (!mainPanel.initialize())
    {
        std::cerr
            << "Grid initialization failed.\n";

        return false;
    }

    gridSettings.load(
        mainPanel.getGridDimensions()
    );

    return true;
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

    if (topPanel.getSpaceRect(layout.top)
        .contains(mouseX, mouseY))
    {
        return Control::SpaceTool;
    }

    if (topPanel.getGridRect(layout.top, tools)
        .contains(mouseX, mouseY))
    {
        return Control::GridTool;
    }

    if (!sidePanel.isCollapsed() &&
        tools.selected == Tool::Grid &&
        layout.side.contains(mouseX, mouseY))
    {
        return gridSettings.detectControl(
            layout.side,
            mouseX,
            mouseY
        );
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
            gridSettings.clearFocus();
            break;

        case Control::SpaceTool:
            tools.toggleSpace();
            break;

        case Control::GridTool:
            tools.selectGrid();

            sidePanel.expand();

            gridSettings.load(
                mainPanel.getGridDimensions()
            );

            break;

        case Control::GridX:
        case Control::GridY:
        case Control::GridZ:
            gridSettings.activate(control);
            break;

        case Control::GridApply:
            applyGridSettings();
            break;

        default:
            break;
    }
}

void Interface::applyGridSettings()
{
    gridSettings.clearFocus();

    GridDimensions dimensions;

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
            "Grid update failed.",
            true
        );

        return;
    }

    gridSettings.load(dimensions);

    gridSettings.setStatus(
        "Grid updated.",
        false
    );
}

void Interface::cancelInteraction()
{
    dragging = false;
    rotatingCamera = false;

    controls.hovered = Control::None;
    controls.pressed = Control::None;

    gridSettings.clearFocus();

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

    if (mousePressed &&
        !previousMousePressed)
    {
        controls.pressed =
            controls.hovered;

        if (controls.pressed != Control::GridX &&
            controls.pressed != Control::GridY &&
            controls.pressed != Control::GridZ &&
            controls.pressed != Control::GridApply)
        {
            gridSettings.clearFocus();
        }

        if (controls.pressed ==
            Control::DragHandle)
        {
            dragging = true;
        }
        else if (
            controls.pressed == Control::None &&
            layout.main.contains(mouseX, mouseY))
        {
            rotatingCamera = true;

            previousMouseX = mouseX;
            previousMouseY = mouseY;
        }
    }

    if (dragging && mousePressed)
    {
        sidePanel.setPosition(
            mouseX < width / 2.0
            ? SidePosition::Left
            : SidePosition::Right
        );
    }

    if (rotatingCamera && mousePressed)
    {
        mainPanel.rotateCamera(
            mouseX - previousMouseX,
            mouseY - previousMouseY
        );

        previousMouseX = mouseX;
        previousMouseY = mouseY;
    }

    if (!mousePressed &&
        previousMousePressed)
    {
        if (!dragging &&
            !rotatingCamera &&
            controls.pressed == controls.hovered)
        {
            activateControl(
                controls.pressed
            );
        }

        dragging = false;
        rotatingCamera = false;

        controls.pressed = Control::None;
    }

    const Layout updatedLayout =
        calculateLayout(width, height);

    controls.hovered =
        detectControl(
            updatedLayout,
            mouseX,
            mouseY
        );

    const bool overTextField =
        controls.hovered == Control::GridX ||
        controls.hovered == Control::GridY ||
        controls.hovered == Control::GridZ;

    if (overTextField)
    {
        glfwSetCursor(window, textCursor);
    }
    else if (
        dragging ||
        rotatingCamera ||
        controls.hovered != Control::None)
    {
        glfwSetCursor(window, handCursor);
    }
    else
    {
        glfwSetCursor(window, defaultCursor);
    }

    previousMousePressed = mousePressed;
}

void Interface::scrollCallback(
    GLFWwindow* window,
    double,
    double yOffset)
{
    auto* interface =
        static_cast<Interface*>(
            glfwGetWindowUserPointer(window)
        );

    if (!interface ||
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

    if (!interface->isValidFramebuffer(
        width, height))
    {
        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;

    if (!interface->getMousePosition(
        width,
        height,
        mouseX,
        mouseY))
    {
        return;
    }

    const Layout layout =
        interface->calculateLayout(
            width,
            height
        );

    if (layout.main.contains(mouseX, mouseY) &&
        !interface->dragging)
    {
        interface->mainPanel.zoomCamera(
            yOffset
        );
    }
}

void Interface::characterCallback(
    GLFWwindow* window,
    unsigned int character)
{
    auto* interface =
        static_cast<Interface*>(
            glfwGetWindowUserPointer(window)
        );

    if (!interface)
        return;

    if (interface->tools.selected == Tool::Grid &&
        !interface->sidePanel.isCollapsed())
    {
        interface->gridSettings.insertCharacter(
            character
        );
    }
}

void Interface::keyCallback(
    GLFWwindow* window,
    int key,
    int,
    int action,
    int)
{
    auto* interface =
        static_cast<Interface*>(
            glfwGetWindowUserPointer(window)
        );

    if (!interface)
        return;

    if (action != GLFW_PRESS &&
        action != GLFW_REPEAT)
    {
        return;
    }

    if (key == GLFW_KEY_ESCAPE &&
        action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(
            window,
            GLFW_TRUE
        );

        return;
    }

    if (interface->gridSettings.hasFocus())
    {
        if (key == GLFW_KEY_BACKSPACE)
        {
            interface->gridSettings.backspace();
        }

        if ((key == GLFW_KEY_ENTER ||
             key == GLFW_KEY_KP_ENTER) &&
            action == GLFW_PRESS)
        {
            interface->applyGridSettings();
        }

        return;
    }

    if (key == GLFW_KEY_R &&
        action == GLFW_PRESS)
    {
        interface->mainPanel.resetCamera();
    }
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
    glDisable(GL_DEPTH_TEST);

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
        width,
        height
    );

    bottomPanel.render(
        layout.bottom,
        controls
    );

    sidePanel.render(
        layout.side,
        controls,
        tools,
        gridSettings,
        textRenderer,
        width,
        height
    );

    mainPanel.render(
        layout.main
    );

    glDisable(GL_SCISSOR_TEST);
}