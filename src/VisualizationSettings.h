#pragma once

#include "Panel.h"
#include "AtomRenderer.h"
#include "TextRenderer.h"

#include <array>
#include <vector>
#include <string>

class VisualizationSettings
{
public:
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

    std::array<AtomicRenderSettings, 6> modeSettings{};

    static int getModeIndex(AtomicRenderMode mode);

    void saveModeSettings();

    void restoreModeSettings(AtomicRenderMode mode);

    bool isRadiusEnabled(int index) const;

    bool isSwitchEnabled(int index) const;

    bool isAdjustmentEnabled(int index) const;

    bool getSwitchValue(int index) const;

    std::string getAdjustmentValue(int index) const;

    std::vector<Item> buildLayout(
        const Rect& bounds
    ) const;

    static Rect getSwitchRect(const Rect& bounds);

    static Rect getAdjustmentRect(
        const Rect& bounds,
        bool increase
    );

    static bool isVisible(
        const Rect& bounds,
        const Rect& control
    );
};