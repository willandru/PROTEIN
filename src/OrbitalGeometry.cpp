#include "OrbitalGeometry.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <regex>
#include <sstream>
#include <utility>
#include <iterator>

namespace
{
    constexpr double PI = 3.141592653589793;
    constexpr double BOHR_RADIUS = 0.529177210903;

    double laguerre(int k, int alpha, double x)
    {
        if (k == 0)
            return 1.0;

        double previous = 1.0;
        double current = 1.0 + alpha - x;

        for (int i = 2; i <= k; ++i)
        {
            double next =
                ((2.0 * i - 1.0 + alpha - x) * current -
                (i - 1.0 + alpha) * previous) / i;

            previous = current;
            current = next;
        }

        return current;
    }

    glm::vec3 randomDirection(std::mt19937& generator)
    {
        std::uniform_real_distribution<float> uniform(
            0.0f, 1.0f
        );

        float z = 2.0f * uniform(generator) - 1.0f;

        float phi =
            2.0f * static_cast<float>(PI) *
            uniform(generator);

        float r = std::sqrt(
            std::max(0.0f, 1.0f - z * z)
        );

        return {
            r * std::cos(phi),
            r * std::sin(phi),
            z
        };
    }
}

std::vector<OrbitalGeometry::Subshell>
OrbitalGeometry::parseConfiguration(
    const std::string& configuration
)
{
    std::vector<Subshell> result;

    std::string expanded = configuration;

    const std::pair<std::string, std::string> cores[] =
    {
        {"[He]", "1s2"},
        {"[Ne]", "1s2 2s2 2p6"},
        {"[Ar]", "1s2 2s2 2p6 3s2 3p6"},
        {"[Kr]", "1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6"},
        {"[Xe]", "1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6 4d10 5s2 5p6"}
    };

    for (const auto& core : cores)
    {
        auto position = expanded.find(core.first);

        if (position != std::string::npos)
        {
            expanded.replace(
                position,
                core.first.size(),
                core.second + " "
            );
        }
    }

    std::regex expression(R"((\d+)([spdf])(\d*))");

    auto begin = std::sregex_iterator(
        expanded.begin(),
        expanded.end(),
        expression
    );

    auto end = std::sregex_iterator();

    for (auto it = begin; it != end; ++it)
    {
        int n = std::stoi((*it)[1].str());

        int l = static_cast<int>(
            std::string("spdf").find((*it)[2].str())
        );

        int electrons = (*it)[3].str().empty()
            ? 1
            : std::stoi((*it)[3].str());

        if (n > l &&
            l >= 0 &&
            l <= 3 &&
            electrons > 0 &&
            electrons <= 2 * (2 * l + 1))
        {
            result.push_back({
                n,
                l,
                electrons
            });
        }
    }

    std::sort(
        result.begin(),
        result.end(),
        [](const Subshell& a, const Subshell& b)
        {
            return a.n == b.n
                ? a.l < b.l
                : a.n < b.n;
        }
    );

    return result;
}

float OrbitalGeometry::calculateEffectiveCharge(
    const AtomicSpecies& species,
    const std::vector<Subshell>& subshells,
    const Subshell& target
)
{
    double shielding = 0.0;

    for (const auto& shell : subshells)
    {
        int count = shell.electrons;

        bool same =
            shell.n == target.n &&
            shell.l == target.l;

        if (same)
            --count;

        if (target.l <= 1)
        {
            if (shell.n == target.n && shell.l <= 1)
            {
                shielding += count *
                    (target.n == 1 ? 0.30 : 0.35);
            }
            else if (shell.n == target.n - 1)
            {
                shielding += count * 0.85;
            }
            else if (shell.n < target.n - 1)
            {
                shielding += count;
            }
        }
        else
        {
            if (same)
            {
                shielding += count * 0.35;
            }
            else if (
                shell.n < target.n ||
                (shell.n == target.n && shell.l < target.l)
            )
            {
                shielding += count;
            }
        }
    }

    return static_cast<float>(
        std::max(
            0.1,
            species.atomic_number - shielding
        )
    );
}

double OrbitalGeometry::radialFunction(
    int n,
    int l,
    double rho
)
{
    return std::exp(-rho * 0.5) *
           std::pow(rho, l) *
           laguerre(
               n - l - 1,
               2 * l + 1,
               rho
           );
}

double OrbitalGeometry::angularFunction(
    int l,
    int index,
    const glm::vec3& direction
)
{
    double x = direction.x;
    double y = direction.y;
    double z = direction.z;

    if (l == 0)
        return 1.0;

    if (l == 1)
    {
        if (index == 0)
            return x;

        if (index == 1)
            return y;

        return z;
    }

    if (l == 2)
    {
        switch (index)
        {
            case 0:
                return 2.0 * x * y;

            case 1:
                return 2.0 * x * z;

            case 2:
                return 2.0 * y * z;

            case 3:
                return x * x - y * y;

            default:
                return 0.5 * (3.0 * z * z - 1.0);
        }
    }

    switch (index)
    {
        case 0:
            return z * (5.0 * z * z - 3.0) * 0.5;

        case 1:
            return x * (5.0 * z * z - 1.0) * 0.5;

        case 2:
            return y * (5.0 * z * z - 1.0) * 0.5;

        case 3:
            return z * (x * x - y * y);

        case 4:
            return 2.0 * x * y * z;

        case 5:
            return x * (x * x - 3.0 * y * y);

        default:
            return y * (3.0 * x * x - y * y);
    }
}

