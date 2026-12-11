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
    Interface& operator=(const Interface&) = delete;

    bool initialize(
        const std::string& geometryPath =
            "py/data/atomic_geometry.bin"
    );

    bool isValidFramebuffer(int width, int height) const;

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
    struct Layout
    {
        Rect top;
        Rect bottom;
        Rect side;
        Rect main;
    };

    enum class MouseInteraction
    {
        None,
        ControlPress,
        AtomMovement,
        PanelDrag,
        CameraRotation,
        CameraPan
    };

    static constexpr double MOVEMENT_INITIAL_DELAY = 0.35;
    static constexpr double MOVEMENT_REPEAT_INTERVAL = 0.10;

    GLFWwindow* window = nullptr;

    TopPanel topPanel;
    BottomPanel bottomPanel;
    SidePanel sidePanel;
    MainPanel mainPanel;

    ToolState tools;

    GridSettings gridSettings;
    AtomSettings atomSettings;
    VisualizationSettings visualizationSettings;

    TextRenderer textRenderer;

    ControlState controls;

    MouseInteraction interaction = MouseInteraction::None;

    bool initialized = false;

    bool previousLeftPressed = false;
    bool previousMiddlePressed = false;

    double previousMouseX = 0.0;
    double previousMouseY = 0.0;
    double nextMovementTime = 0.0;

    std::uint64_t pressedInstance = 0;

    GLFWcursor* defaultCursor = nullptr;
    GLFWcursor* handCursor = nullptr;
    GLFWcursor* textCursor = nullptr;

    // Layout and control detection.

    Layout calculateLayout(int width, int height) const;

    Control detectControl(
        const Layout& layout,
        double mouseX,
        double mouseY
    ) const;

    // Actions and scene coordination.

    void activateControl(Control control);

    void applyGridSettings();
    void applyAtomSettings();

    bool moveAtomPosition(Control control);
    bool resetAtomPosition();

    bool commitAtomPosition(
        const glm::dvec3& previousPosition
    );

    void deleteSelected();

    void synchronizeSelection(bool openEditor = false);

    // Input management.

    void clearFocus();
    void resetMouseInteraction();

    bool getMousePosition(
        int framebufferWidth,
        int framebufferHeight,
        double& mouseX,
        double& mouseY
    ) const;

    static bool isAtomTool(Tool tool) noexcept;
    static bool isGridField(Control control) noexcept;
    static bool isAtomField(Control control) noexcept;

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