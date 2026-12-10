#include "AtomicCatalog.h"

#include <fstream>
#include <iostream>
#include <unordered_set>
#include <stdexcept>
#include <cmath>
#include <utility>
#include <algorithm>
#include <optional>
#include <iomanip>
#include <limits>
#include <set>
#include <tuple>

namespace
{
    using Json = nlohmann::json;

    constexpr double VOLUME_TOLERANCE = 0.01;

    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    int parseInteger(const std::string& value)
    {
        std::size_t count = 0;

        int result = std::stoi(value, &count);

        require(count == value.size(), "Invalid integer");

        return result;
    }

    double parseDouble(const std::string& value)
    {
        std::size_t count = 0;

        double result = std::stod(value, &count);

        require(
            count == value.size() && std::isfinite(result),
            "Invalid number"
        );

        return result;
    }

    std::optional<double> parseOptionalDouble(
        const std::string& value
    )
    {
        if (value.empty() || value == "null")
            return std::nullopt;

        return parseDouble(value);
    }

    bool parseBoolean(const std::string& value)
    {
        if (value == "True" || value == "true" || value == "1")
            return true;

        if (value == "False" || value == "false" || value == "0")
            return false;

        throw std::runtime_error("Invalid boolean");
    }

    bool positiveOptional(const std::optional<double>& value)
    {
        return !value ||
            (std::isfinite(*value) && *value > 0.0);
    }

    double readNumber(const Json& value)
    {
        require(value.is_number(), "Invalid numeric value");

        double result = value.get<double>();

        require(std::isfinite(result), "Non-finite numeric value");

        return result;
    }

    int readInteger(const Json& value)
    {
        require(
            value.is_number_integer(),
            "Invalid integer value"
        );

        auto result = value.get<long long>();

        require(
            result >= std::numeric_limits<int>::min() &&
            result <= std::numeric_limits<int>::max(),
            "Integer out of range"
        );

        return static_cast<int>(result);
    }

    void validateCoordinate(const Json& coordinate)
    {
        require(
            coordinate.is_array() && coordinate.size() == 3,
            "Invalid coordinate"
        );

        for (const auto& value : coordinate)
            readNumber(value);
    }

    void validateCoordinates(const Json& coordinates)
    {
        require(
            coordinates.is_array(),
            "Invalid coordinate array"
        );

        for (const auto& coordinate : coordinates)
            validateCoordinate(coordinate);
    }

    void validateMesh(const Json& mesh)
    {
        const auto& vertices = mesh.at("vertices");
        const auto& normals = mesh.at("normals");
        const auto& indices = mesh.at("indices");

        validateCoordinates(vertices);
        validateCoordinates(normals);

        require(!vertices.empty(), "Empty mesh");

        require(
            normals.size() == vertices.size(),
            "Inconsistent mesh normals"
        );

        require(
            indices.is_array() && !indices.empty(),
            "Invalid mesh indices"
        );

        for (const auto& triangle : indices)
        {
            require(
                triangle.is_array() && triangle.size() == 3,
                "Invalid triangle"
            );

            int values[3];

            for (int i = 0; i < 3; ++i)
            {
                values[i] = readInteger(triangle[i]);

                require(
                    values[i] >= 0 &&
                    static_cast<std::size_t>(values[i]) <
                        vertices.size(),
                    "Mesh index out of range"
                );
            }

            require(
                values[0] != values[1] &&
                values[0] != values[2] &&
                values[1] != values[2],
                "Degenerate triangle"
            );
        }

        if (mesh.contains("phase"))
        {
            const auto& phase = mesh.at("phase");

            require(
                phase.is_array() &&
                phase.size() == vertices.size(),
                "Invalid mesh phase"
            );

            for (const auto& value : phase)
            {
                int sign = readInteger(value);

                require(
                    sign == -1 || sign == 1,
                    "Invalid phase sign"
                );
            }
        }
    }

