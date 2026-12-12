#include "AtomicTotalDensityRenderer4.h"
#include "AtomicColorPalette.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

// ============================================================
// SHADERS
// ============================================================

namespace
{
    constexpr double PI =
        3.14159265358979323846;

    constexpr const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        out vec2 vNDC;

        void main()
        {
            vec2 vertices[3] = vec2[](
                vec2(-1.0, -1.0),
                vec2( 3.0, -1.0),
                vec2(-1.0,  3.0)
            );

            vNDC = vertices[gl_VertexID];

            gl_Position = vec4(
                vNDC,
                0.0,
                1.0
            );
        }
    )GLSL";

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec2 vNDC;

        uniform mat4 uInverseViewProjection;
        uniform mat4 uViewProjection;

        uniform vec3 uCenter;
        uniform float uExtent;
        uniform int uResolution;

        uniform sampler3D uDensityTexture;

        uniform int uSkin;
        uniform int uPalette;
        uniform vec3 uColor;

        uniform int uSamples;

        uniform float uThreshold;
        uniform float uMaximumThreshold;

        uniform float uOpacity;
        uniform float uContrast;
        uniform float uBrightness;
        uniform float uAbsorption;

        uniform int uLayers;

        uniform bool uLighting;
        uniform bool uLogarithmic;

        uniform int uSectionPlane;
        uniform float uSectionPosition;

        uniform bool uShowContours;
        uniform int uContourCount;

        out vec4 fragmentColor;

        const int ISOSURFACE = 0;
        const int MULTILAYER = 1;
        const int VOLUMETRIC = 2;
        const int CROSS_SECTION = 3;

        const int MAX_STEPS = 512;
        const int MAX_LAYERS = 8;

        // ====================================================
        // FIELD SAMPLING
        // ====================================================

        float density(vec3 position)
        {
            if (length(position) > uExtent)
                return 0.0;

            vec3 coordinate =
                position / (2.0 * uExtent) + 0.5;

            float resolution =
                float(uResolution);

            // Align the physical domain with voxel centers.

            coordinate =
                (
                    coordinate * (resolution - 1.0)
                    + 0.5
                ) / resolution;

            return max(
                texture(
                    uDensityTexture,
                    coordinate
                ).r,
                0.0
            );
        }

        float transfer(float value)
        {
            value = clamp(value, 0.0, 1.0);

            if (uLogarithmic)
            {
                value =
                    log(1.0 + 999.0 * value)
                    / log(1000.0);
            }

            return pow(
                value,
                1.0 / max(uContrast, 0.01)
            );
        }

        // ====================================================
        // COLOR PALETTES
        // ====================================================

        vec3 palette(float t)
        {
            t = clamp(t, 0.0, 1.0);

            vec3 a;
            vec3 b;
            vec3 c;
            vec3 d;

            if (uPalette == 0)
            {
                a = vec3(0.15, 0.04, 0.35);
                b = vec3(0.62, 0.08, 0.60);
                c = vec3(1.00, 0.35, 0.12);
                d = vec3(1.00, 0.97, 0.72);
            }
            else if (uPalette == 1)
            {
                a = vec3(0.267, 0.005, 0.329);
                b = vec3(0.191, 0.407, 0.556);
                c = vec3(0.208, 0.719, 0.473);
                d = vec3(0.993, 0.906, 0.144);
            }
            else if (uPalette == 2)
            {
                a = vec3(0.03, 0.08, 0.25);
                b = vec3(0.05, 0.32, 0.75);
                c = vec3(0.15, 0.85, 0.95);
                d = vec3(0.90, 1.00, 1.00);
            }
            else if (uPalette == 3)
            {
                a = vec3(0.05, 0.03, 0.53);
                b = vec3(0.61, 0.09, 0.62);
                c = vec3(0.93, 0.48, 0.32);
                d = vec3(0.94, 0.98, 0.13);
            }
            else if (uPalette == 4)
            {
                return vec3(
                    0.12 + 0.88 * t
                );
            }
            else
            {
                return mix(
                    uColor * 0.30,
                    uColor,
                    t
                );
            }

            if (t < 0.333333)
                return mix(a, b, t * 3.0);

            if (t < 0.666667)
                return mix(
                    b,
                    c,
                    (t - 0.333333) * 3.0
                );

            return mix(
                c,
                d,
                (t - 0.666667) * 3.0
            );
        }

        // ====================================================
        // RAY CONSTRUCTION
        // ====================================================

        bool constructRay(
            out vec3 origin,
            out vec3 direction
        )
        {
            vec4 nearPoint =
                uInverseViewProjection *
                vec4(vNDC, -1.0, 1.0);

            vec4 farPoint =
                uInverseViewProjection *
                vec4(vNDC, 1.0, 1.0);

            if (
                abs(nearPoint.w) < 1e-12 ||
                abs(farPoint.w) < 1e-12
            )
            {
                return false;
            }

            nearPoint /= nearPoint.w;
            farPoint /= farPoint.w;

            origin =
                nearPoint.xyz - uCenter;

            vec3 delta =
                farPoint.xyz - nearPoint.xyz;

            float magnitude = length(delta);

            if (magnitude < 1e-12)
                return false;

            direction = delta / magnitude;

            return true;
        }

        // ====================================================
        // DOMAIN INTERSECTION
        // ====================================================

        bool intersectDomain(
            vec3 origin,
            vec3 direction,
            out float entry,
            out float exitPoint
        )
        {
            float b = dot(origin, direction);

            float c =
                dot(origin, origin)
                - uExtent * uExtent;

            float discriminant =
                b * b - c;

            if (discriminant < 0.0)
                return false;

            float root =
                sqrt(discriminant);

            entry = max(
                -b - root,
                0.0
            );

            exitPoint = -b + root;

            return exitPoint > entry;
        }

        // ====================================================
        // DENSITY GRADIENT
        // ====================================================

        vec3 gradient(vec3 position)
        {
            float h =
                2.0 * uExtent /
                float(max(uResolution - 1, 1));

            vec3 x = vec3(h, 0.0, 0.0);
            vec3 y = vec3(0.0, h, 0.0);
            vec3 z = vec3(0.0, 0.0, h);

            return vec3(
                density(position + x)
                    - density(position - x),

                density(position + y)
                    - density(position - y),

                density(position + z)
                    - density(position - z)
            ) / (2.0 * h);
        }

        vec3 shade(
            vec3 color,
            vec3 position,
            vec3 direction
        )
        {
            if (!uLighting)
                return color;

            vec3 normal =
                -gradient(position);

            float magnitude =
                length(normal);

            if (magnitude < 1e-10)
                return color;

            normal /= magnitude;

            vec3 view = -direction;

            if (dot(normal, view) < 0.0)
                normal = -normal;

            vec3 light = normalize(
                vec3(0.45, 0.65, 1.0)
            );

            float diffuse = max(
                dot(normal, light),
                0.0
            );

            vec3 halfway = light + view;

            float specular = 0.0;

            if (length(halfway) > 1e-6)
            {
                specular = pow(
                    max(
                        dot(
                            normal,
                            normalize(halfway)
                        ),
                        0.0
                    ),
                    32.0
                );
            }

            return clamp(
                color * (0.35 + 0.65 * diffuse)
                + vec3(0.15 * specular),
                0.0,
                1.0
            );
        }

        // ====================================================
        // DEPTH
        // ====================================================

        void writeDepth(vec3 localPosition)
        {
            vec4 clip =
                uViewProjection *
                vec4(
                    localPosition + uCenter,
                    1.0
                );

            gl_FragDepth = clamp(
                0.5 * clip.z / clip.w + 0.5,
                0.0,
                1.0
            );
        }

        // ====================================================
        // THRESHOLD CROSSING
        // ====================================================

        bool crosses(
            float previous,
            float current,
            float threshold
        )
        {
            return
                (
                    previous < threshold &&
                    current >= threshold
                )
                ||
                (
                    previous >= threshold &&
                    current < threshold
                );
        }

        float refineCrossing(
            vec3 origin,
            vec3 direction,
            float left,
            float right,
            float threshold
        )
        {
            bool initial =
                density(
                    origin + direction * left
                ) >= threshold;

            for (int i = 0; i < 7; ++i)
            {
                float middle =
                    (left + right) * 0.5;

                bool inside =
                    density(
                        origin +
                        direction * middle
                    ) >= threshold;

                if (inside == initial)
                    left = middle;

                else
                    right = middle;
            }

            return (left + right) * 0.5;
        }

        // ====================================================
        // FRONT-TO-BACK COMPOSITING
        // ====================================================

        void composite(
            inout vec4 accumulated,
            vec3 color,
            float alpha
        )
        {
            alpha = clamp(alpha, 0.0, 1.0);

            float contribution =
                (1.0 - accumulated.a) * alpha;

            accumulated.rgb +=
                color * contribution;

            accumulated.a += contribution;
        }

        vec4 straightAlpha(vec4 accumulated)
        {
            if (accumulated.a <= 1e-6)
                return vec4(0.0);

            return vec4(
                accumulated.rgb /
                    accumulated.a,
                accumulated.a
            );
        }

        // ====================================================
        // ISOSURFACE
        // ====================================================

        vec4 renderIsosurface(
            vec3 origin,
            vec3 direction,
            float entry,
            float exitPoint,
            out vec3 firstHit
        )
        {
            float stepSize =
                (exitPoint - entry) /
                float(uSamples);

            float previousT = entry;

            float previous =
                density(
                    origin + direction * entry
                );

            for (int i = 1; i <= MAX_STEPS; ++i)
            {
                if (i > uSamples)
                    break;

                float t =
                    entry + float(i) * stepSize;

                float current =
                    density(
                        origin + direction * t
                    );

                if (
                    crosses(
                        previous,
                        current,
                        uThreshold
                    )
                )
                {
                    float hit = refineCrossing(
                        origin,
                        direction,
                        previousT,
                        t,
                        uThreshold
                    );

                    firstHit =
                        origin + direction * hit;

                    vec3 color = shade(
                        palette(uThreshold),
                        firstHit,
                        direction
                    );

                    return vec4(
                        color,
                        uOpacity
                    );
                }

                previous = current;
                previousT = t;
            }

            return vec4(0.0);
        }

        // ====================================================
        // MULTILAYER
        // ====================================================

        vec4 renderMultilayer(
            vec3 origin,
            vec3 direction,
            float entry,
            float exitPoint,
            out vec3 firstHit
        )
        {
            vec4 accumulated = vec4(0.0);

            float stepSize =
                (exitPoint - entry) /
                float(uSamples);

            float previousT = entry;

            float previous =
                density(
                    origin + direction * entry
                );

            bool found = false;

            for (int i = 1; i <= MAX_STEPS; ++i)
            {
                if (
                    i > uSamples ||
                    accumulated.a > 0.995
                )
                {
                    break;
                }

                float t =
                    entry + float(i) * stepSize;

                float current =
                    density(
                        origin + direction * t
                    );

                for (int j = 0; j < MAX_LAYERS; ++j)
                {
                    if (j >= uLayers)
                        break;

                    int layer =
                        current >= previous
                        ? j
                        : uLayers - 1 - j;

                    float fraction =
                        float(layer) /
                        float(max(uLayers - 1, 1));

                    float threshold = mix(
                        uThreshold,
                        uMaximumThreshold,
                        fraction
                    );

                    if (
                        !crosses(
                            previous,
                            current,
                            threshold
                        )
                    )
                    {
                        continue;
                    }

                    float hit = refineCrossing(
                        origin,
                        direction,
                        previousT,
                        t,
                        threshold
                    );

                    vec3 position =
                        origin + direction * hit;

                    if (!found)
                    {
                        firstHit = position;
                        found = true;
                    }

                    vec3 color = shade(
                        palette(fraction),
                        position,
                        direction
                    );

                    composite(
                        accumulated,
                        color,
                        uOpacity
                    );
                }

                previous = current;
                previousT = t;
            }

            return straightAlpha(accumulated);
        }

        // ====================================================
        // VOLUMETRIC
        // ====================================================

        vec4 renderVolume(
            vec3 origin,
            vec3 direction,
            float entry,
            float exitPoint,
            out vec3 firstHit
        )
        {
            vec4 accumulated = vec4(0.0);

            float stepSize =
                (exitPoint - entry) /
                float(uSamples);

            bool found = false;

            for (int i = 0; i < MAX_STEPS; ++i)
            {
                if (
                    i >= uSamples ||
                    accumulated.a > 0.995
                )
                {
                    break;
                }

                float t =
                    entry +
                    (float(i) + 0.5) * stepSize;

                vec3 position =
                    origin + direction * t;

                float value = transfer(
                    density(position)
                );

                float alpha =
                    1.0 - exp(
                        -value *
                        uAbsorption *
                        uOpacity *
                        stepSize / uExtent
                    );

                if (alpha <= 0.00001)
                    continue;

                if (!found)
                {
                    firstHit = position;
                    found = true;
                }

                vec3 color = clamp(
                    palette(value) *
                    uBrightness,
                    0.0,
                    1.0
                );

                composite(
                    accumulated,
                    color,
                    alpha
                );
            }

            return straightAlpha(accumulated);
        }

        // ====================================================
        // CROSS SECTION
        // ====================================================

        vec4 renderSection(
            vec3 origin,
            vec3 direction,
            out vec3 firstHit
        )
        {
            vec3 normal;

            if (uSectionPlane == 0)
                normal = vec3(0.0, 0.0, 1.0);

            else if (uSectionPlane == 1)
                normal = vec3(0.0, 1.0, 0.0);

            else
                normal = vec3(1.0, 0.0, 0.0);

            float denominator =
                dot(normal, direction);

            if (abs(denominator) < 1e-7)
                return vec4(0.0);

            float t =
                (
                    uSectionPosition * uExtent
                    - dot(normal, origin)
                ) / denominator;

            if (t < 0.0)
                return vec4(0.0);

            vec3 position =
                origin + direction * t;

            if (length(position) > uExtent)
                return vec4(0.0);

            float value = transfer(
                density(position)
            );

            vec3 color = palette(value);

            if (uShowContours)
            {
                float coordinate =
                    value * float(uContourCount);

                float distanceToLine =
                    abs(
                        fract(coordinate + 0.5)
                        - 0.5
                    );

                float width = max(
                    fwidth(coordinate),
                    0.001
                );

                float line =
                    1.0 - smoothstep(
                        0.0,
                        width,
                        distanceToLine
                    );

                color = mix(
                    color,
                    vec3(1.0),
                    line * 0.55
                );
            }

            firstHit = position;

            return vec4(
                color,
                uOpacity
            );
        }

        // ====================================================
        // MAIN
        // ====================================================

        void main()
        {
            vec3 origin;
            vec3 direction;

            if (
                !constructRay(
                    origin,
                    direction
                )
            )
            {
                discard;
            }

            float entry;
            float exitPoint;

            if (
                !intersectDomain(
                    origin,
                    direction,
                    entry,
                    exitPoint
                )
            )
            {
                discard;
            }

            vec3 firstHit =
                origin + direction * entry;

            vec4 result;

            if (uSkin == ISOSURFACE)
            {
                result = renderIsosurface(
                    origin,
                    direction,
                    entry,
                    exitPoint,
                    firstHit
                );
            }
            else if (uSkin == MULTILAYER)
            {
                result = renderMultilayer(
                    origin,
                    direction,
                    entry,
                    exitPoint,
                    firstHit
                );
            }
            else if (uSkin == VOLUMETRIC)
            {
                result = renderVolume(
                    origin,
                    direction,
                    entry,
                    exitPoint,
                    firstHit
                );
            }
            else
            {
                result = renderSection(
                    origin,
                    direction,
                    firstHit
                );
            }

            if (result.a <= 0.001)
                discard;

            writeDepth(firstHit);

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

    bool finiteMatrix(
        const glm::mat4& matrix
    ) noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            for (int j = 0; j < 4; ++j)
            {
                if (!std::isfinite(matrix[i][j]))
                    return false;
            }
        }

        return true;
    }

    // ========================================================
    // OPENGL STATE
    // ========================================================

    class DensityRenderState
    {
    public:

        DensityRenderState(bool opaque)
        {
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            blend = glIsEnabled(GL_BLEND);
            cull = glIsEnabled(GL_CULL_FACE);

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
                GL_ACTIVE_TEXTURE,
                &activeTexture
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

            glActiveTexture(GL_TEXTURE0);

            glGetIntegerv(
                GL_TEXTURE_BINDING_3D,
                &texture
            );

            glEnable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);

            glDepthFunc(GL_LEQUAL);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );

            if (opaque)
            {
                glDisable(GL_BLEND);
                glDepthMask(GL_TRUE);
            }
            else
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
        }

        ~DensityRenderState()
        {
            restore(GL_DEPTH_TEST, depthTest);
            restore(GL_BLEND, blend);
            restore(GL_CULL_FACE, cull);

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(depthFunction)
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

            glPolygonMode(
                GL_FRONT_AND_BACK,
                static_cast<GLenum>(polygonMode[0])
            );

            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_3D,
                static_cast<GLuint>(texture)
            );

            glActiveTexture(
                static_cast<GLenum>(activeTexture)
            );

            glBindVertexArray(
                static_cast<GLuint>(vao)
            );

            glUseProgram(
                static_cast<GLuint>(program)
            );
        }

        DensityRenderState(
            const DensityRenderState&
        ) = delete;

        DensityRenderState& operator=(
            const DensityRenderState&
        ) = delete;

    private:

        GLboolean depthTest = GL_FALSE;
        GLboolean blend = GL_FALSE;
        GLboolean cull = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;
        GLint vao = 0;

        GLint activeTexture = GL_TEXTURE0;
        GLint texture = 0;

        GLint sourceRGB = GL_ONE;
        GLint destinationRGB = GL_ZERO;

        GLint sourceAlpha = GL_ONE;
        GLint destinationAlpha = GL_ZERO;

        GLint equationRGB = GL_FUNC_ADD;
        GLint equationAlpha = GL_FUNC_ADD;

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

