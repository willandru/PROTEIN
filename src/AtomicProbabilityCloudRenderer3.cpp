#include "AtomicProbabilityCloudRenderer3.h"
#include "AtomicColorPalette.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

// ============================================================
// SPECIALIZED SHADERS
// ============================================================

namespace
{
    constexpr const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        layout(location = 0) in vec3 aPosition;

        layout(location = 3) in float aDensity;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;

        uniform float uPointSize;
        uniform float uHaloSize;
        uniform float uMaximumPointSize;

        uniform int uSkin;
        uniform int uRenderPass;

        out float vDensity;

        const int NEBULA = 1;

        void main()
        {
            vec4 world =
                uModel * vec4(aPosition, 1.0);

            gl_Position =
                uViewProjection * world;

            float size = uPointSize;

            if (
                uSkin == NEBULA &&
                uRenderPass == 0
            )
            {
                size *= uHaloSize;
            }

            gl_PointSize = clamp(
                size,
                1.0,
                uMaximumPointSize
            );

            vDensity = max(
                aDensity,
                0.0
            );
        }
    )GLSL";

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in float vDensity;

        uniform vec3 uColor;

        uniform int uSkin;
        uniform int uRenderPass;
        uniform int uPalette;

        uniform float uOpacity;
        uniform float uBrightness;
        uniform float uContrast;
        uniform float uGlow;

        uniform float uMaximumDensity;

        uniform bool uLogarithmic;

        out vec4 fragmentColor;

        const int QUANTUM = 0;
        const int NEBULA  = 1;
        const int ENERGY  = 2;

        // ====================================================
        // COLOR PALETTES
        // ====================================================

        vec3 thermal(float t)
        {
            vec3 c0 = vec3(0.12, 0.03, 0.30);
            vec3 c1 = vec3(0.30, 0.12, 0.78);
            vec3 c2 = vec3(0.90, 0.10, 0.42);
            vec3 c3 = vec3(1.00, 0.52, 0.10);
            vec3 c4 = vec3(1.00, 0.98, 0.75);

            if (t < 0.25)
                return mix(c0, c1, t * 4.0);

            if (t < 0.50)
                return mix(c1, c2, (t - 0.25) * 4.0);

            if (t < 0.75)
                return mix(c2, c3, (t - 0.50) * 4.0);

            return mix(c3, c4, (t - 0.75) * 4.0);
        }

        vec3 plasma(float t)
        {
            vec3 c0 = vec3(0.05, 0.03, 0.53);
            vec3 c1 = vec3(0.49, 0.01, 0.66);
            vec3 c2 = vec3(0.80, 0.28, 0.47);
            vec3 c3 = vec3(0.97, 0.58, 0.25);
            vec3 c4 = vec3(0.94, 0.98, 0.13);

            if (t < 0.25)
                return mix(c0, c1, t * 4.0);

            if (t < 0.50)
                return mix(c1, c2, (t - 0.25) * 4.0);

            if (t < 0.75)
                return mix(c2, c3, (t - 0.50) * 4.0);

            return mix(c3, c4, (t - 0.75) * 4.0);
        }

        vec3 viridis(float t)
        {
            vec3 c0 = vec3(0.27, 0.00, 0.33);
            vec3 c1 = vec3(0.23, 0.32, 0.55);
            vec3 c2 = vec3(0.13, 0.57, 0.55);
            vec3 c3 = vec3(0.37, 0.79, 0.38);
            vec3 c4 = vec3(0.99, 0.91, 0.14);

            if (t < 0.25)
                return mix(c0, c1, t * 4.0);

            if (t < 0.50)
                return mix(c1, c2, (t - 0.25) * 4.0);

            if (t < 0.75)
                return mix(c2, c3, (t - 0.50) * 4.0);

            return mix(c3, c4, (t - 0.75) * 4.0);
        }

        vec3 ocean(float t)
        {
            vec3 c0 = vec3(0.02, 0.05, 0.20);
            vec3 c1 = vec3(0.05, 0.20, 0.65);
            vec3 c2 = vec3(0.05, 0.65, 0.90);
            vec3 c3 = vec3(0.35, 0.95, 0.95);
            vec3 c4 = vec3(0.95, 1.00, 1.00);

            if (t < 0.25)
                return mix(c0, c1, t * 4.0);

            if (t < 0.50)
                return mix(c1, c2, (t - 0.25) * 4.0);

            if (t < 0.75)
                return mix(c2, c3, (t - 0.50) * 4.0);

            return mix(c3, c4, (t - 0.75) * 4.0);
        }

        vec3 densityColor(float t)
        {
            t = clamp(t, 0.0, 1.0);

            if (uPalette == 1)
                return plasma(t);

            if (uPalette == 2)
                return viridis(t);

            if (uPalette == 3)
                return ocean(t);

            return thermal(t);
        }

        // ====================================================
        // DENSITY NORMALIZATION
        // ====================================================

        float normalizedDensity()
        {
            float maximum = max(
                uMaximumDensity,
                1e-30
            );

            float value = clamp(
                vDensity / maximum,
                0.0,
                1.0
            );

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

        // ====================================================
        // QUANTUM SKIN
        // ====================================================

        vec4 quantum(float radius)
        {
            float edge = max(
                fwidth(radius),
                0.015
            );

            float coverage =
                1.0 - smoothstep(
                    1.0 - edge,
                    1.0,
                    radius
                );

            float profile = pow(
                max(1.0 - radius * radius, 0.0),
                max(uContrast, 0.01)
            );

            vec3 color =
                uColor * uBrightness *
                (0.80 + 0.20 * profile);

            return vec4(
                color,
                coverage * uOpacity
            );
        }

        // ====================================================
        // NEBULA SKIN
        //
        // Pass 0: luminous halo.
        // Pass 1: concentrated particle core.
        // ====================================================

        vec4 nebula(float radius)
        {
            float r2 = radius * radius;

            float edge =
                1.0 - smoothstep(
                    0.80,
                    1.0,
                    radius
                );

            if (uRenderPass == 0)
            {
                float halo = exp(
                    -4.5 * r2 *
                    max(uContrast, 0.01)
                );

                return vec4(
                    uColor * uBrightness,
                    halo *
                    edge *
                    uGlow *
                    uOpacity
                );
            }

            float core = exp(
                -6.0 * r2 *
                max(uContrast, 0.01)
            );

            vec3 color = mix(
                uColor,
                vec3(1.0),
                core * 0.35
            );

            return vec4(
                color * uBrightness,
                core * edge * uOpacity
            );
        }

        // ====================================================
        // ENERGY SKIN
        //
        // Color encodes local electronic density.
        // It does not encode electron energy.
        // ====================================================

        vec4 energy(float radius)
        {
            float edge = max(
                fwidth(radius),
                0.015
            );

            float coverage =
                1.0 - smoothstep(
                    1.0 - edge,
                    1.0,
                    radius
                );

            float density =
                normalizedDensity();

            vec3 color =
                densityColor(density);

            return vec4(
                color * uBrightness,
                coverage * uOpacity
            );
        }

        // ====================================================
        // FRAGMENT OUTPUT
        // ====================================================

        void main()
        {
            vec2 position =
                gl_PointCoord * 2.0 - 1.0;

            float radius =
                length(position);

            vec4 result;

            if (uSkin == NEBULA)
                result = nebula(radius);

            else if (uSkin == ENERGY)
                result = energy(radius);

            else
                result = quantum(radius);

            if (
                radius > 1.0 ||
                result.a <= 0.001
            )
            {
                discard;
            }

            fragmentColor = vec4(
                clamp(result.rgb, 0.0, 1.0),
                clamp(result.a, 0.0, 1.0)
            );
        }
    )GLSL";

    // ========================================================
    // NUMERICAL UTILITIES
    // ========================================================

    float sanitize(
        float value,
        float minimum,
        float maximum,
        float fallback
    ) noexcept
    {
        if (!std::isfinite(value))
            value = fallback;

        return std::clamp(
            value,
            minimum,
            maximum
        );
    }

    bool isFinite(
        const glm::vec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    bool isFinite(
        const glm::mat4& value
    ) noexcept
    {
        for (int column = 0; column < 4; ++column)
        {
            for (int row = 0; row < 4; ++row)
            {
                if (!std::isfinite(value[column][row]))
                    return false;
            }
        }

        return true;
    }

    // ========================================================
    // DENSITY VERTEX
    // ========================================================

    struct DensityVertex
    {
        glm::vec3 position{0.0f};

        float density = 0.0f;
    };

    // ========================================================
    // OPENGL STATE
    // ========================================================

    class CloudRenderState
    {
    public:

        CloudRenderState()
        {
            depthTest =
                glIsEnabled(GL_DEPTH_TEST);

            blend =
                glIsEnabled(GL_BLEND);

            pointSize =
                glIsEnabled(GL_PROGRAM_POINT_SIZE);

            glGetBooleanv(
                GL_DEPTH_WRITEMASK,
                &depthMask
            );

            glGetIntegerv(
                GL_DEPTH_FUNC,
                &depthFunction
            );

            glGetIntegerv(
                GL_CURRENT_PROGRAM,
                &program
            );

            glGetIntegerv(
                GL_VERTEX_ARRAY_BINDING,
                &vertexArray
            );

            glGetIntegerv(
                GL_BLEND_SRC_RGB,
                &sourceRGB
            );

            glGetIntegerv(
                GL_BLEND_DST_RGB,
                &destinationRGB
            );

            glGetIntegerv(
                GL_BLEND_SRC_ALPHA,
                &sourceAlpha
            );

            glGetIntegerv(
                GL_BLEND_DST_ALPHA,
                &destinationAlpha
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_RGB,
                &equationRGB
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_ALPHA,
                &equationAlpha
            );

            glEnable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glEnable(GL_PROGRAM_POINT_SIZE);

            glDepthMask(GL_FALSE);

            glDepthFunc(GL_LEQUAL);

            glBlendEquationSeparate(
                GL_FUNC_ADD,
                GL_FUNC_ADD
            );
        }

        ~CloudRenderState()
        {
            restore(
                GL_DEPTH_TEST,
                depthTest
            );

            restore(
                GL_BLEND,
                blend
            );

            restore(
                GL_PROGRAM_POINT_SIZE,
                pointSize
            );

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(
                    depthFunction
                )
            );

            glBlendFuncSeparate(
                static_cast<GLenum>(sourceRGB),
                static_cast<GLenum>(destinationRGB),
                static_cast<GLenum>(sourceAlpha),
                static_cast<GLenum>(destinationAlpha)
            );

            glBlendEquationSeparate(
                static_cast<GLenum>(equationRGB),
                static_cast<GLenum>(equationAlpha)
            );

            glBindVertexArray(
                static_cast<GLuint>(
                    vertexArray
                )
            );

            glUseProgram(
                static_cast<GLuint>(
                    program
                )
            );
        }

        void alpha() const noexcept
        {
            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

        void additive() const noexcept
        {
            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

        CloudRenderState(
            const CloudRenderState&
        ) = delete;

        CloudRenderState& operator=(
            const CloudRenderState&
        ) = delete;

    private:

        GLboolean depthTest = GL_FALSE;
        GLboolean blend = GL_FALSE;
        GLboolean pointSize = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;
        GLint vertexArray = 0;

        GLint sourceRGB = GL_ONE;
        GLint destinationRGB = GL_ZERO;

        GLint sourceAlpha = GL_ONE;
        GLint destinationAlpha = GL_ZERO;

        GLint equationRGB = GL_FUNC_ADD;
        GLint equationAlpha = GL_FUNC_ADD;

        static void restore(
            GLenum capability,
            GLboolean enabled
        ) noexcept
        {
            if (enabled)
                glEnable(capability);

            else
                glDisable(capability);
        }
    };
}

// ============================================================
// INITIALIZATION
// ============================================================

AtomicProbabilityCloudRenderer3::
~AtomicProbabilityCloudRenderer3()
{
    clear();
}

bool AtomicProbabilityCloudRenderer3::initialize()
{
    clear();

    if (
        !shader.initialize(
            VERTEX_SHADER,
            FRAGMENT_SHADER
        )
    )
    {
        return false;
    }

    if (!locateUniforms())
    {
        clear();

        return false;
    }

    GLfloat range[2]{
        1.0f,
        64.0f
    };

    constexpr GLenum ALIASED_POINT_SIZE_RANGE = 0x846D;

    glGetFloatv(
        ALIASED_POINT_SIZE_RANGE,
        range
    );

    maximumPointSize = std::max(
        range[1],
        1.0f
    );

    return true;
}

void AtomicProbabilityCloudRenderer3::clear()
    noexcept
{
    clearDensity();

    shader.clear();

    uniforms = UniformLocations{};

    maximumPointSize = 64.0f;
}

bool AtomicProbabilityCloudRenderer3::isValid()
    const noexcept
{
    return shader.isValid();
}

// ============================================================
// UNIFORM LOCATIONS
// ============================================================

bool AtomicProbabilityCloudRenderer3::locateUniforms()
{
    uniforms.viewProjection =
        shader.getUniformLocation("uViewProjection");

    uniforms.model =
        shader.getUniformLocation("uModel");

    uniforms.skin =
        shader.getUniformLocation("uSkin");

    uniforms.color =
        shader.getUniformLocation("uColor");

    uniforms.opacity =
        shader.getUniformLocation("uOpacity");

    uniforms.pointSize =
        shader.getUniformLocation("uPointSize");

    uniforms.brightness =
        shader.getUniformLocation("uBrightness");

    uniforms.contrast =
        shader.getUniformLocation("uContrast");

    uniforms.glow =
        shader.getUniformLocation("uGlow");

    uniforms.haloSize =
        shader.getUniformLocation("uHaloSize");

    uniforms.renderPass =
        shader.getUniformLocation("uRenderPass");

    uniforms.palette =
        shader.getUniformLocation("uPalette");

    uniforms.logarithmic =
        shader.getUniformLocation("uLogarithmic");

    uniforms.maximumDensity =
        shader.getUniformLocation("uMaximumDensity");

    uniforms.maximumPointSize =
        shader.getUniformLocation("uMaximumPointSize");

    return
        uniforms.viewProjection >= 0 &&
        uniforms.model >= 0 &&
        uniforms.skin >= 0 &&
        uniforms.color >= 0 &&
        uniforms.opacity >= 0 &&
        uniforms.pointSize >= 0 &&
        uniforms.brightness >= 0 &&
        uniforms.contrast >= 0 &&
        uniforms.glow >= 0 &&
        uniforms.haloSize >= 0 &&
        uniforms.renderPass >= 0 &&
        uniforms.palette >= 0 &&
        uniforms.logarithmic >= 0 &&
        uniforms.maximumDensity >= 0 &&
        uniforms.maximumPointSize >= 0;
}

// ============================================================
// DENSITY RESOURCE MANAGEMENT
// ============================================================

void AtomicProbabilityCloudRenderer3::releaseDensity(
    PreparedSpeciesDensity& density
) noexcept
{
    for (auto& geometry : density.orbitals)
    {
        if (geometry.vbo != 0)
        {
            glDeleteBuffers(
                1,
                &geometry.vbo
            );
        }

        if (geometry.vao != 0)
        {
            glDeleteVertexArrays(
                1,
                &geometry.vao
            );
        }

        geometry.vbo = 0;
        geometry.vao = 0;
        geometry.pointCount = 0;
    }

    density.orbitals.clear();

    density.maximumDensity = 0.0f;
}

void AtomicProbabilityCloudRenderer3::clearDensity()
    noexcept
{
    for (auto& entry : densityResources)
    {
        releaseDensity(
            entry.second
        );
    }

    densityResources.clear();
}

bool AtomicProbabilityCloudRenderer3::supportsEnergy(
    int speciesID
) const noexcept
{
    const auto iterator =
        densityResources.find(speciesID);

    return
        iterator != densityResources.end() &&
        iterator->second.maximumDensity > 0.0f &&
        !iterator->second.orbitals.empty();
}

// ============================================================
// PREPARE ENERGY DENSITY
//
// Receives previously evaluated electronic density values.
// This function does not invent density from radial distance
// or modify the original sample positions.
// ============================================================

bool AtomicProbabilityCloudRenderer3::prepareDensity(
    const AtomicSpecies& species,
    const std::vector<Orbital>& orbitals,
    const SpeciesDensity& density
)
{
    if (!isValid())
        return false;

    if (
        !std::isfinite(density.maximumDensity) ||
        density.maximumDensity <= 0.0f
    )
    {
        return false;
    }

    PreparedSpeciesDensity prepared;

    prepared.maximumDensity =
        density.maximumDensity;

    prepared.orbitals.reserve(
        orbitals.size()
    );

    // Preserve the previous OpenGL bindings.

    GLint previousVAO = 0;
    GLint previousVBO = 0;

    glGetIntegerv(
        GL_VERTEX_ARRAY_BINDING,
        &previousVAO
    );

    glGetIntegerv(
        GL_ARRAY_BUFFER_BINDING,
        &previousVBO
    );

    const auto restoreBindings = [&]()
    {
        glBindVertexArray(
            static_cast<GLuint>(
                previousVAO
            )
        );

        glBindBuffer(
            GL_ARRAY_BUFFER,
            static_cast<GLuint>(
                previousVBO
            )
        );
    };

    const auto fail = [&]()
    {
        releaseDensity(prepared);

        restoreBindings();

        return false;
    };

    try
    {
        for (const Orbital& orbital : orbitals)
        {
            if (
                orbital.electrons <= 0 ||
                orbital.cloud == nullptr
            )
            {
                continue;
            }

            const std::size_t count =
                orbital.cloudPointCount();

            if (count == 0)
                continue;

            if (
                count >
                static_cast<std::size_t>(
                    std::numeric_limits<GLsizei>::max()
                )
            )
            {
                return fail();
            }

            const AtomicCloudOrbitalIdentity identity{
                orbital.n,
                orbital.l,
                orbital.index
            };

            const auto iterator = std::find_if(
                density.orbitals.begin(),
                density.orbitals.end(),
                [&](const DensitySamples& samples)
                {
                    return samples.identity == identity;
                }
            );

            if (iterator == density.orbitals.end())
                return fail();

            if (
                iterator->values.size() < count ||
                orbital.cloud->vertices.size() < count
            )
            {
                return fail();
            }

            std::vector<DensityVertex> vertices;

            vertices.reserve(count);

            for (std::size_t i = 0; i < count; ++i)
            {
                const glm::vec3 position =
                    OrbitalGeometry::toVector(
                        orbital.cloud->vertices[i]
                    );

                const float value =
                    iterator->values[i];

                if (
                    !isFinite(position) ||
                    !std::isfinite(value) ||
                    value < 0.0f ||
                    value > density.maximumDensity
                )
                {
                    return fail();
                }

                vertices.push_back({
                    position,
                    value
                });
            }

            prepared.orbitals.emplace_back();

            DensityGeometry& geometry =
                prepared.orbitals.back();

            geometry.identity = identity;

            geometry.pointCount = count;

            glGenVertexArrays(
                1,
                &geometry.vao
            );

            glGenBuffers(
                1,
                &geometry.vbo
            );

            if (
                geometry.vao == 0 ||
                geometry.vbo == 0
            )
            {
                return fail();
            }

            glBindVertexArray(
                geometry.vao
            );

            glBindBuffer(
                GL_ARRAY_BUFFER,
                geometry.vbo
            );

            glBufferData(
                GL_ARRAY_BUFFER,
                static_cast<GLsizeiptr>(
                    vertices.size() *
                    sizeof(DensityVertex)
                ),
                vertices.data(),
                GL_STATIC_DRAW
            );

            // Original sample position.

            glEnableVertexAttribArray(0);

            glVertexAttribPointer(
                0,
                3,
                GL_FLOAT,
                GL_FALSE,
                sizeof(DensityVertex),
                reinterpret_cast<const void*>(
                    offsetof(
                        DensityVertex,
                        position
                    )
                )
            );

            // Electronic density.

            glEnableVertexAttribArray(3);

            glVertexAttribPointer(
                3,
                1,
                GL_FLOAT,
                GL_FALSE,
                sizeof(DensityVertex),
                reinterpret_cast<const void*>(
                    offsetof(
                        DensityVertex,
                        density
                    )
                )
            );
        }

        if (prepared.orbitals.empty())
            return fail();

        auto result =
            densityResources.try_emplace(
                species.species_id
            );

        PreparedSpeciesDensity& destination =
            result.first->second;

        releaseDensity(destination);

        destination = std::move(prepared);

        restoreBindings();

        return true;
    }
    catch (...)
    {
        return fail();
    }
}

// ============================================================
// FIND PREPARED DENSITY GEOMETRY
// ============================================================

const AtomicProbabilityCloudRenderer3::DensityGeometry*
AtomicProbabilityCloudRenderer3::findDensityGeometry(
    int speciesID,
    const Orbital& orbital
) const noexcept
{
    const auto speciesIterator =
        densityResources.find(speciesID);

    if (speciesIterator == densityResources.end())
        return nullptr;

    const AtomicCloudOrbitalIdentity identity{
        orbital.n,
        orbital.l,
        orbital.index
    };

    const auto& geometries =
        speciesIterator->second.orbitals;

    const auto iterator = std::find_if(
        geometries.begin(),
        geometries.end(),
        [&](const DensityGeometry& geometry)
        {
            return geometry.identity == identity;
        }
    );

    if (iterator == geometries.end())
        return nullptr;

    return &(*iterator);
}

// ============================================================
// ORBITAL VISIBILITY
// ============================================================

bool AtomicProbabilityCloudRenderer3::isVisible(
    const Orbital& orbital,
    const AtomicProbabilityCloudSettings& settings
) noexcept
{
    if (
        orbital.cloud == nullptr ||
        orbital.cloudPointCount() == 0
    )
    {
        return false;
    }

    if (
        !std::isfinite(orbital.scale) ||
        orbital.scale <= 0.0f
    )
    {
        return false;
    }

    return settings.visibility.accepts(
        orbital.n,
        orbital.l,
        orbital.index,
        orbital.electrons
    );
}

// ============================================================
// POINT COUNT
// ============================================================

std::size_t AtomicProbabilityCloudRenderer3::getPointCount(
    const Orbital& orbital,
    const AtomicProbabilityCloudSettings& settings
) noexcept
{
    if (!isVisible(orbital, settings))
        return 0;

    const float fraction = sanitize(
        settings.sampleFraction,
        0.0f,
        1.0f,
        1.0f
    );

    const std::size_t available =
        orbital.cloudPointCount();

    const std::size_t count =
        static_cast<std::size_t>(
            static_cast<double>(available) *
            static_cast<double>(fraction)
        );

    return std::min(
        count,
        available
    );
}

std::size_t AtomicProbabilityCloudRenderer3::getPointCount(
    const std::vector<Orbital>& orbitals,
    const AtomicProbabilityCloudSettings& settings
) noexcept
{
    std::size_t count = 0;

    for (const Orbital& orbital : orbitals)
    {
        count += getPointCount(
            orbital,
            settings
        );
    }

    return count;
}

// ============================================================
// COLOR RESOLUTION
// ============================================================

glm::vec3 AtomicProbabilityCloudRenderer3::getColor(
    const AtomicSpecies& species,
    const Orbital& orbital,
    const AtomicProbabilityCloudSettings& settings
) noexcept
{
    switch (settings.colorMode)
    {
        case AtomicProbabilityCloudColorMode::Orbital:
        {
            // Stable graphical identity for each orbital.

            const int identity =
                orbital.n * 1000 +
                orbital.l * 100 +
                orbital.index + 1;

            return AtomicColorPalette::procedural(
                identity
            );
        }

        case AtomicProbabilityCloudColorMode::Shell:
        {
            if (
                orbital.n >= 1 &&
                orbital.n <= 7
            )
            {
                return AtomicColorPalette::sanitize(
                    settings.colors.shellColors[
                        orbital.n - 1
                    ]
                );
            }

            break;
        }

        case AtomicProbabilityCloudColorMode::Subshell:
        {
            if (
                orbital.l >= 0 &&
                orbital.l < 7
            )
            {
                return AtomicColorPalette::sanitize(
                    settings.colors.subshellColors[
                        orbital.l
                    ]
                );
            }

            break;
        }

        case AtomicProbabilityCloudColorMode::CPK:
        {
            return AtomicColorPalette::cpk(
                species.protons
            );
        }

        case AtomicProbabilityCloudColorMode::Custom:
        {
            return AtomicColorPalette::sanitize(
                settings.color
            );
        }
    }

    return glm::vec3(
        0.45f,
        0.70f,
        1.0f
    );
}

// ============================================================
// CONFIGURE ACTIVE SKIN
// ============================================================

void AtomicProbabilityCloudRenderer3::configureSkin(
    const AtomicProbabilityCloudSettings& settings
) const noexcept
{
    float pointSize = 2.0f;

    float opacity = 0.25f;

    float brightness = 1.0f;

    float contrast = 1.0f;

    float glow = 0.0f;

    float haloSize = 1.0f;

    bool logarithmic = false;

    int palette = 0;

    switch (settings.skin)
    {
        case AtomicProbabilityCloudSkin::Quantum:
        {
            pointSize =
                settings.quantum.pointSize;

            opacity =
                settings.quantum.opacity;

            brightness =
                settings.quantum.brightness;

            contrast =
                settings.quantum.contrast;

            break;
        }

        case AtomicProbabilityCloudSkin::Nebula:
        {
            pointSize =
                settings.nebula.pointSize;

            opacity =
                settings.nebula.opacity;

            brightness =
                settings.nebula.brightness;

            contrast =
                settings.nebula.contrast;

            glow =
                settings.nebula.glow;

            haloSize =
                settings.nebula.haloSize;

            break;
        }

        case AtomicProbabilityCloudSkin::Energy:
        {
            pointSize =
                settings.energy.pointSize;

            opacity =
                settings.energy.opacity;

            brightness =
                settings.energy.brightness;

            contrast =
                settings.energy.contrast;

            logarithmic =
                settings.energy.logarithmic;

            palette = static_cast<int>(
                settings.energy.palette
            );

            break;
        }
    }

    shader.setInt(
        uniforms.skin,
        std::clamp(
            static_cast<int>(settings.skin),
            0,
            2
        )
    );

    shader.setFloat(
        uniforms.pointSize,
        sanitize(
            pointSize,
            1.0f,
            8.0f,
            2.0f
        )
    );

    shader.setFloat(
        uniforms.opacity,
        sanitize(
            opacity,
            0.0f,
            1.0f,
            0.25f
        )
    );

    shader.setFloat(
        uniforms.brightness,
        sanitize(
            brightness,
            0.0f,
            3.0f,
            1.0f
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

    shader.setFloat(
        uniforms.glow,
        sanitize(
            glow,
            0.0f,
            1.0f,
            0.0f
        )
    );

    shader.setFloat(
        uniforms.haloSize,
        sanitize(
            haloSize,
            1.0f,
            6.0f,
            1.0f
        )
    );

    shader.setInt(
        uniforms.palette,
        std::clamp(
            palette,
            0,
            3
        )
    );

    shader.setBool(
        uniforms.logarithmic,
        logarithmic
    );

    shader.setFloat(
        uniforms.maximumPointSize,
        maximumPointSize
    );
}

// ============================================================
// CLOUD RENDER PASS
// ============================================================

void AtomicProbabilityCloudRenderer3::renderPass(
    const AtomicSpecies& species,
    const std::vector<Orbital>& orbitals,
    const glm::vec3& center,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicProbabilityCloudSettings& settings,
    int pass
) const
{
    shader.setInt(
        uniforms.renderPass,
        pass
    );

    const bool energyMode =
        settings.skin ==
        AtomicProbabilityCloudSkin::Energy;

    for (const Orbital& orbital : orbitals)
    {
        if (!isVisible(orbital, settings))
            continue;

        const std::size_t count =
            getPointCount(
                orbital,
                settings
            );

        if (count == 0)
            continue;

        const glm::mat4 model =
            orbital.modelMatrix(center);

        if (!isFinite(model))
            continue;

        shader.setMat4(
            uniforms.model,
            model
        );

        shader.setVec3(
            uniforms.color,
            getColor(
                species,
                orbital,
                settings
            )
        );

        // ====================================================
        // ENERGY
        //
        // Uses prepared positions and electronic density.
        // ====================================================

        if (energyMode)
        {
            const DensityGeometry* geometry =
                findDensityGeometry(
                    species.species_id,
                    orbital
                );

            if (
                geometry == nullptr ||
                geometry->vao == 0
            )
            {
                continue;
            }

            const std::size_t drawCount =
                std::min(
                    count,
                    geometry->pointCount
                );

            if (drawCount == 0)
                continue;

            glBindVertexArray(
                geometry->vao
            );

            glDrawArrays(
                GL_POINTS,
                0,
                static_cast<GLsizei>(
                    drawCount
                )
            );

            continue;
        }

        // ====================================================
        // QUANTUM AND NEBULA
        //
        // Reuse the original uploaded cloud mesh.
        // ====================================================

        const auto iterator =
            resources.find(
                orbital.cloud->geometry_id
            );

        if (iterator == resources.end())
            continue;

        const AtomicMesh& mesh =
            iterator->second;

        if (
            !mesh.isValid() ||
            !mesh.isPointCloud()
        )
        {
            continue;
        }

        const std::size_t drawCount =
            std::min(
                count,
                mesh.getDrawCount()
            );

        mesh.drawPoints(
            drawCount
        );
    }
}

// ============================================================
// MAIN RENDER FUNCTION
// ============================================================

void AtomicProbabilityCloudRenderer3::render(
    const AtomicSpecies& species,
    const std::vector<Orbital>& orbitals,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicProbabilityCloudSettings& settings
) const
{
    if (
        !isValid() ||
        !isFinite(center) ||
        !isFinite(viewProjection)
    )
    {
        return;
    }

    if (
        getPointCount(
            orbitals,
            settings
        ) == 0
    )
    {
        return;
    }

    // Energy cannot be rendered without valid density data.

    if (
        settings.skin ==
            AtomicProbabilityCloudSkin::Energy &&
        !supportsEnergy(species.species_id)
    )
    {
        return;
    }

    CloudRenderState state;

    shader.bind();

    shader.setMat4(
        uniforms.viewProjection,
        viewProjection
    );

    configureSkin(settings);

    // ========================================================
    // QUANTUM SKIN
    // ========================================================

    if (
        settings.skin ==
        AtomicProbabilityCloudSkin::Quantum
    )
    {
        state.alpha();

        shader.setFloat(
            uniforms.maximumDensity,
            1.0f
        );

        renderPass(
            species,
            orbitals,
            center,
            resources,
            settings,
            1
        );

        return;
    }

    // ========================================================
    // NEBULA SKIN
    //
    // First pass: additive luminous halos.
    // Second pass: concentrated luminous cores.
    // ========================================================

    if (
        settings.skin ==
        AtomicProbabilityCloudSkin::Nebula
    )
    {
        state.additive();

        shader.setFloat(
            uniforms.maximumDensity,
            1.0f
        );

        if (settings.nebula.glow > 0.0f)
        {
            renderPass(
                species,
                orbitals,
                center,
                resources,
                settings,
                0
            );
        }

        renderPass(
            species,
            orbitals,
            center,
            resources,
            settings,
            1
        );

        return;
    }

    // ========================================================
    // ENERGY SKIN
    // ========================================================

    if (
        settings.skin ==
        AtomicProbabilityCloudSkin::Energy
    )
    {
        const auto iterator =
            densityResources.find(
                species.species_id
            );

        if (iterator == densityResources.end())
            return;

        state.alpha();

        shader.setFloat(
            uniforms.maximumDensity,
            iterator->second.maximumDensity
        );

        renderPass(
            species,
            orbitals,
            center,
            resources,
            settings,
            1
        );
    }
}