#pragma once

#include <cstddef>
#include <vector>

struct GridDimensions
{
    int x = 10;
    int y = 10;
    int z = 10;
};

struct GridVisibility
{
    bool showAxes = true;
    bool showCenter = true;
    bool showGrid = true;
    bool showPoints = true;
};

struct GridVertex
{
    float x;
    float y;
    float z;
};

struct GridLineVertex
{
    float x;
    float y;
    float z;

    float r;
    float g;
    float b;
};

class Grid
{
public:
    static constexpr float SPACING = 1.0f;

    static constexpr int MIN_DIMENSION = 2;
    static constexpr int MAX_DIMENSION = 200;

    static constexpr std::size_t MAX_POINTS = 2000000;

    GridDimensions getDimensions() const;

    std::size_t getPointCount() const;

    static bool isValidDimensions(
        const GridDimensions& dimensions
    );

    bool setDimensions(
        const GridDimensions& dimensions
    );

    std::vector<GridVertex> generatePoints() const;

    std::vector<GridLineVertex> generateLines() const;

    std::vector<GridLineVertex> generateAxes() const;

private:
    GridDimensions dimensions;
};