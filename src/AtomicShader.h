
#pragma once

#include <glm/glm.hpp>

class AtomicShader
{
public:
    struct Parameters
    {
        glm::mat4 model{1.0f};
        glm::vec4 color{1.0f};

        float opacity = 1.0f;
        float pointSize = 1.0f;

        bool pointMode = false;
        bool lighting = false;
        bool usePhase = false;
        bool reverseNormal = false;

        bool contourMode = false;
        float contourWidth = 1.5f;
    };

    AtomicShader() = default;
    ~AtomicShader();

    AtomicShader(const AtomicShader&) = delete;
    AtomicShader& operator=(const AtomicShader&) = delete;

    bool initialize();

    void bind() const noexcept;
    void clear() noexcept;

    bool isValid() const noexcept;

    void setViewProjection(
        const glm::mat4& matrix
    ) const noexcept;

    void apply(
        const Parameters& parameters
    ) const noexcept;

private:
    struct Locations
    {
        int viewProjection = -1;
        int viewOrigin = -1;

        int model = -1;
        int normalMatrix = -1;

        int color = -1;
        int opacity = -1;
        int pointSize = -1;

        int pointMode = -1;
        int lighting = -1;
        int usePhase = -1;
        int reverseNormal = -1;

        int contourMode = -1;
        int contourWidth = -1;
    };

    unsigned int program = 0;

    Locations locations;

    static unsigned int compile(
        unsigned int type,
        const char* source
    );

    void locateUniforms() noexcept;
};
