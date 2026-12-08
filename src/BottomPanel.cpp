#include "BottomPanel.h"

int BottomPanel::getHeight() const
{
    return collapsed
        ? COLLAPSED_SIZE
        : EXPANDED_HEIGHT;
}

void BottomPanel::toggle()
{
    collapsed = !collapsed;
}

Rect BottomPanel::getToggleRect(
    const Rect& bounds) const
{
    return
    {
        bounds.centerX() - BUTTON_SIZE / 2,

        bounds.y + bounds.height
            - BUTTON_SIZE - BUTTON_MARGIN,

        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

void BottomPanel::render(
    const Rect& bounds,
    const ControlState& controls) const
{
    Panel::renderRectangle(
        bounds,
        0.10f,
        0.10f,
        0.10f
    );

    const Direction direction =
        collapsed
        ? Direction::Up
        : Direction::Down;

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::BottomToggle,
        direction,
        controls
    );
}