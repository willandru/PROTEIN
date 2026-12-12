#pragma once

#include "OrbitalGeometry.h"
#include "AtomicTotalDensitySettings.h"

#include <glm/glm.hpp>

#include <unordered_map>
#include <vector>

class AtomicTotalDensityField
{
public:

    struct Surface
    {
        unsigned int vao = 0;
        unsigned int vbo = 0;

        int vertexCount = 0;

        float threshold = 0.0f;
    };

    struct Resource
    {
        unsigned int texture = 0;

        int resolution = 0;

        float extent = 0.0f;
        float maximumDensity = 0.0f;

        std::vector<float> voxels;

        Surface exterior;

        std::vector<Surface> layers;

        int layerCount = 0;
    };

    AtomicTotalDensityField() = default;
    ~AtomicTotalDensityField();

    AtomicTotalDensityField(
        const AtomicTotalDensityField&
    ) = delete;

    AtomicTotalDensityField& operator=(
        const AtomicTotalDensityField&
    ) = delete;

    static bool supports(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry
    ) noexcept;

    static double evaluateDensity(
        const AtomicFieldParameters& fields,
        const glm::dvec3& position
    ) noexcept;

    bool prepare(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry,
        AtomicTotalDensityQuality quality
    );

    bool prepareLayers(
        int speciesID,
        int layerCount
    );

    const Resource* find(
        int speciesID
    ) const noexcept;

    bool isPrepared(
        int speciesID,
        AtomicTotalDensityQuality quality
    ) const noexcept;

    void release(int speciesID) noexcept;

    void clear() noexcept;

private:

    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f};
    };

    std::unordered_map<int, Resource> resources;

    static double interpolate(
        const AtomicRadialProfile& profile,
        double radius
    ) noexcept;

    static double associatedLegendre(
        int l,
        int m,
        double x
    ) noexcept;

    static double harmonicNormalization(
        int l,
        int m
    ) noexcept;

    static double realHarmonic(
        int l,
        int m,
        double mu,
        double phi,
        double normalization
    ) noexcept;

    static float sample(
        const Resource& resource,
        int x,
        int y,
        int z
    ) noexcept;

    static glm::vec3 gradient(
        const Resource& resource,
        int x,
        int y,
        int z
    ) noexcept;

    static bool generateSurface(
        const Resource& resource,
        float threshold,
        Surface& surface
    );

    static bool uploadSurface(
        const std::vector<Vertex>& vertices,
        float threshold,
        Surface& surface
    ) noexcept;

    static unsigned int uploadTexture(
        int resolution,
        const float* values
    ) noexcept;

    static void destroySurface(
        Surface& surface
    ) noexcept;

    static void destroyResource(
        Resource& resource
    ) noexcept;
};