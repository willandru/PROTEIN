#include "MainPanel.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    constexpr double MINIMUM_PICK_RADIUS_PIXELS = 6.0;

    constexpr double NUMERICAL_EPSILON = 1.0e-12;

    bool isFinite(
        const glm::dvec3& value
    ) noexcept
    {
        return std::isfinite(value.x) &&
               std::isfinite(value.y) &&
               std::isfinite(value.z);
    }

    bool isFinite(
        const glm::dvec4& value
    ) noexcept
    {
        return std::isfinite(value.x) &&
               std::isfinite(value.y) &&
               std::isfinite(value.z) &&
               std::isfinite(value.w);
    }

    bool intersectSphere(
        const glm::dvec3& origin,
        const glm::dvec3& direction,
        const glm::dvec3& center,
        double radius,
        double& distance
    ) noexcept
    {
        if (!std::isfinite(radius) || radius <= 0.0)
            return false;

        const glm::dvec3 offset = origin - center;

        const double b = glm::dot(
            offset,
            direction
        );

        const double c =
            glm::dot(offset, offset) -
            radius * radius;

        const double discriminant =
            b * b - c;

        if (discriminant < 0.0 ||
            !std::isfinite(discriminant))
        {
            return false;
        }

        const double root =
            std::sqrt(discriminant);

        const double nearDistance =
            -b - root;

        const double farDistance =
            -b + root;

        if (nearDistance >= 0.0)
        {
            distance = nearDistance;
            return true;
        }

        if (farDistance >= 0.0)
        {
            distance = farDistance;
            return true;
        }

        return false;
    }
}

MainPanel::MainPanel(
    const AtomicCatalog& catalog
)
    : atomicScene(catalog)
{
}

bool MainPanel::initialize(
    const std::string& geometryPath
)
{
    if (initialized)
        return true;

    if (geometryPath.empty())
        return false;

    if (!gridRenderer.initialize(grid))
        return false;

    if (!atomRenderer.initialize(
        atomicScene.getCatalog(),
        geometryPath
    ))
    {
        return false;
    }

    initialized = true;

    return true;
}

void MainPanel::render(
    const Rect& bounds
) const
{
    if (!initialized ||
        bounds.width <= 0 ||
        bounds.height <= 0)
    {
        return;
    }

    GLint previousViewport[4]{};

    GLint previousScissor[4]{};

    glGetIntegerv(
        GL_VIEWPORT,
        previousViewport
    );

    glGetIntegerv(
        GL_SCISSOR_BOX,
        previousScissor
    );

    const GLboolean scissorEnabled =
        glIsEnabled(GL_SCISSOR_TEST);

    glEnable(GL_SCISSOR_TEST);

    glViewport(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height
    );

    glScissor(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height
    );

    glDepthMask(GL_TRUE);

    glClearColor(
        0.075f,
        0.075f,
        0.075f,
        1.0f
    );

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glEnable(GL_DEPTH_TEST);

    glDepthFunc(GL_LEQUAL);

    const float aspect =
        static_cast<float>(bounds.width) /
        static_cast<float>(bounds.height);

    const glm::mat4 viewProjection =
        camera.getProjectionMatrix(aspect) *
        camera.getViewMatrix();

    gridRenderer.render(
        viewProjection,
        gridVisibility
    );

    glEnable(GL_DEPTH_TEST);

    atomRenderer.render(
        atomicScene,
        viewProjection,
        bounds.width,
        bounds.height
    );

    glDepthMask(GL_TRUE);

    glDisable(GL_DEPTH_TEST);

    glViewport(
        previousViewport[0],
        previousViewport[1],
        previousViewport[2],
        previousViewport[3]
    );

    glScissor(
        previousScissor[0],
        previousScissor[1],
        previousScissor[2],
        previousScissor[3]
    );

    if (!scissorEnabled)
        glDisable(GL_SCISSOR_TEST);
}

void MainPanel::rotateCamera(
    double deltaX,
    double deltaY
)
{
    if (!std::isfinite(deltaX) ||
        !std::isfinite(deltaY))
    {
        return;
    }

    camera.rotate(
        deltaX,
        deltaY
    );
}

