#pragma once

#include "AtomicSpecies.h"

#include <glm/glm.hpp>

#include <vector>
#include <string>
#include <cstdint>

struct GeometryMesh
{
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> normals;

    std::vector<std::uint32_t> indices;
    std::vector<int> phase;
};

struct Orbital
{
    int n = 0;
    int l = 0;
    int index = 0;

    int electrons = 0;

    int spinUp = 0;
    int spinDown = 0;

    bool occupied = false;

    float effectiveCharge = 0.0f;

    float radius = 0.0f;
    float meanRadius = 0.0f;

    float radius90 = 0.0f;
    float radius95 = 0.0f;
    float radius99 = 0.0f;

    double densityThreshold = 0.0;
    double targetProbability = 0.0;
    double integrationError = 0.0;

    std::string name;

    std::vector<glm::vec3> cloud;

    std::vector<glm::vec3> electronPositions;
    std::vector<glm::vec3> vacancyPositions;

    GeometryMesh surface;
};

class OrbitalGeometry
{
public:
    static std::vector<Orbital> generate(
        const AtomicSpecies& species
    );

    static GeometryMesh readMesh(
        const nlohmann::json& geometry
    );

    static std::vector<glm::vec3> readCoordinates(
        const nlohmann::json& coordinates
    );

private:
    static glm::vec3 readCoordinate(
        const nlohmann::json& coordinate
    );

    static float readEffectiveCharge(
        const AtomicSpecies& species,
        int n,
        int l
    );
};