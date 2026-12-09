#include "TopPanel.h"

#include <glad/glad.h>

int TopPanel::getHeight() const
{
    return collapsed
        ? COLLAPSED_SIZE
        : EXPANDED_HEIGHT;
}

void TopPanel::toggle()
{
    collapsed = !collapsed;
}

Rect TopPanel::getToggleRect(
    const Rect& bounds) const
{
    return
    {
        bounds.x + bounds.width
            - BUTTON_SIZE - BUTTON_MARGIN,

        bounds.y + bounds.height
            - BUTTON_SIZE - BUTTON_MARGIN,

        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

Rect TopPanel::getSpaceRect(
    const Rect& bounds) const
{
    if (collapsed)
        return {};

    return
    {
        bounds.x + TOOL_MARGIN,
        bounds.y + TOOL_MARGIN,
        TOOL_SIZE,
        TOOL_SIZE
    };
}

Rect TopPanel::getGridRect(
    const Rect& bounds,
    const ToolState& tools) const
{
    if (collapsed ||
        tools.category != ToolCategory::Space)
    {
        return {};
    }

    return
    {
        bounds.x + TOOL_SIZE
            + 3 * TOOL_MARGIN,

        bounds.y + TOOL_MARGIN,

        TOOL_SIZE,
        TOOL_SIZE
    };
}

void TopPanel::renderTool(
    const Rect& panelBounds,
    const Rect& bounds,
    Control control,
    const ControlState& controls,
    const TextRenderer& text,
    const char* label,
    bool selected,
    int framebufferWidth,
    int framebufferHeight) const
{
    if (bounds.width <= 0 ||
        bounds.height <= 0)
    {
        return;
    }

    const float border =
        selected ? 0.60f : 0.30f;

    Panel::renderRectangle(
        bounds,
        border,
        border,
        border
    );

    const Rect interior
    {
        bounds.x + 1,
        bounds.y + 1,
        bounds.width - 2,
        bounds.height - 2
    };

    const float background =
        controls.pressed == control
        ? 0.35f
        : controls.hovered == control
        ? 0.28f
        : selected
        ? 0.24f
        : 0.18f;

    Panel::renderRectangle(
        interior,
        background,
        background,
        background
    );

    const int centerX = bounds.centerX();
    const int iconY = bounds.y + 29;

    const float color = 0.80f;

    if (control == Control::GridTool)
    {
        for (int i = -1; i <= 1; ++i)
        {
            Panel::renderRectangle(
                {
                    centerX + i * 7,
                    iconY - 7,
                    1,
                    15
                },
                color, color, color
            );

            Panel::renderRectangle(
                {
                    centerX - 7,
                    iconY + i * 7,
                    15,
                    1
                },
                color, color, color
            );
        }
    }
    else
    {
        Panel::renderRectangle(
            {centerX - 8, iconY, 17, 1},
            1.0f, 0.25f, 0.25f
        );

        Panel::renderRectangle(
            {centerX, iconY - 7, 1, 15},
            0.25f, 0.50f, 1.0f
        );

        for (int i = -5; i <= 5; ++i)
        {
            Panel::renderRectangle(
                {
                    centerX + i,
                    iconY + i,
                    1,
                    1
                },
                0.25f, 1.0f, 0.25f
            );
        }
    }

    glScissor(
        panelBounds.x,
        panelBounds.y,
        panelBounds.width,
        panelBounds.height
    );

    const float width =
        text.measure(label, 15.0f);

    text.render(
        label,
        centerX - width / 2.0f,
        bounds.y + 5.0f,
        15.0f,
        framebufferWidth,
        framebufferHeight
    );
}

void TopPanel::render(
    const Rect& bounds,
    const ControlState& controls,
    const ToolState& tools,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight) const
{
    Panel::renderRectangle(
        bounds,
        0.15f,
        0.15f,
        0.15f
    );

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::TopToggle,
        collapsed
            ? Direction::Down
            : Direction::Up,
        controls
    );

    if (collapsed)
        return;

    renderTool(
        bounds,
        getSpaceRect(bounds),
        Control::SpaceTool,
        controls,
        text,
        "Space",
        tools.category == ToolCategory::Space,
        framebufferWidth,
        framebufferHeight
    );

    renderTool(
        bounds,
        getGridRect(bounds, tools),
        Control::GridTool,
        controls,
        text,
        "Grid",
        tools.selected == Tool::Grid,
        framebufferWidth,
        framebufferHeight
    );
}