#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

void Camera::rotate(
    double deltaX,
    double deltaY
)
{
    azimuth -=
        static_cast<float>(deltaX) *
        rotationSensitivity;

    elevation -=
        static_cast<float>(deltaY) *
        rotationSensitivity;

    azimuth = std::fmod(azimuth, 360.0f);

    elevation = std::clamp(
        elevation,
        -89.0f,
        89.0f
    );
}

void Camera::pan(
    double deltaX,
    double deltaY,
    int viewportHeight
)
{
    if (viewportHeight <= 0)
        return;

    glm::vec3 forward = glm::normalize(
        target - getPosition()
    );

    glm::vec3 worldUp(
        0.0f,
        0.0f,
        1.0f
    );

    glm::vec3 right = glm::normalize(
        glm::cross(forward, worldUp)
    );

    glm::vec3 up = glm::normalize(
        glm::cross(right, forward)
    );

    float scale =
        2.0f * distance *
        std::tan(
            glm::radians(fieldOfView) * 0.5f
        ) /
        static_cast<float>(viewportHeight);

    target +=
        -right * static_cast<float>(deltaX) * scale +
         up * static_cast<float>(deltaY) * scale;
}

void Camera::zoom(double offset)
{
    distance *= std::exp(
        -static_cast<float>(offset) *
        zoomSensitivity
    );

    distance = std::clamp(
        distance,
        minimumDistance,
        maximumDistance
    );
}

void Camera::reset()
{
    target = glm::vec3(0.0f);

    distance = INITIAL_DISTANCE;
    azimuth = INITIAL_AZIMUTH;
    elevation = INITIAL_ELEVATION;
}

glm::vec3 Camera::getPosition() const
{
    const float a = glm::radians(azimuth);
    const float e = glm::radians(elevation);

    return target + glm::vec3(
        distance * std::cos(e) * std::cos(a),
        distance * std::cos(e) * std::sin(a),
        distance * std::sin(e)
    );
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(
        getPosition(),
        target,
        glm::vec3(0.0f, 0.0f, 1.0f)
    );
}

glm::mat4 Camera::getProjectionMatrix(
    float aspectRatio
) const
{
    return glm::perspective(
        glm::radians(fieldOfView),
        std::max(aspectRatio, 0.001f),
        0.05f,
        5000.0f
    );
}