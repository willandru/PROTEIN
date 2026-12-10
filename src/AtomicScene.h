#pragma once

#include "AtomicInstance.h"
#include "AtomicCatalog.h"

#include <vector>
#include <cstdint>
#include <cstddef>

class AtomicScene
{
public:
    explicit AtomicScene(const AtomicCatalog& catalog);

    bool addAtom(
        int speciesId,
        const glm::dvec3& position
    );

    bool updateAtom(
        std::uint64_t instanceId,
        int speciesId,
        const glm::dvec3& position
    );

    bool removeAtom(std::uint64_t instanceId);

    bool selectAtom(std::uint64_t instanceId);

    void clearSelection();

    const AtomicInstance* findAtom(
        std::uint64_t instanceId
    ) const;

    const AtomicInstance* getSelectedAtom() const;

    std::uint64_t getSelectedId() const;

    const std::vector<AtomicInstance>& getInstances() const;

    const AtomicCatalog& getCatalog() const;

    std::size_t getInstanceCount() const;

private:
    const AtomicCatalog& catalog;

    std::vector<AtomicInstance> instances;

    std::uint64_t nextInstanceId = 1;
    std::uint64_t selectedId = 0;

    bool validate(
        int speciesId,
        const glm::dvec3& position
    ) const;
};