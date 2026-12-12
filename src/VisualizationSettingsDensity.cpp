#include "VisualizationSettings.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

// ============================================================
// DENSITY REPRESENTATION SELECTOR
// ============================================================

void VisualizationSettings::buildDensityRepresentation(
    Layout& layout,
    int& cursor
) const
{
    const Rect row = allocateRow(
        layout,
        cursor,
        DENSITY_CARD_HEIGHT
    );

    constexpr int count = 3;

    const int available =
        row.width - GAP * (count - 1);

    if (available < count)
        return;

    const int width = available / count;

    const int selected =
        static_cast<int>(
            settings.totalDensity.skin
        );

    for (int i = 0; i < count; ++i)
    {
        Item item;

        item.type =
            ItemType::DensityRepresentation;

        item.bounds = {
            row.x + i * (width + GAP),
            row.y,
            i == count - 1
                ? available - width * (count - 1)
                : width,
            row.height
        };

        item.index = i;
        item.selected = selected == i;

        item.action = [i](AtomicRenderSettings& value)
        {
            value.totalDensity.skin =
                static_cast<AtomicTotalDensitySkin>(i);

            value.totalDensity.quality =
                AtomicTotalDensityQuality::High;
        };

        append(layout, std::move(item));
    }
}

// ============================================================
// TOTAL ELECTRONIC DENSITY SETTINGS
// ============================================================

void VisualizationSettings::buildTotalDensity(
    Layout& layout,
    int& cursor
) const
{
    const auto& density = settings.totalDensity;

    addHeading(
        layout,
        cursor,
        "Density representation"
    );

    buildDensityRepresentation(layout, cursor);

    addSeparator(layout, cursor);

    addHeading(
        layout,
        cursor,
        "Appearance"
    );

    addOptions(
        layout,
        cursor,
        "Palette",
        {
            "Thermal",
            "Viridis",
            "Ocean",
            "Plasma",
            "Monochrome",
            "CPK",
            "Custom"
        },
        static_cast<int>(density.palette),
        [](auto& value, int index)
        {
            value.totalDensity.palette =
                static_cast<AtomicTotalDensityPalette>(
                    index
                );
        }
    );

    if (
        density.palette ==
        AtomicTotalDensityPalette::Custom
    )
    {
        addColor(
            layout,
            cursor,
            "Color",
            density.color,
            [](auto& value) -> glm::vec3&
            {
                return value.totalDensity.color;
            }
        );
    }

    addSeparator(layout, cursor);

    switch (density.skin)
    {
        // ====================================================
        // ISOSURFACE
        // ====================================================

        case AtomicTotalDensitySkin::Isosurface:
        {
            const auto& appearance =
                density.isosurface;

            addHeading(
                layout,
                cursor,
                "Isosurface"
            );

            addAdjustment(
                layout,
                cursor,
                "Opacity",
                appearance.opacity,
                0.0f,
                1.0f,
                0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .isosurface.opacity;
                }
            );

            addSwitch(
                layout,
                cursor,
                "Lighting",
                appearance.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.totalDensity
                            .isosurface.lighting;

                    lighting = !lighting;
                }
            );

            break;
        }

        // ====================================================
        // MULTILAYER
        // ====================================================

        case AtomicTotalDensitySkin::Multilayer:
        {
            const auto& appearance =
                density.multilayer;

            addHeading(
                layout,
                cursor,
                "Multilayer"
            );

            addAdjustment(
                layout,
                cursor,
                "Opacity",
                appearance.opacity,
                0.0f,
                1.0f,
                0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .multilayer.opacity;
                }
            );

            addOptions(
                layout,
                cursor,
                "Layers",
                {
                    "2",
                    "3",
                    "4",
                    "5",
                    "6"
                },
                std::clamp(
                    appearance.layers,
                    2,
                    6
                ) - 2,
                [](auto& value, int index)
                {
                    value.totalDensity
                        .multilayer.layers =
                            index + 2;
                }
            );

            addSwitch(
                layout,
                cursor,
                "Lighting",
                appearance.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.totalDensity
                            .multilayer.lighting;

                    lighting = !lighting;
                }
            );

            break;
        }

        // ====================================================
        // CROSS SECTION
        // ====================================================

        case AtomicTotalDensitySkin::CrossSection:
        {
            const auto& appearance =
                density.crossSection;

            addHeading(
                layout,
                cursor,
                "Cross section"
            );

            addOptions(
                layout,
                cursor,
                "Plane",
                {"XY", "XZ", "YZ"},
                static_cast<int>(
                    appearance.plane
                ),
                [](auto& value, int index)
                {
                    value.totalDensity
                        .crossSection.plane =
                            static_cast<
                                AtomicDensitySectionPlane
                            >(index);
                }
            );

            addAdjustment(
                layout,
                cursor,
                "Position",
                appearance.position,
                -1.0f,
                1.0f,
                0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.position;
                }
            );

            addAdjustment(
                layout,
                cursor,
                "Opacity",
                appearance.opacity,
                0.0f,
                1.0f,
                0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.opacity;
                }
            );

            addAdjustment(
                layout,
                cursor,
                "Contrast",
                appearance.contrast,
                0.25f,
                4.0f,
                0.25f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.contrast;
                }
            );

            addSwitch(
                layout,
                cursor,
                "Logarithmic scale",
                appearance.logarithmic,
                [](auto& value)
                {
                    auto& logarithmic =
                        value.totalDensity
                            .crossSection.logarithmic;

                    logarithmic = !logarithmic;
                }
            );

            addSwitch(
                layout,
                cursor,
                "Contours",
                appearance.showContours,
                [](auto& value)
                {
                    auto& contours =
                        value.totalDensity
                            .crossSection.showContours;

                    contours = !contours;
                }
            );

            if (appearance.showContours)
            {
                constexpr std::array<int, 5> counts{
                    4, 8, 12, 16, 24
                };

                int selected = -1;

                for (
                    int i = 0;
                    i < static_cast<int>(counts.size());
                    ++i
                )
                {
                    if (
                        counts[i] ==
                        appearance.contourCount
                    )
                    {
                        selected = i;
                        break;
                    }
                }

                addOptions(
                    layout,
                    cursor,
                    "Contour count",
                    {
                        "4",
                        "8",
                        "12",
                        "16",
                        "24"
                    },
                    selected,
                    [](auto& value, int index)
                    {
                        constexpr std::array<int, 5>
                            options{
                                4, 8, 12, 16, 24
                            };

                        if (
                            index >= 0 &&
                            index <
                                static_cast<int>(
                                    options.size()
                                )
                        )
                        {
                            value.totalDensity
                                .crossSection.contourCount =
                                    options[index];
                        }
                    }
                );
            }

            break;
        }
    }

    addSeparator(layout, cursor);

    addButton(
        layout,
        cursor,
        "Reset representation",
        [](auto& value)
        {
            value.totalDensity.resetCurrentSkin();
        }
    );
}