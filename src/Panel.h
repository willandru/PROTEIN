#pragma once

inline constexpr int PANEL_GAP = 1;
inline constexpr int COLLAPSED_SIZE = 28;

inline constexpr int BUTTON_SIZE = 24;
inline constexpr int BUTTON_MARGIN = 2;

enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

enum class Control
{
    None,
    TopToggle,
    BottomToggle,
    SideToggle,
    DragHandle,
    SpaceTool,
    GridTool,
    GridX,
    GridY,
    GridZ,
    GridApply
};

struct Rect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    int centerX() const;
    int centerY() const;

    bool contains(
        double px,
        double py
    ) const;
};

struct ControlState
{
    Control hovered = Control::None;
    Control pressed = Control::None;
};

namespace Panel
{
    void renderRectangle(
        const Rect& bounds,
        float r,
        float g,
        float b
    );

    float renderControlBackground(
        const Rect& bounds,
        Control control,
        const ControlState& state
    );

    void renderChevron(
        const Rect& bounds,
        Direction direction,
        float brightness
    );

    void renderToggleButton(
        const Rect& bounds,
        Control control,
        Direction direction,
        const ControlState& state
    );
}