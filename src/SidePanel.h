#pragma once

#include "Panel.h"
#include "ToolState.h"
#include "GridSettings.h"
#include "AtomSettings.h"
#include "VisualizationSettings.h"
#include "AtomicScene.h"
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
    static constexpr int HEADER_HEIGHT = 32;

    int getWidth() const;

    bool isOnLeft() const;

    bool isCollapsed() const;

    void toggle();

    void expand();

    void setPosition(SidePosition value);

    Rect getHandleRect(const Rect& bounds) const;

    Rect getToggleRect(const Rect& bounds) const;

    void render(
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
    ) const;

private:
    bool collapsed = false;

    SidePosition position = SidePosition::Right;

    int getHeaderCenterY(const Rect& bounds) const;

    void renderDragHandle(
        const Rect& bounds,
        const ControlState& controls
    ) const;
};