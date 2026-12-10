#pragma once

#include "Panel.h"

#include <algorithm>
#include <cmath>

namespace VisualizationIcons
{
    inline constexpr float PI = 3.14159265358979323846f;

    inline void pixel(
        int x, int y, int size,
        float r, float g, float b
    )
    {
        Panel::renderRectangle(
            {x, y, size, size}, r, g, b
        );
    }

    inline void circle(
        int cx, int cy, int radius,
        float r, float g, float b
    )
    {
        for (int y = -radius; y <= radius; ++y)
        {
            int w = static_cast<int>(
                std::sqrt(radius * radius - y * y)
            );

            Panel::renderRectangle(
                {cx - w, cy + y, 2 * w + 1, 1},
                r, g, b
            );
        }
    }

    inline void ring(
        int cx, int cy,
        float rx, float ry, float rotation,
        float r, float g, float b
    )
    {
        float c = std::cos(rotation);
        float s = std::sin(rotation);

        for (int i = 0; i < 100; ++i)
        {
            float t = 2.0f * PI * i / 100.0f;

            float x = rx * std::cos(t);
            float y = ry * std::sin(t);

            pixel(
                cx + static_cast<int>(x * c - y * s),
                cy + static_cast<int>(x * s + y * c),
                2, r, g, b
            );
        }
    }

    inline void sphere(
        int cx, int cy, int radius,
        float r, float g, float b
    )
    {
        if (radius <= 0)
            return;

        for (int y = -radius; y <= radius; ++y)
        {
            int w = static_cast<int>(
                std::sqrt(radius * radius - y * y)
            );

            float h = static_cast<float>(y) / radius;

            float light = 0.5f + 0.5f *
                std::sqrt(std::max(0.0f, 1.0f - h * h));

            Panel::renderRectangle(
                {cx - w, cy + y, 2 * w + 1, 1},
                r * light,
                g * light,
                b * light
            );
        }

        circle(
            cx - radius / 3,
            cy + radius / 3,
            std::max(2, radius / 5),
            std::min(1.0f, r + 0.2f),
            std::min(1.0f, g + 0.2f),
            std::min(1.0f, b + 0.2f)
        );
    }

    inline void atomicSphere(
        int cx, int cy, int radius
    )
    {
        sphere(
            cx, cy, radius,
            0.48f, 0.67f, 0.88f
        );
    }

    inline void shells(
        int cx, int cy, int radius
    )
    {
        ring(
            cx, cy, radius, radius, 0.0f,
            0.48f, 0.68f, 0.90f
        );

        ring(
            cx, cy, radius * 0.66f, radius * 0.66f,
            0.0f, 0.40f, 0.80f, 0.65f
        );

        ring(
            cx, cy, radius * 0.33f, radius * 0.33f,
            0.0f, 0.90f, 0.68f, 0.35f
        );

        ring(
            cx, cy, radius, radius * 0.28f,
            0.0f, 0.35f, 0.48f, 0.62f
        );

        circle(
            cx, cy, 3,
            0.85f, 0.85f, 0.90f
        );
    }

    inline void subshells(
        int cx, int cy, int radius
    )
    {
        constexpr float colors[4][3] =
        {
            {0.90f, 0.65f, 0.35f},
            {0.40f, 0.65f, 0.95f},
            {0.45f, 0.85f, 0.60f},
            {0.75f, 0.50f, 0.90f}
        };

        for (int i = 0; i < 4; ++i)
        {
            float r = radius * (i + 1) / 4.0f;

            ring(
                cx, cy, r, r, 0.0f,
                colors[i][0],
                colors[i][1],
                colors[i][2]
            );
        }

        circle(
            cx, cy, 2,
            0.85f, 0.85f, 0.90f
        );
    }

    inline void orbitals(
        int cx, int cy, int radius
    )
    {
        int lobe = static_cast<int>(radius * 0.48f);

        int offset = static_cast<int>(
            radius * 0.48f * std::cos(PI / 4.0f)
        );

        sphere(
            cx - offset, cy - offset, lobe,
            0.88f, 0.38f, 0.52f
        );

        sphere(
            cx + offset, cy + offset, lobe,
            0.38f, 0.60f, 0.90f
        );

        circle(
            cx, cy, 2,
            0.90f, 0.90f, 0.90f
        );
    }

    inline void probabilityCloud(
        int cx, int cy, int radius
    )
    {
        constexpr int count = 180;
        constexpr float goldenAngle = 2.39996323f;

        for (int i = 0; i < count; ++i)
        {
            float f = (i + 0.5f) / count;
            float d = radius * std::pow(f, 0.80f);
            float t = i * goldenAngle;
            float light = 1.0f - f * 0.55f;

            pixel(
                cx + static_cast<int>(d * std::cos(t)),
                cy + static_cast<int>(d * std::sin(t)),
                i % 4 == 0 ? 2 : 1,
                0.95f * light,
                0.58f * light,
                0.72f * light
            );
        }

        circle(
            cx, cy, 3,
            0.30f, 0.55f, 1.0f
        );
    }

    inline void totalDensity(
        int cx, int cy, int radius
    )
    {
        sphere(
            cx, cy, radius,
            0.30f, 0.58f, 0.78f
        );

        ring(
            cx, cy,
            radius * 0.95f, radius * 0.30f,
            0.0f, 0.65f, 0.80f, 0.92f
        );

        ring(
            cx, cy,
            radius * 0.45f, radius * 0.95f,
            0.0f, 0.58f, 0.75f, 0.88f
        );

        ring(
            cx, cy,
            radius * 0.75f, radius * 0.95f,
            PI / 3.0f, 0.48f, 0.67f, 0.82f
        );
    }

    inline void render(
        const Rect& bounds,
        int index
    )
    {
        int cx = bounds.centerX();

        int cy = bounds.y + 24 +
                 (bounds.height - 24) / 2;

        int radius = std::min(
            bounds.width / 2 - 10,
            (bounds.height - 24) / 2 - 6
        );

        if (radius < 6)
            return;

        switch (index)
        {
            case 0:
                atomicSphere(cx, cy, radius);
                break;

            case 1:
                shells(cx, cy, radius);
                break;

            case 2:
                subshells(cx, cy, radius);
                break;

            case 3:
                orbitals(cx, cy, radius);
                break;

            case 4:
                probabilityCloud(cx, cy, radius);
                break;

            case 5:
                totalDensity(cx, cy, radius);
                break;
        }
    }
}