#include "VisualizationSettings.h"
#include "VisualizationIcons.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace
{
    constexpr Control modeControls[] =
    {
        Control::VisualAtomicSphere,
        Control::VisualShells,
        Control::VisualSubshells,
        Control::VisualOrbitals,
        Control::VisualProbabilityCloud,
        Control::VisualTotalDensity
    };

    constexpr const char* modeLabels[] =
    {
        "Atomic sphere",
        "Shells",
        "Subshells",
        "Orbitals",
        "Probability cloud",
        "Total density"
    };

    constexpr Control radiusControls[] =
    {
        Control::VisualRadiusMean,
        Control::VisualRadius90,
        Control::VisualRadius95,
        Control::VisualRadius99,
        Control::VisualRadiusCovalent,
        Control::VisualRadiusVanDerWaals
    };

    constexpr const char* radiusLabels[] =
    {
        "Mean", "90%", "95%", "99%", "Covalent", "vdW"
    };

    constexpr Control switchControls[] =
    {
        Control::VisualShowNucleus,
        Control::VisualShowElectronMarkers,
        Control::VisualShowVacantOrbitals,
        Control::VisualShowSelection
    };

    constexpr const char* switchLabels[] =
    {
        "Show nucleus",
        "Electron markers",
        "Vacant orbitals",
        "Show selection"
    };

    constexpr Control decreaseControls[] =
    {
        Control::VisualNuclearScaleDecrease,
        Control::VisualSurfaceOpacityDecrease,
        Control::VisualCloudOpacityDecrease,
        Control::VisualPointSizeDecrease
    };

    constexpr Control increaseControls[] =
    {
        Control::VisualNuclearScaleIncrease,
        Control::VisualSurfaceOpacityIncrease,
        Control::VisualCloudOpacityIncrease,
        Control::VisualPointSizeIncrease
    };

    constexpr const char* adjustmentLabels[] =
    {
        "Nuclear scale",
        "Surface opacity",
        "Cloud opacity",
        "Point size"
    };

    std::string formatValue(float value, int precision)
    {
        std::ostringstream stream;

        stream << std::fixed
               << std::setprecision(precision)
               << value;

        return stream.str();
    }

    float adjust(
        float value,
        float step,
        float minimum,
        float maximum
    )
    {
        return std::clamp(
            std::round((value + step) * 100.0f) / 100.0f,
            minimum,
            maximum
        );
    }
}

int VisualizationSettings::getModeIndex(
    AtomicRenderMode mode
)
{
    return std::clamp(
        static_cast<int>(mode) - 1, 0, 5
    );
}

void VisualizationSettings::load(
    const AtomicRenderSettings& value
)
{
    settings = value;
    saveModeSettings();
}

const AtomicRenderSettings&
VisualizationSettings::getSettings() const
{
    return settings;
}

void VisualizationSettings::saveModeSettings()
{
    modeSettings[getModeIndex(settings.mode)] = settings;
}

void VisualizationSettings::restoreModeSettings(
    AtomicRenderMode mode
)
{
    saveModeSettings();

    AtomicRenderSettings previous = settings;

    settings = modeSettings[getModeIndex(mode)];

    settings.mode = mode;
    settings.showNucleus = previous.showNucleus;
    settings.showSelection = previous.showSelection;
    settings.nuclearScale = previous.nuclearScale;

    if (
        (mode == AtomicRenderMode::Shells ||
         mode == AtomicRenderMode::Subshells) &&
        static_cast<int>(settings.radiusMode) > 3
    )
    {
        settings.radiusMode =
            AtomicRadiusMode::Probability95;
    }

    saveModeSettings();
}

bool VisualizationSettings::isRadiusEnabled(int index) const
{
    if (index < 0 || index >= 6)
        return false;

    if (settings.mode == AtomicRenderMode::AtomicSphere)
        return true;

    return index < 4 &&
        (settings.mode == AtomicRenderMode::Shells ||
         settings.mode == AtomicRenderMode::Subshells);
}

