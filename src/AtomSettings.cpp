#include "AtomSettings.h"

#include <glad/glad.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <system_error>

namespace
{
    constexpr std::array<Control, 3> coordinateControls{
        Control::AtomX,
        Control::AtomY,
        Control::AtomZ
    };

    constexpr std::array<const char*, 3> coordinateLabels{
        "X", "Y", "Z"
    };

    const std::array<glm::vec3, 3> coordinateColors{
        glm::vec3(1.0f, 0.15f, 0.15f),
        glm::vec3(0.15f, 1.0f, 0.15f),
        glm::vec3(0.15f, 0.40f, 1.0f)
    };

    bool parseSpeciesId(
        const std::string& value,
        int& result
    )
    {
        if (value.empty())
            return false;

        const char* begin = value.data();
        const char* end = begin + value.size();

        int parsed = 0;

        const auto conversion = std::from_chars(
            begin,
            end,
            parsed
        );

        if (conversion.ec != std::errc{} ||
            conversion.ptr != end ||
            parsed <= 0)
        {
            return false;
        }

        result = parsed;

        return true;
    }

    bool parseCoordinate(
        const std::string& value,
        double& result
    )
    {
        if (value.empty())
            return false;

        std::istringstream stream(value);

        stream.imbue(std::locale::classic());

        double parsed = 0.0;

        stream >> std::noskipws >> parsed;

        if (stream.fail() ||
            !stream.eof() ||
            !std::isfinite(parsed))
        {
            return false;
        }

        result = parsed;

        return true;
    }

    std::string formatCoordinate(double value)
    {
        std::ostringstream stream;

        stream.imbue(std::locale::classic());

        stream << std::setprecision(
            std::numeric_limits<double>::max_digits10
        ) << value;

        return stream.str();
    }

    std::string formatCharge(int charge)
    {
        if (charge > 0)
            return "+" + std::to_string(charge);

        return std::to_string(charge);
    }
}

AtomSettings::AtomSettings(
    const AtomicCatalog& catalog
)
    : catalog(catalog)
{
    beginAdd();
}

void AtomSettings::beginAdd()
{
    editingId = 0;
    selectedIndex = 0;

    coordinates = {"0.0", "0.0", "0.0"};

    clearFocus();

    status.clear();
    statusError = false;

    const auto& entries = catalog.getSpecies();

    speciesValue = entries.empty()
        ? std::string{}
        : std::to_string(entries.front().species_id);
}

void AtomSettings::beginEdit(
    const AtomicInstance& instance
)
{
    editingId = instance.instance_id;

    speciesValue = std::to_string(
        instance.species_id
    );

    for (int i = 0; i < 3; ++i)
    {
        coordinates[i] = formatCoordinate(
            instance.position[i]
        );
    }

    synchronizeSpecies();
    clearFocus();

    status.clear();
    statusError = false;
}

Rect AtomSettings::getPreviousRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + 20,
        bounds.y + bounds.height - 122,
        30,
        30
    };
}

Rect AtomSettings::getNextRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + bounds.width - 50,
        bounds.y + bounds.height - 122,
        30,
        30
    };
}

Rect AtomSettings::getSpeciesRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + 56,
        bounds.y + bounds.height - 122,
        std::max(0, bounds.width - 112),
        30
    };
}

Rect AtomSettings::getFieldRect(
    const Rect& bounds,
    int index
) const
{
    return {
        bounds.x + 100,
        bounds.y + bounds.height - 330 - index * 40,
        std::max(0, bounds.width - 120),
        30
    };
}

Rect AtomSettings::getActionRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + 20,
        bounds.y + bounds.height - 462,
        std::max(0, bounds.width - 40),
        32
    };
}

bool AtomSettings::isVisible(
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
               bounds.y + bounds.height;
}

const AtomicSpecies*
AtomSettings::getSelectedSpecies() const
{
    int id = 0;

    if (!parseSpeciesId(speciesValue, id))
        return nullptr;

    return catalog.findById(id);
}

