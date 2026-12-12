#pragma once

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

class AtomicShader
{
public:
    AtomicShader() = default;
    ~AtomicShader();

    AtomicShader(const AtomicShader&) = delete;

    AtomicShader& operator=(
        const AtomicShader&
    ) = delete;

    AtomicShader(
        AtomicShader&& other
    ) noexcept;

    AtomicShader& operator=(
        AtomicShader&& other
    ) noexcept;

    bool initialize(
        const char* vertexSource,
        const char* fragmentSource,
        const char* geometrySource = nullptr
    );

    void bind() const noexcept;

    static void unbind() noexcept;

    void clear() noexcept;

    bool isValid() const noexcept;

    unsigned int getProgram() const noexcept;

    int getUniformLocation(
        const std::string& name
    ) const;

    // Scalar uniforms.

    void setBool(
        int location,
        bool value
    ) const noexcept;

    void setInt(
        int location,
        int value
    ) const noexcept;

    void setFloat(
        int location,
        float value
    ) const noexcept;

    // Vector uniforms.

    void setVec2(
        int location,
        const glm::vec2& value
    ) const noexcept;

    void setVec3(
        int location,
        const glm::vec3& value
    ) const noexcept;

    void setVec4(
        int location,
        const glm::vec4& value
    ) const noexcept;

    // Matrix uniforms.

    void setMat3(
        int location,
        const glm::mat3& value
    ) const noexcept;

    void setMat4(
        int location,
        const glm::mat4& value
    ) const noexcept;

private:
    unsigned int program = 0;

    mutable std::unordered_map<
        std::string,
        int
    > uniformLocations;

    static unsigned int compile(
        unsigned int type,
        const char* source
    );

    static bool link(
        unsigned int program
    );

    static const char* getShaderTypeName(
        unsigned int type
    ) noexcept;
};