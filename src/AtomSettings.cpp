#include "AtomSettings.h"

#include <glad/glad.h>

#include <cmath>
#include <sstream>
#include <iomanip>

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

    coordinates = {"0.0", "0.0", "0.0"};

    clearFocus();

    status.clear();

    if (!catalog.isEmpty())
    {
        selectedIndex = 0;

        speciesValue = std::to_string(
            catalog.getSpecies().front().species_id
        );
    }
}

void AtomSettings::beginEdit(
    const AtomicInstance& instance
)
{
    editingId = instance.instance_id;

    speciesValue = std::to_string(instance.species_id);

    for (int i = 0; i < 3; ++i)
    {
        std::ostringstream stream;

        stream << std::setprecision(16)
               << instance.position[i];

        coordinates[i] = stream.str();
    }

    synchronizeSpecies();

    clearFocus();

    status.clear();
}

Rect AtomSettings::getPreviousRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + 20,
        bounds.y + bounds.height - 122,
        30, 30
    };
}

Rect AtomSettings::getNextRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + bounds.width - 50,
        bounds.y + bounds.height - 122,
        30, 30
    };
}

Rect AtomSettings::getSpeciesRect(
    const Rect& bounds
) const
{
    return {
        bounds.x + 56,
        bounds.y + bounds.height - 122,
        bounds.width - 112,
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
        bounds.width - 120,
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
        bounds.width - 40,
        32
    };
}

const AtomicSpecies*
AtomSettings::getSelectedSpecies() const
{
    try
    {
        std::size_t count = 0;

        int id = std::stoi(speciesValue, &count);

        if (count != speciesValue.size())
            return nullptr;

        return catalog.findById(id);
    }
    catch (...)
    {
        return nullptr;
    }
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

    if (entries.empty())
        return;

    synchronizeSpecies();

    if (direction > 0)
        selectedIndex = (selectedIndex + 1) % entries.size();
    else
        selectedIndex =
            (selectedIndex + entries.size() - 1) % entries.size();

    speciesValue = std::to_string(
        entries[selectedIndex].species_id
    );

    clearFocus();

    status.clear();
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

    if (tool == Tool::DeleteAtom)
    {
        if (getActionRect(bounds).contains(mouseX, mouseY))
            return Control::AtomDelete;

        return Control::None;
    }

    if (tool != Tool::AddAtom && tool != Tool::EditAtom)
        return Control::None;

    if (tool == Tool::EditAtom && editingId == 0)
        return Control::None;

    if (getPreviousRect(bounds).contains(mouseX, mouseY))
        return Control::AtomPrevious;

    if (getNextRect(bounds).contains(mouseX, mouseY))
        return Control::AtomNext;

    if (getSpeciesRect(bounds).contains(mouseX, mouseY))
        return Control::AtomSpecies;

    const Control fields[] =
    {
        Control::AtomX,
        Control::AtomY,
        Control::AtomZ
    };

    for (int i = 0; i < 3; ++i)
    {
        if (getFieldRect(bounds, i).contains(mouseX, mouseY))
            return fields[i];
    }

    if (getActionRect(bounds).contains(mouseX, mouseY))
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
}

std::string* AtomSettings::getActiveValue()
{
    if (activeField == 3)
        return &speciesValue;

    if (activeField >= 0 && activeField < 3)
        return &coordinates[activeField];

    return nullptr;
}

