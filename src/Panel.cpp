#include "Panel.h"

#include <glad/glad.h>

#include <cstdlib>

namespace
{
    constexpr int CHEVRON_SIZE = 5;
    constexpr int CHEVRON_THICKNESS = 2;
}

int Rect::centerX() const
{
    return x + width / 2;
}

int Rect::centerY() const
{
    return y + height / 2;
}

bool Rect::contains(
    double px,
    double py
) const
{
    return width > 0 &&
           height > 0 &&
           px >= x &&
           py >= y &&
           px < x + width &&
           py < y + height;
}

void Panel::renderRectangle(
    const Rect& bounds,
    float r,
    float g,
    float b
)
{
    if (bounds.width <= 0 ||
        bounds.height <= 0)
        return;

    glScissor(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height
    );

    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

float Panel::renderControlBackground(
    const Rect& bounds,
    Control control,
    const ControlState& state
)
{
    if (state.pressed == control)
    {
        renderRectangle(
            bounds,
            0.23f,
            0.23f,
            0.23f
        );

        return 0.90f;
    }

    if (state.hovered == control)
    {
        renderRectangle(
            bounds,
            0.18f,
            0.18f,
            0.18f
        );

        return 0.75f;
    }

    return 0.40f;
}

void Panel::renderChevron(
    const Rect& bounds,
    Direction direction,
    float brightness
)
{
    const int centerX = bounds.centerX();
    const int centerY = bounds.centerY();

    for (int i = -CHEVRON_SIZE;
         i <= CHEVRON_SIZE;
         ++i)
    {
        const int localX = i;

        const int localY =
            CHEVRON_SIZE / 2 - std::abs(i);

        int x = localX;
        int y = localY;

        switch (direction)
        {
            case Direction::Up:
                break;

            case Direction::Down:
                y = -localY;
                break;

            case Direction::Left:
                x = -localY;
                y = localX;
                break;

            case Direction::Right:
                x = localY;
                y = -localX;
                break;
        }

        const Rect pixel
        {
            centerX + x - CHEVRON_THICKNESS / 2,
            centerY + y - CHEVRON_THICKNESS / 2,
            CHEVRON_THICKNESS,
            CHEVRON_THICKNESS
        };

        renderRectangle(
            pixel,
            brightness,
            brightness,
            brightness
        );
    }
}

void Panel::renderToggleButton(
    const Rect& bounds,
    Control control,
    Direction direction,
    const ControlState& state
)
{
    const float brightness =
        renderControlBackground(
            bounds,
            control,
            state
        );

    renderChevron(
        bounds,
        direction,
        brightness
    );
}

void Panel::renderSwitch(
    const Rect& bounds,
    Control control,
    const ControlState& state,
    bool enabled
)
{
    const bool hovered =
        state.hovered == control;

    const bool pressed =
        state.pressed == control;

    const float adjustment =
        pressed ? -0.05f :
        hovered ? 0.07f : 0.0f;

    if (enabled)
    {
        renderRectangle(
            bounds,
            0.18f + adjustment,
            0.42f + adjustment,
            0.26f + adjustment
        );
    }
    else
    {
        renderRectangle(
            bounds,
            0.25f + adjustment,
            0.25f + adjustment,
            0.25f + adjustment
        );
    }

    const int margin = 3;

    const int size =
        bounds.height - 2 * margin;

    const Rect handle
    {
        enabled
            ? bounds.x + bounds.width - size - margin
            : bounds.x + margin,

        bounds.y + margin,
        size,
        size
    };

    renderRectangle(
        handle,
        0.85f,
        0.85f,
        0.85f
    );
}