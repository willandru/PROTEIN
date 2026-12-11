#include "VisualizationSettings.h"
#include "VisualizationIcons.h"

#include <glad/glad.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace
{
    constexpr std::array<Control, 6> modeControls{
        Control::VisualAtomicSphere,
        Control::VisualShells,
        Control::VisualSubshells,
        Control::VisualOrbitals,
        Control::VisualProbabilityCloud,
        Control::VisualTotalDensity
    };

    constexpr std::array<const char*, 6> modeLabels{
        "Atomic sphere",
        "Shells",
        "Subshells",
        "Orbitals",
        "Probability cloud",
        "Total density"
    };

    constexpr std::array<Control, 6> radiusControls{
        Control::VisualRadiusMean,
        Control::VisualRadius90,
        Control::VisualRadius95,
        Control::VisualRadius99,
        Control::VisualRadiusCovalent,
        Control::VisualRadiusVanDerWaals
    };

    constexpr std::array<const char*, 6> radiusLabels{
        "Mean",
        "90%",
        "95%",
        "99%",
        "Covalent",
        "vdW"
    };

    constexpr std::array<Control, 4> switchControls{
        Control::VisualShowNucleus,
        Control::VisualShowElectronMarkers,
        Control::VisualShowVacantOrbitals,
        Control::VisualShowSelection
    };

    constexpr std::array<const char*, 4> switchLabels{
        "Show nucleus",
        "Electron markers",
        "Vacant orbitals",
        "Show selection"
    };

    constexpr std::array<Control, 4> decreaseControls{
        Control::VisualNuclearScaleDecrease,
        Control::VisualSurfaceOpacityDecrease,
        Control::VisualCloudOpacityDecrease,
        Control::VisualPointSizeDecrease
    };

    constexpr std::array<Control, 4> increaseControls{
        Control::VisualNuclearScaleIncrease,
        Control::VisualSurfaceOpacityIncrease,
        Control::VisualCloudOpacityIncrease,
        Control::VisualPointSizeIncrease
    };

    constexpr std::array<const char*, 4> adjustmentLabels{
        "Nuclear scale",
        "Surface opacity",
        "Cloud opacity",
        "Point size"
    };

    constexpr std::array<float, 4> minimumValues{
        1.0f,
        0.05f,
        0.01f,
        1.0f
    };

    constexpr std::array<float, 4> maximumValues{
        10000.0f,
        1.0f,
        1.0f,
        10.0f
    };

    constexpr std::array<float, 4> adjustmentSteps{
        0.0f,
        0.05f,
        0.01f,
        0.5f
    };

    std::string formatValue(
        float value,
        int precision
    )
    {
        std::ostringstream stream;

        stream.imbue(std::locale::classic());

        stream << std::fixed
               << std::setprecision(precision)
               << value;

        return stream.str();
    }

    float sanitize(
        float value,
        float fallback,
        float minimum,
        float maximum
    )
    {
        if (!std::isfinite(value))
            return fallback;

        return std::clamp(
            value,
            minimum,
            maximum
        );
    }

    float adjust(
        float value,
        float step,
        float minimum,
        float maximum
    )
    {
        const float rounded =
            std::round((value + step) * 100.0f) /
            100.0f;

        return std::clamp(
            rounded,
            minimum,
            maximum
        );
    }

    bool isRadialMode(
        AtomicRenderMode mode
    ) noexcept
    {
        return mode == AtomicRenderMode::AtomicSphere ||
               mode == AtomicRenderMode::Shells ||
               mode == AtomicRenderMode::Subshells;
    }

    bool isOrbitalMode(
        AtomicRenderMode mode
    ) noexcept
    {
        return mode == AtomicRenderMode::Orbitals ||
               mode == AtomicRenderMode::ProbabilityCloud;
    }

    bool supportsMarkers(
        AtomicRenderMode mode
    ) noexcept
    {
        return mode == AtomicRenderMode::Shells ||
               mode == AtomicRenderMode::Subshells ||
               isOrbitalMode(mode);
    }
}

VisualizationSettings::VisualizationSettings()
{
    resetModeSettings();
}

int VisualizationSettings::getModeIndex(
    AtomicRenderMode mode
) noexcept
{
    return std::clamp(
        static_cast<int>(mode) - 1,
        0,
        MODE_COUNT - 1
    );
}

void VisualizationSettings::resetModeSettings()
{
    settings = AtomicRenderSettings{};

    for (int i = 0; i < MODE_COUNT; ++i)
    {
        modeSettings[i] = AtomicRenderSettings{};

        modeSettings[i].mode =
            static_cast<AtomicRenderMode>(i + 1);
    }

    normalizeSettings();
    saveModeSettings();
}

