#include "VisualizationSettings.h"
#include "Symbols.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <utility>

// ============================================================
// SETTINGS MANAGEMENT
// ============================================================

void VisualizationSettings::load(
    const AtomicRenderSettings& value
)
{
    settings = value;

    if (!AtomicRenderSettings::isValidMode(settings.mode))
        settings.mode = AtomicRenderMode::AtomicSphere;
}

const AtomicRenderSettings&
VisualizationSettings::getSettings() const noexcept
{
    return settings;
}

void VisualizationSettings::setSpecies(
    const AtomicSpecies* value
) noexcept
{
    species = value;
}

bool VisualizationSettings::isVisualizationControl(
    Control control
) noexcept
{
    const int value = static_cast<int>(control);

    return value >= CONTROL_BASE &&
           value < CONTROL_LIMIT;
}

// ============================================================
// FORMATTING
// ============================================================

std::string VisualizationSettings::formatValue(
    float value,
    int precision
)
{
    std::ostringstream stream;

    stream.imbue(std::locale::classic());

    stream << std::fixed
           << std::setprecision(precision)
           << value;

    return stream.str();
}

std::string VisualizationSettings::getSubshellLabel(
    int n,
    int l
)
{
    constexpr std::array<char, 7> names{
        's', 'p', 'd', 'f', 'g', 'h', 'i'
    };

    if (l < 0 || l >= static_cast<int>(names.size()))
        return std::to_string(n) + "?";

    return std::to_string(n) + names[l];
}

// ============================================================
// GENERIC LAYOUT
// ============================================================

Rect VisualizationSettings::getViewport(
    const Rect& bounds
) noexcept
{
    return {
        bounds.x,
        bounds.y,
        bounds.width,
        std::max(0, bounds.height - HEADER_HEIGHT)
    };
}

Rect VisualizationSettings::allocateRow(
    Layout& layout,
    int& cursor,
    int height
)
{
    cursor -= height;

    const Rect result{
        layout.viewport.x + MARGIN,
        cursor,
        std::max(
            0,
            layout.viewport.width - 2 * MARGIN - 6
        ),
        height
    };

    cursor -= GAP;

    return result;
}

void VisualizationSettings::append(
    Layout& layout,
    Item item
)
{
    if (item.action &&
        layout.nextControl < CONTROL_LIMIT)
    {
        item.control = static_cast<Control>(
            layout.nextControl++
        );
    }

    layout.items.push_back(std::move(item));
}

void VisualizationSettings::addHeading(
    Layout& layout,
    int& cursor,
    const std::string& label
)
{
    Item item;

    item.type = ItemType::Heading;
    item.bounds = allocateRow(layout, cursor, 26);
    item.label = label;

    append(layout, std::move(item));
}

void VisualizationSettings::addDescription(
    Layout& layout,
    int& cursor,
    const std::string& label
)
{
    Item item;

    item.type = ItemType::Description;
    item.bounds = allocateRow(layout, cursor, 20);
    item.label = label;

    append(layout, std::move(item));
}

void VisualizationSettings::addSeparator(
    Layout& layout,
    int& cursor
)
{
    cursor -= 4;

    Item item;

    item.type = ItemType::Separator;
    item.bounds = allocateRow(layout, cursor, 1);

    append(layout, std::move(item));

    cursor -= 4;
}

void VisualizationSettings::addButton(
    Layout& layout,
    int& cursor,
    const std::string& label,
    Action action,
    bool selected
)
{
    Item item;

    item.type = ItemType::Button;
    item.bounds = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    item.label = label;
    item.selected = selected;
    item.action = std::move(action);

    append(layout, std::move(item));
}

void VisualizationSettings::addSwitch(
    Layout& layout,
    int& cursor,
    const std::string& label,
    bool value,
    Action action
)
{
    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        row.width - 54,
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item item;

    item.type = ItemType::Switch;

    item.bounds = {
        row.x + row.width - 44,
        row.centerY() - 11,
        44,
        22
    };

    item.selected = value;
    item.action = std::move(action);

    append(layout, std::move(item));
}

void VisualizationSettings::addOptions(
    Layout& layout,
    int& cursor,
    const std::string& label,
    const std::vector<std::string>& options,
    int selected,
    const OptionAction& action
)
{
    if (options.empty())
        return;

    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    const int count = static_cast<int>(options.size());

    const int current = std::clamp(
        selected, 0, count - 1
    );

    const int fieldWidth = row.width / 2;

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        row.width - fieldWidth - GAP,
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item previous;

    previous.type = ItemType::Button;

    previous.bounds = {
        row.x + row.width - fieldWidth,
        row.y,
        24,
        row.height
    };

    previous.label = "<";

    previous.action = [action, current, count](
        AtomicRenderSettings& value
    )
    {
        action(
            value,
            (current + count - 1) % count
        );
    };

    append(layout, std::move(previous));

    Item field;

    field.type = ItemType::Value;

    field.bounds = {
        row.x + row.width - fieldWidth + 24,
        row.y,
        fieldWidth - 48,
        row.height
    };

    field.label = options[current];

    append(layout, std::move(field));

    Item next;

    next.type = ItemType::Button;

    next.bounds = {
        row.x + row.width - 24,
        row.y,
        24,
        row.height
    };

    next.label = ">";

    next.action = [action, current, count](
        AtomicRenderSettings& value
    )
    {
        action(value, (current + 1) % count);
    };

    append(layout, std::move(next));
}

