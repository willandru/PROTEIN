#include "ElectronicConfiguration.h"

#include <algorithm>
#include <string>
#include <vector>

namespace
{
    using Panel::Color;
    using Panel::TextContext;

    constexpr Color TEXT_COLOR{
        0.90f, 0.90f, 0.90f
    };

    constexpr Color PROTON_COLOR{
        0.40f, 0.65f, 1.00f
    };

    constexpr Color ELECTRON_COLOR{
        1.00f, 0.40f, 0.40f
    };

    constexpr Color ARROW_COLOR{
        0.55f, 0.75f, 1.00f
    };

    std::string elementalSymbol(
        const AtomicSpecies& species
    )
    {
        std::string result;

        for (char character : species.symbol)
        {
            if (character >= 'A' && character <= 'Z')
            {
                if (!result.empty())
                    break;

                result += character;
            }
            else if (
                character >= 'a' &&
                character <= 'z' &&
                !result.empty()
            )
            {
                result += character;
            }
            else if (!result.empty())
            {
                break;
            }
        }

        return result.empty() ? "?" : result;
    }

    std::string chargeLabel(int charge)
    {
        if (charge == 0)
            return {};

        const int magnitude =
            charge > 0 ? charge : -charge;

        return
            (magnitude == 1
                ? std::string{}
                : std::to_string(magnitude)) +
            (charge > 0 ? "+" : "-");
    }

    std::vector<const AtomicSubshell*> orderedSubshells(
        const AtomicSpecies& species
    )
    {
        std::vector<const AtomicSubshell*> result;

        result.reserve(species.subshells.size());

        for (const auto& subshell : species.subshells)
            result.push_back(&subshell);

        std::sort(
            result.begin(),
            result.end(),
            [](const AtomicSubshell* a,
               const AtomicSubshell* b)
            {
                if (a->n != b->n)
                    return a->n < b->n;

                return a->l < b->l;
            }
        );

        return result;
    }
}

void ElectronicConfiguration::renderIdentity(
    const Rect& bounds,
    const AtomicSpecies& species,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
)
{
    if (bounds.width < 150 || bounds.height < 90)
        return;

    const TextContext context{
        text,
        framebufferWidth,
        framebufferHeight,
        bounds
    };

    const Rect tile{
        bounds.x,
        bounds.y,
        100,
        bounds.height
    };

    Panel::renderRectangle(
        tile,
        Color{0.31f, 0.36f, 0.42f}
    );

    Panel::renderRectangle(
        tile.inset(1),
        Color{0.15f, 0.17f, 0.20f}
    );

    const std::string symbol =
        elementalSymbol(species);

    const std::string mass =
        std::to_string(species.massNumber());

    const std::string atomicNumber =
        std::to_string(species.atomicNumber());

    const std::string charge =
        chargeLabel(species.charge());

    constexpr float smallSize = 16.0f;
    constexpr float spacing = 3.0f;

    const float leftWidth = std::max(
        text.measure(mass, smallSize),
        text.measure(atomicNumber, smallSize)
    );

    const float rightWidth =
        text.measure(charge, smallSize);

    const float sideWidth =
        std::max(leftWidth, rightWidth) + spacing;

    const float available =
        tile.width - 2.0f * sideWidth - 10.0f;

    const float symbolSize = Panel::fitText(
        context,
        symbol,
        40.0f,
        available
    );

    if (symbolSize > 0.0f)
    {
        const float symbolWidth =
            text.measure(symbol, symbolSize);

        const float symbolX =
            tile.centerX() - symbolWidth * 0.5f;

        const float baseline =
            tile.centerY() - symbolSize * 0.30f;

        const float upperBaseline =
            baseline + symbolSize * 0.64f;

        const float lowerBaseline =
            baseline - 5.0f;

        Panel::renderText(
            context,
            symbol,
            symbolX,
            baseline,
            symbolSize,
            TEXT_COLOR
        );

        Panel::renderText(
            context,
            mass,
            symbolX - text.measure(mass, smallSize)
                - spacing,
            upperBaseline,
            smallSize,
            TEXT_COLOR
        );

        Panel::renderText(
            context,
            atomicNumber,
            symbolX - text.measure(atomicNumber, smallSize)
                - spacing,
            lowerBaseline,
            smallSize,
            TEXT_COLOR
        );

        if (!charge.empty())
        {
            Panel::renderText(
                context,
                charge,
                symbolX + symbolWidth + spacing,
                upperBaseline,
                smallSize,
                TEXT_COLOR
            );
        }
    }

    const float infoX =
        tile.x + tile.width + 12.0f;

    const float infoWidth =
        bounds.x + bounds.width - infoX;

    const int top =
        bounds.y + bounds.height;

    Panel::renderFittedText(
        context,
        species.name,
        infoX,
        top - 19.0f,
        21.0f,
        infoWidth,
        TEXT_COLOR
    );

    Panel::renderFittedText(
        context,
        "Protons: " + std::to_string(species.protons),
        infoX,
        top - 42.0f,
        17.0f,
        infoWidth,
        PROTON_COLOR
    );

    Panel::renderFittedText(
        context,
        "Neutrons: " + std::to_string(species.neutrons),
        infoX,
        top - 62.0f,
        17.0f,
        infoWidth,
        TEXT_COLOR
    );

    Panel::renderFittedText(
        context,
        "Electrons: " + std::to_string(species.electrons),
        infoX,
        top - 82.0f,
        17.0f,
        infoWidth,
        ELECTRON_COLOR
    );

    Panel::setClip(bounds);
}

