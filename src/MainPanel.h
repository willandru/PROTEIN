#pragma once

#include "Panel.h"
#include "Camera.h"
#include "Grid.h"
#include "GridRenderer.h"

class MainPanel
{
public:
    bool initialize();

    void render(
        const Rect& bounds
    ) const;

    void rotateCamera(
        double deltaX,
        double deltaY
    );

    void zoomCamera(double offset);

    void resetCamera();

    GridDimensions getGridDimensions() const;

    bool setGridDimensions(
        const GridDimensions& dimensions
    );

private:
    Camera camera;

    Grid grid;

    GridRenderer renderer;
};