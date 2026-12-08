#pragma once

#include "Panel.h"

class BottomPanel
{
public:
    static constexpr int EXPANDED_HEIGHT = 240;

    int getHeight() const;

    void toggle();

    Rect getToggleRect(
        const Rect& bounds
    ) const;

    void render(
        const Rect& bounds,
        const ControlState& controls
    ) const;

private:
    bool collapsed = false;
};