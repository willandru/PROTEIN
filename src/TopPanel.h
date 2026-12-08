#pragma once

#include "Panel.h"

class TopPanel
{
public:
    static constexpr int EXPANDED_HEIGHT = 60;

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