#pragma once

#include "AtomicSpecies.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"
#include "AtomicProbabilityCloudSettings.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <unordered_map>
#include <vector>

class AtomicProbabilityCloudRenderer3
{
public:

    // Density samples aligned with the original
    // point ordering of each orbital.

    struct DensitySamples
    {
        AtomicCloudOrbitalIdentity identity;

        std::vector<float> values;
    };

    struct SpeciesDensity
    {
        std::vector<DensitySamples> orbitals;

        float maximumDensity = 0.0f;
    };

    AtomicProbabilityCloudRenderer3() = default;

    ~AtomicProbabilityCloudRenderer3();

    AtomicProbabilityCloudRenderer3(
        const AtomicProbabilityCloudRenderer3&
    ) = delete;

    AtomicProbabilityCloudRenderer3& operator=(
        const AtomicProbabilityCloudRenderer3&
    ) = delete;

    bool initialize();

    void clear() noexcept;

    bool isValid() const noexcept;

    bool prepareDensity(
        const AtomicSpecies& species,
        const std::vector<Orbital>& orbitals,
        const SpeciesDensity& density
    );

    void clearDensity() noexcept;

    bool supportsEnergy(
        int speciesID
    ) const noexcept;

    static bool isVisible(
        const Orbital& orbital,
        const AtomicProbabilityCloudSettings& settings
    ) noexcept;

    static std::size_t getPointCount(
        const Orbital& orbital,
        const AtomicProbabilityCloudSettings& settings
    ) noexcept;

    static std::size_t getPointCount(
        const std::vector<Orbital>& orbitals,
        const AtomicProbabilityCloudSettings& settings
    ) noexcept;

    static glm::vec3 getColor(
        const AtomicSpecies& species,
        const Orbital& orbital,
        const AtomicProbabilityCloudSettings& settings
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const std::vector<Orbital>& orbitals,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicProbabilityCloudSettings& settings
    ) const;

private:

    struct UniformLocations
    {
        int viewProjection = -1;
        int model = -1;

        int skin = -1;
        int color = -1;
        int opacity = -1;

        int pointSize = -1;
        int brightness = -1;
        int contrast = -1;

        int glow = -1;
        int haloSize = -1;
        int renderPass = -1;

        int palette = -1;
        int logarithmic = -1;
        int maximumDensity = -1;
        int maximumPointSize = -1;
    };

    struct DensityGeometry
    {
        AtomicCloudOrbitalIdentity identity;

        unsigned int vao = 0;

        unsigned int vbo = 0;

        std::size_t pointCount = 0;
    };

    struct PreparedSpeciesDensity
    {
        std::vector<DensityGeometry> orbitals;

        float maximumDensity = 0.0f;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    std::unordered_map<int, PreparedSpeciesDensity>
        densityResources;

    float maximumPointSize = 64.0f;

    bool locateUniforms();

    static void releaseDensity(
        PreparedSpeciesDensity& density
    ) noexcept;

    const DensityGeometry* findDensityGeometry(
        int speciesID,
        const Orbital& orbital
    ) const noexcept;

    void configureSkin(
        const AtomicProbabilityCloudSettings& settings
    ) const noexcept;

    void renderPass(
        const AtomicSpecies& species,
        const std::vector<Orbital>& orbitals,
        const glm::vec3& center,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicProbabilityCloudSettings& settings,
        int pass
    ) const;
};