void VisualizationSettings::addAdjustment(
    Layout& layout,
    int& cursor,
    const std::string& label,
    float value,
    float minimum,
    float maximum,
    float step,
    const FloatAccessor& accessor,
    int precision
)
{
    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    constexpr int fieldWidth = 126;

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        row.width - fieldWidth - GAP,
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item decrease;

    decrease.type = ItemType::Button;

    decrease.bounds = {
        row.x + row.width - fieldWidth,
        row.y,
        26,
        row.height
    };

    decrease.label = "-";

    decrease.action = [
        accessor, minimum, maximum, step
    ](AtomicRenderSettings& settings)
    {
        float& current = accessor(settings);

        if (!std::isfinite(current))
            current = minimum;

        current = std::clamp(
            current - step,
            minimum,
            maximum
        );
    };

    append(layout, std::move(decrease));

    Item field;

    field.type = ItemType::Value;

    field.bounds = {
        row.x + row.width - fieldWidth + 26,
        row.y,
        fieldWidth - 52,
        row.height
    };

    field.label = formatValue(value, precision);

    append(layout, std::move(field));

    Item increase;

    increase.type = ItemType::Button;

    increase.bounds = {
        row.x + row.width - 26,
        row.y,
        26,
        row.height
    };

    increase.label = "+";

    increase.action = [
        accessor, minimum, maximum, step
    ](AtomicRenderSettings& settings)
    {
        float& current = accessor(settings);

        if (!std::isfinite(current))
            current = minimum;

        current = std::clamp(
            current + step,
            minimum,
            maximum
        );
    };

    append(layout, std::move(increase));
}

void VisualizationSettings::addColor(
    Layout& layout,
    int& cursor,
    const std::string& label,
    const glm::vec3& color,
    const ColorAccessor& accessor
)
{
    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        row.width - 54,
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item preview;

    preview.type = ItemType::Color;

    preview.bounds = {
        row.x + row.width - 44,
        row.y + 3,
        44,
        row.height - 6
    };

    preview.color = color;

    append(layout, std::move(preview));

    constexpr std::array<const char*, 3> channels{
        "Red", "Green", "Blue"
    };

    for (int i = 0; i < 3; ++i)
    {
        addAdjustment(
            layout,
            cursor,
            channels[i],
            color[i],
            0.0f,
            1.0f,
            0.05f,
            [accessor, i](
                AtomicRenderSettings& value
            ) -> float&
            {
                return accessor(value)[i];
            }
        );
    }
}

// ============================================================
// REPRESENTATION SELECTOR
// ============================================================

void VisualizationSettings::buildRepresentation(
    Layout& layout,
    int& cursor
) const
{
    addHeading(
        layout, cursor, "Atomic visualization"
    );

    constexpr std::array<const char*, 4> labels{
        "Atomic sphere",
        "Orbitals",
        "Probability cloud",
        "Total density"
    };

    constexpr std::array<AtomicRenderMode, 4> modes{
        AtomicRenderMode::AtomicSphere,
        AtomicRenderMode::AtomicOrbitals,
        AtomicRenderMode::ProbabilityCloud,
        AtomicRenderMode::TotalDensity
    };

    for (int rowIndex = 0; rowIndex < 2; ++rowIndex)
    {
        const Rect row = allocateRow(
            layout, cursor, CARD_HEIGHT
        );

        const int width = (row.width - GAP) / 2;

        for (int column = 0; column < 2; ++column)
        {
            const int index = rowIndex * 2 + column;

            Item item;

            item.type = ItemType::Representation;

            item.bounds = {
                row.x + column * (width + GAP),
                row.y,
                width,
                row.height
            };

            item.index = index;
            item.label = labels[index];

            item.selected =
                settings.mode == modes[index];

            const AtomicRenderMode mode = modes[index];

            item.action = [mode](
                AtomicRenderSettings& value
            )
            {
                value.setMode(mode);
            };

            append(layout, std::move(item));
        }
    }

    addSeparator(layout, cursor);
}

// ============================================================
// MODE 1: ATOMIC SPHERE
// ============================================================

void VisualizationSettings::buildSphere(
    Layout& layout,
    int& cursor
) const
{
    const auto& sphere = settings.sphere;

    addHeading(layout, cursor, "Sphere appearance");

    addOptions(
        layout, cursor,
        "Skin",
        {"Classic", "Chemical", "Outline", "Glass"},
        static_cast<int>(sphere.skin),
        [](auto& value, int index)
        {
            value.sphere.skin =
                static_cast<AtomicSphereSkin>(index);
        }
    );

    addOptions(
        layout, cursor,
        "Radius",
        {
            "Mean",
            "RMS",
            "90%",
            "95%",
            "99%",
            "Covalent",
            "vdW"
        },
        static_cast<int>(sphere.radius),
        [](auto& value, int index)
        {
            value.sphere.radius =
                static_cast<AtomicSphereRadius>(index);
        }
    );

    addOptions(
        layout, cursor,
        "Color mode",
        {"CPK", "Procedural", "Custom"},
        static_cast<int>(sphere.colorMode),
        [](auto& value, int index)
        {
            value.sphere.colorMode =
                static_cast<AtomicSphereColorMode>(index);
        }
    );

    addAdjustment(
        layout, cursor,
        "Opacity",
        sphere.opacity,
        0.0f, 1.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.sphere.opacity;
        }
    );

    if (sphere.colorMode ==
        AtomicSphereColorMode::Custom)
    {
        addColor(
            layout, cursor,
            "Sphere color",
            sphere.color,
            [](auto& value) -> glm::vec3&
            {
                return value.sphere.color;
            }
        );
    }
}

// ============================================================
// MODE 2: ATOMIC ORBITALS
// ============================================================

