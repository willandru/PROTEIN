#include "AtomicCatalog.h"

#include <fstream>
#include <iostream>
#include <unordered_set>
#include <stdexcept>
#include <cmath>
#include <utility>

namespace
{
    int parseInteger(const std::string& value)
    {
        std::size_t count = 0;
        int result = std::stoi(value, &count);

        if (count != value.size())
            throw std::invalid_argument(value);

        return result;
    }

    double parseDouble(const std::string& value)
    {
        std::size_t count = 0;
        double result = std::stod(value, &count);

        if (count != value.size() || !std::isfinite(result))
            throw std::invalid_argument(value);

        return result;
    }

    bool parseBoolean(const std::string& value)
    {
        if (value == "True" || value == "true" || value == "1")
            return true;

        if (value == "False" || value == "false" || value == "0")
            return false;

        throw std::invalid_argument(value);
    }
}

bool AtomicCatalog::parseCSVLine(
    const std::string& line,
    std::vector<std::string>& fields
)
{
    fields.clear();

    std::string field;
    bool quoted = false;
    bool closed = false;

    for (std::size_t i = 0; i < line.size(); ++i)
    {
        char c = line[i];

        if (quoted)
        {
            if (c == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    field += '"';
                    ++i;
                }
                else
                {
                    quoted = false;
                    closed = true;
                }
            }
            else
            {
                field += c;
            }
        }
        else if (c == ',')
        {
            fields.push_back(field);
            field.clear();
            closed = false;
        }
        else if (c == '"')
        {
            if (!field.empty() || closed)
                return false;

            quoted = true;
        }
        else
        {
            if (closed)
                return false;

            field += c;
        }
    }

    if (quoted)
        return false;

    fields.push_back(field);

    return true;
}

bool AtomicCatalog::validateHeader(
    const std::vector<std::string>& fields
)
{
    static const std::vector<std::string> expected =
    {
        "species_id",
        "name",
        "common_name",
        "symbol",
        "atomic_number",
        "mass_number",
        "charge",
        "protons",
        "neutrons",
        "electrons",
        "neutral_isotope_mass",
        "electron_configuration",
        "shell_count",
        "subshell_count",
        "orbital_count",
        "unpaired_electrons",
        "electronic_state",
        "electronic_spin",
        "nuclear_state",
        "nuclear_spin",
        "nuclear_stability"
    };

    return fields == expected;
}

bool AtomicCatalog::parseSpecies(
    const std::vector<std::string>& fields,
    AtomicSpecies& atom
)
{
    if (fields.size() != 21)
        return false;

    try
    {
        atom.species_id = parseInteger(fields[0]);
        atom.name = fields[1];
        atom.common_name = fields[2];
        atom.symbol = fields[3];

        atom.atomic_number = parseInteger(fields[4]);
        atom.mass_number = parseInteger(fields[5]);
        atom.charge = parseInteger(fields[6]);

        atom.protons = parseInteger(fields[7]);
        atom.neutrons = parseInteger(fields[8]);
        atom.electrons = parseInteger(fields[9]);

        atom.neutral_isotope_mass = parseDouble(fields[10]);

        atom.electron_configuration = fields[11];

        atom.shell_count = parseInteger(fields[12]);
        atom.subshell_count = parseInteger(fields[13]);
        atom.orbital_count = parseInteger(fields[14]);
        atom.unpaired_electrons = parseInteger(fields[15]);

        atom.electronic_state = fields[16];
        atom.electronic_spin = parseDouble(fields[17]);

        atom.nuclear_state = fields[18];
        atom.nuclear_spin = parseDouble(fields[19]);
        atom.nuclear_stability = parseBoolean(fields[20]);
    }
    catch (const std::exception& error)
    {
        std::cerr << "CSV parsing error: "
                  << error.what() << '\n';

        return false;
    }

    return true;
}