AtomicTotalDensityRenderer4::
~AtomicTotalDensityRenderer4()
{
    clear();
}

bool AtomicTotalDensityRenderer4::initialize()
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

    glGenVertexArrays(
        1,
        &screenVAO
    );

    if (screenVAO == 0)
    {
        clear();

        return false;
    }

    return true;
}

bool AtomicTotalDensityRenderer4::isValid()
    const noexcept
{
    return
        shader.isValid() &&
        screenVAO != 0;
}

void AtomicTotalDensityRenderer4::clear()
    noexcept
{
    clearFields();

    if (screenVAO != 0)
    {
        glDeleteVertexArrays(
            1,
            &screenVAO
        );

        screenVAO = 0;
    }

    shader.clear();

    uniforms = UniformLocations{};
}

// ============================================================
// UNIFORM LOCATIONS
// ============================================================

bool AtomicTotalDensityRenderer4::locateUniforms()
{
    uniforms.inverseViewProjection =
        shader.getUniformLocation(
            "uInverseViewProjection"
        );

    uniforms.viewProjection =
        shader.getUniformLocation(
            "uViewProjection"
        );

    uniforms.center =
        shader.getUniformLocation("uCenter");

    uniforms.extent =
        shader.getUniformLocation("uExtent");

    uniforms.resolution =
        shader.getUniformLocation("uResolution");

    uniforms.densityTexture =
        shader.getUniformLocation("uDensityTexture");

    uniforms.skin =
        shader.getUniformLocation("uSkin");

    uniforms.palette =
        shader.getUniformLocation("uPalette");

    uniforms.color =
        shader.getUniformLocation("uColor");

    uniforms.samples =
        shader.getUniformLocation("uSamples");

    uniforms.threshold =
        shader.getUniformLocation("uThreshold");

    uniforms.maximumThreshold =
        shader.getUniformLocation("uMaximumThreshold");

    uniforms.opacity =
        shader.getUniformLocation("uOpacity");

    uniforms.contrast =
        shader.getUniformLocation("uContrast");

    uniforms.brightness =
        shader.getUniformLocation("uBrightness");

    uniforms.absorption =
        shader.getUniformLocation("uAbsorption");

    uniforms.layers =
        shader.getUniformLocation("uLayers");

    uniforms.lighting =
        shader.getUniformLocation("uLighting");

    uniforms.logarithmic =
        shader.getUniformLocation("uLogarithmic");

    uniforms.sectionPlane =
        shader.getUniformLocation("uSectionPlane");

    uniforms.sectionPosition =
        shader.getUniformLocation("uSectionPosition");

    uniforms.showContours =
        shader.getUniformLocation("uShowContours");

    uniforms.contourCount =
        shader.getUniformLocation("uContourCount");

    return
        uniforms.inverseViewProjection >= 0 &&
        uniforms.viewProjection >= 0 &&
        uniforms.center >= 0 &&
        uniforms.extent >= 0 &&
        uniforms.resolution >= 0 &&
        uniforms.densityTexture >= 0 &&
        uniforms.skin >= 0 &&
        uniforms.palette >= 0 &&
        uniforms.color >= 0 &&
        uniforms.samples >= 0 &&
        uniforms.threshold >= 0 &&
        uniforms.maximumThreshold >= 0 &&
        uniforms.opacity >= 0 &&
        uniforms.contrast >= 0 &&
        uniforms.brightness >= 0 &&
        uniforms.absorption >= 0 &&
        uniforms.layers >= 0 &&
        uniforms.lighting >= 0 &&
        uniforms.logarithmic >= 0 &&
        uniforms.sectionPlane >= 0 &&
        uniforms.sectionPosition >= 0 &&
        uniforms.showContours >= 0 &&
        uniforms.contourCount >= 0;
}