void VisualizationSettings::buildOrbitals(
    Layout& layout,
    int& cursor
) const
{
    const auto& orbitals = settings.orbitals;

    addHeading(layout, cursor, "Orbital appearance");

    addOptions(
        layout, cursor,
        "Skin",
        {"Surface", "Outline", "Wireframe"},
        static_cast<int>(orbitals.skin),
        [](auto& value, int index)
        {
            value.orbitals.skin =
                static_cast<AtomicOrbitalsSkin>(index);
        }
    );

    addOptions(
        layout, cursor,
        "Color mode",
        {"Phase", "Shell", "Subshell", "CPK", "Custom"},
        static_cast<int>(orbitals.colorMode),
        [](auto& value, int index)
        {
            value.orbitals.colorMode =
                static_cast<AtomicOrbitalsColorMode>(index);
        }
    );

    addAdjustment(
        layout, cursor,
        "Opacity",
        orbitals.opacity,
        0.0f, 1.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.orbitals.opacity;
        }
    );

    if (orbitals.skin != AtomicOrbitalsSkin::Surface)
    {
        addAdjustment(
            layout, cursor,
            "Line width",
            orbitals.lineWidth,
            0.5f, 8.0f, 0.5f,
            [](auto& value) -> float&
            {
                return value.orbitals.lineWidth;
            },
            1
        );
    }

    addSwitch(
        layout, cursor,
        "Lighting",
        orbitals.lighting,
        [](auto& value)
        {
            value.orbitals.lighting =
                !value.orbitals.lighting;
        }
    );

    if (orbitals.colorMode ==
        AtomicOrbitalsColorMode::Custom)
    {
        addColor(
            layout, cursor,
            "Orbital color",
            orbitals.color,
            [](auto& value) -> glm::vec3&
            {
                return value.orbitals.color;
            }
        );
    }

    if (orbitals.colorMode ==
        AtomicOrbitalsColorMode::Phase)
    {
        addColor(
            layout, cursor,
            "Positive phase",
            orbitals.palette.positivePhase,
            [](auto& value) -> glm::vec3&
            {
                return value.orbitals.palette.positivePhase;
            }
        );

        addColor(
            layout, cursor,
            "Negative phase",
            orbitals.palette.negativePhase,
            [](auto& value) -> glm::vec3&
            {
                return value.orbitals.palette.negativePhase;
            }
        );
    }

    buildElectronicVisibility(
        layout, cursor, false
    );
}

// ============================================================
// MODE 3: PROBABILITY CLOUD
// ============================================================

void VisualizationSettings::buildProbabilityCloud(
    Layout& layout,
    int& cursor
) const
{
    const auto& cloud = settings.probabilityCloud;

    addHeading(layout, cursor, "Cloud appearance");

    addOptions(
        layout, cursor,
        "Skin",
        {"Quantum", "Nebula", "Energy"},
        static_cast<int>(cloud.skin),
        [](auto& value, int index)
        {
            value.probabilityCloud.skin =
                static_cast<AtomicProbabilityCloudSkin>(
                    index
                );
        }
    );

    if (cloud.skin != AtomicProbabilityCloudSkin::Energy)
    {
        addOptions(
            layout, cursor,
            "Color mode",
            {"Orbital", "Shell", "Subshell", "CPK", "Custom"},
            static_cast<int>(cloud.colorMode),
            [](auto& value, int index)
            {
                value.probabilityCloud.colorMode =
                    static_cast<AtomicProbabilityCloudColorMode>(
                        index
                    );
            }
        );

        if (cloud.colorMode ==
            AtomicProbabilityCloudColorMode::Custom)
        {
            addColor(
                layout, cursor,
                "Cloud color",
                cloud.color,
                [](auto& value) -> glm::vec3&
                {
                    return value.probabilityCloud.color;
                }
            );
        }
    }

    addAdjustment(
        layout, cursor,
        "Sample fraction",
        cloud.sampleFraction,
        0.0f, 1.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.probabilityCloud.sampleFraction;
        }
    );

    const auto pointSize =
        [](AtomicRenderSettings& value) -> float&
    {
        auto& cloud = value.probabilityCloud;

        switch (cloud.skin)
        {
            case AtomicProbabilityCloudSkin::Nebula:
                return cloud.nebula.pointSize;

            case AtomicProbabilityCloudSkin::Energy:
                return cloud.energy.pointSize;

            default:
                return cloud.quantum.pointSize;
        }
    };

    const auto opacity =
        [](AtomicRenderSettings& value) -> float&
    {
        auto& cloud = value.probabilityCloud;

        switch (cloud.skin)
        {
            case AtomicProbabilityCloudSkin::Nebula:
                return cloud.nebula.opacity;

            case AtomicProbabilityCloudSkin::Energy:
                return cloud.energy.opacity;

            default:
                return cloud.quantum.opacity;
        }
    };

    const auto brightness =
        [](AtomicRenderSettings& value) -> float&
    {
        auto& cloud = value.probabilityCloud;

        switch (cloud.skin)
        {
            case AtomicProbabilityCloudSkin::Nebula:
                return cloud.nebula.brightness;

            case AtomicProbabilityCloudSkin::Energy:
                return cloud.energy.brightness;

            default:
                return cloud.quantum.brightness;
        }
    };

    const auto contrast =
        [](AtomicRenderSettings& value) -> float&
    {
        auto& cloud = value.probabilityCloud;

        switch (cloud.skin)
        {
            case AtomicProbabilityCloudSkin::Nebula:
                return cloud.nebula.contrast;

            case AtomicProbabilityCloudSkin::Energy:
                return cloud.energy.contrast;

            default:
                return cloud.quantum.contrast;
        }
    };

    AtomicRenderSettings current = settings;

    addAdjustment(
        layout, cursor,
        "Point size",
        pointSize(current),
        1.0f, 8.0f, 0.5f,
        pointSize, 1
    );

    addAdjustment(
        layout, cursor,
        "Opacity",
        opacity(current),
        0.0f, 1.0f, 0.01f,
        opacity
    );

    addAdjustment(
        layout, cursor,
        "Brightness",
        brightness(current),
        0.0f, 3.0f, 0.1f,
        brightness
    );

    addAdjustment(
        layout, cursor,
        "Contrast",
        contrast(current),
        0.25f, 4.0f, 0.25f,
        contrast
    );

    if (cloud.skin == AtomicProbabilityCloudSkin::Nebula)
    {
        addAdjustment(
            layout, cursor,
            "Glow",
            cloud.nebula.glow,
            0.0f, 1.0f, 0.05f,
            [](auto& value) -> float&
            {
                return value.probabilityCloud.nebula.glow;
            }
        );

        addAdjustment(
            layout, cursor,
            "Halo size",
            cloud.nebula.haloSize,
            1.0f, 6.0f, 0.25f,
            [](auto& value) -> float&
            {
                return value.probabilityCloud.nebula.haloSize;
            }
        );
    }

    if (cloud.skin == AtomicProbabilityCloudSkin::Energy)
    {
        addOptions(
            layout, cursor,
            "Palette",
            {"Thermal", "Plasma", "Viridis", "Ocean"},
            static_cast<int>(cloud.energy.palette),
            [](auto& value, int index)
            {
                value.probabilityCloud.energy.palette =
                    static_cast<AtomicProbabilityCloudPalette>(
                        index
                    );
            }
        );

        addSwitch(
            layout, cursor,
            "Logarithmic",
            cloud.energy.logarithmic,
            [](auto& value)
            {
                auto& logarithmic =
                    value.probabilityCloud.energy.logarithmic;

                logarithmic = !logarithmic;
            }
        );
    }

    addButton(
        layout, cursor,
        "Reset cloud skin",
        [](auto& value)
        {
            value.probabilityCloud.resetCurrentSkin();
        }
    );

    buildElectronicVisibility(
        layout, cursor, true
    );
}

