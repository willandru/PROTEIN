#include "AtomSettings.h"
#include "ElectronicConfiguration.h"
#include "ElectronShells.h"
#include "Symbols.h"

#include <array>

namespace
{
    using Panel::Color;
    using Panel::TextContext;

    constexpr Color TEXT_COLOR{
        0.90f, 0.90f, 0.90f
    };

    constexpr Color ERROR_COLOR{
        1.0f, 0.35f, 0.40f
    };

    constexpr Color SUCCESS_COLOR{
        0.40f, 0.85f, 0.40f
    };

    constexpr std::array<const char*, 3> coordinateNames{
        "X", "Y", "Z"
    };

    constexpr std::array<Color, 3> coordinateColors{{
        {1.0f, 0.30f, 0.30f},
        {0.30f, 0.90f, 0.40f},
        {0.35f, 0.60f, 1.0f}
    }};

    constexpr std::array<const char*, 4> stepLabels{
        "0.5", "1", "2", "10"
    };

    void drawLabel(
        const TextContext& context,
        const Rect& bounds,
        const std::string& label,
        float size,
        const Color& color = TEXT_COLOR
    )
    {
        if (!context.clip.contains(bounds))
            return;

        Panel::renderFittedText(
            context,
            label,
            static_cast<float>(bounds.x),
            bounds.centerY() - size * 0.35f,
            size,
            static_cast<float>(bounds.width),
            color
        );
    }

    void drawTab(
        const TextContext& context,
        const Rect& bounds,
        const ControlState& controls,
        Control control,
        const std::string& label,
        Symbols::Type symbol,
        bool selected
    )
    {
        if (!context.clip.contains(bounds))
            return;

        const float shade =
            controls.pressed == control ? 0.30f :
            controls.hovered == control ? 0.24f :
            selected ? 0.19f : 0.15f;

        const Color border = selected
            ? Color{0.39f, 0.57f, 0.77f}
            : Color{0.29f, 0.30f, 0.33f};

        const Color background{
            shade,
            shade + (selected ? 0.04f : 0.0f),
            shade + (selected ? 0.09f : 0.0f)
        };

        const Color foreground = selected
            ? Color{0.60f, 0.78f, 1.0f}
            : Color{0.72f, 0.75f, 0.80f};

        const Color textColor = selected
            ? Color{0.85f, 0.92f, 1.0f}
            : Color{0.82f, 0.84f, 0.88f};

        Panel::renderRectangle(bounds, border);
        Panel::renderRectangle(bounds.inset(1), background);

        constexpr int iconSize = 20;
        constexpr int iconGap = 7;

        const float fontSize = Panel::fitText(
            context,
            label,
            18.0f,
            bounds.width - iconSize - iconGap - 12.0f
        );

        if (fontSize <= 0.0f)
            return;

        const float labelWidth =
            context.renderer.measure(label, fontSize);

        const float contentWidth =
            iconSize + iconGap + labelWidth;

        const float startX =
            bounds.centerX() - contentWidth * 0.5f;

        const Rect icon{
            static_cast<int>(startX),
            bounds.centerY() - iconSize / 2,
            iconSize,
            iconSize
        };

        if (bounds.contains(icon))
        {
            Symbols::render(
                icon,
                symbol,
                foreground,
                background
            );
        }

        Panel::renderText(
            context,
            label,
            startX + iconSize + iconGap,
            bounds.centerY() - 7.0f,
            fontSize,
            textColor
        );
    }
}

void AtomSettings::render(
    const Rect& bounds,
    const ControlState& controls,
    Tool tool,
    const AtomicScene& scene,
    const TextRenderer& text,
    int framebufferWidth,
    int framebufferHeight
) const
{
    if (tool != Tool::AddAtom &&
        tool != Tool::EditAtom)
    {
        return;
    }

    const Layout layout = buildLayout(bounds);

    if (layout.clip.width <= 0 ||
        layout.clip.height <= 0)
    {
        return;
    }

    const bool editing = tool == Tool::EditAtom;

    const TextContext context{
        text,
        framebufferWidth,
        framebufferHeight,
        layout.clip
    };

    if (editing && !scene.findAtom(editingId))
    {
        drawLabel(
            context,
            layout.title,
            "Atom not available",
            19.0f,
            ERROR_COLOR
        );

        Panel::setClip(layout.clip);
        return;
    }

    const AtomicSpecies* species =
        getSelectedSpecies();

    renderHeader(
        layout,
        controls,
        context,
        species,
        editing
    );

    if (activeTab == Tab::Edit)
    {
        renderEdit(
            layout,
            controls,
            context,
            species
        );
    }
    else
    {
        renderElectronic(
            layout,
            context,
            species
        );
    }

    renderFooter(
        layout,
        controls,
        context,
        editing
    );

    Panel::setClip(layout.clip);
}