// ============================================================
// FIELD SUPPORT
// ============================================================

bool AtomicTotalDensityRenderer4::supports(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry
) noexcept
{
    if (species.electrons <= 0)
        return false;

    const auto* fields =
        geometry.getFields(species);

    return
        fields != nullptr &&
        std::isfinite(fields->extent) &&
        fields->extent > 0.0 &&
        fields->harmonic_basis ==
            "real_condon_shortley" &&
        fields->interpolation == "linear" &&
        !fields->density_terms.empty();
}

// ============================================================
// RADIAL INTERPOLATION
// ============================================================

double AtomicTotalDensityRenderer4::interpolate(
    const AtomicRadialProfile& profile,
    double radius
) noexcept
{
    const auto& coordinates =
        profile.radius;

    const auto& values =
        profile.values;

    if (
        coordinates.empty() ||
        coordinates.size() != values.size()
    )
    {
        return 0.0;
    }

    if (
        radius < coordinates.front() ||
        radius > coordinates.back()
    )
    {
        return 0.0;
    }

    const auto iterator =
        std::lower_bound(
            coordinates.begin(),
            coordinates.end(),
            radius
        );

    if (iterator == coordinates.begin())
        return values.front();

    if (iterator == coordinates.end())
        return values.back();

    const std::size_t right =
        static_cast<std::size_t>(
            iterator - coordinates.begin()
        );

    const std::size_t left =
        right - 1;

    const double interval =
        coordinates[right] -
        coordinates[left];

    if (interval <= 0.0)
        return values[left];

    const double fraction =
        (radius - coordinates[left]) /
        interval;

    return
        values[left] +
        fraction *
        (values[right] - values[left]);
}

