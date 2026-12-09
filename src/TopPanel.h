#pragma once

#include "Panel.h"
#include "ToolState.h"
#include "TextRenderer.h"

class TopPanel
{
public:
    static constexpr int EXPANDED_HEIGHT = 60;

    static constexpr int TOOL_SIZE = 48;
    static constexpr int TOOL_MARGIN = 6;

    int getHeight() const;

    void toggle();

    Rect getToggleRect(
        const Rect& bounds
    ) const;

    Rect getSpaceRect(
        const Rect& bounds
    ) const;

    Rect getGridRect(
        const Rect& bounds,
        const ToolState& tools
    ) const;

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const ToolState& tools,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    bool collapsed = false;

    void renderTool(
        const Rect& panelBounds,
        const Rect& bounds,
        Control control,
        const ControlState& controls,
        const TextRenderer& text,
        const char* label,
        bool selected,
        int framebufferWidth,
        int framebufferHeight
    ) const;
};