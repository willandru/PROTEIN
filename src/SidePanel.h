#pragma once

#include "Panel.h"
#include "ToolState.h"
#include "GridSettings.h"
#include "TextRenderer.h"

enum class SidePosition
{
    Left,
    Right
};

class SidePanel
{
public:
    static constexpr int EXPANDED_WIDTH = 320;

    static constexpr int HANDLE_WIDTH = 40;
    static constexpr int HANDLE_HEIGHT = 24;
    static constexpr int HANDLE_MARGIN = 5;

    int getWidth() const;

    bool isOnLeft() const;

    bool isCollapsed() const;

    void toggle();

    void expand();

    void setPosition(
        SidePosition newPosition
    );

    Rect getHandleRect(
        const Rect& bounds
    ) const;

    Rect getToggleRect(
        const Rect& bounds
    ) const;

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const ToolState& tools,
        const GridSettings& settings,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    bool collapsed = false;

    SidePosition position =
        SidePosition::Right;

    int getHeaderCenterY(
        const Rect& bounds
    ) const;

    void renderDragHandle(
        const Rect& bounds,
        const ControlState& controls
    ) const;
};