void MainPanel::panCamera(
    double deltaX,
    double deltaY,
    int viewportHeight
)
{
    if (viewportHeight <= 0 ||
        !std::isfinite(deltaX) ||
        !std::isfinite(deltaY))
    {
        return;
    }

    camera.pan(
        deltaX,
        deltaY,
        viewportHeight
    );
}

void MainPanel::zoomCamera(
    double offset
)
{
    if (!std::isfinite(offset))
        return;

    camera.zoom(offset);
}

void MainPanel::resetCamera()
{
    camera.reset();
}

GridDimensions MainPanel::getGridDimensions() const
{
    return grid.getDimensions();
}

bool MainPanel::isInsideDimensions(
    const glm::dvec3& position,
    const GridDimensions& dimensions
) noexcept
{
    if (!isFinite(position))
        return false;

    const double halfX =
        static_cast<double>(dimensions.x) * 0.5;

    const double halfY =
        static_cast<double>(dimensions.y) * 0.5;

    const double halfZ =
        static_cast<double>(dimensions.z) * 0.5;

    if (!std::isfinite(halfX) ||
        !std::isfinite(halfY) ||
        !std::isfinite(halfZ) ||
        halfX <= 0.0 ||
        halfY <= 0.0 ||
        halfZ <= 0.0)
    {
        return false;
    }

    return std::abs(position.x) <= halfX &&
           std::abs(position.y) <= halfY &&
           std::abs(position.z) <= halfZ;
}

bool MainPanel::isInsideGrid(
    const glm::dvec3& position
) const
{
    return isInsideDimensions(
        position,
        grid.getDimensions()
    );
}

bool MainPanel::setGridDimensions(
    const GridDimensions& dimensions
)
{
    Grid candidate = grid;

    if (!candidate.setDimensions(dimensions))
        return false;

    const GridDimensions accepted =
        candidate.getDimensions();

    const GridDimensions current =
        grid.getDimensions();

    if (current.x == accepted.x &&
        current.y == accepted.y &&
        current.z == accepted.z)
    {
        return true;
    }

    for (const auto& instance :
        atomicScene.getInstances())
    {
        if (!isInsideDimensions(
            instance.position,
            accepted
        ))
        {
            return false;
        }
    }

    if (initialized &&
        !gridRenderer.rebuild(candidate))
    {
        return false;
    }

    grid = candidate;

    return true;
}

GridVisibility MainPanel::getGridVisibility() const
{
    return gridVisibility;
}

void MainPanel::setGridVisibility(
    const GridVisibility& visibility
)
{
    gridVisibility = visibility;
}

bool MainPanel::addAtom(
    int speciesId,
    const glm::dvec3& position
)
{
    if (!isInsideGrid(position))
        return false;

    if (!atomicScene.getCatalog().findById(speciesId))
        return false;

    return atomicScene.addAtom(
        speciesId,
        position
    );
}

bool MainPanel::updateAtom(
    std::uint64_t instanceId,
    int speciesId,
    const glm::dvec3& position
)
{
    if (instanceId == 0)
        return false;

    if (!isInsideGrid(position))
        return false;

    if (!atomicScene.getCatalog().findById(speciesId))
        return false;

    if (!atomicScene.findAtom(instanceId))
        return false;

    return atomicScene.updateAtom(
        instanceId,
        speciesId,
        position
    );
}

