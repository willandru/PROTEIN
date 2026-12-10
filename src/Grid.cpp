#include "Grid.h"

namespace
{
    void addLine(
        std::vector<GridLineVertex>& lines,
        float x1,
        float y1,
        float z1,
        float x2,
        float y2,
        float z2,
        float r,
        float g,
        float b
    )
    {
        lines.push_back({x1, y1, z1, r, g, b});
        lines.push_back({x2, y2, z2, r, g, b});
    }
}

GridDimensions Grid::getDimensions() const
{
    return dimensions;
}

std::size_t Grid::getPointCount() const
{
    return
        static_cast<std::size_t>(dimensions.x + 1) *
        static_cast<std::size_t>(dimensions.y + 1) *
        static_cast<std::size_t>(dimensions.z + 1);
}

bool Grid::isValidDimensions(
    const GridDimensions& value
)
{
    if (value.x < MIN_DIMENSION ||
        value.y < MIN_DIMENSION ||
        value.z < MIN_DIMENSION ||
        value.x > MAX_DIMENSION ||
        value.y > MAX_DIMENSION ||
        value.z > MAX_DIMENSION)
        return false;

    if (value.x % 2 != 0 ||
        value.y % 2 != 0 ||
        value.z % 2 != 0)
        return false;

    const std::size_t count =
        static_cast<std::size_t>(value.x + 1) *
        static_cast<std::size_t>(value.y + 1) *
        static_cast<std::size_t>(value.z + 1);

    return count <= MAX_POINTS;
}

bool Grid::setDimensions(
    const GridDimensions& value
)
{
    if (!isValidDimensions(value))
        return false;

    dimensions = value;

    return true;
}

std::vector<GridVertex> Grid::generatePoints() const
{
    std::vector<GridVertex> points;

    points.reserve(getPointCount());

    const int halfX = dimensions.x / 2;
    const int halfY = dimensions.y / 2;
    const int halfZ = dimensions.z / 2;

    for (int z = -halfZ; z <= halfZ; ++z)
    {
        for (int y = -halfY; y <= halfY; ++y)
        {
            for (int x = -halfX; x <= halfX; ++x)
            {
                points.push_back(
                    {
                        x * SPACING,
                        y * SPACING,
                        z * SPACING
                    }
                );
            }
        }
    }

    return points;
}

std::vector<GridLineVertex> Grid::generateLines() const
{
    std::vector<GridLineVertex> lines;

    const int halfX = dimensions.x / 2;
    const int halfY = dimensions.y / 2;

    const float x = halfX * SPACING;
    const float y = halfY * SPACING;

    for (int i = -halfX; i <= halfX; ++i)
    {
        const float brightness =
            i % 10 == 0 ? 0.30f : 0.17f;

        const float position = i * SPACING;

        addLine(
            lines,
            position, -y, 0.0f,
            position,  y, 0.0f,
            brightness,
            brightness,
            brightness
        );
    }

    for (int i = -halfY; i <= halfY; ++i)
    {
        const float brightness =
            i % 10 == 0 ? 0.30f : 0.17f;

        const float position = i * SPACING;

        addLine(
            lines,
            -x, position, 0.0f,
             x, position, 0.0f,
            brightness,
            brightness,
            brightness
        );
    }

    return lines;
}

std::vector<GridLineVertex> Grid::generateAxes() const
{
    std::vector<GridLineVertex> axes;

    const float x = dimensions.x * SPACING * 0.5f;
    const float y = dimensions.y * SPACING * 0.5f;
    const float z = dimensions.z * SPACING * 0.5f;

    addLine(
        axes,
        -x, 0.0f, 0.0f,
         x, 0.0f, 0.0f,
         1.0f, 0.15f, 0.15f
    );

    addLine(
        axes,
        0.0f, -y, 0.0f,
        0.0f,  y, 0.0f,
        0.15f, 1.0f, 0.15f
    );

    addLine(
        axes,
        0.0f, 0.0f, -z,
        0.0f, 0.0f,  z,
        0.15f, 0.40f, 1.0f
    );

    return axes;
}