bool VisualizationSettings::isSwitchEnabled(int index) const
{
    switch (index)
    {
        case 0:
        case 3:
            return true;

        case 1:
            return settings.mode == AtomicRenderMode::Shells ||
                   settings.mode == AtomicRenderMode::Subshells ||
                   settings.mode == AtomicRenderMode::Orbitals ||
                   settings.mode == AtomicRenderMode::ProbabilityCloud;

        case 2:
            return settings.mode == AtomicRenderMode::Orbitals ||
                   settings.mode == AtomicRenderMode::ProbabilityCloud;

        default:
            return false;
    }
}

bool VisualizationSettings::isAdjustmentEnabled(int index) const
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

bool VisualizationSettings::getSwitchValue(int index) const
{
    switch (index)
    {
        case 0: return settings.showNucleus;
        case 1: return settings.showElectronMarkers;
        case 2: return settings.showVacantOrbitals;
        case 3: return settings.showSelection;
        default: return false;
    }
}

std::string VisualizationSettings::getAdjustmentValue(
    int index
) const
{
    switch (index)
    {
        case 0:
            return formatValue(settings.nuclearScale, 0) + "x";

        case 1:
            return formatValue(
                settings.surfaceOpacity * 100.0f, 0
            ) + "%";

        case 2:
            return formatValue(
                settings.cloudOpacity * 100.0f, 0
            ) + "%";

        case 3:
            return formatValue(settings.pointSize, 1) + " px";

        default:
            return "";
    }
}

Rect VisualizationSettings::getSwitchRect(
    const Rect& bounds
)
{
    return
    {
        bounds.x + bounds.width - 44,
        bounds.centerY() - 11,
        44, 22
    };
}

Rect VisualizationSettings::getAdjustmentRect(
    const Rect& bounds,
    bool increase
)
{
    return
    {
        bounds.x + bounds.width - (increase ? 24 : 116),
        bounds.centerY() - 12,
        24, 24
    };
}

bool VisualizationSettings::isVisible(
    const Rect& bounds,
    const Rect& control
)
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

    constexpr int margin = 16;
    constexpr int gap = 6;

    int left = bounds.x + margin;
    int width = bounds.width - margin * 2;
    int cursor = bounds.y + bounds.height - 36;

    if (width <= 0)
        return items;

    auto row = [&](
        ItemType type,
        int height,
        int index,
        const std::string& label,
        int spacing = 4
    )
    {
        cursor -= height;

        items.push_back(
            {type, {left, cursor, width, height}, index, label}
        );

        cursor -= spacing;
    };

    auto grid = [&](
        ItemType type,
        int count,
        int height,
        const char* const* labels
    )
    {
        int size = (width - gap * 2) / 3;

        for (int i = 0; i < count; ++i)
        {
            if (i % 3 == 0)
                cursor -= height;

            items.push_back(
                {
                    type,
                    {
                        left + (i % 3) * (size + gap),
                        cursor,
                        size,
                        height
                    },
                    i,
                    labels[i]
                }
            );

            if (i % 3 == 2 || i == count - 1)
                cursor -= gap;
        }
    };

    row(ItemType::Heading, 26, 1, "Atomic visualization", 8);
    row(ItemType::Heading, 20, 0, "Representation", 6);

    grid(
        ItemType::Mode,
        6,
        (width - gap * 2) / 3,
        modeLabels
    );

    cursor -= 6;

    row(ItemType::Separator, 1, 0, "", 10);

    row(
        ItemType::Heading,
        22,
        0,
        std::string(modeLabels[getModeIndex(settings.mode)]) +
            " settings",
        8
    );

    if (isRadiusEnabled(0))
    {
        row(ItemType::Description, 18, 0, "Radius definition", 5);

        grid(
            ItemType::Radius,
            settings.mode == AtomicRenderMode::AtomicSphere ? 6 : 4,
            26,
            radiusLabels
        );
    }

    if (settings.mode == AtomicRenderMode::Orbitals ||
        settings.mode == AtomicRenderMode::TotalDensity)
    {
        row(
            ItemType::Description,
            20, 0,
            "Isosurface containment: 90%",
            6
        );
    }

    for (int i = 1; i < 4; ++i)
    {
        if (isAdjustmentEnabled(i))
            row(ItemType::Adjustment, 26, i, adjustmentLabels[i]);
    }

    for (int i = 1; i <= 2; ++i)
    {
        if (isSwitchEnabled(i))
            row(ItemType::Switch, 26, i, switchLabels[i]);
    }

    cursor -= 6;

    row(ItemType::Separator, 1, 0, "", 10);
    row(ItemType::Heading, 22, 0, "General settings", 6);
    row(ItemType::Switch, 26, 0, switchLabels[0]);

    if (isAdjustmentEnabled(0))
        row(ItemType::Adjustment, 26, 0, adjustmentLabels[0]);

    row(ItemType::Switch, 26, 3, switchLabels[3]);

    cursor -= 8;

    row(ItemType::Reset, 28, 0, "Reset visualization");

    return items;
}

