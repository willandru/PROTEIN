#include "Window.h"
#include "Interface.h"
#include "AtomicCatalog.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

namespace
{
    constexpr const char* DEFAULT_GEOMETRY_PATH =
        "py/data/atomic_geometry.bin";
}

int main()
{
    try
    {
        const std::string atomicDataPath =
            PROTEIN_ATOMIC_DATA_PATH;

#ifdef PROTEIN_ATOMIC_GEOMETRY_PATH

        const std::string geometryPath =
            PROTEIN_ATOMIC_GEOMETRY_PATH;

#else

        const std::string geometryPath =
            DEFAULT_GEOMETRY_PATH;

#endif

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

        Window window;

        if (!window.initialize())
        {
            std::cerr
                << "Window initialization failed.\n";

            return EXIT_FAILURE;
        }

        Interface interface(
            window.getHandle(),
            catalog
        );

        if (!interface.initialize(geometryPath))
        {
            std::cerr
                << "Interface initialization failed.\n"
                << "Geometry path: "
                << geometryPath
                << '\n';

            return EXIT_FAILURE;
        }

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

            if (window.shouldClose())
                break;

            interface.render(
                framebufferWidth,
                framebufferHeight
            );

            window.swapBuffers();
        }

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