// ============================================================
// MODE 4: TOTAL DENSITY
// ============================================================

void VisualizationSettings::buildTotalDensity(
    Layout& layout,
    int& cursor
) const
{
    const auto& density = settings.totalDensity;

    addHeading(layout, cursor, "Density appearance");

    addOptions(
        layout, cursor,
        "Skin",
        {
            "Isosurface",
            "Multilayer",
            "Volumetric",
            "Cross section"
        },
        static_cast<int>(density.skin),
        [](auto& value, int index)
        {
            value.totalDensity.skin =
                static_cast<AtomicTotalDensitySkin>(index);
        }
    );

    addOptions(
        layout, cursor,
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
                static_cast<AtomicTotalDensityPalette>(index);
        }
    );

    addOptions(
        layout, cursor,
        "Quality",
        {"Low", "Medium", "High", "Ultra"},
        static_cast<int>(density.quality),
        [](auto& value, int index)
        {
            value.totalDensity.quality =
                static_cast<AtomicTotalDensityQuality>(index);
        }
    );

    const int resolution =
        AtomicTotalDensitySettings::getResolution(
            density.quality
        );

    addDescription(
        layout, cursor,
        "Resolution: " +
        std::to_string(resolution) + " x " +
        std::to_string(resolution) + " x " +
        std::to_string(resolution)
    );

    if (density.palette ==
        AtomicTotalDensityPalette::Custom)
    {
        addColor(
            layout, cursor,
            "Density color",
            density.color,
            [](auto& value) -> glm::vec3&
            {
                return value.totalDensity.color;
            }
        );
    }

    switch (density.skin)
    {
        // ----------------------------------------------------
        // ISOSURFACE
        // ----------------------------------------------------

        case AtomicTotalDensitySkin::Isosurface:
        {
            const auto& skin = density.isosurface;

            addAdjustment(
                layout, cursor,
                "Threshold",
                skin.threshold,
                0.000001f, 0.999f, 0.01f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .isosurface.threshold;
                },
                6
            );

            addAdjustment(
                layout, cursor,
                "Opacity",
                skin.opacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .isosurface.opacity;
                }
            );

            addSwitch(
                layout, cursor,
                "Lighting",
                skin.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.totalDensity.isosurface.lighting;

                    lighting = !lighting;
                }
            );

            break;
        }

        // ----------------------------------------------------
        // MULTILAYER
        // ----------------------------------------------------

        case AtomicTotalDensitySkin::Multilayer:
        {
            const auto& skin = density.multilayer;

            addAdjustment(
                layout, cursor,
                "Min threshold",
                skin.minimumThreshold,
                0.000001f,
                std::max(
                    0.000001f,
                    skin.maximumThreshold - 0.001f
                ),
                0.01f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .multilayer.minimumThreshold;
                },
                3
            );

            addAdjustment(
                layout, cursor,
                "Max threshold",
                skin.maximumThreshold,
                std::min(
                    1.0f,
                    skin.minimumThreshold + 0.001f
                ),
                1.0f,
                0.01f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .multilayer.maximumThreshold;
                },
                3
            );

            addAdjustment(
                layout, cursor,
                "Opacity",
                skin.opacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .multilayer.opacity;
                }
            );

            addOptions(
                layout, cursor,
                "Layers",
                {"2", "3", "4", "5", "6", "7", "8"},
                skin.layers - 2,
                [](auto& value, int index)
                {
                    value.totalDensity.multilayer.layers =
                        index + 2;
                }
            );

            addSwitch(
                layout, cursor,
                "Lighting",
                skin.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.totalDensity.multilayer.lighting;

                    lighting = !lighting;
                }
            );

            break;
        }

        // ----------------------------------------------------
        // VOLUMETRIC
        // ----------------------------------------------------

        case AtomicTotalDensitySkin::Volumetric:
        {
            const auto& skin = density.volumetric;

            addAdjustment(
                layout, cursor,
                "Opacity",
                skin.opacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .volumetric.opacity;
                }
            );

            addAdjustment(
                layout, cursor,
                "Contrast",
                skin.contrast,
                0.25f, 4.0f, 0.25f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .volumetric.contrast;
                }
            );

            addAdjustment(
                layout, cursor,
                "Brightness",
                skin.brightness,
                0.0f, 3.0f, 0.1f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .volumetric.brightness;
                }
            );

            addAdjustment(
                layout, cursor,
                "Absorption",
                skin.absorption,
                0.1f, 20.0f, 0.5f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .volumetric.absorption;
                }
            );

            addSwitch(
                layout, cursor,
                "Logarithmic",
                skin.logarithmic,
                [](auto& value)
                {
                    auto& logarithmic =
                        value.totalDensity.volumetric.logarithmic;

                    logarithmic = !logarithmic;
                }
            );

            break;
        }

        // ----------------------------------------------------
        // CROSS SECTION
        // ----------------------------------------------------

        case AtomicTotalDensitySkin::CrossSection:
        {
            const auto& skin = density.crossSection;

            addOptions(
                layout, cursor,
                "Section plane",
                {"XY", "XZ", "YZ"},
                static_cast<int>(skin.plane),
                [](auto& value, int index)
                {
                    value.totalDensity.crossSection.plane =
                        static_cast<AtomicDensitySectionPlane>(
                            index
                        );
                }
            );

            addAdjustment(
                layout, cursor,
                "Position",
                skin.position,
                -1.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.position;
                }
            );

            addAdjustment(
                layout, cursor,
                "Opacity",
                skin.opacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.opacity;
                }
            );

            addAdjustment(
                layout, cursor,
                "Contrast",
                skin.contrast,
                0.25f, 4.0f, 0.25f,
                [](auto& value) -> float&
                {
                    return value.totalDensity
                        .crossSection.contrast;
                }
            );

            addSwitch(
                layout, cursor,
                "Logarithmic",
                skin.logarithmic,
                [](auto& value)
                {
                    auto& logarithmic =
                        value.totalDensity.crossSection.logarithmic;

                    logarithmic = !logarithmic;
                }
            );

            addSwitch(
                layout, cursor,
                "Show contours",
                skin.showContours,
                [](auto& value)
                {
                    auto& contours =
                        value.totalDensity.crossSection.showContours;

                    contours = !contours;
                }
            );

            if (skin.showContours)
            {
                std::vector<std::string> options;

                for (int i = 2; i <= 32; ++i)
                    options.push_back(std::to_string(i));

                addOptions(
                    layout, cursor,
                    "Contour count",
                    options,
                    skin.contourCount - 2,
                    [](auto& value, int index)
                    {
                        value.totalDensity
                            .crossSection.contourCount =
                                index + 2;
                    }
                );
            }

            break;
        }
    }

    addButton(
        layout, cursor,
        "Reset density skin",
        [](auto& value)
        {
            value.totalDensity.resetCurrentSkin();
        }
    );
}

