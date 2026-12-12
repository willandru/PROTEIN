#include "VisualizationSettings.h"

namespace
{
    template<typename Settings, typename Accessor>
    decltype(auto) accessCloudSkin(
        Settings& settings,
        const Accessor& accessor
    )
    {
        auto& cloud = settings.probabilityCloud;

        switch (cloud.skin)
        {
            case AtomicProbabilityCloudSkin::Nebula:
                return accessor(cloud.nebula);

            case AtomicProbabilityCloudSkin::Energy:
                return accessor(cloud.energy);

            case AtomicProbabilityCloudSkin::Quantum:
            default:
                return accessor(cloud.quantum);
        }
    }
}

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

    // ========================================================
    // COLOR CONFIGURATION
    // ========================================================

    if (cloud.skin != AtomicProbabilityCloudSkin::Energy)
    {
        addOptions(
            layout, cursor,
            "Color mode",
            {
                "Orbital",
                "Shell",
                "Subshell",
                "CPK",
                "Custom"
            },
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

    // ========================================================
    // COMMON PROPERTIES
    // ========================================================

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

    const auto addSkinAdjustment = [&](
        const std::string& label,
        float minimum,
        float maximum,
        float step,
        const auto& accessor,
        int precision = 2
    )
    {
        addAdjustment(
            layout, cursor,
            label,
            accessCloudSkin(settings, accessor),
            minimum,
            maximum,
            step,
            [accessor](auto& value) -> float&
            {
                return accessCloudSkin(value, accessor);
            },
            precision
        );
    };

    addSkinAdjustment(
        "Point size",
        1.0f, 8.0f, 0.5f,
        [](auto& skin) -> auto&
        {
            return skin.pointSize;
        },
        1
    );

    addSkinAdjustment(
        "Opacity",
        0.0f, 1.0f, 0.01f,
        [](auto& skin) -> auto&
        {
            return skin.opacity;
        }
    );

    addSkinAdjustment(
        "Brightness",
        0.0f, 3.0f, 0.1f,
        [](auto& skin) -> auto&
        {
            return skin.brightness;
        }
    );

    addSkinAdjustment(
        "Contrast",
        0.25f, 4.0f, 0.25f,
        [](auto& skin) -> auto&
        {
            return skin.contrast;
        }
    );

    // ========================================================
    // NEBULA
    // ========================================================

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

    // ========================================================
    // ENERGY
    // ========================================================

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