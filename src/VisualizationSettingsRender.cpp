#include "VisualizationSettings.h"
#include "Symbols.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    float colorChannel(float value) noexcept
    {
        return std::isfinite(value)
            ? std::clamp(value, 0.0f, 1.0f)
            : 0.0f;
    }

    void renderElectronArrow(
        int x,
        int bottom,
        int top,
        bool upward,
        const Panel::Color& color
    )
    {
        Panel::renderLine(
            x,
            bottom,
            x,
            top,
            2,
            color
        );

        const int tip =
            upward ? top : bottom;

        const int base =
            upward ? top - 5 : bottom + 5;

        Panel::renderLine(
            x - 3,
            base,
            x,
            tip,
            2,
            color
        );

        Panel::renderLine(
            x + 3,
            base,
            x,
            tip,
            2,
            color
        );
    }
}

// ============================================================
// ITEM RENDERING
// ============================================================

void VisualizationSettings::renderItem(
    const Item& item,
    const ControlState& controls,
    const Panel::TextContext& context
)
{
    const Rect& rect = item.bounds;

    if (
        rect.width <= 0 ||
        rect.height <= 0
    )
    {
        return;
    }

    switch (item.type)
    {
        case ItemType::Heading:
        {
            Panel::renderFittedText(
                context,
                item.label,
                static_cast<float>(rect.x),
                rect.y + 4.0f,
                22.0f,
                static_cast<float>(rect.width),
                {0.95f, 0.95f, 0.97f}
            );

            break;
        }

        case ItemType::Description:
        {
            Panel::renderFittedText(
                context,
                item.label,
                static_cast<float>(rect.x),
                rect.centerY() - 7.0f,
                17.0f,
                static_cast<float>(rect.width),
                {0.78f, 0.80f, 0.83f}
            );

            break;
        }

        case ItemType::Separator:
        {
            Panel::renderRectangle(
                rect,
                {0.28f, 0.28f, 0.30f}
            );

            break;
        }

        case ItemType::Representation:
        {
            Panel::renderButtonBackground(
                rect,
                item.control,
                controls,
                item.selected
            );

            constexpr std::array<Symbols::Type, 4>
                types{
                    Symbols::Type::AtomicSphere,
                    Symbols::Type::Orbitals,
                    Symbols::Type::ProbabilityCloud,
                    Symbols::Type::TotalDensity
                };

            if (
                item.index >= 0 &&
                item.index <
                    static_cast<int>(types.size())
            )
            {
                const Rect icon{
                    rect.x + 12,
                    rect.y + 24,
                    rect.width - 24,
                    rect.height - 32
                };

                if (
                    icon.width > 0 &&
                    icon.height > 0
                )
                {
                    Symbols::render(
                        icon,
                        types[item.index]
                    );
                }
            }

            Panel::renderCenteredText(
                context,
                rect,
                item.label,
                16.0f,
                rect.y + 6.0f
            );

            break;
        }

        case ItemType::DensityRepresentation:
        {
            Panel::renderButtonBackground(
                rect,
                item.control,
                controls,
                item.selected
            );

            const Rect icon =
                rect.inset(8);

            if (
                icon.width > 0 &&
                icon.height > 0
            )
            {
                Symbols::renderDensityRepresentation(
                    icon,
                    item.index
                );
            }

            break;
        }

        case ItemType::Button:
        {
            Panel::renderButton(
                context,
                rect,
                item.control,
                controls,
                item.label,
                item.selected
            );

            break;
        }

        case ItemType::Switch:
        {
            Panel::renderSwitch(
                rect,
                item.control,
                controls,
                item.selected
            );

            break;
        }

        case ItemType::Value:
        {
            Panel::renderRectangle(
                rect,
                {0.15f, 0.15f, 0.17f}
            );

            Panel::renderCenteredText(
                context,
                rect,
                item.label,
                16.0f,
                rect.centerY() - 7.0f
            );

            break;
        }

        case ItemType::Color:
        {
            Panel::renderRectangle(
                rect,
                {0.40f, 0.40f, 0.43f}
            );

            Panel::renderRectangle(
                rect.inset(2),
                {
                    colorChannel(item.color.r),
                    colorChannel(item.color.g),
                    colorChannel(item.color.b)
                }
            );

            break;
        }

        case ItemType::Orbital:
        {
            Panel::renderButtonBackground(
                rect,
                item.control,
                controls,
                item.selected
            );

            const Panel::Color color =
                item.selected
                    ? Panel::Color{
                        0.92f, 0.94f, 1.0f
                    }
                    : Panel::Color{
                        0.45f, 0.46f, 0.50f
                    };

            const int center = rect.centerX();
            const int bottom = rect.y + 8;

            const int top =
                rect.y + rect.height - 8;

            if (item.electrons >= 1)
            {
                renderElectronArrow(
                    center - 5,
                    bottom,
                    top,
                    true,
                    color
                );
            }

            if (item.electrons >= 2)
            {
                renderElectronArrow(
                    center + 5,
                    bottom,
                    top,
                    false,
                    color
                );
            }

            break;
        }
    }
}

// ============================================================
// SCROLLBAR
// ============================================================

void VisualizationSettings::renderScrollbar(
    const Layout& layout,
    int scroll
)
{
    if (
        layout.maximumScroll <= 0 ||
        layout.viewport.height <= 0 ||
        layout.contentHeight <= 0
    )
    {
        return;
    }

    const Rect track{
        layout.viewport.x +
            layout.viewport.width - 6,
        layout.viewport.y + 4,
        4,
        std::max(
            0,
            layout.viewport.height - 8
        )
    };

    if (track.height <= 0)
        return;

    Panel::renderRectangle(
        track,
        {0.18f, 0.18f, 0.20f}
    );

    const float fraction =
        static_cast<float>(
            layout.viewport.height
        ) /
        static_cast<float>(
            layout.contentHeight
        );

    const int thumbHeight = std::clamp(
        static_cast<int>(
            track.height * fraction
        ),
        std::min(24, track.height),
        track.height
    );

    const float progress =
        static_cast<float>(
            std::clamp(
                scroll,
                0,
                layout.maximumScroll
            )
        ) /
        static_cast<float>(
            layout.maximumScroll
        );

    const int available =
        track.height - thumbHeight;

    const Rect thumb{
        track.x,
        track.y + available -
            static_cast<int>(
                available * progress
            ),
        track.width,
        thumbHeight
    };

    Panel::renderRectangle(
        thumb,
        {0.42f, 0.44f, 0.48f}
    );
}

// ============================================================
// PANEL RENDERING
// ============================================================

void VisualizationSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    lastBounds = bounds;

    const Layout& layout =
        getLayout(bounds);

    if (
        layout.viewport.width <= 0 ||
        layout.viewport.height <= 0
    )
    {
        return;
    }

    const Panel::TextContext context{
        text,
        framebufferWidth,
        framebufferHeight,
        layout.viewport
    };

    Panel::setClip(layout.viewport);

    for (const auto& item : layout.items)
    {
        if (
            !layout.viewport.contains(
                item.bounds
            )
        )
        {
            continue;
        }

        renderItem(
            item,
            controls,
            context
        );
    }

    renderScrollbar(
        layout,
        scrollOffset
    );

    Panel::setClip(bounds);
}