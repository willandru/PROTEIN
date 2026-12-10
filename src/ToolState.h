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
    SelectAtom,
    EditAtom,
    DeleteAtom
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
        selected = Tool::Grid;
    }

    void selectAddAtom()
    {
        selected = Tool::AddAtom;
    }

    void selectAtom()
    {
        selected = Tool::SelectAtom;
    }

    void selectEditAtom()
    {
        selected = Tool::EditAtom;
    }

    void selectDeleteAtom()
    {
        selected = Tool::DeleteAtom;
    }
};