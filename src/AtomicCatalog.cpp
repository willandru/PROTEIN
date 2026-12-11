#include "AtomicCatalog.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <utility>


namespace
{
    using Json = nlohmann::json;

    void require(
        bool condition,
        const std::string& message
    )
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    int parseInteger(std::string_view value)
    {
        require(
            !value.empty(),
            "Empty integer"
        );

        int result = 0;

        const char* begin = value.data();
        const char* end = begin + value.size();

        const auto parsed = std::from_chars(
            begin,
            end,
            result
        );

        require(
            parsed.ec == std::errc{} &&
            parsed.ptr == end,
            "Invalid integer"
        );

        return result;
    }

    double parseDouble(const std::string& value)
    {
        require(
            !value.empty(),
            "Empty numeric value"
        );

        std::istringstream stream(value);

        stream.imbue(
            std::locale::classic()
        );

        double result = 0.0;

        stream >> std::noskipws >> result;

        require(
            !stream.fail() &&
            stream.eof() &&
            std::isfinite(result),
            "Invalid numeric value"
        );

        return result;
    }

    std::optional<double> parseOptionalDouble(
        const std::string& value
    )
    {
        if (value.empty())
            return std::nullopt;

        return parseDouble(value);
    }

    std::optional<int> parseOptionalInteger(
        const std::string& value
    )
    {
        if (value.empty())
            return std::nullopt;

        return parseInteger(value);
    }

    bool positive(double value) noexcept
    {
        return std::isfinite(value) &&
            value > 0.0;
    }

    bool positiveOptional(
        const std::optional<double>& value
    ) noexcept
    {
        return !value || positive(*value);
    }

    void normalizeLine(std::string& line)
    {
        if (!line.empty() &&
            line.back() == '\r')
        {
            line.pop_back();
        }
    }

    void removeUTF8BOM(std::string& line)
    {
        if (line.compare(
            0,
            3,
            "\xEF\xBB\xBF"
        ) == 0)
        {
            line.erase(0, 3);
        }
    }

    Json parseJSON(
        const std::string& value
    )
    {
        require(
            !value.empty(),
            "Empty JSON field"
        );

        return Json::parse(value);
    }

    int jsonInteger(const Json& value)
    {
        require(
            value.is_number_integer(),
            "Expected JSON integer"
        );

        if (value.is_number_unsigned())
        {
            const auto result =
                value.get<unsigned long long>();

            require(
                result <= static_cast<
                    unsigned long long
                >(std::numeric_limits<int>::max()),
                "JSON integer overflow"
            );

            return static_cast<int>(result);
        }

        const auto result =
            value.get<long long>();

        require(
            result >= std::numeric_limits<int>::min() &&
            result <= std::numeric_limits<int>::max(),
            "JSON integer overflow"
        );

        return static_cast<int>(result);
    }

    std::size_t jsonIndex(const Json& value)
    {
        require(
            value.is_number_integer(),
            "Expected nonnegative index"
        );

        if (value.is_number_unsigned())
        {
            const auto result =
                value.get<unsigned long long>();

            require(
                result <=
                    std::numeric_limits<std::size_t>::max(),
                "Index overflow"
            );

            return static_cast<std::size_t>(result);
        }

        const auto result =
            value.get<long long>();

        require(
            result >= 0,
            "Negative index"
        );

        require(
            static_cast<unsigned long long>(result) <=
                std::numeric_limits<std::size_t>::max(),
            "Index overflow"
        );

        return static_cast<std::size_t>(result);
    }

    double jsonDouble(const Json& value)
    {
        require(
            value.is_number(),
            "Expected JSON number"
        );

        const double result =
            value.get<double>();

        require(
            std::isfinite(result),
            "Nonfinite JSON number"
        );

        return result;
    }

    float jsonFloat(const Json& value)
    {
        const double result =
            jsonDouble(value);

        require(
            std::abs(result) <=
                std::numeric_limits<float>::max(),
            "Floating point overflow"
        );

        return static_cast<float>(result);
    }

    std::optional<double> optionalJSONDouble(
        const Json& object,
        const char* key
    )
    {
        if (!object.contains(key) ||
            object.at(key).is_null())
        {
            return std::nullopt;
        }

        return jsonDouble(
            object.at(key)
        );
    }

    std::optional<int> optionalJSONInteger(
        const Json& object,
        const char* key
    )
    {
        if (!object.contains(key) ||
            object.at(key).is_null())
        {
            return std::nullopt;
        }

        return jsonInteger(
            object.at(key)
        );
    }

    std::optional<std::size_t> optionalJSONIndex(
        const Json& object,
        const char* key
    )
    {
        if (!object.contains(key) ||
            object.at(key).is_null())
        {
            return std::nullopt;
        }

        return jsonIndex(
            object.at(key)
        );
    }

    AtomicRadii parseRadii(const Json& object)
    {
        AtomicRadii radii;

        radii.mean = jsonDouble(
            object.at("mean")
        );

        radii.rms = jsonDouble(
            object.at("rms")
        );

        radii.r90 = jsonDouble(
            object.at("r90")
        );

        radii.r95 = jsonDouble(
            object.at("r95")
        );

        radii.r99 = jsonDouble(
            object.at("r99")
        );

        return radii;
    }

    void validateRadii(const AtomicRadii& radii)
    {
        require(
            positive(radii.mean) &&
            positive(radii.rms) &&
            positive(radii.r90) &&
            positive(radii.r95) &&
            positive(radii.r99),
            "Invalid electronic radii"
        );

        require(
            radii.r90 <= radii.r95 &&
            radii.r95 <= radii.r99,
            "Invalid probability radius ordering"
        );
    }

