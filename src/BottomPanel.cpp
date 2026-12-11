#include "BottomPanel.h"

#include <glad/glad.h>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <array>
#include <string>

namespace
{
    std::string formatCoordinate(double value)
    {
        std::ostringstream stream;

        stream << std::fixed
               << std::setprecision(3)
               << value;

        return stream.str();
    }
}

int BottomPanel::getHeight() const
{
    return collapsed ? COLLAPSED_SIZE : EXPANDED_HEIGHT;
}

bool BottomPanel::isCollapsed() const
{
    return collapsed;
}

void BottomPanel::toggle()
{
    collapsed = !collapsed;
}

Rect BottomPanel::getToggleRect(const Rect& bounds) const
{
    return {
        bounds.centerX() - BUTTON_SIZE / 2,
        bounds.y + bounds.height - BUTTON_SIZE - BUTTON_MARGIN,
        BUTTON_SIZE,
        BUTTON_SIZE
    };
}

Rect BottomPanel::getDeleteRect(const Rect& bounds) const
{
    return {
        bounds.x + bounds.width - 94,
        bounds.y + bounds.height - 29,
        80,
        24
    };
}

int BottomPanel::getVisibleRows(const Rect& bounds) const
{
    return std::max(0, (bounds.height - 64) / ROW_HEIGHT);
}

Rect BottomPanel::getRowRect(
    const Rect& bounds,
    int index
) const
{
    return {
        bounds.x + 8,
        bounds.y + bounds.height - 64 -
            (index + 1) * ROW_HEIGHT,
        bounds.width - 16,
        ROW_HEIGHT - 1
    };
}

std::uint64_t BottomPanel::getRowInstance(
    const Rect& bounds,
    const AtomicScene& scene,
    double mouseX,
    double mouseY
) const
{
    if (collapsed)
        return 0;

    const auto& instances = scene.getInstances();

    for (int row = 0; row < getVisibleRows(bounds); ++row)
    {
        std::size_t index = firstRow + row;

        if (index >= instances.size())
            break;

        if (getRowRect(bounds, row).contains(mouseX, mouseY))
            return instances[index].instance_id;
    }

    return 0;
}

Control BottomPanel::detectControl(
    const Rect& bounds,
    const AtomicScene& scene,
    double mouseX,
    double mouseY
) const
{
    if (getToggleRect(bounds).contains(mouseX, mouseY))
        return Control::BottomToggle;

    if (collapsed)
        return Control::None;

    if (scene.getSelectedAtom() &&
        getDeleteRect(bounds).contains(mouseX, mouseY))
    {
        return Control::SceneDelete;
    }

    if (getRowInstance(bounds, scene, mouseX, mouseY))
        return Control::SceneRow;

    return Control::None;
}

void BottomPanel::scroll(
    double offset,
    const Rect& bounds,
    const AtomicScene& scene
)
{
    int visible = getVisibleRows(bounds);

    if (visible <= 0)
        return;

    int maximum = std::max(
        0,
        static_cast<int>(scene.getInstanceCount()) - visible
    );

    int next = static_cast<int>(firstRow) -
        (offset > 0.0 ? 1 : offset < 0.0 ? -1 : 0);

    firstRow = static_cast<std::size_t>(
        std::clamp(next, 0, maximum)
    );
}

void BottomPanel::revealSelected(
    const Rect& bounds,
    const AtomicScene& scene
)
{
    int visible = getVisibleRows(bounds);

    if (visible <= 0)
        return;

    const auto& instances = scene.getInstances();

    std::size_t maximum =
        instances.size() > static_cast<std::size_t>(visible)
        ? instances.size() - visible
        : 0;

    firstRow = std::min(firstRow, maximum);

    for (std::size_t i = 0; i < instances.size(); ++i)
    {
        if (instances[i].instance_id != scene.getSelectedId())
            continue;

        if (i < firstRow)
            firstRow = i;

        if (i >= firstRow + visible)
            firstRow = i - visible + 1;

        break;
    }
}

