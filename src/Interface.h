#pragma once

#include "Panel.h"

#include "TopPanel.h"
#include "BottomPanel.h"
#include "SidePanel.h"
#include "MainPanel.h"

#include "ToolState.h"

#include "GridSettings.h"
#include "AtomSettings.h"
#include "VisualizationSettings.h"

#include "TextRenderer.h"
#include "AtomicCatalog.h"

#include <cstdint>
#include <string>

struct GLFWwindow;
struct GLFWcursor;

class Interface
{
public:

    Interface(
        GLFWwindow* window,
        const AtomicCatalog& catalog
    );

    ~Interface();

    Interface(const Interface&) = delete;

    Interface& operator=(
        const Interface&
    ) = delete;

    bool initialize();

    bool isValidFramebuffer(
        int width,
        int height
    ) const noexcept;

    void processInput(
        int framebufferWidth,
        int framebufferHeight
    );

    void render(
        int framebufferWidth,
        int framebufferHeight
    ) const;

    void cancelInteraction();

private:

    // ========================================================
    // INTERFACE LAYOUT
    // ========================================================

    struct Layout
    {
        Rect top;
        Rect bottom;
        Rect side;
        Rect main;
    };

    // ========================================================
    // MOUSE INTERACTIONS
    // ========================================================

    enum class MouseInteraction
    {
        None,
        ControlPress,
        AtomMovement,
        PanelDrag,
        CameraRotation,
        CameraPan
    };

    static constexpr double MOVEMENT_INITIAL_DELAY =
        0.35;

    static constexpr double MOVEMENT_REPEAT_INTERVAL =
        0.10;

    // ========================================================
    // EXTERNAL RESOURCES
    // ========================================================

    GLFWwindow* window = nullptr;

    const AtomicCatalog& catalog;

    // ========================================================
    // PANELS
    // ========================================================

    TopPanel topPanel;

    BottomPanel bottomPanel;

    SidePanel sidePanel;

    MainPanel mainPanel;

    // ========================================================
    // TOOL STATE
    // ========================================================

    ToolState tools;

    // ========================================================
    // SETTINGS
    // ========================================================

    GridSettings gridSettings;

    AtomSettings atomSettings;

    VisualizationSettings visualizationSettings;

    // ========================================================
    // GRAPHICAL RESOURCES
    // ========================================================

    TextRenderer textRenderer;

    // ========================================================
    // INPUT STATE
    // ========================================================

    ControlState controls;

    MouseInteraction interaction =
        MouseInteraction::None;

    bool initialized = false;

    bool previousLeftPressed = false;

    bool previousMiddlePressed = false;

    double previousMouseX = 0.0;

    double previousMouseY = 0.0;

    double nextMovementTime = 0.0;

    std::uint64_t pressedInstance = 0;

    // ========================================================
    // CURSORS
    // ========================================================

    GLFWcursor* defaultCursor = nullptr;

    GLFWcursor* handCursor = nullptr;

    GLFWcursor* textCursor = nullptr;

    // ========================================================
    // LAYOUT
    // ========================================================

    Layout calculateLayout(
        int framebufferWidth,
        int framebufferHeight
    ) const;

    Control detectControl(
        const Layout& layout,
        double mouseX,
        double mouseY
    ) const;

    // ========================================================
    // CONTROL ACTIONS
    // ========================================================

    void activateControl(Control control);

    void applyGridSettings();

    void applyAtomSettings();

    bool moveAtomPosition(Control control);

    bool resetAtomPosition();

    bool commitAtomPosition(
        const glm::dvec3& previousPosition
    );

    void deleteSelected();

    // ========================================================
    // SELECTION SYNCHRONIZATION
    // ========================================================

    void synchronizeSelection(
        bool openEditor = false
    );

    void synchronizeVisualizationSpecies() noexcept;

    // ========================================================
    // INPUT MANAGEMENT
    // ========================================================

    void clearFocus();

    void resetMouseInteraction();

    bool getMousePosition(
        int framebufferWidth,
        int framebufferHeight,
        double& mouseX,
        double& mouseY
    ) const;

    // ========================================================
    // CONTROL CLASSIFICATION
    // ========================================================

    static bool isAtomTool(
        Tool tool
    ) noexcept;

    static bool isGridField(
        Control control
    ) noexcept;

    static bool isAtomField(
        Control control
    ) noexcept;

    // ========================================================
    // GLFW CALLBACKS
    // ========================================================

    static void scrollCallback(
        GLFWwindow* window,
        double xOffset,
        double yOffset
    );

    static void characterCallback(
        GLFWwindow* window,
        unsigned int codepoint
    );

    static void keyCallback(
        GLFWwindow* window,
        int key,
        int scancode,
        int action,
        int mods
    );
};