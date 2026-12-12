#include "AtomicTotalDensityShader.h"
#include "AtomicColorPalette.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr const char* VERTEX_SHADER = R"GLSL(

#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uViewProjection;

uniform vec3 uCenter;

uniform float uExtent;

uniform int uRepresentation;

uniform int uSectionPlane;
uniform float uSectionPosition;

out vec3 vPosition;
out vec3 vNormal;

const int CROSS_SECTION = 2;

void main()
{
    vec3 position;
    vec3 normal;

    if (uRepresentation == CROSS_SECTION)
    {
        const vec2 corners[4] = vec2[4](
            vec2(-1.0, -1.0),
            vec2( 1.0, -1.0),
            vec2(-1.0,  1.0),
            vec2( 1.0,  1.0)
        );

        float offset =
            uSectionPosition * uExtent;

        float sectionRadius = sqrt(
            max(
                uExtent * uExtent -
                offset * offset,
                0.0
            )
        );

        vec2 p =
            corners[gl_VertexID] *
            sectionRadius;

        if (uSectionPlane == 0)
        {
            position = vec3(p.x, p.y, offset);
            normal = vec3(0.0, 0.0, 1.0);
        }
        else if (uSectionPlane == 1)
        {
            position = vec3(p.x, offset, p.y);
            normal = vec3(0.0, 1.0, 0.0);
        }
        else
        {
            position = vec3(offset, p.x, p.y);
            normal = vec3(1.0, 0.0, 0.0);
        }
    }
    else
    {
        position = aPosition;
        normal = aNormal;
    }

    vPosition = position;
    vNormal = normal;

    gl_Position =
        uViewProjection *
        vec4(uCenter + position, 1.0);
}

)GLSL";

    constexpr const char* FRAGMENT_SHADER = R"GLSL(

#version 330 core

in vec3 vPosition;
in vec3 vNormal;

out vec4 FragColor;

uniform float uExtent;
uniform int uResolution;

uniform sampler3D uDensityTexture;

uniform int uRepresentation;

uniform int uPalette;
uniform vec3 uColor;

uniform float uThreshold;
uniform float uColorPosition;

uniform float uOpacity;
uniform float uContrast;

uniform bool uLighting;
uniform bool uLogarithmic;

uniform bool uShowContours;
uniform int uContourCount;

const int CROSS_SECTION = 2;

const float EPSILON = 0.000001;

// ============================================================
// SCALAR FIELD
// ============================================================

float density(vec3 position)
{
    if (
        dot(position, position) >
        uExtent * uExtent
    )
        return 0.0;

    float resolution = float(uResolution);

    vec3 coordinate =
        position / (2.0 * uExtent) + 0.5;

    coordinate =
        (
            coordinate * (resolution - 1.0) +
            0.5
        ) / resolution;

    return max(
        texture(uDensityTexture, coordinate).r,
        0.0
    );
}

// ============================================================
// COLOR PALETTES
// ============================================================

vec3 interpolatePalette(
    float value,
    vec3 first,
    vec3 second,
    vec3 third,
    vec3 fourth
)
{
    float t = clamp(value, 0.0, 1.0) * 3.0;

    if (t < 1.0)
        return mix(first, second, t);

    if (t < 2.0)
        return mix(second, third, t - 1.0);

    return mix(third, fourth, t - 2.0);
}

vec3 palette(float value)
{
    float t = clamp(value, 0.0, 1.0);

    // Thermal.

    if (uPalette == 0)
    {
        return interpolatePalette(
            t,
            vec3(0.15, 0.04, 0.35),
            vec3(0.62, 0.08, 0.60),
            vec3(1.00, 0.35, 0.12),
            vec3(1.00, 0.97, 0.72)
        );
    }

    // Viridis.

    if (uPalette == 1)
    {
        return interpolatePalette(
            t,
            vec3(0.267, 0.005, 0.329),
            vec3(0.191, 0.407, 0.556),
            vec3(0.208, 0.719, 0.473),
            vec3(0.993, 0.906, 0.144)
        );
    }

    // Ocean.

    if (uPalette == 2)
    {
        return interpolatePalette(
            t,
            vec3(0.03, 0.08, 0.25),
            vec3(0.05, 0.32, 0.75),
            vec3(0.15, 0.85, 0.95),
            vec3(0.90, 1.00, 1.00)
        );
    }

    // Plasma.

    if (uPalette == 3)
    {
        return interpolatePalette(
            t,
            vec3(0.05, 0.03, 0.53),
            vec3(0.61, 0.09, 0.62),
            vec3(0.93, 0.48, 0.32),
            vec3(0.94, 0.98, 0.13)
        );
    }

    // Monochrome.

    if (uPalette == 4)
        return vec3(0.12 + 0.88 * t);

    // CPK and custom.

    return mix(
        uColor * 0.30,
        uColor,
        t
    );
}

