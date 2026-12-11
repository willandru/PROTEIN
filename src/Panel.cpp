#include "Panel.h"
#include "TextRenderer.h"
#include "Symbols.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

int Rect::centerX() const
{
    return x + width / 2;
}

int Rect::centerY() const
{
    return y + height / 2;
}

bool Rect::contains(double px, double py) const
{
    return width > 0 && height > 0 &&
           px >= x && py >= y &&
           px < x + width &&
           py < y + height;
}

bool Rect::contains(const Rect& other) const
{
    return width > 0 && height > 0 &&
           other.width > 0 &&
           other.height > 0 &&
           other.x >= x &&
           other.y >= y &&
           other.x + other.width <= x + width &&
           other.y + other.height <= y + height;
}

Rect Rect::inset(int margin) const
{
    margin = std::max(0, margin);

    return {
        x + margin,
        y + margin,
        std::max(0, width - 2 * margin),
        std::max(0, height - 2 * margin)
    };
}

void Panel::setClip(const Rect& bounds)
{
    glScissor(
        bounds.x,
        bounds.y,
        std::max(0, bounds.width),
        std::max(0, bounds.height)
    );
}

void Panel::renderRectangle(
    const Rect& bounds,
    float r,
    float g,
    float b
)
{
    if (bounds.width <= 0 || bounds.height <= 0)
        return;

    setClip(bounds);

    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Panel::renderRectangle(
    const Rect& bounds,
    const Color& color
)
{
    renderRectangle(bounds, color.r, color.g, color.b);
}

void Panel::renderLine(
    int x0, int y0,
    int x1, int y1,
    int thickness,
    const Color& color
)
{
    if (thickness <= 0)
        return;

    if (y0 == y1)
    {
        renderRectangle({
            std::min(x0, x1),
            y0 - thickness / 2,
            std::abs(x1 - x0) + 1,
            thickness
        }, color);

        return;
    }

    if (x0 == x1)
    {
        renderRectangle({
            x0 - thickness / 2,
            std::min(y0, y1),
            thickness,
            std::abs(y1 - y0) + 1
        }, color);

        return;
    }

    const int dx = std::abs(x1 - x0);
    const int dy = -std::abs(y1 - y0);

    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;

    int error = dx + dy;

    while (true)
    {
        renderRectangle({
            x0 - thickness / 2,
            y0 - thickness / 2,
            thickness,
            thickness
        }, color);

        if (x0 == x1 && y0 == y1)
            break;

        const int doubled = 2 * error;

        if (doubled >= dy)
        {
            error += dy;
            x0 += sx;
        }

        if (doubled <= dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

void Panel::renderDisc(
    int centerX,
    int centerY,
    int radius,
    const Color& color
)
{
    if (radius < 0)
        return;

    const double squared =
        static_cast<double>(radius) * radius;

    for (int y = -radius; y <= radius; ++y)
    {
        const int extent = static_cast<int>(
            std::sqrt(squared - double(y) * y)
        );

        renderRectangle({
            centerX - extent,
            centerY + y,
            2 * extent + 1,
            1
        }, color);
    }
}

void Panel::renderEllipse(
    int centerX,
    int centerY,
    float radiusX,
    float radiusY,
    float rotation,
    const Color& color,
    int thickness
)
{
    if (radiusX <= 0.0f ||
        radiusY <= 0.0f ||
        thickness <= 0)
        return;

    constexpr float PI = 3.14159265358979323846f;
    constexpr int segments = 100;

    const float c = std::cos(rotation);
    const float s = std::sin(rotation);

    for (int i = 0; i < segments; ++i)
    {
        const float angle = 2.0f * PI * i / segments;

        const float x = radiusX * std::cos(angle);
        const float y = radiusY * std::sin(angle);

        renderRectangle({
            centerX + static_cast<int>(x * c - y * s),
            centerY + static_cast<int>(x * s + y * c),
            thickness,
            thickness
        }, color);
    }
}

void Panel::renderSphere(
    int centerX,
    int centerY,
    int radius,
    const Color& color
)
{
    if (radius <= 0)
        return;

    for (int y = -radius; y <= radius; ++y)
    {
        const float h = static_cast<float>(y) / radius;

        const float profile = std::sqrt(
            std::max(0.0f, 1.0f - h * h)
        );

        const int extent =
            static_cast<int>(radius * profile);

        const float light = 0.5f + 0.5f * profile;

        renderRectangle({
            centerX - extent,
            centerY + y,
            2 * extent + 1,
            1
        }, {
            color.r * light,
            color.g * light,
            color.b * light
        });
    }

    renderDisc(
        centerX - radius / 3,
        centerY + radius / 3,
        std::max(2, radius / 5),
        {
            std::min(1.0f, color.r + 0.2f),
            std::min(1.0f, color.g + 0.2f),
            std::min(1.0f, color.b + 0.2f)
        }
    );
}

void Panel::renderText(
    const TextContext& context,
    const std::string& value,
    float x,
    float y,
    float size,
    const Color& color
)
{
    if (value.empty() || size <= 0.0f)
        return;

    setClip(context.clip);

    context.renderer.render(
        value, x, y, size,
        context.framebufferWidth,
        context.framebufferHeight,
        color.r, color.g, color.b
    );
}

float Panel::fitText(
    const TextContext& context,
    const std::string& value,
    float size,
    float availableWidth
)
{
    if (size <= 0.0f || availableWidth <= 0.0f)
        return 0.0f;

    const float measured =
        context.renderer.measure(value, size);

    return measured > availableWidth
        ? size * availableWidth / measured
        : size;
}

void Panel::renderFittedText(
    const TextContext& context,
    const std::string& value,
    float x,
    float y,
    float size,
    float availableWidth,
    const Color& color
)
{
    size = fitText(context, value, size, availableWidth);

    renderText(context, value, x, y, size, color);
}

void Panel::renderCenteredText(
    const TextContext& context,
    const Rect& bounds,
    const std::string& value,
    float size,
    float baseline,
    const Color& color
)
{
    size = fitText(
        context, value, size,
        static_cast<float>(bounds.width - 8)
    );

    if (size <= 0.0f)
        return;

    const float width =
        context.renderer.measure(value, size);

    renderText(
        context, value,
        bounds.centerX() - width * 0.5f,
        baseline, size, color
    );
}

Panel::Color Panel::renderButtonBackground(
    const Rect& bounds,
    Control control,
    const ControlState& state,
    bool selected,
    const ButtonStyle& style
)
{
    const float shade =
        state.pressed == control ? style.pressedShade :
        state.hovered == control ? style.hoveredShade :
        selected ? style.selectedShade :
        style.normalShade;

    const Color background{
        shade,
        shade,
        shade + (selected ? style.selectedBlue : 0.0f)
    };

    const int border = selected
        ? style.selectedBorderWidth
        : style.borderWidth;

    renderRectangle(
        bounds,
        selected ? style.selectedBorder : style.border
    );

    renderRectangle(bounds.inset(border), background);

    return background;
}

void Panel::renderButton(
    const TextContext& context,
    const Rect& bounds,
    Control control,
    const ControlState& state,
    const std::string& label,
    bool selected,
    const ButtonStyle& style
)
{
    if (!context.clip.contains(bounds))
        return;

    renderButtonBackground(
        bounds, control, state, selected, style
    );

    renderCenteredText(
        context, bounds, label,
        style.fontSize,
        bounds.centerY() - style.baselineOffset,
        style.text
    );
}

void Panel::renderField(
    const TextContext& context,
    const Rect& bounds,
    Control control,
    const ControlState& state,
    const std::string& value,
    bool active,
    bool centered
)
{
    if (!context.clip.contains(bounds))
        return;

    const float border =
        active ? 0.60f :
        state.hovered == control ? 0.40f :
        0.27f;

    renderRectangle(bounds, border, border, border);

    const Rect interior = bounds.inset(1);

    if (interior.width <= 0 || interior.height <= 0)
        return;

    renderRectangle(interior, 0.08f, 0.08f, 0.09f);

    const std::string displayed =
        value + (active ? "|" : "");

    constexpr float size = 18.0f;

    const float measured =
        context.renderer.measure(displayed, size);

    const float available =
        static_cast<float>(std::max(0, interior.width - 14));

    const float offset = active
        ? std::max(0.0f, measured - available)
        : 0.0f;

    const float textX = centered && !active
        ? bounds.centerX() - measured * 0.5f
        : bounds.x + 8.0f - offset;

    const TextContext fieldContext{
        context.renderer,
        context.framebufferWidth,
        context.framebufferHeight,
        interior
    };

    renderText(
        fieldContext,
        displayed,
        textX,
        bounds.centerY() - 7.0f,
        size,
        {0.85f, 0.85f, 0.85f}
    );

    setClip(context.clip);
}

float Panel::renderControlBackground(
    const Rect& bounds,
    Control control,
    const ControlState& state
)
{
    if (state.pressed == control)
    {
        renderRectangle(bounds, 0.23f, 0.23f, 0.23f);
        return 0.90f;
    }

    if (state.hovered == control)
    {
        renderRectangle(bounds, 0.18f, 0.18f, 0.18f);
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
    Symbols::renderChevron(
        bounds, direction,
        {brightness, brightness, brightness}
    );
}

void Panel::renderToggleButton(
    const Rect& bounds,
    Control control,
    Direction direction,
    const ControlState& state
)
{
    const float brightness =
        renderControlBackground(bounds, control, state);

    renderChevron(bounds, direction, brightness);
}

void Panel::renderSwitch(
    const Rect& bounds,
    Control control,
    const ControlState& state,
    bool enabled
)
{
    if (bounds.width <= 6 || bounds.height <= 6)
        return;

    const float adjustment =
        state.pressed == control ? -0.05f :
        state.hovered == control ? 0.07f :
        0.0f;

    const Color base = enabled
        ? Color{0.18f, 0.42f, 0.26f}
        : Color{0.25f, 0.25f, 0.25f};

    renderRectangle(bounds, {
        base.r + adjustment,
        base.g + adjustment,
        base.b + adjustment
    });

    constexpr int margin = 3;

    const int size = std::min(
        bounds.height - 2 * margin,
        bounds.width - 2 * margin
    );

    const Rect handle{
        enabled
            ? bounds.x + bounds.width - size - margin
            : bounds.x + margin,
        bounds.centerY() - size / 2,
        size,
        size
    };

    renderRectangle(handle, 0.85f, 0.85f, 0.85f);
}