// ============================================================
// ASSOCIATED LEGENDRE POLYNOMIAL
//
// Includes the Condon-Shortley phase.
// ============================================================

double AtomicTotalDensityRenderer4::associatedLegendre(
    int l,
    int m,
    double x
) noexcept
{
    if (
        l < 0 ||
        m < 0 ||
        m > l
    )
    {
        return 0.0;
    }

    x = std::clamp(
        x,
        -1.0,
        1.0
    );

    double pmm = 1.0;

    if (m > 0)
    {
        const double root =
            std::sqrt(
                std::max(
                    0.0,
                    1.0 - x * x
                )
            );

        double factor = 1.0;

        for (int i = 1; i <= m; ++i)
        {
            pmm *= -factor * root;

            factor += 2.0;
        }
    }

    if (l == m)
        return pmm;

    double pmmp1 =
        x * (2.0 * m + 1.0) * pmm;

    if (l == m + 1)
        return pmmp1;

    double pll = 0.0;

    for (int k = m + 2; k <= l; ++k)
    {
        pll =
            (
                (2.0 * k - 1.0) *
                x * pmmp1
                -
                (k + m - 1.0) * pmm
            )
            / (k - m);

        pmm = pmmp1;

        pmmp1 = pll;
    }

    return pll;
}

// ============================================================
// REAL SPHERICAL HARMONICS
// ============================================================

