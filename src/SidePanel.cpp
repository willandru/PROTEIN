#include "SidePanel.h"

int SidePanel::getWidth() const
{
    return collapsed ? COLLAPSED_SIZE : EXPANDED_WIDTH;
}

bool SidePanel::isOnLeft() const
{
    return position == SidePosition::Left;
}

bool SidePanel::isCollapsed() const
{
    return collapsed;
}

void SidePanel::toggle()
{
    collapsed = !collapsed;
}

void SidePanel::expand()
{
    collapsed = false;
}

void SidePanel::setPosition(SidePosition value)
{
    position = value;
}

int SidePanel::getHeaderCenterY(
    const Rect& bounds
) const
{
    return bounds.y + bounds.height - HEADER_HEIGHT / 2;
}

Rect SidePanel::getHandleRect(
    const Rect& bounds
) const
{
    if (collapsed)
        return {};

    return
    {
        bounds.centerX() - 12,
        getHeaderCenterY(bounds) - 12,
        24, 24
    };
}

Rect SidePanel::getToggleRect(
    const Rect& bounds
) const
{
    int x = isOnLeft()
        ? bounds.x + bounds.width - BUTTON_SIZE - BUTTON_MARGIN
        : bounds.x + BUTTON_MARGIN;

    return
    {
        x,
        getHeaderCenterY(bounds) - BUTTON_SIZE / 2,
        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

void SidePanel::renderDragHandle(
    const Rect& bounds,
    const ControlState& controls
) const
{
    Rect handle = getHandleRect(bounds);

    float brightness = Panel::renderControlBackground(
        handle,
        Control::DragHandle,
        controls
    );

    for (int row = 0; row < 3; ++row)
    {
        for (int col = 0; col < 2; ++col)
        {
            Panel::renderRectangle(
                {
                    handle.centerX() - 4 + col * 5,
                    handle.centerY() - 6 + row * 5,
                    3, 3
                },
                brightness,
                brightness,
                brightness
            );
        }
    }
}

void SidePanel::render(
    const Rect& bounds,
    const ControlState& controls,
    const ToolState& tools,
    const GridSettings& gridSettings,
    const AtomSettings& atomSettings,
    const VisualizationSettings& visualizationSettings,
    const AtomicScene& scene,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    Panel::renderRectangle(
        bounds,
        0.12f, 0.12f, 0.12f
    );

    Direction direction;

    if (isOnLeft())
        direction = collapsed
            ? Direction::Right
            : Direction::Left;
    else
        direction = collapsed
            ? Direction::Left
            : Direction::Right;

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::SideToggle,
        direction,
        controls
    );

    if (collapsed)
        return;

    renderDragHandle(bounds, controls);

    if (tools.selected == Tool::Grid)
    {
        gridSettings.render(
            bounds,
            controls,
            text,
            framebufferWidth,
            framebufferHeight
        );
    }
    else if (tools.selected == Tool::Visualization)
    {
        visualizationSettings.render(
            bounds,
            controls,
            text,
            framebufferWidth,
            framebufferHeight
        );
    }
    else if (tools.selected == Tool::AddAtom ||
             tools.selected == Tool::EditAtom)
    {
        atomSettings.render(
            bounds,
            controls,
            tools.selected,
            scene,
            text,
            framebufferWidth,
            framebufferHeight
        );
    }
}