// ============================================================
// LIGHTING
// ============================================================

vec3 shade(vec3 color)
{
    if (!uLighting)
        return color;

    float magnitude = length(vNormal);

    if (magnitude <= EPSILON)
        return color;

    vec3 normal = vNormal / magnitude;

    if (!gl_FrontFacing)
        normal = -normal;

    vec3 lightDirection = normalize(
        vec3(0.45, 0.65, 1.0)
    );

    float diffuse =
        0.35 +
        0.65 * max(
            dot(normal, lightDirection),
            0.0
        );

    return clamp(
        color * diffuse,
        0.0,
        1.0
    );
}

// ============================================================
// CROSS SECTION
// ============================================================

float transfer(float value)
{
    value = clamp(value, 0.0, 1.0);

    if (uLogarithmic)
    {
        value =
            log(1.0 + 999.0 * value) /
            log(1000.0);
    }

    return pow(
        value,
        1.0 / max(uContrast, 0.01)
    );
}

vec4 renderSection()
{
    float value = density(vPosition);

    float normalized = clamp(
        (value - uThreshold) /
        max(1.0 - uThreshold, EPSILON),
        0.0,
        1.0
    );

    float intensity = transfer(normalized);

    vec3 color = palette(
        mix(0.40, 1.0, intensity)
    );

    if (uShowContours)
    {
        float level =
            intensity * float(uContourCount);

        float distanceToContour =
            abs(
                fract(level + 0.5) - 0.5
            );

        float width = clamp(
            fwidth(level),
            0.015,
            0.25
        );

        float contour =
            1.0 - smoothstep(
                0.0,
                width,
                distanceToContour
            );

        color = mix(
            color,
            vec3(0.95),
            contour * 0.55
        );
    }

    if (value < uThreshold)
        discard;

    return vec4(color, uOpacity);
}

// ============================================================
// FRAGMENT PROCESSING
// ============================================================

void main()
{
    if (uOpacity <= 0.001)
        discard;

    if (uRepresentation == CROSS_SECTION)
    {
        FragColor = renderSection();
        return;
    }

    vec3 color = palette(
        mix(
            0.40,
            0.95,
            clamp(uColorPosition, 0.0, 1.0)
        )
    );

    FragColor = vec4(
        shade(color),
        uOpacity
    );
}

)GLSL";

    float sanitize(
        float value,
        float minimum,
        float maximum,
        float fallback
    ) noexcept
    {
        return std::isfinite(value)
            ? std::clamp(value, minimum, maximum)
            : fallback;
    }
}

// ============================================================
// LIFECYCLE
// ============================================================

bool AtomicTotalDensityShader::initialize()
{
    clear();

    if (!shader.initialize(
        VERTEX_SHADER,
        FRAGMENT_SHADER
    ))
        return false;

    if (!locateUniforms())
    {
        clear();
        return false;
    }

    return true;
}

void AtomicTotalDensityShader::clear() noexcept
{
    shader.clear();

    uniforms = {};
}

bool AtomicTotalDensityShader::isValid() const noexcept
{
    return shader.isValid();
}

void AtomicTotalDensityShader::bind() const noexcept
{
    shader.bind();
}

// ============================================================
// UNIFORMS
// ============================================================

bool AtomicTotalDensityShader::locateUniforms()
{
    struct Binding
    {
        int* location;
        const char* name;
    };

    const Binding bindings[] =
    {
        {&uniforms.viewProjection, "uViewProjection"},
        {&uniforms.center, "uCenter"},

        {&uniforms.extent, "uExtent"},
        {&uniforms.resolution, "uResolution"},
        {&uniforms.densityTexture, "uDensityTexture"},

        {&uniforms.representation, "uRepresentation"},

        {&uniforms.palette, "uPalette"},
        {&uniforms.color, "uColor"},

        {&uniforms.threshold, "uThreshold"},
        {&uniforms.colorPosition, "uColorPosition"},

        {&uniforms.opacity, "uOpacity"},
        {&uniforms.contrast, "uContrast"},

        {&uniforms.lighting, "uLighting"},
        {&uniforms.logarithmic, "uLogarithmic"},

        {&uniforms.sectionPlane, "uSectionPlane"},
        {&uniforms.sectionPosition, "uSectionPosition"},

        {&uniforms.showContours, "uShowContours"},
        {&uniforms.contourCount, "uContourCount"}
    };

    for (const auto& binding : bindings)
    {
        *binding.location =
            shader.getUniformLocation(binding.name);

        if (*binding.location < 0)
            return false;
    }

    return true;
}