bool MainPanel::selectAtomAt(
    const Rect& bounds,
    double mouseX,
    double mouseY
)
{
    if (!initialized ||
        bounds.width <= 0 ||
        bounds.height <= 0 ||
        !std::isfinite(mouseX) ||
        !std::isfinite(mouseY))
    {
        return false;
    }

    if (!bounds.contains(mouseX, mouseY))
        return false;

    const auto& instances =
        atomicScene.getInstances();

    if (instances.empty())
    {
        atomicScene.clearSelection();

        return false;
    }

    const float aspect =
        static_cast<float>(bounds.width) /
        static_cast<float>(bounds.height);

    const glm::dmat4 projection(
        camera.getProjectionMatrix(aspect)
    );

    const glm::dmat4 view(
        camera.getViewMatrix()
    );

    const glm::dmat4 viewProjection =
        projection * view;

    const double determinant =
        glm::determinant(viewProjection);

    if (!std::isfinite(determinant) ||
        determinant == 0.0)
    {
        return false;
    }

    const glm::dmat4 inverse =
        glm::inverse(viewProjection);

    const double x =
        2.0 * (mouseX - bounds.x) /
        static_cast<double>(bounds.width) -
        1.0;

    const double y =
        2.0 * (mouseY - bounds.y) /
        static_cast<double>(bounds.height) -
        1.0;

    glm::dvec4 nearPoint =
        inverse * glm::dvec4(
            x,
            y,
            -1.0,
            1.0
        );

    glm::dvec4 farPoint =
        inverse * glm::dvec4(
            x,
            y,
            1.0,
            1.0
        );

    if (!isFinite(nearPoint) ||
        !isFinite(farPoint) ||
        std::abs(nearPoint.w) <= NUMERICAL_EPSILON ||
        std::abs(farPoint.w) <= NUMERICAL_EPSILON)
    {
        return false;
    }

    nearPoint /= nearPoint.w;

    farPoint /= farPoint.w;

    if (!isFinite(nearPoint) ||
        !isFinite(farPoint))
    {
        return false;
    }

    const glm::dvec3 origin(nearPoint);

    const glm::dvec3 displacement =
        glm::dvec3(farPoint - nearPoint);

    const double rayLength =
        glm::length(displacement);

    if (!std::isfinite(rayLength) ||
        rayLength <= NUMERICAL_EPSILON)
    {
        return false;
    }

    const glm::dvec3 direction =
        displacement / rayLength;

    const double projectionScale =
        std::abs(projection[1][1]);

    if (!std::isfinite(projectionScale) ||
        projectionScale <= NUMERICAL_EPSILON)
    {
        return false;
    }

    const double pixelScale =
        2.0 * MINIMUM_PICK_RADIUS_PIXELS /
        (
            static_cast<double>(bounds.height) *
            projectionScale
        );

    double nearest =
        std::numeric_limits<double>::infinity();

    std::uint64_t selected = 0;

    for (const auto& instance : instances)
    {
        const glm::dvec3& center =
            instance.position;

        if (!isFinite(center))
            continue;

        const glm::dvec4 clip =
            viewProjection *
            glm::dvec4(center, 1.0);

        if (!isFinite(clip) ||
            clip.w <= NUMERICAL_EPSILON)
        {
            continue;
        }

        const double minimumRadius =
            pixelScale * clip.w;

        const double storedRadius =
            static_cast<double>(
                atomRenderer.getRadius(
                    instance.species_id
                )
            );

        if (!std::isfinite(storedRadius) ||
            storedRadius < 0.0)
        {
            continue;
        }

        const double radius =
            std::max(
                storedRadius,
                minimumRadius
            );

        double distance = 0.0;

        if (!intersectSphere(
            origin,
            direction,
            center,
            radius,
            distance
        ))
        {
            continue;
        }

        if (distance > rayLength)
            continue;

        if (distance < nearest)
        {
            nearest = distance;

            selected = instance.instance_id;
        }
    }

    if (selected != 0)
        return atomicScene.selectAtom(selected);

    atomicScene.clearSelection();

    return false;
}

AtomicScene& MainPanel::getScene()
{
    return atomicScene;
}

const AtomicScene& MainPanel::getScene() const
{
    return atomicScene;
}

std::size_t MainPanel::getAtomCount() const
{
    return atomicScene.getInstanceCount();
}

const AtomicRenderSettings&
MainPanel::getAtomicRenderSettings() const
{
    return atomRenderer.getSettings();
}

void MainPanel::setAtomicRenderSettings(
    const AtomicRenderSettings& settings
)
{
    if (!atomRenderer.supportsRenderMode(
        settings.mode
    ))
    {
        return;
    }

    atomRenderer.setSettings(settings);
}