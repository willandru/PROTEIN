#include "AtomSettings.h"

#include <algorithm>

namespace
{
    constexpr int HEADER_HEIGHT = 32;
    constexpr int MARGIN = 16;
    constexpr int FOOTER_HEIGHT = 72;

    Rect makeRect(
        int x,
        int y,
        int width,
        int height
    )
    {
        return {
            x,
            y,
            std::max(0, width),
            std::max(0, height)
        };
    }
}

AtomSettings::Layout AtomSettings::buildLayout(
    const Rect& bounds
)
{
    Layout layout{};

    layout.clip = makeRect(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height - HEADER_HEIGHT
    );

    if (layout.clip.width < 150 ||
        layout.clip.height < FOOTER_HEIGHT)
    {
        return layout;
    }

    const int left = bounds.x + MARGIN;
    const int width = bounds.width - 2 * MARGIN;

    const int top =
        layout.clip.y + layout.clip.height;

    const int footerTop =
        bounds.y + FOOTER_HEIGHT;

    layout.footer = makeRect(
        left,
        bounds.y + 8,
        width,
        FOOTER_HEIGHT - 16
    );

    layout.status = makeRect(
        left,
        bounds.y + 8,
        width,
        18
    );

    layout.action = makeRect(
        left,
        bounds.y + 30,
        width,
        34
    );

    int cursor = top - 4;

    const auto row = [&](int height, int spacing = 0)
    {
        cursor -= height;

        const Rect rect = makeRect(
            left, cursor, width, height
        );

        cursor -= spacing;

        return rect;
    };

    // Shared header.

    layout.title = row(24, 6);
    layout.identity = row(96, 10);

    const Rect tabRow = row(32, 6);

    constexpr int tabGap = 4;

    const int tabWidth =
        (width - tabGap) / 2;

    for (int i = 0; i < 2; ++i)
    {
        layout.tabs[i] = makeRect(
            left + i * (tabWidth + tabGap),
            tabRow.y,
            tabWidth,
            tabRow.height
        );
    }

    layout.speciesLabel = row(20, 4);

    const Rect speciesRow = row(30, 10);

    layout.previous = makeRect(
        left,
        speciesRow.y,
        30,
        30
    );

    layout.next = makeRect(
        left + width - 30,
        speciesRow.y,
        30,
        30
    );

    layout.species = makeRect(
        left + 36,
        speciesRow.y,
        width - 72,
        30
    );

    const int headerBottom =
        std::max(cursor, footerTop);

    layout.header = makeRect(
        left,
        headerBottom,
        width,
        top - headerBottom
    );

    // Shared content region.

    layout.content = makeRect(
        left,
        footerTop,
        width,
        cursor - footerTop
    );

    layout.electronic = layout.content;

    // Edit tab.

    layout.positionLabel = row(22, 6);

    for (int i = 0; i < 3; ++i)
    {
        const Rect coordinateRow = row(30, 6);

        layout.coordinateLabels[i] = makeRect(
            left,
            coordinateRow.y,
            22,
            30
        );

        layout.decrease[i] = makeRect(
            left + 26,
            coordinateRow.y,
            30,
            30
        );

        layout.fields[i] = makeRect(
            left + 62,
            coordinateRow.y,
            width - 98,
            30
        );

        layout.increase[i] = makeRect(
            left + width - 30,
            coordinateRow.y,
            30,
            30
        );
    }

    cursor -= 4;

    layout.stepLabel = row(20, 4);

    const Rect stepRow = row(30, 10);

    constexpr int stepGap = 4;

    const int stepWidth =
        (width - 3 * stepGap) / 4;

    for (int i = 0; i < 4; ++i)
    {
        layout.steps[i] = makeRect(
            left + i * (stepWidth + stepGap),
            stepRow.y,
            stepWidth,
            stepRow.height
        );
    }

    layout.reset = row(30, 12);

    // Remaining space for the static shell diagram.

    layout.shells = makeRect(
        left,
        footerTop + 4,
        width,
        cursor - footerTop - 4
    );

    return layout;
}

Control AtomSettings::detectControl(
    const Rect& bounds,
    Tool tool,
    double mouseX,
    double mouseY
) const
{
    if (tool != Tool::AddAtom &&
        tool != Tool::EditAtom)
    {
        return Control::None;
    }

    if (tool == Tool::EditAtom && editingId == 0)
        return Control::None;

    const Layout layout = buildLayout(bounds);

    if (!layout.clip.contains(mouseX, mouseY))
        return Control::None;

    const auto contains = [&](
        const Rect& region,
        const Rect& control
    )
    {
        return region.contains(control) &&
               control.contains(mouseX, mouseY);
    };

    // Shared action.

    if (contains(layout.footer, layout.action))
    {
        return tool == Tool::EditAtom
            ? Control::AtomApply
            : Control::AtomAdd;
    }

    // Shared tabs.

    if (contains(layout.header, layout.tabs[0]))
        return Control::AtomEditTab;

    if (contains(layout.header, layout.tabs[1]))
        return Control::AtomElectronicTab;

    // Shared species selector.

    if (contains(layout.header, layout.previous))
        return Control::AtomPrevious;

    if (contains(layout.header, layout.next))
        return Control::AtomNext;

    if (contains(layout.header, layout.species))
        return Control::AtomSpecies;

    // Electronic tab has no position controls.

    if (activeTab != Tab::Edit)
        return Control::None;

    for (int i = 0; i < 3; ++i)
    {
        if (contains(layout.content, layout.fields[i]))
            return coordinateControls[i];

        if (contains(layout.content, layout.decrease[i]))
            return decreaseControls[i];

        if (contains(layout.content, layout.increase[i]))
            return increaseControls[i];
    }

    for (int i = 0; i < 4; ++i)
    {
        if (contains(layout.content, layout.steps[i]))
            return stepControls[i];
    }

    if (contains(layout.content, layout.reset))
        return Control::AtomResetPosition;

    return Control::None;
}