void AtomSettings::insertCharacter(unsigned int codepoint)
{
    auto* value = getActiveValue();

    if (!value)
        return;

    bool digit = codepoint >= '0' && codepoint <= '9';

    if (!digit &&
        (activeField == 3 ||
        (codepoint != '-' && codepoint != '.')))
        return;

    std::string candidate = replaceOnInput ? "" : *value;

    if (candidate.size() >= 24)
        return;

    if (codepoint == '-' && !candidate.empty())
        return;

    if (codepoint == '.' &&
        candidate.find('.') != std::string::npos)
        return;

    candidate += static_cast<char>(codepoint);

    *value = candidate;

    replaceOnInput = false;

    if (activeField == 3)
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

    try
    {
        for (int i = 0; i < 3; ++i)
        {
            std::size_t count = 0;

            position[i] = std::stod(coordinates[i], &count);

            if (count != coordinates[i].size() ||
                !std::isfinite(position[i]))
                return false;
        }
    }
    catch (...)
    {
        return false;
    }

    speciesId = species->species_id;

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
    int top = bounds.y + bounds.height;

    auto draw = [&](
        const std::string& value,
        float x,
        float y,
        float size,
        float r = 0.85f,
        float g = 0.85f,
        float b = 0.85f
    )
    {
        glScissor(
            bounds.x, bounds.y,
            bounds.width, bounds.height
        );

        text.render(
            value, x, y, size,
            framebufferWidth, framebufferHeight,
            r, g, b
        );
    };

    auto button = [&](
        const Rect& rect,
        Control control,
        const std::string& label
    )
    {
        if (rect.y < bounds.y)
            return;

        float brightness =
            controls.pressed == control ? 0.40f :
            controls.hovered == control ? 0.30f : 0.20f;

        Panel::renderRectangle(
            rect, brightness, brightness, brightness
        );

        draw(
            label,
            rect.centerX() - text.measure(label, 18.0f) * 0.5f,
            rect.y + 7.0f,
            18.0f
        );
    };

    auto field = [&](
        const Rect& rect,
        Control control,
        const std::string& value,
        bool active
    )
    {
        if (rect.y < bounds.y)
            return;

        float border =
            active ? 0.65f :
            controls.hovered == control ? 0.40f : 0.25f;

        Panel::renderRectangle(rect, border, border, border);

        Rect interior
        {
            rect.x + 1,
            rect.y + 1,
            rect.width - 2,
            rect.height - 2
        };

        Panel::renderRectangle(
            interior, 0.08f, 0.08f, 0.08f
        );

        glScissor(
            interior.x, interior.y,
            interior.width, interior.height
        );

        text.render(
            value + (active ? "|" : ""),
            rect.x + 8.0f,
            rect.y + 7.0f,
            18.0f,
            framebufferWidth,
            framebufferHeight
        );
    };

    if (tool == Tool::SelectAtom ||
        tool == Tool::DeleteAtom)
    {
        draw(
            tool == Tool::SelectAtom
                ? "SELECT ATOM"
                : "DELETE ATOM",
            bounds.x + 20.0f,
            top - 58.0f,
            25.0f
        );

        const auto* instance = scene.getSelectedAtom();

        if (!instance)
        {
            draw(
                "Select an atom in the scene or table.",
                bounds.x + 20.0f,
                top - 95.0f,
                18.0f
            );

            return;
        }

        const auto* species =
            catalog.findById(instance->species_id);

        if (species)
        {
            draw(
                species->common_name,
                bounds.x + 20.0f,
                top - 100.0f,
                23.0f
            );

            draw(
                "Instance ID: " +
                    std::to_string(instance->instance_id),
                bounds.x + 20.0f,
                top - 130.0f,
                18.0f
            );

            draw(
                "Configuration: " +
                    species->electron_configuration,
                bounds.x + 20.0f,
                top - 160.0f,
                18.0f
            );
        }

        if (tool == Tool::DeleteAtom)
        {
            button(
                getActionRect(bounds),
                Control::AtomDelete,
                "Delete selected atom"
            );
        }

        return;
    }

    bool editing = tool == Tool::EditAtom;

    draw(
        editing ? "EDIT ATOM" : "ADD ATOM",
        bounds.x + 20.0f,
        top - 58.0f,
        25.0f
    );

    if (editing && !scene.findAtom(editingId))
    {
        draw(
            "Select an atom first.",
            bounds.x + 20.0f,
            top - 95.0f,
            18.0f
        );

        return;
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
            species->common_name,
            bounds.x + 20.0f,
            top - 180.0f,
            20.0f
        );

        draw(
            "Protons: " + std::to_string(species->protons),
            bounds.x + 20.0f,
            top - 205.0f,
            18.0f,
            0.15f, 0.45f, 1.0f
        );

        draw(
            "Neutrons: " + std::to_string(species->neutrons),
            bounds.x + 20.0f,
            top - 227.0f,
            18.0f,
            1.0f, 1.0f, 1.0f
        );

        draw(
            "Electrons: " + std::to_string(species->electrons),
            bounds.x + 20.0f,
            top - 249.0f,
            18.0f,
            1.0f, 0.15f, 0.15f
        );

        draw(
            "Charge: " + std::to_string(species->charge),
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
            1.0f, 0.3f, 0.3f
        );
    }

    draw(
        "Position (Angstrom)",
        bounds.x + 20.0f,
        top - 286.0f,
        18.0f
    );

    const Control fields[] =
    {
        Control::AtomX,
        Control::AtomY,
        Control::AtomZ
    };

    const char* labels[] = {"X", "Y", "Z"};

    const glm::vec3 colors[] =
    {
        {1.0f, 0.15f, 0.15f},
        {0.15f, 1.0f, 0.15f},
        {0.15f, 0.4f, 1.0f}
    };

    for (int i = 0; i < 3; ++i)
    {
        Rect rect = getFieldRect(bounds, i);

        draw(
            labels[i],
            bounds.x + 30.0f,
            rect.y + 7.0f,
            20.0f,
            colors[i].r,
            colors[i].g,
            colors[i].b
        );

        field(
            rect,
            fields[i],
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
}