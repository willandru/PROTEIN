#pragma once

constexpr int PANEL_GAP = 1;
constexpr int COLLAPSED_SIZE = 28;
constexpr int BUTTON_SIZE = 24;
constexpr int BUTTON_MARGIN = 2;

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

    GridXDecrease,
    GridXIncrease,
    GridYDecrease,
    GridYIncrease,
    GridZDecrease,
    GridZIncrease,

    GridShowAxes,
    GridShowCenter,
    GridShowGrid,
    GridShowPoints,

    GridPreset10,
    GridPreset20,
    GridPreset50,
    GridPreset100,

    GridReset,
    GridApply,

    AtomsTool,
    AddAtomTool,
    VisualizationTool,

    AtomPrevious,
    AtomNext,
    AtomSpecies,

    AtomX,
    AtomY,
    AtomZ,

    AtomAdd,
    AtomApply,

    SceneRow,
    SceneDelete,

    VisualAtomicSphere,
    VisualShells,
    VisualSubshells,
    VisualOrbitals,
    VisualProbabilityCloud,
    VisualTotalDensity,

    VisualRadiusMean,
    VisualRadius90,
    VisualRadius95,
    VisualRadius99,
    VisualRadiusCovalent,
    VisualRadiusVanDerWaals,

    VisualShowNucleus,
    VisualShowElectronMarkers,
    VisualShowVacantOrbitals,
    VisualShowSelection,

    VisualNuclearScaleDecrease,
    VisualNuclearScaleIncrease,

    VisualSurfaceOpacityDecrease,
    VisualSurfaceOpacityIncrease,

    VisualCloudOpacityDecrease,
    VisualCloudOpacityIncrease,

    VisualPointSizeDecrease,
    VisualPointSizeIncrease,

    VisualReset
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
        double mouseX,
        double mouseY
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

    void renderSwitch(
        const Rect& bounds,
        Control control,
        const ControlState& state,
        bool enabled
    );
}