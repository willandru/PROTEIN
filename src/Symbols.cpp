#include "Symbols.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace
{
    using Panel::Color;

    constexpr float PI =
        3.14159265358979323846f;

    constexpr Color POSITIVE_PHASE{
        0.18f, 0.42f, 0.95f
    };

    constexpr Color NEGATIVE_PHASE{
        0.95f, 0.22f, 0.20f
    };

    constexpr Color PROTON_COLOR{
        0.15f, 0.40f, 1.00f
    };

    constexpr Color NEUTRON_COLOR{
        0.95f, 0.95f, 0.95f
    };

    constexpr Color DENSITY_COLOR{
        0.30f, 0.65f, 0.90f
    };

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
            bounds.x +
            (x + width) * bounds.width / 20;

        const int top =
            bounds.y +
            (y + height) * bounds.height / 20;

        const Rect rectangle{
            left,
            bottom,
            std::max(1, right - left),
            std::max(1, top - bottom)
        };

        if (bounds.contains(rectangle))
            Panel::renderRectangle(rectangle, color);
    }

    void renderFrame(
        const Rect& bounds,
        const Color& color,
        int thickness = 1
    )
    {
        if (
            bounds.width < thickness * 2 ||
            bounds.height < thickness * 2
        )
        {
            return;
        }

        Panel::renderRectangle(
            {
                bounds.x,
                bounds.y,
                bounds.width,
                thickness
            },
            color
        );

        Panel::renderRectangle(
            {
                bounds.x,
                bounds.y + bounds.height - thickness,
                bounds.width,
                thickness
            },
            color
        );

        Panel::renderRectangle(
            {
                bounds.x,
                bounds.y,
                thickness,
                bounds.height
            },
            color
        );

        Panel::renderRectangle(
            {
                bounds.x + bounds.width - thickness,
                bounds.y,
                thickness,
                bounds.height
            },
            color
        );
    }

    void renderEllipse(
        int cx,
        int cy,
        float rx,
        float ry,
        float rotation,
        const Color& color,
        int thickness = 1,
        float start = 0.0f,
        float end = 2.0f * PI
    )
    {
        constexpr int segments = 48;

        const float c = std::cos(rotation);
        const float s = std::sin(rotation);

        int previousX = 0;
        int previousY = 0;

        for (int i = 0; i <= segments; ++i)
        {
            const float t =
                start +
                (end - start) *
                static_cast<float>(i) /
                static_cast<float>(segments);

            const float x = rx * std::cos(t);
            const float y = ry * std::sin(t);

            const int px = cx +
                static_cast<int>(
                    std::round(c * x - s * y)
                );

            const int py = cy +
                static_cast<int>(
                    std::round(s * x + c * y)
                );

            if (i > 0)
            {
                Panel::renderLine(
                    previousX,
                    previousY,
                    px,
                    py,
                    thickness,
                    color
                );
            }

            previousX = px;
            previousY = py;
        }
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
                bounds,
                1, y, 18, 1,
                foreground
            );

            localRectangle(
                bounds,
                x, y - 2, 4, 5,
                foreground
            );

            localRectangle(
                bounds,
                x + 1, y - 1, 2, 3,
                background
            );
        }
    }

    void renderSpinArrow(
        const Rect& bounds,
        int centerX,
        bool upward,
        const Color& color
    )
    {
        if (
            bounds.width < 5 ||
            bounds.height < 8
        )
        {
            return;
        }

        const int margin =
            std::max(2, bounds.height / 6);

        const int bottom =
            bounds.y + margin;

        const int top =
            bounds.y + bounds.height - margin - 1;

        if (top <= bottom)
            return;

        const int arrowSize = std::max(
            1,
            std::min(
                bounds.width / 5,
                (top - bottom) / 3
            )
        );

        Panel::renderLine(
            centerX,
            bottom,
            centerX,
            top,
            1,
            color
        );

        const int tip =
            upward ? top : bottom;

        const int base =
            upward
                ? tip - arrowSize
                : tip + arrowSize;

        Panel::renderLine(
            centerX - arrowSize,
            base,
            centerX,
            tip,
            1,
            color
        );

        Panel::renderLine(
            centerX + arrowSize,
            base,
            centerX,
            tip,
            1,
            color
        );
    }

    void renderElectronic(
        const Rect& bounds,
        const Color& foreground,
        const Color& background
    )
    {
        Panel::renderRectangle(
            bounds,
            background
        );

        renderFrame(
            bounds,
            foreground
        );

        renderSpinArrow(
            bounds,
            bounds.x + bounds.width / 3,
            true,
            foreground
        );

        renderSpinArrow(
            bounds,
            bounds.x + bounds.width * 2 / 3,
            false,
            foreground
        );
    }

    void renderAtomicSphere(
        int cx,
        int cy,
        int radius
    )
    {
        Panel::renderSphere(
            cx,
            cy,
            radius,
            {0.48f, 0.67f, 0.88f}
        );
    }

    void renderOrbitals(
        int cx,
        int cy,
        int radius
    )
    {
        const int lobe = std::max(
            2,
            static_cast<int>(radius * 0.48f)
        );

        const int offset =
            static_cast<int>(
                radius * 0.48f *
                std::cos(PI / 4.0f)
            );

        Panel::renderSphere(
            cx - offset,
            cy - offset,
            lobe,
            NEGATIVE_PHASE
        );

        Panel::renderSphere(
            cx + offset,
            cy + offset,
            lobe,
            POSITIVE_PHASE
        );

        Panel::renderDisc(
            cx,
            cy,
            std::max(1, radius / 14),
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

        constexpr float goldenAngle =
            2.39996323f;

        for (int i = 0; i < count; ++i)
        {
            const float fraction =
                (i + 0.5f) /
                static_cast<float>(count);

            const float distance =
                (radius - 1) *
                std::pow(fraction, 0.80f);

            const float angle =
                i * goldenAngle;

            const float light =
                1.0f - fraction * 0.55f;

            const int size =
                i % 4 == 0 ? 2 : 1;

            const int x =
                cx + static_cast<int>(
                    distance * std::cos(angle)
                );

            const int y =
                cy + static_cast<int>(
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
            cx,
            cy,
            std::max(1, radius / 12),
            PROTON_COLOR
        );
    }

    void renderTotalDensity(
        int cx,
        int cy,
        int radius
    )
    {
        constexpr int layers = 16;

        for (int i = layers; i >= 1; --i)
        {
            const float fraction =
                static_cast<float>(i) /
                static_cast<float>(layers);

            const float intensity =
                std::pow(
                    1.0f - fraction,
                    0.65f
                );

            Panel::renderDisc(
                cx,
                cy,
                std::max(
                    1,
                    static_cast<int>(
                        radius * fraction
                    )
                ),
                {
                    0.08f + 0.72f * intensity,
                    0.20f + 0.72f * intensity,
                    0.38f + 0.62f * intensity
                }
            );
        }

        Panel::renderDisc(
            cx,
            cy,
            std::max(1, radius / 12),
            {0.95f, 0.98f, 1.00f}
        );
    }

    // ========================================================
    // DENSITY REPRESENTATION SYMBOLS
    // ========================================================

    void renderDensityIsosurface(
        int cx,
        int cy,
        int radius
    )
    {
        const int r = radius - 2;

        if (r < 4)
            return;

        Panel::renderSphere(
            cx,
            cy,
            r,
            DENSITY_COLOR
        );

        renderEllipse(
            cx,
            cy,
            static_cast<float>(r),
            static_cast<float>(r),
            0.0f,
            {0.65f, 0.85f, 0.98f}
        );
    }

    void renderDensityMultilayer(
        int cx,
        int cy,
        int radius
    )
    {
        constexpr std::array<Color, 4> colors{
            Color{0.13f, 0.29f, 0.47f},
            Color{0.19f, 0.43f, 0.65f},
            Color{0.29f, 0.63f, 0.83f},
            Color{0.64f, 0.87f, 0.97f}
        };

        for (int i = 0; i < 4; ++i)
        {
            const float scale =
                1.0f - 0.21f * i;

            const int r = std::max(
                2,
                static_cast<int>(
                    radius * scale
                )
            );

            Panel::renderDisc(
                cx,
                cy,
                r,
                colors[i]
            );

            renderEllipse(
                cx,
                cy,
                static_cast<float>(r),
                static_cast<float>(r),
                0.0f,
                {0.65f, 0.83f, 0.95f}
            );
        }
    }

    void renderDensityCrossSection(
        int cx,
        int cy,
        int radius
    )
    {
        const float r =
            static_cast<float>(radius - 2);

        if (r < 4.0f)
            return;

        renderEllipse(
            cx,
            cy,
            r,
            r,
            0.0f,
            {0.35f, 0.48f, 0.60f}
        );

        const float angle = PI / 5.0f;

        const float c = std::cos(angle);
        const float s = std::sin(angle);

        const float major = r * 0.94f;
        const float minor = r * 0.48f;

        const int extent =
            static_cast<int>(r);

        for (int y = -extent; y <= extent; ++y)
        {
            for (int x = -extent; x <= extent; ++x)
            {
                const float u =
                    c * x + s * y;

                const float v =
                    -s * x + c * y;

                const float distance =
                    u * u / (major * major) +
                    v * v / (minor * minor);

                if (distance > 1.0f)
                    continue;

                const float intensity =
                    std::exp(-3.5f * distance);

                Panel::renderRectangle(
                    {cx + x, cy + y, 1, 1},
                    {
                        0.08f + 0.82f * intensity,
                        0.22f + 0.75f * intensity,
                        0.42f + 0.58f * intensity
                    }
                );
            }
        }

        for (int i = 1; i <= 3; ++i)
        {
            const float scale =
                static_cast<float>(i) / 4.0f;

            renderEllipse(
                cx,
                cy,
                major * scale,
                minor * scale,
                angle,
                {0.65f, 0.88f, 0.98f}
            );
        }

        renderEllipse(
            cx,
            cy,
            major,
            minor,
            angle,
            {0.48f, 0.75f, 0.92f}
        );
    }

    // ========================================================
    // NUCLEAR SYMBOLS
    // ========================================================

    void renderNucleons(
        int cx,
        int cy,
        int radius
    )
    {
        const int particleRadius =
            std::max(
                2,
                static_cast<int>(
                    radius * 0.36f
                )
            );

        const float distance =
            radius * 0.55f;

        constexpr int particleCount = 6;

        for (int i = 0; i < particleCount; ++i)
        {
            const float angle =
                2.0f * PI *
                static_cast<float>(i) /
                particleCount;

            const int x =
                cx + static_cast<int>(
                    distance * std::cos(angle)
                );

            const int y =
                cy + static_cast<int>(
                    distance * std::sin(angle)
                );

            Panel::renderSphere(
                x,
                y,
                particleRadius,
                i % 2 == 0
                    ? PROTON_COLOR
                    : NEUTRON_COLOR
            );
        }

        Panel::renderSphere(
            cx,
            cy,
            particleRadius,
            PROTON_COLOR
        );
    }

    void renderCompactNucleus(
        int cx,
        int cy,
        int radius
    )
    {
        Panel::renderSphere(
            cx,
            cy,
            std::max(
                2,
                static_cast<int>(
                    radius * 0.80f
                )
            ),
            {0.35f, 0.60f, 0.95f}
        );
    }

    void renderLuminousNucleus(
        int cx,
        int cy,
        int radius
    )
    {
        constexpr int layers = 12;

        for (int i = layers; i >= 1; --i)
        {
            const float fraction =
                static_cast<float>(i) /
                static_cast<float>(layers);

            const float intensity =
                std::exp(
                    -3.5f * fraction * fraction
                );

            Panel::renderDisc(
                cx,
                cy,
                std::max(
                    1,
                    static_cast<int>(
                        radius * fraction
                    )
                ),
                {
                    0.10f + 0.45f * intensity,
                    0.12f + 0.65f * intensity,
                    0.18f + 0.82f * intensity
                }
            );
        }

        Panel::renderSphere(
            cx,
            cy,
            std::max(
                2,
                static_cast<int>(
                    radius * 0.35f
                )
            ),
            {0.75f, 0.88f, 1.00f}
        );
    }

    void renderCardIcon(
        const Rect& bounds,
        Symbols::Type type
    )
    {
        constexpr int labelHeight = 24;

        if (
            bounds.width <= 20 ||
            bounds.height <= labelHeight + 12
        )
        {
            return;
        }

        const int availableHeight =
            bounds.height - labelHeight;

        const int cx = bounds.centerX();

        const int cy =
            bounds.y +
            labelHeight +
            availableHeight / 2;

        const int size = std::min(
            bounds.width - 16,
            availableHeight - 8
        );

        if (size < 16)
            return;

        Symbols::render(
            {
                cx - size / 2,
                cy - size / 2,
                size,
                size
            },
            type
        );
    }
}

// ============================================================
// GENERAL SYMBOL RENDERING
// ============================================================

void Symbols::render(
    const Rect& bounds,
    Type type,
    const Panel::Color& foreground,
    const Panel::Color& background
)
{
    if (
        bounds.width <= 0 ||
        bounds.height <= 0
    )
    {
        return;
    }

    if (
        type == Type::Edit ||
        type == Type::Electronic
    )
    {
        const int size = std::min(
            bounds.width,
            bounds.height
        );

        if (size < 10)
            return;

        const Rect icon{
            bounds.centerX() - size / 2,
            bounds.centerY() - size / 2,
            size,
            size
        };

        if (type == Type::Edit)
        {
            renderEdit(
                icon,
                foreground,
                background
            );
        }
        else
        {
            renderElectronic(
                icon,
                foreground,
                background
            );
        }

        return;
    }

    const int cx = bounds.centerX();
    const int cy = bounds.centerY();

    const int radius =
        std::min(
            bounds.width,
            bounds.height
        ) / 2 - 2;

    if (radius < 6)
        return;

    switch (type)
    {
        case Type::AtomicSphere:

            renderAtomicSphere(cx, cy, radius);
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

        case Type::Nucleons:

            renderNucleons(cx, cy, radius);
            break;

        case Type::CompactNucleus:

            renderCompactNucleus(cx, cy, radius);
            break;

        case Type::LuminousNucleus:

            renderLuminousNucleus(cx, cy, radius);
            break;

        case Type::DensityIsosurface:

            renderDensityIsosurface(cx, cy, radius);
            break;

        case Type::DensityMultilayer:

            renderDensityMultilayer(cx, cy, radius);
            break;

        case Type::DensityCrossSection:

            renderDensityCrossSection(cx, cy, radius);
            break;

        default:

            break;
    }
}

// ============================================================
// NAVIGATION CHEVRONS
// ============================================================

void Symbols::renderChevron(
    const Rect& bounds,
    Direction direction,
    const Panel::Color& color
)
{
    if (
        bounds.width < 2 ||
        bounds.height < 2
    )
    {
        return;
    }

    constexpr int thickness = 2;

    const int size = std::min(
        5,
        (
            std::min(
                bounds.width,
                bounds.height
            ) - 2
        ) / 2
    );

    if (size <= 0)
        return;

    const int cx = bounds.centerX();
    const int cy = bounds.centerY();

    for (int i = -size; i <= size; ++i)
    {
        const int localX = i;

        const int localY =
            size / 2 - std::abs(i);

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

// ============================================================
// ATOMIC REPRESENTATION ICONS
// ============================================================

void Symbols::renderVisualization(
    const Rect& bounds,
    int index
)
{
    constexpr std::array<Type, 4> types{
        Type::AtomicSphere,
        Type::Orbitals,
        Type::ProbabilityCloud,
        Type::TotalDensity
    };

    if (
        index < 0 ||
        index >= static_cast<int>(types.size())
    )
    {
        return;
    }

    renderCardIcon(
        bounds,
        types[index]
    );
}

// ============================================================
// DENSITY REPRESENTATION ICONS
// ============================================================

void Symbols::renderDensityRepresentation(
    const Rect& bounds,
    int index
)
{
    constexpr std::array<Type, 3> types{
        Type::DensityIsosurface,
        Type::DensityMultilayer,
        Type::DensityCrossSection
    };

    if (
        index < 0 ||
        index >= static_cast<int>(types.size())
    )
    {
        return;
    }

    render(
        bounds,
        types[index]
    );
}

// ============================================================
// NUCLEAR REPRESENTATION ICONS
// ============================================================

void Symbols::renderNucleus(
    const Rect& bounds,
    int index
)
{
    constexpr std::array<Type, 3> types{
        Type::Nucleons,
        Type::CompactNucleus,
        Type::LuminousNucleus
    };

    if (
        index < 0 ||
        index >= static_cast<int>(types.size())
    )
    {
        return;
    }

    renderCardIcon(
        bounds,
        types[index]
    );
}

// ============================================================
// INDIVIDUAL ORBITAL OCCUPATION
// ============================================================

void Symbols::renderOrbitalOccupation(
    const Rect& bounds,
    int electrons,
    bool selected
)
{
    if (
        bounds.width < 14 ||
        bounds.height < 14 ||
        electrons < 0 ||
        electrons > 2
    )
    {
        return;
    }

    const Color background =
        selected
            ? Color{0.18f, 0.25f, 0.34f}
            : Color{0.13f, 0.13f, 0.15f};

    const Color border =
        selected
            ? Color{0.40f, 0.65f, 0.90f}
            : Color{0.35f, 0.35f, 0.38f};

    const Color electronColor =
        selected
            ? Color{0.95f, 0.97f, 1.00f}
            : Color{0.58f, 0.60f, 0.65f};

    Panel::renderRectangle(
        bounds,
        background
    );

    renderFrame(
        bounds,
        border,
        selected ? 2 : 1
    );

    const Rect interior =
        bounds.inset(3);

    if (electrons == 1)
    {
        renderSpinArrow(
            interior,
            interior.centerX(),
            true,
            electronColor
        );
    }
    else if (electrons == 2)
    {
        renderSpinArrow(
            interior,
            interior.x + interior.width / 3,
            true,
            electronColor
        );

        renderSpinArrow(
            interior,
            interior.x + interior.width * 2 / 3,
            false,
            electronColor
        );
    }
}