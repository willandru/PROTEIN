#pragma once

enum class ToolCategory
{
    None,
    Space,
    Atoms
};

enum class Tool
{
    None,
    Grid,
    AddAtom,
    EditAtom,
    Visualization
};

struct ToolState
{
    ToolCategory category = ToolCategory::None;

    Tool selected = Tool::None;

    void toggleCategory(ToolCategory value)
    {
        category =
            category == value
            ? ToolCategory::None
            : value;

        selected = Tool::None;
    }

    void toggleSpace()
    {
        toggleCategory(ToolCategory::Space);
    }

    void toggleAtoms()
    {
        toggleCategory(ToolCategory::Atoms);
    }

    void selectGrid()
    {
        category = ToolCategory::Space;
        selected = Tool::Grid;
    }

    void selectAddAtom()
    {
        category = ToolCategory::Atoms;
        selected = Tool::AddAtom;
    }

    void selectEditAtom()
    {
        category = ToolCategory::Atoms;
        selected = Tool::EditAtom;
    }

    void selectVisualization()
    {
        category = ToolCategory::Atoms;
        selected = Tool::Visualization;
    }

    void clearTool()
    {
        selected = Tool::None;
    }
};