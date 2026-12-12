#pragma once

#include "Panel.h"

namespace Symbols
{
    enum class Type
    {
        // Interface icons.

        Edit,
        Electronic,

        // Atomic representation icons.

        AtomicSphere,
        Orbitals,
        ProbabilityCloud,
        TotalDensity,

        // Nuclear representation icons.

        Nucleons,
        CompactNucleus,
        LuminousNucleus
    };

    void render(
        const Rect& bounds,
        Type type,
        const Panel::Color& foreground = {
            0.72f, 0.75f, 0.80f
        },
        const Panel::Color& background = {
            0.15f, 0.15f, 0.15f
        }
    );

    void renderChevron(
        const Rect& bounds,
        Direction direction,
        const Panel::Color& color
    );

    void renderVisualization(
        const Rect& bounds,
        int index
    );

    void renderNucleus(
        const Rect& bounds,
        int index
    );

    void renderOrbitalOccupation(
        const Rect& bounds,
        int electrons,
        bool selected
    );
}