void AtomSettings::renderHeader(
    const Layout& layout,
    const ControlState& controls,
    const TextContext& context,
    const AtomicSpecies* species,
    bool editing
) const
{
    const TextContext headerContext{
        context.renderer,
        context.framebufferWidth,
        context.framebufferHeight,
        layout.header
    };

    drawLabel(
        headerContext,
        layout.title,
        editing ? "Selected atom" : "Add atom",
        23.0f
    );

    if (layout.header.contains(layout.identity))
    {
        if (species)
        {
            ElectronicConfiguration::renderIdentity(
                layout.identity,
                *species,
                context.renderer,
                context.framebufferWidth,
                context.framebufferHeight
            );
        }
        else
        {
            drawLabel(
                headerContext,
                layout.identity,
                "Select a valid atom",
                19.0f,
                ERROR_COLOR
            );
        }
    }

    drawTab(
        headerContext,
        layout.tabs[0],
        controls,
        Control::AtomEditTab,
        editing ? "Edit atom" : "Atom",
        Symbols::Type::Edit,
        activeTab == Tab::Edit
    );

    drawTab(
        headerContext,
        layout.tabs[1],
        controls,
        Control::AtomElectronicTab,
        "Electronic",
        Symbols::Type::Electronic,
        activeTab == Tab::Electronic
    );

    drawLabel(
        headerContext,
        layout.speciesLabel,
        "Atomic species",
        18.0f
    );

    Panel::renderButton(
        headerContext,
        layout.previous,
        Control::AtomPrevious,
        controls,
        "<"
    );

    Panel::renderButton(
        headerContext,
        layout.next,
        Control::AtomNext,
        controls,
        ">"
    );

    Panel::renderField(
        headerContext,
        layout.species,
        Control::AtomSpecies,
        controls,
        speciesValue,
        activeField == 3,
        true
    );
}

void AtomSettings::renderEdit(
    const Layout& layout,
    const ControlState& controls,
    const TextContext& context,
    const AtomicSpecies* species
) const
{
    const TextContext contentContext{
        context.renderer,
        context.framebufferWidth,
        context.framebufferHeight,
        layout.content
    };

    drawLabel(
        contentContext,
        layout.positionLabel,
        "Position (Angstrom)",
        20.0f
    );

    for (int i = 0; i < 3; ++i)
    {
        drawLabel(
            contentContext,
            layout.coordinateLabels[i],
            coordinateNames[i],
            21.0f,
            coordinateColors[i]
        );

        Panel::renderButton(
            contentContext,
            layout.decrease[i],
            decreaseControls[i],
            controls,
            "-"
        );

        Panel::renderField(
            contentContext,
            layout.fields[i],
            coordinateControls[i],
            controls,
            coordinates[i],
            activeField == i
        );

        Panel::renderButton(
            contentContext,
            layout.increase[i],
            increaseControls[i],
            controls,
            "+"
        );
    }

    drawLabel(
        contentContext,
        layout.stepLabel,
        "Movement increment",
        18.0f
    );

    for (int i = 0; i < 4; ++i)
    {
        Panel::renderButton(
            contentContext,
            layout.steps[i],
            stepControls[i],
            controls,
            stepLabels[i],
            movementStep == stepValues[i]
        );
    }

    Panel::renderButton(
        contentContext,
        layout.reset,
        Control::AtomResetPosition,
        controls,
        "Reset position"
    );

    if (species &&
        layout.content.contains(layout.shells) &&
        layout.shells.height >= 112)
    {
        ElectronShells::render(
            layout.shells,
            *species,
            context.renderer,
            context.framebufferWidth,
            context.framebufferHeight
        );
    }
}

void AtomSettings::renderElectronic(
    const Layout& layout,
    const TextContext& context,
    const AtomicSpecies* species
) const
{
    if (!species ||
        !layout.content.contains(layout.electronic))
    {
        return;
    }

    ElectronicConfiguration::render(
        layout.electronic,
        *species,
        context.renderer,
        context.framebufferWidth,
        context.framebufferHeight
    );
}

void AtomSettings::renderFooter(
    const Layout& layout,
    const ControlState& controls,
    const TextContext& context,
    bool editing
) const
{
    if (!layout.clip.contains(layout.footer))
        return;

    const TextContext footerContext{
        context.renderer,
        context.framebufferWidth,
        context.framebufferHeight,
        layout.footer
    };

    Panel::renderButton(
        footerContext,
        layout.action,
        editing ? Control::AtomApply : Control::AtomAdd,
        controls,
        editing ? "Apply changes" : "Add atom",
        true
    );

    if (!status.empty())
    {
        drawLabel(
            footerContext,
            layout.status,
            status,
            17.0f,
            statusError ? ERROR_COLOR : SUCCESS_COLOR
        );
    }
}