#include "Interface.h"

bool Interface::isValidFramebuffer(
    int width,
    int height
) const
{
    return width >
               SidePanel::EXPANDED_WIDTH + PANEL_GAP &&
           height >
               TopPanel::EXPANDED_HEIGHT +
               BottomPanel::EXPANDED_HEIGHT +
               2 * PANEL_GAP;
}

Interface::Layout Interface::calculateLayout(
    int width,
    int height
) const
{
    Layout layout{};

    const int topHeight = topPanel.getHeight();
    const int bottomHeight = bottomPanel.getHeight();
    const int sideWidth = sidePanel.getWidth();

    const int middleY =
        bottomHeight + PANEL_GAP;

    const int middleHeight =
        height -
        topHeight -
        bottomHeight -
        2 * PANEL_GAP;

    const int mainWidth =
        width - sideWidth - PANEL_GAP;

    layout.top = {
        0,
        height - topHeight,
        width,
        topHeight
    };

    layout.bottom = {
        0,
        0,
        width,
        bottomHeight
    };

    if (sidePanel.isOnLeft())
    {
        layout.side = {
            0,
            middleY,
            sideWidth,
            middleHeight
        };

        layout.main = {
            sideWidth + PANEL_GAP,
            middleY,
            mainWidth,
            middleHeight
        };
    }
    else
    {
        layout.side = {
            width - sideWidth,
            middleY,
            sideWidth,
            middleHeight
        };

        layout.main = {
            0,
            middleY,
            mainWidth,
            middleHeight
        };
    }

    return layout;
}

Control Interface::detectControl(
    const Layout& layout,
    double mouseX,
    double mouseY
) const
{
    if (layout.top.contains(mouseX, mouseY))
    {
        return topPanel.detectControl(
            layout.top,
            tools,
            mouseX,
            mouseY
        );
    }

    if (layout.bottom.contains(mouseX, mouseY))
    {
        return bottomPanel.detectControl(
            layout.bottom,
            mainPanel.getScene(),
            mouseX,
            mouseY
        );
    }

    if (!layout.side.contains(mouseX, mouseY))
        return Control::None;

    if (sidePanel.getToggleRect(layout.side)
        .contains(mouseX, mouseY))
    {
        return Control::SideToggle;
    }

    if (sidePanel.getHandleRect(layout.side)
        .contains(mouseX, mouseY))
    {
        return Control::DragHandle;
    }

    if (sidePanel.isCollapsed())
        return Control::None;

    switch (tools.selected)
    {
        case Tool::Grid:

            return gridSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );

        case Tool::Visualization:

            return visualizationSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );

        case Tool::AddAtom:
        case Tool::EditAtom:

            return atomSettings.detectControl(
                layout.side,
                tools.selected,
                mouseX,
                mouseY
            );

        default:

            return Control::None;
    }
}