double AtomicTotalDensityRenderer4::realHarmonic(
    int l,
    int m,
    double mu,
    double phi
) noexcept
{
    const int absoluteM =
        std::abs(m);

    if (
        l < 0 ||
        absoluteM > l
    )
    {
        return 0.0;
    }

    const double normalization =
        std::sqrt(
            (
                (2.0 * l + 1.0) /
                (4.0 * PI)
            )
            *
            std::exp(
                std::lgamma(l - absoluteM + 1.0)
                -
                std::lgamma(l + absoluteM + 1.0)
            )
        );

    const double legendre =
        associatedLegendre(
            l,
            absoluteM,
            mu
        );

    if (m == 0)
        return normalization * legendre;

    const double factor =
        std::sqrt(2.0) *
        normalization *
        legendre;

    if (m > 0)
    {
        return factor *
            std::cos(
                absoluteM * phi
            );
    }

    return factor *
        std::sin(
            absoluteM * phi
        );
}

// ============================================================
// ELECTRONIC DENSITY RECONSTRUCTION
//
// rho(r, theta, phi) = sum R_lm(r) Y_lm(theta, phi)
//
// Physical unit: electrons / angstrom^3.
// ============================================================

double AtomicTotalDensityRenderer4::evaluateDensity(
    const AtomicFieldParameters& fields,
    const glm::dvec3& position
) noexcept
{
    const double radius =
        glm::length(position);

    if (
        !std::isfinite(radius) ||
        radius > fields.extent
    )
    {
        return 0.0;
    }

    double mu = 1.0;

    double phi = 0.0;

    if (radius > 0.0)
    {
        mu = std::clamp(
            position.z / radius,
            -1.0,
            1.0
        );

        phi = std::atan2(
            position.y,
            position.x
        );
    }

    double result = 0.0;

    for (const auto& term : fields.density_terms)
    {
        if (radius == 0.0 && term.l != 0)
            continue;

        const double radial =
            interpolate(
                term,
                radius
            );

        const double angular =
            realHarmonic(
                term.l,
                term.m,
                mu,
                phi
            );

        result += radial * angular;
    }

    if (!std::isfinite(result))
        return 0.0;

    // Suppress negative numerical artifacts
    // in the reconstructed visual field.

    return std::max(
        result,
        0.0
    );
}

