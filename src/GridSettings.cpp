#include "GridSettings.h"

#include <glad/glad.h>

#include <algorithm>

namespace
{
    constexpr Control switchControls[4]
    {
        Control::GridShowAxes,
        Control::GridShowCenter,
        Control::GridShowGrid,
        Control::GridShowPoints
    };

    constexpr Control fieldControls[3]
    {
        Control::GridX,
        Control::GridY,
        Control::GridZ
    };

    constexpr Control decreaseControls[3]
    {
        Control::GridXDecrease,
        Control::GridYDecrease,
        Control::GridZDecrease
    };

    constexpr Control increaseControls[3]
    {
        Control::GridXIncrease,
        Control::GridYIncrease,
        Control::GridZIncrease
    };

    constexpr Control presetControls[4]
    {
        Control::GridPreset10,
        Control::GridPreset20,
        Control::GridPreset50,
        Control::GridPreset100
    };

    constexpr int presets[4]
    {
        10, 20, 50, 100
    };

    bool isVisible(
        const Rect& bounds,
        const Rect& control
    )
    {
        return control.width > 0 &&
               control.height > 0 &&
               control.x >= bounds.x &&
               control.y >= bounds.y &&
               control.x + control.width <=
                   bounds.x + bounds.width &&
               control.y + control.height <=
                   bounds.y + bounds.height;
    }
}

void GridSettings::load(
    const GridDimensions& dimensions
)
{
    values[0] = std::to_string(dimensions.x);
    values[1] = std::to_string(dimensions.y);
    values[2] = std::to_string(dimensions.z);

    clearFocus();

    status.clear();
}

void GridSettings::loadVisibility(
    const GridVisibility& value
)
{
    visibility = value;
}

GridVisibility GridSettings::getVisibility() const
{
    return visibility;
}

Rect GridSettings::getSwitchRect(
    const Rect& bounds,
    int index
) const
{
    return
    {
        bounds.x + bounds.width - 64,
        bounds.y + bounds.height - 116 - index * 34,
        44,
        22
    };
}

Rect GridSettings::getDecreaseRect(
    const Rect& bounds,
    int index
) const
{
    return
    {
        bounds.x + 62,
        bounds.y + bounds.height - 278 - index * 40,
        34,
        30
    };
}

Rect GridSettings::getFieldRect(
    const Rect& bounds,
    int index
) const
{
    return
    {
        bounds.x + 102,
        bounds.y + bounds.height - 278 - index * 40,
        bounds.width - 162,
        30
    };
}

Rect GridSettings::getIncreaseRect(
    const Rect& bounds,
    int index
) const
{
    return
    {
        bounds.x + bounds.width - 54,
        bounds.y + bounds.height - 278 - index * 40,
        34,
        30
    };
}

Rect GridSettings::getPresetRect(
    const Rect& bounds,
    int index
) const
{
    const int gap = 6;

    const int width =
        (bounds.width - 40 - 3 * gap) / 4;

    return
    {
        bounds.x + 20 + index * (width + gap),
        bounds.y + bounds.height - 424,
        width,
        30
    };
}

Rect GridSettings::getResetRect(
    const Rect& bounds
) const
{
    return
    {
        bounds.x + 20,
        bounds.y + bounds.height - 466,
        bounds.width - 40,
        32
    };
}

Rect GridSettings::getApplyRect(
    const Rect& bounds
) const
{
    return
    {
        bounds.x + 20,
        bounds.y + bounds.height - 508,
        bounds.width - 40,
        32
    };
}

Control GridSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY
) const
{
    auto contains =
        [&](const Rect& control)
    {
        return isVisible(bounds, control) &&
               control.contains(mouseX, mouseY);
    };

    for (int i = 0; i < 4; ++i)
    {
        if (contains(getSwitchRect(bounds, i)))
            return switchControls[i];
    }

    for (int i = 0; i < 3; ++i)
    {
        if (contains(getFieldRect(bounds, i)))
            return fieldControls[i];

        if (contains(getDecreaseRect(bounds, i)))
            return decreaseControls[i];

        if (contains(getIncreaseRect(bounds, i)))
            return increaseControls[i];
    }

    for (int i = 0; i < 4; ++i)
    {
        if (contains(getPresetRect(bounds, i)))
            return presetControls[i];
    }

    if (contains(getResetRect(bounds)))
        return Control::GridReset;

    if (contains(getApplyRect(bounds)))
        return Control::GridApply;

    return Control::None;
}