bool AtomicCatalog::validateSpecies(
    const AtomicSpecies& atom
)
{
    if (atom.species_id <= 0 ||
        atom.atomic_number <= 0 ||
        atom.mass_number < atom.atomic_number)
        return false;

    if (atom.name.empty() ||
        atom.common_name.empty() ||
        atom.symbol.empty() ||
        atom.electron_configuration.empty() ||
        atom.electronic_state.empty() ||
        atom.nuclear_state.empty())
        return false;

    if (atom.protons != atom.atomic_number ||
        atom.neutrons != atom.mass_number - atom.atomic_number ||
        atom.electrons < 0 ||
        atom.electrons !=
            static_cast<long long>(atom.atomic_number) - atom.charge)
        return false;

    if (atom.neutral_isotope_mass <= 0.0 ||
        atom.electronic_spin < 0.0 ||
        atom.nuclear_spin < 0.0)
        return false;

    if (atom.shell_count < 0 ||
        atom.subshell_count < atom.shell_count ||
        atom.orbital_count < atom.subshell_count ||
        atom.orbital_count > atom.electrons ||
        atom.unpaired_electrons < 0 ||
        atom.unpaired_electrons > atom.orbital_count ||
        static_cast<long long>(atom.orbital_count) * 2 < atom.electrons)
        return false;

    if (atom.electrons == 0)
    {
        return atom.electron_configuration == "none" &&
               atom.electronic_state == "not_applicable" &&
               atom.electronic_spin == 0.0;
    }

    return atom.shell_count > 0 &&
           atom.electron_configuration != "none";
}

bool AtomicCatalog::load(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);

    if (!file)
    {
        std::cerr << "Cannot open catalog: "
                  << filePath << '\n';

        return false;
    }

    std::vector<AtomicSpecies> loaded;
    std::unordered_map<int, std::size_t> index;
    std::unordered_set<std::string> identities;

    std::string line;
    std::vector<std::string> fields;

    if (!std::getline(file, line))
        return false;

    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);

    if (!line.empty() && line.back() == '\r')
        line.pop_back();

    if (!parseCSVLine(line, fields) || !validateHeader(fields))
    {
        std::cerr << "Invalid catalog header.\n";
        return false;
    }

    std::size_t lineNumber = 1;

    while (std::getline(file, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            continue;

        AtomicSpecies atom;

        if (!parseCSVLine(line, fields) ||
            !parseSpecies(fields, atom) ||
            !validateSpecies(atom))
        {
            std::cerr << "Invalid species at line "
                      << lineNumber << '\n';

            return false;
        }

        std::string identity =
            std::to_string(atom.atomic_number) + ":" +
            std::to_string(atom.mass_number) + ":" +
            std::to_string(atom.charge) + ":" +
            atom.electronic_state + ":" +
            atom.nuclear_state;

        if (index.count(atom.species_id) ||
            !identities.insert(identity).second)
        {
            std::cerr << "Duplicate species at line "
                      << lineNumber << '\n';

            return false;
        }

        index.emplace(atom.species_id, loaded.size());
        loaded.push_back(std::move(atom));
    }

    if (file.bad() || !file.eof() || loaded.empty())
        return false;

    species = std::move(loaded);
    speciesIndex = std::move(index);

    return true;
}

const AtomicSpecies* AtomicCatalog::findById(
    int speciesId
) const
{
    auto it = speciesIndex.find(speciesId);

    if (it == speciesIndex.end())
        return nullptr;

    return &species[it->second];
}

const std::vector<AtomicSpecies>&
AtomicCatalog::getSpecies() const
{
    return species;
}

std::size_t AtomicCatalog::getSpeciesCount() const
{
    return species.size();
}

std::size_t AtomicCatalog::getElementCount() const
{
    std::unordered_set<int> elements;

    for (const auto& atom : species)
        elements.insert(atom.atomic_number);

    return elements.size();
}

bool AtomicCatalog::isEmpty() const
{
    return species.empty();
}

void AtomicCatalog::printSummary() const
{
    std::size_t neutrals = 0;
    std::size_t cations = 0;
    std::size_t anions = 0;

    for (const auto& atom : species)
    {
        if (atom.charge == 0)
            ++neutrals;
        else if (atom.charge > 0)
            ++cations;
        else
            ++anions;
    }

    std::cout
        << "\n========================================\n"
        << "          ATOMIC SPECIES CATALOG\n"
        << "========================================\n"
        << "Species:  " << getSpeciesCount() << '\n'
        << "Elements: " << getElementCount() << '\n'
        << "Columns:  21\n"
        << "Neutrals: " << neutrals << '\n'
        << "Cations:  " << cations << '\n'
        << "Anions:   " << anions << '\n'
        << "========================================\n\n";
}