void AtomSettings::synchronizeSpecies()
{
    const auto* species = getSelectedSpecies();

    if (!species)
        return;

    const auto& entries = catalog.getSpecies();

    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (entries[i].species_id == species->species_id)
        {
            selectedIndex = i;
            return;
        }
    }
}

void AtomSettings::changeSpecies(int direction)
{
    const auto& entries = catalog.getSpecies();

    if (entries.empty() || direction == 0)
        return;

    synchronizeSpecies();

    if (selectedIndex >= entries.size())
        selectedIndex = 0;

    if (direction > 0)
    {
        selectedIndex =
            (selectedIndex + 1) % entries.size();
    }
    else
    {
        selectedIndex =
            (selectedIndex + entries.size() - 1) %
            entries.size();
    }

    speciesValue = std::to_string(
        entries[selectedIndex].species_id
    );

    clearFocus();

    status.clear();
    statusError = false;
}

Control AtomSettings::detectControl(
    const Rect& bounds,
    Tool tool,
    double mouseX,
    double mouseY
) const
{
    if (!bounds.contains(mouseX, mouseY))
        return Control::None;

    if (tool != Tool::AddAtom &&
        tool != Tool::EditAtom)
    {
        return Control::None;
    }

    if (tool == Tool::EditAtom && editingId == 0)
        return Control::None;

    const auto contains = [&](const Rect& rect)
    {
        return isVisible(bounds, rect) &&
               rect.contains(mouseX, mouseY);
    };

    if (contains(getPreviousRect(bounds)))
        return Control::AtomPrevious;

    if (contains(getNextRect(bounds)))
        return Control::AtomNext;

    if (contains(getSpeciesRect(bounds)))
        return Control::AtomSpecies;

    for (int i = 0; i < 3; ++i)
    {
        if (contains(getFieldRect(bounds, i)))
            return coordinateControls[i];
    }

    if (contains(getActionRect(bounds)))
    {
        return tool == Tool::EditAtom
            ? Control::AtomApply
            : Control::AtomAdd;
    }

    return Control::None;
}

void AtomSettings::activate(Control control)
{
    switch (control)
    {
        case Control::AtomPrevious:
            changeSpecies(-1);
            return;

        case Control::AtomNext:
            changeSpecies(1);
            return;

        case Control::AtomSpecies:
            activeField = 3;
            break;

        case Control::AtomX:
            activeField = 0;
            break;

        case Control::AtomY:
            activeField = 1;
            break;

        case Control::AtomZ:
            activeField = 2;
            break;

        default:
            clearFocus();
            return;
    }

    replaceOnInput = true;

    status.clear();
    statusError = false;
}

std::string* AtomSettings::getActiveValue()
{
    if (activeField == 3)
        return &speciesValue;

    if (activeField >= 0 && activeField < 3)
        return &coordinates[activeField];

    return nullptr;
}

void AtomSettings::insertCharacter(
    unsigned int codepoint
)
{
    auto* value = getActiveValue();

    if (!value)
        return;

    const bool digit =
        codepoint >= '0' && codepoint <= '9';

    const bool speciesField = activeField == 3;

    if (speciesField && !digit)
        return;

    if (!speciesField &&
        !digit &&
        codepoint != '-' &&
        codepoint != '+' &&
        codepoint != '.' &&
        codepoint != 'e' &&
        codepoint != 'E')
    {
        return;
    }

    std::string candidate = replaceOnInput
        ? std::string{}
        : *value;

    const std::size_t maximumLength =
        speciesField ? 10 : 32;

    if (candidate.size() >= maximumLength)
        return;

    if (!speciesField)
    {
        const auto exponent = candidate.find_first_of("eE");

        if (codepoint == '-' || codepoint == '+')
        {
            const bool initialSign = candidate.empty();

            const bool exponentSign =
                !candidate.empty() &&
                (candidate.back() == 'e' ||
                 candidate.back() == 'E');

            if (!initialSign && !exponentSign)
                return;
        }

        if (codepoint == '.')
        {
            if (candidate.find('.') != std::string::npos ||
                exponent != std::string::npos)
            {
                return;
            }
        }

        if (codepoint == 'e' || codepoint == 'E')
        {
            if (exponent != std::string::npos ||
                candidate.find_first_of("0123456789") ==
                    std::string::npos)
            {
                return;
            }
        }
    }

    candidate += static_cast<char>(codepoint);

    *value = candidate;

    replaceOnInput = false;

    status.clear();
    statusError = false;

    if (speciesField)
        synchronizeSpecies();
}

