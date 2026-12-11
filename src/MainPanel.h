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

    GridDimensions getGridDimensions() const;

    bool setGridDimensions(
        const GridDimensions& dimensions
    );

    GridVisibility getGridVisibility() const;

    void setGridVisibility(
        const GridVisibility& visibility
    );

    const AtomicRenderSettings&
        getAtomicRenderSettings() const;

    void setAtomicRenderSettings(
        const AtomicRenderSettings& settings
    );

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
    Camera camera;

    Grid grid;

    GridRenderer gridRenderer;

    GridVisibility gridVisibility;

    AtomicScene atomicScene;

    AtomRenderer atomRenderer;

    bool initialized = false;

    bool isInsideGrid(
        const glm::dvec3& position
    ) const;

    static bool isInsideDimensions(
        const glm::dvec3& position,
        const GridDimensions& dimensions
    ) noexcept;
};