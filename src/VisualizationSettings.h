#pragma once

#include "Panel.h"
#include "AtomRenderer.h"
#include "TextRenderer.h"

#include <array>
#include <string>
#include <vector>

class VisualizationSettings
{
public:
    VisualizationSettings();

    void load(const AtomicRenderSettings& value);

    const AtomicRenderSettings& getSettings() const;

    Control detectControl(
        const Rect& bounds,
        double mouseX,
        double mouseY
    ) const;

    bool activate(Control control);

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    static constexpr int MODE_COUNT = 6;
    static constexpr int RADIUS_COUNT = 6;
    static constexpr int SWITCH_COUNT = 4;
    static constexpr int ADJUSTMENT_COUNT = 4;

    enum class ItemType
    {
        Heading,
        Description,
        Mode,
        Radius,
        Switch,
        Adjustment,
        Separator,
        Reset
    };

    struct Item
    {
        ItemType type;
        Rect bounds;
        int index = 0;
        std::string label;
    };

    AtomicRenderSettings settings;

    std::array<
        AtomicRenderSettings,
        MODE_COUNT
    > modeSettings{};

    static int getModeIndex(
        AtomicRenderMode mode
    ) noexcept;

    void resetModeSettings();

    void saveModeSettings();

    void restoreModeSettings(
        AtomicRenderMode mode
    );

    void normalizeSettings();

    bool isRadiusEnabled(int index) const;

    bool isSwitchEnabled(int index) const;

    bool isAdjustmentEnabled(int index) const;

    bool getSwitchValue(int index) const;

    std::string getAdjustmentValue(int index) const;

    std::vector<Item> buildLayout(
        const Rect& bounds
    ) const;

    static Rect getSwitchRect(
        const Rect& bounds
    );

    static Rect getAdjustmentRect(
        const Rect& bounds,
        bool increase
    );

    static bool isVisible(
        const Rect& bounds,
        const Rect& control
    ) noexcept;
};