void OrbitalGeometry::generateCloud(Orbital& orbital)
{
    constexpr int SAMPLE_COUNT = 320;
    constexpr int RADIAL_STEPS = 512;

    double rhoMax = 8.0 * orbital.n + 12.0;

    std::vector<double> cumulative(
        RADIAL_STEPS + 1,
        0.0
    );

    for (int i = 1; i <= RADIAL_STEPS; ++i)
    {
        double rho =
            rhoMax * (i - 0.5) / RADIAL_STEPS;

        double radial = radialFunction(
            orbital.n,
            orbital.l,
            rho
        );

        cumulative[i] =
            cumulative[i - 1] +
            rho * rho * radial * radial;
    }

    double total = cumulative.back();

    if (total <= 0.0)
        return;

    double scale =
        orbital.n * BOHR_RADIUS /
        (2.0 * orbital.effectiveCharge);

    auto percentile = std::lower_bound(
        cumulative.begin(),
        cumulative.end(),
        total * 0.95
    );

    double rho95 =
        rhoMax *
        std::distance(
            cumulative.begin(),
            percentile
        ) /
        RADIAL_STEPS;

    orbital.radius = static_cast<float>(
        rho95 * scale
    );

    std::mt19937 generator(
        orbital.n * 1000 +
        orbital.l * 100 +
        orbital.index + 17
    );

    std::uniform_real_distribution<double> uniform(
        0.0, 1.0
    );

    orbital.cloud.clear();
    orbital.cloud.reserve(SAMPLE_COUNT);

    for (int i = 0; i < SAMPLE_COUNT; ++i)
    {
        double target =
            uniform(generator) * total * 0.95;

        auto it = std::lower_bound(
            cumulative.begin(),
            cumulative.end(),
            target
        );

        double rho =
            rhoMax *
            std::distance(
                cumulative.begin(),
                it
            ) /
            RADIAL_STEPS;

        glm::vec3 direction;

        for (;;)
        {
            direction = randomDirection(generator);

            double angular = angularFunction(
                orbital.l,
                orbital.index,
                direction
            );

            if (uniform(generator) * 4.0 <=
                angular * angular)
            {
                break;
            }
        }

        orbital.cloud.push_back(
            direction *
            static_cast<float>(rho * scale)
        );
    }
}

void OrbitalGeometry::generateOccupancy(
    Orbital& orbital
)
{
    orbital.electronPositions.clear();
    orbital.vacancyPositions.clear();

    glm::vec3 direction(1.0f, 0.0f, 0.0f);

    if (orbital.l == 0)
    {
        direction = glm::normalize(
            glm::vec3(1.0f, 0.4f, 0.3f)
        );
    }
    else if (orbital.l == 1)
    {
        direction = glm::vec3(0.0f);

        direction[orbital.index] = 1.0f;
    }
    else if (orbital.l == 2)
    {
        const glm::vec3 directions[] =
        {
            {1.0f, 1.0f, 0.0f},
            {1.0f, 0.0f, 1.0f},
            {0.0f, 1.0f, 1.0f},
            {1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f}
        };

        direction = glm::normalize(
            directions[orbital.index]
        );
    }

    float radius = orbital.radius * 0.48f;

    for (int slot = 0; slot < 2; ++slot)
    {
        glm::vec3 position =
            direction *
            radius *
            (slot == 0 ? 1.0f : -1.0f);

        if (slot < orbital.electrons)
        {
            orbital.electronPositions.push_back(
                position
            );
        }
        else
        {
            orbital.vacancyPositions.push_back(
                position
            );
        }
    }
}

std::vector<Orbital> OrbitalGeometry::generate(
    const AtomicSpecies& species
)
{
    const auto subshells = parseConfiguration(
        species.electron_configuration
    );

    std::vector<Orbital> result;

    std::size_t totalOrbitals = 0;

    for (const auto& shell : subshells)
    {
        totalOrbitals += 2 * shell.l + 1;
    }

    result.reserve(totalOrbitals);

    for (const auto& shell : subshells)
    {
        int orbitalCount = 2 * shell.l + 1;

        float effectiveCharge =
            calculateEffectiveCharge(
                species,
                subshells,
                shell
            );

        for (int index = 0; index < orbitalCount; ++index)
        {
            Orbital orbital;

            orbital.n = shell.n;
            orbital.l = shell.l;
            orbital.index = index;

            orbital.name =
                std::to_string(shell.n) +
                std::string(1, "spdf"[shell.l]);

            orbital.electrons =
                (shell.electrons > index ? 1 : 0) +
                (shell.electrons > orbitalCount + index ? 1 : 0);

            orbital.effectiveCharge = effectiveCharge;

            generateCloud(orbital);

            generateOccupancy(orbital);

            result.push_back(std::move(orbital));
        }
    }

    return result;
}