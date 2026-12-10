#include "AtomicScene.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>

AtomicScene::AtomicScene(const AtomicCatalog& catalog)
    : catalog(catalog)
{
}

bool AtomicScene::validate(
    int speciesId,
    const glm::dvec3& position
) const
{
    return catalog.findById(speciesId) != nullptr &&
           std::isfinite(position.x) &&
           std::isfinite(position.y) &&
           std::isfinite(position.z);
}

bool AtomicScene::addAtom(
    int speciesId,
    const glm::dvec3& position
)
{
    if (!validate(speciesId, position))
        return false;

    if (
        nextInstanceId ==
        std::numeric_limits<std::uint64_t>::max()
    )
        return false;

    AtomicInstance instance;

    instance.instance_id = nextInstanceId;
    instance.species_id = speciesId;
    instance.position = position;

    instances.push_back(instance);

    selectedId = nextInstanceId++;

    std::cout << "Atom added: " << selectedId << '\n';

    return true;
}

bool AtomicScene::updateAtom(
    std::uint64_t instanceId,
    int speciesId,
    const glm::dvec3& position
)
{
    if (!validate(speciesId, position))
        return false;

    for (auto& instance : instances)
    {
        if (instance.instance_id == instanceId)
        {
            instance.species_id = speciesId;
            instance.position = position;

            return true;
        }
    }

    return false;
}

bool AtomicScene::removeAtom(std::uint64_t instanceId)
{
    auto it = std::find_if(
        instances.begin(),
        instances.end(),
        [instanceId](const AtomicInstance& instance)
        {
            return instance.instance_id == instanceId;
        }
    );

    if (it == instances.end())
        return false;

    instances.erase(it);

    if (selectedId == instanceId)
        selectedId = 0;

    return true;
}

bool AtomicScene::selectAtom(std::uint64_t instanceId)
{
    if (!findAtom(instanceId))
        return false;

    selectedId = instanceId;

    return true;
}

void AtomicScene::clearSelection()
{
    selectedId = 0;
}

const AtomicInstance* AtomicScene::findAtom(
    std::uint64_t instanceId
) const
{
    for (const auto& instance : instances)
    {
        if (instance.instance_id == instanceId)
            return &instance;
    }

    return nullptr;
}

const AtomicInstance* AtomicScene::getSelectedAtom() const
{
    return findAtom(selectedId);
}

std::uint64_t AtomicScene::getSelectedId() const
{
    return selectedId;
}

const std::vector<AtomicInstance>&
AtomicScene::getInstances() const
{
    return instances;
}

const AtomicCatalog& AtomicScene::getCatalog() const
{
    return catalog;
}

std::size_t AtomicScene::getInstanceCount() const
{
    return instances.size();
}