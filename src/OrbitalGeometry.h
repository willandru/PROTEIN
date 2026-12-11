
#pragma once

#include "AtomicCatalog.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <vector>

struct Orbital
{
    int n = 0;
    int l = 0;
    int index = 0;
    int electrons = 0;

    float scale = 1.0f;

    glm::mat3 orientation{1.0f};

    const AtomicOrbital* data = nullptr;

    const AtomicGeometryResource* surface = nullptr;
    const AtomicGeometryResource* cloud = nullptr;
    const AtomicGeometryResource* markers = nullptr;

    bool occupied() const noexcept
    {
        return electrons > 0;
    }

    bool vacant() const noexcept
    {
        return electrons == 0;
    }

    int vacancyCount() const noexcept
    {
        return 2 - electrons;
    }

    std::size_t cloudPointCount() const noexcept;

    std::size_t cloudCapacity() const noexcept;

    glm::mat4 modelMatrix(
        const glm::vec3& center
    ) const noexcept;

    glm::vec3 markerPosition(
        std::size_t slot
    ) const;
};

class OrbitalGeometry
{
public:
    bool initialize(
        const AtomicCatalog& catalog
    ) noexcept;

    void clear() noexcept;

    bool isEmpty() const noexcept;

    std::size_t getResourceCount() const noexcept;

    const AtomicGeometryResource* find(
        int geometryId
    ) const noexcept;

    const AtomicGeometryResource* getUnitSphere()
        const noexcept;

    const AtomicGeometryResource* getNucleus(
        const AtomicSpecies& species
    ) const noexcept;

    const AtomicGeometryResource* getTotalDensity(
        const AtomicSpecies& species
    ) const noexcept;

    const AtomicGeometryResource* getFieldResource(
        const AtomicSpecies& species
    ) const noexcept;

    const AtomicFieldParameters* getFields(
        const AtomicSpecies& species
    ) const noexcept;

    bool supports(
        const AtomicSpecies& species
    ) const noexcept;

    std::vector<Orbital> generate(
        const AtomicSpecies& species
    ) const;

    static glm::mat3 toMatrix(
        const AtomicRotation& rotation
    ) noexcept;

    static glm::vec3 toVector(
        const AtomicVector& vector
    ) noexcept;

    static glm::mat4 makeTransform(
        const glm::vec3& center,
        const glm::mat3& rotation,
        float scale
    ) noexcept;

private:
    const AtomicCatalog* catalog = nullptr;

    const AtomicGeometryResource* unitSphere = nullptr;
};