    AtomicRotation parseRotation(
        const Json& object
    )
    {
        require(
            object.is_array() &&
            object.size() == 3,
            "Invalid rotation dimensions"
        );

        AtomicRotation rotation{};

        for (std::size_t row = 0; row < 3; ++row)
        {
            require(
                object[row].is_array() &&
                object[row].size() == 3,
                "Invalid rotation row"
            );

            for (
                std::size_t column = 0;
                column < 3;
                ++column
            )
            {
                rotation[row][column] =
                    jsonFloat(
                        object[row][column]
                    );
            }
        }

        return rotation;
    }

    void validateRotation(
        const AtomicRotation& rotation
    )
    {
        constexpr double tolerance = 1e-5;

        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                double product = 0.0;

                for (int k = 0; k < 3; ++k)
                {
                    product +=
                        static_cast<double>(
                            rotation[k][i]
                        ) *
                        rotation[k][j];
                }

                const double expected =
                    i == j ? 1.0 : 0.0;

                require(
                    std::abs(product - expected) <
                        tolerance,
                    "Nonorthogonal rotation"
                );
            }
        }

        const double determinant =
            rotation[0][0] *
            (
                rotation[1][1] * rotation[2][2] -
                rotation[1][2] * rotation[2][1]
            )
            -
            rotation[0][1] *
            (
                rotation[1][0] * rotation[2][2] -
                rotation[1][2] * rotation[2][0]
            )
            +
            rotation[0][2] *
            (
                rotation[1][0] * rotation[2][1] -
                rotation[1][1] * rotation[2][0]
            );

        require(
            std::abs(determinant - 1.0) <
                tolerance,
            "Invalid rotation determinant"
        );
    }

    std::vector<std::size_t> parseIndexList(
        const Json& object
    )
    {
        require(
            object.is_array(),
            "Expected index array"
        );

        std::vector<std::size_t> result;

        result.reserve(object.size());

        for (const auto& value : object)
        {
            result.push_back(
                jsonIndex(value)
            );
        }

        return result;
    }

    std::vector<AtomicVector> parseVectors(
        const Json& object
    )
    {
        require(
            object.is_array(),
            "Expected vector array"
        );

        std::vector<AtomicVector> result;

        result.reserve(object.size());

        for (const auto& value : object)
        {
            require(
                value.is_array() &&
                value.size() == 3,
                "Invalid vector dimensions"
            );

            result.push_back({
                jsonFloat(value[0]),
                jsonFloat(value[1]),
                jsonFloat(value[2])
            });
        }

        return result;
    }

    std::vector<AtomicTriangle> parseTriangles(
        const Json& object
    )
    {
        require(
            object.is_array(),
            "Expected triangle array"
        );

        std::vector<AtomicTriangle> result;

        result.reserve(object.size());

        for (const auto& value : object)
        {
            require(
                value.is_array() &&
                value.size() == 3,
                "Invalid triangle dimensions"
            );

            AtomicTriangle triangle{};

            for (std::size_t i = 0; i < 3; ++i)
            {
                const auto index =
                    jsonIndex(value[i]);

                require(
                    index <= std::numeric_limits<
                        unsigned int
                    >::max(),
                    "Triangle index overflow"
                );

                triangle[i] =
                    static_cast<unsigned int>(
                        index
                    );
            }

            result.push_back(triangle);
        }

        return result;
    }

    std::vector<int> parsePhase(
        const Json& object
    )
    {
        require(
            object.is_array(),
            "Expected phase array"
        );

        std::vector<int> result;

        result.reserve(object.size());

        for (const auto& value : object)
        {
            const int phase =
                jsonInteger(value);

            require(
                phase >= -1 && phase <= 1,
                "Invalid orbital phase"
            );

            result.push_back(phase);
        }

        return result;
    }

    AtomicGeometryType parseGeometryType(
        const std::string& value
    )
    {
        if (value == "sphere")
            return AtomicGeometryType::Sphere;

        if (value == "nuclear_markers")
            return AtomicGeometryType::NuclearMarkers;

        if (value == "orbital_surface")
            return AtomicGeometryType::OrbitalSurface;

        if (value == "orbital_cloud")
            return AtomicGeometryType::OrbitalCloud;

        if (value == "orbital_markers")
            return AtomicGeometryType::OrbitalMarkers;

        if (value == "total_density")
            return AtomicGeometryType::TotalDensity;

        throw std::runtime_error(
            "Unknown geometry type: " + value
        );
    }

    AtomicGeometryPrimitive parsePrimitive(
        const std::string& value
    )
    {
        if (value == "analytic_sphere")
            return AtomicGeometryPrimitive::AnalyticSphere;

        if (value == "analytic_spheres")
            return AtomicGeometryPrimitive::AnalyticSpheres;

        if (value == "sphere_instances")
            return AtomicGeometryPrimitive::SphereInstances;

        if (value == "geometry_reference")
            return AtomicGeometryPrimitive::GeometryReference;

        if (value == "points")
            return AtomicGeometryPrimitive::Points;

        if (value == "triangles")
            return AtomicGeometryPrimitive::Triangles;

        throw std::runtime_error(
            "Unknown geometry primitive: " + value
        );
    }

    const char* geometryTypeName(
        AtomicGeometryType type
    ) noexcept
    {
        switch (type)
        {
            case AtomicGeometryType::Sphere:
                return "sphere";

            case AtomicGeometryType::NuclearMarkers:
                return "nuclear_markers";

            case AtomicGeometryType::OrbitalSurface:
                return "orbital_surface";

            case AtomicGeometryType::OrbitalCloud:
                return "orbital_cloud";

            case AtomicGeometryType::OrbitalMarkers:
                return "orbital_markers";

            case AtomicGeometryType::TotalDensity:
                return "total_density";
        }

        return "unknown";
    }

    const char* primitiveName(
        AtomicGeometryPrimitive primitive
    ) noexcept
    {
        switch (primitive)
        {
            case AtomicGeometryPrimitive::AnalyticSphere:
                return "analytic_sphere";

            case AtomicGeometryPrimitive::AnalyticSpheres:
                return "analytic_spheres";

            case AtomicGeometryPrimitive::SphereInstances:
                return "sphere_instances";

            case AtomicGeometryPrimitive::GeometryReference:
                return "geometry_reference";

            case AtomicGeometryPrimitive::Points:
                return "points";

            case AtomicGeometryPrimitive::Triangles:
                return "triangles";
        }

        return "unknown";
    }

    AtomicParticleType parseParticleType(
        const std::string& value
    )
    {
        if (value == "proton")
            return AtomicParticleType::Proton;

        if (value == "neutron")
            return AtomicParticleType::Neutron;

        throw std::runtime_error(
            "Unknown nuclear particle: " + value
        );
    }

    AtomicGeometryParameters parseParameters(
        const Json& object
    )
    {
        require(
            object.is_object(),
            "Invalid geometry parameters"
        );

        AtomicGeometryParameters parameters;

        parameters.sphere_id =
            optionalJSONInteger(
                object,
                "sphere_id"
            );

        parameters.geometry_id =
            optionalJSONInteger(
                object,
                "geometry_id"
            );

        parameters.radius =
            optionalJSONDouble(
                object,
                "radius"
            );

        parameters.containment =
            optionalJSONDouble(
                object,
                "containment"
            );

        parameters.integration_error =
            optionalJSONDouble(
                object,
                "integration_error"
            );

        parameters.geometric_error =
            optionalJSONDouble(
                object,
                "geometric_error"
            );

        parameters.reduction =
            optionalJSONDouble(
                object,
                "reduction"
            );

        parameters.original_triangles =
            optionalJSONIndex(
                object,
                "original_triangles"
            );

        parameters.stored_triangles =
            optionalJSONIndex(
                object,
                "stored_triangles"
            );

        parameters.capacity =
            optionalJSONInteger(
                object,
                "capacity"
            );

        if (object.contains("scale"))
        {
            parameters.scale = jsonDouble(
                object.at("scale")
            );
        }

        if (object.contains("rotation"))
        {
            parameters.rotation = parseRotation(
                object.at("rotation")
            );
        }

        if (object.contains("use_phase"))
        {
            parameters.use_phase =
                object.at("use_phase").get<bool>();
        }

        if (object.contains("coordinate_system"))
        {
            parameters.coordinate_system =
                object.at(
                    "coordinate_system"
                ).get<std::string>();
        }

        if (object.contains("surfaces"))
        {
            const auto& surfaces =
                object.at("surfaces");

            require(
                surfaces.is_array(),
                "Invalid analytic surfaces"
            );

            parameters.surfaces.reserve(
                surfaces.size()
            );

            for (const auto& value : surfaces)
            {
                AtomicAnalyticSurface surface;

                surface.radius = jsonDouble(
                    value.at("radius")
                );

                surface.outward =
                    value.at("outward").get<bool>();

                if (value.contains("phase"))
                {
                    surface.phase = jsonInteger(
                        value.at("phase")
                    );
                }

                parameters.surfaces.push_back(
                    surface
                );
            }
        }

        if (object.contains("particle_types"))
        {
            const auto& types =
                object.at("particle_types");

            require(
                types.is_array(),
                "Invalid particle type array"
            );

            parameters.particle_types.reserve(
                types.size()
            );

            for (const auto& value : types)
            {
                parameters.particle_types.push_back(
                    parseParticleType(
                        value.get<std::string>()
                    )
                );
            }
        }

        return parameters;
    }

    AtomicOrbital parseOrbital(
        const Json& object
    )
    {
        AtomicOrbital orbital;

        orbital.n = jsonInteger(
            object.at("n")
        );

        orbital.l = jsonInteger(
            object.at("l")
        );

        orbital.index = jsonInteger(
            object.at("index")
        );

        orbital.type =
            object.at("type").get<std::string>();

        orbital.electrons = jsonInteger(
            object.at("electrons")
        );

        orbital.scale = jsonDouble(
            object.at("scale")
        );

        orbital.rotation = parseRotation(
            object.at("rotation")
        );

        orbital.radii = parseRadii(
            object.at("radii")
        );

        orbital.surface_id = jsonInteger(
            object.at("surface_id")
        );

        orbital.cloud_id = jsonInteger(
            object.at("cloud_id")
        );

        orbital.markers_id = jsonInteger(
            object.at("markers_id")
        );

        return orbital;
    }

    AtomicSubshell parseSubshell(
        const Json& object
    )
    {
        AtomicSubshell subshell;

        subshell.n = jsonInteger(
            object.at("n")
        );

        subshell.l = jsonInteger(
            object.at("l")
        );

        subshell.type =
            object.at("type").get<std::string>();

        subshell.electrons = jsonInteger(
            object.at("electrons")
        );

        subshell.radii = parseRadii(
            object.at("radii")
        );

        subshell.orbital_indices = parseIndexList(
            object.at("orbital_indices")
        );

        return subshell;
    }

    AtomicShell parseShell(
        const Json& object
    )
    {
        AtomicShell shell;

        shell.n = jsonInteger(
            object.at("n")
        );

        shell.electrons = jsonInteger(
            object.at("electrons")
        );

        shell.radii = parseRadii(
            object.at("radii")
        );

        shell.subshell_indices = parseIndexList(
            object.at("subshell_indices")
        );

        return shell;
    }

    template<typename T, typename Parser>
    std::vector<T> parseObjectArray(
        const std::string& serialized,
        Parser parser
    )
    {
        const Json object =
            parseJSON(serialized);

        require(
            object.is_array(),
            "Expected JSON object array"
        );

        std::vector<T> result;

        result.reserve(object.size());

        for (const auto& value : object)
        {
            require(
                value.is_object(),
                "Invalid JSON array member"
            );

            result.push_back(
                parser(value)
            );
        }

        return result;
    }

    void validateMembership(
        const std::vector<int>& membership,
        const char* message
    )
    {
        for (int count : membership)
        {
            require(
                count == 1,
                message
            );
        }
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
        const char c = line[i];

        if (quoted)
        {
            if (c != '"')
            {
                field += c;
                continue;
            }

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

            continue;
        }

        if (c == ',')
        {
            fields.push_back(
                std::move(field)
            );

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

    fields.push_back(
        std::move(field)
    );

    return true;
}


bool AtomicCatalog::validateSpeciesHeader(
    const std::vector<std::string>& fields
)
{
    static constexpr std::array<
        std::string_view,
        SPECIES_COLUMN_COUNT
    > expected =
    {
        "species_id",
        "name",
        "symbol",
        "protons",
        "neutrons",
        "electrons",
        "nuclear_radius",
        "atomic_radius",
        "covalent_radius",
        "vdw_radius",
        "shells",
        "subshells",
        "orbitals",
        "nuclear_geometry_id",
        "density_geometry_id"
    };

    return fields.size() == expected.size() &&
        std::equal(
            fields.begin(),
            fields.end(),
            expected.begin()
        );
}


bool AtomicCatalog::validateGeometryHeader(
    const std::vector<std::string>& fields
)
{
    static constexpr std::array<
        std::string_view,
        GEOMETRY_COLUMN_COUNT
    > expected =
    {
        "geometry_id",
        "name",
        "type",
        "primitive",
        "parameters",
        "vertices",
        "normals",
        "indices",
        "phase"
    };

    return fields.size() == expected.size() &&
        std::equal(
            fields.begin(),
            fields.end(),
            expected.begin()
        );
}


AtomicSpecies AtomicCatalog::parseSpecies(
    const std::vector<std::string>& fields
)
{
    require(
        fields.size() == SPECIES_COLUMN_COUNT,
        "Invalid species column count"
    );

    AtomicSpecies atom;

    atom.species_id =
        parseInteger(fields[0]);

    atom.name = fields[1];
    atom.symbol = fields[2];

    atom.protons =
        parseInteger(fields[3]);

    atom.neutrons =
        parseInteger(fields[4]);

    atom.electrons =
        parseInteger(fields[5]);

    atom.nuclear_radius =
        parseDouble(fields[6]);

    atom.atomic_radius =
        parseOptionalDouble(fields[7]);

    atom.covalent_radius =
        parseOptionalDouble(fields[8]);

    atom.vdw_radius =
        parseOptionalDouble(fields[9]);

    atom.shells =
        parseObjectArray<AtomicShell>(
            fields[10],
            parseShell
        );

    atom.subshells =
        parseObjectArray<AtomicSubshell>(
            fields[11],
            parseSubshell
        );

    atom.orbitals =
        parseObjectArray<AtomicOrbital>(
            fields[12],
            parseOrbital
        );

    atom.nuclear_geometry_id =
        parseInteger(fields[13]);

    atom.density_geometry_id =
        parseOptionalInteger(fields[14]);

    return atom;
}


AtomicGeometryResource AtomicCatalog::parseGeometry(
    const std::vector<std::string>& fields
)
{
    require(
        fields.size() == GEOMETRY_COLUMN_COUNT,
        "Invalid geometry column count"
    );

    AtomicGeometryResource resource;

    resource.geometry_id =
        parseInteger(fields[0]);

    resource.name = fields[1];

    resource.type =
        parseGeometryType(fields[2]);

    resource.primitive =
        parsePrimitive(fields[3]);

    resource.parameters =
        parseParameters(
            parseJSON(fields[4])
        );

    resource.vertices =
        parseVectors(
            parseJSON(fields[5])
        );

    resource.normals =
        parseVectors(
            parseJSON(fields[6])
        );

    resource.indices =
        parseTriangles(
            parseJSON(fields[7])
        );

    resource.phase =
        parsePhase(
            parseJSON(fields[8])
        );

    return resource;
}


void AtomicCatalog::loadSpeciesFile(
    const std::string& filePath
)
{
    std::ifstream file(
        filePath,
        std::ios::binary
    );

    require(
        static_cast<bool>(file),
        "Cannot open species catalog: " + filePath
    );

    std::vector<std::string> fields;

    fields.reserve(
        SPECIES_COLUMN_COUNT
    );

    std::string line;

    std::size_t lineNumber = 1;

    try
    {
        require(
            static_cast<bool>(
                std::getline(file, line)
            ),
            "Empty species catalog"
        );

        removeUTF8BOM(line);
        normalizeLine(line);

        require(
            parseCSVLine(line, fields) &&
            validateSpeciesHeader(fields),
            "Invalid species catalog header"
        );

        while (std::getline(file, line))
        {
            ++lineNumber;

            normalizeLine(line);

            if (line.empty())
                continue;

            require(
                parseCSVLine(line, fields),
                "Malformed species CSV row"
            );

            AtomicSpecies atom =
                parseSpecies(fields);

            require(
                speciesIndex.emplace(
                    atom.species_id,
                    species.size()
                ).second,
                "Duplicate species ID"
            );

            species.push_back(
                std::move(atom)
            );
        }

        require(
            !file.bad() && file.eof(),
            "Species catalog reading error"
        );

        require(
            !species.empty(),
            "No atomic species found"
        );
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(
            filePath +
            ":" +
            std::to_string(lineNumber) +
            ": " +
            error.what()
        );
    }
}


void AtomicCatalog::loadGeometryFile(
    const std::string& filePath
)
{
    std::ifstream file(
        filePath,
        std::ios::binary
    );

    require(
        static_cast<bool>(file),
        "Cannot open geometry catalog: " + filePath
    );

    std::vector<std::string> fields;

    fields.reserve(
        GEOMETRY_COLUMN_COUNT
    );

    std::string line;

    std::size_t lineNumber = 1;

    try
    {
        require(
            static_cast<bool>(
                std::getline(file, line)
            ),
            "Empty geometry catalog"
        );

        removeUTF8BOM(line);
        normalizeLine(line);

        require(
            parseCSVLine(line, fields) &&
            validateGeometryHeader(fields),
            "Invalid geometry catalog header"
        );

        while (std::getline(file, line))
        {
            ++lineNumber;

            normalizeLine(line);

            if (line.empty())
                continue;

            require(
                parseCSVLine(line, fields),
                "Malformed geometry CSV row"
            );

            AtomicGeometryResource resource =
                parseGeometry(fields);

            require(
                geometryIndex.emplace(
                    resource.geometry_id,
                    geometryResources.size()
                ).second,
                "Duplicate geometry ID"
            );

            geometryResources.push_back(
                std::move(resource)
            );
        }

        require(
            !file.bad() && file.eof(),
            "Geometry catalog reading error"
        );

        require(
            !geometryResources.empty(),
            "No geometry resources found"
        );
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(
            filePath +
            ":" +
            std::to_string(lineNumber) +
            ": " +
            error.what()
        );
    }
}


const AtomicGeometryResource&
AtomicCatalog::requireGeometry(
    int geometryId,
    AtomicGeometryType expectedType
) const
{
    const auto* resource =
        findGeometryById(geometryId);

    require(
        resource != nullptr,
        "Missing geometry ID: " +
            std::to_string(geometryId)
    );

    require(
        resource->type == expectedType,
        "Unexpected geometry type for ID: " +
            std::to_string(geometryId)
    );

    return *resource;
}


void AtomicCatalog::validateGeometry(
    const AtomicGeometryResource& resource
) const
{
    require(
        resource.geometry_id > 0,
        "Invalid geometry ID"
    );

    require(
        !resource.name.empty(),
        "Missing geometry name"
    );

    const auto& parameters =
        resource.parameters;

    const auto& vertices =
        resource.vertices;

    const auto& normals =
        resource.normals;

    const auto& indices =
        resource.indices;

    const auto& phase =
        resource.phase;

    require(
        positive(parameters.scale),
        "Invalid geometry scale"
    );

    require(
        positiveOptional(parameters.radius),
        "Invalid geometry radius"
    );

    if (parameters.containment)
    {
        require(
            *parameters.containment > 0.0 &&
            *parameters.containment < 1.0,
            "Invalid containment probability"
        );
    }

    if (parameters.integration_error)
    {
        require(
            *parameters.integration_error >= 0.0 &&
            *parameters.integration_error <= 0.020001,
            "Invalid density integration error"
        );
    }

    if (parameters.geometric_error)
    {
        require(
            *parameters.geometric_error >= 0.0 &&
            *parameters.geometric_error <= 0.035001,
            "Invalid geometric approximation error"
        );
    }

    if (parameters.reduction)
    {
        require(
            *parameters.reduction >= 0.0 &&
            *parameters.reduction <= 1.0,
            "Invalid mesh reduction"
        );
    }

    if (parameters.stored_triangles)
    {
        require(
            *parameters.stored_triangles ==
                indices.size(),
            "Stored triangle count mismatch"
        );
    }

    if (parameters.original_triangles)
    {
        require(
            *parameters.original_triangles >=
                indices.size(),
            "Invalid original triangle count"
        );
    }

    if (!normals.empty())
    {
        require(
            normals.size() == vertices.size(),
            "Invalid normal count"
        );

        for (const auto& normal : normals)
        {
            const double length =
                std::sqrt(
                    static_cast<double>(normal[0]) *
                        normal[0] +
                    static_cast<double>(normal[1]) *
                        normal[1] +
                    static_cast<double>(normal[2]) *
                        normal[2]
                );

            require(
                std::abs(length - 1.0) < 1e-4,
                "Nonnormalized geometry normal"
            );
        }
    }

    for (const auto& triangle : indices)
    {
        require(
            triangle[0] < vertices.size() &&
            triangle[1] < vertices.size() &&
            triangle[2] < vertices.size(),
            "Triangle index out of range"
        );

        require(
            triangle[0] != triangle[1] &&
            triangle[1] != triangle[2] &&
            triangle[2] != triangle[0],
            "Degenerate triangle indices"
        );
    }

    require(
        phase.empty() ||
        phase.size() == vertices.size(),
        "Invalid phase count"
    );

    if (parameters.sphere_id)
    {
        require(
            *parameters.sphere_id <
                resource.geometry_id,
            "Forward or cyclic sphere reference"
        );

        const auto& sphere =
            requireGeometry(
                *parameters.sphere_id,
                AtomicGeometryType::Sphere
            );

        require(
            sphere.primitive ==
                AtomicGeometryPrimitive::AnalyticSphere,
            "Invalid sphere resource"
        );
    }

    if (parameters.geometry_id)
    {
        require(
            *parameters.geometry_id <
                resource.geometry_id,
            "Forward or cyclic geometry reference"
        );

        require(
            findGeometryById(
                *parameters.geometry_id
            ) != nullptr,
            "Missing referenced geometry"
        );
    }

    switch (resource.primitive)
    {
        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            require(
                resource.type ==
                    AtomicGeometryType::Sphere,
                "Invalid analytic sphere type"
            );

            require(
                parameters.radius.has_value(),
                "Missing analytic sphere radius"
            );

            require(
                vertices.empty() &&
                normals.empty() &&
                indices.empty() &&
                phase.empty(),
                "Redundant analytic sphere data"
            );

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            require(
                resource.type ==
                    AtomicGeometryType::OrbitalSurface ||
                resource.type ==
                    AtomicGeometryType::TotalDensity,
                "Invalid analytic surface type"
            );

            require(
                parameters.sphere_id.has_value(),
                "Missing analytic sphere reference"
            );

            require(
                !parameters.surfaces.empty(),
                "Missing analytic surfaces"
            );

            require(
                vertices.empty() &&
                normals.empty() &&
                indices.empty() &&
                phase.empty(),
                "Redundant analytic surface data"
            );

            double previousRadius = 0.0;

            for (
                const auto& surface :
                parameters.surfaces
            )
            {
                require(
                    positive(surface.radius),
                    "Invalid analytic surface radius"
                );

                require(
                    surface.radius > previousRadius,
                    "Invalid analytic surface ordering"
                );

                require(
                    surface.phase >= -1 &&
                    surface.phase <= 1,
                    "Invalid analytic surface phase"
                );

                previousRadius =
                    surface.radius;
            }

            break;
        }

        case AtomicGeometryPrimitive::SphereInstances:
        {
            require(
                resource.type ==
                    AtomicGeometryType::NuclearMarkers ||
                resource.type ==
                    AtomicGeometryType::OrbitalMarkers,
                "Invalid sphere instance type"
            );

            require(
                parameters.sphere_id.has_value(),
                "Missing sphere instance reference"
            );

            require(
                !vertices.empty() &&
                normals.empty() &&
                indices.empty() &&
                phase.empty(),
                "Invalid sphere instance data"
            );

            if (
                resource.type ==
                AtomicGeometryType::NuclearMarkers
            )
            {
                require(
                    parameters.particle_types.size() ==
                        vertices.size(),
                    "Invalid nuclear particle count"
                );
            }

            if (
                resource.type ==
                AtomicGeometryType::OrbitalMarkers
            )
            {
                require(
                    parameters.capacity.has_value() &&
                    *parameters.capacity == 2 &&
                    vertices.size() == 2,
                    "Invalid orbital marker capacity"
                );
            }

            break;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            require(
                resource.type ==
                    AtomicGeometryType::TotalDensity,
                "Invalid geometry reference type"
            );

            require(
                parameters.geometry_id.has_value(),
                "Missing geometry reference"
            );

            requireGeometry(
                *parameters.geometry_id,
                AtomicGeometryType::OrbitalSurface
            );

            require(
                vertices.empty() &&
                normals.empty() &&
                indices.empty() &&
                phase.empty(),
                "Redundant referenced geometry data"
            );

            validateRotation(
                parameters.rotation
            );

            break;
        }

        case AtomicGeometryPrimitive::Points:
        {
            require(
                resource.type ==
                    AtomicGeometryType::OrbitalCloud,
                "Invalid point cloud type"
            );

            require(
                !vertices.empty() &&
                normals.empty() &&
                indices.empty() &&
                phase.empty(),
                "Invalid point cloud data"
            );

            break;
        }

        case AtomicGeometryPrimitive::Triangles:
        {
            require(
                resource.type ==
                    AtomicGeometryType::OrbitalSurface ||
                resource.type ==
                    AtomicGeometryType::TotalDensity,
                "Invalid triangle mesh type"
            );

            require(
                !vertices.empty() &&
                !normals.empty() &&
                !indices.empty(),
                "Incomplete triangle mesh"
            );

            if (
                resource.type ==
                AtomicGeometryType::OrbitalSurface
            )
            {
                require(
                    phase.size() == vertices.size(),
                    "Missing orbital surface phase"
                );
            }

            break;
        }
    }
}


