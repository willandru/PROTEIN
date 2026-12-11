
#include "AtomicShader.h"

#include <glad/glad.h>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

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

        uniform float uPointSize;
        uniform bool uReverseNormal;

        out vec3 vWorldPosition;
        out vec3 vNormal;
        out float vPhase;

        void main()
        {
            vec4 worldPosition =
                uModel * vec4(aPosition, 1.0);

            vWorldPosition = worldPosition.xyz;

            gl_Position =
                uViewProjection * worldPosition;

            vec3 normal =
                uNormalMatrix * aNormal;

            float magnitude = length(normal);

            vNormal = magnitude > 0.0
                ? normal / magnitude
                : vec3(0.0, 0.0, 1.0);

            if (uReverseNormal)
                vNormal = -vNormal;

            vPhase = aPhase;

            gl_PointSize = uPointSize;
        }
    )GLSL";

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec3 vWorldPosition;
        in vec3 vNormal;
        in float vPhase;

        uniform vec4 uColor;
        uniform vec4 uViewOrigin;

        uniform float uOpacity;

        uniform bool uPointMode;
        uniform bool uLighting;
        uniform bool uUsePhase;

        uniform bool uContourMode;
        uniform float uContourWidth;

        out vec4 fragmentColor;

        vec3 safeNormalize(vec3 vector)
        {
            float magnitude = length(vector);

            return magnitude > 0.000001
                ? vector / magnitude
                : vec3(0.0, 0.0, 1.0);
        }

        vec3 phaseColor(float phase, vec3 baseColor)
        {
            if (phase > 0.1)
                return vec3(0.18, 0.42, 0.95);

            if (phase < -0.1)
                return vec3(0.95, 0.22, 0.20);

            return baseColor;
        }

        float contourCoverage(vec3 normal)
        {
            vec3 viewDirection =
                safeNormalize(
                    uViewOrigin.xyz -
                    vWorldPosition * uViewOrigin.w
                );

            float facing =
                dot(normal, viewDirection);

            float derivative =
                max(fwidth(facing), 0.00001);

            float width =
                max(uContourWidth, 0.5) *
                derivative;

            float distanceToContour =
                abs(facing);

            return 1.0 - smoothstep(
                max(width - derivative * 0.5, 0.0),
                width + derivative * 0.5,
                distanceToContour
            );
        }

        void main()
        {
            vec3 color = uColor.rgb;

            float alpha =
                clamp(uColor.a * uOpacity, 0.0, 1.0);

            if (uUsePhase)
                color = phaseColor(vPhase, color);

            if (uPointMode)
            {
                vec2 coordinate =
                    gl_PointCoord * 2.0 - 1.0;

                float radius = length(coordinate);

                if (radius >= 1.0)
                    discard;

                float edge =
                    1.0 - smoothstep(
                        0.78,
                        1.0,
                        radius
                    );

                alpha *= edge;

                if (
                    max(
                        color.r,
                        max(color.g, color.b)
                    ) < 0.05
                )
                {
                    float outline =
                        smoothstep(
                            0.58,
                            0.82,
                            radius
                        );

                    color = mix(
                        color,
                        vec3(0.55),
                        outline
                    );
                }
            }
            else
            {
                vec3 normal =
                    safeNormalize(vNormal);

                if (uContourMode)
                {
                    float coverage =
                        contourCoverage(normal);

                    alpha *= coverage;
                }
                else if (uLighting)
                {
                    vec3 lightDirection =
                        normalize(
                            vec3(0.45, 0.65, 1.0)
                        );

                    float diffuse =
                        abs(
                            dot(normal, lightDirection)
                        );

                    float intensity =
                        0.35 + 0.65 * diffuse;

                    color *= intensity;
                }
            }

            if (alpha <= 0.001)
                discard;

            fragmentColor =
                vec4(color, alpha);
        }
    )GLSL";

    glm::mat3 calculateNormalMatrix(
        const glm::mat4& model
    ) noexcept
    {
        const glm::mat3 linear(model);

        const float determinant =
            glm::determinant(linear);

        if (
            !std::isfinite(determinant) ||
            determinant == 0.0f
        )
        {
            return glm::mat3(1.0f);
        }

        return glm::inverseTranspose(linear);
    }

    glm::vec4 calculateViewOrigin(
        const glm::mat4& viewProjection
    ) noexcept
    {
        const float determinant =
            glm::determinant(viewProjection);

        if (
            !std::isfinite(determinant) ||
            determinant == 0.0f
        )
        {
            return glm::vec4(
                0.0f,
                0.0f,
                1.0f,
                0.0f
            );
        }

        glm::vec4 origin =
            glm::inverse(viewProjection) *
            glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);

        const float magnitude =
            std::max({
                std::abs(origin.x),
                std::abs(origin.y),
                std::abs(origin.z),
                std::abs(origin.w)
            });

        if (
            !std::isfinite(magnitude) ||
            magnitude == 0.0f
        )
        {
            return glm::vec4(
                0.0f,
                0.0f,
                1.0f,
                0.0f
            );
        }

        return origin / magnitude;
    }

    float finiteOr(
        float value,
        float fallback
    ) noexcept
    {
        return std::isfinite(value)
            ? value
            : fallback;
    }
}

AtomicShader::~AtomicShader()
{
    clear();
}

