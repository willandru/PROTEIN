#include "TopPanel.h"

int TopPanel::getHeight() const
{
    return collapsed
        ? COLLAPSED_SIZE
        : EXPANDED_HEIGHT;
}

void TopPanel::toggle()
{
    collapsed = !collapsed;
}

Rect TopPanel::getToggleRect(
    const Rect& bounds) const
{
    return
    {
        bounds.x + bounds.width
            - BUTTON_SIZE - BUTTON_MARGIN,

        bounds.y + bounds.height
            - BUTTON_SIZE - BUTTON_MARGIN,

        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

void TopPanel::render(
    const Rect& bounds,
    const ControlState& controls) const
{
    Panel::renderRectangle(
        bounds,
        0.15f,
        0.15f,
        0.15f
    );

    const Direction direction =
        collapsed
        ? Direction::Down
        : Direction::Up;

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::TopToggle,
        direction,
        controls
    );
}