// ============================================================
// GEOMETRY
// ============================================================

void AtomicTotalDensityShader::configureGeometry(
    const glm::mat4& viewProjection,
    const glm::vec3& center,
    float extent,
    int resolution
) const noexcept
{
    shader.setMat4(
        uniforms.viewProjection,
        viewProjection
    );

    shader.setVec3(
        uniforms.center,
        center
    );

    shader.setFloat(
        uniforms.extent,
        extent
    );

    shader.setInt(
        uniforms.resolution,
        resolution
    );

    shader.setInt(
        uniforms.densityTexture,
        0
    );
}

// ============================================================
// APPEARANCE
// ============================================================

void AtomicTotalDensityShader::configureAppearance(
    const AtomicSpecies& species,
    const AtomicTotalDensitySettings& settings
) const noexcept
{
    float opacity = 0.65f;
    float contrast = 1.0f;

    bool lighting = true;
    bool logarithmic = false;

    switch (settings.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:

            opacity = settings.isosurface.opacity;
            lighting = settings.isosurface.lighting;

            break;

        case AtomicTotalDensitySkin::Multilayer:

            opacity = settings.multilayer.opacity;
            lighting = settings.multilayer.lighting;

            break;

        case AtomicTotalDensitySkin::CrossSection:

            opacity = settings.crossSection.opacity;
            contrast = settings.crossSection.contrast;

            logarithmic =
                settings.crossSection.logarithmic;

            lighting = false;

            break;
    }

    glm::vec3 color =
        AtomicColorPalette::sanitize(settings.color);

    if (
        settings.palette ==
        AtomicTotalDensityPalette::CPK
    )
    {
        color = AtomicColorPalette::cpk(
            species.protons
        );
    }

    shader.setInt(
        uniforms.representation,
        std::clamp(
            static_cast<int>(settings.skin),
            0,
            2
        )
    );

    shader.setInt(
        uniforms.palette,
        std::clamp(
            static_cast<int>(settings.palette),
            0,
            6
        )
    );

    shader.setVec3(
        uniforms.color,
        color
    );

    shader.setFloat(
        uniforms.threshold,
        AtomicTotalDensitySettings::REFERENCE_THRESHOLD
    );

    shader.setFloat(
        uniforms.colorPosition,
        0.0f
    );

    shader.setFloat(
        uniforms.opacity,
        sanitize(
            opacity,
            0.0f,
            1.0f,
            0.65f
        )
    );

    shader.setFloat(
        uniforms.contrast,
        sanitize(
            contrast,
            0.25f,
            4.0f,
            1.0f
        )
    );

    shader.setBool(
        uniforms.lighting,
        lighting
    );

    shader.setBool(
        uniforms.logarithmic,
        logarithmic
    );

    const auto& section =
        settings.crossSection;

    shader.setInt(
        uniforms.sectionPlane,
        std::clamp(
            static_cast<int>(section.plane),
            0,
            2
        )
    );

    shader.setFloat(
        uniforms.sectionPosition,
        sanitize(
            section.position,
            -1.0f,
            1.0f,
            0.0f
        )
    );

    shader.setBool(
        uniforms.showContours,
        section.showContours
    );

    shader.setInt(
        uniforms.contourCount,
        std::clamp(
            section.contourCount,
            2,
            32
        )
    );
}

void AtomicTotalDensityShader::configureSurface(
    float threshold,
    float colorPosition
) const noexcept
{
    shader.setFloat(
        uniforms.threshold,
        sanitize(
            threshold,
            0.000001f,
            1.0f,
            AtomicTotalDensitySettings::REFERENCE_THRESHOLD
        )
    );

    shader.setFloat(
        uniforms.colorPosition,
        sanitize(
            colorPosition,
            0.0f,
            1.0f,
            0.0f
        )
    );
}