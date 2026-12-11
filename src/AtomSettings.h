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
    enum class Tab
    {
        Edit,
        Electronic
    };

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
    Tab getTab() const noexcept;

    double getMovementStep() const noexcept;

    bool movePosition(Control control);

    void resetPosition();

    void restorePosition(
        const glm::dvec3& position
    );

    static bool isMovementControl(
        Control control
    ) noexcept;

    static bool isStepControl(
        Control control
    ) noexcept;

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
    inline static constexpr std::array<Control, 3>
        coordinateControls{
            Control::AtomX,
            Control::AtomY,
            Control::AtomZ
        };

    inline static constexpr std::array<Control, 3>
        decreaseControls{
            Control::AtomXDecrease,
            Control::AtomYDecrease,
            Control::AtomZDecrease
        };

    inline static constexpr std::array<Control, 3>
        increaseControls{
            Control::AtomXIncrease,
            Control::AtomYIncrease,
            Control::AtomZIncrease
        };

    inline static constexpr std::array<Control, 4>
        stepControls{
            Control::AtomStep05,
            Control::AtomStep1,
            Control::AtomStep2,
            Control::AtomStep10
        };

    inline static constexpr std::array<double, 4>
        stepValues{
            0.5, 1.0, 2.0, 10.0
        };

    struct Layout
    {
        Rect clip;
        Rect header;
        Rect content;
        Rect footer;

        Rect title;
        Rect identity;

        std::array<Rect, 2> tabs;

        Rect speciesLabel;
        Rect previous;
        Rect next;
        Rect species;

        Rect positionLabel;

        std::array<Rect, 3> coordinateLabels;
        std::array<Rect, 3> fields;
        std::array<Rect, 3> decrease;
        std::array<Rect, 3> increase;

        Rect stepLabel;
        std::array<Rect, 4> steps;

        Rect reset;
        Rect shells;
        Rect electronic;

        Rect action;
        Rect status;
    };

    const AtomicCatalog& catalog;

    std::size_t selectedIndex = 0;
    std::uint64_t editingId = 0;

    Tab activeTab = Tab::Edit;

    double movementStep = 1.0;

    std::string speciesValue;

    std::array<std::string, 3> coordinates{
        "0.0", "0.0", "0.0"
    };

    int activeField = -1;
    bool replaceOnInput = false;

    std::string status;
    bool statusError = false;

    static Layout buildLayout(const Rect& bounds);

    const AtomicSpecies* getSelectedSpecies() const;

    std::string* getActiveValue();

    void synchronizeSpecies();
    void changeSpecies(int direction);

    void clearStatus();

    void renderHeader(
        const Layout& layout,
        const ControlState& controls,
        const Panel::TextContext& context,
        const AtomicSpecies* species,
        bool editing
    ) const;

    void renderEdit(
        const Layout& layout,
        const ControlState& controls,
        const Panel::TextContext& context,
        const AtomicSpecies* species
    ) const;

    void renderElectronic(
        const Layout& layout,
        const Panel::TextContext& context,
        const AtomicSpecies* species
    ) const;

    void renderFooter(
        const Layout& layout,
        const ControlState& controls,
        const Panel::TextContext& context,
        bool editing
    ) const;
};