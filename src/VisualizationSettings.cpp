#include "VisualizationSettings.h"

#include <algorithm>
#include <cmath>
#include <utility>

void VisualizationSettings::load(
    const AtomicRenderSettings& value
)
{
    settings = value;

    if (!AtomicRenderSettings::isValidMode(settings.mode))
        settings.mode = AtomicRenderMode::AtomicSphere;

    invalidateLayout();
}

const AtomicRenderSettings&
VisualizationSettings::getSettings() const noexcept
{
    return settings;
}

void VisualizationSettings::setSpecies(
    const AtomicSpecies* value
) noexcept
{
    if (species == value)
        return;

    species = value;

    invalidateLayout();
}

bool VisualizationSettings::isVisualizationControl(
    Control control
) noexcept
{
    const int value = static_cast<int>(control);

    return value >= CONTROL_BASE &&
           value < CONTROL_LIMIT;
}

// ============================================================
// LAYOUT CACHE
// ============================================================

void VisualizationSettings::invalidateLayout() noexcept
{
    layoutDirty = true;
}

bool VisualizationSettings::sameBounds(
    const Rect& first,
    const Rect& second
) noexcept
{
    return first.x == second.x &&
           first.y == second.y &&
           first.width == second.width &&
           first.height == second.height;
}

const VisualizationSettings::Layout&
VisualizationSettings::getLayout(
    const Rect& bounds
) const
{
    if (layoutDirty || !sameBounds(bounds, cachedBounds))
    {
        cachedLayout = buildLayout(bounds);
        cachedBounds = bounds;
        layoutDirty = false;
    }

    return cachedLayout;
}

// ============================================================
// COMPLETE LAYOUT
// ============================================================

VisualizationSettings::Layout
VisualizationSettings::buildLayout(
    const Rect& bounds
) const
{
    Layout layout;

    layout.viewport = getViewport(bounds);

    if (layout.viewport.width < 200 ||
        layout.viewport.height <= 0)
    {
        return layout;
    }

    layout.items.reserve(256);

    const int top =
        layout.viewport.y + layout.viewport.height;

    int cursor = top - MARGIN;

    buildRepresentation(layout, cursor);

    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:
            buildSphere(layout, cursor);
            break;

        case AtomicRenderMode::AtomicOrbitals:
            buildOrbitals(layout, cursor);
            break;

        case AtomicRenderMode::ProbabilityCloud:
            buildProbabilityCloud(layout, cursor);
            break;

        case AtomicRenderMode::TotalDensity:
            buildTotalDensity(layout, cursor);
            break;
    }

    addButton(
        layout, cursor,
        "Reset current representation",
        [](auto& value)
        {
            value.resetCurrentMode();
        }
    );

    buildNucleus(layout, cursor);
    buildSelection(layout, cursor);

    addSeparator(layout, cursor);

    addButton(
        layout, cursor,
        "Reset all visualization settings",
        [](auto& value)
        {
            value.reset();
        }
    );

    cursor -= MARGIN;

    layout.contentHeight = top - cursor;

    layout.maximumScroll = std::max(
        0,
        layout.contentHeight - layout.viewport.height
    );

    const int offset = std::clamp(
        scrollOffset,
        0,
        layout.maximumScroll
    );

    for (auto& item : layout.items)
        item.bounds.y += offset;

    return layout;
}

// ============================================================
// INPUT MANAGEMENT
// ============================================================

Control VisualizationSettings::detectControl(
    const Rect& bounds,
    double mouseX,
    double mouseY
) const
{
    lastBounds = bounds;

    const Layout& layout = getLayout(bounds);

    if (!layout.viewport.contains(mouseX, mouseY))
        return Control::None;

    for (const auto& item : layout.items)
    {
        if (item.control == Control::None)
            continue;

        if (!layout.viewport.contains(item.bounds))
            continue;

        if (item.bounds.contains(mouseX, mouseY))
            return item.control;
    }

    return Control::None;
}

bool VisualizationSettings::activate(Control control)
{
    if (!isVisualizationControl(control))
        return false;

    const Layout& layout = getLayout(lastBounds);

    Action action;

    for (const auto& item : layout.items)
    {
        if (item.control != control || !item.action)
            continue;

        if (!layout.viewport.contains(item.bounds))
            return false;

        action = item.action;

        break;
    }

    if (!action)
        return false;

    const AtomicRenderMode previousMode = settings.mode;

    action(settings);

    if (!AtomicRenderSettings::isValidMode(settings.mode))
        settings.mode = AtomicRenderMode::AtomicSphere;

    if (settings.mode != previousMode)
        scrollOffset = 0;

    invalidateLayout();

    const Layout& updated = getLayout(lastBounds);

    const int clampedOffset = std::clamp(
        scrollOffset,
        0,
        updated.maximumScroll
    );

    if (clampedOffset != scrollOffset)
    {
        scrollOffset = clampedOffset;
        invalidateLayout();
    }

    return true;
}

void VisualizationSettings::scroll(
    double offset,
    const Rect& bounds
)
{
    if (!std::isfinite(offset))
        return;

    lastBounds = bounds;

    const Layout& layout = getLayout(bounds);

    const int current = std::clamp(
        scrollOffset,
        0,
        layout.maximumScroll
    );

    const double next =
        static_cast<double>(current) -
        offset * SCROLL_STEP;

    const int updated = static_cast<int>(
        std::round(
            std::clamp(
                next,
                0.0,
                static_cast<double>(layout.maximumScroll)
            )
        )
    );

    if (updated == scrollOffset)
        return;

    scrollOffset = updated;

    invalidateLayout();
}

void VisualizationSettings::resetScroll() noexcept
{
    if (scrollOffset == 0)
        return;

    scrollOffset = 0;

    invalidateLayout();
}