#pragma once

#include "AtomicSpecies.h"

#include <glm/glm.hpp>
#include <vector>
#include <string>

struct Orbital
{
    int n = 0;
    int l = 0;
    int index = 0;
    int electrons = 0;

    float effectiveCharge = 1.0f;
    float radius = 0.0f;

    std::string name;

    std::vector<glm::vec3> cloud;
    std::vector<glm::vec3> electronPositions;
    std::vector<glm::vec3> vacancyPositions;
};

class OrbitalGeometry
{
public:
    static std::vector<Orbital> generate(
        const AtomicSpecies& species
    );

private:
    struct Subshell
    {
        int n;
        int l;
        int electrons;
    };

    static std::vector<Subshell> parseConfiguration(
        const std::string& configuration
    );

    static float calculateEffectiveCharge(
        const AtomicSpecies& species,
        const std::vector<Subshell>& subshells,
        const Subshell& target
    );

    static void generateCloud(Orbital& orbital);

    static void generateOccupancy(Orbital& orbital);

    static double radialFunction(
        int n,
        int l,
        double rho
    );

    static double angularFunction(
        int l,
        int index,
        const glm::vec3& direction
    );
};