void AtomicCatalog::validateSpecies(
    const AtomicSpecies& atom
) const
{
    require(
        atom.species_id > 0,
        "Invalid species ID"
    );

    require(
        !atom.name.empty() &&
        !atom.symbol.empty(),
        "Missing species identity"
    );

    require(
        atom.protons > 0 &&
        atom.neutrons >= 0 &&
        atom.electrons >= 0,
        "Invalid atomic composition"
    );

    require(
        atom.neutrons <=
            std::numeric_limits<int>::max() -
            atom.protons,
        "Mass number overflow"
    );

    require(
        positive(atom.nuclear_radius),
        "Invalid nuclear radius"
    );

    require(
        positiveOptional(atom.atomic_radius) &&
        positiveOptional(atom.covalent_radius) &&
        positiveOptional(atom.vdw_radius),
        "Invalid atomic radius"
    );

    if (!atom.isNeutral())
    {
        require(
            !atom.covalent_radius &&
            !atom.vdw_radius,
            "Neutral radius assigned to ion"
        );
    }

    std::set<std::tuple<int, int, int>>
        orbitalIdentities;

    long long totalElectrons = 0;

    for (const auto& orbital : atom.orbitals)
    {
        require(
            orbital.validQuantumNumbers(),
            "Invalid orbital quantum numbers"
        );

        require(
            !orbital.type.empty(),
            "Missing orbital type"
        );

        require(
            orbital.electrons >= 0 &&
            orbital.electrons <= 2,
            "Invalid orbital occupation"
        );

        require(
            orbitalIdentities.emplace(
                orbital.n,
                orbital.l,
                orbital.index
            ).second,
            "Duplicate orbital identity"
        );

        require(
            positive(orbital.scale),
            "Invalid orbital scale"
        );

        validateRadii(
            orbital.radii
        );

        validateRotation(
            orbital.rotation
        );

        requireGeometry(
            orbital.surface_id,
            AtomicGeometryType::OrbitalSurface
        );

        requireGeometry(
            orbital.cloud_id,
            AtomicGeometryType::OrbitalCloud
        );

        const auto& markers =
            requireGeometry(
                orbital.markers_id,
                AtomicGeometryType::OrbitalMarkers
            );

        require(
            markers.vertices.size() == 2,
            "Invalid orbital markers"
        );

        totalElectrons +=
            orbital.electrons;
    }

    require(
        totalElectrons == atom.electrons,
        "Atomic electron count mismatch"
    );

    std::vector<int> orbitalMembership(
        atom.orbitals.size(),
        0
    );

    std::set<std::pair<int, int>>
        subshellIdentities;

    for (const auto& subshell : atom.subshells)
    {
        require(
            subshell.validQuantumNumbers(),
            "Invalid subshell quantum numbers"
        );

        require(
            subshell.type ==
                AtomicNotation::subshellLabel(
                    subshell.n,
                    subshell.l
                ),
            "Invalid subshell label"
        );

        require(
            subshellIdentities.emplace(
                subshell.n,
                subshell.l
            ).second,
            "Duplicate subshell identity"
        );

        require(
            subshell.orbital_indices.size() ==
                static_cast<std::size_t>(
                    2 * subshell.l + 1
                ),
            "Invalid subshell degeneracy"
        );

        require(
            subshell.electrons > 0 &&
            subshell.electrons <=
                subshell.capacity(),
            "Invalid subshell occupation"
        );

        validateRadii(
            subshell.radii
        );

        int occupation = 0;

        for (
            std::size_t index :
            subshell.orbital_indices
        )
        {
            require(
                index < atom.orbitals.size(),
                "Invalid orbital membership index"
            );

            const auto& orbital =
                atom.orbitals[index];

            require(
                orbital.n == subshell.n &&
                orbital.l == subshell.l,
                "Incorrect subshell membership"
            );

            ++orbitalMembership[index];

            occupation +=
                orbital.electrons;
        }

        require(
            occupation == subshell.electrons,
            "Subshell electron count mismatch"
        );
    }

    validateMembership(
        orbitalMembership,
        "Invalid orbital membership"
    );

    std::vector<int> subshellMembership(
        atom.subshells.size(),
        0
    );

    std::set<int> shellIdentities;

    for (const auto& shell : atom.shells)
    {
        require(
            shell.n > 0,
            "Invalid shell quantum number"
        );

        require(
            shellIdentities.insert(
                shell.n
            ).second,
            "Duplicate shell identity"
        );

        require(
            !shell.subshell_indices.empty(),
            "Empty electronic shell"
        );

        require(
            shell.electrons > 0,
            "Invalid shell occupation"
        );

        validateRadii(
            shell.radii
        );

        long long occupation = 0;

        for (
            std::size_t index :
            shell.subshell_indices
        )
        {
            require(
                index < atom.subshells.size(),
                "Invalid subshell membership index"
            );

            const auto& subshell =
                atom.subshells[index];

            require(
                subshell.n == shell.n,
                "Incorrect shell membership"
            );

            ++subshellMembership[index];

            occupation +=
                subshell.electrons;
        }

        require(
            occupation == shell.electrons,
            "Shell electron count mismatch"
        );
    }

    validateMembership(
        subshellMembership,
        "Invalid subshell membership"
    );

    const auto& nucleus =
        requireGeometry(
            atom.nuclear_geometry_id,
            AtomicGeometryType::NuclearMarkers
        );

    const auto& particles =
        nucleus.parameters.particle_types;

    const auto protonCount =
        std::count(
            particles.begin(),
            particles.end(),
            AtomicParticleType::Proton
        );

    const auto neutronCount =
        std::count(
            particles.begin(),
            particles.end(),
            AtomicParticleType::Neutron
        );

    require(
        protonCount == atom.protons,
        "Nuclear proton count mismatch"
    );

    require(
        neutronCount == atom.neutrons,
        "Nuclear neutron count mismatch"
    );

    if (atom.electrons > 0)
    {
        require(
            atom.atomic_radius.has_value(),
            "Missing electronic radius"
        );

        require(
            atom.density_geometry_id.has_value(),
            "Missing electronic density geometry"
        );

        requireGeometry(
            *atom.density_geometry_id,
            AtomicGeometryType::TotalDensity
        );
    }
    else
    {
        require(
            !atom.atomic_radius &&
            !atom.density_geometry_id,
            "Electronic data assigned to bare nucleus"
        );

        require(
            atom.shells.empty() &&
            atom.subshells.empty() &&
            atom.orbitals.empty(),
            "Electronic structure assigned to bare nucleus"
        );
    }
}