    void validateSurface(
        const Json& surface,
        double expectedIntegral
    )
    {
        require(surface.is_object(), "Missing surface");

        validateMesh(surface);

        require(
            surface.at("coordinate_unit") == "angstrom",
            "Invalid surface unit"
        );

        double error =
            readNumber(surface.at("relative_integral_error"));

        double expected =
            readNumber(surface.at("expected_integral"));

        double integrated =
            readNumber(surface.at("integrated_density"));

        double threshold =
            readNumber(surface.at("density_threshold"));

        double target =
            readNumber(surface.at("target_probability"));

        double contained =
            readNumber(surface.at("contained_fraction"));

        require(
            error >= 0.0 && error <= VOLUME_TOLERANCE,
            "Invalid integration error"
        );

        require(
            expected == expectedIntegral &&
            integrated > 0.0,
            "Invalid density integral"
        );

        require(
            std::abs(
                std::abs(integrated - expected) /
                expected - error
            ) <= 1e-8,
            "Inconsistent integration error"
        );

        require(
            threshold > 0.0 &&
            target > 0.0 &&
            target <= 1.0,
            "Invalid surface threshold"
        );

        require(
            contained >= target - 1e-8 &&
            contained <= 1.0 + VOLUME_TOLERANCE + 1e-8,
            "Invalid contained fraction"
        );

        require(
            surface.at("vertex_count").get<std::size_t>() ==
                surface.at("vertices").size(),
            "Inconsistent vertex count"
        );

        require(
            surface.at("triangle_count").get<std::size_t>() ==
                surface.at("indices").size(),
            "Inconsistent triangle count"
        );
    }

    void validateSphereReference(
        const Json& reference,
        const Json& meshes
    )
    {
        if (reference.is_null())
            return;

        require(
            reference.is_object(),
            "Invalid sphere reference"
        );

        std::string meshId =
            reference.at("mesh_id").get<std::string>();

        require(
            meshes.contains(meshId),
            "Missing referenced mesh"
        );

        require(
            readNumber(reference.at("radius")) > 0.0,
            "Invalid sphere radius"
        );
    }

    void validateSphereReferences(
        const Json& references,
        const Json& meshes
    )
    {
        require(
            references.is_object(),
            "Invalid sphere collection"
        );

        for (const auto& reference : references)
            validateSphereReference(reference, meshes);
    }

    void validateRadii(const Json& geometry)
    {
        double mean = readNumber(geometry.at("mean_radius"));
        double r90 = readNumber(geometry.at("radius_90"));
        double r95 = readNumber(geometry.at("radius_95"));
        double r99 = readNumber(geometry.at("radius_99"));

        require(
            mean > 0.0 &&
            r90 > 0.0 &&
            r90 <= r95 &&
            r95 <= r99,
            "Inconsistent electronic radii"
        );
    }

    void validateMarkers(
        const Json& markers,
        int electrons
    )
    {
        require(
            electrons >= 0 &&
            markers.is_array() &&
            markers.size() ==
                static_cast<std::size_t>(electrons),
            "Inconsistent electron markers"
        );

        for (const auto& marker : markers)
            validateCoordinate(marker.at("position"));
    }

    void validateNuclearGeometry(
        const AtomicSpecies& atom,
        const Json& meshes
    )
    {
        const auto& geometry = atom.nuclear_geometry;

        require(
            geometry.is_object() &&
            geometry.at("coordinate_unit") == "angstrom",
            "Invalid nuclear geometry"
        );

        require(
            geometry.at("radius_method") == atom.nuclear_method,
            "Inconsistent nuclear method"
        );

        const auto& nucleons = geometry.at("nucleons");

        require(nucleons.is_array(), "Invalid nucleon array");

        int protons = 0;
        int neutrons = 0;

        for (const auto& nucleon : nucleons)
        {
            std::string type =
                nucleon.at("type").get<std::string>();

            if (type == "proton")
                ++protons;
            else if (type == "neutron")
                ++neutrons;
            else
                throw std::runtime_error("Invalid nucleon type");

            validateCoordinate(nucleon.at("position"));
        }

        require(
            protons == atom.protons &&
            neutrons == atom.neutrons,
            "Inconsistent nuclear composition"
        );

        double radius =
            readNumber(geometry.at("rms_radius"));

        require(
            radius > 0.0 &&
            std::abs(radius - atom.nuclear_radius * 1e-5)
                <= 1e-12,
            "Inconsistent nuclear radius"
        );

        require(
            readNumber(geometry.at("envelope_radius")) > 0.0,
            "Invalid nuclear envelope"
        );

        require(
            !geometry.at("surface").is_null(),
            "Missing nuclear surface"
        );

        validateSphereReference(
            geometry.at("surface"),
            meshes
        );
    }