// ============================================================
// ELECTRONIC VISIBILITY
// ============================================================

void VisualizationSettings::buildElectronicVisibility(
    Layout& layout,
    int& cursor,
    bool cloud
) const
{
    addSeparator(layout, cursor);

    addHeading(layout, cursor, "Electronic visibility");

    if (!cloud)
    {
        const auto& visibility =
            settings.orbitals.visibility;

        addSwitch(
            layout, cursor,
            "Occupied orbitals",
            visibility.showOccupied,
            [](auto& value)
            {
                auto& occupied =
                    value.orbitals.visibility.showOccupied;

                occupied = !occupied;
            }
        );

        addSwitch(
            layout, cursor,
            "Vacant orbitals",
            visibility.showVacant,
            [](auto& value)
            {
                auto& vacant =
                    value.orbitals.visibility.showVacant;

                vacant = !vacant;
            }
        );

        if (visibility.showVacant)
        {
            addAdjustment(
                layout, cursor,
                "Vacant opacity factor",
                settings.orbitals.vacantOpacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.orbitals.vacantOpacity;
                }
            );
        }
    }

    if (!species)
    {
        addDescription(
            layout, cursor,
            "Select an atom to inspect its orbitals."
        );

        return;
    }

    addDescription(
        layout, cursor,
        species->symbol
    );

    addButton(
        layout, cursor,
        "Show all orbitals",
        [cloud](auto& value)
        {
            if (cloud)
                value.probabilityCloud.visibility.showAll();
            else
                value.orbitals.visibility.showAll();
        }
    );

    // Store the actual orbital identities rather than
    // manufacturing orbitals not present in the catalog.

    std::vector<std::array<int, 3>> identities;

    for (const auto& orbital : species->orbitals)
    {
        if (cloud && orbital.electrons == 0)
            continue;

        identities.push_back({
            orbital.n,
            orbital.l,
            orbital.index
        });
    }

    addButton(
        layout, cursor,
        "Hide all orbitals",
        [cloud, identities](auto& value)
        {
            if (cloud)
            {
                auto& visibility =
                    value.probabilityCloud.visibility;

                visibility.showAll();

                for (const auto& id : identities)
                {
                    visibility.setOrbitalVisible(
                        id[0], id[1], id[2], false
                    );
                }
            }
            else
            {
                auto& visibility =
                    value.orbitals.visibility;

                visibility.shells.fill(true);
                visibility.subshells.fill(true);

                visibility.hiddenOrbitals.clear();

                for (const auto& id : identities)
                {
                    visibility.setOrbitalVisible(
                        id[0], id[1], id[2], false
                    );
                }
            }
        }
    );

    // Shell and subshell controls use the identities
    // available in the selected atomic species.

    for (int n = 1; n <= 7; ++n)
    {
        std::vector<std::array<int, 3>> shellIds;

        for (const auto& id : identities)
        {
            if (id[0] == n)
                shellIds.push_back(id);
        }

        if (shellIds.empty())
            continue;

        const auto identityVisible =
            [&](int principal, int angular, int index)
        {
            if (cloud)
            {
                const auto& visibility =
                    settings.probabilityCloud.visibility;

                const AtomicCloudOrbitalIdentity id{
                    principal, angular, index
                };

                return visibility.shells[principal - 1] &&
                       visibility.subshells[angular] &&
                       std::find(
                           visibility.hiddenOrbitals.begin(),
                           visibility.hiddenOrbitals.end(),
                           id
                       ) == visibility.hiddenOrbitals.end();
            }

            const auto& visibility =
                settings.orbitals.visibility;

            return visibility.isShellVisible(principal) &&
                   visibility.isSubshellVisible(angular) &&
                   visibility.isOrbitalVisible(
                       principal, angular, index
                   );
        };

        const bool shellVisible = std::all_of(
            shellIds.begin(),
            shellIds.end(),
            [&](const auto& id)
            {
                return identityVisible(
                    id[0], id[1], id[2]
                );
            }
        );

        addSwitch(
            layout, cursor,
            "Shell n = " + std::to_string(n),
            shellVisible,
            [cloud, shellIds, shellVisible](auto& value)
            {
                const bool visible = !shellVisible;

                if (cloud)
                {
                    auto& visibility =
                        value.probabilityCloud.visibility;

                    for (const auto& id : shellIds)
                    {
                        visibility.setShellVisible(id[0], true);
                        visibility.setSubshellVisible(id[1], true);

                        visibility.setOrbitalVisible(
                            id[0], id[1], id[2], visible
                        );
                    }
                }
                else
                {
                    auto& visibility =
                        value.orbitals.visibility;

                    for (const auto& id : shellIds)
                    {
                        visibility.setShellVisible(id[0], true);
                        visibility.setSubshellVisible(id[1], true);

                        visibility.setOrbitalVisible(
                            id[0], id[1], id[2], visible
                        );
                    }
                }
            }
        );

        for (int l = 0; l < n; ++l)
        {
            std::vector<const AtomicOrbital*> orbitals;

            for (const auto& orbital : species->orbitals)
            {
                if (orbital.n != n || orbital.l != l)
                    continue;

                if (cloud && orbital.electrons == 0)
                    continue;

                orbitals.push_back(&orbital);
            }

            if (orbitals.empty())
                continue;

            std::sort(
                orbitals.begin(),
                orbitals.end(),
                [](const auto* a, const auto* b)
                {
                    return a->index < b->index;
                }
            );

            std::vector<int> indices;

            bool allVisible = true;

            for (const auto* orbital : orbitals)
            {
                indices.push_back(orbital->index);

                allVisible =
                    allVisible &&
                    identityVisible(n, l, orbital->index);
            }

            addSwitch(
                layout, cursor,
                getSubshellLabel(n, l),
                allVisible,
                [cloud, n, l, indices, allVisible](
                    auto& value
                )
                {
                    const bool visible = !allVisible;

                    if (cloud)
                    {
                        auto& visibility =
                            value.probabilityCloud.visibility;

                        visibility.setShellVisible(n, true);
                        visibility.setSubshellVisible(l, true);

                        for (int index : indices)
                        {
                            visibility.setOrbitalVisible(
                                n, l, index, visible
                            );
                        }
                    }
                    else
                    {
                        auto& visibility =
                            value.orbitals.visibility;

                        visibility.setShellVisible(n, true);
                        visibility.setSubshellVisible(l, true);

                        for (int index : indices)
                        {
                            visibility.setOrbitalVisible(
                                n, l, index, visible
                            );
                        }
                    }
                }
            );

            constexpr int maximumColumns = 7;

            for (
                std::size_t first = 0;
                first < orbitals.size();
                first += maximumColumns
            )
            {
                const Rect row = allocateRow(
                    layout, cursor, 36
                );

                const int width =
                    (row.width - GAP * (maximumColumns - 1)) /
                    maximumColumns;

                const std::size_t count = std::min(
                    static_cast<std::size_t>(maximumColumns),
                    orbitals.size() - first
                );

                for (std::size_t i = 0; i < count; ++i)
                {
                    const auto& orbital =
                        *orbitals[first + i];

                    const int index = orbital.index;

                    const bool visible =
                        identityVisible(n, l, index);

                    Item item;

                    item.type = ItemType::Orbital;

                    item.bounds = {
                        row.x +
                            static_cast<int>(i) * (width + GAP),
                        row.y,
                        width,
                        row.height
                    };

                    item.selected = visible;
                    item.electrons = orbital.electrons;
                    item.index = index;

                    item.action = [
                        cloud, n, l, index, visible
                    ](auto& value)
                    {
                        if (cloud)
                        {
                            auto& visibility =
                                value.probabilityCloud.visibility;

                            visibility.setShellVisible(n, true);
                            visibility.setSubshellVisible(l, true);

                            visibility.setOrbitalVisible(
                                n, l, index, !visible
                            );
                        }
                        else
                        {
                            auto& visibility =
                                value.orbitals.visibility;

                            visibility.setShellVisible(n, true);
                            visibility.setSubshellVisible(l, true);

                            visibility.setOrbitalVisible(
                                n, l, index, !visible
                            );
                        }
                    };

                    append(layout, std::move(item));
                }
            }
        }
    }
}

