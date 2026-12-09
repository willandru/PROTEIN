#pragma once

enum class ToolCategory
{
    None,
    Space
};

enum class Tool
{
    None,
    Grid
};

struct ToolState
{
    ToolCategory category = ToolCategory::None;

    Tool selected = Tool::None;

    void toggleSpace()
    {
        category =
            category == ToolCategory::Space
            ? ToolCategory::None
            : ToolCategory::Space;
    }

    void selectGrid()
    {
        selected = Tool::Grid;
    }
};