void GridSettings::changeDimension(
    int index,
    int increment
)
{
    int value = 10;

    try
    {
        value = std::stoi(values[index]);
    }
    catch (...)
    {
        value = 10;
    }

    value = std::clamp(
        value,
        Grid::MIN_DIMENSION,
        Grid::MAX_DIMENSION
    );

    if (value % 2 != 0)
    {
        value += increment > 0 ? 1 : -1;
    }
    else
    {
        value += increment;
    }

    value = std::clamp(
        value,
        Grid::MIN_DIMENSION,
        Grid::MAX_DIMENSION
    );

    values[index] = std::to_string(value);

    clearFocus();

    status.clear();
}

void GridSettings::setPreset(int dimension)
{
    const std::string value =
        std::to_string(dimension);

    values.fill(value);

    clearFocus();

    status.clear();
}

void GridSettings::resetDefaults()
{
    setPreset(10);

    visibility = GridVisibility{};
}

void GridSettings::activate(Control control)
{
    status.clear();

    switch (control)
    {
        case Control::GridX:
            activeField = 0;
            replaceOnInput = true;
            return;

        case Control::GridY:
            activeField = 1;
            replaceOnInput = true;
            return;

        case Control::GridZ:
            activeField = 2;
            replaceOnInput = true;
            return;

        case Control::GridXDecrease:
            changeDimension(0, -2);
            break;

        case Control::GridXIncrease:
            changeDimension(0, 2);
            break;

        case Control::GridYDecrease:
            changeDimension(1, -2);
            break;

        case Control::GridYIncrease:
            changeDimension(1, 2);
            break;

        case Control::GridZDecrease:
            changeDimension(2, -2);
            break;

        case Control::GridZIncrease:
            changeDimension(2, 2);
            break;

        case Control::GridShowAxes:
            visibility.showAxes = !visibility.showAxes;
            break;

        case Control::GridShowCenter:
            visibility.showCenter = !visibility.showCenter;
            break;

        case Control::GridShowGrid:
            visibility.showGrid = !visibility.showGrid;
            break;

        case Control::GridShowPoints:
            visibility.showPoints = !visibility.showPoints;
            break;

        case Control::GridPreset10:
            setPreset(10);
            break;

        case Control::GridPreset20:
            setPreset(20);
            break;

        case Control::GridPreset50:
            setPreset(50);
            break;

        case Control::GridPreset100:
            setPreset(100);
            break;

        case Control::GridReset:
            resetDefaults();
            break;

        default:
            break;
    }

    clearFocus();
}

void GridSettings::insertCharacter(
    unsigned int character
)
{
    if (!hasFocus() ||
        character < '0' ||
        character > '9')
        return;

    std::string& value = values[activeField];

    if (replaceOnInput)
    {
        value.clear();

        replaceOnInput = false;
    }

    if (value.size() < 3)
    {
        value.push_back(
            static_cast<char>(character)
        );
    }

    status.clear();
}

void GridSettings::backspace()
{
    if (!hasFocus())
        return;

    std::string& value = values[activeField];

    if (replaceOnInput)
    {
        value.clear();

        replaceOnInput = false;
    }
    else if (!value.empty())
    {
        value.pop_back();
    }

    status.clear();
}

void GridSettings::clearFocus()
{
    activeField = -1;

    replaceOnInput = false;
}

bool GridSettings::hasFocus() const
{
    return activeField >= 0 &&
           activeField < 3;
}

bool GridSettings::getDimensions(
    GridDimensions& dimensions
) const
{
    for (const auto& value : values)
    {
        if (value.empty())
            return false;
    }

    try
    {
        dimensions.x = std::stoi(values[0]);
        dimensions.y = std::stoi(values[1]);
        dimensions.z = std::stoi(values[2]);
    }
    catch (...)
    {
        return false;
    }

    return Grid::isValidDimensions(dimensions);
}

void GridSettings::setStatus(
    const std::string& message,
    bool error
)
{
    status = message;

    statusError = error;
}

void GridSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    auto drawText =
        [&](const std::string& value,
            float x,
            float y,
            float size,
            float r = 0.85f,
            float g = 0.85f,
            float b = 0.85f)
    {
        glScissor(
            bounds.x,
            bounds.y,
            bounds.width,
            bounds.height
        );

        text.render(
            value,
            x,
            y,
            size,
            framebufferWidth,
            framebufferHeight,
            r,
            g,
            b
        );
    };

    auto drawButton =
        [&](const Rect& rect,
            Control control,
            const std::string& label,
            bool selected = false,
            bool enabled = true)
    {
        if (!isVisible(bounds, rect))
            return;

        float brightness =
            !enabled ? 0.14f :
            controls.pressed == control ? 0.35f :
            controls.hovered == control ? 0.28f :
            selected ? 0.30f : 0.20f;

        Panel::renderRectangle(
            rect,
            brightness,
            brightness,
            brightness
        );

        const float size = 20.0f;

        const float width =
            text.measure(label, size);

        const float color =
            enabled ? 0.85f : 0.40f;

        drawText(
            label,
            rect.centerX() - width * 0.5f,
            rect.y + 7,
            size,
            color,
            color,
            color
        );
    };

    const int top =
        bounds.y + bounds.height;

    drawText(
        "GRID",
        bounds.x + 20,
        top - 58,
        25.0f
    );

    drawText(
        "Visibility",
        bounds.x + 20,
        top - 84,
        18.0f
    );

    const char* switchLabels[4]
    {
        "Show Axes",
        "Show Center",
        "Show Grid",
        "Show Space Points"
    };

    const bool switchValues[4]
    {
        visibility.showAxes,
        visibility.showCenter,
        visibility.showGrid,
        visibility.showPoints
    };

    for (int i = 0; i < 4; ++i)
    {
        const Rect rect =
            getSwitchRect(bounds, i);

        if (!isVisible(bounds, rect))
            continue;

        drawText(
            switchLabels[i],
            bounds.x + 20,
            rect.y + 3,
            19.0f
        );

        Panel::renderSwitch(
            rect,
            switchControls[i],
            controls,
            switchValues[i]
        );
    }

    const Rect separator
    {
        bounds.x + 20,
        top - 230,
        bounds.width - 40,
        1
    };

    if (isVisible(bounds, separator))
    {
        Panel::renderRectangle(
            separator,
            0.25f,
            0.25f,
            0.25f
        );
    }

    drawText(
        "Dimensions (Angstrom)",
        bounds.x + 20,
        top - 244,
        18.0f
    );

    const char* labels[3]
    {
        "X", "Y", "Z"
    };

    const float colors[3][3]
    {
        {1.0f, 0.25f, 0.25f},
        {0.25f, 1.0f, 0.25f},
        {0.25f, 0.50f, 1.0f}
    };

    for (int i = 0; i < 3; ++i)
    {
        const Rect field =
            getFieldRect(bounds, i);

        if (!isVisible(bounds, field))
            continue;

        drawText(
            labels[i],
            bounds.x + 25,
            field.y + 7,
            21.0f,
            colors[i][0],
            colors[i][1],
            colors[i][2]
        );

        drawButton(
            getDecreaseRect(bounds, i),
            decreaseControls[i],
            "-"
        );

        drawButton(
            getIncreaseRect(bounds, i),
            increaseControls[i],
            "+"
        );

        const bool active =
            activeField == i;

        const bool hovered =
            controls.hovered == fieldControls[i];

        const float border =
            active ? 0.65f :
            hovered ? 0.40f : 0.25f;

        Panel::renderRectangle(
            field,
            border,
            border,
            border
        );

        const Rect interior
        {
            field.x + 1,
            field.y + 1,
            field.width - 2,
            field.height - 2
        };

        Panel::renderRectangle(
            interior,
            0.08f,
            0.08f,
            0.08f
        );

        const std::string value =
            values[i] + (active ? "|" : "");

        const float width =
            text.measure(value, 21.0f);

        drawText(
            value,
            field.centerX() - width * 0.5f,
            field.y + 7,
            21.0f
        );
    }

    drawText(
        "Presets",
        bounds.x + 20,
        top - 386,
        18.0f
    );

    for (int i = 0; i < 4; ++i)
    {
        const std::string value =
            std::to_string(presets[i]);

        const bool selected =
            values[0] == value &&
            values[1] == value &&
            values[2] == value;

        drawButton(
            getPresetRect(bounds, i),
            presetControls[i],
            value,
            selected
        );
    }

    drawButton(
        getResetRect(bounds),
        Control::GridReset,
        "Reset defaults"
    );

    GridDimensions dimensions;

    const bool valid =
        getDimensions(dimensions);

    drawButton(
        getApplyRect(bounds),
        Control::GridApply,
        "Apply",
        false,
        valid
    );

    drawText(
        "Spacing: 1 Angstrom",
        bounds.x + 20,
        top - 536,
        18.0f
    );

    if (valid)
    {
        const std::size_t count =
            static_cast<std::size_t>(dimensions.x + 1) *
            static_cast<std::size_t>(dimensions.y + 1) *
            static_cast<std::size_t>(dimensions.z + 1);

        drawText(
            "Points: " + std::to_string(count),
            bounds.x + 20,
            top - 562,
            18.0f
        );
    }
    else
    {
        drawText(
            "Invalid dimensions or point limit.",
            bounds.x + 20,
            top - 562,
            17.0f,
            1.0f,
            0.35f,
            0.35f
        );
    }

    if (!status.empty())
    {
        drawText(
            status,
            bounds.x + 20,
            top - 590,
            17.0f,
            statusError ? 1.0f : 0.35f,
            statusError ? 0.35f : 0.85f,
            0.35f
        );
    }
}