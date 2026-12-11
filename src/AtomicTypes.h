#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace AtomicNotation
{
    inline constexpr std::string_view orbitalTypes =
        "spdfghiklmnoqrtuvwxyz";

    inline int angularQuantumNumber(char type) noexcept
    {
        const auto position = orbitalTypes.find(type);

        return position == std::string_view::npos
            ? -1
            : static_cast<int>(position);
    }

    inline bool validAngularQuantumNumber(int l) noexcept
    {
        return l >= 0 &&
            static_cast<std::size_t>(l) < orbitalTypes.size();
    }

    inline std::string subshellLabel(int n, int l)
    {
        if (n <= 0 || l >= n ||
            !validAngularQuantumNumber(l))
        {
            return {};
        }

        return std::to_string(n) +
            orbitalTypes[static_cast<std::size_t>(l)];
    }
}

using AtomicVector = std::array<float, 3>;

using AtomicRotation = std::array<std::array<float, 3>, 3>;

using AtomicTriangle = std::array<unsigned int, 3>;

inline constexpr AtomicRotation AtomicIdentityRotation =
{{
    {{1.0f, 0.0f, 0.0f}},
    {{0.0f, 1.0f, 0.0f}},
    {{0.0f, 0.0f, 1.0f}}
}};

struct AtomicRadii
{
    double mean = 0.0;
    double rms = 0.0;
    double r90 = 0.0;
    double r95 = 0.0;
    double r99 = 0.0;
};