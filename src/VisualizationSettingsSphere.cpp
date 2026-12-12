#include "VisualizationSettings.h"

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

    if (sphere.colorMode == AtomicSphereColorMode::Custom)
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