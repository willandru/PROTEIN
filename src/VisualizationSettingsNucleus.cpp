#include "VisualizationSettings.h"

#include <algorithm>
#include <cmath>

void VisualizationSettings::buildNucleus(
    Layout& layout,
    int& cursor
) const
{
    const auto& nucleus = settings.nucleus;

    addSeparator(layout, cursor);

    addHeading(layout, cursor, "Nucleus");

    // ========================================================
    // COMMON CONFIGURATION
    // ========================================================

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

    const float scale = std::isfinite(nucleus.scale)
        ? std::clamp(nucleus.scale, 0.1f, 10000.0f)
        : 1.0f;

    const int scaleIndex = std::clamp(
        static_cast<int>(
            std::round(std::log10(scale))
        ) + 1,
        0,
        5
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
        scaleIndex,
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

    // ========================================================
    // SKIN CONFIGURATION
    // ========================================================

    switch (nucleus.skin)
    {
        // ----------------------------------------------------
        // NUCLEONS
        // ----------------------------------------------------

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

        // ----------------------------------------------------
        // COMPACT
        // ----------------------------------------------------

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

        // ----------------------------------------------------
        // LUMINOUS
        // ----------------------------------------------------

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

    // ========================================================
    // RESET CONTROLS
    // ========================================================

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