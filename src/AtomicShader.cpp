#include "AtomicShader.h"

#include <glad/glad.h>

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

// ============================================================
// LIFECYCLE
// ============================================================

AtomicShader::~AtomicShader()
{
    clear();
}

AtomicShader::AtomicShader(
    AtomicShader&& other
) noexcept
    : program(
        std::exchange(other.program, 0)
      ),
      uniformLocations(
        std::move(other.uniformLocations)
      )
{
    other.uniformLocations.clear();
}

AtomicShader& AtomicShader::operator=(
    AtomicShader&& other
) noexcept
{
    if (this == &other)
        return *this;

    clear();

    program =
        std::exchange(other.program, 0);

    uniformLocations =
        std::move(other.uniformLocations);

    other.uniformLocations.clear();

    return *this;
}

// ============================================================
// SHADER TYPE
// ============================================================

const char* AtomicShader::getShaderTypeName(
    unsigned int type
) noexcept
{
    switch (type)
    {
        case GL_VERTEX_SHADER:
            return "Vertex shader";

        case GL_FRAGMENT_SHADER:
            return "Fragment shader";

        case GL_GEOMETRY_SHADER:
            return "Geometry shader";

        default:
            return "Unknown shader";
    }
}

// ============================================================
// SHADER COMPILATION
// ============================================================

unsigned int AtomicShader::compile(
    unsigned int type,
    const char* source
)
{
    if (!source || source[0] == '\0')
    {
        std::cerr
            << getShaderTypeName(type)
            << ": empty GLSL source.\n";

        return 0;
    }

    const unsigned int shader =
        glCreateShader(type);

    if (shader == 0)
    {
        std::cerr
            << getShaderTypeName(type)
            << ": creation failed.\n";

        return 0;
    }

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

    std::vector<char> message(
        static_cast<std::size_t>(
            std::max(length, 1)
        ),
        '\0'
    );

    glGetShaderInfoLog(
        shader,
        static_cast<int>(message.size()),
        nullptr,
        message.data()
    );

    std::cerr
        << getShaderTypeName(type)
        << " compilation failed:\n"
        << message.data()
        << '\n';

    glDeleteShader(shader);

    return 0;
}

// ============================================================
// PROGRAM LINKING
// ============================================================

bool AtomicShader::link(
    unsigned int shaderProgram
)
{
    if (shaderProgram == 0)
        return false;

    glLinkProgram(shaderProgram);

    int success = GL_FALSE;

    glGetProgramiv(
        shaderProgram,
        GL_LINK_STATUS,
        &success
    );

    if (success == GL_TRUE)
        return true;

    int length = 0;

    glGetProgramiv(
        shaderProgram,
        GL_INFO_LOG_LENGTH,
        &length
    );

    std::vector<char> message(
        static_cast<std::size_t>(
            std::max(length, 1)
        ),
        '\0'
    );

    glGetProgramInfoLog(
        shaderProgram,
        static_cast<int>(message.size()),
        nullptr,
        message.data()
    );

    std::cerr
        << "GLSL program linking failed:\n"
        << message.data()
        << '\n';

    return false;
}

// ============================================================
// PROGRAM INITIALIZATION
// ============================================================

