#include "Symbols.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace
{
    using Panel::Color;

    constexpr float PI = 3.14159265358979323846f;

    void localRectangle(
        const Rect& bounds,
        int x,
        int y,
        int width,
        int height,
        const Color& color
    )
    {
        const int left =
            bounds.x + x * bounds.width / 20;

        const int bottom =
            bounds.y + y * bounds.height / 20;

        const int right =
            bounds.x + (x + width) * bounds.width / 20;

        const int top =
            bounds.y + (y + height) * bounds.height / 20;

        const Rect rectangle{
            left,
            bottom,
            std::max(1, right - left),
            std::max(1, top - bottom)
        };

        if (bounds.contains(rectangle))
            Panel::renderRectangle(rectangle, color);
    }

    void renderEdit(
        const Rect& bounds,
        const Color& foreground,
        const Color& background
    )
    {
        constexpr std::array<int, 3> sliderY{
            16, 9, 2
        };

        constexpr std::array<int, 3> handleX{
            5, 13, 8
        };

        for (int i = 0; i < 3; ++i)
        {
            const int x = handleX[i];
            const int y = sliderY[i];

            localRectangle(
                bounds, 1, y, 18, 1, foreground
            );

            localRectangle(
                bounds, x, y - 2, 4, 5, foreground
            );

            localRectangle(
                bounds, x + 1, y - 1, 2, 3, background
            );
        }
    }

    void renderElectronic(
        const Rect& bounds,
        const Color& color
    )
    {
        localRectangle(bounds, 0, 0, 20, 1, color);
        localRectangle(bounds, 0, 19, 20, 1, color);
        localRectangle(bounds, 0, 1, 1, 18, color);
        localRectangle(bounds, 19, 1, 1, 18, color);

        constexpr int upwardX = 6;
        constexpr int upwardTip = 15;

        localRectangle(
            bounds, upwardX, 4, 1, 12, color
        );

        for (int i = 0; i <= 3; ++i)
        {
            localRectangle(
                bounds,
                upwardX - i,
                upwardTip - i,
                1, 1, color
            );

            if (i > 0)
            {
                localRectangle(
                    bounds,
                    upwardX + i,
                    upwardTip - i,
                    1, 1, color
                );
            }
        }

        constexpr int downwardX = 13;
        constexpr int downwardTip = 4;

        for (int y = 7; y <= 15; y += 4)
        {
            localRectangle(
                bounds, downwardX, y, 1, 2, color
            );
        }

        for (int i = 0; i <= 3; ++i)
        {
            localRectangle(
                bounds,
                downwardX - i,
                downwardTip + i,
                1, 1, color
            );

            if (i > 0)
            {
                localRectangle(
                    bounds,
                    downwardX + i,
                    downwardTip + i,
                    1, 1, color
                );
            }
        }
    }

    void renderAtomicSphere(
        int cx,
        int cy,
        int radius
    )
    {
        Panel::renderSphere(
            cx, cy, radius,
            {0.48f, 0.67f, 0.88f}
        );
    }

    void renderShells(
        int cx,
        int cy,
        int radius
    )
    {
        Panel::renderEllipse(
            cx, cy, radius, radius, 0.0f,
            {0.48f, 0.68f, 0.90f}, 2
        );

        Panel::renderEllipse(
            cx, cy,
            radius * 0.66f,
            radius * 0.66f,
            0.0f,
            {0.40f, 0.80f, 0.65f}, 2
        );

        Panel::renderEllipse(
            cx, cy,
            radius * 0.33f,
            radius * 0.33f,
            0.0f,
            {0.90f, 0.68f, 0.35f}, 2
        );

        Panel::renderEllipse(
            cx, cy,
            radius,
            radius * 0.28f,
            0.0f,
            {0.35f, 0.48f, 0.62f}, 2
        );

        Panel::renderDisc(
            cx, cy, 3,
            {0.85f, 0.85f, 0.90f}
        );
    }

    void renderSubshells(
        int cx,
        int cy,
        int radius
    )
    {
        constexpr std::array<Color, 4> colors{{
            {0.90f, 0.65f, 0.35f},
            {0.40f, 0.65f, 0.95f},
            {0.45f, 0.85f, 0.60f},
            {0.75f, 0.50f, 0.90f}
        }};

        for (int i = 0; i < 4; ++i)
        {
            const float r =
                radius * (i + 1) / 4.0f;

            Panel::renderEllipse(
                cx, cy, r, r,
                0.0f, colors[i], 2
            );
        }

        Panel::renderDisc(
            cx, cy, 2,
            {0.85f, 0.85f, 0.90f}
        );
    }

    void renderOrbitals(
        int cx,
        int cy,
        int radius
    )
    {
        const int lobe =
            static_cast<int>(radius * 0.48f);

        const int offset = static_cast<int>(
            radius * 0.48f * std::cos(PI / 4.0f)
        );

        Panel::renderSphere(
            cx - offset,
            cy - offset,
            lobe,
            {0.88f, 0.38f, 0.52f}
        );

        Panel::renderSphere(
            cx + offset,
            cy + offset,
            lobe,
            {0.38f, 0.60f, 0.90f}
        );

        Panel::renderDisc(
            cx, cy, 2,
            {0.90f, 0.90f, 0.90f}
        );
    }

    void renderProbabilityCloud(
        int cx,
        int cy,
        int radius
    )
    {
        constexpr int count = 180;
        constexpr float goldenAngle = 2.39996323f;

        for (int i = 0; i < count; ++i)
        {
            const float f = (i + 0.5f) / count;

            const float distance =
                radius * std::pow(f, 0.80f);

            const float angle = i * goldenAngle;
            const float light = 1.0f - f * 0.55f;

            const int size = i % 4 == 0 ? 2 : 1;

            const int x = cx + static_cast<int>(
                distance * std::cos(angle)
            );

            const int y = cy + static_cast<int>(
                distance * std::sin(angle)
            );

            Panel::renderRectangle(
                {x, y, size, size},
                {
                    0.95f * light,
                    0.58f * light,
                    0.72f * light
                }
            );
        }

        Panel::renderDisc(
            cx, cy, 3,
            {0.30f, 0.55f, 1.0f}
        );
    }

    void renderTotalDensity(
        int cx,
        int cy,
        int radius
    )
    {
        Panel::renderSphere(
            cx, cy, radius,
            {0.30f, 0.58f, 0.78f}
        );

        Panel::renderEllipse(
            cx, cy,
            radius * 0.95f,
            radius * 0.30f,
            0.0f,
            {0.65f, 0.80f, 0.92f}, 2
        );

        Panel::renderEllipse(
            cx, cy,
            radius * 0.45f,
            radius * 0.95f,
            0.0f,
            {0.58f, 0.75f, 0.88f}, 2
        );

        Panel::renderEllipse(
            cx, cy,
            radius * 0.75f,
            radius * 0.95f,
            PI / 3.0f,
            {0.48f, 0.67f, 0.82f}, 2
        );
    }
}