// ============================================================
// FIELD PREPARATION
// ============================================================

bool AtomicTotalDensityRenderer4::prepare(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry,
    AtomicTotalDensityQuality quality
)
{
    if (
        !isValid() ||
        !supports(species, geometry)
    )
    {
        return false;
    }

    if (
        isPrepared(
            species.species_id,
            quality
        )
    )
    {
        return true;
    }

    const auto* fields =
        geometry.getFields(species);

    const int resolution =
        AtomicTotalDensitySettings::
            getResolution(quality);

    GLint maximumTextureSize = 0;

    glGetIntegerv(
        GL_MAX_3D_TEXTURE_SIZE,
        &maximumTextureSize
    );

    if (resolution > maximumTextureSize)
        return false;

    const double extent =
        fields->extent;

    if (
        extent >
        std::numeric_limits<float>::max()
    )
    {
        return false;
    }

    const std::size_t count =
        static_cast<std::size_t>(resolution) *
        resolution *
        resolution;

    std::vector<float> voxels;

    try
    {
        voxels.resize(count);
    }
    catch (...)
    {
        return false;
    }

    const double step =
        2.0 * extent /
        static_cast<double>(resolution - 1);

    double maximumDensity = 0.0;

    // ========================================================
    // RECONSTRUCT SCALAR FIELD
    // ========================================================

    for (int z = 0; z < resolution; ++z)
    {
        const double pz =
            -extent + z * step;

        for (int y = 0; y < resolution; ++y)
        {
            const double py =
                -extent + y * step;

            for (int x = 0; x < resolution; ++x)
            {
                const double px =
                    -extent + x * step;

                const double value =
                    evaluateDensity(
                        *fields,
                        glm::dvec3(px, py, pz)
                    );

                if (
                    value >
                    std::numeric_limits<float>::max()
                )
                {
                    return false;
                }

                const std::size_t index =
                    static_cast<std::size_t>(x)
                    +
                    static_cast<std::size_t>(resolution)
                    *
                    (
                        static_cast<std::size_t>(y)
                        +
                        static_cast<std::size_t>(resolution)
                        * z
                    );

                voxels[index] =
                    static_cast<float>(value);

                maximumDensity = std::max(
                    maximumDensity,
                    value
                );
            }
        }
    }

    if (
        !std::isfinite(maximumDensity) ||
        maximumDensity <= 0.0
    )
    {
        return false;
    }

    // Normalize by the sampled field maximum.
    // Retain the physical maximum separately.

    for (float& value : voxels)
    {
        value = static_cast<float>(
            static_cast<double>(value) /
            maximumDensity
        );
    }

    // ========================================================
    // UPLOAD 3D TEXTURE
    // ========================================================

    GLuint texture = 0;

    GLint previousTexture = 0;
    GLint previousUnpackAlignment = 4;
    GLint previousUnpackBuffer = 0;

    glGetIntegerv(
        GL_TEXTURE_BINDING_3D,
        &previousTexture
    );

    glGetIntegerv(
        GL_UNPACK_ALIGNMENT,
        &previousUnpackAlignment
    );

    glGetIntegerv(
        GL_PIXEL_UNPACK_BUFFER_BINDING,
        &previousUnpackBuffer
    );

    glGenTextures(
        1,
        &texture
    );

    if (texture == 0)
        return false;

    glBindTexture(
        GL_TEXTURE_3D,
        texture
    );

    glBindBuffer(
        GL_PIXEL_UNPACK_BUFFER,
        0
    );

    glPixelStorei(
        GL_UNPACK_ALIGNMENT,
        1
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_R,
        GL_CLAMP_TO_EDGE
    );

    glTexImage3D(
        GL_TEXTURE_3D,
        0,
        GL_R32F,
        resolution,
        resolution,
        resolution,
        0,
        GL_RED,
        GL_FLOAT,
        voxels.data()
    );

    GLint uploadedWidth = 0;

    glGetTexLevelParameteriv(
        GL_TEXTURE_3D,
        0,
        GL_TEXTURE_WIDTH,
        &uploadedWidth
    );

    glPixelStorei(
        GL_UNPACK_ALIGNMENT,
        previousUnpackAlignment
    );

    glBindBuffer(
        GL_PIXEL_UNPACK_BUFFER,
        static_cast<GLuint>(
            previousUnpackBuffer
        )
    );

    glBindTexture(
        GL_TEXTURE_3D,
        static_cast<GLuint>(
            previousTexture
        )
    );

    if (uploadedWidth != resolution)
    {
        glDeleteTextures(
            1,
            &texture
        );

        return false;
    }

    DensityField field;

    field.texture = texture;

    field.resolution = resolution;

    field.extent =
        static_cast<float>(extent);

    field.maximumDensity =
        static_cast<float>(maximumDensity);

    try
    {
        auto result =
            densityFields.try_emplace(
                species.species_id
            );

        DensityField& destination =
            result.first->second;

        if (destination.texture != 0)
        {
            glDeleteTextures(
                1,
                &destination.texture
            );
        }

        destination = field;
    }
    catch (...)
    {
        glDeleteTextures(
            1,
            &texture
        );

        return false;
    }

    return true;
}

