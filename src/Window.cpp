#include "Window.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>

Window::~Window()
{
    cleanup();
}

bool Window::initialize()
{
    if (handle)
    {
        return true;
    }

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }

    glfwInitialized = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();

    if (!monitor)
    {
        cleanup();
        return false;
    }

    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    if (!mode)
    {
        cleanup();
        return false;
    }

    const int width = mode->width;
    const int height = mode->height;
    const int refreshRate = mode->refreshRate;

    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, refreshRate);

    handle = glfwCreateWindow(
        width,
        height,
        "PROTEIN",
        monitor,
        nullptr
    );

    if (!handle)
    {
        std::cerr << "Failed to create window.\n";
        cleanup();
        return false;
    }

    glfwMakeContextCurrent(handle);

    if (!gladLoadGLLoader(
        reinterpret_cast<GLADloadproc>(
            glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD.\n";
        cleanup();
        return false;
    }

    glfwSwapInterval(1);

    glfwSetKeyCallback(handle, keyCallback);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    std::cout
        << "========================================\n"
        << "                PROTEIN\n"
        << "========================================\n\n"
        << "OpenGL: " << glGetString(GL_VERSION) << '\n'
        << "GPU: " << glGetString(GL_RENDERER) << '\n'
        << "Resolution: " << width << " x " << height << '\n'
        << "Refresh rate: " << refreshRate << " Hz\n";

    return true;
}

bool Window::shouldClose() const
{
    return !handle || glfwWindowShouldClose(handle);
}

void Window::pollEvents() const
{
    glfwPollEvents();
}

void Window::swapBuffers() const
{
    glfwSwapBuffers(handle);
}

void Window::waitEvents(double timeout) const
{
    glfwWaitEventsTimeout(timeout);
}

void Window::getFramebufferSize(
    int& width,
    int& height) const
{
    glfwGetFramebufferSize(
        handle,
        &width,
        &height
    );
}

GLFWwindow* Window::getHandle() const
{
    return handle;
}

void Window::keyCallback(
    GLFWwindow* window,
    int key,
    int,
    int action,
    int)
{
    if (key == GLFW_KEY_ESCAPE &&
        action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(
            window,
            GLFW_TRUE
        );
    }
}

void Window::cleanup()
{
    if (handle)
    {
        glfwDestroyWindow(handle);
        handle = nullptr;
    }

    if (glfwInitialized)
    {
        glfwTerminate();
        glfwInitialized = false;
    }
}