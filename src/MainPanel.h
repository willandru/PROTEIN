#pragma once

#include "Panel.h"
#include "Camera.h"
#include "Grid.h"
#include "GridRenderer.h"
#include "AtomicScene.h"
#include "AtomRenderer.h"

class MainPanel
{
public:
    explicit MainPanel(const AtomicCatalog& catalog);

    bool initialize();

    void render(const Rect& bounds) const;

    void rotateCamera(double deltaX, double deltaY);

    void zoomCamera(double offset);

    void resetCamera();

    GridDimensions getGridDimensions() const;

    bool setGridDimensions(const GridDimensions& dimensions);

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

    AtomicScene atomicScene;
    AtomRenderer atomRenderer;

    bool isInsideGrid(const glm::dvec3& position) const;
};