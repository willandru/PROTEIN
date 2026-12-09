#include "GridSettings.h"

#include <glad/glad.h>

void GridSettings::load(
    const GridDimensions& dimensions)
{
    values[0] = std::to_string(dimensions.x);
    values[1] = std::to_string(dimensions.y);
    values[2] = std::to_string(dimensions.z);

    clearFocus();

    status.clear();
}

Rect GridSettings::getFieldRect(
    const Rect& bounds,
    int index) const
{
    return
    {
        bounds.x + 100,
        bounds.y + bounds.height
            - 126 - index * 40,
        bounds.width - 120,
        30
    };
}

Rect GridSettings::getApplyRect(
    const Rect& bounds) const
{
    return
    {
        bounds.x + 20,
        bounds.y + bounds.height - 266,
        bounds.width - 40,
        32
    };
}

Control GridSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY) const
{
    const Control fields[3] =
    {
        Control::GridX,
        Control::GridY,
        Control::GridZ
    };

    for (int i = 0; i < 3; ++i)
    {
        const Rect field =
            getFieldRect(bounds, i);

        if (field.y >= bounds.y &&
            field.contains(mouseX, mouseY))
        {
            return fields[i];
        }
    }

    const Rect apply =
        getApplyRect(bounds);

    if (apply.y >= bounds.y &&
        apply.contains(mouseX, mouseY))
    {
        return Control::GridApply;
    }

    return Control::None;
}

void GridSettings::activate(
    Control control)
{
    switch (control)
    {
        case Control::GridX:
            activeField = 0;
            break;

        case Control::GridY:
            activeField = 1;
            break;

        case Control::GridZ:
            activeField = 2;
            break;

        default:
            clearFocus();
            return;
    }

    replaceOnInput = true;

    status.clear();
}

void GridSettings::insertCharacter(
    unsigned int character)
{
    if (!hasFocus() ||
        character < '0' ||
        character > '9')
    {
        return;
    }

    std::string& value =
        values[activeField];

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

    std::string& value =
        values[activeField];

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
    GridDimensions& dimensions) const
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

    return Grid::isValidDimensions(
        dimensions
    );
}

void GridSettings::setStatus(
    const std::string& message,
    bool error)
{
    status = message;
    statusError = error;
}

void GridSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight) const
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
            x, y, size,
            framebufferWidth,
            framebufferHeight,
            r, g, b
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
        "Dimensions (Angstrom)",
        bounds.x + 20,
        top - 84,
        18.0f
    );

    const char* labels[3] =
    {
        "X", "Y", "Z"
    };

    const float colors[3][3] =
    {
        {1.0f, 0.25f, 0.25f},
        {0.25f, 1.0f, 0.25f},
        {0.25f, 0.50f, 1.0f}
    };

    const Control fields[3] =
    {
        Control::GridX,
        Control::GridY,
        Control::GridZ
    };

    for (int i = 0; i < 3; ++i)
    {
        const Rect field =
            getFieldRect(bounds, i);

        if (field.y < bounds.y)
            continue;

        const bool active =
            activeField == i;

        const bool hovered =
            controls.hovered == fields[i];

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

        drawText(
            labels[i],
            bounds.x + 25,
            field.y + 7,
            21.0f,
            colors[i][0],
            colors[i][1],
            colors[i][2]
        );

        drawText(
            values[i] + (active ? "|" : ""),
            field.x + 10,
            field.y + 7,
            21.0f
        );
    }

    const Rect apply =
        getApplyRect(bounds);

    if (apply.y >= bounds.y)
    {
        const float brightness =
            controls.pressed == Control::GridApply
            ? 0.35f
            : controls.hovered == Control::GridApply
            ? 0.28f
            : 0.20f;

        Panel::renderRectangle(
            apply,
            brightness,
            brightness,
            brightness
        );

        const float width =
            text.measure("Apply", 20.0f);

        drawText(
            "Apply",
            apply.centerX() - width / 2.0f,
            apply.y + 8,
            20.0f
        );
    }

    drawText(
        "Spacing: 1 Angstrom",
        bounds.x + 20,
        top - 296,
        18.0f
    );

    GridDimensions dimensions;

    if (getDimensions(dimensions))
    {
        const std::size_t count =
            static_cast<std::size_t>(
                dimensions.x + 1
            )
            * (dimensions.y + 1)
            * (dimensions.z + 1);

        drawText(
            "Points: " + std::to_string(count),
            bounds.x + 20,
            top - 322,
            18.0f
        );
    }

    if (!status.empty())
    {
        drawText(
            status,
            bounds.x + 20,
            top - 352,
            17.0f,
            statusError ? 1.0f : 0.35f,
            statusError ? 0.35f : 0.85f,
            0.35f
        );
    }
}