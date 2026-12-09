#pragma once

#include "Panel.h"

#include "TopPanel.h"
#include "BottomPanel.h"
#include "SidePanel.h"
#include "MainPanel.h"

#include "ToolState.h"
#include "GridSettings.h"
#include "TextRenderer.h"

struct GLFWwindow;
struct GLFWcursor;

class Interface
{
public:
    explicit Interface(GLFWwindow* window);

    ~Interface();

    Interface(const Interface&) = delete;
    Interface& operator=(const Interface&) = delete;

    bool initialize();

    bool isValidFramebuffer(
        int width,
        int height
    ) const;

    void processInput(
        int width,
        int height
    );

    void render(
        int width,
        int height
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

    GLFWwindow* window;

    TopPanel topPanel;
    BottomPanel bottomPanel;
    SidePanel sidePanel;
    MainPanel mainPanel;

    ToolState tools;

    GridSettings gridSettings;

    TextRenderer textRenderer;

    ControlState controls;

    bool dragging = false;

    bool rotatingCamera = false;

    bool previousMousePressed = false;

    double previousMouseX = 0.0;
    double previousMouseY = 0.0;

    GLFWcursor* defaultCursor = nullptr;
    GLFWcursor* handCursor = nullptr;
    GLFWcursor* textCursor = nullptr;

    Layout calculateLayout(
        int width,
        int height
    ) const;

    Control detectControl(
        const Layout& layout,
        double mouseX,
        double mouseY
    ) const;

    void activateControl(
        Control control
    );

    void applyGridSettings();

    bool getMousePosition(
        int framebufferWidth,
        int framebufferHeight,
        double& mouseX,
        double& mouseY
    ) const;

    static void scrollCallback(
        GLFWwindow* window,
        double xOffset,
        double yOffset
    );

    static void characterCallback(
        GLFWwindow* window,
        unsigned int character
    );

    static void keyCallback(
        GLFWwindow* window,
        int key,
        int scancode,
        int action,
        int mods
    );
};