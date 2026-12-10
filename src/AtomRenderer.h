#pragma once

#include "AtomicScene.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <array>
#include <vector>
#include <string>
#include <cstdint>
#include <unordered_map>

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
    AtomRenderer& operator=(const AtomRenderer&) = delete;

    bool initialize(const AtomicCatalog& catalog);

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

    void setSettings(const AtomicRenderSettings& settings);

    const AtomicRenderSettings& getSettings() const;

private:
    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f};

        glm::vec4 color{1.0f};

        float size = 1.0f;
        float outline = 0.0f;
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

    struct SphereReference
    {
        std::string meshId;

        float radius = 0.0f;

        bool available = false;
    };

    using SphereCollection =
        std::array<SphereReference, 6>;

    struct ElectronicGroup
    {
        int n = 0;
        int l = 0;

        int electrons = 0;

        SphereCollection spheres;

        Mesh markers;
    };

    struct OrbitalRenderData
    {
        int n = 0;
        int l = 0;
        int index = 0;

        int electrons = 0;

        bool occupied = false;

        Mesh surface;
        Mesh cloud;
        Mesh markers;
    };

    struct Geometry
    {
        std::unordered_map<std::string, Mesh> sharedMeshes;

        SphereReference nuclearSurface;

        Mesh nucleus;

        SphereCollection atomicSpheres;

        std::vector<ElectronicGroup> shells;
        std::vector<ElectronicGroup> subshells;

        std::vector<OrbitalRenderData> orbitals;

        Mesh totalDensity;

        float radius = 0.0f;
        float nuclearRadius = 0.0f;
    };

    std::unordered_map<int, Geometry> geometries;

    AtomicRenderSettings settings;

    Mesh selectionMarker;

    unsigned int program = 0;

    int matrixLocation = -1;
    int centerLocation = -1;
    int scaleLocation = -1;
    int sizeLocation = -1;
    int colorLocation = -1;
    int opacityLocation = -1;
    int pointModeLocation = -1;
    int lightingLocation = -1;

    static Mesh createMesh(
        const std::vector<Vertex>& vertices,
        const std::vector<std::uint32_t>& indices,
        unsigned int primitive
    );

    static Mesh createSurface(
        const GeometryMesh& geometry,
        bool usePhase
    );

    static Mesh createMarkers(
        const nlohmann::json& markers
    );

    static Mesh createNucleus(
        const nlohmann::json& nuclearGeometry
    );

    static Mesh createCloud(
        const Orbital& orbital
    );

    static SphereReference readSphereReference(
        const nlohmann::json& reference
    );

    static SphereCollection readSphereCollection(
        const nlohmann::json& references
    );

    static glm::vec4 getShellColor(int n);

    static glm::vec4 getSubshellColor(int l);

    static void destroyMesh(Mesh& mesh);

    static void destroyGeometry(Geometry& geometry);

    static unsigned int compileShader(
        unsigned int type,
        const char* source
    );

    bool createProgram();

    const SphereReference* selectSphere(
        const SphereCollection& spheres,
        bool atomicSphere
    ) const;

    void drawMesh(
        const Mesh& mesh,
        const glm::vec3& center,
        float scale,
        float sizeMultiplier,
        const glm::vec4& color,
        float opacity,
        bool lighting
    ) const;

    void drawSphere(
        const Geometry& geometry,
        const SphereReference& sphere,
        const glm::vec3& center,
        const glm::vec4& color,
        float opacity,
        float scaleMultiplier = 1.0f
    ) const;

    void renderNucleus(
        const Geometry& geometry,
        const glm::vec3& center
    ) const;

    void renderElectronicGeometry(
        const Geometry& geometry,
        const glm::vec3& center
    ) const;

    void renderElectronMarkers(
        const Geometry& geometry,
        const glm::vec3& center
    ) const;

    void renderSelection(
        const AtomicScene& scene,
        const glm::mat4& viewProjection,
        int viewportHeight
    ) const;

    void cleanup();
};