void AtomicCatalog::validateCatalog() const
{
    require(
        !species.empty(),
        "Empty species catalog"
    );

    require(
        !geometryResources.empty(),
        "Empty geometry catalog"
    );

    require(
        speciesIndex.size() == species.size(),
        "Invalid species index"
    );

    require(
        geometryIndex.size() ==
            geometryResources.size(),
        "Invalid geometry index"
    );

    for (const auto& resource : geometryResources)
    {
        try
        {
            validateGeometry(resource);
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(
                "Geometry " +
                std::to_string(
                    resource.geometry_id
                ) +
                " (" +
                resource.name +
                "): " +
                error.what()
            );
        }
    }

    std::set<std::tuple<int, int, int>>
        speciesIdentities;

    std::unordered_set<std::string>
        symbols;

    for (const auto& atom : species)
    {
        try
        {
            validateSpecies(atom);

            require(
                speciesIdentities.emplace(
                    atom.protons,
                    atom.neutrons,
                    atom.electrons
                ).second,
                "Duplicate atomic composition"
            );

            require(
                symbols.insert(
                    atom.symbol
                ).second,
                "Duplicate atomic symbol"
            );
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(
                "Species " +
                std::to_string(
                    atom.species_id
                ) +
                " (" +
                atom.name +
                "): " +
                error.what()
            );
        }
    }
}


