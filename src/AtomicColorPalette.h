#pragma once

#include <glm/glm.hpp>

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace AtomicColorPalette
{
    // ========================================================
    // CPK / JMOL REFERENCE PALETTE
    //
    // Array index corresponds to atomic number Z.
    // Index zero is reserved for invalid atomic numbers.
    // ========================================================

    inline constexpr std::array<std::uint32_t, 110> CPK = {{
        0x808080,

        // Z = 1 - 10
        0xFFFFFF, 0xD9FFFF, 0xCC80FF, 0xC2FF00, 0xFFB5B5,
        0x909090, 0x3050F8, 0xFF0D0D, 0x90E050, 0xB3E3F5,

        // Z = 11 - 20
        0xAB5CF2, 0x8AFF00, 0xBFA6A6, 0xF0C8A0, 0xFF8000,
        0xFFFF30, 0x1FF01F, 0x80D1E3, 0x8F40D4, 0x3DFF00,

        // Z = 21 - 30
        0xE6E6E6, 0xBFC2C7, 0xA6A6AB, 0x8A99C7, 0x9C7AC7,
        0xE06633, 0xF090A0, 0x50D050, 0xC88033, 0x7D80B0,

        // Z = 31 - 40
        0xC28F8F, 0x668F8F, 0xBD80E3, 0xFFA100, 0xA62929,
        0x5CB8D1, 0x702EB0, 0x00FF00, 0x94FFFF, 0x94E0E0,

        // Z = 41 - 50
        0x73C2C9, 0x54B5B5, 0x3B9E9E, 0x248F8F, 0x0A7D8C,
        0x006985, 0xC0C0C0, 0xFFD98F, 0xA67573, 0x668080,

        // Z = 51 - 60
        0x9E63B5, 0xD47A00, 0x940094, 0x429EB0, 0x57178F,
        0x00C900, 0x70D4FF, 0xFFFFC7, 0xD9FFC7, 0xC7FFC7,

        // Z = 61 - 70
        0xA3FFC7, 0x8FFFC7, 0x61FFC7, 0x45FFC7, 0x30FFC7,
        0x1FFFC7, 0x00FF9C, 0x00E675, 0x00D452, 0x00BF38,

        // Z = 71 - 80
        0x00AB24, 0x4DC2FF, 0x4DA6FF, 0x2194D6, 0x267DAB,
        0x266696, 0x175487, 0xD0D0E0, 0xFFD123, 0xB8B8D0,

        // Z = 81 - 90
        0xA6544D, 0x575961, 0x9E4FB5, 0xAB5C00, 0x754F45,
        0x428296, 0x420066, 0x007D00, 0x70ABFA, 0x00BAFF,

        // Z = 91 - 100
        0x00A1FF, 0x008FFF, 0x0080FF, 0x006BFF, 0x545CF2,
        0x785CE3, 0x8A4FE3, 0xA136D4, 0xB31FD4, 0xB31FBA,

        // Z = 101 - 109
        0xB30DA6, 0xBD0D87, 0xC70066, 0xCC0059, 0xD1004F,
        0xD90045, 0xE00038, 0xE6002E, 0xEB0026
    }};

    // ========================================================
    // COLOR UTILITIES
    // ========================================================

    inline glm::vec3 fromHex(
        std::uint32_t value
    ) noexcept
    {
        constexpr float inverse255 = 1.0f / 255.0f;

        return glm::vec3(
            static_cast<float>((value >> 16) & 0xFF),
            static_cast<float>((value >> 8) & 0xFF),
            static_cast<float>(value & 0xFF)
        ) * inverse255;
    }

    inline float normalize(
        float value,
        float fallback = 0.5f
    ) noexcept
    {
        if (!std::isfinite(value))
            value = fallback;

        return std::clamp(value, 0.0f, 1.0f);
    }

    inline glm::vec3 sanitize(
        const glm::vec3& color
    ) noexcept
    {
        return glm::vec3(
            normalize(color.r),
            normalize(color.g),
            normalize(color.b)
        );
    }

    inline glm::vec3 hsvToRgb(
        double hue,
        double saturation,
        double value
    ) noexcept
    {
        hue -= std::floor(hue);

        saturation = std::clamp(saturation, 0.0, 1.0);
        value = std::clamp(value, 0.0, 1.0);

        const double chroma = value * saturation;
        const double sector = hue * 6.0;

        const double secondary =
            chroma *
            (1.0 - std::abs(
                std::fmod(sector, 2.0) - 1.0
            ));

        const double offset = value - chroma;

        glm::dvec3 color(0.0);

        switch (static_cast<int>(sector) % 6)
        {
            case 0:
                color = glm::dvec3(chroma, secondary, 0.0);
                break;

            case 1:
                color = glm::dvec3(secondary, chroma, 0.0);
                break;

            case 2:
                color = glm::dvec3(0.0, chroma, secondary);
                break;

            case 3:
                color = glm::dvec3(0.0, secondary, chroma);
                break;

            case 4:
                color = glm::dvec3(secondary, 0.0, chroma);
                break;

            case 5:
                color = glm::dvec3(chroma, 0.0, secondary);
                break;
        }

        return glm::vec3(
            color + glm::dvec3(offset)
        );
    }

    // ========================================================
    // PROCEDURAL PALETTE
    // ========================================================

    inline glm::vec3 procedural(
        int atomicNumber
    ) noexcept
    {
        if (atomicNumber <= 0)
            return glm::vec3(0.5f);

        constexpr double goldenRatio =
            0.6180339887498948482;

        const double hue =
            0.58 +
            (static_cast<double>(atomicNumber) - 1.0) *
            goldenRatio;

        return hsvToRgb(
            hue,
            0.58,
            0.80
        );
    }

    // ========================================================
    // CONVENTIONAL PALETTE
    // ========================================================

    inline bool hasCPKColor(
        int atomicNumber
    ) noexcept
    {
        return atomicNumber > 0 &&
            static_cast<std::size_t>(atomicNumber) < CPK.size();
    }

    inline glm::vec3 cpk(
        int atomicNumber
    ) noexcept
    {
        if (hasCPKColor(atomicNumber))
        {
            return fromHex(
                CPK[static_cast<std::size_t>(atomicNumber)]
            );
        }

        return procedural(atomicNumber);
    }

    // ========================================================
    // PERCEPTUAL CONTRAST
    // ========================================================

    inline float linearChannel(
        float value
    ) noexcept
    {
        value = normalize(value);

        if (value <= 0.04045f)
            return value / 12.92f;

        return std::pow(
            (value + 0.055f) / 1.055f,
            2.4f
        );
    }

    inline float luminance(
        const glm::vec3& color
    ) noexcept
    {
        return
            0.2126f * linearChannel(color.r) +
            0.7152f * linearChannel(color.g) +
            0.0722f * linearChannel(color.b);
    }

    inline glm::vec3 contrastingText(
        const glm::vec3& background
    ) noexcept
    {
        const float light = luminance(background);

        const float whiteContrast =
            1.05f / (light + 0.05f);

        const float blackContrast =
            (light + 0.05f) / 0.05f;

        if (whiteContrast >= blackContrast)
            return glm::vec3(1.0f);

        return glm::vec3(0.0f);
    }
}