// ============================================================
// FIELD MANAGEMENT
// ============================================================

bool AtomicTotalDensityRenderer4::isPrepared(
    int speciesID,
    AtomicTotalDensityQuality quality
) const noexcept
{
    const auto iterator =
        densityFields.find(speciesID);

    return
        iterator != densityFields.end() &&
        iterator->second.texture != 0 &&
        iterator->second.resolution ==
            AtomicTotalDensitySettings::
                getResolution(quality);
}

float AtomicTotalDensityRenderer4::getExtent(
    int speciesID
) const noexcept
{
    const auto iterator =
        densityFields.find(speciesID);

    if (iterator == densityFields.end())
        return 0.0f;

    return iterator->second.extent;
}

float AtomicTotalDensityRenderer4::getMaximumDensity(
    int speciesID
) const noexcept
{
    const auto iterator =
        densityFields.find(speciesID);

    if (iterator == densityFields.end())
        return 0.0f;

    return iterator->second.maximumDensity;
}

void AtomicTotalDensityRenderer4::release(
    int speciesID
) noexcept
{
    const auto iterator =
        densityFields.find(speciesID);

    if (iterator == densityFields.end())
        return;

    if (iterator->second.texture != 0)
    {
        glDeleteTextures(
            1,
            &iterator->second.texture
        );
    }

    densityFields.erase(iterator);
}

void AtomicTotalDensityRenderer4::clearFields()
    noexcept
{
    for (auto& entry : densityFields)
    {
        if (entry.second.texture != 0)
        {
            glDeleteTextures(
                1,
                &entry.second.texture
            );
        }
    }

    densityFields.clear();
}

// ============================================================
// SKIN CONFIGURATION
// ============================================================

