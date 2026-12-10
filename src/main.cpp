#include "Window.h"
#include "Interface.h"
#include "AtomicCatalog.h"

int main()
{
    AtomicCatalog catalog;

    if (!catalog.load(PROTEIN_ATOMIC_DATA_PATH))
        return 1;

    catalog.printSummary();

    Window window;

    if (!window.initialize())
        return 1;

    Interface interface(
        window.getHandle(),
        catalog
    );

    if (!interface.initialize())
        return 1;

    while (!window.shouldClose())
    {
        window.pollEvents();

        if (window.shouldClose())
            break;

        int framebufferWidth = 0;
        int framebufferHeight = 0;

        window.getFramebufferSize(
            framebufferWidth,
            framebufferHeight
        );

        if (!interface.isValidFramebuffer(
            framebufferWidth,
            framebufferHeight
        ))
        {
            interface.cancelInteraction();

            window.waitEvents(0.05);

            continue;
        }

        interface.processInput(
            framebufferWidth,
            framebufferHeight
        );

        interface.render(
            framebufferWidth,
            framebufferHeight
        );

        window.swapBuffers();
    }

    return 0;
}