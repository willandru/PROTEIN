#pragma once

#include "Panel.h"
#include "AtomicScene.h"
#include "TextRenderer.h"
#include "ToolState.h"

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

class AtomSettings
{
public:
    explicit AtomSettings(const AtomicCatalog& catalog);

    void beginAdd();

    void beginEdit(const AtomicInstance& instance);

    Control detectControl(
        const Rect& bounds,
        Tool tool,
        double mouseX,
        double mouseY
    ) const;

    void activate(Control control);

    void insertCharacter(unsigned int codepoint);

    void backspace();

    void clearFocus();

    bool hasFocus() const;

    bool getAtom(
        int& speciesId,
        glm::dvec3& position
    ) const;

    std::uint64_t getEditingId() const;

    void setStatus(
        const std::string& message,
        bool error
    );

    void render(
        const Rect& bounds,
        const ControlState& controls,
        Tool tool,
        const AtomicScene& scene,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:
    const AtomicCatalog& catalog;

    std::size_t selectedIndex = 0;
    std::uint64_t editingId = 0;

    std::string speciesValue;

    std::array<std::string, 3> coordinates{
        "0.0", "0.0", "0.0"
    };

    int activeField = -1;
    bool replaceOnInput = false;

    std::string status;
    bool statusError = false;

    Rect getPreviousRect(const Rect& bounds) const;
    Rect getNextRect(const Rect& bounds) const;
    Rect getSpeciesRect(const Rect& bounds) const;
    Rect getFieldRect(const Rect& bounds, int index) const;
    Rect getActionRect(const Rect& bounds) const;

    const AtomicSpecies* getSelectedSpecies() const;

    std::string* getActiveValue();

    void synchronizeSpecies();
    void changeSpecies(int direction);

    static bool isVisible(
        const Rect& bounds,
        const Rect& control
    ) noexcept;
};