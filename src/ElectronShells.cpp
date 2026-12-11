#include "ElectronShells.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{
    using Panel::Color;
    using Panel::TextContext;

    constexpr double PI = 3.14159265358979323846;
    constexpr double TWO_PI = 2.0 * PI;

    constexpr Color SHELL_COLOR{
        0.34f, 0.43f, 0.55f
    };

    constexpr Color ELECTRON_COLOR{
        0.95f, 0.30f, 0.30f
    };

    constexpr Color ELECTRON_HIGHLIGHT{
        1.00f, 0.65f, 0.65f
    };

    constexpr Color NUCLEUS_COLOR{
        0.18f, 0.28f, 0.43f
    };

    constexpr Color NUCLEUS_BORDER{
        0.45f, 0.65f, 0.90f
    };

    constexpr Color TEXT_COLOR{
        0.85f, 0.87f, 0.90f
    };

    constexpr Color LABEL_COLOR{
        0.60f, 0.65f, 0.73f
    };

    struct ShellView
    {
        int n;
        int electrons;
    };

    std::string getElementSymbol(
        const AtomicSpecies& species
    )
    {
        const auto& value = species.symbol;

        for (std::size_t i = 0; i < value.size(); ++i)
        {
            const char c = value[i];

            if (c < 'A' || c > 'Z')
                continue;

            std::string symbol(1, c);

            if (i + 1 < value.size())
            {
                const char next = value[i + 1];

                if (next >= 'a' && next <= 'z')
                    symbol += next;
            }

            return symbol;
        }

        return "?";
    }

    std::vector<ShellView> getOrderedShells(
        const AtomicSpecies& species
    )
    {
        std::vector<ShellView> shells;

        shells.reserve(species.shells.size());

        for (const auto& shell : species.shells)
        {
            if (shell.n > 0)
            {
                shells.push_back({
                    shell.n,
                    std::max(0, shell.electrons)
                });
            }
        }

        std::sort(
            shells.begin(),
            shells.end(),
            [](const ShellView& a, const ShellView& b)
            {
                return a.n < b.n;
            }
        );

        return shells;
    }

    void drawDisc(
        int cx,
        int cy,
        int radius,
        const Color& color
    )
    {
        if (radius <= 0)
            return;

        const int squared = radius * radius;

        for (int y = -radius; y <= radius; ++y)
        {
            const int halfWidth = static_cast<int>(
                std::sqrt(squared - y * y)
            );

            Panel::renderRectangle(
                {
                    cx - halfWidth,
                    cy + y,
                    2 * halfWidth + 1,
                    1
                },
                color
            );
        }
    }

    void drawRing(
        int cx,
        int cy,
        int radius,
        const Color& color
    )
    {
        if (radius <= 0)
            return;

        const int outerSquared = radius * radius;

        const int innerRadius = radius - 1;

        const int innerSquared =
            innerRadius * innerRadius;

        for (int y = -radius; y <= radius; ++y)
        {
            const int outer = static_cast<int>(
                std::sqrt(outerSquared - y * y)
            );

            if (std::abs(y) > innerRadius)
            {
                Panel::renderRectangle(
                    {cx - outer, cy + y, 2 * outer + 1, 1},
                    color
                );

                continue;
            }

            const int inner = static_cast<int>(
                std::sqrt(innerSquared - y * y)
            );

            const int thickness = outer - inner;

            if (thickness <= 0)
                continue;

            Panel::renderRectangle(
                {
                    cx - outer,
                    cy + y,
                    thickness,
                    1
                },
                color
            );

            Panel::renderRectangle(
                {
                    cx + inner + 1,
                    cy + y,
                    thickness,
                    1
                },
                color
            );
        }
    }

    void drawElectron(
        int x,
        int y,
        int radius
    )
    {
        drawDisc(
            x,
            y,
            radius,
            ELECTRON_COLOR
        );

        if (radius >= 3)
        {
            Panel::renderRectangle(
                {x - 1, y + 1, 1, 1},
                ELECTRON_HIGHLIGHT
            );
        }
    }

    void drawCenteredText(
        const TextContext& context,
        const TextRenderer& text,
        const std::string& value,
        float centerX,
        float baseline,
        float size,
        float availableWidth,
        const Color& color
    )
    {
        size = Panel::fitText(
            context,
            value,
            size,
            availableWidth
        );

        if (size <= 0.0f)
            return;

        Panel::renderText(
            context,
            value,
            centerX - text.measure(value, size) * 0.5f,
            baseline,
            size,
            color
        );
    }

    void drawShellLabels(
        const TextContext& context,
        const TextRenderer& text,
        const Rect& bounds,
        const std::vector<ShellView>& shells
    )
    {
        if (shells.empty())
        {
            drawCenteredText(
                context,
                text,
                "No electron shells",
                static_cast<float>(bounds.centerX()),
                bounds.y + 12.0f,
                15.0f,
                bounds.width - 8.0f,
                TEXT_COLOR
            );

            return;
        }

        const float columnWidth =
            static_cast<float>(bounds.width - 8) /
            static_cast<float>(shells.size());

        for (std::size_t i = 0; i < shells.size(); ++i)
        {
            const float centerX =
                bounds.x + 4.0f +
                columnWidth * (i + 0.5f);

            const std::string label =
                "n=" + std::to_string(shells[i].n);

            const std::string occupation =
                std::to_string(shells[i].electrons) +
                " e-";

            const float available =
                columnWidth - 4.0f;

            const float size = std::min(
                Panel::fitText(
                    context, label, 15.0f, available
                ),
                Panel::fitText(
                    context, occupation, 15.0f, available
                )
            );

            drawCenteredText(
                context,
                text,
                label,
                centerX,
                bounds.y + 23.0f,
                size,
                available,
                LABEL_COLOR
            );

            drawCenteredText(
                context,
                text,
                occupation,
                centerX,
                bounds.y + 6.0f,
                size,
                available,
                TEXT_COLOR
            );
        }
    }
}

