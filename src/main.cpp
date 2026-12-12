
#include "Window.h"
#include "Interface.h"
#include "AtomicCatalog.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

int main()
{
    try
    {
        // ====================================================
        // ATOMIC DATA PATH
        // ====================================================

        const std::string atomicDataPath =
            PROTEIN_ATOMIC_DATA_PATH;

        // ====================================================
        // ATOMIC CATALOG
        // ====================================================

        AtomicCatalog catalog;

        if (!catalog.load(atomicDataPath))
        {
            std::cerr
                << "Atomic catalog initialization failed.\n"
                << "Path: "
                << atomicDataPath
                << '\n';

            return EXIT_FAILURE;
        }

        if (catalog.isEmpty())
        {
            std::cerr
                << "Atomic catalog is empty.\n";

            return EXIT_FAILURE;
        }

        catalog.printSummary();

        // ====================================================
        // WINDOW
        // ====================================================

        Window window;

        if (!window.initialize())
        {
            std::cerr
                << "Window initialization failed.\n";

            return EXIT_FAILURE;
        }

        // ====================================================
        // INTERFACE
        // ====================================================

        Interface interface(
            window.getHandle(),
            catalog
        );

        if (!interface.initialize())
        {
            std::cerr
                << "Interface initialization failed.\n";

            return EXIT_FAILURE;
        }

        // ====================================================
        // MAIN APPLICATION LOOP
        // ====================================================

        while (!window.shouldClose())
        {
            // ------------------------------------------------
            // EVENTS
            // ------------------------------------------------

            window.pollEvents();

            if (window.shouldClose())
                break;

            // ------------------------------------------------
            // FRAMEBUFFER DIMENSIONS
            // ------------------------------------------------

            int framebufferWidth = 0;
            int framebufferHeight = 0;

            window.getFramebufferSize(
                framebufferWidth,
                framebufferHeight
            );

            // ------------------------------------------------
            // FRAMEBUFFER VALIDATION
            // ------------------------------------------------

            if (!interface.isValidFramebuffer(
                framebufferWidth,
                framebufferHeight
            ))
            {
                interface.cancelInteraction();

                window.waitEvents(0.05);

                continue;
            }

            // ------------------------------------------------
            // INPUT PROCESSING
            // ------------------------------------------------

            interface.processInput(
                framebufferWidth,
                framebufferHeight
            );

            if (window.shouldClose())
                break;

            // ------------------------------------------------
            // RENDERING
            // ------------------------------------------------

            interface.render(
                framebufferWidth,
                framebufferHeight
            );

            // ------------------------------------------------
            // BUFFER SWAP
            // ------------------------------------------------

            window.swapBuffers();
        }

        // ====================================================
        // NORMAL TERMINATION
        // ====================================================

        return EXIT_SUCCESS;
    }
    catch (const std::exception& exception)
    {
        std::cerr
            << "Application error: "
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
    catch (...)
    {
        std::cerr
            << "Unknown application error.\n";

        return EXIT_FAILURE;
    }
}
