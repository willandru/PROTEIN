#pragma once

#include "Panel.h"
#include "Camera.h"
#include "Grid.h"
#include "GridRenderer.h"
#include "AtomicScene.h"
#include "AtomRenderer.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

class MainPanel
{
public:

    explicit MainPanel(
        const AtomicCatalog& catalog
    );

    bool initialize(
        const std::string& geometryPath =
            "py/data/atomic_geometry.bin"
    );

    void render(
        const Rect& bounds
    ) const;

    // ========================================================
    // CAMERA
    // ========================================================

    void rotateCamera(
        double deltaX,
        double deltaY
    );

    void panCamera(
        double deltaX,
        double deltaY,
        int viewportHeight
    );

    void zoomCamera(
        double offset
    );

    void resetCamera();

    // ========================================================
    // GRID
    // ========================================================

    GridDimensions getGridDimensions() const;

    bool setGridDimensions(
        const GridDimensions& dimensions
    );

    GridVisibility getGridVisibility() const;

    void setGridVisibility(
        const GridVisibility& visibility
    );

    // ========================================================
    // ATOMIC VISUALIZATION
    // ========================================================

    const AtomicRenderSettings&
        getAtomicRenderSettings() const;

    void setAtomicRenderSettings(
        const AtomicRenderSettings& settings
    );

    const AtomicSpecies*
        getSelectedSpecies() const noexcept;

    // ========================================================
    // ATOMIC SCENE
    // ========================================================

    bool addAtom(
        int speciesId,
        const glm::dvec3& position
    );

    bool updateAtom(
        std::uint64_t instanceId,
        int speciesId,
        const glm::dvec3& position
    );

    bool selectAtomAt(
        const Rect& bounds,
        double mouseX,
        double mouseY
    );

    AtomicScene& getScene();

    const AtomicScene& getScene() const;

    std::size_t getAtomCount() const;

private:

    // ========================================================
    // CAMERA
    // ========================================================

    Camera camera;

    // ========================================================
    // GRID
    // ========================================================

    Grid grid;

    GridRenderer gridRenderer;

    GridVisibility gridVisibility;

    // ========================================================
    // ATOMIC SCENE
    // ========================================================

    AtomicScene atomicScene;

    AtomRenderer atomRenderer;

    bool initialized = false;

    // ========================================================
    // SPATIAL VALIDATION
    // ========================================================

    bool isInsideGrid(
        const glm::dvec3& position
    ) const;

    static bool isInsideDimensions(
        const glm::dvec3& position,
        const GridDimensions& dimensions
    ) noexcept;
};