#include "Interface.h"

// ============================================================
// FRAMEBUFFER VALIDATION
// ============================================================

bool Interface::isValidFramebuffer(
    int width,
    int height
) const noexcept
{
    return
        width >
            SidePanel::EXPANDED_WIDTH +
            PANEL_GAP &&

        height >
            TopPanel::EXPANDED_HEIGHT +
            BottomPanel::EXPANDED_HEIGHT +
            2 * PANEL_GAP;
}

// ============================================================
// INTERFACE LAYOUT
// ============================================================

Interface::Layout Interface::calculateLayout(
    int framebufferWidth,
    int framebufferHeight
) const
{
    Layout layout{};

    if (
        !isValidFramebuffer(
            framebufferWidth,
            framebufferHeight
        )
    )
    {
        return layout;
    }

    const int topHeight =
        topPanel.getHeight();

    const int bottomHeight =
        bottomPanel.getHeight();

    const int sideWidth =
        sidePanel.getWidth();

    // ========================================================
    // TOP PANEL
    // ========================================================

    layout.top = {
        0,
        framebufferHeight - topHeight,
        framebufferWidth,
        topHeight
    };

    // ========================================================
    // BOTTOM PANEL
    // ========================================================

    layout.bottom = {
        0,
        0,
        framebufferWidth,
        bottomHeight
    };

    // ========================================================
    // CENTRAL AVAILABLE AREA
    // ========================================================

    const int centralY =
        bottomHeight + PANEL_GAP;

    const int centralHeight =
        framebufferHeight -
        topHeight -
        bottomHeight -
        2 * PANEL_GAP;

    const int mainWidth =
        framebufferWidth -
        sideWidth -
        PANEL_GAP;

    // ========================================================
    // LEFT SIDE PANEL
    // ========================================================

    if (sidePanel.isOnLeft())
    {
        layout.side = {
            0,
            centralY,
            sideWidth,
            centralHeight
        };

        layout.main = {
            sideWidth + PANEL_GAP,
            centralY,
            mainWidth,
            centralHeight
        };
    }

    // ========================================================
    // RIGHT SIDE PANEL
    // ========================================================

    else
    {
        layout.main = {
            0,
            centralY,
            mainWidth,
            centralHeight
        };

        layout.side = {
            framebufferWidth - sideWidth,
            centralY,
            sideWidth,
            centralHeight
        };
    }

    return layout;
}

// ============================================================
// CONTROL DETECTION
// ============================================================

Control Interface::detectControl(
    const Layout& layout,
    double mouseX,
    double mouseY
) const
{
    // ========================================================
    // TOP PANEL
    // ========================================================

    if (
        layout.top.contains(
            mouseX,
            mouseY
        )
    )
    {
        return topPanel.detectControl(
            layout.top,
            tools,
            mouseX,
            mouseY
        );
    }

    // ========================================================
    // BOTTOM PANEL
    // ========================================================

    if (
        layout.bottom.contains(
            mouseX,
            mouseY
        )
    )
    {
        return bottomPanel.detectControl(
            layout.bottom,
            mainPanel.getScene(),
            mouseX,
            mouseY
        );
    }

    // ========================================================
    // SIDE PANEL VALIDATION
    // ========================================================

    if (
        !layout.side.contains(
            mouseX,
            mouseY
        )
    )
    {
        return Control::None;
    }

    // ========================================================
    // SIDE PANEL TOGGLE
    // ========================================================

    if (
        sidePanel.getToggleRect(
            layout.side
        ).contains(
            mouseX,
            mouseY
        )
    )
    {
        return Control::SideToggle;
    }

    // ========================================================
    // COLLAPSED SIDE PANEL
    // ========================================================

    if (sidePanel.isCollapsed())
    {
        return Control::None;
    }

    // ========================================================
    // SIDE PANEL DRAG HANDLE
    // ========================================================

    if (
        sidePanel.getHandleRect(
            layout.side
        ).contains(
            mouseX,
            mouseY
        )
    )
    {
        return Control::DragHandle;
    }

    // ========================================================
    // ACTIVE TOOL CONTROLS
    // ========================================================

    switch (tools.selected)
    {
        // ----------------------------------------------------
        // GRID SETTINGS
        // ----------------------------------------------------

        case Tool::Grid:
        {
            return gridSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );
        }

        // ----------------------------------------------------
        // ATOMIC VISUALIZATION SETTINGS
        // ----------------------------------------------------

        case Tool::Visualization:
        {
            return visualizationSettings.detectControl(
                layout.side,
                mouseX,
                mouseY
            );
        }

        // ----------------------------------------------------
        // ATOM CREATION AND EDITING
        // ----------------------------------------------------

        case Tool::AddAtom:
        case Tool::EditAtom:
        {
            return atomSettings.detectControl(
            layout.side,
            tools.selected,
            mouseX,
            mouseY
        );
        }

        default:

            return Control::None;
    }
}