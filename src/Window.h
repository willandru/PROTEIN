#pragma once

struct GLFWwindow;

class Window
{
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool initialize();
    bool shouldClose() const;

    void pollEvents() const;
    void swapBuffers() const;
    void waitEvents(double timeout) const;

    void getFramebufferSize(
        int& width,
        int& height
    ) const;

    GLFWwindow* getHandle() const;

private:
    GLFWwindow* handle = nullptr;
    bool glfwInitialized = false;

    void cleanup();

    static void keyCallback(
        GLFWwindow* window,
        int key,
        int scancode,
        int action,
        int mods
    );
};