#include "AtomSettings.h"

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
    bool parseSpeciesId(
        const std::string& value,
        int& result
    )
    {
        if (value.empty())
            return false;

        int parsed = 0;

        const auto conversion = std::from_chars(
            value.data(),
            value.data() + value.size(),
            parsed
        );

        if (conversion.ec != std::errc{} ||
            conversion.ptr != value.data() + value.size() ||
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
        if (value == 0.0)
            value = 0.0;

        std::ostringstream stream;
        stream.imbue(std::locale::classic());

        stream << std::setprecision(
            std::numeric_limits<double>::max_digits10
        ) << value;

        return stream.str();
    }

    bool validCoordinateCharacter(
        const std::string& value,
        unsigned int codepoint
    )
    {
        if (codepoint >= '0' && codepoint <= '9')
            return true;

        const auto exponent = value.find_first_of("eE");

        if (codepoint == '+' || codepoint == '-')
        {
            return value.empty() ||
                   value.back() == 'e' ||
                   value.back() == 'E';
        }

        if (codepoint == '.')
        {
            return value.find('.') == std::string::npos &&
                   exponent == std::string::npos;
        }

        if (codepoint == 'e' || codepoint == 'E')
        {
            return exponent == std::string::npos &&
                   value.find_first_of("0123456789") !=
                       std::string::npos;
        }

        return false;
    }
}

AtomSettings::AtomSettings(const AtomicCatalog& catalog)
    : catalog(catalog)
{
    beginAdd();
}

void AtomSettings::beginAdd()
{
    editingId = 0;
    selectedIndex = 0;
    activeTab = Tab::Edit;

    resetPosition();

    const auto& entries = catalog.getSpecies();

    speciesValue = entries.empty()
        ? std::string{}
        : std::to_string(entries.front().species_id);
}

void AtomSettings::beginEdit(
    const AtomicInstance& instance
)
{
    if (editingId != instance.instance_id)
        activeTab = Tab::Edit;

    editingId = instance.instance_id;
    speciesValue = std::to_string(instance.species_id);

    restorePosition(instance.position);
    synchronizeSpecies();

    clearFocus();
    clearStatus();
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
    clearStatus();
}

AtomSettings::Tab AtomSettings::getTab() const noexcept
{
    return activeTab;
}

double AtomSettings::getMovementStep() const noexcept
{
    return movementStep;
}

std::uint64_t AtomSettings::getEditingId() const
{
    return editingId;
}

bool AtomSettings::isMovementControl(
    Control control
) noexcept
{
    for (int i = 0; i < 3; ++i)
    {
        if (control == decreaseControls[i] ||
            control == increaseControls[i])
        {
            return true;
        }
    }

    return false;
}

bool AtomSettings::isStepControl(
    Control control
) noexcept
{
    return std::find(
        stepControls.begin(),
        stepControls.end(),
        control
    ) != stepControls.end();
}

bool AtomSettings::movePosition(Control control)
{
    if (activeTab != Tab::Edit)
        return false;

    for (int i = 0; i < 3; ++i)
    {
        const bool decrease =
            control == decreaseControls[i];

        const bool increase =
            control == increaseControls[i];

        if (!decrease && !increase)
            continue;

        double value = 0.0;

        if (!parseCoordinate(coordinates[i], value))
        {
            setStatus("Invalid coordinate.", true);
            return false;
        }

        value += increase
            ? movementStep
            : -movementStep;

        if (!std::isfinite(value))
        {
            setStatus("Invalid position.", true);
            return false;
        }

        coordinates[i] = formatCoordinate(value);

        clearFocus();
        clearStatus();

        return true;
    }

    return false;
}

void AtomSettings::resetPosition()
{
    coordinates = {
        "0.0", "0.0", "0.0"
    };

    clearFocus();
    clearStatus();
}

void AtomSettings::restorePosition(
    const glm::dvec3& position
)
{
    for (int i = 0; i < 3; ++i)
        coordinates[i] = formatCoordinate(position[i]);
}

void AtomSettings::activate(Control control)
{
    switch (control)
    {
        case Control::AtomEditTab:
            activeTab = Tab::Edit;
            clearFocus();
            return;

        case Control::AtomElectronicTab:
            activeTab = Tab::Electronic;
            clearFocus();
            return;

        case Control::AtomPrevious:
            changeSpecies(-1);
            return;

        case Control::AtomNext:
            changeSpecies(1);
            return;

        case Control::AtomSpecies:
            activeField = 3;
            replaceOnInput = true;
            clearStatus();
            return;

        default:
            break;
    }

    if (activeTab != Tab::Edit)
        return;

    if (isMovementControl(control))
    {
        movePosition(control);
        return;
    }

    for (int i = 0; i < 4; ++i)
    {
        if (control == stepControls[i])
        {
            movementStep = stepValues[i];
            clearFocus();
            return;
        }
    }

    if (control == Control::AtomResetPosition)
    {
        resetPosition();
        return;
    }

    for (int i = 0; i < 3; ++i)
    {
        if (control == coordinateControls[i])
        {
            activeField = i;
            replaceOnInput = true;
            clearStatus();
            return;
        }
    }

    clearFocus();
}

std::string* AtomSettings::getActiveValue()
{
    if (activeField == 3)
        return &speciesValue;

    if (activeTab == Tab::Edit &&
        activeField >= 0 &&
        activeField < 3)
    {
        return &coordinates[activeField];
    }

    return nullptr;
}

void AtomSettings::insertCharacter(
    unsigned int codepoint
)
{
    auto* value = getActiveValue();

    if (!value)
        return;

    const bool speciesField = activeField == 3;

    std::string candidate = replaceOnInput
        ? std::string{}
        : *value;

    const std::size_t maximumLength =
        speciesField ? 10 : 32;

    if (candidate.size() >= maximumLength)
        return;

    if (speciesField)
    {
        if (codepoint < '0' || codepoint > '9')
            return;
    }
    else if (!validCoordinateCharacter(candidate, codepoint))
    {
        return;
    }

    candidate += static_cast<char>(codepoint);

    *value = candidate;
    replaceOnInput = false;

    clearStatus();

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

    clearStatus();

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
    return activeField == 3 ||
           (activeTab == Tab::Edit &&
            activeField >= 0 &&
            activeField < 3);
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

void AtomSettings::setStatus(
    const std::string& message,
    bool error
)
{
    status = message;
    statusError = error;
}

void AtomSettings::clearStatus()
{
    status.clear();
    statusError = false;
}