void VisualizationSettings::normalizeSettings()
{
    const AtomicRenderSettings defaults{};

    const int mode = static_cast<int>(settings.mode);

    if (mode < 1 || mode > MODE_COUNT)
        settings.mode = defaults.mode;

    const int radius =
        static_cast<int>(settings.radiusMode);

    if (radius < 0 || radius >= RADIUS_COUNT)
    {
        settings.radiusMode =
            AtomicRadiusMode::Probability95;
    }

    if ((settings.mode == AtomicRenderMode::Shells ||
         settings.mode == AtomicRenderMode::Subshells) &&
        static_cast<int>(settings.radiusMode) > 3)
    {
        settings.radiusMode =
            AtomicRadiusMode::Probability95;
    }

    settings.nuclearScale = sanitize(
        settings.nuclearScale,
        defaults.nuclearScale,
        minimumValues[0],
        maximumValues[0]
    );

    settings.surfaceOpacity = sanitize(
        settings.surfaceOpacity,
        defaults.surfaceOpacity,
        minimumValues[1],
        maximumValues[1]
    );

    settings.cloudOpacity = sanitize(
        settings.cloudOpacity,
        defaults.cloudOpacity,
        minimumValues[2],
        maximumValues[2]
    );

    settings.pointSize = sanitize(
        settings.pointSize,
        defaults.pointSize,
        minimumValues[3],
        maximumValues[3]
    );
}

void VisualizationSettings::load(
    const AtomicRenderSettings& value
)
{
    settings = value;

    normalizeSettings();
    saveModeSettings();
}

const AtomicRenderSettings&
VisualizationSettings::getSettings() const
{
    return settings;
}

void VisualizationSettings::saveModeSettings()
{
    modeSettings[getModeIndex(settings.mode)] =
        settings;
}

void VisualizationSettings::restoreModeSettings(
    AtomicRenderMode mode
)
{
    if (settings.mode == mode)
        return;

    saveModeSettings();

    const bool showNucleus = settings.showNucleus;
    const bool showSelection = settings.showSelection;

    const float nuclearScale = settings.nuclearScale;

    settings = modeSettings[getModeIndex(mode)];

    settings.mode = mode;

    settings.showNucleus = showNucleus;
    settings.showSelection = showSelection;
    settings.nuclearScale = nuclearScale;

    normalizeSettings();
    saveModeSettings();
}

bool VisualizationSettings::isRadiusEnabled(
    int index
) const
{
    if (index < 0 || index >= RADIUS_COUNT)
        return false;

    if (!isRadialMode(settings.mode))
        return false;

    if (settings.mode == AtomicRenderMode::AtomicSphere)
        return true;

    return index < 4;
}

bool VisualizationSettings::isSwitchEnabled(
    int index
) const
{
    switch (index)
    {
        case 0:
        case 3:
            return true;

        case 1:
            return supportsMarkers(settings.mode);

        case 2:
            return isOrbitalMode(settings.mode);

        default:
            return false;
    }
}

bool VisualizationSettings::isAdjustmentEnabled(
    int index
) const
{
    switch (index)
    {
        case 0:
            return settings.showNucleus;

        case 1:
            return settings.mode !=
                AtomicRenderMode::ProbabilityCloud;

        case 2:
        case 3:
            return settings.mode ==
                AtomicRenderMode::ProbabilityCloud;

        default:
            return false;
    }
}

bool VisualizationSettings::getSwitchValue(
    int index
) const
{
    switch (index)
    {
        case 0:
            return settings.showNucleus;

        case 1:
            return settings.showElectronMarkers;

        case 2:
            return settings.showVacantOrbitals;

        case 3:
            return settings.showSelection;

        default:
            return false;
    }
}

std::string VisualizationSettings::getAdjustmentValue(
    int index
) const
{
    switch (index)
    {
        case 0:
            return formatValue(
                settings.nuclearScale,
                0
            ) + "x";

        case 1:
            return formatValue(
                settings.surfaceOpacity * 100.0f,
                0
            ) + "%";

        case 2:
            return formatValue(
                settings.cloudOpacity * 100.0f,
                0
            ) + "%";

        case 3:
            return formatValue(
                settings.pointSize,
                1
            ) + " px";

        default:
            return {};
    }
}

Rect VisualizationSettings::getSwitchRect(
    const Rect& bounds
)
{
    return {
        bounds.x + bounds.width - 44,
        bounds.centerY() - 11,
        44,
        22
    };
}

