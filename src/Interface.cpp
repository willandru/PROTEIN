#include "Interface.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>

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
        std::cerr << "Text initialization failed.\n";
        return false;
    }

    if (!mainPanel.initialize(geometryPath))
    {
        std::cerr << "Scene initialization failed.\n";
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

    glfwGetFramebufferSize(window, &width, &height);

    getMousePosition(
        width,
        height,
        previousMouseX,
        previousMouseY
    );

    glfwSetWindowUserPointer(window, this);

    glfwSetScrollCallback(window, scrollCallback);
    glfwSetCharCallback(window, characterCallback);
    glfwSetKeyCallback(window, keyCallback);

    initialized = true;

    return true;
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

    mainPanel.render(layout.main);

    glDisable(GL_SCISSOR_TEST);
}