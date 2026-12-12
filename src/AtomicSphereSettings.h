#pragma once

#include <glm/glm.hpp>

// ============================================================
// SPHERE SKINS
// ============================================================

enum class AtomicSphereSkin : int
{
    Classic  = 0,
    Chemical = 1,
    Outline  = 2,
    Glass    = 3
};

// ============================================================
// ATOMIC RADIUS
// ============================================================

enum class AtomicSphereRadius : int
{
    Mean,
    RMS,
    Probability90,
    Probability95,
    Probability99,
    Covalent,
    VanDerWaals
};

// ============================================================
// COLOR MODE
// ============================================================

enum class AtomicSphereColorMode : int
{
    CPK,
    Procedural,
    Custom
};

// ============================================================
// SPHERE SETTINGS
// ============================================================

struct AtomicSphereSettings
{
    AtomicSphereSkin skin =
        AtomicSphereSkin::Chemical;

    AtomicSphereRadius radius =
        AtomicSphereRadius::Probability95;

    AtomicSphereColorMode colorMode =
        AtomicSphereColorMode::CPK;

    glm::vec3 color{
        0.35f,
        0.55f,
        0.80f
    };

    float opacity = 1.0f;

    void reset() noexcept
    {
        *this = AtomicSphereSettings{};
    }
};