void AtomicTotalDensityRenderer4::configure(
    const AtomicSpecies& species,
    const AtomicTotalDensitySettings& settings
) const
{
    float threshold = 0.20f;
    float maximumThreshold = 0.80f;

    float opacity = 0.65f;
    float contrast = 1.0f;
    float brightness = 1.0f;
    float absorption = 4.0f;

    int layers = 5;

    bool lighting = true;
    bool logarithmic = false;

    switch (settings.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:
        {
            threshold =
                settings.isosurface.threshold;

            opacity =
                settings.isosurface.opacity;

            lighting =
                settings.isosurface.lighting;

            break;
        }

        case AtomicTotalDensitySkin::Multilayer:
        {
            threshold =
                settings.multilayer.minimumThreshold;

            maximumThreshold =
                settings.multilayer.maximumThreshold;

            opacity =
                settings.multilayer.opacity;

            layers =
                settings.multilayer.layers;

            lighting =
                settings.multilayer.lighting;

            break;
        }

        case AtomicTotalDensitySkin::Volumetric:
        {
            opacity =
                settings.volumetric.opacity;

            contrast =
                settings.volumetric.contrast;

            brightness =
                settings.volumetric.brightness;

            absorption =
                settings.volumetric.absorption;

            logarithmic =
                settings.volumetric.logarithmic;

            break;
        }

        case AtomicTotalDensitySkin::CrossSection:
        {
            opacity =
                settings.crossSection.opacity;

            contrast =
                settings.crossSection.contrast;

            logarithmic =
                settings.crossSection.logarithmic;

            break;
        }
    }

    threshold = sanitize(
        threshold,
        0.000001f,
        0.999f,
        0.20f
    );

    maximumThreshold = sanitize(
        maximumThreshold,
        threshold,
        1.0f,
        0.80f
    );

    glm::vec3 color =
        AtomicColorPalette::sanitize(
            settings.color
        );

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
        uniforms.skin,
        std::clamp(
            static_cast<int>(settings.skin),
            0,
            3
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

    shader.setInt(
        uniforms.samples,
        AtomicTotalDensitySettings::
            getRaySamples(settings.quality)
    );

    shader.setFloat(
        uniforms.threshold,
        threshold
    );

    shader.setFloat(
        uniforms.maximumThreshold,
        maximumThreshold
    );

    shader.setFloat(
        uniforms.opacity,
        sanitize(opacity, 0.0f, 1.0f, 0.65f)
    );

    shader.setFloat(
        uniforms.contrast,
        sanitize(contrast, 0.25f, 4.0f, 1.0f)
    );

    shader.setFloat(
        uniforms.brightness,
        sanitize(brightness, 0.0f, 3.0f, 1.0f)
    );

    shader.setFloat(
        uniforms.absorption,
        sanitize(absorption, 0.1f, 20.0f, 4.0f)
    );

    shader.setInt(
        uniforms.layers,
        std::clamp(layers, 2, 8)
    );

    shader.setBool(
        uniforms.lighting,
        lighting
    );

    shader.setBool(
        uniforms.logarithmic,
        logarithmic
    );

    shader.setInt(
        uniforms.sectionPlane,
        std::clamp(
            static_cast<int>(
                settings.crossSection.plane
            ),
            0,
            2
        )
    );

    shader.setFloat(
        uniforms.sectionPosition,
        sanitize(
            settings.crossSection.position,
            -1.0f,
            1.0f,
            0.0f
        )
    );

    shader.setBool(
        uniforms.showContours,
        settings.crossSection.showContours
    );

    shader.setInt(
        uniforms.contourCount,
        std::clamp(
            settings.crossSection.contourCount,
            2,
            32
        )
    );
}

// ============================================================
// RENDER
// ============================================================

void AtomicTotalDensityRenderer4::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const AtomicTotalDensitySettings& settings
) const
{
    if (!isValid())
        return;

    if (
        !std::isfinite(center.x) ||
        !std::isfinite(center.y) ||
        !std::isfinite(center.z)
    )
    {
        return;
    }

    if (!finiteMatrix(viewProjection))
        return;

    if (
        !isPrepared(
            species.species_id,
            settings.quality
        )
    )
    {
        return;
    }

    const auto iterator =
        densityFields.find(
            species.species_id
        );

    if (iterator == densityFields.end())
        return;

    const DensityField& field =
        iterator->second;

    const float determinant =
        glm::determinant(
            viewProjection
        );

    if (
        !std::isfinite(determinant) ||
        determinant == 0.0f
    )
    {
        return;
    }

    const glm::mat4 inverse =
        glm::inverse(viewProjection);

    if (!finiteMatrix(inverse))
        return;

    const bool opaque =
        (
            settings.skin ==
                AtomicTotalDensitySkin::Isosurface
            &&
            settings.isosurface.opacity >= 1.0f
        )
        ||
        (
            settings.skin ==
                AtomicTotalDensitySkin::CrossSection
            &&
            settings.crossSection.opacity >= 1.0f
        );

    DensityRenderState state(opaque);

    shader.bind();

    shader.setMat4(
        uniforms.viewProjection,
        viewProjection
    );

    shader.setMat4(
        uniforms.inverseViewProjection,
        inverse
    );

    shader.setVec3(
        uniforms.center,
        center
    );

    shader.setFloat(
        uniforms.extent,
        field.extent
    );

    shader.setInt(
        uniforms.resolution,
        field.resolution
    );

    shader.setInt(
        uniforms.densityTexture,
        0
    );

    configure(
        species,
        settings
    );

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_3D,
        field.texture
    );

    glBindVertexArray(screenVAO);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        3
    );
}