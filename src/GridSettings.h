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
        "100", "100", "100"
    };

    int activeField = -1;

    bool replaceOnInput = false;

    std::string status;

    bool statusError = false;

    Rect getFieldRect(
        const Rect& bounds,
        int index
    ) const;

    Rect getApplyRect(
        const Rect& bounds
    ) const;
};