#pragma once

#include <string>

class TextRenderer;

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

    // ========================================================
    // PANELS
    // ========================================================

    TopToggle,
    BottomToggle,
    SideToggle,
    DragHandle,

    // ========================================================
    // SPACE AND GRID
    // ========================================================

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

    // ========================================================
    // ATOMIC TOOLS
    // ========================================================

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

    AtomEditTab,
    AtomElectronicTab,

    AtomXDecrease,
    AtomXIncrease,

    AtomYDecrease,
    AtomYIncrease,

    AtomZDecrease,
    AtomZIncrease,

    AtomStep05,
    AtomStep1,
    AtomStep2,
    AtomStep10,

    AtomResetPosition,

    // ========================================================
    // ATOMIC VISUALIZATION
    // ========================================================

    VisualBegin,

    VisualAtomicSphere,
    VisualOrbitals,
    VisualProbabilityCloud,
    VisualTotalDensity,

    // ========================================================
    // ATOMIC SPHERE
    // ========================================================

    VisualSphereClassic,
    VisualSphereChemical,
    VisualSphereOutline,
    VisualSphereGlass,

    VisualRadiusMean,
    VisualRadiusRMS,
    VisualRadius90,
    VisualRadius95,
    VisualRadius99,
    VisualRadiusCovalent,
    VisualRadiusVanDerWaals,

    VisualSphereColorCPK,
    VisualSphereColorProcedural,
    VisualSphereColorCustom,

    VisualSphereOpacityDecrease,
    VisualSphereOpacityIncrease,

    VisualSphereReset,

    // ========================================================
    // ATOMIC ORBITALS
    // ========================================================

    VisualOrbitalsSurface,
    VisualOrbitalsOutline,
    VisualOrbitalsWireframe,

    VisualOrbitalsColorPhase,
    VisualOrbitalsColorShell,
    VisualOrbitalsColorSubshell,
    VisualOrbitalsColorCPK,
    VisualOrbitalsColorCustom,

    VisualOrbitalsShowOccupied,
    VisualOrbitalsShowVacant,
    VisualOrbitalsLighting,

    VisualOrbitalsOpacityDecrease,
    VisualOrbitalsOpacityIncrease,

    VisualOrbitalsVacantOpacityDecrease,
    VisualOrbitalsVacantOpacityIncrease,

    VisualOrbitalsLineWidthDecrease,
    VisualOrbitalsLineWidthIncrease,

    VisualOrbitalsShowAll,
    VisualOrbitalsHideAll,

    VisualOrbitalsReset,

    // ========================================================
    // PROBABILITY CLOUD
    // ========================================================

    VisualCloudQuantum,
    VisualCloudNebula,
    VisualCloudEnergy,

    VisualCloudColorOrbital,
    VisualCloudColorShell,
    VisualCloudColorSubshell,
    VisualCloudColorCPK,
    VisualCloudColorCustom,

    VisualCloudPaletteThermal,
    VisualCloudPalettePlasma,
    VisualCloudPaletteViridis,
    VisualCloudPaletteOcean,

    VisualCloudPointSizeDecrease,
    VisualCloudPointSizeIncrease,

    VisualCloudOpacityDecrease,
    VisualCloudOpacityIncrease,

    VisualCloudBrightnessDecrease,
    VisualCloudBrightnessIncrease,

    VisualCloudContrastDecrease,
    VisualCloudContrastIncrease,

    VisualCloudSampleFractionDecrease,
    VisualCloudSampleFractionIncrease,

    VisualCloudGlowDecrease,
    VisualCloudGlowIncrease,

    VisualCloudHaloSizeDecrease,
    VisualCloudHaloSizeIncrease,

    VisualCloudLogarithmic,

    VisualCloudShowAll,
    VisualCloudHideAll,

    VisualCloudResetSkin,
    VisualCloudReset,

    // ========================================================
    // TOTAL ELECTRONIC DENSITY
    // ========================================================

    VisualDensityIsosurface,
    VisualDensityMultilayer,
    VisualDensityVolumetric,
    VisualDensityCrossSection,

    VisualDensityPaletteThermal,
    VisualDensityPaletteViridis,
    VisualDensityPaletteOcean,
    VisualDensityPalettePlasma,
    VisualDensityPaletteMonochrome,
    VisualDensityPaletteCPK,
    VisualDensityPaletteCustom,

    VisualDensityQualityLow,
    VisualDensityQualityMedium,
    VisualDensityQualityHigh,
    VisualDensityQualityUltra,

    VisualDensityThresholdDecrease,
    VisualDensityThresholdIncrease,

    VisualDensityMinThresholdDecrease,
    VisualDensityMinThresholdIncrease,

    VisualDensityMaxThresholdDecrease,
    VisualDensityMaxThresholdIncrease,

    VisualDensityOpacityDecrease,
    VisualDensityOpacityIncrease,

    VisualDensityLayersDecrease,
    VisualDensityLayersIncrease,

    VisualDensityContrastDecrease,
    VisualDensityContrastIncrease,

    VisualDensityBrightnessDecrease,
    VisualDensityBrightnessIncrease,

    VisualDensityAbsorptionDecrease,
    VisualDensityAbsorptionIncrease,

    VisualDensityLighting,
    VisualDensityLogarithmic,

    VisualDensityPlaneXY,
    VisualDensityPlaneXZ,
    VisualDensityPlaneYZ,

    VisualDensitySectionPositionDecrease,
    VisualDensitySectionPositionIncrease,

    VisualDensityShowContours,

    VisualDensityContourCountDecrease,
    VisualDensityContourCountIncrease,

    VisualDensityResetSkin,
    VisualDensityReset,

    // ========================================================
    // ATOMIC NUCLEUS
    // ========================================================

    VisualShowNucleus,

    VisualNucleusNucleons,
    VisualNucleusCompact,
    VisualNucleusLuminous,

    VisualNuclearScaleDecrease,
    VisualNuclearScaleIncrease,

    VisualNucleusOpacityDecrease,
    VisualNucleusOpacityIncrease,

    VisualNucleusShowProtons,
    VisualNucleusShowNeutrons,

    VisualNucleusLighting,

    VisualNucleonScaleDecrease,
    VisualNucleonScaleIncrease,

    VisualNucleusShininessDecrease,
    VisualNucleusShininessIncrease,

    VisualNucleusBrightnessDecrease,
    VisualNucleusBrightnessIncrease,

    VisualNucleusGlowDecrease,
    VisualNucleusGlowIncrease,

    VisualNucleusHaloScaleDecrease,
    VisualNucleusHaloScaleIncrease,

    VisualNucleusResetSkin,
    VisualNucleusReset,

    // ========================================================
    // SELECTION INDICATOR
    // ========================================================

    VisualShowSelection,

    VisualSelectionOpacityDecrease,
    VisualSelectionOpacityIncrease,

    VisualSelectionLineWidthDecrease,
    VisualSelectionLineWidthIncrease,

    VisualSelectionRadiusDecrease,
    VisualSelectionRadiusIncrease,

    VisualSelectionReset,

    // ========================================================
    // COLOR EDITOR
    // ========================================================

    VisualColorRedDecrease,
    VisualColorRedIncrease,

    VisualColorGreenDecrease,
    VisualColorGreenIncrease,

    VisualColorBlueDecrease,
    VisualColorBlueIncrease,

    VisualColorTargetPrevious,
    VisualColorTargetNext,

    // ========================================================
    // ELECTRONIC VISIBILITY
    // ========================================================

    VisualShell1,
    VisualShell2,
    VisualShell3,
    VisualShell4,
    VisualShell5,
    VisualShell6,
    VisualShell7,

    VisualSubshellS,
    VisualSubshellP,
    VisualSubshellD,
    VisualSubshellF,
    VisualSubshellG,
    VisualSubshellH,
    VisualSubshellI,

    // Reserved range for individual orbital controls.
    //
    // For n = 1...7:
    //
    // Sum(n^2) = 140 orbital identities.

    VisualOrbitalFirst,

    VisualOrbitalLast =
        static_cast<int>(VisualOrbitalFirst) + 139,

    // ========================================================
    // VISUALIZATION SECTIONS
    // ========================================================

    VisualRepresentationSection,
    VisualAppearanceSection,
    VisualElectronicSection,
    VisualNucleusSection,
    VisualSelectionSection,

    VisualScrollUp,
    VisualScrollDown,

    VisualResetCurrentMode,
    VisualReset,

    VisualEnd
};

