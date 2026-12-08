#pragma once

#include "Panel.h"

#include "TopPanel.h"
#include "BottomPanel.h"
#include "SidePanel.h"
#include "MainPanel.h"

struct GLFWwindow;
struct GLFWcursor;

class Interface
{
public:
    explicit Interface(GLFWwindow* window);

    ~Interface();

    Interface(const Interface&) = delete;
    Interface& operator=(const Interface&) = delete;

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

    ControlState controls;

    bool dragging = false;
    bool previousMousePressed = false;

    GLFWcursor* defaultCursor = nullptr;
    GLFWcursor* handCursor = nullptr;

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

    bool getMousePosition(
        int framebufferWidth,
        int framebufferHeight,
        double& mouseX,
        double& mouseY
    ) const;
};