// ============================================================
// NUCLEAR REPRESENTATION
// ============================================================

void VisualizationSettings::buildNucleus(
    Layout& layout,
    int& cursor
) const
{
    const auto& nucleus = settings.nucleus;

    addSeparator(layout, cursor);

    addHeading(layout, cursor, "Nucleus");

    addSwitch(
        layout, cursor,
        "Show nucleus",
        nucleus.visible,
        [](auto& value)
        {
            value.nucleus.visible =
                !value.nucleus.visible;
        }
    );

    if (!nucleus.visible)
        return;

    addOptions(
        layout, cursor,
        "Skin",
        {"Nucleons", "Compact", "Luminous"},
        static_cast<int>(nucleus.skin),
        [](auto& value, int index)
        {
            value.nucleus.skin =
                static_cast<AtomicNucleusSkin>(index);
        }
    );

    addOptions(
        layout, cursor,
        "Nuclear scale",
        {
            "0.1x",
            "1x",
            "10x",
            "100x",
            "1000x",
            "10000x"
        },
        std::clamp(
            static_cast<int>(
                std::round(
                    std::log10(
                        std::max(0.1f, nucleus.scale)
                    )
                )
            ) + 1,
            0,
            5
        ),
        [](auto& value, int index)
        {
            value.nucleus.scale =
                std::pow(10.0f, index - 1.0f);
        }
    );

    addAdjustment(
        layout, cursor,
        "Opacity",
        nucleus.opacity,
        0.0f, 1.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.nucleus.opacity;
        }
    );

    switch (nucleus.skin)
    {
        case AtomicNucleusSkin::Nucleons:
        {
            const auto& skin = nucleus.nucleons;

            addSwitch(
                layout, cursor,
                "Show protons",
                skin.showProtons,
                [](auto& value)
                {
                    auto& visible =
                        value.nucleus.nucleons.showProtons;

                    visible = !visible;
                }
            );

            addSwitch(
                layout, cursor,
                "Show neutrons",
                skin.showNeutrons,
                [](auto& value)
                {
                    auto& visible =
                        value.nucleus.nucleons.showNeutrons;

                    visible = !visible;
                }
            );

            addSwitch(
                layout, cursor,
                "Lighting",
                skin.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.nucleus.nucleons.lighting;

                    lighting = !lighting;
                }
            );

            addAdjustment(
                layout, cursor,
                "Nucleon scale",
                skin.nucleonScale,
                0.1f, 3.0f, 0.1f,
                [](auto& value) -> float&
                {
                    return value.nucleus.nucleons.nucleonScale;
                }
            );

            addColor(
                layout, cursor,
                "Proton color",
                skin.protonColor,
                [](auto& value) -> glm::vec3&
                {
                    return value.nucleus.nucleons.protonColor;
                }
            );

            addColor(
                layout, cursor,
                "Neutron color",
                skin.neutronColor,
                [](auto& value) -> glm::vec3&
                {
                    return value.nucleus.nucleons.neutronColor;
                }
            );

            break;
        }

        case AtomicNucleusSkin::Compact:
        {
            const auto& skin = nucleus.compact;

            addSwitch(
                layout, cursor,
                "Lighting",
                skin.lighting,
                [](auto& value)
                {
                    auto& lighting =
                        value.nucleus.compact.lighting;

                    lighting = !lighting;
                }
            );

            addAdjustment(
                layout, cursor,
                "Shininess",
                skin.shininess,
                1.0f, 128.0f, 4.0f,
                [](auto& value) -> float&
                {
                    return value.nucleus.compact.shininess;
                },
                0
            );

            addColor(
                layout, cursor,
                "Nucleus color",
                skin.color,
                [](auto& value) -> glm::vec3&
                {
                    return value.nucleus.compact.color;
                }
            );

            break;
        }

        case AtomicNucleusSkin::Luminous:
        {
            const auto& skin = nucleus.luminous;

            addAdjustment(
                layout, cursor,
                "Brightness",
                skin.brightness,
                0.0f, 3.0f, 0.1f,
                [](auto& value) -> float&
                {
                    return value.nucleus.luminous.brightness;
                }
            );

            addAdjustment(
                layout, cursor,
                "Glow",
                skin.glow,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.nucleus.luminous.glow;
                }
            );

            addAdjustment(
                layout, cursor,
                "Halo scale",
                skin.haloScale,
                1.0f, 6.0f, 0.1f,
                [](auto& value) -> float&
                {
                    return value.nucleus.luminous.haloScale;
                }
            );

            addColor(
                layout, cursor,
                "Luminous color",
                skin.color,
                [](auto& value) -> glm::vec3&
                {
                    return value.nucleus.luminous.color;
                }
            );

            break;
        }
    }

    addButton(
        layout, cursor,
        "Reset nuclear skin",
        [](auto& value)
        {
            value.nucleus.resetCurrentSkin();
        }
    );

    addButton(
        layout, cursor,
        "Reset nucleus",
        [](auto& value)
        {
            value.resetNucleus();
        }
    );
}

