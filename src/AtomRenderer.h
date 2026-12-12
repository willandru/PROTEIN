#pragma once

#include "AtomicScene.h"
#include "OrbitalGeometry.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "AtomicRenderSettings.h"

#include "AtomicSphereRenderer1.h"
#include "AtomicOrbitalsRenderer2.h"
#include "AtomicProbabilityCloudRenderer3.h"
#include "AtomicTotalDensityRenderer4.h"
#include "AtomicNucleusRenderer.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class AtomRenderer
{
public:

    AtomRenderer() = default;

    ~AtomRenderer();

    AtomRenderer(const AtomRenderer&) = delete;

    AtomRenderer& operator=(
        const AtomRenderer&
    ) = delete;

    // ========================================================
    // INITIALIZATION AND RESOURCE MANAGEMENT
    // ========================================================

    bool initialize(
        const AtomicCatalog& catalog,
        const std::string& fontPath
    );

    void clear() noexcept;

    bool isValid() const noexcept;

    // ========================================================
    // RENDERING
    // ========================================================

    void render(
        const AtomicScene& scene,
        const glm::mat4& viewProjection,
        int viewportWidth,
        int viewportHeight
    ) const;

    // ========================================================
    // GEOMETRY
    // ========================================================

    float getRadius(
        int speciesId
    ) const;

    // ========================================================
    // REPRESENTATION MANAGEMENT
    // ========================================================

    void setRenderMode(
        AtomicRenderMode mode
    );

    AtomicRenderMode getRenderMode() const noexcept;

    bool supportsRenderMode(
        AtomicRenderMode mode
    ) const noexcept;

    bool supportsRenderMode(
        int speciesId,
        AtomicRenderMode mode
    ) const noexcept;

    // ========================================================
    // VISUALIZATION SETTINGS
    // ========================================================

    void setSettings(
        const AtomicRenderSettings& settings
    );

    const AtomicRenderSettings&
        getSettings() const noexcept;

private:

    // ========================================================
    // CONSTANTS
    // ========================================================

    static constexpr unsigned int MAX_REFERENCE_DEPTH = 8;

    static constexpr float MINIMUM_OPACITY = 0.001f;

    // ========================================================
    // PREPARED ORBITAL GEOMETRY
    // ========================================================

    struct OrbitalExtent
    {
        float surface = 0.0f;

        std::vector<float> cloudPrefix;
    };

    // ========================================================
    // PREPARED ATOMIC SPECIES
    // ========================================================

    struct SpeciesGeometry
    {
        const AtomicSpecies* species = nullptr;

        std::vector<Orbital> orbitals;

        std::vector<OrbitalExtent> orbitalExtents;

        float densityExtent = 0.0f;
    };

    // ========================================================
    // RENDERABLE ATOMIC INSTANCE
    // ========================================================

    struct VisibleAtom
    {
        const SpeciesGeometry* data = nullptr;

        glm::vec3 position{0.0f};

        float depth = 0.0f;
    };

    // ========================================================
    // SELECTION SHADER UNIFORMS
    // ========================================================

    struct SelectionUniforms
    {
        int viewProjection = -1;

        int model = -1;

        int viewOrigin = -1;

        int color = -1;

        int opacity = -1;

        int lineWidth = -1;
    };

    // ========================================================
    // SHARED GEOMETRY
    // ========================================================

    OrbitalGeometry geometry;

    AtomicMesh unitSphere;

    std::unordered_map<int, AtomicMesh> resources;

    std::unordered_map<int, SpeciesGeometry> speciesData;

    // ========================================================
    // ELECTRONIC RENDERERS
    // ========================================================

    AtomicSphereRenderer1 sphereRenderer;

    AtomicOrbitalsRenderer2 orbitalsRenderer;

    mutable AtomicProbabilityCloudRenderer3 cloudRenderer;

    mutable AtomicTotalDensityRenderer4 densityRenderer;

    // ========================================================
    // NUCLEAR RENDERER
    // ========================================================

    AtomicNucleusRenderer nucleusRenderer;

    // ========================================================
    // SELECTION INDICATOR
    // ========================================================

    AtomicShader selectionShader;

    SelectionUniforms selectionUniforms;

    // ========================================================
    // VISUALIZATION SETTINGS
    // ========================================================

    AtomicRenderSettings settings;

    bool initialized = false;

    // ========================================================
    // FAILED FIELD PREPARATION CACHE
    // ========================================================

    mutable std::unordered_set<int>
        failedCloudSpecies;

    mutable std::unordered_map<
        int,
        AtomicTotalDensityQuality
    > failedDensitySpecies;

    // ========================================================
    // AtomRenderer.cpp
    //
    // INITIALIZATION AND SHARED RESOURCES
    // ========================================================

    void uploadResources(
        const AtomicCatalog& catalog
    );

    void prepareSpecies(
        const AtomicCatalog& catalog
    );

    // ========================================================
    // AtomRendererFields.cpp
    //
    // ELECTRONIC FIELD PREPARATION
    // ========================================================

    bool prepareCloudDensity(
        const SpeciesGeometry& data
    ) const;

    bool prepareTotalDensity(
        const SpeciesGeometry& data
    ) const;

    void prepareActiveResources(
        const std::vector<VisibleAtom>& visible
    ) const;

    // ========================================================
    // AtomRendererRender.cpp
    //
    // GRAPHICAL RENDERING PIPELINE
    // ========================================================

    bool initializeSelection();

    void renderNucleus(
        const SpeciesGeometry& data,
        const glm::vec3& center,
        const glm::mat4& viewProjection
    ) const;

    void renderElectronicGeometry(
        const SpeciesGeometry& data,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        bool opaquePass
    ) const;

    void renderSelection(
        const AtomicScene& scene,
        const glm::mat4& viewProjection
    ) const;

    static glm::vec4 calculateViewOrigin(
        const glm::mat4& viewProjection
    ) noexcept;

    // ========================================================
    // AtomRendererGeometry.cpp
    //
    // GEOMETRIC EXTENTS
    // ========================================================

    void prepareExtents(
        SpeciesGeometry& data
    ) const;

    float getResourceExtent(
        const AtomicGeometryResource& resource,
        unsigned int depth = 0
    ) const noexcept;

    static float getPointExtent(
        const AtomicGeometryResource& resource,
        std::size_t pointCount
    ) noexcept;

    float getElectronicExtent(
        const SpeciesGeometry& data
    ) const;

    // ========================================================
    // AtomRendererSettings.cpp
    //
    // ACTIVE VISUALIZATION PROPERTIES
    // ========================================================

    float getCloudOpacity() const noexcept;

    float getDensityOpacity() const noexcept;

    // ========================================================
    // SHARED NUMERICAL UTILITIES
    // ========================================================

    static float sanitize(
        float value,
        float fallback,
        float minimum,
        float maximum
    ) noexcept
    {
        if (!std::isfinite(value))
            value = fallback;

        return std::clamp(
            value,
            minimum,
            maximum
        );
    }

    static float positiveValue(
        double value
    ) noexcept
    {
        if (
            !std::isfinite(value) ||
            value <= 0.0 ||
            value > std::numeric_limits<float>::max()
        )
        {
            return 0.0f;
        }

        return static_cast<float>(value);
    }

    static bool finiteVector(
        const glm::vec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    static bool finiteVector(
        const glm::vec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    static bool finiteMatrix(
        const glm::mat4& matrix
    ) noexcept
    {
        for (int column = 0; column < 4; ++column)
        {
            if (!finiteVector(matrix[column]))
                return false;
        }

        return true;
    }

    static glm::vec3 sanitizeColor(
        const glm::vec3& color
    ) noexcept
    {
        if (!finiteVector(color))
        {
            return glm::vec3(
                1.0f,
                0.80f,
                0.20f
            );
        }

        return glm::clamp(
            color,
            glm::vec3(0.0f),
            glm::vec3(1.0f)
        );
    }
};