void ElectronicConfiguration::renderArrow(
    int x,
    int y,
    int height,
    bool upward
)
{
    if (height < 4)
        return;

    const int headSize =
        std::clamp(height / 4, 1, 4);

    Panel::renderRectangle(
        {x, y, 1, height},
        ARROW_COLOR
    );

    const int tip =
        upward ? y + height - 1 : y;

    for (int i = 1; i <= headSize; ++i)
    {
        const int row =
            upward ? tip - i : tip + i;

        Panel::renderRectangle(
            {x - i, row, 1, 1},
            ARROW_COLOR
        );

        Panel::renderRectangle(
            {x + i, row, 1, 1},
            ARROW_COLOR
        );
    }
}

void ElectronicConfiguration::renderOrbital(
    const Rect& bounds,
    int electrons
)
{
    if (bounds.width < 14 || bounds.height < 14)
        return;

    const float border =
        electrons > 0 ? 0.48f : 0.29f;

    Panel::renderRectangle(
        bounds,
        Color{border, border, border}
    );

    Panel::renderRectangle(
        bounds.inset(1),
        Color{0.16f, 0.16f, 0.18f}
    );

    if (electrons <= 0)
        return;

    const int height = std::min(
        bounds.height - 8,
        bounds.width - 6
    );

    const int y =
        bounds.centerY() - height / 2;

    if (electrons == 1)
    {
        renderArrow(
            bounds.centerX(),
            y,
            height,
            true
        );

        return;
    }

    const int separation =
        std::max(3, bounds.width / 4);

    renderArrow(
        bounds.centerX() - separation,
        y,
        height,
        true
    );

    renderArrow(
        bounds.centerX() + separation,
        y,
        height,
        false
    );
}

