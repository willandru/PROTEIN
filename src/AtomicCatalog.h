#pragma once

#include "AtomicSpecies.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <cstddef>

class AtomicCatalog
{
public:
    static constexpr std::size_t COLUMN_COUNT = 37;

    bool load(const std::string& filePath);

    const AtomicSpecies* findById(int speciesId) const;

    const std::vector<AtomicSpecies>& getSpecies() const;

    std::size_t getSpeciesCount() const;
    std::size_t getElementCount() const;

    bool isEmpty() const;

    void printSummary() const;

private:
    std::vector<AtomicSpecies> species;

    std::unordered_map<int, std::size_t> speciesIndex;

    static bool parseCSVLine(
        const std::string& line,
        std::vector<std::string>& fields
    );

    static bool parseSpecies(
        const std::vector<std::string>& fields,
        AtomicSpecies& atom
    );

    static bool validateSpecies(
        const AtomicSpecies& atom
    );

    static bool validateHeader(
        const std::vector<std::string>& fields
    );
};