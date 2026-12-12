#include "VisualizationSettings.h"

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

    switch (orbitals.colorMode)
    {
        case AtomicOrbitalsColorMode::Custom:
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

            break;
        }

        case AtomicOrbitalsColorMode::Phase:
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

            break;
        }

        default:
            break;
    }

    buildElectronicVisibility(
        layout, cursor, false
    );
}