bool AtomicCatalog::load(
    const std::string& speciesPath
)
{
    const std::filesystem::path path(
        speciesPath
    );

    const auto geometryPath =
        path.parent_path() /
        "atomic_geometry.csv";

    return load(
        speciesPath,
        geometryPath.string()
    );
}


bool AtomicCatalog::load(
    const std::string& speciesPath,
    const std::string& geometryPath
)
{
    try
    {
        AtomicCatalog loaded;

        loaded.loadGeometryFile(
            geometryPath
        );

        loaded.loadSpeciesFile(
            speciesPath
        );

        loaded.validateCatalog();

        species.swap(
            loaded.species
        );

        geometryResources.swap(
            loaded.geometryResources
        );

        speciesIndex.swap(
            loaded.speciesIndex
        );

        geometryIndex.swap(
            loaded.geometryIndex
        );

        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "\nAtomic catalog loading failed\n"
            << "Species file: "
            << speciesPath << '\n'
            << "Geometry file: "
            << geometryPath << '\n'
            << "Reason: "
            << error.what() << '\n';

        return false;
    }
}


const AtomicSpecies* AtomicCatalog::findById(
    int speciesId
) const noexcept
{
    const auto it =
        speciesIndex.find(speciesId);

    return it == speciesIndex.end()
        ? nullptr
        : &species[it->second];
}


