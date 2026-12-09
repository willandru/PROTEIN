#include "SidePanel.h"

namespace
{
    constexpr int HANDLE_DOT_SIZE = 3;
    constexpr int HANDLE_DOT_SPACING = 7;
}

int SidePanel::getWidth() const
{
    return collapsed
        ? COLLAPSED_SIZE
        : EXPANDED_WIDTH;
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

void SidePanel::setPosition(
    SidePosition newPosition)
{
    position = newPosition;
}

int SidePanel::getHeaderCenterY(
    const Rect& bounds) const
{
    return bounds.y + bounds.height
        - HANDLE_MARGIN
        - HANDLE_HEIGHT / 2;
}

Rect SidePanel::getHandleRect(
    const Rect& bounds) const
{
    if (collapsed)
        return {};

    return
    {
        bounds.centerX() - HANDLE_WIDTH / 2,

        getHeaderCenterY(bounds)
            - HANDLE_HEIGHT / 2,

        HANDLE_WIDTH,
        HANDLE_HEIGHT
    };
}

Rect SidePanel::getToggleRect(
    const Rect& bounds) const
{
    int x;

    if (collapsed)
    {
        x = bounds.centerX() - BUTTON_SIZE / 2;
    }
    else if (isOnLeft())
    {
        x = bounds.x + bounds.width
            - BUTTON_SIZE - BUTTON_MARGIN;
    }
    else
    {
        x = bounds.x + BUTTON_MARGIN;
    }

    return
    {
        x,

        getHeaderCenterY(bounds)
            - BUTTON_SIZE / 2,

        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

void SidePanel::renderDragHandle(
    const Rect& bounds,
    const ControlState& controls) const
{
    if (bounds.width <= 0 ||
        bounds.height <= 0)
    {
        return;
    }

    const float brightness =
        Panel::renderControlBackground(
            bounds,
            Control::DragHandle,
            controls
        );

    constexpr int columns = 3;
    constexpr int rows = 2;

    constexpr int iconWidth =
        (columns - 1) * HANDLE_DOT_SPACING
        + HANDLE_DOT_SIZE;

    constexpr int iconHeight =
        (rows - 1) * HANDLE_DOT_SPACING
        + HANDLE_DOT_SIZE;

    const int startX =
        bounds.centerX() - iconWidth / 2;

    const int startY =
        bounds.centerY() - iconHeight / 2;

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0;
             column < columns;
             ++column)
        {
            const Rect dot
            {
                startX + column * HANDLE_DOT_SPACING,
                startY + row * HANDLE_DOT_SPACING,
                HANDLE_DOT_SIZE,
                HANDLE_DOT_SIZE
            };

            Panel::renderRectangle(
                dot,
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
    const GridSettings& settings,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight) const
{
    Panel::renderRectangle(
        bounds,
        0.12f,
        0.12f,
        0.12f
    );

    const Direction direction =
        isOnLeft() != collapsed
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

    renderDragHandle(
        getHandleRect(bounds),
        controls
    );

    if (tools.selected == Tool::Grid)
    {
        settings.render(
            bounds,
            controls,
            text,
            framebufferWidth,
            framebufferHeight
        );
    }
}