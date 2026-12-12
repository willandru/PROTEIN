#pragma once

#include "Panel.h"
#include "AtomicRenderSettings.h"
#include "AtomicSpecies.h"
#include "TextRenderer.h"

#include <functional>
#include <string>
#include <vector>

class VisualizationSettings
{
public:

    VisualizationSettings() = default;

    void load(const AtomicRenderSettings& value);

    const AtomicRenderSettings& getSettings() const noexcept;

    void setSpecies(const AtomicSpecies* value) noexcept;

    Control detectControl(
        const Rect& bounds,
        double mouseX,
        double mouseY
    ) const;

    bool activate(Control control);

    static bool isVisualizationControl(
        Control control
    ) noexcept;

    void scroll(double offset, const Rect& bounds);

    void resetScroll() noexcept;

    void render(
        const Rect& bounds,
        const ControlState& controls,
        const TextRenderer& text,
        int framebufferWidth,
        int framebufferHeight
    ) const;

private:

    static constexpr int HEADER_HEIGHT = 32;
    static constexpr int MARGIN = 14;
    static constexpr int GAP = 6;
    static constexpr int ROW_HEIGHT = 28;
    static constexpr int CARD_HEIGHT = 88;
    static constexpr int DENSITY_CARD_HEIGHT = 72;
    static constexpr int SCROLL_STEP = 36;

    static constexpr int CONTROL_BASE = 10000;
    static constexpr int CONTROL_LIMIT = 20000;

    using Action =
        std::function<void(AtomicRenderSettings&)>;

    using FloatAccessor =
        std::function<float&(AtomicRenderSettings&)>;

    using ColorAccessor =
        std::function<glm::vec3&(AtomicRenderSettings&)>;

    using OptionAction =
        std::function<void(AtomicRenderSettings&, int)>;

    enum class ItemType
    {
        Heading,
        Description,
        Separator,
        Representation,
        Button,
        Switch,
        Value,
        Color,
        Orbital,
        DensityRepresentation
    };

    struct Item
    {
        ItemType type = ItemType::Description;

        Rect bounds{};

        Control control = Control::None;

        std::string label;

        bool selected = false;

        int index = 0;
        int electrons = 0;

        glm::vec3 color{0.0f};

        Action action;
    };

    struct Layout
    {
        Rect viewport{};

        std::vector<Item> items;

        int contentHeight = 0;
        int maximumScroll = 0;
        int nextControl = CONTROL_BASE;
    };

    AtomicRenderSettings settings;

    const AtomicSpecies* species = nullptr;

    int scrollOffset = 0;

    mutable Rect lastBounds{};
    mutable Rect cachedBounds{};

    mutable Layout cachedLayout;

    mutable bool layoutDirty = true;

    void invalidateLayout() noexcept;

    const Layout& getLayout(
        const Rect& bounds
    ) const;

    Layout buildLayout(
        const Rect& bounds
    ) const;

    static bool sameBounds(
        const Rect& first,
        const Rect& second
    ) noexcept;

    static Rect getViewport(
        const Rect& bounds
    ) noexcept;

    static Rect allocateRow(
        Layout& layout,
        int& cursor,
        int height
    );

    static void append(
        Layout& layout,
        Item item
    );

    static void addHeading(
        Layout& layout,
        int& cursor,
        const std::string& label
    );

    static void addDescription(
        Layout& layout,
        int& cursor,
        const std::string& label
    );

    static void addSeparator(
        Layout& layout,
        int& cursor
    );

    static void addButton(
        Layout& layout,
        int& cursor,
        const std::string& label,
        Action action,
        bool selected = false
    );

    static void addSwitch(
        Layout& layout,
        int& cursor,
        const std::string& label,
        bool value,
        Action action
    );

    static void addOptions(
        Layout& layout,
        int& cursor,
        const std::string& label,
        const std::vector<std::string>& options,
        int selected,
        const OptionAction& action
    );

    static void addAdjustment(
        Layout& layout,
        int& cursor,
        const std::string& label,
        float value,
        float minimum,
        float maximum,
        float step,
        const FloatAccessor& accessor,
        int precision = 2
    );

    static void addColor(
        Layout& layout,
        int& cursor,
        const std::string& label,
        const glm::vec3& color,
        const ColorAccessor& accessor
    );

    void buildRepresentation(
        Layout& layout,
        int& cursor
    ) const;

    void buildSphere(
        Layout& layout,
        int& cursor
    ) const;

    void buildOrbitals(
        Layout& layout,
        int& cursor
    ) const;

    void buildProbabilityCloud(
        Layout& layout,
        int& cursor
    ) const;

    void buildTotalDensity(
        Layout& layout,
        int& cursor
    ) const;

    void buildDensityRepresentation(
        Layout& layout,
        int& cursor
    ) const;

    void buildElectronicVisibility(
        Layout& layout,
        int& cursor,
        bool cloud
    ) const;

    void buildNucleus(
        Layout& layout,
        int& cursor
    ) const;

    void buildSelection(
        Layout& layout,
        int& cursor
    ) const;

    static void renderItem(
        const Item& item,
        const ControlState& controls,
        const Panel::TextContext& context
    );

    static void renderScrollbar(
        const Layout& layout,
        int scroll
    );

    static std::string formatValue(
        float value,
        int precision
    );

    static std::string getSubshellLabel(
        int n,
        int l
    );
};