void Symbols::render(
    const Rect& bounds,
    Type type,
    const Panel::Color& foreground,
    const Panel::Color& background
)
{
    if (bounds.width <= 0 || bounds.height <= 0)
        return;

    if (type == Type::Edit ||
        type == Type::Electronic)
    {
        const int size =
            std::min(bounds.width, bounds.height);

        if (size < 10)
            return;

        const Rect icon{
            bounds.centerX() - size / 2,
            bounds.centerY() - size / 2,
            size,
            size
        };

        if (type == Type::Edit)
            renderEdit(icon, foreground, background);
        else
            renderElectronic(icon, foreground);

        return;
    }

    const int cx = bounds.centerX();
    const int cy = bounds.centerY();

    const int radius =
        std::min(bounds.width, bounds.height) / 2 - 2;

    if (radius < 6)
        return;

    switch (type)
    {
        case Type::AtomicSphere:
            renderAtomicSphere(cx, cy, radius);
            break;

        case Type::Shells:
            renderShells(cx, cy, radius);
            break;

        case Type::Subshells:
            renderSubshells(cx, cy, radius);
            break;

        case Type::Orbitals:
            renderOrbitals(cx, cy, radius);
            break;

        case Type::ProbabilityCloud:
            renderProbabilityCloud(cx, cy, radius);
            break;

        case Type::TotalDensity:
            renderTotalDensity(cx, cy, radius);
            break;

        default:
            break;
    }
}

void Symbols::renderChevron(
    const Rect& bounds,
    Direction direction,
    const Panel::Color& color
)
{
    if (bounds.width < 2 || bounds.height < 2)
        return;

    constexpr int thickness = 2;

    const int size = std::min(
        5,
        (std::min(bounds.width, bounds.height) - 2) / 2
    );

    if (size <= 0)
        return;

    const int cx = bounds.centerX();
    const int cy = bounds.centerY();

    for (int i = -size; i <= size; ++i)
    {
        const int localX = i;
        const int localY = size / 2 - std::abs(i);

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

        const Rect pixel{
            cx + x - thickness / 2,
            cy + y - thickness / 2,
            thickness,
            thickness
        };

        if (bounds.contains(pixel))
            Panel::renderRectangle(pixel, color);
    }
}

void Symbols::renderVisualization(
    const Rect& bounds,
    int index
)
{
    constexpr std::array<Type, 6> types{
        Type::AtomicSphere,
        Type::Shells,
        Type::Subshells,
        Type::Orbitals,
        Type::ProbabilityCloud,
        Type::TotalDensity
    };

    if (index < 0 ||
        index >= static_cast<int>(types.size()))
        return;

    const int cx = bounds.centerX();

    const int cy = bounds.y + 24 +
        (bounds.height - 24) / 2;

    const int radius = std::min(
        bounds.width / 2 - 10,
        (bounds.height - 24) / 2 - 6
    );

    if (radius < 6)
        return;

    const int size = 2 * (radius + 2);

    render({
        cx - size / 2,
        cy - size / 2,
        size,
        size
    }, types[index]);
}