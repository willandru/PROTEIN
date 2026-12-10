#pragma once

#include "Panel.h"
#include "AtomicScene.h"
#include "TextRenderer.h"

#include <cstdint>
#include <cstddef>

class BottomPanel
{
public:
    static constexpr int EXPANDED_HEIGHT = 240;
    static constexpr int ROW_HEIGHT = 27;

    int getHeight() const;

    bool isCollapsed() const;

    void toggle();

    Rect getToggleRect(const Rect& bounds) const;

    Control detectControl(
        const Rect& bounds,
        const AtomicScene& scene,
        double mouseX,
        double mouseY
    ) const;

    std::uint64_t getRowInstance(
        const Rect& bounds,
        const AtomicScene& scene,
        double mouseX,
        double mouseY
    ) const;

    void scroll(
        double offset,
        const Rect& bounds,
        const AtomicScene& scene
    );

    void revealSelected(
        const Rect& bounds,
        const AtomicScene& scene
    );

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const AtomicScene& scene,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    bool collapsed = false;

    std::size_t firstRow = 0;

    int getVisibleRows(const Rect& bounds) const;

    Rect getEditRect(const Rect& bounds) const;

    Rect getDeleteRect(const Rect& bounds) const;

    Rect getRowRect(
        const Rect& bounds,
        int index
    ) const;
};