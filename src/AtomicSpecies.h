#pragma once

#include "AtomicElectronic.h"
#include "AtomicGeometry.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct AtomicSpecies
{
    int species_id = 0;

    std::string name;
    std::string symbol;
    std::string element_symbol;

    int protons = 0;
    int neutrons = 0;
    int electrons = 0;

    double nuclear_radius = 0.0;

    AtomicRadii atomic_radii;

    // Compatibility with the existing renderer.
    // The catalog loader will assign atomic_radii.r95.
    std::optional<double> atomic_radius;

    std::optional<double> covalent_radius;
    std::optional<double> vdw_radius;

    std::vector<AtomicShell> shells;
    std::vector<AtomicSubshell> subshells;
    std::vector<AtomicOrbital> orbitals;

    int nuclear_geometry_id = 0;

    std::optional<int> density_geometry_id;

    int fields_geometry_id = 0;

    int atomicNumber() const noexcept
    {
        return protons;
    }

    int massNumber() const noexcept
    {
        return protons + neutrons;
    }

    int charge() const noexcept
    {
        return protons - electrons;
    }

    bool isNeutral() const noexcept
    {
        return charge() == 0;
    }

    bool isCation() const noexcept
    {
        return charge() > 0;
    }

    bool isAnion() const noexcept
    {
        return charge() < 0;
    }

    bool isFullyIonized() const noexcept
    {
        return electrons == 0;
    }

    bool hasElectronicDensity() const noexcept
    {
        return density_geometry_id.has_value() &&
               *density_geometry_id > 0;
    }

    bool hasScalarFields() const noexcept
    {
        return fields_geometry_id > 0;
    }

    bool hasAtomicRadii() const noexcept
    {
        return atomic_radii.hasValues();
    }

    int shellCount() const noexcept
    {
        return static_cast<int>(shells.size());
    }

    int subshellCount() const noexcept
    {
        return static_cast<int>(subshells.size());
    }

    int orbitalCount() const noexcept
    {
        return static_cast<int>(orbitals.size());
    }

    int occupiedShellCount() const noexcept
    {
        int count = 0;

        for (const auto& shell : shells)
        {
            if (shell.isOccupied())
                ++count;
        }

        return count;
    }

    int occupiedSubshellCount() const noexcept
    {
        int count = 0;

        for (const auto& subshell : subshells)
        {
            if (subshell.isOccupied())
                ++count;
        }

        return count;
    }

    int occupiedOrbitalCount() const noexcept
    {
        int count = 0;

        for (const auto& orbital : orbitals)
        {
            if (orbital.isOccupied())
                ++count;
        }

        return count;
    }

    int emptyOrbitalCount() const noexcept
    {
        return orbitalCount() -
               occupiedOrbitalCount();
    }

    int unpairedElectronCount() const noexcept
    {
        int count = 0;

        for (const auto& orbital : orbitals)
        {
            if (orbital.isUnpaired())
                ++count;
        }

        return count;
    }

    int vacancyCount() const noexcept
    {
        return 2 * orbitalCount() - electrons;
    }

    int shellOccupation(int n) const noexcept
    {
        const auto* shell = findShell(n);

        return shell
            ? shell->electrons
            : 0;
    }

    const AtomicShell* findShell(int n) const noexcept
    {
        for (const auto& shell : shells)
        {
            if (shell.n == n)
                return &shell;
        }

        return nullptr;
    }

    const AtomicSubshell* findSubshell(
        int n,
        int l
    ) const noexcept
    {
        for (const auto& subshell : subshells)
        {
            if (subshell.n == n &&
                subshell.l == l)
            {
                return &subshell;
            }
        }

        return nullptr;
    }

    const AtomicOrbital* findOrbital(
        int n,
        int l,
        int index
    ) const noexcept
    {
        for (const auto& orbital : orbitals)
        {
            if (orbital.n == n &&
                orbital.l == l &&
                orbital.index == index)
            {
                return &orbital;
            }
        }

        return nullptr;
    }

    const AtomicOrbital* getOrbital(
        std::size_t index
    ) const noexcept
    {
        return index < orbitals.size()
            ? &orbitals[index]
            : nullptr;
    }

    const AtomicSubshell* getSubshell(
        std::size_t index
    ) const noexcept
    {
        return index < subshells.size()
            ? &subshells[index]
            : nullptr;
    }

    const AtomicShell* getShell(
        std::size_t index
    ) const noexcept
    {
        return index < shells.size()
            ? &shells[index]
            : nullptr;
    }

    const AtomicShell* outermostOccupiedShell()
        const noexcept
    {
        for (const auto& shell : shells)
        {
            if (shell.isOutermostOccupied())
                return &shell;
        }

        return nullptr;
    }

    int outermostOccupiedLevel() const noexcept
    {
        const auto* shell = outermostOccupiedShell();

        return shell
            ? shell->n
            : 0;
    }

    int outermostShellOccupation() const noexcept
    {
        const auto* shell = outermostOccupiedShell();

        return shell
            ? shell->electrons
            : 0;
    }

    std::size_t cloudPointCount() const noexcept
    {
        std::size_t count = 0;

        for (const auto& orbital : orbitals)
            count += orbital.cloud_points;

        return count;
    }

    std::string electronicConfiguration(
        bool include_empty = true
    ) const
    {
        std::string result;

        for (const auto& subshell : subshells)
        {
            if (!include_empty &&
                subshell.isEmpty())
            {
                continue;
            }

            if (!result.empty())
                result += ' ';

            result += subshell.type;
            result += std::to_string(
                subshell.electrons
            );
        }

        return result;
    }
};