    void validateRadialDistribution(const Json& subshell)
    {
        const auto& radial =
            subshell.at("radial_distribution");

        const auto& radii = radial.at("radius");
        const auto& wavefunction = radial.at("wavefunction");
        const auto& probability = radial.at("probability_density");
        const auto& cumulative = radial.at("cumulative_probability");

        require(
            radii.is_array() &&
            wavefunction.is_array() &&
            probability.is_array() &&
            cumulative.is_array() &&
            !radii.empty() &&
            radii.size() == wavefunction.size() &&
            radii.size() == probability.size() &&
            radii.size() == cumulative.size(),
            "Invalid radial distribution"
        );

        double previousRadius = -1.0;
        double previousProbability = 0.0;

        for (std::size_t i = 0; i < radii.size(); ++i)
        {
            double radius = readNumber(radii[i]);
            double density = readNumber(probability[i]);
            double cdf = readNumber(cumulative[i]);

            readNumber(wavefunction[i]);

            require(
                radius >= 0.0 &&
                radius > previousRadius &&
                density >= 0.0 &&
                cdf >= previousProbability &&
                cdf <= 1.0,
                "Invalid radial distribution sample"
            );

            previousRadius = radius;
            previousProbability = cdf;
        }
    }

    void validateElectronicGeometry(const AtomicSpecies& atom)
    {
        const auto& shells = atom.shell_geometry;
        const auto& subshells = atom.subshell_geometry;
        const auto& orbitals = atom.orbital_geometry;
        const auto& electronic = atom.electronic_geometry;

        require(
            shells.is_array() &&
            subshells.is_array() &&
            orbitals.is_array() &&
            electronic.is_object(),
            "Invalid electronic geometry"
        );

        require(
            electronic.at("coordinate_unit") == "angstrom" &&
            readInteger(electronic.at("electrons")) ==
                atom.electrons,
            "Inconsistent electronic geometry"
        );

        const auto& meshes = electronic.at("shared_meshes");

        require(
            meshes.is_object() &&
            meshes.contains("unit_sphere"),
            "Missing shared mesh"
        );

        for (const auto& mesh : meshes)
            validateMesh(mesh);

        validateNuclearGeometry(atom, meshes);

        require(
            shells.size() ==
                static_cast<std::size_t>(atom.shell_count) &&
            subshells.size() ==
                static_cast<std::size_t>(atom.subshell_count),
            "Inconsistent shell statistics"
        );

        std::set<int> shellIdentities;
        std::set<std::pair<int, int>> subshellIdentities;
        std::set<std::tuple<int, int, int>> orbitalIdentities;

        int shellElectrons = 0;
        int subshellElectrons = 0;
        int orbitalElectrons = 0;
        int occupiedOrbitals = 0;
        int unpairedElectrons = 0;

        for (const auto& shell : shells)
        {
            int n = readInteger(shell.at("n"));
            int electrons = readInteger(shell.at("electrons"));

            require(
                n > 0 && electrons > 0,
                "Invalid shell"
            );

            require(
                shellIdentities.insert(n).second,
                "Duplicate shell"
            );

            shellElectrons += electrons;

            validateRadii(shell);

            validateMarkers(
                shell.at("electron_markers"),
                electrons
            );

            validateSphereReferences(
                shell.at("spheres"),
                meshes
            );

            int selectedElectrons = 0;
            int selectedSubshells = 0;

            for (const auto& subshell : subshells)
            {
                if (readInteger(subshell.at("n")) == n)
                {
                    selectedElectrons +=
                        readInteger(subshell.at("electrons"));

                    ++selectedSubshells;
                }
            }

            require(
                selectedElectrons == electrons &&
                selectedSubshells ==
                    readInteger(shell.at("subshell_count")),
                "Inconsistent shell occupation"
            );
        }

        for (const auto& subshell : subshells)
        {
            int n = readInteger(subshell.at("n"));
            int l = readInteger(subshell.at("l"));

            int electrons =
                readInteger(subshell.at("electrons"));

            require(
                n > 0 && l >= 0 && l <= 3 && l < n,
                "Invalid subshell quantum numbers"
            );

            require(
                electrons > 0 &&
                electrons <= 2 * (2 * l + 1),
                "Invalid subshell occupation"
            );

            require(
                shellIdentities.count(n) != 0 &&
                subshellIdentities.emplace(n, l).second,
                "Invalid subshell identity"
            );

            subshellElectrons += electrons;

            double effectiveCharge =
                readNumber(subshell.at("effective_charge"));

            require(
                effectiveCharge > 0.0 &&
                effectiveCharge <= atom.atomic_number,
                "Invalid effective charge"
            );

            validateRadii(subshell);

            validateMarkers(
                subshell.at("electron_markers"),
                electrons
            );

            validateSphereReferences(
                subshell.at("spheres"),
                meshes
            );

            const auto& nodes = subshell.at("radial_nodes");

            require(
                nodes.is_array() &&
                nodes.size() ==
                    static_cast<std::size_t>(n - l - 1),
                "Invalid radial nodes"
            );

            for (const auto& node : nodes)
            {
                require(
                    readNumber(node) > 0.0,
                    "Invalid radial node radius"
                );
            }

            validateRadialDistribution(subshell);

            int selectedOrbitals = 0;
            int selectedElectrons = 0;

            for (const auto& orbital : orbitals)
            {
                if (
                    readInteger(orbital.at("n")) == n &&
                    readInteger(orbital.at("l")) == l
                )
                {
                    ++selectedOrbitals;

                    selectedElectrons +=
                        readInteger(orbital.at("electrons"));
                }
            }

            require(
                selectedOrbitals == 2 * l + 1 &&
                selectedElectrons == electrons,
                "Inconsistent subshell orbitals"
            );
        }

        for (const auto& orbital : orbitals)
        {
            int n = readInteger(orbital.at("n"));
            int l = readInteger(orbital.at("l"));

            int index =
                readInteger(orbital.at("orbital_index"));

            int electrons =
                readInteger(orbital.at("electrons"));

            int spinUp =
                readInteger(orbital.at("spin_up"));

            int spinDown =
                readInteger(orbital.at("spin_down"));

            require(
                n > 0 &&
                l >= 0 &&
                l <= 3 &&
                l < n &&
                index >= 0 &&
                index < 2 * l + 1,
                "Invalid orbital quantum numbers"
            );

            require(
                subshellIdentities.count({n, l}) != 0 &&
                orbitalIdentities.emplace(n, l, index).second,
                "Invalid orbital identity"
            );

            require(
                electrons >= 0 &&
                electrons <= 2 &&
                spinUp >= 0 &&
                spinUp <= 1 &&
                spinDown >= 0 &&
                spinDown <= 1 &&
                spinUp + spinDown == electrons,
                "Invalid orbital occupation"
            );

            require(
                orbital.at("occupied").get<bool>() ==
                    (electrons > 0),
                "Inconsistent orbital occupation"
            );

            orbitalElectrons += electrons;

            if (electrons > 0)
                ++occupiedOrbitals;

            if (electrons == 1)
                ++unpairedElectrons;

            validateRadii(orbital);

            validateMarkers(
                orbital.at("electron_markers"),
                electrons
            );

            const auto& points =
                orbital.at("probability_points");

            validateCoordinates(points);

            require(
                !points.empty(),
                "Empty orbital probability cloud"
            );

            validateSurface(
                orbital.at("surface"),
                1.0
            );
        }

        require(
            shellElectrons == atom.electrons &&
            subshellElectrons == atom.electrons &&
            orbitalElectrons == atom.electrons,
            "Inconsistent electronic occupation"
        );

        require(
            occupiedOrbitals == atom.orbital_count &&
            unpairedElectrons == atom.unpaired_electrons,
            "Inconsistent orbital statistics"
        );

        const auto& surface = electronic.at("surface");

        if (atom.electrons == 0)
        {
            require(
                shells.empty() &&
                subshells.empty() &&
                orbitals.empty() &&
                surface.is_null(),
                "Electronic geometry without electrons"
            );
        }
        else
        {
            validateSurface(
                surface,
                static_cast<double>(atom.electrons)
            );
        }

        const auto& cloud = electronic.at("probability_cloud");

        require(
            cloud.is_array(),
            "Invalid total probability cloud"
        );

        std::set<std::tuple<int, int, int>> cloudIdentities;

        int cloudWeight = 0;

        for (const auto& reference : cloud)
        {
            int n = readInteger(reference.at("n"));
            int l = readInteger(reference.at("l"));

            int index =
                readInteger(reference.at("orbital_index"));

            int weight =
                readInteger(reference.at("weight"));

            require(
                cloudIdentities.emplace(n, l, index).second,
                "Duplicate probability cloud reference"
            );

            bool found = false;

            for (const auto& orbital : orbitals)
            {
                if (
                    readInteger(orbital.at("n")) == n &&
                    readInteger(orbital.at("l")) == l &&
                    readInteger(orbital.at("orbital_index")) ==
                        index
                )
                {
                    require(
                        weight > 0 &&
                        weight ==
                            readInteger(orbital.at("electrons")),
                        "Invalid probability cloud weight"
                    );

                    require(
                        reference.at("point_count")
                            .get<std::size_t>() ==
                        orbital.at("probability_points").size(),
                        "Invalid probability cloud point count"
                    );

                    found = true;
                    break;
                }
            }

            require(
                found,
                "Missing probability cloud reference"
            );

            cloudWeight += weight;
        }

        require(
            cloudWeight == atom.electrons,
            "Inconsistent probability cloud weight"
        );

        validateSphereReferences(
            electronic.at("spheres"),
            meshes
        );
    }
}

