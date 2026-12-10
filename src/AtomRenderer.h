#pragma once

#include "AtomicScene.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>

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

private:
    struct Vertex
    {
        glm::vec3 position;
        glm::vec4 color;
        float size;
        float outline;
    };

    struct Mesh
    {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        int count = 0;
    };

    struct Geometry
    {
        Mesh nucleus;
        Mesh cloud;
        Mesh occupancy;

        float radius = 0.0f;
        float nuclearRadius = 0.0f;
    };

    std::unordered_map<int, Geometry> geometries;

    unsigned int program = 0;

    int matrixLocation = -1;
    int centerLocation = -1;
    int scaleLocation = -1;
    int sizeLocation = -1;

    static Mesh createMesh(
        const std::vector<Vertex>& vertices
    );

    static void destroyMesh(Mesh& mesh);

    static std::vector<Vertex> generateNucleus(
        const AtomicSpecies& species
    );

    static unsigned int compileShader(
        unsigned int type,
        const char* source
    );

    bool createProgram();

    void drawMesh(
        const Mesh& mesh,
        const glm::vec3& center,
        float scale,
        float sizeMultiplier
    ) const;

    void cleanup();
};