Control VisualizationSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY
) const
{
    auto contains = [&](const Rect& rect)
    {
        return isVisible(bounds, rect) &&
               rect.contains(mouseX, mouseY);
    };

    for (const Item& item : buildLayout(bounds))
    {
        if (!isVisible(bounds, item.bounds))
            continue;

        switch (item.type)
        {
            case ItemType::Mode:
                if (contains(item.bounds))
                    return modeControls[item.index];
                break;

            case ItemType::Radius:
                if (contains(item.bounds))
                    return radiusControls[item.index];
                break;

            case ItemType::Switch:
                if (contains(getSwitchRect(item.bounds)))
                    return switchControls[item.index];
                break;

            case ItemType::Adjustment:
                if (contains(getAdjustmentRect(item.bounds, false)))
                    return decreaseControls[item.index];

                if (contains(getAdjustmentRect(item.bounds, true)))
                    return increaseControls[item.index];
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

bool VisualizationSettings::activate(Control control)
{
    for (int i = 0; i < 6; ++i)
    {
        if (control == modeControls[i])
        {
            restoreModeSettings(
                static_cast<AtomicRenderMode>(i + 1)
            );

            return true;
        }

        if (control == radiusControls[i])
        {
            if (!isRadiusEnabled(i))
                return false;

            settings.radiusMode =
                static_cast<AtomicRadiusMode>(i);

            saveModeSettings();

            return true;
        }
    }

    bool* switches[] =
    {
        &settings.showNucleus,
        &settings.showElectronMarkers,
        &settings.showVacantOrbitals,
        &settings.showSelection
    };

    float* values[] =
    {
        &settings.nuclearScale,
        &settings.surfaceOpacity,
        &settings.cloudOpacity,
        &settings.pointSize
    };

    constexpr float steps[] = {0.0f, 0.05f, 0.01f, 0.5f};
    constexpr float minimum[] = {1.0f, 0.05f, 0.01f, 1.0f};
    constexpr float maximum[] = {10000.0f, 1.0f, 1.0f, 10.0f};

    for (int i = 0; i < 4; ++i)
    {
        if (control == switchControls[i])
        {
            if (!isSwitchEnabled(i))
                return false;

            *switches[i] = !*switches[i];

            saveModeSettings();

            return true;
        }

        bool increase = control == increaseControls[i];
        bool decrease = control == decreaseControls[i];

        if (!increase && !decrease)
            continue;

        if (!isAdjustmentEnabled(i))
            return false;

        if (i == 0)
        {
            *values[i] = std::clamp(
                *values[i] * (increase ? 10.0f : 0.1f),
                minimum[i],
                maximum[i]
            );
        }
        else
        {
            *values[i] = adjust(
                *values[i],
                increase ? steps[i] : -steps[i],
                minimum[i],
                maximum[i]
            );
        }

        saveModeSettings();

        return true;
    }

    if (control == Control::VisualReset)
    {
        settings = AtomicRenderSettings{};

        modeSettings.fill(AtomicRenderSettings{});

        saveModeSettings();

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
    auto drawText = [&](
        const std::string& value,
        float x,
        float y,
        float size,
        float brightness = 0.85f
    )
    {
        glScissor(
            bounds.x,
            bounds.y,
            bounds.width,
            std::max(0, bounds.height - 32)
        );

        text.render(
            value, x, y, size,
            framebufferWidth,
            framebufferHeight,
            brightness,
            brightness,
            brightness
        );
    };

    auto centered = [&](
        const Rect& rect,
        const std::string& value,
        float size,
        float y,
        float brightness = 0.90f
    )
    {
        float measured = text.measure(value, size);

        if (measured > rect.width - 8)
            size *= (rect.width - 8) / measured;

        drawText(
            value,
            rect.centerX() - text.measure(value, size) * 0.5f,
            y,
            size,
            brightness
        );
    };

    auto background = [&](
        const Rect& rect,
        Control control,
        bool selected
    )
    {
        float shade =
            controls.pressed == control ? 0.36f :
            controls.hovered == control ? 0.27f :
            selected ? 0.23f : 0.17f;

        Panel::renderRectangle(
            rect,
            selected ? 0.40f : 0.30f,
            selected ? 0.65f : 0.30f,
            selected ? 0.85f : 0.30f
        );

        int border = selected ? 2 : 1;

        Panel::renderRectangle(
            {
                rect.x + border,
                rect.y + border,
                rect.width - 2 * border,
                rect.height - 2 * border
            },
            shade, shade, shade
        );
    };

    auto button = [&](
        const Rect& rect,
        Control control,
        const std::string& label,
        bool selected = false
    )
    {
        background(rect, control, selected);

        centered(
            rect, label, 17.0f,
            rect.centerY() - 8.0f
        );
    };

    for (const Item& item : buildLayout(bounds))
    {
        const Rect& rect = item.bounds;

        if (!isVisible(bounds, rect))
            continue;

        int i = item.index;

        switch (item.type)
        {
            case ItemType::Heading:
                drawText(
                    item.label,
                    rect.x,
                    rect.y + 1.0f,
                    i == 1 ? 25.0f : 21.0f,
                    0.95f
                );
                break;

            case ItemType::Description:
                drawText(
                    item.label,
                    rect.x,
                    rect.y + 2.0f,
                    17.0f,
                    0.65f
                );
                break;

            case ItemType::Separator:
                Panel::renderRectangle(
                    rect, 0.28f, 0.28f, 0.28f
                );
                break;

            case ItemType::Mode:
            {
                bool selected = getModeIndex(settings.mode) == i;

                background(rect, modeControls[i], selected);

                VisualizationIcons::render(rect, i);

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
                button(
                    rect,
                    radiusControls[i],
                    item.label,
                    static_cast<int>(settings.radiusMode) == i
                );
                break;

            case ItemType::Switch:
                drawText(
                    item.label,
                    rect.x,
                    rect.centerY() - 8.0f,
                    18.0f
                );

                Panel::renderSwitch(
                    getSwitchRect(rect),
                    switchControls[i],
                    controls,
                    getSwitchValue(i)
                );
                break;

            case ItemType::Adjustment:
            {
                Rect minus = getAdjustmentRect(rect, false);
                Rect plus = getAdjustmentRect(rect, true);

                drawText(
                    item.label,
                    rect.x,
                    rect.centerY() - 8.0f,
                    18.0f
                );

                button(minus, decreaseControls[i], "-");
                button(plus, increaseControls[i], "+");

                Rect valueRect =
                {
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
                button(
                    rect,
                    Control::VisualReset,
                    item.label
                );
                break;
        }
    }
}