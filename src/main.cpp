#include "Window.h"
#include "Interface.h"

int main()
{
    Window window;

    if (!window.initialize())
    {
        return 1;
    }

    Interface interface(
        window.getHandle()
    );

    if (!interface.initialize())
    {
        return 1;
    }

    while (!window.shouldClose())
    {
        window.pollEvents();

        if (window.shouldClose())
        {
            break;
        }

        int width = 0;
        int height = 0;

        window.getFramebufferSize(
            width,
            height
        );

        if (!interface.isValidFramebuffer(
            width,
            height))
        {
            interface.cancelInteraction();

            window.waitEvents(0.05);

            continue;
        }

        interface.processInput(
            width,
            height
        );

        interface.render(
            width,
            height
        );

        window.swapBuffers();
    }

    return 0;
}