// ============================================================
// SELECTION INDICATOR
// ============================================================

void VisualizationSettings::buildSelection(
    Layout& layout,
    int& cursor
) const
{
    const auto& selection = settings.selection;

    addSeparator(layout, cursor);

    addHeading(layout, cursor, "Selection indicator");

    addSwitch(
        layout, cursor,
        "Show selection",
        selection.visible,
        [](auto& value)
        {
            value.selection.visible =
                !value.selection.visible;
        }
    );

    if (!selection.visible)
        return;

    addAdjustment(
        layout, cursor,
        "Opacity",
        selection.opacity,
        0.0f, 1.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.selection.opacity;
        }
    );

    addAdjustment(
        layout, cursor,
        "Line width",
        selection.lineWidth,
        0.5f, 8.0f, 0.5f,
        [](auto& value) -> float&
        {
            return value.selection.lineWidth;
        },
        1
    );

    addAdjustment(
        layout, cursor,
        "Radius (A)",
        selection.radius,
        0.01f, 5.0f, 0.05f,
        [](auto& value) -> float&
        {
            return value.selection.radius;
        }
    );

    addColor(
        layout, cursor,
        "Selection color",
        selection.color,
        [](auto& value) -> glm::vec3&
        {
            return value.selection.color;
        }
    );

    addButton(
        layout, cursor,
        "Reset selection",
        [](auto& value)
        {
            value.resetSelection();
        }
    );
}

// ============================================================
// COMPLETE LAYOUT
// ============================================================