void BottomPanel::render(
    const Rect& bounds,
    const ControlState& controls,
    const AtomicScene& scene,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    Panel::renderRectangle(
        bounds,
        0.10f,
        0.10f,
        0.10f
    );

    Panel::renderToggleButton(
        getToggleRect(bounds),
        Control::BottomToggle,
        collapsed ? Direction::Up : Direction::Down,
        controls
    );

    if (collapsed)
        return;

    auto draw = [&](
        const std::string& value,
        const Rect& clip,
        float x,
        float y,
        float size,
        float r = 0.85f,
        float g = 0.85f,
        float b = 0.85f
    )
    {
        glScissor(
            clip.x,
            clip.y,
            clip.width,
            clip.height
        );

        text.render(
            value,
            x,
            y,
            size,
            framebufferWidth,
            framebufferHeight,
            r,
            g,
            b
        );
    };

    int top = bounds.y + bounds.height;

    draw(
        "ATOMIC SCENE | " +
            std::to_string(scene.getInstanceCount()) +
            " atoms",
        bounds,
        bounds.x + 12.0f,
        top - 23.0f,
        20.0f
    );

    const Rect deleteRect = getDeleteRect(bounds);

    bool enabled = scene.getSelectedAtom() != nullptr;

    float brightness =
        !enabled ? 0.14f :
        controls.pressed == Control::SceneDelete ? 0.40f :
        controls.hovered == Control::SceneDelete ? 0.35f :
        0.22f;

    Panel::renderRectangle(
        deleteRect,
        brightness,
        brightness,
        brightness
    );

    draw(
        "Delete",
        deleteRect,
        deleteRect.centerX() -
            text.measure("Delete", 17.0f) * 0.5f,
        deleteRect.y + 5.0f,
        17.0f,
        enabled ? 0.9f : 0.4f,
        enabled ? 0.9f : 0.4f,
        enabled ? 0.9f : 0.4f
    );

    const std::array<std::string, 10> headers =
    {
        "ID",
        "Species",
        "Name",
        "P",
        "N",
        "E",
        "Charge",
        "X (A)",
        "Y (A)",
        "Z (A)"
    };

    const std::array<float, 11> fractions =
    {
        0.0f,
        0.06f,
        0.14f,
        0.36f,
        0.41f,
        0.46f,
        0.51f,
        0.58f,
        0.72f,
        0.86f,
        1.0f
    };

    int usableWidth = bounds.width - 16;

    auto cell = [&](int column, int y, int height)
    {
        int left = bounds.x + 8 +
            static_cast<int>(
                usableWidth * fractions[column]
            );

        int right = bounds.x + 8 +
            static_cast<int>(
                usableWidth * fractions[column + 1]
            );

        return Rect{
            left,
            y,
            right - left,
            height
        };
    };

    for (int i = 0; i < 10; ++i)
    {
        Rect rect = cell(i, top - 60, 25);

        Panel::renderRectangle(
            rect,
            0.18f,
            0.18f,
            0.18f
        );

        draw(
            headers[i],
            rect,
            rect.x + 5.0f,
            rect.y + 5.0f,
            17.0f
        );
    }

    const auto& instances = scene.getInstances();

    for (int row = 0; row < getVisibleRows(bounds); ++row)
    {
        std::size_t index = firstRow + row;

        if (index >= instances.size())
            break;

        const auto& instance = instances[index];

        const auto* species =
            scene.getCatalog().findById(instance.species_id);

        if (!species)
            continue;

        bool selected =
            instance.instance_id == scene.getSelectedId();

        Rect rowRect = getRowRect(bounds, row);

        if (selected)
        {
            Panel::renderRectangle(
                rowRect,
                0.30f,
                0.26f,
                0.13f
            );
        }
        else
        {
            float background = row % 2 ? 0.14f : 0.12f;

            Panel::renderRectangle(
                rowRect,
                background,
                background,
                background
            );
        }

        const std::array<std::string, 10> values =
        {
            std::to_string(instance.instance_id),
            std::to_string(instance.species_id),
            species->name,
            std::to_string(species->protons),
            std::to_string(species->neutrons),
            std::to_string(species->electrons),
            std::to_string(species->charge()),
            formatCoordinate(instance.position.x),
            formatCoordinate(instance.position.y),
            formatCoordinate(instance.position.z)
        };

        for (int column = 0; column < 10; ++column)
        {
            Rect rect = cell(
                column,
                rowRect.y,
                rowRect.height
            );

            draw(
                values[column],
                rect,
                rect.x + 5.0f,
                rect.y + 6.0f,
                17.0f,
                selected ? 1.0f : 0.85f,
                0.85f,
                selected ? 0.40f : 0.85f
            );
        }
    }
}