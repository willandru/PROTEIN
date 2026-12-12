#include "AtomicOrbitalsRenderer2.h"
#include "AtomicColorPalette.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

// ============================================================
// SPECIALIZED SHADERS
// ============================================================

namespace
{
    constexpr const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;
        layout(location = 2) in float aPhase;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;
        uniform mat3 uNormalMatrix;

        uniform bool uReverseNormal;

        out VertexData
        {
            vec3 worldPosition;
            vec3 normal;
            float phase;
        } vertexOut;

        void main()
        {
            vec4 world =
                uModel * vec4(aPosition, 1.0);

            vec3 normal =
                uNormalMatrix * aNormal;

            if (uReverseNormal)
                normal = -normal;

            vertexOut.worldPosition = world.xyz;
            vertexOut.normal = normal;
            vertexOut.phase = aPhase;

            gl_Position =
                uViewProjection * world;
        }
    )GLSL";

    // ========================================================
    // GEOMETRY SHADER
    //
    // Generates barycentric coordinates for every triangle.
    // These coordinates are used to render the real mesh edges.
    // ========================================================

    constexpr const char* GEOMETRY_SHADER = R"GLSL(
        #version 330 core

        layout(triangles) in;

        layout(
            triangle_strip,
            max_vertices = 3
        ) out;

        in VertexData
        {
            vec3 worldPosition;
            vec3 normal;
            float phase;
        } vertexIn[];

        out vec3 vWorldPosition;
        out vec3 vNormal;
        out float vPhase;

        noperspective out vec3 vBarycentric;

        void main()
        {
            for (int i = 0; i < 3; ++i)
            {
                vWorldPosition =
                    vertexIn[i].worldPosition;

                vNormal =
                    vertexIn[i].normal;

                vPhase =
                    vertexIn[i].phase;

                if (i == 0)
                    vBarycentric = vec3(1.0, 0.0, 0.0);

                else if (i == 1)
                    vBarycentric = vec3(0.0, 1.0, 0.0);

                else
                    vBarycentric = vec3(0.0, 0.0, 1.0);

                gl_Position =
                    gl_in[i].gl_Position;

                EmitVertex();
            }

            EndPrimitive();
        }
    )GLSL";

    // ========================================================
    // FRAGMENT SHADER
    // ========================================================

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec3 vWorldPosition;
        in vec3 vNormal;
        in float vPhase;

        noperspective in vec3 vBarycentric;

        uniform vec4 uViewOrigin;

        uniform vec3 uColor;

        uniform vec3 uPositiveColor;
        uniform vec3 uNegativeColor;
        uniform vec3 uNeutralColor;

        uniform float uOpacity;
        uniform float uLineWidth;

        uniform int uSkin;

        uniform bool uLighting;
        uniform bool uUsePhase;

        out vec4 fragmentColor;

        const int SURFACE   = 0;
        const int OUTLINE   = 1;
        const int WIREFRAME = 2;

        // ====================================================
        // VECTOR UTILITIES
        // ====================================================

        vec3 safeNormalize(vec3 value)
        {
            float magnitude = length(value);

            if (magnitude <= 0.000001)
                return vec3(0.0, 0.0, 1.0);

            return value / magnitude;
        }

        vec3 getViewDirection()
        {
            return safeNormalize(
                uViewOrigin.xyz -
                vWorldPosition * uViewOrigin.w
            );
        }

        // ====================================================
        // COLOR RESOLUTION
        // ====================================================

        vec3 resolveColor()
        {
            if (!uUsePhase)
                return uColor;

            if (vPhase > 0.0001)
                return uPositiveColor;

            if (vPhase < -0.0001)
                return uNegativeColor;

            return uNeutralColor;
        }

        // ====================================================
        // SURFACE LIGHTING
        // ====================================================

        vec3 surfaceColor(
            vec3 color,
            vec3 normal,
            vec3 view
        )
        {
            if (!uLighting)
                return color;

            // Two-sided illumination.

            if (dot(normal, view) < 0.0)
                normal = -normal;

            vec3 light = safeNormalize(
                vec3(0.45, 0.65, 1.0)
            );

            float diffuse = max(
                dot(normal, light),
                0.0
            );

            vec3 halfway =
                safeNormalize(light + view);

            float specular = pow(
                max(dot(normal, halfway), 0.0),
                32.0
            );

            if (diffuse <= 0.0)
                specular = 0.0;

            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float rim = pow(
                1.0 - facing,
                3.0
            );

            vec3 body =
                color * (0.42 + 0.58 * diffuse);

            vec3 reflection =
                vec3(1.0) * specular * 0.15;

            vec3 edge =
                color * rim * 0.12;

            return clamp(
                body + reflection + edge,
                0.0,
                1.0
            );
        }

        // ====================================================
        // OUTLINE SKIN
        //
        // Detects the apparent contour of the surface.
        // No artificial orbital paths are generated.
        // ====================================================

        float outlineCoverage(
            vec3 normal,
            vec3 view
        )
        {
            float facing =
                dot(normal, view);

            float derivative = max(
                fwidth(facing),
                0.00001
            );

            float width =
                derivative * uLineWidth;

            float lower = max(
                width - derivative * 0.5,
                0.0
            );

            float upper =
                width + derivative * 0.5;

            return 1.0 - smoothstep(
                lower,
                upper,
                abs(facing)
            );
        }

        // ====================================================
        // WIREFRAME SKIN
        //
        // Distance from the actual triangle edges,
        // expressed approximately in screen pixels.
        // ====================================================

        float wireframeCoverage()
        {
            vec3 derivative = max(
                fwidth(vBarycentric),
                vec3(0.000001)
            );

            vec3 distanceToEdge =
                vBarycentric / derivative;

            float distance = min(
                distanceToEdge.x,
                min(
                    distanceToEdge.y,
                    distanceToEdge.z
                )
            );

            float halfWidth =
                uLineWidth * 0.5;

            return 1.0 - smoothstep(
                max(halfWidth - 0.5, 0.0),
                halfWidth + 0.5,
                distance
            );
        }

        // ====================================================
        // FRAGMENT OUTPUT
        // ====================================================

        void main()
        {
            vec3 normal =
                safeNormalize(vNormal);

            vec3 view =
                getViewDirection();

            vec3 color =
                resolveColor();

            float outline =
                outlineCoverage(normal, view);

            float wireframe =
                wireframeCoverage();

            vec4 result;

            if (uSkin == OUTLINE)
            {
                // Retain the front-facing contour.

                if (!gl_FrontFacing)
                    discard;

                result = vec4(
                    color,
                    outline * uOpacity
                );
            }
            else if (uSkin == WIREFRAME)
            {
                // Front and back mesh edges remain visible.

                result = vec4(
                    color,
                    wireframe * uOpacity
                );
            }
            else
            {
                // Prevent duplicate alpha accumulation
                // from the front and back of closed surfaces.

                if (!gl_FrontFacing)
                    discard;

                result = vec4(
                    surfaceColor(
                        color,
                        normal,
                        view
                    ),
                    uOpacity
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
        const glm::vec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    bool isFinite(
        const glm::mat4& value
    ) noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            if (!isFinite(value[i]))
                return false;
        }

        return true;
    }

    bool isValidRadius(
        double radius
    ) noexcept
    {
        return
            std::isfinite(radius) &&
            radius > 0.0 &&
            radius <= static_cast<double>(
                std::numeric_limits<float>::max()
            );
    }

    float sanitizeLineWidth(
        float width
    ) noexcept
    {
        if (!std::isfinite(width))
            width = 1.5f;

        return std::clamp(
            width,
            0.5f,
            4.0f
        );
    }

    glm::mat4 scaleTransform(
        const glm::mat4& transform,
        float radius
    ) noexcept
    {
        glm::mat4 result = transform;

        result[0] *= radius;
        result[1] *= radius;
        result[2] *= radius;

        return result;
    }

    // ========================================================
    // RENDER STATE
    //
    // Preserves the caller's OpenGL state.
    // ========================================================

    class OrbitalRenderState
    {
    public:
        OrbitalRenderState()
        {
            depthTest =
                glIsEnabled(GL_DEPTH_TEST);

            blend =
                glIsEnabled(GL_BLEND);

            cullFace =
                glIsEnabled(GL_CULL_FACE);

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
                GL_POLYGON_MODE,
                polygonMode
            );

            glGetIntegerv(
                GL_BLEND_SRC_RGB,
                &blendSourceRGB
            );

            glGetIntegerv(
                GL_BLEND_DST_RGB,
                &blendDestinationRGB
            );

            glGetIntegerv(
                GL_BLEND_SRC_ALPHA,
                &blendSourceAlpha
            );

            glGetIntegerv(
                GL_BLEND_DST_ALPHA,
                &blendDestinationAlpha
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_RGB,
                &blendEquationRGB
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_ALPHA,
                &blendEquationAlpha
            );

            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);

            glDisable(GL_CULL_FACE);

            // Wireframe is implemented in the shader.

            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );
        }

        ~OrbitalRenderState()
        {
            restoreCapability(
                GL_DEPTH_TEST,
                depthTest
            );

            restoreCapability(
                GL_BLEND,
                blend
            );

            restoreCapability(
                GL_CULL_FACE,
                cullFace
            );

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(
                    depthFunction
                )
            );

            glBlendFuncSeparate(
                static_cast<GLenum>(blendSourceRGB),
                static_cast<GLenum>(blendDestinationRGB),
                static_cast<GLenum>(blendSourceAlpha),
                static_cast<GLenum>(blendDestinationAlpha)
            );

            glBlendEquationSeparate(
                static_cast<GLenum>(blendEquationRGB),
                static_cast<GLenum>(blendEquationAlpha)
            );

            glPolygonMode(
                GL_FRONT_AND_BACK,
                static_cast<GLenum>(
                    polygonMode[0]
                )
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

        void opaque() const noexcept
        {
            glDisable(GL_BLEND);

            glDepthMask(GL_TRUE);
        }

        void transparent() const noexcept
        {
            glEnable(GL_BLEND);

            glDepthMask(GL_FALSE);

            glBlendEquationSeparate(
                GL_FUNC_ADD,
                GL_FUNC_ADD
            );

            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

        OrbitalRenderState(
            const OrbitalRenderState&
        ) = delete;

        OrbitalRenderState& operator=(
            const OrbitalRenderState&
        ) = delete;

    private:
        GLboolean depthTest = GL_FALSE;
        GLboolean blend = GL_FALSE;
        GLboolean cullFace = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;
        GLint vertexArray = 0;

        GLint polygonMode[2] = {
            GL_FILL,
            GL_FILL
        };

        GLint blendSourceRGB = GL_ONE;
        GLint blendDestinationRGB = GL_ZERO;

        GLint blendSourceAlpha = GL_ONE;
        GLint blendDestinationAlpha = GL_ZERO;

        GLint blendEquationRGB = GL_FUNC_ADD;
        GLint blendEquationAlpha = GL_FUNC_ADD;

        static void restoreCapability(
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

bool AtomicOrbitalsRenderer2::initialize()
{
    clear();

    if (
        !shader.initialize(
            VERTEX_SHADER,
            FRAGMENT_SHADER,
            GEOMETRY_SHADER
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

void AtomicOrbitalsRenderer2::clear() noexcept
{
    shader.clear();

    uniforms = UniformLocations{};
}

bool AtomicOrbitalsRenderer2::isValid()
    const noexcept
{
    return shader.isValid();
}

bool AtomicOrbitalsRenderer2::locateUniforms()
{
    uniforms.viewProjection =
        shader.getUniformLocation(
            "uViewProjection"
        );

    uniforms.model =
        shader.getUniformLocation(
            "uModel"
        );

    uniforms.normalMatrix =
        shader.getUniformLocation(
            "uNormalMatrix"
        );

    uniforms.viewOrigin =
        shader.getUniformLocation(
            "uViewOrigin"
        );

    uniforms.color =
        shader.getUniformLocation(
            "uColor"
        );

    uniforms.positiveColor =
        shader.getUniformLocation(
            "uPositiveColor"
        );

    uniforms.negativeColor =
        shader.getUniformLocation(
            "uNegativeColor"
        );

    uniforms.neutralColor =
        shader.getUniformLocation(
            "uNeutralColor"
        );

    uniforms.opacity =
        shader.getUniformLocation(
            "uOpacity"
        );

    uniforms.skin =
        shader.getUniformLocation(
            "uSkin"
        );

    uniforms.lineWidth =
        shader.getUniformLocation(
            "uLineWidth"
        );

    uniforms.lighting =
        shader.getUniformLocation(
            "uLighting"
        );

    uniforms.usePhase =
        shader.getUniformLocation(
            "uUsePhase"
        );

    uniforms.reverseNormal =
        shader.getUniformLocation(
            "uReverseNormal"
        );

    return
        uniforms.viewProjection >= 0 &&
        uniforms.model >= 0 &&
        uniforms.normalMatrix >= 0 &&
        uniforms.viewOrigin >= 0 &&
        uniforms.color >= 0 &&
        uniforms.positiveColor >= 0 &&
        uniforms.negativeColor >= 0 &&
        uniforms.neutralColor >= 0 &&
        uniforms.opacity >= 0 &&
        uniforms.skin >= 0 &&
        uniforms.lineWidth >= 0 &&
        uniforms.lighting >= 0 &&
        uniforms.usePhase >= 0 &&
        uniforms.reverseNormal >= 0;
}

// ============================================================
// ORBITAL VISIBILITY
// ============================================================

bool AtomicOrbitalsRenderer2::isVisible(
    const Orbital& orbital,
    const AtomicOrbitalsSettings& settings
) noexcept
{
    if (orbital.surface == nullptr)
        return false;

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
// OPACITY
// ============================================================

float AtomicOrbitalsRenderer2::getOpacity(
    const Orbital& orbital,
    const AtomicOrbitalsSettings& settings
) noexcept
{
    const float opacity =
        AtomicColorPalette::normalize(
            settings.opacity,
            0.35f
        );

    if (orbital.electrons == 0)
    {
        return opacity *
            AtomicColorPalette::normalize(
                settings.vacantOpacity,
                0.10f
            );
    }

    return opacity;
}

bool AtomicOrbitalsRenderer2::isOpaque(
    const Orbital& orbital,
    const AtomicOrbitalsSettings& settings
) noexcept
{
    return
        settings.skin ==
            AtomicOrbitalsSkin::Surface &&
        getOpacity(
            orbital,
            settings
        ) >= 1.0f;
}

// ============================================================
// PHASE COLORS
// ============================================================

glm::vec3 AtomicOrbitalsRenderer2::getPhaseColor(
    int phase,
    const AtomicOrbitalsSettings& settings
) noexcept
{
    if (phase > 0)
    {
        return AtomicColorPalette::sanitize(
            settings.palette.positivePhase
        );
    }

    if (phase < 0)
    {
        return AtomicColorPalette::sanitize(
            settings.palette.negativePhase
        );
    }

    return AtomicColorPalette::sanitize(
        settings.palette.neutralPhase
    );
}

// ============================================================
// ORBITAL COLOR RESOLUTION
// ============================================================

glm::vec3 AtomicOrbitalsRenderer2::getColor(
    const AtomicSpecies& species,
    const Orbital& orbital,
    const AtomicOrbitalsSettings& settings
) noexcept
{
    switch (settings.colorMode)
    {
        case AtomicOrbitalsColorMode::Phase:
        {
            return getPhaseColor(
                0,
                settings
            );
        }

        case AtomicOrbitalsColorMode::Shell:
        {
            if (
                orbital.n >= 1 &&
                orbital.n <= 7
            )
            {
                return AtomicColorPalette::sanitize(
                    settings.palette.shellColors[
                        static_cast<std::size_t>(
                            orbital.n - 1
                        )
                    ]
                );
            }

            return AtomicColorPalette::procedural(
                orbital.n
            );
        }

        case AtomicOrbitalsColorMode::Subshell:
        {
            if (
                orbital.l >= 0 &&
                orbital.l < 7
            )
            {
                return AtomicColorPalette::sanitize(
                    settings.palette.subshellColors[
                        static_cast<std::size_t>(
                            orbital.l
                        )
                    ]
                );
            }

            return AtomicColorPalette::procedural(
                orbital.l + 1
            );
        }

        case AtomicOrbitalsColorMode::CPK:
        {
            return AtomicColorPalette::cpk(
                species.protons
            );
        }

        case AtomicOrbitalsColorMode::Custom:
        {
            return AtomicColorPalette::sanitize(
                settings.color
            );
        }
    }

    return glm::vec3(
        0.35f,
        0.65f,
        0.95f
    );
}

// ============================================================
// CAMERA ORIGIN
// ============================================================

glm::vec4 AtomicOrbitalsRenderer2::calculateViewOrigin(
    const glm::mat4& viewProjection
) noexcept
{
    const glm::vec4 fallback(
        0.0f,
        0.0f,
        1.0f,
        0.0f
    );

    const float determinant =
        glm::determinant(
            viewProjection
        );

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

    if (!isFinite(origin))
        return fallback;

    const float magnitude =
        std::max({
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
// DRAW SURFACE
// ============================================================

void AtomicOrbitalsRenderer2::drawSurface(
    const AtomicMesh& mesh,
    const glm::mat4& model,
    const glm::vec3& color,
    bool usePhase,
    bool reverseNormal
) const
{
    if (
        !mesh.isValid() ||
        !mesh.isTriangleMesh() ||
        !isFinite(model)
    )
    {
        return;
    }

    const glm::mat3 linearTransform(
        model
    );

    const float determinant =
        glm::determinant(
            linearTransform
        );

    if (
        !std::isfinite(determinant) ||
        determinant == 0.0f
    )
    {
        return;
    }

    const glm::mat3 normalMatrix =
        glm::transpose(
            glm::inverse(
                linearTransform
            )
        );

    shader.setMat4(
        uniforms.model,
        model
    );

    shader.setMat3(
        uniforms.normalMatrix,
        normalMatrix
    );

    shader.setVec3(
        uniforms.color,
        color
    );

    shader.setBool(
        uniforms.usePhase,
        usePhase
    );

    shader.setBool(
        uniforms.reverseNormal,
        reverseNormal
    );

    mesh.draw();
}

// ============================================================
// INDIVIDUAL ORBITAL RENDERING
// ============================================================

void AtomicOrbitalsRenderer2::renderOrbital(
    const AtomicSpecies& species,
    const Orbital& orbital,
    const glm::vec3& center,
    const AtomicMesh& unitSphere,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicOrbitalsSettings& settings
) const
{
    if (!isVisible(orbital, settings))
        return;

    const float opacity =
        getOpacity(
            orbital,
            settings
        );

    if (opacity <= 0.001f)
        return;

    const AtomicGeometryResource& resource =
        *orbital.surface;

    const glm::mat4 model =
        orbital.modelMatrix(center);

    const glm::vec3 baseColor =
        getColor(
            species,
            orbital,
            settings
        );

    const bool phaseMode =
        settings.colorMode ==
            AtomicOrbitalsColorMode::Phase;

    shader.setFloat(
        uniforms.opacity,
        opacity
    );

    // ========================================================
    // TRIANGULATED ORBITAL SURFACES
    //
    // Includes non-spherical orbital geometries:
    // p, d, f and higher angular momentum orbitals.
    // ========================================================

    if (
        resource.primitive ==
        AtomicGeometryPrimitive::Triangles
    )
    {
        const auto iterator =
            resources.find(
                resource.geometry_id
            );

        if (iterator == resources.end())
            return;

        const bool usePhase =
            phaseMode &&
            !resource.phase.empty();

        drawSurface(
            iterator->second,
            model,
            baseColor,
            usePhase,
            false
        );

        return;
    }

    // ========================================================
    // ANALYTICAL SPHERE
    //
    // Uses the stored analytical radius.
    // No arbitrary electronic shells are generated.
    // ========================================================

    if (
        resource.primitive ==
        AtomicGeometryPrimitive::AnalyticSphere
    )
    {
        const double radius =
            resource.parameters.radius.value_or(
                0.0
            );

        if (!isValidRadius(radius))
            return;

        const glm::mat4 transform =
            scaleTransform(
                model,
                static_cast<float>(radius)
            );

        glm::vec3 color = baseColor;

        if (
            phaseMode &&
            !resource.phase.empty()
        )
        {
            color = getPhaseColor(
                resource.phase.front(),
                settings
            );
        }

        drawSurface(
            unitSphere,
            transform,
            color,
            false,
            false
        );

        return;
    }

    // ========================================================
    // MULTIPLE ANALYTICAL SURFACES
    //
    // Preserves the radial surfaces, phases and
    // orientation of the stored orbital geometry.
    // ========================================================

    if (
        resource.primitive ==
        AtomicGeometryPrimitive::AnalyticSpheres
    )
    {
        const auto& surfaces =
            resource.parameters.surfaces;

        std::vector<const AtomicAnalyticSurface*>
            orderedSurfaces;

        orderedSurfaces.reserve(
            surfaces.size()
        );

        for (const auto& surface : surfaces)
        {
            if (isValidRadius(surface.radius))
            {
                orderedSurfaces.push_back(
                    &surface
                );
            }
        }

        // For the front-facing portions of concentric
        // surfaces, smaller radii are drawn first.

        std::stable_sort(
            orderedSurfaces.begin(),
            orderedSurfaces.end(),
            [](
                const AtomicAnalyticSurface* a,
                const AtomicAnalyticSurface* b
            )
            {
                return a->radius < b->radius;
            }
        );

        for (
            const AtomicAnalyticSurface* surface :
            orderedSurfaces
        )
        {
            const glm::mat4 transform =
                scaleTransform(
                    model,
                    static_cast<float>(
                        surface->radius
                    )
                );

            const glm::vec3 color =
                phaseMode
                    ? getPhaseColor(
                        surface->phase,
                        settings
                    )
                    : baseColor;

            drawSurface(
                unitSphere,
                transform,
                color,
                false,
                !surface->outward
            );
        }
    }
}

// ============================================================
// ATOMIC ORBITALS RENDERING
// ============================================================

void AtomicOrbitalsRenderer2::render(
    const AtomicSpecies& species,
    const std::vector<Orbital>& orbitals,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const AtomicMesh& unitSphere,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicOrbitalsSettings& settings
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

    if (orbitals.empty())
        return;

    std::vector<const Orbital*> opaqueOrbitals;
    std::vector<const Orbital*> transparentOrbitals;

    opaqueOrbitals.reserve(
        orbitals.size()
    );

    transparentOrbitals.reserve(
        orbitals.size()
    );

    // ========================================================
    // CLASSIFY VISIBLE ORBITALS
    // ========================================================

    for (const Orbital& orbital : orbitals)
    {
        if (!isVisible(orbital, settings))
            continue;

        if (
            getOpacity(
                orbital,
                settings
            ) <= 0.001f
        )
        {
            continue;
        }

        if (isOpaque(orbital, settings))
        {
            opaqueOrbitals.push_back(
                &orbital
            );
        }
        else
        {
            transparentOrbitals.push_back(
                &orbital
            );
        }
    }

    if (
        opaqueOrbitals.empty() &&
        transparentOrbitals.empty()
    )
    {
        return;
    }

    // ========================================================
    // OPENGL STATE
    // ========================================================

    OrbitalRenderState state;

    shader.bind();

    // ========================================================
    // SHARED UNIFORMS
    // ========================================================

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

    shader.setVec3(
        uniforms.positiveColor,
        AtomicColorPalette::sanitize(
            settings.palette.positivePhase
        )
    );

    shader.setVec3(
        uniforms.negativeColor,
        AtomicColorPalette::sanitize(
            settings.palette.negativePhase
        )
    );

    shader.setVec3(
        uniforms.neutralColor,
        AtomicColorPalette::sanitize(
            settings.palette.neutralPhase
        )
    );

    shader.setInt(
        uniforms.skin,
        std::clamp(
            static_cast<int>(
                settings.skin
            ),
            0,
            2
        )
    );

    shader.setFloat(
        uniforms.lineWidth,
        sanitizeLineWidth(
            settings.lineWidth
        )
    );

    shader.setBool(
        uniforms.lighting,
        settings.lighting
    );

    // ========================================================
    // OPAQUE PASS
    // ========================================================

    if (!opaqueOrbitals.empty())
    {
        state.opaque();

        for (
            const Orbital* orbital :
            opaqueOrbitals
        )
        {
            renderOrbital(
                species,
                *orbital,
                center,
                unitSphere,
                resources,
                settings
            );
        }
    }

    // ========================================================
    // TRANSPARENT PASS
    //
    // All orbitals share the same atomic center.
    // Conventional alpha blending is approximate for
    // intersecting transparent orbital surfaces.
    // ========================================================

    if (!transparentOrbitals.empty())
    {
        state.transparent();

        for (
            const Orbital* orbital :
            transparentOrbitals
        )
        {
            renderOrbital(
                species,
                *orbital,
                center,
                unitSphere,
                resources,
                settings
            );
        }
    }
}