#include "AtomicCatalog.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace
{
    using Json = nlohmann::json;

    void require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    // ========================================================
    // Numeric conversion
    // ========================================================

    int parseInteger(std::string_view value)
    {
        require(!value.empty(), "Empty integer");

        int result = 0;

        const char* begin = value.data();
        const char* end = begin + value.size();

        const auto parsed = std::from_chars(begin, end, result);

        require(
            parsed.ec == std::errc{} && parsed.ptr == end,
            "Invalid integer"
        );

        return result;
    }

    double parseDouble(const std::string& value)
    {
        require(!value.empty(), "Empty numeric value");

        std::istringstream stream(value);
        stream.imbue(std::locale::classic());

        double result = 0.0;
        stream >> std::noskipws >> result;

        require(
            !stream.fail() && stream.eof() && std::isfinite(result),
            "Invalid numeric value"
        );

        return result;
    }

    std::optional<double> parseOptionalDouble(const std::string& value)
    {
        if (value.empty())
            return std::nullopt;

        return parseDouble(value);
    }

    std::optional<int> parseOptionalInteger(const std::string& value)
    {
        if (value.empty())
            return std::nullopt;

        return parseInteger(value);
    }

    // ========================================================
    // JSON conversion
    // ========================================================

    Json parseJSON(const std::string& value)
    {
        require(!value.empty(), "Empty JSON field");

        return Json::parse(value);
    }

    int jsonInteger(const Json& value)
    {
        require(value.is_number_integer(), "Expected JSON integer");

        if (value.is_number_unsigned())
        {
            const auto result = value.get<unsigned long long>();

            require(
                result <= static_cast<unsigned long long>(
                    std::numeric_limits<int>::max()
                ),
                "JSON integer overflow"
            );

            return static_cast<int>(result);
        }

        const auto result = value.get<long long>();

        require(
            result >= std::numeric_limits<int>::min() &&
            result <= std::numeric_limits<int>::max(),
            "JSON integer overflow"
        );

        return static_cast<int>(result);
    }

    std::size_t jsonIndex(const Json& value)
    {
        require(value.is_number_integer(), "Expected nonnegative index");

        if (value.is_number_unsigned())
        {
            const auto result = value.get<unsigned long long>();

            require(
                result <= std::numeric_limits<std::size_t>::max(),
                "Index overflow"
            );

            return static_cast<std::size_t>(result);
        }

        const auto result = value.get<long long>();

        require(result >= 0, "Negative index");

        require(
            static_cast<unsigned long long>(result) <=
                std::numeric_limits<std::size_t>::max(),
            "Index overflow"
        );

        return static_cast<std::size_t>(result);
    }

    double jsonDouble(const Json& value)
    {
        require(value.is_number(), "Expected JSON number");

        const double result = value.get<double>();

        require(std::isfinite(result), "Nonfinite JSON number");

        return result;
    }

    float jsonFloat(const Json& value)
    {
        const double result = jsonDouble(value);

        require(
            std::abs(result) <= std::numeric_limits<float>::max(),
            "Floating point overflow"
        );

        return static_cast<float>(result);
    }

    template<typename T, typename Parser>
    std::optional<T> optionalJSON(
        const Json& object,
        const char* key,
        Parser parser
    )
    {
        if (!object.contains(key) || object.at(key).is_null())
            return std::nullopt;

        return parser(object.at(key));
    }

    template<typename T, typename Parser>
    std::vector<T> parseArray(const Json& object, Parser parser)
    {
        require(object.is_array(), "Expected JSON array");

        std::vector<T> result;
        result.reserve(object.size());

        for (const auto& value : object)
            result.push_back(parser(value));

        return result;
    }

    template<typename T, typename Parser>
    std::vector<T> parseObjectArray(
        const std::string& serialized,
        Parser parser
    )
    {
        return parseArray<T>(
            parseJSON(serialized),
            [&](const Json& value)
            {
                require(value.is_object(), "Invalid JSON array member");
                return parser(value);
            }
        );
    }

    // ========================================================
    // Mathematical structures
    // ========================================================

    AtomicRadii parseRadii(const Json& object)
    {
        AtomicRadii radii;

        radii.mean = jsonDouble(object.at("mean"));
        radii.rms = jsonDouble(object.at("rms"));
        radii.r90 = jsonDouble(object.at("r90"));
        radii.r95 = jsonDouble(object.at("r95"));
        radii.r99 = jsonDouble(object.at("r99"));

        return radii;
    }

    AtomicVector parseVector(const Json& object)
    {
        require(
            object.is_array() && object.size() == 3,
            "Invalid vector dimensions"
        );

        return {
            jsonFloat(object[0]),
            jsonFloat(object[1]),
            jsonFloat(object[2])
        };
    }

    AtomicRotation parseRotation(const Json& object)
    {
        require(
            object.is_array() && object.size() == 3,
            "Invalid rotation dimensions"
        );

        return {{
            parseVector(object[0]),
            parseVector(object[1]),
            parseVector(object[2])
        }};
    }

    AtomicTriangle parseTriangle(const Json& object)
    {
        require(
            object.is_array() && object.size() == 3,
            "Invalid triangle dimensions"
        );

        AtomicTriangle triangle{};

        for (std::size_t i = 0; i < 3; ++i)
        {
            const auto index = jsonIndex(object[i]);

            require(
                index <= std::numeric_limits<unsigned int>::max(),
                "Triangle index overflow"
            );

            triangle[i] = static_cast<unsigned int>(index);
        }

        return triangle;
    }

    int parsePhaseValue(const Json& value)
    {
        const int phase = jsonInteger(value);

        require(phase >= -1 && phase <= 1, "Invalid orbital phase");

        return phase;
    }

    // ========================================================
    // Geometry structures
    // ========================================================

    AtomicGeometryType parseGeometryType(const std::string& value)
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

        throw std::runtime_error("Unknown geometry type: " + value);
    }

    AtomicGeometryPrimitive parsePrimitive(const std::string& value)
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

        throw std::runtime_error("Unknown geometry primitive: " + value);
    }

    AtomicParticleType parseParticleType(const Json& object)
    {
        const auto value = object.get<std::string>();

        if (value == "proton")
            return AtomicParticleType::Proton;

        if (value == "neutron")
            return AtomicParticleType::Neutron;

        throw std::runtime_error("Unknown nuclear particle: " + value);
    }

    AtomicAnalyticSurface parseAnalyticSurface(const Json& object)
    {
        AtomicAnalyticSurface surface;

        surface.radius = jsonDouble(object.at("radius"));
        surface.outward = object.at("outward").get<bool>();

        if (object.contains("phase"))
            surface.phase = parsePhaseValue(object.at("phase"));

        return surface;
    }

    AtomicGeometryParameters parseParameters(const Json& object)
    {
        require(object.is_object(), "Invalid geometry parameters");

        AtomicGeometryParameters parameters;

        parameters.sphere_id =
            optionalJSON<int>(object, "sphere_id", jsonInteger);

        parameters.geometry_id =
            optionalJSON<int>(object, "geometry_id", jsonInteger);

        parameters.radius =
            optionalJSON<double>(object, "radius", jsonDouble);

        parameters.containment =
            optionalJSON<double>(object, "containment", jsonDouble);

        parameters.integration_error =
            optionalJSON<double>(object, "integration_error", jsonDouble);

        parameters.geometric_error =
            optionalJSON<double>(object, "geometric_error", jsonDouble);

        parameters.reduction =
            optionalJSON<double>(object, "reduction", jsonDouble);

        parameters.original_triangles =
            optionalJSON<std::size_t>(
                object, "original_triangles", jsonIndex
            );

        parameters.stored_triangles =
            optionalJSON<std::size_t>(
                object, "stored_triangles", jsonIndex
            );

        parameters.capacity =
            optionalJSON<int>(object, "capacity", jsonInteger);

        if (object.contains("scale"))
            parameters.scale = jsonDouble(object.at("scale"));

        if (object.contains("rotation"))
            parameters.rotation = parseRotation(object.at("rotation"));

        if (object.contains("use_phase"))
            parameters.use_phase = object.at("use_phase").get<bool>();

        if (object.contains("coordinate_system"))
        {
            parameters.coordinate_system =
                object.at("coordinate_system").get<std::string>();
        }

        if (object.contains("surfaces"))
        {
            parameters.surfaces = parseArray<AtomicAnalyticSurface>(
                object.at("surfaces"), parseAnalyticSurface
            );
        }

        if (object.contains("particle_types"))
        {
            parameters.particle_types = parseArray<AtomicParticleType>(
                object.at("particle_types"), parseParticleType
            );
        }

        return parameters;
    }

    // ========================================================
    // Electronic structures
    // ========================================================

    AtomicOrbital parseOrbital(const Json& object)
    {
        AtomicOrbital orbital;

        orbital.n = jsonInteger(object.at("n"));
        orbital.l = jsonInteger(object.at("l"));
        orbital.index = jsonInteger(object.at("index"));

        orbital.type = object.at("type").get<std::string>();
        orbital.electrons = jsonInteger(object.at("electrons"));

        orbital.scale = jsonDouble(object.at("scale"));
        orbital.rotation = parseRotation(object.at("rotation"));
        orbital.radii = parseRadii(object.at("radii"));

        orbital.surface_id = jsonInteger(object.at("surface_id"));
        orbital.cloud_id = jsonInteger(object.at("cloud_id"));
        orbital.markers_id = jsonInteger(object.at("markers_id"));

        return orbital;
    }

    AtomicSubshell parseSubshell(const Json& object)
    {
        AtomicSubshell subshell;

        subshell.n = jsonInteger(object.at("n"));
        subshell.l = jsonInteger(object.at("l"));

        subshell.type = object.at("type").get<std::string>();
        subshell.electrons = jsonInteger(object.at("electrons"));

        subshell.radii = parseRadii(object.at("radii"));

        subshell.orbital_indices = parseArray<std::size_t>(
            object.at("orbital_indices"), jsonIndex
        );

        return subshell;
    }

    AtomicShell parseShell(const Json& object)
    {
        AtomicShell shell;

        shell.n = jsonInteger(object.at("n"));
        shell.electrons = jsonInteger(object.at("electrons"));

        shell.radii = parseRadii(object.at("radii"));

        shell.subshell_indices = parseArray<std::size_t>(
            object.at("subshell_indices"), jsonIndex
        );

        return shell;
    }

    // ========================================================
    // CSV file loading
    // ========================================================

    void normalizeLine(std::string& line)
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
    }

    void removeUTF8BOM(std::string& line)
    {
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);
    }

    template<
        typename Record,
        typename LineParser,
        typename HeaderValidator,
        typename RecordParser,
        typename IdAccessor
    >
    void loadCSV(
        const std::string& filePath,
        std::size_t columnCount,
        const std::string& catalogName,
        std::vector<Record>& records,
        std::unordered_map<int, std::size_t>& index,
        LineParser parseLine,
        HeaderValidator validateHeader,
        RecordParser parseRecord,
        IdAccessor getId
    )
    {
        std::ifstream file(filePath, std::ios::binary);

        require(
            static_cast<bool>(file),
            "Cannot open " + catalogName + ": " + filePath
        );

        std::vector<std::string> fields;
        fields.reserve(columnCount);

        std::string line;
        std::size_t lineNumber = 1;

        try
        {
            require(
                static_cast<bool>(std::getline(file, line)),
                "Empty " + catalogName
            );

            removeUTF8BOM(line);
            normalizeLine(line);

            require(
                parseLine(line, fields) && validateHeader(fields),
                "Invalid " + catalogName + " header"
            );

            while (std::getline(file, line))
            {
                ++lineNumber;
                normalizeLine(line);

                if (line.empty())
                    continue;

                require(
                    parseLine(line, fields),
                    "Malformed CSV row"
                );

                Record record = parseRecord(fields);

                require(
                    index.emplace(
                        getId(record), records.size()
                    ).second,
                    "Duplicate record ID"
                );

                records.push_back(std::move(record));
            }

            require(
                !file.bad() && file.eof(),
                "Catalog reading error"
            );

            require(
                !records.empty(),
                "No records found in " + catalogName
            );
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(
                filePath + ":" +
                std::to_string(lineNumber) + ": " +
                error.what()
            );
        }
    }
}

