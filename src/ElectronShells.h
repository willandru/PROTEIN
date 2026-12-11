#pragma once

#include "Panel.h"
#include "AtomicSpecies.h"
#include "TextRenderer.h"

class ElectronShells
{
public:
    static void render(
        const Rect& bounds,
        const AtomicSpecies& species,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    );
};