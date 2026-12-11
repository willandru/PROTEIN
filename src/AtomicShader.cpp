#include "AtomicShader.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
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

        uniform float uPointSize;
        uniform bool uReverseNormal;

        out vec3 vNormal;
        out float vPhase;

        void main()
        {
            vec4 worldPosition =
                uModel * vec4(aPosition, 1.0);

            gl_Position =
                uViewProjection * worldPosition;

            vec3 normal =
                mat3(uModel) * aNormal;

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

        in vec3 vNormal;
        in float vPhase;

        uniform vec4 uColor;
        uniform float uOpacity;

        uniform bool uPointMode;
        uniform bool uLighting;
        uniform bool uUsePhase;

        out vec4 fragmentColor;

        void main()
        {
            vec3 color = uColor.rgb;
            float alpha = uColor.a * uOpacity;

            if (uUsePhase)
            {
                if (vPhase > 0.1)
                    color = vec3(0.18, 0.42, 0.95);

                else if (vPhase < -0.1)
                    color = vec3(0.95, 0.22, 0.20);
            }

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
            else if (uLighting)
            {
                vec3 normal =
                    normalize(vNormal);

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

            fragmentColor =
                vec4(color, alpha);
        }
    )GLSL";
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

    locations.model =
        glGetUniformLocation(
            program,
            "uModel"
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
}

void AtomicShader::bind() const noexcept
{
    glUseProgram(program);
}

void AtomicShader::setViewProjection(
    const glm::mat4& matrix
) const noexcept
{
    glUniformMatrix4fv(
        locations.viewProjection,
        1,
        GL_FALSE,
        glm::value_ptr(matrix)
    );
}

void AtomicShader::apply(
    const Parameters& parameters
) const noexcept
{
    glUniformMatrix4fv(
        locations.model,
        1,
        GL_FALSE,
        glm::value_ptr(parameters.model)
    );

    glUniform4fv(
        locations.color,
        1,
        glm::value_ptr(parameters.color)
    );

    glUniform1f(
        locations.opacity,
        parameters.opacity
    );

    glUniform1f(
        locations.pointSize,
        parameters.pointSize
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