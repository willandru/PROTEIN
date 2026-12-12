#pragma once

#include <glm/glm.hpp>

enum class AtomicNucleusSkin : int
{
    Nucleons = 0,
    Compact  = 1,
    Luminous = 2
};

struct AtomicNucleonsSettings
{
    bool showProtons = true;
    bool showNeutrons = true;

    bool lighting = true;

    float nucleonScale = 1.0f;

    glm::vec3 protonColor{
        0.15f, 0.40f, 1.00f
    };

    glm::vec3 neutronColor{
        0.95f, 0.95f, 0.95f
    };
};

struct AtomicCompactNucleusSettings
{
    bool lighting = true;

    glm::vec3 color{
        0.35f, 0.60f, 0.95f
    };

    float shininess = 48.0f;
};

struct AtomicLuminousNucleusSettings
{
    glm::vec3 color{
        0.30f, 0.60f, 1.00f
    };

    float brightness = 1.0f;

    float glow = 0.65f;

    float haloScale = 1.8f;
};

struct AtomicNucleusSettings
{
    bool visible = true;

    AtomicNucleusSkin skin =
        AtomicNucleusSkin::Nucleons;

    float scale = 1.0f;

    float opacity = 1.0f;

    AtomicNucleonsSettings nucleons;

    AtomicCompactNucleusSettings compact;

    AtomicLuminousNucleusSettings luminous;

    void resetCurrentSkin() noexcept
    {
        switch (skin)
        {
            case AtomicNucleusSkin::Nucleons:
                nucleons = AtomicNucleonsSettings{};
                break;

            case AtomicNucleusSkin::Compact:
                compact = AtomicCompactNucleusSettings{};
                break;

            case AtomicNucleusSkin::Luminous:
                luminous = AtomicLuminousNucleusSettings{};
                break;
        }
    }

    void reset() noexcept
    {
        *this = AtomicNucleusSettings{};
    }
};