Rect VisualizationSettings::getAdjustmentRect(
    const Rect& bounds,
    bool increase
)
{
    return {
        bounds.x + bounds.width -
            (increase ? 24 : 116),
        bounds.centerY() - 12,
        24,
        24
    };
}

bool VisualizationSettings::isVisible(
    const Rect& bounds,
    const Rect& control
) noexcept
{
    return control.width > 0 &&
           control.height > 0 &&
           control.x >= bounds.x &&
           control.y >= bounds.y &&
           control.x + control.width <=
               bounds.x + bounds.width &&
           control.y + control.height <=
               bounds.y + bounds.height - 32;
}

std::vector<VisualizationSettings::Item>
VisualizationSettings::buildLayout(
    const Rect& bounds
) const
{
    std::vector<Item> items;

    items.reserve(32);

    constexpr int margin = 16;
    constexpr int gap = 6;

    const int left = bounds.x + margin;
    const int width = bounds.width - margin * 2;

    int cursor = bounds.y + bounds.height - 36;

    if (width < 150)
        return items;

    const auto row = [&](
        ItemType type,
        int height,
        int index,
        const std::string& label,
        int spacing = 4
    )
    {
        cursor -= height;

        items.push_back({
            type,
            {left, cursor, width, height},
            index,
            label
        });

        cursor -= spacing;
    };

    const auto grid = [&](
        ItemType type,
        int count,
        int height,
        const char* const* labels
    )
    {
        const int cellWidth =
            (width - gap * 2) / 3;

        if (cellWidth <= 0 || height <= 0)
            return;

        for (int i = 0; i < count; ++i)
        {
            if (i % 3 == 0)
                cursor -= height;

            items.push_back({
                type,
                {
                    left + (i % 3) *
                        (cellWidth + gap),
                    cursor,
                    cellWidth,
                    height
                },
                i,
                labels[i]
            });

            if (i % 3 == 2 || i == count - 1)
                cursor -= gap;
        }
    };

    row(
        ItemType::Heading,
        26,
        1,
        "Atomic visualization",
        8
    );

    row(
        ItemType::Heading,
        20,
        0,
        "Representation",
        6
    );

    grid(
        ItemType::Mode,
        MODE_COUNT,
        (width - gap * 2) / 3,
        modeLabels.data()
    );

    cursor -= 6;

    row(
        ItemType::Separator,
        1,
        0,
        "",
        10
    );

    row(
        ItemType::Heading,
        22,
        0,
        std::string(
            modeLabels[getModeIndex(settings.mode)]
        ) + " settings",
        8
    );

    if (isRadiusEnabled(0))
    {
        row(
            ItemType::Description,
            18,
            0,
            "Radius definition",
            5
        );

        const int count =
            settings.mode == AtomicRenderMode::AtomicSphere
                ? RADIUS_COUNT
                : 4;

        grid(
            ItemType::Radius,
            count,
            26,
            radiusLabels.data()
        );
    }

    if (settings.mode == AtomicRenderMode::Orbitals ||
        settings.mode == AtomicRenderMode::TotalDensity)
    {
        row(
            ItemType::Description,
            20,
            0,
            "Isosurface target: 90%",
            6
        );
    }

    if (settings.mode ==
        AtomicRenderMode::ProbabilityCloud)
    {
        row(
            ItemType::Description,
            20,
            0,
            "Cloud containment: 99%",
            6
        );
    }

    for (int i = 1; i < ADJUSTMENT_COUNT; ++i)
    {
        if (isAdjustmentEnabled(i))
        {
            row(
                ItemType::Adjustment,
                26,
                i,
                adjustmentLabels[i]
            );
        }
    }

    for (int i = 1; i <= 2; ++i)
    {
        if (isSwitchEnabled(i))
        {
            row(
                ItemType::Switch,
                26,
                i,
                switchLabels[i]
            );
        }
    }

    cursor -= 6;

    row(
        ItemType::Separator,
        1,
        0,
        "",
        10
    );

    row(
        ItemType::Heading,
        22,
        0,
        "General settings",
        6
    );

    row(
        ItemType::Switch,
        26,
        0,
        switchLabels[0]
    );

    if (isAdjustmentEnabled(0))
    {
        row(
            ItemType::Adjustment,
            26,
            0,
            adjustmentLabels[0]
        );
    }

    row(
        ItemType::Switch,
        26,
        3,
        switchLabels[3]
    );

    cursor -= 8;

    row(
        ItemType::Reset,
        28,
        0,
        "Reset visualization"
    );

    return items;
}

