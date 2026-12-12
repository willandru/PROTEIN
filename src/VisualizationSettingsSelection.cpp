#include "VisualizationSettings.h"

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