bool AtomicCatalog::parseCSVLine(
    const std::string& line,
    std::vector<std::string>& fields
)
{
    fields.clear();

    std::string field;

    bool quoted = false;
    bool closed = false;

    for (std::size_t i = 0; i < line.size(); ++i)
    {
        char c = line[i];

        if (quoted)
        {
            if (c == '"')
            {
                if (
                    i + 1 < line.size() &&
                    line[i + 1] == '"'
                )
                {
                    field += '"';
                    ++i;
                }
                else
                {
                    quoted = false;
                    closed = true;
                }
            }
            else
            {
                field += c;
            }
        }
        else if (c == ',')
        {
            fields.push_back(std::move(field));

            field.clear();
            closed = false;
        }
        else if (c == '"')
        {
            if (!field.empty() || closed)
                return false;

            quoted = true;
        }
        else
        {
            if (closed)
                return false;

            field += c;
        }
    }

    if (quoted)
        return false;

    fields.push_back(std::move(field));

    return true;
}

bool AtomicCatalog::validateHeader(
    const std::vector<std::string>& fields
)
{
    static const std::vector<std::string> expected =
    {
        "species_id",
        "name",
        "common_name",
        "symbol",
        "atomic_number",
        "mass_number",
        "charge",
        "protons",
        "neutrons",
        "electrons",
        "neutral_isotope_mass",
        "electron_configuration",
        "shell_count",
        "subshell_count",
        "orbital_count",
        "unpaired_electrons",
        "electronic_state",
        "electronic_spin",
        "nuclear_state",
        "nuclear_spin",
        "nuclear_stability",
        "nuclear_radius",
        "covalent_radius",
        "vdw_radius",
        "ionization_energy",
        "electron_affinity",
        "electronic_mean_radius",
        "electronic_radius_90",
        "electronic_radius_95",
        "electronic_radius_99",
        "nuclear_geometry",
        "shell_geometry",
        "subshell_geometry",
        "orbital_geometry",
        "electronic_geometry",
        "nuclear_method",
        "electronic_method"
    };

    return fields == expected;
}

