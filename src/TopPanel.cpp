#include "TopPanel.h"

#include <glad/glad.h>
#include <cmath>

int TopPanel::getHeight() const
{
    return collapsed ? COLLAPSED_SIZE : EXPANDED_HEIGHT;
}

void TopPanel::toggle()
{
    collapsed = !collapsed;
}

Rect TopPanel::getToggleRect(const Rect& bounds) const
{
    return {
        bounds.x + bounds.width - BUTTON_SIZE - BUTTON_MARGIN,
        bounds.y + bounds.height - BUTTON_SIZE - BUTTON_MARGIN,
        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

Rect TopPanel::getToolRect(
    const Rect& bounds,
    const ToolState& tools,
    Control control
) const
{
    if (collapsed)
        return {};

    int index = -1;

    if (tools.category == ToolCategory::None)
    {
        if (control == Control::SpaceTool) index = 0;
        if (control == Control::AtomsTool) index = 1;
    }
    else if (tools.category == ToolCategory::Space)
    {
        if (control == Control::SpaceTool) index = 0;
        if (control == Control::GridTool) index = 1;
    }
    else if (tools.category == ToolCategory::Atoms)
    {
        if (control == Control::AtomsTool) index = 0;
        if (control == Control::AddAtomTool) index = 1;
        if (control == Control::SelectAtomTool) index = 2;
        if (control == Control::EditAtomTool) index = 3;
        if (control == Control::DeleteAtomTool) index = 4;
    }

    if (index < 0)
        return {};

    Rect result
    {
        bounds.x + TOOL_MARGIN +
            index * (TOOL_SIZE + TOOL_MARGIN),
        bounds.y + TOOL_MARGIN,
        TOOL_SIZE,
        TOOL_SIZE
    };

    if (result.x + result.width >
        getToggleRect(bounds).x)
        return {};

    return result;
}

Control TopPanel::detectControl(
    const Rect& bounds,
    const ToolState& tools,
    double mouseX,
    double mouseY
) const
{
    if (getToggleRect(bounds).contains(mouseX, mouseY))
        return Control::TopToggle;

    const Control items[] =
    {
        Control::SpaceTool,
        Control::GridTool,
        Control::AtomsTool,
        Control::AddAtomTool,
        Control::SelectAtomTool,
        Control::EditAtomTool,
        Control::DeleteAtomTool
    };

    for (Control control : items)
    {
        if (getToolRect(bounds, tools, control)
            .contains(mouseX, mouseY))
        {
            return control;
        }
    }

    return Control::None;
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
    int framebufferHeight
) const
{
    if (bounds.width <= 0 || bounds.height <= 0)
        return;

    float border = selected ? 0.65f : 0.30f;

    float background =
        controls.pressed == control ? 0.35f :
        controls.hovered == control ? 0.28f :
        selected ? 0.24f : 0.18f;

    Panel::renderRectangle(
        bounds,
        border, border, border
    );

    Panel::renderRectangle(
        {
            bounds.x + 1,
            bounds.y + 1,
            bounds.width - 2,
            bounds.height - 2
        },
        background, background, background
    );

    int cx = bounds.centerX();
    int cy = bounds.y + 30;

    auto rectangle = [&](int x, int y, int w, int h)
    {
        Panel::renderRectangle(
            {x, y, w, h},
            0.8f, 0.8f, 0.8f
        );
    };

    if (control == Control::SpaceTool)
    {
        Panel::renderRectangle(
            {cx, cy, 13, 2},
            1.0f, 0.15f, 0.15f
        );

        Panel::renderRectangle(
            {cx, cy, 2, 13},
            0.15f, 0.4f, 1.0f
        );

        for (int i = 0; i < 10; ++i)
        {
            Panel::renderRectangle(
                {cx - i, cy - i / 2, 2, 2},
                0.15f, 1.0f, 0.15f
            );
        }
    }
    else if (control == Control::GridTool)
    {
        for (int i = -9; i <= 9; i += 6)
        {
            rectangle(cx + i, cy - 9, 1, 19);
            rectangle(cx - 9, cy + i, 19, 1);
        }
    }
    else if (control == Control::AtomsTool)
    {
        constexpr float PI = 3.14159265f;

        for (int orbit = 0; orbit < 3; ++orbit)
        {
            float angle = orbit * PI / 3.0f;

            for (int i = 0; i < 40; ++i)
            {
                float t = i * 2.0f * PI / 40.0f;

                float x = 12.0f * std::cos(t);
                float y = 5.0f * std::sin(t);

                int px = cx + static_cast<int>(
                    x * std::cos(angle) -
                    y * std::sin(angle)
                );

                int py = cy + static_cast<int>(
                    x * std::sin(angle) +
                    y * std::cos(angle)
                );

                Panel::renderRectangle(
                    {px, py, 2, 2},
                    0.95f, 0.45f, 0.55f
                );
            }
        }

        Panel::renderRectangle(
            {cx - 2, cy - 2, 4, 4},
            0.15f, 0.4f, 1.0f
        );
    }
    else if (control == Control::AddAtomTool)
    {
        rectangle(cx - 9, cy - 1, 19, 3);
        rectangle(cx - 1, cy - 9, 3, 19);
    }
    else if (control == Control::SelectAtomTool)
    {
        rectangle(cx - 9, cy - 9, 2, 19);
        rectangle(cx - 9, cy + 8, 19, 2);
        rectangle(cx + 8, cy - 9, 2, 19);
        rectangle(cx - 9, cy - 9, 19, 2);
        rectangle(cx - 1, cy - 1, 3, 3);
    }
    else if (control == Control::EditAtomTool)
    {
        for (int i = -7; i <= 7; ++i)
            rectangle(cx + i, cy + i, 3, 3);
    }
    else if (control == Control::DeleteAtomTool)
    {
        for (int i = -7; i <= 7; ++i)
        {
            rectangle(cx + i, cy + i, 2, 2);
            rectangle(cx + i, cy - i, 2, 2);
        }
    }

    glScissor(
        panelBounds.x,
        panelBounds.y,
        panelBounds.width,
        panelBounds.height
    );

    text.render(
        label,
        bounds.centerX() - text.measure(label, 15.0f) * 0.5f,
        bounds.y + 4.0f,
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
    int framebufferHeight
) const
{
    Panel::renderRectangle(bounds, 0.15f, 0.15f, 0.15f);

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::TopToggle,
        collapsed ? Direction::Down : Direction::Up,
        controls
    );

    if (collapsed)
        return;

    struct Item
    {
        Control control;
        const char* label;
        bool selected;
    };

    const Item items[] =
    {
        {Control::SpaceTool, "Space",
            tools.category == ToolCategory::Space},

        {Control::AtomsTool, "Atoms",
            tools.category == ToolCategory::Atoms},

        {Control::GridTool, "Grid",
            tools.selected == Tool::Grid},

        {Control::AddAtomTool, "Add",
            tools.selected == Tool::AddAtom},

        {Control::SelectAtomTool, "Select",
            tools.selected == Tool::SelectAtom},

        {Control::EditAtomTool, "Edit",
            tools.selected == Tool::EditAtom},

        {Control::DeleteAtomTool, "Delete",
            tools.selected == Tool::DeleteAtom}
    };

    for (const auto& item : items)
    {
        renderTool(
            bounds,
            getToolRect(bounds, tools, item.control),
            item.control,
            controls,
            text,
            item.label,
            item.selected,
            framebufferWidth,
            framebufferHeight
        );
    }
}