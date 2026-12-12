#include "VisualizationSettings.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace
{
    using OrbitalIdentity = std::array<int, 3>;

    using OrbitalIdentities =
        std::vector<OrbitalIdentity>;

    template<typename Action>
    void withVisibility(
        AtomicRenderSettings& settings,
        bool cloud,
        const Action& action
    )
    {
        if (cloud)
            action(settings.probabilityCloud.visibility);
        else
            action(settings.orbitals.visibility);
    }

    bool validIdentity(
        int n,
        int l,
        int index
    ) noexcept
    {
        return n >= 1 &&
               n <= 7 &&
               l >= 0 &&
               l < n &&
               index >= 0 &&
               index < 2 * l + 1;
    }

    void setIdentitiesVisible(
        AtomicRenderSettings& settings,
        bool cloud,
        const OrbitalIdentities& identities,
        bool visible
    )
    {
        withVisibility(
            settings,
            cloud,
            [&](auto& visibility)
            {
                for (const auto& id : identities)
                {
                    visibility.setShellVisible(
                        id[0], true
                    );

                    visibility.setSubshellVisible(
                        id[1], true
                    );

                    visibility.setOrbitalVisible(
                        id[0],
                        id[1],
                        id[2],
                        visible
                    );
                }
            }
        );
    }

    bool identityVisible(
        const AtomicRenderSettings& settings,
        bool cloud,
        int n,
        int l,
        int index
    )
    {
        if (!validIdentity(n, l, index))
            return false;

        if (cloud)
        {
            const auto& visibility =
                settings.probabilityCloud.visibility;

            if (static_cast<std::size_t>(n - 1) >=
                    visibility.shells.size() ||
                static_cast<std::size_t>(l) >=
                    visibility.subshells.size())
            {
                return false;
            }

            const AtomicCloudOrbitalIdentity id{
                n, l, index
            };

            return visibility.shells[n - 1] &&
                   visibility.subshells[l] &&
                   std::find(
                       visibility.hiddenOrbitals.begin(),
                       visibility.hiddenOrbitals.end(),
                       id
                   ) == visibility.hiddenOrbitals.end();
        }

        const auto& visibility =
            settings.orbitals.visibility;

        return visibility.isShellVisible(n) &&
               visibility.isSubshellVisible(l) &&
               visibility.isOrbitalVisible(n, l, index);
    }

    bool allIdentitiesVisible(
        const AtomicRenderSettings& settings,
        bool cloud,
        const OrbitalIdentities& identities
    )
    {
        return std::all_of(
            identities.begin(),
            identities.end(),
            [&](const auto& id)
            {
                return identityVisible(
                    settings,
                    cloud,
                    id[0],
                    id[1],
                    id[2]
                );
            }
        );
    }
}

// ============================================================
// ELECTRONIC VISIBILITY
// ============================================================

