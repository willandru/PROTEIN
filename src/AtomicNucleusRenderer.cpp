#include "AtomicNucleusRenderer.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    // ========================================================
    // VERTEX SHADER
    // ========================================================

    constexpr const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;

        out vec3 vWorldPosition;
        out vec3 vNormal;

        void main()
        {
            vec4 world =
                uModel * vec4(aPosition, 1.0);

            vWorldPosition = world.xyz;

            // All nuclear spheres use uniform positive scaling.
            vNormal = aNormal;

            gl_Position =
                uViewProjection * world;
        }
    )GLSL";

    // ========================================================
    // FRAGMENT SHADER
    // ========================================================

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec3 vWorldPosition;
        in vec3 vNormal;

        uniform vec4 uViewOrigin;

        uniform vec3 uColor;
        uniform float uOpacity;

        uniform int uStyle;

        uniform bool uLighting;
        uniform float uShininess;

        uniform float uBrightness;
        uniform float uGlow;

        out vec4 fragmentColor;

        const int NUCLEON = 0;
        const int COMPACT = 1;
        const int LUMINOUS = 2;
        const int HALO = 3;

        vec3 safeNormalize(vec3 value)
        {
            float magnitude = length(value);

            if (magnitude < 1e-10)
                return vec3(0.0, 0.0, 1.0);

            return value / magnitude;
        }

        // ====================================================
        // SURFACE LIGHTING
        // ====================================================

        vec3 surfaceLighting(
            vec3 normal,
            vec3 view,
            vec3 color,
            float shininess
        )
        {
            if (!uLighting)
                return color;

            vec3 light = normalize(
                vec3(0.45, 0.65, 1.0)
            );

            float diffuse = max(
                dot(normal, light),
                0.0
            );

            vec3 halfway =
                safeNormalize(light + view);

            float specular = 0.0;

            if (diffuse > 0.0)
            {
                specular = pow(
                    max(
                        dot(normal, halfway),
                        0.0
                    ),
                    shininess
                );
            }

            vec3 body =
                color * (0.35 + 0.65 * diffuse);

            vec3 reflection =
                vec3(0.28 * specular);

            return body + reflection;
        }

        // ====================================================
        // NUCLEON SKIN
        // ====================================================

        vec4 renderNucleon(
            vec3 normal,
            vec3 view
        )
        {
            vec3 color = surfaceLighting(
                normal,
                view,
                uColor,
                32.0
            );

            return vec4(
                color,
                uOpacity
            );
        }

        // ====================================================
        // COMPACT SKIN
        // ====================================================

        vec4 renderCompact(
            vec3 normal,
            vec3 view
        )
        {
            vec3 color = surfaceLighting(
                normal,
                view,
                uColor,
                uShininess
            );

            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float rim = pow(
                1.0 - facing,
                3.0
            );

            if (uLighting)
            {
                color +=
                    uColor * rim * 0.20;
            }

            return vec4(
                color,
                uOpacity
            );
        }

        // ====================================================
        // LUMINOUS CORE
        // ====================================================

        vec4 renderLuminous(
            vec3 normal,
            vec3 view
        )
        {
            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float core = pow(
                facing,
                1.5
            );

            vec3 color = mix(
                uColor,
                vec3(1.0),
                core * 0.70
            );

            color *= uBrightness;

            return vec4(
                color,
                uOpacity
            );
        }

        // ====================================================
        // LUMINOUS HALO
        // ====================================================

        vec4 renderHalo(
            vec3 normal,
            vec3 view
        )
        {
            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float radialSquared =
                1.0 - facing * facing;

            float profile = exp(
                -4.5 * radialSquared
            );

            float edge = smoothstep(
                0.0,
                0.25,
                facing
            );

            float alpha =
                profile *
                edge *
                uGlow *
                uOpacity;

            return vec4(
                uColor * uBrightness,
                alpha
            );
        }

        // ====================================================
        // MAIN
        // ====================================================

        void main()
        {
            if (!gl_FrontFacing)
                discard;

            vec3 normal =
                safeNormalize(vNormal);

            vec3 view = safeNormalize(
                uViewOrigin.xyz -
                vWorldPosition * uViewOrigin.w
            );

            vec4 result;

            if (uStyle == COMPACT)
            {
                result = renderCompact(
                    normal,
                    view
                );
            }
            else if (uStyle == LUMINOUS)
            {
                result = renderLuminous(
                    normal,
                    view
                );
            }
            else if (uStyle == HALO)
            {
                result = renderHalo(
                    normal,
                    view
                );
            }
            else
            {
                result = renderNucleon(
                    normal,
                    view
                );
            }

            if (result.a <= 0.001)
                discard;

            fragmentColor = clamp(
                result,
                0.0,
                1.0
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

    bool finiteVector(
        const glm::vec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    bool finiteVector(
        const glm::vec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    bool finiteMatrix(
        const glm::mat4& matrix
    ) noexcept
    {
        for (int column = 0; column < 4; ++column)
        {
            if (!finiteVector(matrix[column]))
                return false;
        }

        return true;
    }

    glm::vec3 sanitizeColor(
        const glm::vec3& color
    ) noexcept
    {
        if (!finiteVector(color))
        {
            return glm::vec3(
                0.35f,
                0.60f,
                0.95f
            );
        }

        return glm::clamp(
            color,
            glm::vec3(0.0f),
            glm::vec3(1.0f)
        );
    }

    float positiveFloat(
        double value
    ) noexcept
    {
        if (
            !std::isfinite(value) ||
            value <= 0.0 ||
            value >
                std::numeric_limits<float>::max()
        )
        {
            return 0.0f;
        }

        return static_cast<float>(value);
    }

    float getNucleonRadius(
        float nuclearRadius,
        std::size_t count,
        float scale
    ) noexcept
    {
        if (
            nuclearRadius <= 0.0f ||
            count == 0
        )
        {
            return 0.0f;
        }

        scale = sanitize(
            scale,
            0.1f,
            3.0f,
            1.0f
        );

        return positiveFloat(
            static_cast<double>(nuclearRadius) *
            scale /
            std::cbrt(static_cast<double>(count))
        );
    }

    bool particleVisible(
        AtomicParticleType type,
        const AtomicNucleonsSettings& settings
    ) noexcept
    {
        switch (type)
        {
            case AtomicParticleType::Proton:
                return settings.showProtons;

            case AtomicParticleType::Neutron:
                return settings.showNeutrons;
        }

        return false;
    }

    // ========================================================
    // OPENGL STATE MANAGEMENT
    // ========================================================

    class NucleusRenderState
    {
    public:

        NucleusRenderState() noexcept
        {
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            blending = glIsEnabled(GL_BLEND);
            culling = glIsEnabled(GL_CULL_FACE);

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
                &vao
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

            glGetIntegerv(
                GL_POLYGON_MODE,
                polygonMode
            );

            glGetIntegerv(
                GL_FRONT_FACE,
                &frontFace
            );

            glEnable(GL_DEPTH_TEST);

            glDisable(GL_CULL_FACE);

            glDepthFunc(GL_LEQUAL);

            glFrontFace(GL_CCW);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );

            glBlendEquationSeparate(
                GL_FUNC_ADD,
                GL_FUNC_ADD
            );
        }

        ~NucleusRenderState()
        {
            restore(
                GL_DEPTH_TEST,
                depthTest
            );

            restore(
                GL_BLEND,
                blending
            );

            restore(
                GL_CULL_FACE,
                culling
            );

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(
                    depthFunction
                )
            );

            glFrontFace(
                static_cast<GLenum>(
                    frontFace
                )
            );

            glPolygonMode(
                GL_FRONT_AND_BACK,
                static_cast<GLenum>(
                    polygonMode[0]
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
                static_cast<GLuint>(vao)
            );

            glUseProgram(
                static_cast<GLuint>(program)
            );
        }

        void opaque() const noexcept
        {
            glDisable(GL_BLEND);

            glDepthMask(GL_TRUE);
        }

        void transparent() const noexcept
        {
            glEnable(GL_BLEND);

            glDepthMask(GL_FALSE);

            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

        void additive() const noexcept
        {
            glEnable(GL_BLEND);

            glDepthMask(GL_FALSE);

            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

        NucleusRenderState(
            const NucleusRenderState&
        ) = delete;

        NucleusRenderState& operator=(
            const NucleusRenderState&
        ) = delete;

    private:

        GLboolean depthTest = GL_FALSE;
        GLboolean blending = GL_FALSE;
        GLboolean culling = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;
        GLint vao = 0;

        GLint sourceRGB = GL_ONE;
        GLint destinationRGB = GL_ZERO;

        GLint sourceAlpha = GL_ONE;
        GLint destinationAlpha = GL_ZERO;

        GLint equationRGB = GL_FUNC_ADD;
        GLint equationAlpha = GL_FUNC_ADD;

        GLint frontFace = GL_CCW;

        GLint polygonMode[2]{
            GL_FILL,
            GL_FILL
        };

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

bool AtomicNucleusRenderer::initialize()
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

    return true;
}

void AtomicNucleusRenderer::clear()
    noexcept
{
    shader.clear();

    uniforms = UniformLocations{};
}

bool AtomicNucleusRenderer::isValid()
    const noexcept
{
    return shader.isValid();
}

// ============================================================
// UNIFORM LOCATIONS
// ============================================================

bool AtomicNucleusRenderer::locateUniforms()
{
    uniforms.viewProjection =
        shader.getUniformLocation(
            "uViewProjection"
        );

    uniforms.viewOrigin =
        shader.getUniformLocation(
            "uViewOrigin"
        );

    uniforms.model =
        shader.getUniformLocation(
            "uModel"
        );

    uniforms.color =
        shader.getUniformLocation(
            "uColor"
        );

    uniforms.opacity =
        shader.getUniformLocation(
            "uOpacity"
        );

    uniforms.style =
        shader.getUniformLocation(
            "uStyle"
        );

    uniforms.lighting =
        shader.getUniformLocation(
            "uLighting"
        );

    uniforms.shininess =
        shader.getUniformLocation(
            "uShininess"
        );

    uniforms.brightness =
        shader.getUniformLocation(
            "uBrightness"
        );

    uniforms.glow =
        shader.getUniformLocation(
            "uGlow"
        );

    return
        uniforms.viewProjection >= 0 &&
        uniforms.viewOrigin >= 0 &&
        uniforms.model >= 0 &&
        uniforms.color >= 0 &&
        uniforms.opacity >= 0 &&
        uniforms.style >= 0 &&
        uniforms.lighting >= 0 &&
        uniforms.shininess >= 0 &&
        uniforms.brightness >= 0 &&
        uniforms.glow >= 0;
}

// ============================================================
// NUCLEAR RADIUS
// ============================================================

float AtomicNucleusRenderer::getRadius(
    const AtomicSpecies& species,
    float scale
) noexcept
{
    if (
        !std::isfinite(scale) ||
        scale <= 0.0f ||
        !std::isfinite(species.nuclear_radius) ||
        species.nuclear_radius <= 0.0
    )
    {
        return 0.0f;
    }

    return positiveFloat(
        species.nuclear_radius *
        static_cast<double>(scale)
    );
}

// ============================================================
// GRAPHICAL EXTENT
// ============================================================

float AtomicNucleusRenderer::getExtent(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry,
    const AtomicNucleusSettings& settings
) noexcept
{
    if (
        !settings.visible ||
        sanitize(
            settings.opacity,
            0.0f,
            1.0f,
            1.0f
        ) <= 0.001f
    )
    {
        return 0.0f;
    }

    const float radius =
        getRadius(
            species,
            settings.scale
        );

    if (radius <= 0.0f)
        return 0.0f;

    switch (settings.skin)
    {
        case AtomicNucleusSkin::Compact:
        {
            return radius;
        }

        case AtomicNucleusSkin::Luminous:
        {
            const float glow = sanitize(
                settings.luminous.glow,
                0.0f,
                1.0f,
                0.65f
            );

            const float brightness = sanitize(
                settings.luminous.brightness,
                0.0f,
                3.0f,
                1.0f
            );

            if (brightness <= 0.0f)
                return 0.0f;

            if (glow <= 0.001f)
                return radius;

            const float haloScale = sanitize(
                settings.luminous.haloScale,
                1.0f,
                4.0f,
                1.8f
            );

            return positiveFloat(
                static_cast<double>(radius) *
                haloScale
            );
        }

        case AtomicNucleusSkin::Nucleons:
        {
            const auto* nucleus =
                geometry.getNucleus(species);

            if (!nucleus)
                return 0.0f;

            const auto& positions =
                nucleus->vertices;

            const auto& particles =
                nucleus->parameters.particle_types;

            if (
                positions.empty() ||
                positions.size() != particles.size()
            )
            {
                return 0.0f;
            }

            const float nucleonRadius =
                getNucleonRadius(
                    radius,
                    positions.size(),
                    settings.nucleons.nucleonScale
                );

            if (nucleonRadius <= 0.0f)
                return 0.0f;

            double extent = 0.0;

            for (
                std::size_t i = 0;
                i < positions.size();
                ++i
            )
            {
                if (
                    !particleVisible(
                        particles[i],
                        settings.nucleons
                    )
                )
                {
                    continue;
                }

                const glm::vec3 position =
                    OrbitalGeometry::toVector(
                        positions[i]
                    );

                if (!finiteVector(position))
                    continue;

                const double distance =
                    glm::length(
                        glm::dvec3(position)
                    ) * radius;

                extent = std::max(
                    extent,
                    distance + nucleonRadius
                );
            }

            return positiveFloat(extent);
        }
    }

    return 0.0f;
}

// ============================================================
// OPACITY CLASSIFICATION
// ============================================================

bool AtomicNucleusRenderer::isOpaque(
    const AtomicNucleusSettings& settings
) noexcept
{
    if (!settings.visible)
        return false;

    if (
        settings.skin ==
        AtomicNucleusSkin::Luminous
    )
    {
        return false;
    }

    return sanitize(
        settings.opacity,
        0.0f,
        1.0f,
        1.0f
    ) >= 1.0f;
}

// ============================================================
// CAMERA ORIGIN
//
// Homogeneous representation supports perspective
// and orthographic projections.
// ============================================================

glm::vec4 AtomicNucleusRenderer::calculateViewOrigin(
    const glm::mat4& viewProjection
) noexcept
{
    const glm::vec4 fallback{
        0.0f,
        0.0f,
        1.0f,
        0.0f
    };

    if (!finiteMatrix(viewProjection))
        return fallback;

    const float determinant =
        glm::determinant(viewProjection);

    if (
        !std::isfinite(determinant) ||
        determinant == 0.0f
    )
    {
        return fallback;
    }

    glm::vec4 origin =
        glm::inverse(viewProjection) *
        glm::vec4(
            0.0f,
            0.0f,
            -1.0f,
            0.0f
        );

    if (!finiteVector(origin))
        return fallback;

    const float magnitude = std::max({
        std::abs(origin.x),
        std::abs(origin.y),
        std::abs(origin.z),
        std::abs(origin.w)
    });

    if (magnitude <= 0.0f)
        return fallback;

    origin /= magnitude;

    if (origin.w < 0.0f)
        origin = -origin;

    return origin;
}

// ============================================================
// SPHERE DRAWING
// ============================================================

void AtomicNucleusRenderer::drawSphere(
    const AtomicMesh& unitSphere,
    const glm::vec3& center,
    float radius,
    const glm::vec3& color,
    float opacity,
    int style,
    bool lighting,
    float shininess,
    float brightness,
    float glow
) const noexcept
{
    if (
        !finiteVector(center) ||
        !std::isfinite(radius) ||
        radius <= 0.0f
    )
    {
        return;
    }

    opacity = sanitize(
        opacity,
        0.0f,
        1.0f,
        1.0f
    );

    if (opacity <= 0.001f)
        return;

    const glm::mat4 model =
        OrbitalGeometry::makeTransform(
            center,
            glm::mat3(1.0f),
            radius
        );

    if (!finiteMatrix(model))
        return;

    shader.setMat4(
        uniforms.model,
        model
    );

    shader.setVec3(
        uniforms.color,
        sanitizeColor(color)
    );

    shader.setFloat(
        uniforms.opacity,
        opacity
    );

    shader.setInt(
        uniforms.style,
        style
    );

    shader.setBool(
        uniforms.lighting,
        lighting
    );

    shader.setFloat(
        uniforms.shininess,
        sanitize(
            shininess,
            1.0f,
            256.0f,
            32.0f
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
        uniforms.glow,
        sanitize(
            glow,
            0.0f,
            1.0f,
            0.0f
        )
    );

    unitSphere.draw();
}

// ============================================================
// MAIN RENDER FUNCTION
// ============================================================

void AtomicNucleusRenderer::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const OrbitalGeometry& geometry,
    const AtomicMesh& unitSphere,
    const AtomicNucleusSettings& settings
) const noexcept
{
    if (
        !settings.visible ||
        !isValid() ||
        !unitSphere.isValid() ||
        !unitSphere.isTriangleMesh() ||
        !finiteVector(center) ||
        !finiteMatrix(viewProjection)
    )
    {
        return;
    }

    const float radius =
        getRadius(
            species,
            settings.scale
        );

    const float opacity = sanitize(
        settings.opacity,
        0.0f,
        1.0f,
        1.0f
    );

    if (
        radius <= 0.0f ||
        opacity <= 0.001f
    )
    {
        return;
    }

    NucleusRenderState state;

    shader.bind();

    shader.setMat4(
        uniforms.viewProjection,
        viewProjection
    );

    shader.setVec4(
        uniforms.viewOrigin,
        calculateViewOrigin(
            viewProjection
        )
    );

    if (isOpaque(settings))
        state.opaque();

    else
        state.transparent();

    switch (settings.skin)
    {
        // ====================================================
        // NUCLEONS
        // ====================================================

        case AtomicNucleusSkin::Nucleons:
        {
            const auto* nucleus =
                geometry.getNucleus(species);

            if (!nucleus)
                return;

            const auto& positions =
                nucleus->vertices;

            const auto& particles =
                nucleus->parameters.particle_types;

            if (
                positions.empty() ||
                positions.size() != particles.size()
            )
            {
                return;
            }

            const float nucleonRadius =
                getNucleonRadius(
                    radius,
                    positions.size(),
                    settings.nucleons.nucleonScale
                );

            if (nucleonRadius <= 0.0f)
                return;

            for (
                std::size_t i = 0;
                i < positions.size();
                ++i
            )
            {
                if (
                    !particleVisible(
                        particles[i],
                        settings.nucleons
                    )
                )
                {
                    continue;
                }

                const glm::vec3 localPosition =
                    OrbitalGeometry::toVector(
                        positions[i]
                    ) * radius;

                const glm::vec3 worldPosition =
                    center + localPosition;

                const glm::vec3 color =
                    particles[i] ==
                        AtomicParticleType::Proton
                    ? settings.nucleons.protonColor
                    : settings.nucleons.neutronColor;

                drawSphere(
                    unitSphere,
                    worldPosition,
                    nucleonRadius,
                    color,
                    opacity,
                    0,
                    settings.nucleons.lighting,
                    32.0f,
                    1.0f,
                    0.0f
                );
            }

            break;
        }

        // ====================================================
        // COMPACT
        // ====================================================

        case AtomicNucleusSkin::Compact:
        {
            drawSphere(
                unitSphere,
                center,
                radius,
                settings.compact.color,
                opacity,
                1,
                settings.compact.lighting,
                settings.compact.shininess,
                1.0f,
                0.0f
            );

            break;
        }

        // ====================================================
        // LUMINOUS
        // ====================================================

        case AtomicNucleusSkin::Luminous:
        {
            const float brightness = sanitize(
                settings.luminous.brightness,
                0.0f,
                3.0f,
                1.0f
            );

            const float glow = sanitize(
                settings.luminous.glow,
                0.0f,
                1.0f,
                0.65f
            );

            const float haloScale = sanitize(
                settings.luminous.haloScale,
                1.0f,
                4.0f,
                1.8f
            );

            if (brightness <= 0.0f)
                return;

            // Additive luminous halo.

            if (glow > 0.001f)
            {
                state.additive();

                const float haloRadius =
                    positiveFloat(
                        static_cast<double>(radius) *
                        haloScale
                    );

                drawSphere(
                    unitSphere,
                    center,
                    haloRadius,
                    settings.luminous.color,
                    opacity,
                    3,
                    false,
                    32.0f,
                    brightness,
                    glow
                );
            }

            // Central luminous body.

            state.transparent();

            drawSphere(
                unitSphere,
                center,
                radius,
                settings.luminous.color,
                opacity,
                2,
                false,
                32.0f,
                brightness,
                glow
            );

            break;
        }
    }
}