unsigned int AtomicShader::compile(
    unsigned int type,
    const char* source
)
{
    const unsigned int shader =
        glCreateShader(type);

    if (!shader)
        return 0;

    glShaderSource(
        shader,
        1,
        &source,
        nullptr
    );

    glCompileShader(shader);

    int success = GL_FALSE;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (success == GL_TRUE)
        return shader;

    int length = 0;

    glGetShaderiv(
        shader,
        GL_INFO_LOG_LENGTH,
        &length
    );

    std::string message(
        static_cast<std::size_t>(
            std::max(length, 1)
        ),
        '\0'
    );

    glGetShaderInfoLog(
        shader,
        length,
        nullptr,
        message.data()
    );

    std::cerr
        << "Atomic shader compilation failed:\n"
        << message
        << '\n';

    glDeleteShader(shader);

    return 0;
}

bool AtomicShader::initialize()
{
    clear();

    const unsigned int vertex =
        compile(
            GL_VERTEX_SHADER,
            VERTEX_SHADER
        );

    if (!vertex)
        return false;

    const unsigned int fragment =
        compile(
            GL_FRAGMENT_SHADER,
            FRAGMENT_SHADER
        );

    if (!fragment)
    {
        glDeleteShader(vertex);
        return false;
    }

    program = glCreateProgram();

    if (!program)
    {
        glDeleteShader(vertex);
        glDeleteShader(fragment);

        return false;
    }

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);

    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    int success = GL_FALSE;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (success != GL_TRUE)
    {
        int length = 0;

        glGetProgramiv(
            program,
            GL_INFO_LOG_LENGTH,
            &length
        );

        std::string message(
            static_cast<std::size_t>(
                std::max(length, 1)
            ),
            '\0'
        );

        glGetProgramInfoLog(
            program,
            length,
            nullptr,
            message.data()
        );

        std::cerr
            << "Atomic shader linking failed:\n"
            << message
            << '\n';

        clear();

        return false;
    }

    locateUniforms();

    return true;
}

void AtomicShader::locateUniforms() noexcept
{
    locations.viewProjection =
        glGetUniformLocation(
            program,
            "uViewProjection"
        );

    locations.viewOrigin =
        glGetUniformLocation(
            program,
            "uViewOrigin"
        );

    locations.model =
        glGetUniformLocation(
            program,
            "uModel"
        );

    locations.normalMatrix =
        glGetUniformLocation(
            program,
            "uNormalMatrix"
        );

    locations.color =
        glGetUniformLocation(
            program,
            "uColor"
        );

    locations.opacity =
        glGetUniformLocation(
            program,
            "uOpacity"
        );

    locations.pointSize =
        glGetUniformLocation(
            program,
            "uPointSize"
        );

    locations.pointMode =
        glGetUniformLocation(
            program,
            "uPointMode"
        );

    locations.lighting =
        glGetUniformLocation(
            program,
            "uLighting"
        );

    locations.usePhase =
        glGetUniformLocation(
            program,
            "uUsePhase"
        );

    locations.reverseNormal =
        glGetUniformLocation(
            program,
            "uReverseNormal"
        );

    locations.contourMode =
        glGetUniformLocation(
            program,
            "uContourMode"
        );

    locations.contourWidth =
        glGetUniformLocation(
            program,
            "uContourWidth"
        );
}

void AtomicShader::bind() const noexcept
{
    glUseProgram(program);
}

void AtomicShader::setViewProjection(
    const glm::mat4& matrix
) const noexcept
{
    if (!isValid())
        return;

    const glm::vec4 viewOrigin =
        calculateViewOrigin(matrix);

    glUniformMatrix4fv(
        locations.viewProjection,
        1,
        GL_FALSE,
        glm::value_ptr(matrix)
    );

    glUniform4fv(
        locations.viewOrigin,
        1,
        glm::value_ptr(viewOrigin)
    );
}

void AtomicShader::apply(
    const Parameters& parameters
) const noexcept
{
    if (!isValid())
        return;

    const glm::mat3 normalMatrix =
        calculateNormalMatrix(
            parameters.model
        );

    glUniformMatrix4fv(
        locations.model,
        1,
        GL_FALSE,
        glm::value_ptr(parameters.model)
    );

    glUniformMatrix3fv(
        locations.normalMatrix,
        1,
        GL_FALSE,
        glm::value_ptr(normalMatrix)
    );

    glUniform4fv(
        locations.color,
        1,
        glm::value_ptr(parameters.color)
    );

    glUniform1f(
        locations.opacity,
        std::clamp(
            finiteOr(parameters.opacity, 1.0f),
            0.0f,
            1.0f
        )
    );

    glUniform1f(
        locations.pointSize,
        std::max(
            finiteOr(parameters.pointSize, 1.0f),
            1.0f
        )
    );

    glUniform1i(
        locations.pointMode,
        parameters.pointMode
    );

    glUniform1i(
        locations.lighting,
        parameters.lighting
    );

    glUniform1i(
        locations.usePhase,
        parameters.usePhase
    );

    glUniform1i(
        locations.reverseNormal,
        parameters.reverseNormal
    );

    glUniform1i(
        locations.contourMode,
        parameters.contourMode
    );

    glUniform1f(
        locations.contourWidth,
        std::clamp(
            finiteOr(parameters.contourWidth, 1.5f),
            0.5f,
            8.0f
        )
    );
}

void AtomicShader::clear() noexcept
{
    if (program)
        glDeleteProgram(program);

    program = 0;

    locations = Locations{};
}

bool AtomicShader::isValid() const noexcept
{
    return program != 0;
}