VisualizationSettings::Layout
VisualizationSettings::buildLayout(
    const Rect& bounds
) const
{
    Layout layout;

    layout.viewport = getViewport(bounds);

    if (layout.viewport.width < 200 ||
        layout.viewport.height <= 0)
    {
        return layout;
    }

    layout.items.reserve(256);

    const int top =
        layout.viewport.y +
        layout.viewport.height;

    int cursor = top - MARGIN;

    buildRepresentation(layout, cursor);

    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:

            buildSphere(layout, cursor);
            break;

        case AtomicRenderMode::AtomicOrbitals:

            buildOrbitals(layout, cursor);
            break;

        case AtomicRenderMode::ProbabilityCloud:

            buildProbabilityCloud(layout, cursor);
            break;

        case AtomicRenderMode::TotalDensity:

            buildTotalDensity(layout, cursor);
            break;
    }

    addButton(
        layout, cursor,
        "Reset current representation",
        [](auto& value)
        {
            value.resetCurrentMode();
        }
    );

    buildNucleus(layout, cursor);

    buildSelection(layout, cursor);

    addSeparator(layout, cursor);

    addButton(
        layout, cursor,
        "Reset all visualization settings",
        [](auto& value)
        {
            value.reset();
        }
    );

    cursor -= MARGIN;

    layout.contentHeight = top - cursor;

    layout.maximumScroll = std::max(
        0,
        layout.contentHeight -
        layout.viewport.height
    );

    const int offset = std::clamp(
        scrollOffset,
        0,
        layout.maximumScroll
    );

    for (auto& item : layout.items)
        item.bounds.y += offset;

    return layout;
}

// ============================================================
// INPUT MANAGEMENT
// ============================================================

Control VisualizationSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY
) const
{
    lastBounds = bounds;

    const Layout layout = buildLayout(bounds);

    if (!layout.viewport.contains(mouseX, mouseY))
        return Control::None;

    for (const auto& item : layout.items)
    {
        if (item.control == Control::None)
            continue;

        if (!layout.viewport.contains(item.bounds))
            continue;

        if (item.bounds.contains(mouseX, mouseY))
            return item.control;
    }

    return Control::None;
}

bool VisualizationSettings::activate(
    Control control
)
{
    if (!isVisualizationControl(control))
        return false;

    const Layout layout = buildLayout(lastBounds);

    for (const auto& item : layout.items)
    {
        if (item.control != control || !item.action)
            continue;

        if (!layout.viewport.contains(item.bounds))
            return false;

        const AtomicRenderMode previousMode =
            settings.mode;

        item.action(settings);

        if (settings.mode != previousMode)
            scrollOffset = 0;

        const Layout updated = buildLayout(lastBounds);

        scrollOffset = std::clamp(
            scrollOffset,
            0,
            updated.maximumScroll
        );

        return true;
    }

    return false;
}

void VisualizationSettings::scroll(
    double offset,
    const Rect& bounds
)
{
    if (!std::isfinite(offset))
        return;

    const Layout layout = buildLayout(bounds);

    const double next =
        static_cast<double>(scrollOffset) -
        offset * SCROLL_STEP;

    scrollOffset = static_cast<int>(
        std::round(
            std::clamp(
                next,
                0.0,
                static_cast<double>(layout.maximumScroll)
            )
        )
    );
}

void VisualizationSettings::resetScroll() noexcept
{
    scrollOffset = 0;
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

            constexpr std::array<Symbols::Type, 4> types{
                Symbols::Type::AtomicSphere,
                Symbols::Type::Orbitals,
                Symbols::Type::ProbabilityCloud,
                Symbols::Type::TotalDensity
            };

            if (item.index >= 0 && item.index < 4)
            {
                const Rect icon{
                    rect.x + 12,
                    rect.y + 24,
                    rect.width - 24,
                    rect.height - 32
                };

                Symbols::render(
                    icon,
                    types[item.index]
                );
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
                    std::clamp(item.color.r, 0.0f, 1.0f),
                    std::clamp(item.color.g, 0.0f, 1.0f),
                    std::clamp(item.color.b, 0.0f, 1.0f)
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
                    ? Panel::Color{0.92f, 0.94f, 1.0f}
                    : Panel::Color{0.45f, 0.46f, 0.50f};

            const int center = rect.centerX();

            const int bottom = rect.y + 8;

            const int top = rect.y + rect.height - 8;

            // First electron: upward arrow.

            if (item.electrons >= 1)
            {
                const int x = center - 5;

                Panel::renderLine(
                    x, bottom,
                    x, top,
                    2, color
                );

                Panel::renderLine(
                    x - 3, top - 5,
                    x, top,
                    2, color
                );

                Panel::renderLine(
                    x + 3, top - 5,
                    x, top,
                    2, color
                );
            }

            // Second electron: downward arrow.

            if (item.electrons >= 2)
            {
                const int x = center + 5;

                Panel::renderLine(
                    x, bottom,
                    x, top,
                    2, color
                );

                Panel::renderLine(
                    x - 3, bottom + 5,
                    x, bottom,
                    2, color
                );

                Panel::renderLine(
                    x + 3, bottom + 5,
                    x, bottom,
                    2, color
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
    if (layout.maximumScroll <= 0 ||
        layout.viewport.height <= 0 ||
        layout.contentHeight <= 0)
    {
        return;
    }

    const Rect track{
        layout.viewport.x +
            layout.viewport.width - 6,
        layout.viewport.y + 4,
        4,
        std::max(0, layout.viewport.height - 8)
    };

    if (track.height <= 0)
        return;

    Panel::renderRectangle(
        track,
        {0.18f, 0.18f, 0.20f}
    );

    const float fraction =
        static_cast<float>(layout.viewport.height) /
        static_cast<float>(layout.contentHeight);

    const int thumbHeight = std::min(
        track.height,
        std::max(
            24,
            static_cast<int>(track.height * fraction)
        )
    );

    const float progress =
        static_cast<float>(
            std::clamp(
                scroll,
                0,
                layout.maximumScroll
            )
        ) /
        static_cast<float>(layout.maximumScroll);

    const int available =
        track.height - thumbHeight;

    const Rect thumb{
        track.x,
        track.y + available -
            static_cast<int>(available * progress),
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

    const Layout layout = buildLayout(bounds);

    if (layout.viewport.width <= 0 ||
        layout.viewport.height <= 0)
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
        if (!layout.viewport.contains(item.bounds))
            continue;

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