bool AtomicCatalog::parseSpecies(
    const std::vector<std::string>& fields,
    AtomicSpecies& atom
)
{
    if (fields.size() != COLUMN_COUNT)
        return false;

    try
    {
        atom.species_id = parseInteger(fields[0]);

        atom.name = fields[1];
        atom.common_name = fields[2];
        atom.symbol = fields[3];

        atom.atomic_number = parseInteger(fields[4]);
        atom.mass_number = parseInteger(fields[5]);
        atom.charge = parseInteger(fields[6]);

        atom.protons = parseInteger(fields[7]);
        atom.neutrons = parseInteger(fields[8]);
        atom.electrons = parseInteger(fields[9]);

        atom.neutral_isotope_mass = parseDouble(fields[10]);

        atom.electron_configuration = fields[11];

        atom.shell_count = parseInteger(fields[12]);
        atom.subshell_count = parseInteger(fields[13]);
        atom.orbital_count = parseInteger(fields[14]);
        atom.unpaired_electrons = parseInteger(fields[15]);

        atom.electronic_state = fields[16];
        atom.electronic_spin = parseDouble(fields[17]);

        atom.nuclear_state = fields[18];
        atom.nuclear_spin = parseDouble(fields[19]);
        atom.nuclear_stability = parseBoolean(fields[20]);

        atom.nuclear_radius = parseDouble(fields[21]);

        atom.covalent_radius = parseOptionalDouble(fields[22]);
        atom.vdw_radius = parseOptionalDouble(fields[23]);

        atom.ionization_energy = parseOptionalDouble(fields[24]);
        atom.electron_affinity = parseOptionalDouble(fields[25]);

        atom.electronic_mean_radius =
            parseOptionalDouble(fields[26]);

        atom.electronic_radius_90 =
            parseOptionalDouble(fields[27]);

        atom.electronic_radius_95 =
            parseOptionalDouble(fields[28]);

        atom.electronic_radius_99 =
            parseOptionalDouble(fields[29]);

        atom.nuclear_geometry = Json::parse(fields[30]);
        atom.shell_geometry = Json::parse(fields[31]);
        atom.subshell_geometry = Json::parse(fields[32]);
        atom.orbital_geometry = Json::parse(fields[33]);
        atom.electronic_geometry = Json::parse(fields[34]);

        atom.nuclear_method = fields[35];
        atom.electronic_method = fields[36];
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "CSV parsing error: "
            << error.what()
            << '\n';

        return false;
    }

    return true;
}

