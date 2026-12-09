#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

void Camera::rotate(
    double deltaX,
    double deltaY)
{
    azimuth -=
        static_cast<float>(deltaX)
        * rotationSensitivity;

    elevation -=
        static_cast<float>(deltaY)
        * rotationSensitivity;

    azimuth = std::fmod(azimuth, 360.0f);

    elevation = std::clamp(
        elevation,
        -89.0f,
        89.0f
    );
}

void Camera::zoom(double offset)
{
    distance *= std::exp(
        -static_cast<float>(offset)
        * zoomSensitivity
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

    distance = 220.0f;
    azimuth = 45.0f;
    elevation = 30.0f;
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
    float aspectRatio) const
{
    return glm::perspective(
        glm::radians(fieldOfView),
        std::max(aspectRatio, 0.001f),
        0.05f,
        5000.0f
    );
}