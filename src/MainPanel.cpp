
#include "MainPanel.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

// ============================================================
// INTERNAL UTILITIES
// ============================================================

namespace
{
    constexpr double MINIMUM_PICK_RADIUS_PIXELS = 6.0;
    constexpr double NUMERICAL_EPSILON = 1.0e-12;

    bool isFinite(
        const glm::dvec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    bool isFinite(
        const glm::dvec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    // ========================================================
    // RAY-SPHERE INTERSECTION
    // ========================================================

    bool intersectSphere(
        const glm::dvec3& origin,
        const glm::dvec3& direction,
        const glm::dvec3& center,
        double radius,
        double& distance
    ) noexcept
    {
        if (
            !std::isfinite(radius) ||
            radius <= 0.0
        )
        {
            return false;
        }

        const glm::dvec3 offset =
            origin - center;

        const double b =
            glm::dot(offset, direction);

        const double c =
            glm::dot(offset, offset) -
            radius * radius;

        const double discriminant =
            b * b - c;

        if (
            discriminant < 0.0 ||
            !std::isfinite(discriminant)
        )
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

    // ========================================================
    // OPENGL STATE
    // ========================================================

    class ScopedRenderState
    {
    public:

        ScopedRenderState()
        {
            glGetIntegerv(
                GL_VIEWPORT,
                viewport
            );

            glGetIntegerv(
                GL_SCISSOR_BOX,
                scissor
            );

            glGetIntegerv(
                GL_DEPTH_FUNC,
                &depthFunction
            );

            glGetBooleanv(
                GL_DEPTH_WRITEMASK,
                &depthMask
            );

            glGetFloatv(
                GL_COLOR_CLEAR_VALUE,
                clearColor
            );

            scissorEnabled =
                glIsEnabled(GL_SCISSOR_TEST);

            depthEnabled =
                glIsEnabled(GL_DEPTH_TEST);
        }

        ~ScopedRenderState()
        {
            glViewport(
                viewport[0],
                viewport[1],
                viewport[2],
                viewport[3]
            );

            glScissor(
                scissor[0],
                scissor[1],
                scissor[2],
                scissor[3]
            );

            glDepthFunc(
                static_cast<GLenum>(
                    depthFunction
                )
            );

            glDepthMask(depthMask);

            glClearColor(
                clearColor[0],
                clearColor[1],
                clearColor[2],
                clearColor[3]
            );

            if (scissorEnabled)
                glEnable(GL_SCISSOR_TEST);
            else
                glDisable(GL_SCISSOR_TEST);

            if (depthEnabled)
                glEnable(GL_DEPTH_TEST);
            else
                glDisable(GL_DEPTH_TEST);
        }

        ScopedRenderState(
            const ScopedRenderState&
        ) = delete;

        ScopedRenderState& operator=(
            const ScopedRenderState&
        ) = delete;

    private:

        GLint viewport[4]{};
        GLint scissor[4]{};
        GLint depthFunction = GL_LESS;

        GLfloat clearColor[4]{};

        GLboolean depthMask = GL_TRUE;
        GLboolean scissorEnabled = GL_FALSE;
        GLboolean depthEnabled = GL_FALSE;
    };
}

// ============================================================
// CONSTRUCTOR
// ============================================================

MainPanel::MainPanel(
    const AtomicCatalog& catalog
)
    : atomicScene(catalog)
{
}

// ============================================================
// INITIALIZATION
// ============================================================

bool MainPanel::initialize(
    const std::string& geometryPath
)
{
    if (initialized)
        return true;

    if (geometryPath.empty())
        return false;

    // ========================================================
    // GRID RENDERER
    // ========================================================

    if (!gridRenderer.initialize(grid))
        return false;

    // ========================================================
    // ATOMIC RENDERER
    // ========================================================

    // AtomRenderer::initialize expects:
    // 1. Atomic catalog
    // 2. Font path
    //
    // Geometry is obtained directly from the catalog
    // through OrbitalGeometry::initialize(catalog).

    if (
        !atomRenderer.initialize(
            atomicScene.getCatalog(),
            PROTEIN_FONT_PATH
        )
    )
    {
        return false;
    }

    initialized = true;

    return true;
}

// ============================================================
// MAIN PANEL RENDERING
// ============================================================

void MainPanel::render(
    const Rect& bounds
) const
{
    if (
        !initialized ||
        bounds.width <= 0 ||
        bounds.height <= 0
    )
    {
        return;
    }

    const ScopedRenderState previousState;

    // ========================================================
    // VIEWPORT
    // ========================================================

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

    // ========================================================
    // FRAMEBUFFER
    // ========================================================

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

    // ========================================================
    // CAMERA MATRICES
    // ========================================================

    const float aspect =
        static_cast<float>(bounds.width) /
        static_cast<float>(bounds.height);

    const glm::mat4 projection =
        camera.getProjectionMatrix(aspect);

    const glm::mat4 view =
        camera.getViewMatrix();

    const glm::mat4 viewProjection =
        projection * view;

    // ========================================================
    // GRID
    // ========================================================

    gridRenderer.render(
        viewProjection,
        gridVisibility
    );

    // ========================================================
    // ATOMIC SCENE
    // ========================================================

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    atomRenderer.render(
        atomicScene,
        viewProjection,
        bounds.width,
        bounds.height
    );
}

// ============================================================
// CAMERA ROTATION
// ============================================================

void MainPanel::rotateCamera(
    double deltaX,
    double deltaY
)
{
    if (
        !std::isfinite(deltaX) ||
        !std::isfinite(deltaY)
    )
    {
        return;
    }

    camera.rotate(
        deltaX,
        deltaY
    );
}

// ============================================================
// CAMERA PAN
// ============================================================

void MainPanel::panCamera(
    double deltaX,
    double deltaY,
    int viewportHeight
)
{
    if (
        viewportHeight <= 0 ||
        !std::isfinite(deltaX) ||
        !std::isfinite(deltaY)
    )
    {
        return;
    }

    camera.pan(
        deltaX,
        deltaY,
        viewportHeight
    );
}

// ============================================================
// CAMERA ZOOM
// ============================================================

void MainPanel::zoomCamera(
    double offset
)
{
    if (!std::isfinite(offset))
        return;

    camera.zoom(offset);
}

// ============================================================
// CAMERA RESET
// ============================================================

void MainPanel::resetCamera()
{
    camera.reset();
}

// ============================================================
// GRID DIMENSIONS
// ============================================================

GridDimensions MainPanel::getGridDimensions() const
{
    return grid.getDimensions();
}

// ============================================================
// SPATIAL VALIDATION
// ============================================================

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

    if (
        !std::isfinite(halfX) ||
        !std::isfinite(halfY) ||
        !std::isfinite(halfZ) ||
        halfX <= 0.0 ||
        halfY <= 0.0 ||
        halfZ <= 0.0
    )
    {
        return false;
    }

    return
        std::abs(position.x) <= halfX &&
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

// ============================================================
// GRID UPDATE
// ============================================================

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

    if (
        current.x == accepted.x &&
        current.y == accepted.y &&
        current.z == accepted.z
    )
    {
        return true;
    }

    // Reject dimensions that would leave atomic
    // positions outside the available space.

    for (
        const auto& instance :
        atomicScene.getInstances()
    )
    {
        if (
            !isInsideDimensions(
                instance.position,
                accepted
            )
        )
        {
            return false;
        }
    }

    if (
        initialized &&
        !gridRenderer.rebuild(candidate)
    )
    {
        return false;
    }

    grid = candidate;

    return true;
}

// ============================================================
// GRID VISIBILITY
// ============================================================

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

// ============================================================
// ATOMIC VISUALIZATION SETTINGS
// ============================================================

const AtomicRenderSettings&
MainPanel::getAtomicRenderSettings() const
{
    return atomRenderer.getSettings();
}

void MainPanel::setAtomicRenderSettings(
    const AtomicRenderSettings& settings
)
{
    if (
        !AtomicRenderSettings::isValidMode(
            settings.mode
        )
    )
    {
        return;
    }

    if (
        !atomRenderer.supportsRenderMode(
            settings.mode
        )
    )
    {
        return;
    }

    atomRenderer.setSettings(settings);
}

// ============================================================
// SELECTED ATOMIC SPECIES
// ============================================================

const AtomicSpecies*
MainPanel::getSelectedSpecies() const noexcept
{
    const auto* instance =
        atomicScene.getSelectedAtom();

    if (!instance)
        return nullptr;

    return atomicScene.getCatalog().findById(
        instance->species_id
    );
}

// ============================================================
// ADD ATOM
// ============================================================

bool MainPanel::addAtom(
    int speciesId,
    const glm::dvec3& position
)
{
    if (!isInsideGrid(position))
        return false;

    if (
        !atomicScene.getCatalog().findById(
            speciesId
        )
    )
    {
        return false;
    }

    return atomicScene.addAtom(
        speciesId,
        position
    );
}

// ============================================================
// UPDATE ATOM
// ============================================================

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

    if (
        !atomicScene.getCatalog().findById(
            speciesId
        )
    )
    {
        return false;
    }

    if (!atomicScene.findAtom(instanceId))
        return false;

    return atomicScene.updateAtom(
        instanceId,
        speciesId,
        position
    );
}

// ============================================================
// ATOMIC PICKING
// ============================================================

bool MainPanel::selectAtomAt(
    const Rect& bounds,
    double mouseX,
    double mouseY
)
{
    if (
        !initialized ||
        bounds.width <= 0 ||
        bounds.height <= 0 ||
        !std::isfinite(mouseX) ||
        !std::isfinite(mouseY)
    )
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

    // ========================================================
    // CAMERA MATRICES
    // ========================================================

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

    if (
        !std::isfinite(determinant) ||
        determinant == 0.0
    )
    {
        return false;
    }

    const glm::dmat4 inverse =
        glm::inverse(viewProjection);

    // ========================================================
    // NORMALIZED DEVICE COORDINATES
    // ========================================================

    const double x =
        2.0 *
        (mouseX - bounds.x) /
        static_cast<double>(bounds.width) -
        1.0;

    const double y =
        2.0 *
        (mouseY - bounds.y) /
        static_cast<double>(bounds.height) -
        1.0;

    // ========================================================
    // WORLD-SPACE RAY
    // ========================================================

    glm::dvec4 nearPoint =
        inverse *
        glm::dvec4(x, y, -1.0, 1.0);

    glm::dvec4 farPoint =
        inverse *
        glm::dvec4(x, y, 1.0, 1.0);

    if (
        !isFinite(nearPoint) ||
        !isFinite(farPoint) ||
        std::abs(nearPoint.w) <= NUMERICAL_EPSILON ||
        std::abs(farPoint.w) <= NUMERICAL_EPSILON
    )
    {
        return false;
    }

    nearPoint /= nearPoint.w;
    farPoint /= farPoint.w;

    if (
        !isFinite(nearPoint) ||
        !isFinite(farPoint)
    )
    {
        return false;
    }

    const glm::dvec3 origin(nearPoint);

    const glm::dvec3 displacement =
        glm::dvec3(farPoint - nearPoint);

    const double rayLength =
        glm::length(displacement);

    if (
        !std::isfinite(rayLength) ||
        rayLength <= NUMERICAL_EPSILON
    )
    {
        return false;
    }

    const glm::dvec3 direction =
        displacement / rayLength;

    // ========================================================
    // MINIMUM SCREEN-SPACE PICKING RADIUS
    // ========================================================

    const double projectionScale =
        std::abs(projection[1][1]);

    if (
        !std::isfinite(projectionScale) ||
        projectionScale <= NUMERICAL_EPSILON
    )
    {
        return false;
    }

    const double pixelScale =
        2.0 *
        MINIMUM_PICK_RADIUS_PIXELS /
        (
            static_cast<double>(bounds.height) *
            projectionScale
        );

    // ========================================================
    // NEAREST ATOMIC INTERSECTION
    // ========================================================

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

        if (
            !isFinite(clip) ||
            clip.w <= NUMERICAL_EPSILON
        )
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

        if (
            !std::isfinite(storedRadius) ||
            storedRadius < 0.0
        )
        {
            continue;
        }

        const double radius =
            std::max(
                storedRadius,
                minimumRadius
            );

        double distance = 0.0;

        if (
            !intersectSphere(
                origin,
                direction,
                center,
                radius,
                distance
            )
        )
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

    // ========================================================
    // SCENE SELECTION
    // ========================================================

    if (selected != 0)
    {
        return atomicScene.selectAtom(selected);
    }

    atomicScene.clearSelection();

    return false;
}

// ============================================================
// ATOMIC SCENE ACCESS
// ============================================================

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
