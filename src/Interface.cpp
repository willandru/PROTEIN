#include "Interface.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

// ============================================================
// CONSTRUCTOR
// ============================================================

Interface::Interface(
    GLFWwindow* window,
    const AtomicCatalog& catalog
)
    : window(window),
      catalog(catalog),
      mainPanel(catalog),
      atomSettings(catalog)
{
}

// ============================================================
// DESTRUCTOR
// ============================================================

Interface::~Interface()
{
    if (
        window &&
        glfwGetWindowUserPointer(window) == this
    )
    {
        glfwSetScrollCallback(
            window,
            nullptr
        );

        glfwSetCharCallback(
            window,
            nullptr
        );

        glfwSetKeyCallback(
            window,
            nullptr
        );

        glfwSetWindowUserPointer(
            window,
            nullptr
        );

        glfwSetCursor(
            window,
            nullptr
        );
    }

    if (defaultCursor)
    {
        glfwDestroyCursor(defaultCursor);

        defaultCursor = nullptr;
    }

    if (handCursor)
    {
        glfwDestroyCursor(handCursor);

        handCursor = nullptr;
    }

    if (textCursor)
    {
        glfwDestroyCursor(textCursor);

        textCursor = nullptr;
    }

    initialized = false;
}

// ============================================================
// INITIALIZATION
// ============================================================

bool Interface::initialize()
{
    if (initialized)
        return true;

    if (!window)
        return false;

    // ========================================================
    // TEXT RENDERER
    // ========================================================

    if (!textRenderer.initialize(PROTEIN_FONT_PATH))
        return false;

    // ========================================================
    // MAIN PANEL
    // ========================================================

    if (!mainPanel.initialize())
        return false;

    // ========================================================
    // GRID SETTINGS
    // ========================================================

    gridSettings.load(
        mainPanel.getGridDimensions()
    );

    gridSettings.loadVisibility(
        mainPanel.getGridVisibility()
    );

    // ========================================================
    // ATOMIC VISUALIZATION SETTINGS
    // ========================================================

    visualizationSettings.load(
        mainPanel.getAtomicRenderSettings()
    );

    visualizationSettings.resetScroll();

    synchronizeVisualizationSpecies();

    // ========================================================
    // CURSOR RESOURCES
    // ========================================================

    defaultCursor = glfwCreateStandardCursor(
        GLFW_ARROW_CURSOR
    );

    handCursor = glfwCreateStandardCursor(
        GLFW_HAND_CURSOR
    );

    textCursor = glfwCreateStandardCursor(
        GLFW_IBEAM_CURSOR
    );

    // ========================================================
    // INITIAL MOUSE STATE
    // ========================================================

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

    // ========================================================
    // GLFW CALLBACK REGISTRATION
    // ========================================================

    glfwSetWindowUserPointer(
        window,
        this
    );

    glfwSetScrollCallback(
        window,
        Interface::scrollCallback
    );

    glfwSetCharCallback(
        window,
        Interface::characterCallback
    );

    glfwSetKeyCallback(
        window,
        Interface::keyCallback
    );

    // ========================================================
    // INITIAL CONTROL STATE
    // ========================================================

    controls.hovered = Control::None;
    controls.pressed = Control::None;

    interaction = MouseInteraction::None;

    pressedInstance = 0;
    nextMovementTime = 0.0;

    glfwSetCursor(
        window,
        defaultCursor
    );

    initialized = true;

    return true;
}
// ============================================================
// VISUALIZATION SPECIES SYNCHRONIZATION
// ============================================================

void Interface::synchronizeVisualizationSpecies() noexcept
{
    const auto* instance =
        mainPanel.getScene().getSelectedAtom();

    if (!instance)
    {
        visualizationSettings.setSpecies(
            nullptr
        );

        return;
    }

    const AtomicSpecies* species =
        catalog.findById(
            instance->species_id
        );

    visualizationSettings.setSpecies(
        species
    );
}

// ============================================================
// INTERFACE RENDERING
// ============================================================

void Interface::render(
    int framebufferWidth,
    int framebufferHeight
) const
{
    if (!initialized)
        return;

    if (
        !isValidFramebuffer(
            framebufferWidth,
            framebufferHeight
        )
    )
    {
        return;
    }

    const Layout layout =
        calculateLayout(
            framebufferWidth,
            framebufferHeight
        );

    // ========================================================
    // FRAMEBUFFER INITIALIZATION
    // ========================================================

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

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glEnable(GL_SCISSOR_TEST);

    // ========================================================
    // TOP PANEL
    // ========================================================

    topPanel.render(
        layout.top,
        controls,
        tools,
        textRenderer,
        framebufferWidth,
        framebufferHeight
    );

    // ========================================================
    // BOTTOM PANEL
    // ========================================================

    bottomPanel.render(
        layout.bottom,
        controls,
        mainPanel.getScene(),
        textRenderer,
        framebufferWidth,
        framebufferHeight
    );

    // ========================================================
    // SIDE PANEL
    // ========================================================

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

    // ========================================================
    // MAIN PANEL
    // ========================================================

    mainPanel.render(
        layout.main
    );

    // ========================================================
    // RESTORE FRAMEBUFFER STATE
    // ========================================================

    glDisable(GL_SCISSOR_TEST);

    glViewport(
        0,
        0,
        framebufferWidth,
        framebufferHeight
    );
}