bool AtomicShader::initialize(
    const char* vertexSource,
    const char* fragmentSource,
    const char* geometrySource
)
{
    if (!vertexSource || !fragmentSource)
    {
        std::cerr
            << "Shader initialization failed: "
            << "missing GLSL source.\n";

        return false;
    }

    // Compile the vertex stage.

    const unsigned int vertex =
        compile(
            GL_VERTEX_SHADER,
            vertexSource
        );

    if (vertex == 0)
        return false;

    // Compile the fragment stage.

    const unsigned int fragment =
        compile(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );

    if (fragment == 0)
    {
        glDeleteShader(vertex);

        return false;
    }

    // Compile the optional geometry stage.

    unsigned int geometry = 0;

    if (geometrySource != nullptr)
    {
        geometry =
            compile(
                GL_GEOMETRY_SHADER,
                geometrySource
            );

        if (geometry == 0)
        {
            glDeleteShader(vertex);
            glDeleteShader(fragment);

            return false;
        }
    }

    // Create the new program.

    const unsigned int newProgram =
        glCreateProgram();

    if (newProgram == 0)
    {
        glDeleteShader(vertex);
        glDeleteShader(fragment);

        if (geometry != 0)
            glDeleteShader(geometry);

        std::cerr
            << "GLSL program creation failed.\n";

        return false;
    }

    // Attach compiled stages.

    glAttachShader(newProgram, vertex);
    glAttachShader(newProgram, fragment);

    if (geometry != 0)
        glAttachShader(newProgram, geometry);

    // Link the program.

    const bool linked =
        link(newProgram);

    // Compiled stages are no longer required.

    glDetachShader(newProgram, vertex);
    glDetachShader(newProgram, fragment);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    if (geometry != 0)
    {
        glDetachShader(
            newProgram,
            geometry
        );

        glDeleteShader(geometry);
    }

    if (!linked)
    {
        glDeleteProgram(newProgram);

        return false;
    }

    // Replace the previous program only after
    // successful compilation and linking.

    int currentProgram = 0;

    glGetIntegerv(
        GL_CURRENT_PROGRAM,
        &currentProgram
    );

    const bool replaceActiveProgram =
        program != 0 &&
        static_cast<unsigned int>(
            currentProgram
        ) == program;

    clear();

    program = newProgram;

    if (replaceActiveProgram)
        bind();

    return true;
}

// ============================================================
// PROGRAM STATE
// ============================================================

void AtomicShader::bind() const noexcept
{
    if (program != 0)
        glUseProgram(program);
}

void AtomicShader::unbind() noexcept
{
    glUseProgram(0);
}

bool AtomicShader::isValid() const noexcept
{
    return program != 0;
}

unsigned int AtomicShader::getProgram()
    const noexcept
{
    return program;
}

// ============================================================
// UNIFORM LOCATION CACHE
// ============================================================

int AtomicShader::getUniformLocation(
    const std::string& name
) const
{
    if (program == 0 || name.empty())
        return -1;

    const auto iterator =
        uniformLocations.find(name);

    if (iterator != uniformLocations.end())
        return iterator->second;

    const int location =
        glGetUniformLocation(
            program,
            name.c_str()
        );

    uniformLocations.emplace(
        name,
        location
    );

    return location;
}

// ============================================================
// SCALAR UNIFORMS
// ============================================================

void AtomicShader::setBool(
    int location,
    bool value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform1i(
        location,
        value ? 1 : 0
    );
}

void AtomicShader::setInt(
    int location,
    int value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform1i(
        location,
        value
    );
}

void AtomicShader::setFloat(
    int location,
    float value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform1f(
        location,
        value
    );
}

// ============================================================
// VECTOR UNIFORMS
// ============================================================

void AtomicShader::setVec2(
    int location,
    const glm::vec2& value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform2fv(
        location,
        1,
        glm::value_ptr(value)
    );
}

void AtomicShader::setVec3(
    int location,
    const glm::vec3& value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform3fv(
        location,
        1,
        glm::value_ptr(value)
    );
}

void AtomicShader::setVec4(
    int location,
    const glm::vec4& value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniform4fv(
        location,
        1,
        glm::value_ptr(value)
    );
}

// ============================================================
// MATRIX UNIFORMS
// ============================================================

void AtomicShader::setMat3(
    int location,
    const glm::mat3& value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniformMatrix3fv(
        location,
        1,
        GL_FALSE,
        glm::value_ptr(value)
    );
}

void AtomicShader::setMat4(
    int location,
    const glm::mat4& value
) const noexcept
{
    if (program == 0 || location < 0)
        return;

    glUniformMatrix4fv(
        location,
        1,
        GL_FALSE,
        glm::value_ptr(value)
    );
}

// ============================================================
// RESOURCE CLEANUP
// ============================================================

void AtomicShader::clear() noexcept
{
    if (program != 0)
    {
        int currentProgram = 0;

        glGetIntegerv(
            GL_CURRENT_PROGRAM,
            &currentProgram
        );

        if (
            static_cast<unsigned int>(
                currentProgram
            ) == program
        )
        {
            glUseProgram(0);
        }

        glDeleteProgram(program);

        program = 0;
    }

    uniformLocations.clear();
}