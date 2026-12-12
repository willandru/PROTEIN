#include "VisualizationSettings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <utility>

// ============================================================
// FORMATTING
// ============================================================

std::string VisualizationSettings::formatValue(
    float value,
    int precision
)
{
    if (!std::isfinite(value))
        return "--";

    std::ostringstream stream;

    stream.imbue(std::locale::classic());

    stream << std::fixed
           << std::setprecision(precision)
           << value;

    return stream.str();
}

std::string VisualizationSettings::getSubshellLabel(
    int n,
    int l
)
{
    constexpr std::array<char, 7> names{
        's', 'p', 'd', 'f', 'g', 'h', 'i'
    };

    if (l < 0 || l >= static_cast<int>(names.size()))
        return std::to_string(n) + "?";

    return std::to_string(n) + names[l];
}

// ============================================================
// BASIC LAYOUT
// ============================================================

Rect VisualizationSettings::getViewport(
    const Rect& bounds
) noexcept
{
    return {
        bounds.x,
        bounds.y,
        bounds.width,
        std::max(0, bounds.height - HEADER_HEIGHT)
    };
}

Rect VisualizationSettings::allocateRow(
    Layout& layout,
    int& cursor,
    int height
)
{
    cursor -= height;

    const Rect result{
        layout.viewport.x + MARGIN,
        cursor,
        std::max(
            0,
            layout.viewport.width - 2 * MARGIN - 6
        ),
        height
    };

    cursor -= GAP;

    return result;
}

void VisualizationSettings::append(
    Layout& layout,
    Item item
)
{
    if (item.action && layout.nextControl < CONTROL_LIMIT)
    {
        item.control = static_cast<Control>(
            layout.nextControl++
        );
    }

    layout.items.push_back(std::move(item));
}

void VisualizationSettings::addHeading(
    Layout& layout,
    int& cursor,
    const std::string& label
)
{
    Item item;

    item.type = ItemType::Heading;
    item.bounds = allocateRow(layout, cursor, 26);
    item.label = label;

    append(layout, std::move(item));
}

void VisualizationSettings::addDescription(
    Layout& layout,
    int& cursor,
    const std::string& label
)
{
    Item item;

    item.type = ItemType::Description;
    item.bounds = allocateRow(layout, cursor, 20);
    item.label = label;

    append(layout, std::move(item));
}

void VisualizationSettings::addSeparator(
    Layout& layout,
    int& cursor
)
{
    cursor -= 4;

    Item item;

    item.type = ItemType::Separator;
    item.bounds = allocateRow(layout, cursor, 1);

    append(layout, std::move(item));

    cursor -= 4;
}

// ============================================================
// BUTTONS AND SWITCHES
// ============================================================

void VisualizationSettings::addButton(
    Layout& layout,
    int& cursor,
    const std::string& label,
    Action action,
    bool selected
)
{
    Item item;

    item.type = ItemType::Button;
    item.bounds = allocateRow(layout, cursor, ROW_HEIGHT);
    item.label = label;
    item.selected = selected;
    item.action = std::move(action);

    append(layout, std::move(item));
}

void VisualizationSettings::addSwitch(
    Layout& layout,
    int& cursor,
    const std::string& label,
    bool value,
    Action action
)
{
    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        std::max(0, row.width - 54),
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item item;

    item.type = ItemType::Switch;

    item.bounds = {
        row.x + row.width - 44,
        row.centerY() - 11,
        44,
        22
    };

    item.selected = value;
    item.action = std::move(action);

    append(layout, std::move(item));
}

// ============================================================
// OPTION SELECTORS
// ============================================================

void VisualizationSettings::addOptions(
    Layout& layout,
    int& cursor,
    const std::string& label,
    const std::vector<std::string>& options,
    int selected,
    const OptionAction& action
)
{
    if (options.empty() || !action)
        return;

    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    const int count = static_cast<int>(options.size());

    const int current = std::clamp(
        selected, 0, count - 1
    );

    constexpr int buttonWidth = 24;

    const int fieldWidth = row.width / 2;
    const int fieldX = row.x + row.width - fieldWidth;

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        std::max(0, row.width - fieldWidth - GAP),
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    const auto addArrow = [&](int direction)
    {
        Item button;

        button.type = ItemType::Button;

        button.bounds = {
            direction < 0
                ? fieldX
                : row.x + row.width - buttonWidth,
            row.y,
            buttonWidth,
            row.height
        };

        button.label = direction < 0 ? "<" : ">";

        button.action = [
            action, current, count, direction
        ](AtomicRenderSettings& value)
        {
            action(
                value,
                (current + count + direction) % count
            );
        };

        append(layout, std::move(button));
    };

    addArrow(-1);

    Item field;

    field.type = ItemType::Value;

    field.bounds = {
        fieldX + buttonWidth,
        row.y,
        std::max(0, fieldWidth - 2 * buttonWidth),
        row.height
    };

    field.label = options[current];

    append(layout, std::move(field));

    addArrow(1);
}