const AtomicGeometryResource*
AtomicCatalog::findGeometryById(
    int geometryId
) const noexcept
{
    const auto it =
        geometryIndex.find(geometryId);

    return it == geometryIndex.end()
        ? nullptr
        : &geometryResources[it->second];
}


const std::vector<AtomicSpecies>&
AtomicCatalog::getSpecies() const noexcept
{
    return species;
}


const std::vector<AtomicGeometryResource>&
AtomicCatalog::getGeometryResources() const noexcept
{
    return geometryResources;
}


std::size_t AtomicCatalog::getSpeciesCount() const noexcept
{
    return species.size();
}


std::size_t AtomicCatalog::getElementCount() const
{
    std::unordered_set<int> elements;

    for (const auto& atom : species)
    {
        elements.insert(
            atom.protons
        );
    }

    return elements.size();
}


std::size_t AtomicCatalog::getGeometryCount() const noexcept
{
    return geometryResources.size();
}


std::size_t AtomicCatalog::getVertexCount() const noexcept
{
    std::size_t count = 0;

    for (const auto& resource : geometryResources)
    {
        count += resource.vertexCount();
    }

    return count;
}


std::size_t AtomicCatalog::getTriangleCount() const noexcept
{
    std::size_t count = 0;

    for (const auto& resource : geometryResources)
    {
        count += resource.triangleCount();
    }

    return count;
}


