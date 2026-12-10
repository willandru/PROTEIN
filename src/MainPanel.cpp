#include "MainPanel.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

MainPanel::MainPanel(
    const AtomicCatalog& catalog
)
    : atomicScene(catalog)
{
}

bool MainPanel::initialize()
{
    return gridRenderer.initialize(grid) &&
           atomRenderer.initialize(atomicScene.getCatalog());
}

void MainPanel::render(const Rect& bounds) const
{
    if (bounds.width <= 0 || bounds.height <= 0)
        return;

    int previousViewport[4];

    glGetIntegerv(GL_VIEWPORT, previousViewport);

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

    float aspect =
        static_cast<float>(bounds.width) /
        bounds.height;

    glm::mat4 viewProjection =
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

    glDisable(GL_DEPTH_TEST);

    glViewport(
        previousViewport[0],
        previousViewport[1],
        previousViewport[2],
        previousViewport[3]
    );
}

void MainPanel::rotateCamera(
    double deltaX,
    double deltaY
)
{
    camera.rotate(deltaX, deltaY);
}

void MainPanel::panCamera(
    double deltaX,
    double deltaY,
    int viewportHeight
)
{
    camera.pan(
        deltaX,
        deltaY,
        viewportHeight
    );
}

void MainPanel::zoomCamera(double offset)
{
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

bool MainPanel::setGridDimensions(
    const GridDimensions& dimensions
)
{
    Grid candidate = grid;

    if (!candidate.setDimensions(dimensions))
        return false;

    for (const auto& instance : atomicScene.getInstances())
    {
        if (std::abs(instance.position.x) > dimensions.x * 0.5 ||
            std::abs(instance.position.y) > dimensions.y * 0.5 ||
            std::abs(instance.position.z) > dimensions.z * 0.5)
            return false;
    }

    GridDimensions current = grid.getDimensions();

    if (current.x == dimensions.x &&
        current.y == dimensions.y &&
        current.z == dimensions.z)
        return true;

    if (!gridRenderer.rebuild(candidate))
        return false;

    grid = candidate;

    return true;
}

bool MainPanel::isInsideGrid(
    const glm::dvec3& position
) const
{
    GridDimensions dimensions = grid.getDimensions();

    return std::isfinite(position.x) &&
           std::isfinite(position.y) &&
           std::isfinite(position.z) &&
           std::abs(position.x) <= dimensions.x * 0.5 &&
           std::abs(position.y) <= dimensions.y * 0.5 &&
           std::abs(position.z) <= dimensions.z * 0.5;
}

bool MainPanel::addAtom(
    int speciesId,
    const glm::dvec3& position
)
{
    return isInsideGrid(position) &&
           atomicScene.addAtom(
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
    return isInsideGrid(position) &&
           atomicScene.updateAtom(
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
    if (!bounds.contains(mouseX, mouseY))
        return false;

    float aspect =
        static_cast<float>(bounds.width) /
        bounds.height;

    glm::mat4 projection =
        camera.getProjectionMatrix(aspect);

    glm::mat4 viewProjection =
        projection * camera.getViewMatrix();

    glm::mat4 inverse =
        glm::inverse(viewProjection);

    float x = static_cast<float>(
        2.0 * (mouseX - bounds.x) /
        bounds.width - 1.0
    );

    float y = static_cast<float>(
        2.0 * (mouseY - bounds.y) /
        bounds.height - 1.0
    );

    glm::vec4 nearPoint =
        inverse * glm::vec4(x, y, -1, 1);

    glm::vec4 farPoint =
        inverse * glm::vec4(x, y, 1, 1);

    nearPoint /= nearPoint.w;
    farPoint /= farPoint.w;

    glm::vec3 origin(nearPoint);

    glm::vec3 direction = glm::normalize(
        glm::vec3(farPoint - nearPoint)
    );

    float nearest =
        std::numeric_limits<float>::max();

    std::uint64_t selected = 0;

    for (const auto& instance : atomicScene.getInstances())
    {
        glm::vec3 center(instance.position);

        glm::vec4 clip =
            viewProjection *
            glm::vec4(center, 1.0f);

        if (clip.w <= 0.0f)
            continue;

        float minimumRadius =
            12.0f * clip.w /
            (
                bounds.height *
                std::abs(projection[1][1])
            );

        float radius = std::max(
            atomRenderer.getRadius(instance.species_id),
            minimumRadius
        );

        glm::vec3 oc = origin - center;

        float b = glm::dot(oc, direction);

        float c =
            glm::dot(oc, oc) - radius * radius;

        float discriminant = b * b - c;

        if (discriminant < 0.0f)
            continue;

        float root = std::sqrt(discriminant);

        float distance = -b - root;

        if (distance < 0.0f)
            distance = -b + root;

        if (distance >= 0.0f &&
            distance < nearest)
        {
            nearest = distance;

            selected = instance.instance_id;
        }
    }

    if (selected)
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
    atomRenderer.setSettings(settings);
}