void VisualizationSettings::buildElectronicVisibility(
    Layout& layout,
    int& cursor,
    bool cloud
) const
{
    addSeparator(layout, cursor);

    addHeading(layout, cursor, "Electronic visibility");

    // ========================================================
    // OCCUPATION FILTERS
    // ========================================================

    if (!cloud)
    {
        const auto& visibility =
            settings.orbitals.visibility;

        addSwitch(
            layout, cursor,
            "Occupied orbitals",
            visibility.showOccupied,
            [](auto& value)
            {
                auto& occupied =
                    value.orbitals.visibility.showOccupied;

                occupied = !occupied;
            }
        );

        addSwitch(
            layout, cursor,
            "Vacant orbitals",
            visibility.showVacant,
            [](auto& value)
            {
                auto& vacant =
                    value.orbitals.visibility.showVacant;

                vacant = !vacant;
            }
        );

        if (visibility.showVacant)
        {
            addAdjustment(
                layout, cursor,
                "Vacant opacity factor",
                settings.orbitals.vacantOpacity,
                0.0f, 1.0f, 0.05f,
                [](auto& value) -> float&
                {
                    return value.orbitals.vacantOpacity;
                }
            );
        }
    }

    if (!species)
    {
        addDescription(
            layout, cursor,
            "Select an atom to inspect its orbitals."
        );

        return;
    }

    addDescription(layout, cursor, species->symbol);

    // ========================================================
    // CATALOG ORBITALS
    // ========================================================

    std::vector<const AtomicOrbital*> orbitals;

    orbitals.reserve(species->orbitals.size());

    for (const auto& orbital : species->orbitals)
    {
        if (!validIdentity(
                orbital.n,
                orbital.l,
                orbital.index))
        {
            continue;
        }

        if (cloud && orbital.electrons == 0)
            continue;

        orbitals.push_back(&orbital);
    }

    std::sort(
        orbitals.begin(),
        orbitals.end(),
        [](const auto* first, const auto* second)
        {
            return OrbitalIdentity{
                first->n,
                first->l,
                first->index
            } < OrbitalIdentity{
                second->n,
                second->l,
                second->index
            };
        }
    );

    OrbitalIdentities identities;

    identities.reserve(orbitals.size());

    for (const auto* orbital : orbitals)
    {
        identities.push_back({
            orbital->n,
            orbital->l,
            orbital->index
        });
    }

    // ========================================================
    // GLOBAL VISIBILITY
    // ========================================================

    addButton(
        layout, cursor,
        "Show all orbitals",
        [cloud](auto& value)
        {
            withVisibility(
                value,
                cloud,
                [](auto& visibility)
                {
                    visibility.showAll();
                }
            );
        }
    );

    addButton(
        layout, cursor,
        "Hide all orbitals",
        [cloud, identities](auto& value)
        {
            if (cloud)
            {
                value.probabilityCloud.visibility.showAll();
            }
            else
            {
                auto& visibility =
                    value.orbitals.visibility;

                visibility.shells.fill(true);
                visibility.subshells.fill(true);
                visibility.hiddenOrbitals.clear();
            }

            setIdentitiesVisible(
                value,
                cloud,
                identities,
                false
            );
        }
    );

    // ========================================================
    // SHELLS AND SUBSHELLS
    // ========================================================

    std::size_t shellBegin = 0;

    while (shellBegin < orbitals.size())
    {
        const int n = orbitals[shellBegin]->n;

        std::size_t shellEnd = shellBegin;

        OrbitalIdentities shellIds;

        while (shellEnd < orbitals.size() &&
               orbitals[shellEnd]->n == n)
        {
            const auto& orbital = *orbitals[shellEnd];

            shellIds.push_back({
                orbital.n,
                orbital.l,
                orbital.index
            });

            ++shellEnd;
        }

        const bool shellVisible = allIdentitiesVisible(
            settings,
            cloud,
            shellIds
        );

        addSwitch(
            layout, cursor,
            "Shell n = " + std::to_string(n),
            shellVisible,
            [cloud, shellIds, shellVisible](auto& value)
            {
                setIdentitiesVisible(
                    value,
                    cloud,
                    shellIds,
                    !shellVisible
                );
            }
        );

        std::size_t subshellBegin = shellBegin;

        while (subshellBegin < shellEnd)
        {
            const int l = orbitals[subshellBegin]->l;

            std::size_t subshellEnd = subshellBegin;

            OrbitalIdentities subshellIds;

            while (subshellEnd < shellEnd &&
                   orbitals[subshellEnd]->l == l)
            {
                const auto& orbital = *orbitals[subshellEnd];

                subshellIds.push_back({
                    orbital.n,
                    orbital.l,
                    orbital.index
                });

                ++subshellEnd;
            }

            const bool subshellVisible =
                allIdentitiesVisible(
                    settings,
                    cloud,
                    subshellIds
                );

            addSwitch(
                layout, cursor,
                getSubshellLabel(n, l),
                subshellVisible,
                [
                    cloud,
                    subshellIds,
                    subshellVisible
                ](auto& value)
                {
                    setIdentitiesVisible(
                        value,
                        cloud,
                        subshellIds,
                        !subshellVisible
                    );
                }
            );

            // ================================================
            // INDIVIDUAL ORBITALS
            // ================================================

            constexpr std::size_t maximumColumns = 7;

            for (
                std::size_t first = subshellBegin;
                first < subshellEnd;
                first += maximumColumns
            )
            {
                const Rect row = allocateRow(
                    layout, cursor, 36
                );

                const int columns =
                    static_cast<int>(maximumColumns);

                const int width = std::max(
                    1,
                    (row.width - GAP * (columns - 1)) /
                        columns
                );

                const std::size_t count = std::min(
                    maximumColumns,
                    subshellEnd - first
                );

                for (std::size_t i = 0; i < count; ++i)
                {
                    const auto& orbital =
                        *orbitals[first + i];

                    const int index = orbital.index;

                    const bool visible = identityVisible(
                        settings,
                        cloud,
                        n,
                        l,
                        index
                    );

                    Item item;

                    item.type = ItemType::Orbital;

                    item.bounds = {
                        row.x +
                            static_cast<int>(i) * (width + GAP),
                        row.y,
                        width,
                        row.height
                    };

                    item.selected = visible;
                    item.electrons = orbital.electrons;
                    item.index = index;

                    item.action = [
                        cloud, n, l, index, visible
                    ](auto& value)
                    {
                        withVisibility(
                            value,
                            cloud,
                            [&](auto& visibility)
                            {
                                visibility.setShellVisible(
                                    n, true
                                );

                                visibility.setSubshellVisible(
                                    l, true
                                );

                                visibility.setOrbitalVisible(
                                    n,
                                    l,
                                    index,
                                    !visible
                                );
                            }
                        );
                    };

                    append(layout, std::move(item));
                }
            }

            subshellBegin = subshellEnd;
        }

        shellBegin = shellEnd;
    }
}