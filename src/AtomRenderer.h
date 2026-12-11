#pragma once

#include "AtomicScene.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>


enum class AtomicRenderMode : int
{
    AtomicSphere = 1,
    Shells = 2,
    Subshells = 3,
    Orbitals = 4,
    ProbabilityCloud = 5,
    TotalDensity = 6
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
};


class AtomRenderer
{
public:
    AtomRenderer() = default;
    ~AtomRenderer();

    AtomRenderer(const AtomRenderer&) = delete;

    AtomRenderer& operator=(
        const AtomRenderer&
    ) = delete;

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
    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f};
        float phase = 0.0f;
    };

    struct Mesh
    {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        unsigned int ebo = 0;

        unsigned int primitive = 0;

        int count = 0;

        bool indexed = false;
    };

    struct GPUResource
    {
        Mesh mesh;
    };

    struct Marker
    {
        glm::vec3 position{0.0f};
        glm::vec4 color{1.0f};
    };

    struct OrbitalInstance
    {
        int n = 0;
        int l = 0;
        int electrons = 0;

        int surfaceId = 0;
        int cloudId = 0;

        glm::mat4 transform{1.0f};
    };

    struct SpeciesGeometry
    {
        const AtomicSpecies* species = nullptr;

        float displayRadius = 0.0f;

        std::vector<OrbitalInstance> orbitals;

        std::vector<Marker> nucleons;

        Mesh electronMarkers;
        Mesh vacancyMarkers;
    };

    struct DrawCommand
    {
        const Mesh* mesh = nullptr;

        glm::mat4 model{1.0f};

        glm::vec4 color{1.0f};

        float opacity = 1.0f;
        float pointSize = 1.0f;

        bool lighting = false;
        bool usePhase = false;
        bool reverseNormal = false;
    };

    struct ShaderLocations
    {
        int viewProjection = -1;
        int model = -1;
        int color = -1;
        int opacity = -1;
        int pointSize = -1;
        int pointMode = -1;
        int lighting = -1;
        int usePhase = -1;
        int reverseNormal = -1;
    };

    OrbitalGeometry geometry;

    std::unordered_map<int, GPUResource> resources;

    std::unordered_map<int, SpeciesGeometry> speciesData;

    Mesh unitSphere;

    unsigned int program = 0;

    ShaderLocations locations;

    AtomicRenderSettings settings;

    static Mesh createMesh(
        const std::vector<Vertex>& vertices,
        const std::vector<std::uint32_t>& indices,
        unsigned int primitive
    );

    static Mesh createUnitSphere();

    static Mesh createResourceMesh(
        const AtomicGeometryResource& resource
    );

    static Mesh createPointMesh(
        const std::vector<glm::vec3>& points
    );

    static void destroyMesh(
        Mesh& mesh
    ) noexcept;

    static unsigned int compileShader(
        unsigned int type,
        const char* source
    );

    bool createProgram();

    void uploadResources();

    void prepareSpecies(
        const AtomicCatalog& catalog
    );

    void cleanup() noexcept;

    void draw(
        const DrawCommand& command
    ) const;

    void drawSphere(
        const glm::vec3& center,
        float radius,
        const glm::vec4& color,
        float opacity,
        bool lighting = true
    ) const;

    void drawResource(
        int geometryId,
        const glm::mat4& transform,
        const glm::vec4& color,
        float opacity,
        float pointSize,
        bool usePhase
    ) const;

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

    float selectRadius(
        const AtomicRadii& radii
    ) const noexcept;

    float selectAtomicRadius(
        const SpeciesGeometry& data
    ) const noexcept;

    static glm::vec4 shellColor(int n);

    static glm::vec4 subshellColor(int l);
};