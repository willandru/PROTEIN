#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera() = default;

    void rotate(
        double deltaX,
        double deltaY
    );

    void pan(
        double deltaX,
        double deltaY,
        int viewportHeight
    );

    void zoom(double offset);

    void reset();

    glm::vec3 getPosition() const;

    glm::mat4 getViewMatrix() const;

    glm::mat4 getProjectionMatrix(
        float aspectRatio
    ) const;

private:
    static constexpr float INITIAL_DISTANCE = 22.0f;
    static constexpr float INITIAL_AZIMUTH = 45.0f;
    static constexpr float INITIAL_ELEVATION = 30.0f;

    glm::vec3 target{0.0f, 0.0f, 0.0f};

    float distance = INITIAL_DISTANCE;
    float azimuth = INITIAL_AZIMUTH;
    float elevation = INITIAL_ELEVATION;

    float fieldOfView = 45.0f;

    float rotationSensitivity = 0.25f;
    float zoomSensitivity = 0.12f;

    float minimumDistance = 0.5f;
    float maximumDistance = 2000.0f;
};