bool AtomicCatalog::validateSpecies(
    const AtomicSpecies& atom
)
{
    try
    {
        require(
            atom.species_id > 0 &&
            atom.atomic_number > 0 &&
            atom.mass_number >= atom.atomic_number,
            "Invalid atomic identity"
        );

        require(
            !atom.name.empty() &&
            !atom.common_name.empty() &&
            !atom.symbol.empty() &&
            !atom.electron_configuration.empty() &&
            !atom.electronic_state.empty() &&
            !atom.nuclear_state.empty() &&
            !atom.nuclear_method.empty() &&
            !atom.electronic_method.empty(),
            "Missing atomic properties"
        );

        require(
            atom.protons == atom.atomic_number &&
            atom.neutrons ==
                atom.mass_number - atom.atomic_number &&
            atom.electrons >= 0 &&
            atom.electrons ==
                static_cast<long long>(atom.atomic_number) -
                atom.charge,
            "Invalid atomic composition"
        );

        require(
            atom.neutral_isotope_mass > 0.0 &&
            atom.nuclear_radius > 0.0 &&
            atom.electronic_spin >= 0.0 &&
            atom.nuclear_spin >= 0.0,
            "Invalid physical properties"
        );

        require(
            atom.shell_count >= 0 &&
            atom.subshell_count >= atom.shell_count &&
            atom.orbital_count >= atom.subshell_count &&
            atom.orbital_count <= atom.electrons &&
            atom.unpaired_electrons >= 0 &&
            atom.unpaired_electrons <= atom.orbital_count &&
            static_cast<long long>(atom.orbital_count) * 2 >=
                atom.electrons,
            "Invalid electronic statistics"
        );

        require(
            positiveOptional(atom.covalent_radius) &&
            positiveOptional(atom.vdw_radius) &&
            positiveOptional(atom.ionization_energy) &&
            positiveOptional(atom.electronic_mean_radius) &&
            positiveOptional(atom.electronic_radius_90) &&
            positiveOptional(atom.electronic_radius_95) &&
            positiveOptional(atom.electronic_radius_99),
            "Invalid optional physical properties"
        );

        if (atom.charge != 0)
        {
            require(
                !atom.covalent_radius &&
                !atom.vdw_radius,
                "Neutral radius assigned to ion"
            );
        }

        if (atom.electrons == 0)
        {
            require(
                atom.electron_configuration == "none" &&
                atom.electronic_state == "not_applicable" &&
                atom.electronic_spin == 0.0 &&
                atom.electronic_method == "not_applicable",
                "Invalid empty electronic state"
            );

            require(
                !atom.electronic_mean_radius &&
                !atom.electronic_radius_90 &&
                !atom.electronic_radius_95 &&
                !atom.electronic_radius_99 &&
                !atom.ionization_energy,
                "Electronic properties without electrons"
            );
        }
        else
        {
            require(
                atom.shell_count > 0 &&
                atom.electron_configuration != "none",
                "Invalid electronic configuration"
            );

            require(
                atom.electronic_mean_radius &&
                atom.electronic_radius_90 &&
                atom.electronic_radius_95 &&
                atom.electronic_radius_99,
                "Missing electronic radii"
            );

            require(
                *atom.electronic_radius_90 <=
                    *atom.electronic_radius_95 &&
                *atom.electronic_radius_95 <=
                    *atom.electronic_radius_99,
                "Invalid electronic radius order"
            );
        }

        validateElectronicGeometry(atom);
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Species validation error: "
            << atom.species_id
            << " | "
            << error.what()
            << '\n';

        return false;
    }

    return true;
}