void ElectronicConfiguration::render(
    const Rect& bounds,
    const AtomicSpecies& species,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
)
{
    if (bounds.width < 120 || bounds.height < 60)
        return;

    const TextContext context{
        text,
        framebufferWidth,
        framebufferHeight,
        bounds
    };

    const auto subshells =
        orderedSubshells(species);

    const int left = bounds.x + 4;

    const int right =
        bounds.x + bounds.width - 4;

    const int availableWidth = right - left;

    int cursor =
        bounds.y + bounds.height - 22;

    // Electronic configuration.

    Panel::renderFittedText(
        context,
        "Electron configuration",
        static_cast<float>(left),
        static_cast<float>(cursor),
        21.0f,
        static_cast<float>(availableWidth),
        TEXT_COLOR
    );

    cursor -= 32;

    constexpr float baseSize = 23.0f;
    constexpr float exponentSize = 13.0f;

    float x = static_cast<float>(left);

    bool hasElectrons = false;

    for (const auto* subshell : subshells)
    {
        if (subshell->electrons <= 0)
            continue;

        hasElectrons = true;

        const std::string& label =
            subshell->type;

        const std::string occupation =
            std::to_string(subshell->electrons);

        const float baseWidth =
            text.measure(label, baseSize);

        const float exponentWidth =
            text.measure(occupation, exponentSize);

        const float tokenWidth =
            baseWidth + exponentWidth + 10.0f;

        if (x + tokenWidth > right && x > left)
        {
            x = static_cast<float>(left);
            cursor -= 29;
        }

        if (cursor < bounds.y + 4)
        {
            Panel::setClip(bounds);
            return;
        }

        Panel::renderText(
            context,
            label,
            x,
            static_cast<float>(cursor),
            baseSize,
            TEXT_COLOR
        );

        Panel::renderText(
            context,
            occupation,
            x + baseWidth,
            cursor + 12.0f,
            exponentSize,
            TEXT_COLOR
        );

        x += tokenWidth;
    }

    if (!hasElectrons)
    {
        Panel::renderText(
            context,
            "No electrons",
            static_cast<float>(left),
            static_cast<float>(cursor),
            22.0f,
            TEXT_COLOR
        );
    }

    // Orbital occupation diagram.

    cursor -= 18;

    if (cursor - 38 < bounds.y)
    {
        Panel::setClip(bounds);
        return;
    }

    Panel::renderRectangle(
        {left, cursor, availableWidth, 1},
        Color{0.28f, 0.28f, 0.30f}
    );

    cursor -= 26;

    Panel::renderText(
        context,
        "Orbital diagram",
        static_cast<float>(left),
        static_cast<float>(cursor),
        21.0f,
        TEXT_COLOR
    );

    cursor -= 12;

    constexpr int labelWidth = 32;
    constexpr int gap = 4;
    constexpr int rowGap = 7;
    constexpr int maximumBoxSize = 34;
    constexpr int minimumBoxSize = 14;

    int rowCount = 0;

    for (const auto* subshell : subshells)
    {
        if (!subshell->orbital_indices.empty())
            ++rowCount;
    }

    const int availableHeight =
        cursor - bounds.y - 4;

    const int preferredBoxSize = rowCount > 0
        ? std::clamp(
            (availableHeight - rowGap * (rowCount - 1))
                / rowCount,
            minimumBoxSize,
            maximumBoxSize
        )
        : maximumBoxSize;

    for (const auto* subshell : subshells)
    {
        const int count = static_cast<int>(
            subshell->orbital_indices.size()
        );

        if (count == 0)
            continue;

        const int available =
            availableWidth - labelWidth;

        const int boxSize = std::min(
            preferredBoxSize,
            (available - gap * (count - 1)) / count
        );

        if (boxSize < minimumBoxSize)
            continue;

        cursor -= boxSize;

        if (cursor < bounds.y)
            break;

        Panel::renderFittedText(
            context,
            subshell->type,
            static_cast<float>(left),
            cursor + boxSize / 2.0f - 6.0f,
            19.0f,
            labelWidth - 4.0f,
            TEXT_COLOR
        );

        for (int i = 0; i < count; ++i)
        {
            const auto* orbital = species.getOrbital(
                subshell->orbital_indices[i]
            );

            if (!orbital)
                continue;

            const Rect orbitalBounds{
                left + labelWidth + i * (boxSize + gap),
                cursor,
                boxSize,
                boxSize
            };

            renderOrbital(
                orbitalBounds,
                orbital->electrons
            );
        }

        cursor -= rowGap;
    }

    Panel::setClip(bounds);
}