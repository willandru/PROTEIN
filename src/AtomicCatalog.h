#pragma once

#include "AtomicSpecies.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>


class AtomicCatalog
{
public:

    static constexpr std::size_t
        SPECIES_COLUMN_COUNT = 15;

    static constexpr std::size_t
        GEOMETRY_COLUMN_COUNT = 9;

    static constexpr std::size_t
        COLUMN_COUNT = SPECIES_COLUMN_COUNT;

    bool load(
        const std::string& speciesPath
    );

    bool load(
        const std::string& speciesPath,
        const std::string& geometryPath
    );

    const AtomicSpecies* findById(
        int speciesId
    ) const noexcept;

    const AtomicGeometryResource* findGeometryById(
        int geometryId
    ) const noexcept;

    const std::vector<AtomicSpecies>&
        getSpecies() const noexcept;

    const std::vector<AtomicGeometryResource>&
        getGeometryResources() const noexcept;

    std::size_t getSpeciesCount() const noexcept;

    std::size_t getElementCount() const;

    std::size_t getGeometryCount() const noexcept;

    std::size_t getVertexCount() const noexcept;

    std::size_t getTriangleCount() const noexcept;

    bool isEmpty() const noexcept;

    void clear() noexcept;

    void printSummary() const;


private:

    std::vector<AtomicSpecies> species;

    std::vector<AtomicGeometryResource> geometryResources;

    std::unordered_map<int, std::size_t> speciesIndex;

    std::unordered_map<int, std::size_t> geometryIndex;

    static bool parseCSVLine(
        const std::string& line,
        std::vector<std::string>& fields
    );

    static bool validateSpeciesHeader(
        const std::vector<std::string>& fields
    );

    static bool validateGeometryHeader(
        const std::vector<std::string>& fields
    );

    static AtomicSpecies parseSpecies(
        const std::vector<std::string>& fields
    );

    static AtomicGeometryResource parseGeometry(
        const std::vector<std::string>& fields
    );

    void loadSpeciesFile(
        const std::string& filePath
    );

    void loadGeometryFile(
        const std::string& filePath
    );

    void validateSpecies(
        const AtomicSpecies& atom
    ) const;

    void validateGeometry(
        const AtomicGeometryResource& resource
    ) const;

    void validateCatalog() const;

    const AtomicGeometryResource& requireGeometry(
        int geometryId,
        AtomicGeometryType expectedType
    ) const;
};