void ElectronShells::render(
    const Rect& bounds,
    const AtomicSpecies& species,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
)
{
    if (bounds.width < 100 || bounds.height < 75)
        return;

    const TextContext context{
        text,
        framebufferWidth,
        framebufferHeight,
        bounds
    };

    const auto shells = getOrderedShells(species);

    const int shellCount =
        static_cast<int>(shells.size());

    const int top = bounds.y + bounds.height;

    Panel::renderFittedText(
        context,
        "Electron shells",
        bounds.x + 4.0f,
        top - 19.0f,
        20.0f,
        bounds.width - 8.0f,
        TEXT_COLOR
    );

    drawShellLabels(
        context,
        text,
        bounds,
        shells
    );

    constexpr int titleHeight = 30;
    constexpr int footerHeight = 42;
    constexpr int margin = 5;

    const int diagramHeight =
        bounds.height - titleHeight - footerHeight;

    const int centerX = bounds.centerX();

    const int centerY =
        bounds.y + footerHeight + diagramHeight / 2;

    const int outerRadius = std::min(
        bounds.width / 2 - margin,
        diagramHeight / 2 - margin
    );

    const int minimumRadius =
        shellCount > 0
            ? 8 + shellCount * 5
            : 8;

    // Keep occupation labels visible even when
    // there is insufficient space for the diagram.

    if (outerRadius < minimumRadius)
    {
        Panel::setClip(bounds);
        return;
    }

    const int nucleusRadius = shellCount > 0
        ? std::clamp(
            outerRadius / 5,
            6,
            std::min(18, outerRadius - shellCount * 5)
        )
        : std::min(18, outerRadius);

    const double shellSpacing = shellCount > 0
        ? static_cast<double>(
            outerRadius - nucleusRadius
          ) / shellCount
        : 0.0;

    const int electronRadius = std::clamp(
        static_cast<int>(shellSpacing / 3.0),
        1,
        3
    );

    // Concentric shell outlines.

    for (int i = 0; i < shellCount; ++i)
    {
        const int radius = static_cast<int>(
            std::lround(
                nucleusRadius +
                shellSpacing * (i + 1)
            )
        );

        drawRing(
            centerX,
            centerY,
            radius,
            SHELL_COLOR
        );
    }

    // Static electron occupation markers.

    for (int i = 0; i < shellCount; ++i)
    {
        const int electrons = shells[i].electrons;

        if (electrons <= 0)
            continue;

        const int radius = static_cast<int>(
            std::lround(
                nucleusRadius +
                shellSpacing * (i + 1)
            )
        );

        const double offset =
            PI * 0.5 + i * PI * 0.25;

        const double angularStep =
            TWO_PI / electrons;

        const int markerRadius = std::clamp(
            static_cast<int>(
                PI * radius / electrons
            ),
            1,
            electronRadius
        );

        for (int j = 0; j < electrons; ++j)
        {
            const double angle =
                offset + angularStep * j;

            const int x = centerX +
                static_cast<int>(
                    std::lround(radius * std::cos(angle))
                );

            const int y = centerY +
                static_cast<int>(
                    std::lround(radius * std::sin(angle))
                );

            drawElectron(
                x,
                y,
                markerRadius
            );
        }
    }

    // Central nucleus.

    drawDisc(
        centerX,
        centerY,
        nucleusRadius,
        NUCLEUS_COLOR
    );

    drawRing(
        centerX,
        centerY,
        nucleusRadius,
        NUCLEUS_BORDER
    );

    const std::string symbol =
        getElementSymbol(species);

    const float symbolSize = Panel::fitText(
        context,
        symbol,
        static_cast<float>(nucleusRadius + 3),
        static_cast<float>(2 * nucleusRadius - 4)
    );

    drawCenteredText(
        context,
        text,
        symbol,
        static_cast<float>(centerX),
        centerY - symbolSize * 0.35f,
        symbolSize,
        static_cast<float>(2 * nucleusRadius - 4),
        Color{0.90f, 0.94f, 1.00f}
    );

    Panel::setClip(bounds);
}