bool AtomicCatalog::load(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);

    if (!file)
    {
        std::cerr
            << "Cannot open catalog: "
            << filePath
            << '\n';

        return false;
    }

    std::vector<AtomicSpecies> loaded;

    std::unordered_map<int, std::size_t> index;

    std::unordered_set<std::string> identities;

    std::string line;
    std::vector<std::string> fields;

    fields.reserve(COLUMN_COUNT);

    if (!std::getline(file, line))
        return false;

    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);

    if (!line.empty() && line.back() == '\r')
        line.pop_back();

    if (
        !parseCSVLine(line, fields) ||
        !validateHeader(fields)
    )
    {
        std::cerr << "Invalid catalog header.\n";

        return false;
    }

    std::size_t lineNumber = 1;

    while (std::getline(file, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            continue;

        AtomicSpecies atom;

        if (
            !parseCSVLine(line, fields) ||
            !parseSpecies(fields, atom) ||
            !validateSpecies(atom)
        )
        {
            std::cerr
                << "Invalid species at line "
                << lineNumber
                << '\n';

            return false;
        }

        std::string identity =
            std::to_string(atom.atomic_number) + ":" +
            std::to_string(atom.mass_number) + ":" +
            std::to_string(atom.charge) + ":" +
            atom.electronic_state + ":" +
            atom.nuclear_state;

        if (
            index.count(atom.species_id) ||
            !identities.insert(identity).second
        )
        {
            std::cerr
                << "Duplicate species at line "
                << lineNumber
                << '\n';

            return false;
        }

        index.emplace(
            atom.species_id,
            loaded.size()
        );

        loaded.push_back(std::move(atom));
    }

    if (file.bad() || !file.eof() || loaded.empty())
        return false;

    species = std::move(loaded);
    speciesIndex = std::move(index);

    return true;
}

