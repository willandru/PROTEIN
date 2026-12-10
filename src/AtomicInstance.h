#pragma once

#include <cstdint>
#include <glm/glm.hpp>

struct AtomicInstance
{
    std::uint64_t instance_id = 0;

    int species_id = 0;

    glm::dvec3 position{0.0, 0.0, 0.0};
};