bool AtomicCatalog::isEmpty() const noexcept
{
    return species.empty();
}


void AtomicCatalog::clear() noexcept
{
    species.clear();

    geometryResources.clear();

    speciesIndex.clear();

    geometryIndex.clear();
}


void AtomicCatalog::printSummary() const
{
    std::size_t neutrals = 0;
    std::size_t cations = 0;
    std::size_t anions = 0;
    std::size_t fullyIonized = 0;

    std::size_t protons = 0;
    std::size_t neutrons = 0;
    std::size_t electrons = 0;

    std::size_t shells = 0;
    std::size_t subshells = 0;
    std::size_t orbitals = 0;

    std::size_t occupiedOrbitals = 0;
    std::size_t emptyOrbitals = 0;

    std::size_t vacancies = 0;
    std::size_t unpairedElectrons = 0;

    for (const auto& atom : species)
    {
        if (atom.isNeutral())
            ++neutrals;
        else if (atom.isCation())
            ++cations;
        else
            ++anions;

        if (atom.isFullyIonized())
            ++fullyIonized;

        protons += atom.protons;
        neutrons += atom.neutrons;
        electrons += atom.electrons;

        shells += atom.shellCount();
        subshells += atom.subshellCount();
        orbitals += atom.orbitalCount();

        occupiedOrbitals +=
            atom.occupiedOrbitalCount();

        emptyOrbitals +=
            atom.emptyOrbitalCount();

        vacancies +=
            atom.vacancyCount();

        unpairedElectrons +=
            atom.unpairedElectronCount();
    }

    std::map<std::string, std::size_t>
        geometryTypes;

    std::map<std::string, std::size_t>
        geometryPrimitives;

    for (const auto& resource : geometryResources)
    {
        ++geometryTypes[
            geometryTypeName(resource.type)
        ];

        ++geometryPrimitives[
            primitiveName(resource.primitive)
        ];
    }

    std::cout
        << "\n"
        << "================================================\n"
        << "            ATOMIC GRAPHICS CATALOG\n"
        << "================================================\n"
        << "Species:              "
        << getSpeciesCount() << '\n'
        << "Elements:             "
        << getElementCount() << '\n'
        << "Species columns:      "
        << SPECIES_COLUMN_COUNT << '\n'
        << "Geometry columns:     "
        << GEOMETRY_COLUMN_COUNT << '\n'
        << "------------------------------------------------\n"
        << "Neutrals:             "
        << neutrals << '\n'
        << "Cations:              "
        << cations << '\n'
        << "Anions:               "
        << anions << '\n'
        << "Fully ionized:        "
        << fullyIonized << '\n'
        << "------------------------------------------------\n"
        << "Protons:              "
        << protons << '\n'
        << "Neutrons:             "
        << neutrons << '\n'
        << "Electrons:            "
        << electrons << '\n'
        << "------------------------------------------------\n"
        << "Shells:               "
        << shells << '\n'
        << "Subshells:            "
        << subshells << '\n'
        << "Orbitals:             "
        << orbitals << '\n'
        << "Occupied orbitals:    "
        << occupiedOrbitals << '\n'
        << "Empty orbitals:       "
        << emptyOrbitals << '\n'
        << "Unpaired electrons:   "
        << unpairedElectrons << '\n'
        << "Vacancies:            "
        << vacancies << '\n'
        << "------------------------------------------------\n"
        << "Geometry resources:   "
        << getGeometryCount() << '\n'
        << "Stored vertices:      "
        << getVertexCount() << '\n'
        << "Stored triangles:     "
        << getTriangleCount() << '\n'
        << "\nGEOMETRY TYPES\n";

    for (const auto& entry : geometryTypes)
    {
        std::cout
            << entry.first
            << ": "
            << entry.second
            << '\n';
    }

    std::cout
        << "\nGRAPHICS PRIMITIVES\n";

    for (const auto& entry : geometryPrimitives)
    {
        std::cout
            << entry.first
            << ": "
            << entry.second
            << '\n';
    }

    std::cout
        << "\nValidation: PASSED\n"
        << "================================================\n\n";
}