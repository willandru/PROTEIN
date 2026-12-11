
#pragma once

#include "AtomicScene.h"
#include "OrbitalGeometry.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"

#include "AtomicSphereRenderer1.h"
#include "AtomicShellsRenderer2.h"
#include "AtomicOrbitalsRenderer3.h"
#include "AtomicProbabilityCloudRenderer4.h"
#include "AtomicTotalDensityRenderer5.h"

#include "AtomicNucleusRenderer.h"
#include "AtomicMarkersRenderer.h"

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>
#include <vector>

enum class AtomicRenderMode : int
{
    AtomicSphere = 1,
    Shells = 2,
    Orbitals = 4,
    ProbabilityCloud = 5,
    TotalDensity = 6,

    // Temporary compatibility with the current interface.
    Subshells = 3
};

enum class AtomicRadiusMode : int
{
    Mean = 0,
    Probability90 = 1,
    Probability95 = 2,
    Probability99 = 3,
    Covalent = 4,
    VanDerWaals = 5
};

struct AtomicRenderSettings
{
    AtomicRenderMode mode =
        AtomicRenderMode::ProbabilityCloud;

    AtomicRadiusMode radiusMode =
        AtomicRadiusMode::Probability95;

    bool showNucleus = true;
    bool showElectronMarkers = true;
    bool showElectronVacancies = true;
    bool showVacantOrbitals = false;
    bool showSelection = true;

    float nuclearScale = 1.0f;
    float surfaceOpacity = 0.30f;
    float cloudOpacity = 0.13f;
    float pointSize = 2.0f;

    float contourOpacity = 0.90f;
    float contourWidth = 1.5f;

    float electronMarkerSize = 6.0f;
    float vacancyMarkerSize = 6.0f;

    bool surfaceLighting = true;
    bool showOrbitalPhase = true;
};

class AtomRenderer
{
public:
    AtomRenderer() = default;
    ~AtomRenderer();

    AtomRenderer(const AtomRenderer&) = delete;
    AtomRenderer& operator=(const AtomRenderer&) = delete;

    bool initialize(
        const AtomicCatalog& catalog
    );

    bool initialize(
        const AtomicCatalog& catalog,
        const std::string& geometryPath
    );

    bool initialize(
        const AtomicCatalog& catalog,
        const OrbitalGeometry& library
    );

    void render(
        const AtomicScene& scene,
        const glm::mat4& viewProjection,
        int viewportWidth,
        int viewportHeight
    ) const;

    float getRadius(int speciesId) const;

    void setRenderMode(AtomicRenderMode mode);
    AtomicRenderMode getRenderMode() const;

    void setRadiusMode(AtomicRadiusMode mode);
    AtomicRadiusMode getRadiusMode() const;

    void setSettings(
        const AtomicRenderSettings& settings
    );

    const AtomicRenderSettings& getSettings() const;

    bool supportsRenderMode(
        AtomicRenderMode mode
    ) const noexcept;

private:
    struct OrbitalExtent
    {
        float surface = 0.0f;
        float cloud = 0.0f;
    };

    struct SpeciesGeometry
    {
        const AtomicSpecies* species = nullptr;

        std::vector<Orbital> orbitals;

        std::vector<OrbitalExtent> orbitalExtents;

        AtomicMarkersRenderer::Geometry markers;

        float nuclearExtent = 0.0f;

        float densityExtent = 0.0f;

        float electronMarkerExtent = 0.0f;

        float occupiedVacancyExtent = 0.0f;

        float emptyVacancyExtent = 0.0f;
    };

    // Shared geometry and GPU resources.

    OrbitalGeometry geometry;

    AtomicShader shader;

    AtomicMesh unitSphere;

    std::unordered_map<int, AtomicMesh> resources;

    std::unordered_map<int, SpeciesGeometry> speciesData;

    // Specialized electronic renderers.

    AtomicSphereRenderer1 sphereRenderer;

    AtomicShellsRenderer2 shellsRenderer;

    AtomicOrbitalsRenderer3 orbitalsRenderer;

    AtomicProbabilityCloudRenderer4 cloudRenderer;

    AtomicTotalDensityRenderer5 densityRenderer;

    // Complementary renderers.

    AtomicNucleusRenderer nucleusRenderer;

    AtomicMarkersRenderer markersRenderer;

    AtomicRenderSettings settings;

    void uploadResources(
        const AtomicCatalog& catalog
    );

    void prepareSpecies(
        const AtomicCatalog& catalog
    );

    void prepareExtents(
        SpeciesGeometry& data
    ) const;

    void cleanup() noexcept;

    void renderNucleus(
        const SpeciesGeometry& data,
        const glm::vec3& center
    ) const;

    void renderElectronicGeometry(
        const SpeciesGeometry& data,
        const glm::vec3& center
    ) const;

    void renderMarkers(
        const SpeciesGeometry& data,
        const glm::vec3& center
    ) const;

    void renderSelection(
        const AtomicScene& scene
    ) const;

    float getResourceExtent(
        const AtomicGeometryResource& resource,
        unsigned int depth = 0
    ) const noexcept;

    static float getPointExtent(
        const AtomicGeometryResource& resource,
        std::size_t pointCount
    ) noexcept;

    static bool markerMode(
        AtomicRenderMode mode
    ) noexcept;

    static AtomicRenderMode normalizeMode(
        AtomicRenderMode mode
    ) noexcept;

    AtomicSphereRenderer1::RadiusMode
        getSphereRadiusMode() const noexcept;
};
