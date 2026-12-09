#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera() = default;

    void rotate(double deltaX, double deltaY);

    void zoom(double offset);

    void reset();

    glm::vec3 getPosition() const;

    glm::mat4 getViewMatrix() const;

    glm::mat4 getProjectionMatrix(
        float aspectRatio
    ) const;

private:
    glm::vec3 target{0.0f, 0.0f, 0.0f};

    float distance = 220.0f;
    float azimuth = 45.0f;
    float elevation = 30.0f;

    float fieldOfView = 45.0f;

    float rotationSensitivity = 0.25f;
    float zoomSensitivity = 0.12f;

    float minimumDistance = 0.5f;
    float maximumDistance = 2000.0f;
};