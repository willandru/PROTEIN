#include "MainPanel.h"

#include <glad/glad.h>

bool MainPanel::initialize()
{
    return renderer.initialize(grid);
}

void MainPanel::rotateCamera(
    double deltaX,
    double deltaY)
{
    camera.rotate(deltaX, deltaY);
}

void MainPanel::zoomCamera(double offset)
{
    camera.zoom(offset);
}

void MainPanel::resetCamera()
{
    camera.reset();
}

GridDimensions
MainPanel::getGridDimensions() const
{
    return grid.getDimensions();
}

bool MainPanel::setGridDimensions(
    const GridDimensions& dimensions)
{
    Grid candidate = grid;

    if (!candidate.setDimensions(dimensions))
        return false;

    const GridDimensions current =
        grid.getDimensions();

    if (current.x == dimensions.x &&
        current.y == dimensions.y &&
        current.z == dimensions.z)
    {
        return true;
    }

    if (!renderer.rebuild(candidate))
        return false;

    grid = candidate;

    return true;
}

void MainPanel::render(
    const Rect& bounds) const
{
    if (bounds.width <= 0 ||
        bounds.height <= 0)
    {
        return;
    }

    int previousViewport[4]{};

    glGetIntegerv(
        GL_VIEWPORT,
        previousViewport
    );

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

    const float aspectRatio =
        static_cast<float>(bounds.width)
        / static_cast<float>(bounds.height);

    const glm::mat4 viewProjection =
        camera.getProjectionMatrix(aspectRatio)
        * camera.getViewMatrix();

    renderer.render(viewProjection);

    glDisable(GL_DEPTH_TEST);

    glViewport(
        previousViewport[0],
        previousViewport[1],
        previousViewport[2],
        previousViewport[3]
    );
}