Control VisualizationSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY
) const
{
    if (!bounds.contains(mouseX, mouseY))
        return Control::None;

    const auto contains = [&](const Rect& rect)
    {
        return isVisible(bounds, rect) &&
               rect.contains(mouseX, mouseY);
    };

    for (const Item& item : buildLayout(bounds))
    {
        if (!isVisible(bounds, item.bounds))
            continue;

        const int i = item.index;

        switch (item.type)
        {
            case ItemType::Mode:
                if (contains(item.bounds))
                    return modeControls[i];
                break;

            case ItemType::Radius:
                if (contains(item.bounds))
                    return radiusControls[i];
                break;

            case ItemType::Switch:
                if (contains(getSwitchRect(item.bounds)))
                    return switchControls[i];
                break;

            case ItemType::Adjustment:
                if (contains(
                    getAdjustmentRect(item.bounds, false)
                ))
                {
                    return decreaseControls[i];
                }

                if (contains(
                    getAdjustmentRect(item.bounds, true)
                ))
                {
                    return increaseControls[i];
                }
                break;

            case ItemType::Reset:
                if (contains(item.bounds))
                    return Control::VisualReset;
                break;

            default:
                break;
        }
    }

    return Control::None;
}

bool VisualizationSettings::activate(
    Control control
)
{
    for (int i = 0; i < MODE_COUNT; ++i)
    {
        if (control == modeControls[i])
        {
            restoreModeSettings(
                static_cast<AtomicRenderMode>(i + 1)
            );

            return true;
        }
    }

    for (int i = 0; i < RADIUS_COUNT; ++i)
    {
        if (control != radiusControls[i])
            continue;

        if (!isRadiusEnabled(i))
            return false;

        settings.radiusMode =
            static_cast<AtomicRadiusMode>(i);

        saveModeSettings();

        return true;
    }

    const std::array<bool*, SWITCH_COUNT> switches{
        &settings.showNucleus,
        &settings.showElectronMarkers,
        &settings.showVacantOrbitals,
        &settings.showSelection
    };

    for (int i = 0; i < SWITCH_COUNT; ++i)
    {
        if (control != switchControls[i])
            continue;

        if (!isSwitchEnabled(i))
            return false;

        *switches[i] = !*switches[i];

        saveModeSettings();

        return true;
    }

    const std::array<float*, ADJUSTMENT_COUNT> values{
        &settings.nuclearScale,
        &settings.surfaceOpacity,
        &settings.cloudOpacity,
        &settings.pointSize
    };

    for (int i = 0; i < ADJUSTMENT_COUNT; ++i)
    {
        const bool increase =
            control == increaseControls[i];

        const bool decrease =
            control == decreaseControls[i];

        if (!increase && !decrease)
            continue;

        if (!isAdjustmentEnabled(i))
            return false;

        if (i == 0)
        {
            *values[i] = std::clamp(
                *values[i] *
                    (increase ? 10.0f : 0.1f),
                minimumValues[i],
                maximumValues[i]
            );
        }
        else
        {
            const float step = increase
                ? adjustmentSteps[i]
                : -adjustmentSteps[i];

            *values[i] = adjust(
                *values[i],
                step,
                minimumValues[i],
                maximumValues[i]
            );
        }

        saveModeSettings();

        return true;
    }

    if (control == Control::VisualReset)
    {
        resetModeSettings();

        return true;
    }

    return false;
}

void VisualizationSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    if (bounds.width <= 0 ||
        bounds.height <= 32)
    {
        return;
    }

    const auto restoreScissor = [&]()
    {
        glScissor(
            bounds.x,
            bounds.y,
            bounds.width,
            std::max(0, bounds.height - 32)
        );
    };

    const auto drawText = [&](
        const std::string& value,
        float x,
        float y,
        float size,
        float brightness = 0.85f
    )
    {
        restoreScissor();

        text.render(
            value,
            x,
            y,
            size,
            framebufferWidth,
            framebufferHeight,
            brightness,
            brightness,
            brightness
        );
    };

    const auto centered = [&](
        const Rect& rect,
        const std::string& value,
        float size,
        float y,
        float brightness = 0.90f
    )
    {
        if (rect.width <= 8 || size <= 0.0f)
            return;

        const float measured =
            text.measure(value, size);

        const float available =
            static_cast<float>(rect.width - 8);

        if (measured > available && measured > 0.0f)
            size *= available / measured;

        drawText(
            value,
            rect.centerX() -
                text.measure(value, size) * 0.5f,
            y,
            size,
            brightness
        );
    };

    const auto background = [&](
        const Rect& rect,
        Control control,
        bool selected
    )
    {
        const float shade =
            controls.pressed == control ? 0.36f :
            controls.hovered == control ? 0.27f :
            selected ? 0.23f :
            0.17f;

        Panel::renderRectangle(
            rect,
            selected ? 0.40f : 0.30f,
            selected ? 0.65f : 0.30f,
            selected ? 0.85f : 0.30f
        );

        const int border = selected ? 2 : 1;

        const Rect interior{
            rect.x + border,
            rect.y + border,
            rect.width - border * 2,
            rect.height - border * 2
        };

        if (interior.width <= 0 ||
            interior.height <= 0)
        {
            return;
        }

        Panel::renderRectangle(
            interior,
            shade,
            shade,
            shade
        );
    };

    const auto button = [&](
        const Rect& rect,
        Control control,
        const std::string& label,
        bool selected = false
    )
    {
        background(
            rect,
            control,
            selected
        );

        centered(
            rect,
            label,
            17.0f,
            rect.centerY() - 8.0f
        );
    };

    const auto fittedLabel = [&](
        const std::string& label,
        float x,
        float y,
        float size,
        float availableWidth
    )
    {
        if (availableWidth <= 0.0f)
            return;

        const float measured =
            text.measure(label, size);

        if (measured > availableWidth &&
            measured > 0.0f)
        {
            size *= availableWidth / measured;
        }

        drawText(
            label,
            x,
            y,
            size
        );
    };

    for (const Item& item : buildLayout(bounds))
    {
        const Rect& rect = item.bounds;

        if (!isVisible(bounds, rect))
            continue;

        const int i = item.index;

        switch (item.type)
        {
            case ItemType::Heading:
            {
                fittedLabel(
                    item.label,
                    static_cast<float>(rect.x),
                    rect.y + 1.0f,
                    i == 1 ? 25.0f : 21.0f,
                    static_cast<float>(rect.width)
                );

                break;
            }

            case ItemType::Description:
            {
                drawText(
                    item.label,
                    rect.x,
                    rect.y + 2.0f,
                    17.0f,
                    0.65f
                );

                break;
            }

            case ItemType::Separator:
            {
                Panel::renderRectangle(
                    rect,
                    0.28f,
                    0.28f,
                    0.28f
                );

                break;
            }

            case ItemType::Mode:
            {
                const bool selected =
                    getModeIndex(settings.mode) == i;

                background(
                    rect,
                    modeControls[i],
                    selected
                );

                VisualizationIcons::render(
                    rect,
                    i
                );

                centered(
                    rect,
                    item.label,
                    16.0f,
                    rect.y + 6.0f,
                    selected ? 1.0f : 0.85f
                );

                break;
            }

            case ItemType::Radius:
            {
                button(
                    rect,
                    radiusControls[i],
                    item.label,
                    static_cast<int>(
                        settings.radiusMode
                    ) == i
                );

                break;
            }

            case ItemType::Switch:
            {
                const Rect switchRect =
                    getSwitchRect(rect);

                fittedLabel(
                    item.label,
                    static_cast<float>(rect.x),
                    rect.centerY() - 8.0f,
                    18.0f,
                    static_cast<float>(
                        switchRect.x - rect.x - 8
                    )
                );

                Panel::renderSwitch(
                    switchRect,
                    switchControls[i],
                    controls,
                    getSwitchValue(i)
                );

                break;
            }

            case ItemType::Adjustment:
            {
                const Rect minus =
                    getAdjustmentRect(rect, false);

                const Rect plus =
                    getAdjustmentRect(rect, true);

                fittedLabel(
                    item.label,
                    static_cast<float>(rect.x),
                    rect.centerY() - 8.0f,
                    18.0f,
                    static_cast<float>(
                        minus.x - rect.x - 8
                    )
                );

                button(
                    minus,
                    decreaseControls[i],
                    "-"
                );

                button(
                    plus,
                    increaseControls[i],
                    "+"
                );

                const Rect valueRect{
                    minus.x + minus.width,
                    rect.y,
                    plus.x - minus.x - minus.width,
                    rect.height
                };

                centered(
                    valueRect,
                    getAdjustmentValue(i),
                    17.0f,
                    rect.centerY() - 8.0f
                );

                break;
            }

            case ItemType::Reset:
            {
                button(
                    rect,
                    Control::VisualReset,
                    item.label
                );

                break;
            }
        }
    }

    restoreScissor();
}