void AtomSettings::backspace()
{
    auto* value = getActiveValue();

    if (!value)
        return;

    if (replaceOnInput)
    {
        value->clear();
        replaceOnInput = false;
    }
    else if (!value->empty())
    {
        value->pop_back();
    }

    status.clear();
    statusError = false;

    if (activeField == 3)
        synchronizeSpecies();
}

void AtomSettings::clearFocus()
{
    activeField = -1;
    replaceOnInput = false;
}

bool AtomSettings::hasFocus() const
{
    return activeField >= 0;
}

bool AtomSettings::getAtom(
    int& speciesId,
    glm::dvec3& position
) const
{
    const auto* species = getSelectedSpecies();

    if (!species)
        return false;

    glm::dvec3 parsedPosition(0.0);

    for (int i = 0; i < 3; ++i)
    {
        if (!parseCoordinate(
            coordinates[i],
            parsedPosition[i]
        ))
        {
            return false;
        }
    }

    speciesId = species->species_id;
    position = parsedPosition;

    return true;
}

std::uint64_t AtomSettings::getEditingId() const
{
    return editingId;
}

void AtomSettings::setStatus(
    const std::string& message,
    bool error
)
{
    status = message;
    statusError = error;
}

void AtomSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    Tool tool,
    const AtomicScene& scene,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    if (tool != Tool::AddAtom &&
        tool != Tool::EditAtom)
    {
        return;
    }

    if (bounds.width <= 0 || bounds.height <= 0)
        return;

    const bool editing = tool == Tool::EditAtom;

    const int top = bounds.y + bounds.height;

    const auto restoreScissor = [&]()
    {
        glScissor(
            bounds.x,
            bounds.y,
            bounds.width,
            bounds.height
        );
    };

    const auto draw = [&](
        const std::string& value,
        float x,
        float y,
        float size,
        float r = 0.85f,
        float g = 0.85f,
        float b = 0.85f
    )
    {
        if (y < bounds.y || y >= top)
            return;

        restoreScissor();

        text.render(
            value,
            x,
            y,
            size,
            framebufferWidth,
            framebufferHeight,
            r,
            g,
            b
        );
    };

    const auto button = [&](
        const Rect& rect,
        Control control,
        const std::string& label
    )
    {
        if (!isVisible(bounds, rect))
            return;

        const float brightness =
            controls.pressed == control ? 0.40f :
            controls.hovered == control ? 0.30f :
            0.20f;

        Panel::renderRectangle(
            rect,
            brightness,
            brightness,
            brightness
        );

        const float size = 18.0f;

        draw(
            label,
            rect.centerX() -
                text.measure(label, size) * 0.5f,
            rect.y + 7.0f,
            size
        );
    };

    const auto field = [&](
        const Rect& rect,
        Control control,
        const std::string& value,
        bool active
    )
    {
        if (!isVisible(bounds, rect))
            return;

        const float border =
            active ? 0.65f :
            controls.hovered == control ? 0.40f :
            0.25f;

        Panel::renderRectangle(
            rect,
            border,
            border,
            border
        );

        const Rect interior{
            rect.x + 1,
            rect.y + 1,
            rect.width - 2,
            rect.height - 2
        };

        if (interior.width <= 0 ||
            interior.height <= 0)
        {
            return;
        }

        Panel::renderRectangle(
            interior,
            0.08f,
            0.08f,
            0.08f
        );

        glScissor(
            interior.x,
            interior.y,
            interior.width,
            interior.height
        );

        const std::string displayed =
            value + (active ? "|" : "");

        const float size = 18.0f;

        const float available =
            static_cast<float>(
                std::max(0, interior.width - 14)
            );

        const float measured =
            text.measure(displayed, size);

        const float offset = active
            ? std::max(0.0f, measured - available)
            : 0.0f;

        text.render(
            displayed,
            rect.x + 8.0f - offset,
            rect.y + 7.0f,
            size,
            framebufferWidth,
            framebufferHeight
        );

        restoreScissor();
    };

    draw(
        editing ? "EDIT ATOM" : "ADD ATOM",
        bounds.x + 20.0f,
        top - 58.0f,
        25.0f
    );

    if (editing && !scene.findAtom(editingId))
    {
        draw(
            "Atom not available",
            bounds.x + 20.0f,
            top - 90.0f,
            18.0f,
            1.0f,
            0.3f,
            0.3f
        );

        restoreScissor();

        return;
    }

    if (editing)
    {
        const std::string label =
            "ID: " + std::to_string(editingId);

        draw(
            label,
            bounds.x + bounds.width -
                text.measure(label, 18.0f) - 20.0f,
            top - 58.0f,
            18.0f,
            0.95f,
            0.80f,
            0.35f
        );
    }

    draw(
        "Species ID",
        bounds.x + 20.0f,
        top - 84.0f,
        18.0f
    );

    button(
        getPreviousRect(bounds),
        Control::AtomPrevious,
        "<"
    );

    button(
        getNextRect(bounds),
        Control::AtomNext,
        ">"
    );

    field(
        getSpeciesRect(bounds),
        Control::AtomSpecies,
        speciesValue,
        activeField == 3
    );

    const auto* species = getSelectedSpecies();

    if (species)
    {
        draw(
            species->symbol,
            bounds.x + 20.0f,
            top - 155.0f,
            26.0f
        );

        draw(
            species->name,
            bounds.x + 20.0f,
            top - 180.0f,
            20.0f
        );

        draw(
            "Protons: " +
                std::to_string(species->protons),
            bounds.x + 20.0f,
            top - 205.0f,
            18.0f,
            0.15f,
            0.45f,
            1.0f
        );

        draw(
            "Neutrons: " +
                std::to_string(species->neutrons),
            bounds.x + 20.0f,
            top - 227.0f,
            18.0f,
            1.0f,
            1.0f,
            1.0f
        );

        draw(
            "Electrons: " +
                std::to_string(species->electrons),
            bounds.x + 20.0f,
            top - 249.0f,
            18.0f,
            1.0f,
            0.15f,
            0.15f
        );

        const int charge =
            species->protons - species->electrons;

        draw(
            "Charge: " + formatCharge(charge),
            bounds.x + 170.0f,
            top - 205.0f,
            18.0f
        );
    }
    else
    {
        draw(
            "Invalid species ID",
            bounds.x + 20.0f,
            top - 155.0f,
            18.0f,
            1.0f,
            0.3f,
            0.3f
        );
    }

    draw(
        "Position (Angstrom)",
        bounds.x + 20.0f,
        top - 286.0f,
        18.0f
    );

    for (int i = 0; i < 3; ++i)
    {
        const Rect rect = getFieldRect(bounds, i);

        const glm::vec3& color = coordinateColors[i];

        draw(
            coordinateLabels[i],
            bounds.x + 30.0f,
            rect.y + 7.0f,
            20.0f,
            color.r,
            color.g,
            color.b
        );

        field(
            rect,
            coordinateControls[i],
            coordinates[i],
            activeField == i
        );
    }

    button(
        getActionRect(bounds),
        editing ? Control::AtomApply : Control::AtomAdd,
        editing ? "Apply changes" : "Add Atom"
    );

    if (!status.empty())
    {
        draw(
            status,
            bounds.x + 20.0f,
            top - 492.0f,
            18.0f,
            statusError ? 1.0f : 0.3f,
            statusError ? 0.3f : 0.9f,
            0.3f
        );
    }

    restoreScissor();
}