// ============================================================
// CSV syntax
// ============================================================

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

            if (i + 1 < line.size() && line[i + 1] == '"')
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

bool AtomicCatalog::validateSpeciesHeader(
    const std::vector<std::string>& fields
)
{
    static constexpr std::array<
        std::string_view, SPECIES_COLUMN_COUNT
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
           std::equal(fields.begin(), fields.end(), expected.begin());
}

bool AtomicCatalog::validateGeometryHeader(
    const std::vector<std::string>& fields
)
{
    static constexpr std::array<
        std::string_view, GEOMETRY_COLUMN_COUNT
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
           std::equal(fields.begin(), fields.end(), expected.begin());
}

// ============================================================
// Catalog record parsing
// ============================================================

AtomicSpecies AtomicCatalog::parseSpecies(
    const std::vector<std::string>& fields
)
{
    require(
        fields.size() == SPECIES_COLUMN_COUNT,
        "Invalid species column count"
    );

    AtomicSpecies atom;

    atom.species_id = parseInteger(fields[0]);
    atom.name = fields[1];
    atom.symbol = fields[2];

    atom.protons = parseInteger(fields[3]);
    atom.neutrons = parseInteger(fields[4]);
    atom.electrons = parseInteger(fields[5]);

    atom.nuclear_radius = parseDouble(fields[6]);
    atom.atomic_radius = parseOptionalDouble(fields[7]);
    atom.covalent_radius = parseOptionalDouble(fields[8]);
    atom.vdw_radius = parseOptionalDouble(fields[9]);

    atom.shells =
        parseObjectArray<AtomicShell>(fields[10], parseShell);

    atom.subshells =
        parseObjectArray<AtomicSubshell>(fields[11], parseSubshell);

    atom.orbitals =
        parseObjectArray<AtomicOrbital>(fields[12], parseOrbital);

    atom.nuclear_geometry_id = parseInteger(fields[13]);
    atom.density_geometry_id = parseOptionalInteger(fields[14]);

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

    resource.geometry_id = parseInteger(fields[0]);
    resource.name = fields[1];

    resource.type = parseGeometryType(fields[2]);
    resource.primitive = parsePrimitive(fields[3]);

    resource.parameters = parseParameters(parseJSON(fields[4]));

    resource.vertices = parseArray<AtomicVector>(
        parseJSON(fields[5]), parseVector
    );

    resource.normals = parseArray<AtomicVector>(
        parseJSON(fields[6]), parseVector
    );

    resource.indices = parseArray<AtomicTriangle>(
        parseJSON(fields[7]), parseTriangle
    );

    resource.phase = parseArray<int>(
        parseJSON(fields[8]), parsePhaseValue
    );

    return resource;
}

// ============================================================
// Catalog file loading
// ============================================================

void AtomicCatalog::loadSpeciesFile(const std::string& filePath)
{
    loadCSV(
        filePath,
        SPECIES_COLUMN_COUNT,
        "species catalog",
        species,
        speciesIndex,
        parseCSVLine,
        validateSpeciesHeader,
        parseSpecies,
        [](const AtomicSpecies& atom)
        {
            return atom.species_id;
        }
    );
}

void AtomicCatalog::loadGeometryFile(const std::string& filePath)
{
    loadCSV(
        filePath,
        GEOMETRY_COLUMN_COUNT,
        "geometry catalog",
        geometryResources,
        geometryIndex,
        parseCSVLine,
        validateGeometryHeader,
        parseGeometry,
        [](const AtomicGeometryResource& resource)
        {
            return resource.geometry_id;
        }
    );
}