// ============================================================
// NUMERICAL ADJUSTMENTS
// ============================================================

void VisualizationSettings::addAdjustment(
    Layout& layout,
    int& cursor,
    const std::string& label,
    float value,
    float minimum,
    float maximum,
    float step,
    const FloatAccessor& accessor,
    int precision
)
{
    if (!accessor ||
        !std::isfinite(minimum) ||
        !std::isfinite(maximum) ||
        !std::isfinite(step) ||
        maximum < minimum ||
        step <= 0.0f)
    {
        return;
    }

    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    constexpr int buttonWidth = 26;
    constexpr int fieldWidth = 126;

    const int fieldX =
        row.x + row.width - fieldWidth;

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        std::max(0, row.width - fieldWidth - GAP),
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    const auto addArrow = [&](int direction)
    {
        Item button;

        button.type = ItemType::Button;

        button.bounds = {
            direction < 0
                ? fieldX
                : row.x + row.width - buttonWidth,
            row.y,
            buttonWidth,
            row.height
        };

        button.label = direction < 0 ? "-" : "+";

        button.action = [
            accessor, minimum, maximum, step, direction
        ](AtomicRenderSettings& settings)
        {
            float& current = accessor(settings);

            if (!std::isfinite(current))
                current = minimum;

            current = std::clamp(
                current + direction * step,
                minimum,
                maximum
            );
        };

        append(layout, std::move(button));
    };

    addArrow(-1);

    Item field;

    field.type = ItemType::Value;

    field.bounds = {
        fieldX + buttonWidth,
        row.y,
        fieldWidth - 2 * buttonWidth,
        row.height
    };

    field.label = formatValue(value, precision);

    append(layout, std::move(field));

    addArrow(1);
}

// ============================================================
// COLOR CONTROLS
// ============================================================

void VisualizationSettings::addColor(
    Layout& layout,
    int& cursor,
    const std::string& label,
    const glm::vec3& color,
    const ColorAccessor& accessor
)
{
    const Rect row = allocateRow(
        layout, cursor, ROW_HEIGHT
    );

    Item description;

    description.type = ItemType::Description;

    description.bounds = {
        row.x,
        row.y,
        std::max(0, row.width - 54),
        row.height
    };

    description.label = label;

    append(layout, std::move(description));

    Item preview;

    preview.type = ItemType::Color;

    preview.bounds = {
        row.x + row.width - 44,
        row.y + 3,
        44,
        row.height - 6
    };

    preview.color = color;

    append(layout, std::move(preview));

    constexpr std::array<const char*, 3> channels{
        "Red", "Green", "Blue"
    };

    for (int i = 0; i < 3; ++i)
    {
        addAdjustment(
            layout, cursor,
            channels[i],
            color[i],
            0.0f, 1.0f, 0.05f,
            [accessor, i](auto& value) -> float&
            {
                return accessor(value)[i];
            }
        );
    }
}

// ============================================================
// REPRESENTATION SELECTOR
// ============================================================

void VisualizationSettings::buildRepresentation(
    Layout& layout,
    int& cursor
) const
{
    addHeading(
        layout, cursor, "Atomic visualization"
    );

    constexpr std::array<const char*, 4> labels{
        "Atomic sphere",
        "Orbitals",
        "Probability cloud",
        "Total density"
    };

    constexpr std::array<AtomicRenderMode, 4> modes{
        AtomicRenderMode::AtomicSphere,
        AtomicRenderMode::AtomicOrbitals,
        AtomicRenderMode::ProbabilityCloud,
        AtomicRenderMode::TotalDensity
    };

    for (int rowIndex = 0; rowIndex < 2; ++rowIndex)
    {
        const Rect row = allocateRow(
            layout, cursor, CARD_HEIGHT
        );

        const int width = (row.width - GAP) / 2;

        for (int column = 0; column < 2; ++column)
        {
            const int index = rowIndex * 2 + column;

            Item item;

            item.type = ItemType::Representation;

            item.bounds = {
                row.x + column * (width + GAP),
                row.y,
                width,
                row.height
            };

            item.index = index;
            item.label = labels[index];
            item.selected = settings.mode == modes[index];

            const AtomicRenderMode mode = modes[index];

            item.action = [mode](auto& value)
            {
                value.setMode(mode);
            };

            append(layout, std::move(item));
        }
    }

    addSeparator(layout, cursor);
}