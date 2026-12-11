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
        require(
            value.is_number_integer(),
            "Expected nonnegative index"
        );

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
    std::vector<T> parseArray(
        const Json& object,
        Parser parser
    )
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
                require(
                    value.is_object(),
                    "Invalid JSON array member"
                );

                return parser(value);
            }
        );
    }

    // ========================================================
    // Mathematical structures
    // ========================================================

    AtomicRadii parseRadii(const Json& object)
    {
        require(object.is_object(), "Invalid radii object");

        const std::array<const char*, 5> keys =
        {
            "mean", "rms", "r90", "r95", "r99"
        };

        std::size_t nullCount = 0;

        for (const char* key : keys)
        {
            if (object.at(key).is_null())
                ++nullCount;
        }

        require(
            nullCount == 0 || nullCount == keys.size(),
            "Incomplete electronic radii"
        );

        if (nullCount == keys.size())
            return AtomicRadii{};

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

        require(
            phase >= -1 && phase <= 1,
            "Invalid orbital phase"
        );

        return phase;
    }

    // ========================================================
    // Geometry identifiers
    // ========================================================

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

        if (value == "atomic_fields")
            return AtomicGeometryType::AtomicFields;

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

        if (value == "radial_harmonics")
            return AtomicGeometryPrimitive::RadialHarmonics;

        throw std::runtime_error(
            "Unknown geometry primitive: " + value
        );
    }

    AtomicParticleType parseParticleType(const Json& object)
    {
        const auto value = object.get<std::string>();

        if (value == "proton")
            return AtomicParticleType::Proton;

        if (value == "neutron")
            return AtomicParticleType::Neutron;

        throw std::runtime_error(
            "Unknown nuclear particle: " + value
        );
    }

    AtomicAnalyticSurface parseAnalyticSurface(
        const Json& object
    )
    {
        AtomicAnalyticSurface surface;

        surface.radius = jsonDouble(object.at("radius"));
        surface.outward = object.at("outward").get<bool>();

        if (object.contains("phase"))
            surface.phase = parsePhaseValue(object.at("phase"));

        return surface;
    }

    // ========================================================
    // Compact scalar fields
    // ========================================================

    AtomicRadialProfile parseRadialProfile(
        const Json& object
    )
    {
        require(
            object.is_object(),
            "Invalid radial profile"
        );

        AtomicRadialProfile profile;

        profile.l = jsonInteger(object.at("l"));
        profile.m = jsonInteger(object.at("m"));

        profile.radius = parseArray<double>(
            object.at("radius"),
            jsonDouble
        );

        profile.values = parseArray<double>(
            object.at("values"),
            jsonDouble
        );

        profile.reference_samples =
            jsonIndex(object.at("reference_samples"));

        profile.stored_samples =
            jsonIndex(object.at("stored_samples"));

        profile.maximum_normalized_error =
            jsonDouble(object.at("maximum_normalized_error"));

        profile.maximum_absolute_error =
            jsonDouble(object.at("maximum_absolute_error"));

        return profile;
    }

    AtomicFieldParameters parseFieldParameters(
        const Json& object
    )
    {
        AtomicFieldParameters fields;

        fields.coordinate_system =
            object.at("coordinate_system").get<std::string>();

        fields.density_unit =
            object.at("density_unit").get<std::string>();

        fields.potential_unit =
            object.at("potential_unit").get<std::string>();

        fields.harmonic_basis =
            object.at("harmonic_basis").get<std::string>();

        fields.interpolation =
            object.at("interpolation").get<std::string>();

        fields.nuclear_model =
            object.at("nuclear_model").get<std::string>();

        fields.extent =
            jsonDouble(object.at("extent"));

        fields.spherical =
            object.at("spherical").get<bool>();

        fields.protons =
            jsonInteger(object.at("protons"));

        fields.electrons =
            jsonInteger(object.at("electrons"));

        fields.net_charge =
            jsonInteger(object.at("net_charge"));

        fields.coulomb_constant =
            jsonDouble(object.at("coulomb_constant"));

        fields.relative_tolerance =
            jsonDouble(object.at("relative_tolerance"));

        fields.absolute_peak_tolerance =
            jsonDouble(object.at("absolute_peak_tolerance"));

        fields.density_terms = parseArray<AtomicRadialProfile>(
            object.at("density_terms"),
            parseRadialProfile
        );

        fields.electronic_potential_terms =
            parseArray<AtomicRadialProfile>(
                object.at("electronic_potential_terms"),
                parseRadialProfile
            );

        return fields;
    }

    // ========================================================
    // Geometry parameters
    // ========================================================

    AtomicGeometryParameters parseParameters(
        const Json& object,
        AtomicGeometryPrimitive primitive
    )
    {
        require(
            object.is_object(),
            "Invalid geometry parameters"
        );

        AtomicGeometryParameters p;

        p.sphere_id =
            optionalJSON<int>(object, "sphere_id", jsonInteger);

        p.geometry_id =
            optionalJSON<int>(object, "geometry_id", jsonInteger);

        p.radius =
            optionalJSON<double>(object, "radius", jsonDouble);

        p.containment =
            optionalJSON<double>(object, "containment", jsonDouble);

        p.target_containment =
            optionalJSON<double>(
                object, "target_containment", jsonDouble
            );

        p.integration_error =
            optionalJSON<double>(
                object, "integration_error", jsonDouble
            );

        p.geometric_error =
            optionalJSON<double>(
                object, "geometric_error", jsonDouble
            );

        p.reduction =
            optionalJSON<double>(object, "reduction", jsonDouble);

        p.original_triangles =
            optionalJSON<std::size_t>(
                object, "original_triangles", jsonIndex
            );

        p.stored_triangles =
            optionalJSON<std::size_t>(
                object, "stored_triangles", jsonIndex
            );

        p.capacity =
            optionalJSON<int>(object, "capacity", jsonInteger);

        p.points_per_electron =
            optionalJSON<std::size_t>(
                object, "points_per_electron", jsonIndex
            );

        p.maximum_points =
            optionalJSON<std::size_t>(
                object, "maximum_points", jsonIndex
            );

        if (object.contains("scale"))
            p.scale = jsonDouble(object.at("scale"));

        if (object.contains("rotation"))
            p.rotation = parseRotation(object.at("rotation"));

        if (object.contains("use_phase"))
            p.use_phase = object.at("use_phase").get<bool>();

        if (object.contains("schematic"))
            p.schematic = object.at("schematic").get<bool>();

        if (object.contains("coordinate_system"))
        {
            p.coordinate_system =
                object.at("coordinate_system").get<std::string>();
        }

        if (object.contains("surfaces"))
        {
            p.surfaces = parseArray<AtomicAnalyticSurface>(
                object.at("surfaces"),
                parseAnalyticSurface
            );
        }

        if (object.contains("particle_types"))
        {
            p.particle_types = parseArray<AtomicParticleType>(
                object.at("particle_types"),
                parseParticleType
            );
        }

        if (primitive == AtomicGeometryPrimitive::RadialHarmonics)
            p.fields = parseFieldParameters(object);

        return p;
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

        orbital.radial_nodes =
            jsonInteger(object.at("radial_nodes"));

        orbital.angular_nodes =
            jsonInteger(object.at("angular_nodes"));

        orbital.surface_id =
            jsonInteger(object.at("surface_id"));

        orbital.cloud_id =
            jsonInteger(object.at("cloud_id"));

        orbital.cloud_points =
            jsonIndex(object.at("cloud_points"));

        orbital.markers_id =
            jsonInteger(object.at("markers_id"));

        return orbital;
    }

    AtomicSubshell parseSubshell(const Json& object)
    {
        AtomicSubshell subshell;

        subshell.n = jsonInteger(object.at("n"));
        subshell.l = jsonInteger(object.at("l"));

        subshell.type = object.at("type").get<std::string>();

        subshell.electrons =
            jsonInteger(object.at("electrons"));

        subshell.electron_capacity =
            jsonInteger(object.at("capacity"));

        subshell.radii = parseRadii(object.at("radii"));

        subshell.orbital_indices = parseArray<std::size_t>(
            object.at("orbital_indices"),
            jsonIndex
        );

        return subshell;
    }

    AtomicShell parseShell(const Json& object)
    {
        AtomicShell shell;

        shell.n = jsonInteger(object.at("n"));

        shell.electrons =
            jsonInteger(object.at("electrons"));

        shell.electron_capacity =
            jsonInteger(object.at("capacity"));

        shell.outermost_occupied =
            object.at("outermost_occupied").get<bool>();

        shell.radii = parseRadii(object.at("radii"));

        shell.subshell_indices = parseArray<std::size_t>(
            object.at("subshell_indices"),
            jsonIndex
        );

        shell.orbital_indices = parseArray<std::size_t>(
            object.at("orbital_indices"),
            jsonIndex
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
                parseLine(line, fields) &&
                validateHeader(fields),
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

                require(
                    fields.size() == columnCount,
                    "Invalid CSV column count"
                );

                Record record = parseRecord(fields);

                require(
                    index.emplace(
                        getId(record),
                        records.size()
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

// ============================================================
// CSV headers
// ============================================================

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
        "element_symbol",
        "protons",
        "neutrons",
        "electrons",
        "nuclear_radius",
        "atomic_radii",
        "covalent_radius",
        "vdw_radius",
        "shells",
        "subshells",
        "orbitals",
        "nuclear_geometry_id",
        "density_geometry_id",
        "fields_geometry_id"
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
           std::equal(
               fields.begin(),
               fields.end(),
               expected.begin()
           );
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
    atom.element_symbol = fields[3];

    atom.protons = parseInteger(fields[4]);
    atom.neutrons = parseInteger(fields[5]);
    atom.electrons = parseInteger(fields[6]);

    atom.nuclear_radius = parseDouble(fields[7]);

    atom.atomic_radii = parseRadii(
        parseJSON(fields[8])
    );

    // Compatibility with the previous renderer.
    if (atom.atomic_radii.hasValues())
        atom.atomic_radius = atom.atomic_radii.r95;

    atom.covalent_radius =
        parseOptionalDouble(fields[9]);

    atom.vdw_radius =
        parseOptionalDouble(fields[10]);

    atom.shells = parseObjectArray<AtomicShell>(
        fields[11],
        parseShell
    );

    atom.subshells = parseObjectArray<AtomicSubshell>(
        fields[12],
        parseSubshell
    );

    atom.orbitals = parseObjectArray<AtomicOrbital>(
        fields[13],
        parseOrbital
    );

    atom.nuclear_geometry_id =
        parseInteger(fields[14]);

    atom.density_geometry_id =
        parseOptionalInteger(fields[15]);

    atom.fields_geometry_id =
        parseInteger(fields[16]);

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

    resource.parameters = parseParameters(
        parseJSON(fields[4]),
        resource.primitive
    );

    resource.vertices = parseArray<AtomicVector>(
        parseJSON(fields[5]),
        parseVector
    );

    resource.normals = parseArray<AtomicVector>(
        parseJSON(fields[6]),
        parseVector
    );

    resource.indices = parseArray<AtomicTriangle>(
        parseJSON(fields[7]),
        parseTriangle
    );

    resource.phase = parseArray<int>(
        parseJSON(fields[8]),
        parsePhaseValue
    );

    return resource;
}

// ============================================================
// Catalog file loading
// ============================================================

void AtomicCatalog::loadSpeciesFile(
    const std::string& filePath
)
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

void AtomicCatalog::loadGeometryFile(
    const std::string& filePath
)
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