const AtomicSpecies* AtomicCatalog::findById(
    int speciesId
) const
{
    auto it = speciesIndex.find(speciesId);

    if (it == speciesIndex.end())
        return nullptr;

    return &species[it->second];
}

const std::vector<AtomicSpecies>&
AtomicCatalog::getSpecies() const
{
    return species;
}

std::size_t AtomicCatalog::getSpeciesCount() const
{
    return species.size();
}

std::size_t AtomicCatalog::getElementCount() const
{
    std::unordered_set<int> elements;

    for (const auto& atom : species)
        elements.insert(atom.atomic_number);

    return elements.size();
}

bool AtomicCatalog::isEmpty() const
{
    return species.empty();
}

void AtomicCatalog::printSummary() const
{
    std::size_t neutrals = 0;
    std::size_t cations = 0;
    std::size_t anions = 0;

    std::size_t electrons = 0;
    std::size_t shells = 0;
    std::size_t subshells = 0;

    std::size_t orbitals = 0;
    std::size_t occupiedOrbitals = 0;
    std::size_t vacantOrbitals = 0;

    std::size_t points = 0;
    std::size_t surfaces = 0;
    std::size_t vertices = 0;
    std::size_t triangles = 0;

    double maximumError = 0.0;

    auto registerSurface =
        [&](const Json& surface)
        {
            if (surface.is_null())
                return;

            ++surfaces;

            vertices +=
                surface.at("vertex_count").get<std::size_t>();

            triangles +=
                surface.at("triangle_count").get<std::size_t>();

            maximumError = std::max(
                maximumError,
                surface.at("relative_integral_error").get<double>()
            );
        };

    for (const auto& atom : species)
    {
        if (atom.charge == 0)
            ++neutrals;
        else if (atom.charge > 0)
            ++cations;
        else
            ++anions;

        electrons += atom.electrons;
        shells += atom.shell_count;
        subshells += atom.subshell_count;

        for (const auto& orbital : atom.orbital_geometry)
        {
            ++orbitals;

            if (orbital.at("occupied").get<bool>())
                ++occupiedOrbitals;
            else
                ++vacantOrbitals;

            points += orbital.at("probability_points").size();

            registerSurface(orbital.at("surface"));
        }

        registerSurface(
            atom.electronic_geometry.at("surface")
        );
    }

    std::cout
        << "\n================================================\n"
        << "             ATOMIC SPECIES CATALOG\n"
        << "================================================\n"
        << "Species:             " << getSpeciesCount() << '\n'
        << "Elements:            " << getElementCount() << '\n'
        << "Columns:             " << COLUMN_COUNT << '\n'
        << "Neutrals:            " << neutrals << '\n'
        << "Cations:             " << cations << '\n'
        << "Anions:              " << anions << '\n'
        << "------------------------------------------------\n"
        << "Electrons:           " << electrons << '\n'
        << "Shells:              " << shells << '\n'
        << "Subshells:           " << subshells << '\n'
        << "Spatial orbitals:    " << orbitals << '\n'
        << "Occupied orbitals:   " << occupiedOrbitals << '\n'
        << "Vacant orbitals:     " << vacantOrbitals << '\n'
        << "Probability points:  " << points << '\n'
        << "Isosurfaces:         " << surfaces << '\n'
        << "Surface vertices:    " << vertices << '\n'
        << "Surface triangles:   " << triangles << '\n'
        << "Maximum error:       "
        << std::fixed
        << std::setprecision(4)
        << maximumError * 100.0
        << " %\n"
        << "================================================\n\n"
        << std::defaultfloat;
}