// ============================================================
// CONTROL CLASSIFICATION
// ============================================================

constexpr bool isVisualizationControl(
    Control control
) noexcept
{
    return
        static_cast<int>(control) >
            static_cast<int>(Control::VisualBegin) &&
        static_cast<int>(control) <
            static_cast<int>(Control::VisualEnd);
}

constexpr bool isIndividualOrbitalControl(
    Control control
) noexcept
{
    return
        static_cast<int>(control) >=
            static_cast<int>(Control::VisualOrbitalFirst) &&
        static_cast<int>(control) <=
            static_cast<int>(Control::VisualOrbitalLast);
}

// ============================================================
// RECTANGLE
// ============================================================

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

    bool contains(
        const Rect& other
    ) const;

    Rect inset(int margin) const;
};

// ============================================================
// CONTROL STATE
// ============================================================

struct ControlState
{
    Control hovered = Control::None;

    Control pressed = Control::None;
};

// ============================================================
// PANEL GRAPHICS
// ============================================================

namespace Panel
{
    struct Color
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
    };

    struct TextContext
    {
        const TextRenderer& renderer;

        int framebufferWidth;
        int framebufferHeight;

        Rect clip;
    };

    struct ButtonStyle
    {
        Color border{
            0.29f,
            0.29f,
            0.31f
        };

        Color selectedBorder{
            0.39f,
            0.57f,
            0.77f
        };

        Color text{
            0.90f,
            0.90f,
            0.90f
        };

        float normalShade = 0.17f;
        float hoveredShade = 0.27f;
        float pressedShade = 0.34f;
        float selectedShade = 0.23f;

        float selectedBlue = 0.06f;

        int borderWidth = 1;
        int selectedBorderWidth = 2;

        float fontSize = 18.0f;
        float baselineOffset = 7.0f;
    };

    // ========================================================
    // CLIPPING
    // ========================================================

    void setClip(
        const Rect& bounds
    );

    // ========================================================
    // GRAPHICAL PRIMITIVES
    // ========================================================

    void renderRectangle(
        const Rect& bounds,
        float r,
        float g,
        float b
    );

    void renderRectangle(
        const Rect& bounds,
        const Color& color
    );

    void renderLine(
        int x0,
        int y0,
        int x1,
        int y1,
        int thickness,
        const Color& color
    );

    void renderDisc(
        int centerX,
        int centerY,
        int radius,
        const Color& color
    );

    void renderEllipse(
        int centerX,
        int centerY,
        float radiusX,
        float radiusY,
        float rotation,
        const Color& color,
        int thickness = 1
    );

    void renderSphere(
        int centerX,
        int centerY,
        int radius,
        const Color& color
    );

    // ========================================================
    // TEXT
    // ========================================================

    void renderText(
        const TextContext& context,
        const std::string& value,
        float x,
        float y,
        float size,
        const Color& color = {
            0.90f,
            0.90f,
            0.90f
        }
    );

    float fitText(
        const TextContext& context,
        const std::string& value,
        float size,
        float availableWidth
    );

    void renderFittedText(
        const TextContext& context,
        const std::string& value,
        float x,
        float y,
        float size,
        float availableWidth,
        const Color& color = {
            0.90f,
            0.90f,
            0.90f
        }
    );

    void renderCenteredText(
        const TextContext& context,
        const Rect& bounds,
        const std::string& value,
        float size,
        float baseline,
        const Color& color = {
            0.90f,
            0.90f,
            0.90f
        }
    );

    // ========================================================
    // BUTTONS
    // ========================================================

    Color renderButtonBackground(
        const Rect& bounds,
        Control control,
        const ControlState& state,
        bool selected,
        const ButtonStyle& style = ButtonStyle{}
    );

    void renderButton(
        const TextContext& context,
        const Rect& bounds,
        Control control,
        const ControlState& state,
        const std::string& label,
        bool selected = false,
        const ButtonStyle& style = ButtonStyle{}
    );

    // ========================================================
    // INPUT FIELDS
    // ========================================================

    void renderField(
        const TextContext& context,
        const Rect& bounds,
        Control control,
        const ControlState& state,
        const std::string& value,
        bool active,
        bool centered = false
    );

    // ========================================================
    // CONTROL BACKGROUNDS
    // ========================================================

    float renderControlBackground(
        const Rect& bounds,
        Control control,
        const ControlState& state
    );

    // ========================================================
    // NAVIGATION
    // ========================================================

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

    // ========================================================
    // SWITCHES
    // ========================================================

    void renderSwitch(
        const Rect& bounds,
        Control control,
        const ControlState& state,
        bool enabled
    );
}