#pragma once

#include "Grid.h"
#include "Panel.h"
#include "TextRenderer.h"

#include <array>
#include <string>

class GridSettings
{
public:
    void load(
        const GridDimensions& dimensions
    );

    void loadVisibility(
        const GridVisibility& value
    );

    GridVisibility getVisibility() const;

    Control detectControl(
        const Rect& bounds,
        double mouseX,
        double mouseY
    ) const;

    void activate(Control control);

    void insertCharacter(unsigned int character);

    void backspace();

    void clearFocus();

    bool hasFocus() const;

    bool getDimensions(
        GridDimensions& dimensions
    ) const;

    void setStatus(
        const std::string& message,
        bool error
    );

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    std::array<std::string, 3> values
    {
        "10", "10", "10"
    };

    GridVisibility visibility;

    int activeField = -1;

    bool replaceOnInput = false;

    std::string status;

    bool statusError = false;

    void changeDimension(
        int index,
        int increment
    );

    void setPreset(int dimension);

    void resetDefaults();

    Rect getSwitchRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getFieldRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getDecreaseRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getIncreaseRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getPresetRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getResetRect(
        const Rect& bounds
    ) const;

    Rect getApplyRect(
        const Rect& bounds
    ) const;
};