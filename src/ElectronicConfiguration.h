#pragma once

#include "Panel.h"
#include "AtomicSpecies.h"
#include "TextRenderer.h"

class ElectronicConfiguration
{
public:
    static void renderIdentity(
        const Rect& bounds,
        const AtomicSpecies& species,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    );

    static void render(
        const Rect& bounds,
        const AtomicSpecies& species,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    );

private:
    static void renderOrbital(
        const Rect& bounds,
        int electrons
    );

    static void renderArrow(
        int x,
        int y,
        int height,
        bool upward
    );
};