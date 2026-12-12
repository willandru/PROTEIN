#include "AtomicTotalDensityField.h"

#include <glad/glad.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace
{
    constexpr double PI = 3.14159265358979323846;
    constexpr double SQRT_2 = 1.41421356237309504880;

    constexpr float EPSILON = 1e-12f;

    constexpr float MAXIMUM_LAYER_THRESHOLD = 0.20f;

    constexpr int CORNERS[8][3] =
    {
        {0, 0, 0},
        {1, 0, 0},
        {1, 1, 0},
        {0, 1, 0},
        {0, 0, 1},
        {1, 0, 1},
        {1, 1, 1},
        {0, 1, 1}
    };

    constexpr int TETRAHEDRA[6][4] =
    {
        {0, 5, 1, 6},
        {0, 1, 2, 6},
        {0, 2, 3, 6},
        {0, 3, 7, 6},
        {0, 7, 4, 6},
        {0, 4, 5, 6}
    };

    glm::vec3 safeNormalize(
        const glm::vec3& value
    ) noexcept
    {
        const float length = glm::length(value);

        return length > EPSILON
            ? value / length
            : glm::vec3(0.0f);
    }
}

// ============================================================
// LIFECYCLE
// ============================================================

AtomicTotalDensityField::~AtomicTotalDensityField()
{
    clear();
}

bool AtomicTotalDensityField::supports(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry
) noexcept
{
    if (species.electrons <= 0)
        return false;

    const auto* fields = geometry.getFields(species);

    return
        fields != nullptr &&
        std::isfinite(fields->extent) &&
        fields->extent > 0.0 &&
        fields->harmonic_basis == "real_condon_shortley" &&
        fields->interpolation == "linear" &&
        !fields->density_terms.empty();
}

// ============================================================
// RADIAL INTERPOLATION
// ============================================================

double AtomicTotalDensityField::interpolate(
    const AtomicRadialProfile& profile,
    double radius
) noexcept
{
    const auto& coordinates = profile.radius;
    const auto& values = profile.values;

    if (
        coordinates.empty() ||
        coordinates.size() != values.size()
    )
        return 0.0;

    if (
        radius < coordinates.front() ||
        radius > coordinates.back()
    )
        return 0.0;

    const auto iterator = std::lower_bound(
        coordinates.begin(),
        coordinates.end(),
        radius
    );

    if (iterator == coordinates.begin())
        return values.front();

    if (iterator == coordinates.end())
        return values.back();

    const std::size_t right =
        static_cast<std::size_t>(
            iterator - coordinates.begin()
        );

    const std::size_t left = right - 1;

    const double interval =
        coordinates[right] - coordinates[left];

    if (interval <= 0.0)
        return values[left];

    const double fraction =
        (radius - coordinates[left]) / interval;

    return values[left] +
        fraction * (values[right] - values[left]);
}

// ============================================================
// SPHERICAL HARMONICS
// ============================================================

double AtomicTotalDensityField::associatedLegendre(
    int l,
    int m,
    double x
) noexcept
{
    if (l < 0 || m < 0 || m > l)
        return 0.0;

    x = std::clamp(x, -1.0, 1.0);

    double pmm = 1.0;

    if (m > 0)
    {
        const double root =
            std::sqrt(std::max(0.0, 1.0 - x * x));

        double factor = 1.0;

        for (int i = 1; i <= m; ++i)
        {
            pmm *= -factor * root;
            factor += 2.0;
        }
    }

    if (l == m)
        return pmm;

    double pmmp1 =
        x * (2.0 * m + 1.0) * pmm;

    if (l == m + 1)
        return pmmp1;

    for (int k = m + 2; k <= l; ++k)
    {
        const double next =
            (
                (2.0 * k - 1.0) * x * pmmp1 -
                (k + m - 1.0) * pmm
            ) / (k - m);

        pmm = pmmp1;
        pmmp1 = next;
    }

    return pmmp1;
}

double AtomicTotalDensityField::harmonicNormalization(
    int l,
    int m
) noexcept
{
    const int absoluteM = std::abs(m);

    if (l < 0 || absoluteM > l)
        return 0.0;

    return std::sqrt(
        ((2.0 * l + 1.0) / (4.0 * PI)) *
        std::exp(
            std::lgamma(l - absoluteM + 1.0) -
            std::lgamma(l + absoluteM + 1.0)
        )
    );
}

double AtomicTotalDensityField::realHarmonic(
    int l,
    int m,
    double mu,
    double phi,
    double normalization
) noexcept
{
    const int absoluteM = std::abs(m);

    const double value =
        normalization *
        associatedLegendre(l, absoluteM, mu);

    if (m == 0)
        return value;

    if (m > 0)
        return SQRT_2 * value *
            std::cos(absoluteM * phi);

    return SQRT_2 * value *
        std::sin(absoluteM * phi);
}

// ============================================================
// PHYSICAL DENSITY
//
// Unit: electrons / angstrom^3.
// ============================================================

double AtomicTotalDensityField::evaluateDensity(
    const AtomicFieldParameters& fields,
    const glm::dvec3& position
) noexcept
{
    const double radius = glm::length(position);

    if (
        !std::isfinite(radius) ||
        radius > fields.extent
    )
        return 0.0;

    const double mu =
        radius > 0.0
        ? std::clamp(position.z / radius, -1.0, 1.0)
        : 1.0;

    const double phi =
        radius > 0.0
        ? std::atan2(position.y, position.x)
        : 0.0;

    double density = 0.0;

    for (const auto& term : fields.density_terms)
    {
        if (radius == 0.0 && term.l != 0)
            continue;

        const double radial =
            interpolate(term, radius);

        if (radial == 0.0)
            continue;

        density += radial * realHarmonic(
            term.l,
            term.m,
            mu,
            phi,
            harmonicNormalization(term.l, term.m)
        );
    }

    return std::isfinite(density)
        ? std::max(density, 0.0)
        : 0.0;
}

// ============================================================
// FIELD PREPARATION
// ============================================================

bool AtomicTotalDensityField::prepare(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry,
    AtomicTotalDensityQuality quality
)
{
    if (!supports(species, geometry))
        return false;

    if (isPrepared(species.species_id, quality))
        return true;

    const auto& fields =
        *geometry.getFields(species);

    const int resolution =
        AtomicTotalDensitySettings::getResolution(quality);

    GLint maximumTextureSize = 0;

    glGetIntegerv(
        GL_MAX_3D_TEXTURE_SIZE,
        &maximumTextureSize
    );

    if (
        resolution < 3 ||
        resolution > maximumTextureSize
    )
        return false;

    if (
        fields.extent >
        std::numeric_limits<float>::max()
    )
        return false;

    Resource resource;

    resource.resolution = resolution;
    resource.extent = static_cast<float>(fields.extent);

    if (resource.extent <= 0.0f)
        return false;

    try
    {
        const std::size_t count =
            static_cast<std::size_t>(resolution) *
            resolution * resolution;

        resource.voxels.resize(count, 0.0f);

        std::vector<double> normalizations;
        std::vector<double> coordinates(resolution);

        normalizations.reserve(
            fields.density_terms.size()
        );

        for (const auto& term : fields.density_terms)
        {
            normalizations.push_back(
                harmonicNormalization(term.l, term.m)
            );
        }

        const double extent = fields.extent;

        const double step =
            2.0 * extent / (resolution - 1);

        for (int i = 0; i < resolution; ++i)
            coordinates[i] = -extent + i * step;

        const bool spherical = std::all_of(
            fields.density_terms.begin(),
            fields.density_terms.end(),
            [](const auto& term)
            {
                return term.l == 0 && term.m == 0;
            }
        );

        const bool requiresPhi = std::any_of(
            fields.density_terms.begin(),
            fields.density_terms.end(),
            [](const auto& term)
            {
                return term.m != 0;
            }
        );

        const double extentSquared = extent * extent;

        double maximumDensity = 0.0;

        for (int z = 0; z < resolution; ++z)
        {
            const double pz = coordinates[z];

            for (int y = 0; y < resolution; ++y)
            {
                const double py = coordinates[y];

                const double yzSquared =
                    py * py + pz * pz;

                for (int x = 0; x < resolution; ++x)
                {
                    const double px = coordinates[x];

                    const double radiusSquared =
                        px * px + yzSquared;

                    if (radiusSquared > extentSquared)
                        continue;

                    const double radius =
                        std::sqrt(radiusSquared);

                    const double mu =
                        !spherical && radius > 0.0
                        ? std::clamp(
                            pz / radius,
                            -1.0,
                            1.0
                        )
                        : 1.0;

                    const double phi =
                        requiresPhi && radius > 0.0
                        ? std::atan2(py, px)
                        : 0.0;

                    double density = 0.0;

                    for (
                        std::size_t i = 0;
                        i < fields.density_terms.size();
                        ++i
                    )
                    {
                        const auto& term =
                            fields.density_terms[i];

                        if (
                            radius == 0.0 &&
                            term.l != 0
                        )
                            continue;

                        const double radial =
                            interpolate(term, radius);

                        if (radial == 0.0)
                            continue;

                        const double angular =
                            spherical
                            ? normalizations[i]
                            : realHarmonic(
                                term.l,
                                term.m,
                                mu,
                                phi,
                                normalizations[i]
                            );

                        density += radial * angular;
                    }

                    if (!std::isfinite(density))
                        return false;

                    density = std::max(density, 0.0);

                    if (
                        density >
                        std::numeric_limits<float>::max()
                    )
                        return false;

                    const std::size_t index =
                        static_cast<std::size_t>(x) +
                        static_cast<std::size_t>(resolution) *
                        (
                            static_cast<std::size_t>(y) +
                            static_cast<std::size_t>(resolution) * z
                        );

                    resource.voxels[index] =
                        static_cast<float>(density);

                    maximumDensity = std::max(
                        maximumDensity,
                        density
                    );
                }
            }
        }

        if (
            !std::isfinite(maximumDensity) ||
            maximumDensity <= 0.0
        )
            return false;

        resource.maximumDensity =
            static_cast<float>(maximumDensity);

        if (resource.maximumDensity <= 0.0f)
            return false;

        const double inverseMaximum =
            1.0 / maximumDensity;

        for (float& value : resource.voxels)
        {
            value = static_cast<float>(
                static_cast<double>(value) *
                inverseMaximum
            );
        }

        resource.texture = uploadTexture(
            resolution,
            resource.voxels.data()
        );

        if (resource.texture == 0)
            return false;

        if (!generateSurface(
            resource,
            AtomicTotalDensitySettings::REFERENCE_THRESHOLD,
            resource.exterior
        ))
        {
            destroyResource(resource);
            return false;
        }

        auto result = resources.try_emplace(
            species.species_id
        );

        Resource& destination =
            result.first->second;

        destroyResource(destination);

        destination = std::move(resource);

        return true;
    }
    catch (...)
    {
        destroyResource(resource);
        return false;
    }
}

// ============================================================
// GRID SAMPLING
// ============================================================

float AtomicTotalDensityField::sample(
    const Resource& resource,
    int x,
    int y,
    int z
) noexcept
{
    const int n = resource.resolution;

    if (
        x < 0 || x >= n ||
        y < 0 || y >= n ||
        z < 0 || z >= n
    )
        return 0.0f;

    const std::size_t index =
        static_cast<std::size_t>(x) +
        static_cast<std::size_t>(n) *
        (
            static_cast<std::size_t>(y) +
            static_cast<std::size_t>(n) * z
        );

    return resource.voxels[index];
}

glm::vec3 AtomicTotalDensityField::gradient(
    const Resource& resource,
    int x,
    int y,
    int z
) noexcept
{
    return glm::vec3(
        sample(resource, x + 1, y, z) -
        sample(resource, x - 1, y, z),

        sample(resource, x, y + 1, z) -
        sample(resource, x, y - 1, z),

        sample(resource, x, y, z + 1) -
        sample(resource, x, y, z - 1)
    );
}

// ============================================================
// MARCHING TETRAHEDRA
// ============================================================

bool AtomicTotalDensityField::generateSurface(
    const Resource& resource,
    float threshold,
    Surface& surface
)
{
    if (
        resource.resolution < 3 ||
        resource.voxels.empty() ||
        !std::isfinite(threshold) ||
        threshold <= 0.0f ||
        threshold >= 1.0f
    )
        return false;

    struct GridVertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 gradient{0.0f};

        float value = 0.0f;
    };

    const int n = resource.resolution;

    const float step =
        2.0f * resource.extent /
        static_cast<float>(n - 1);

    std::vector<Vertex> vertices;

    vertices.reserve(
        static_cast<std::size_t>(n) * n * 12
    );

    const auto intersection =
        [threshold](
            const GridVertex& a,
            const GridVertex& b
        ) -> Vertex
    {
        const float difference =
            b.value - a.value;

        const float t =
            std::abs(difference) > EPSILON
            ? std::clamp(
                (threshold - a.value) / difference,
                0.0f,
                1.0f
            )
            : 0.5f;

        Vertex vertex;

        vertex.position =
            glm::mix(a.position, b.position, t);

        vertex.normal = safeNormalize(
            -glm::mix(a.gradient, b.gradient, t)
        );

        return vertex;
    };

    const auto emitTriangle =
        [&vertices](
            Vertex a,
            Vertex b,
            Vertex c,
            const glm::vec3& outward
        )
    {
        glm::vec3 face = glm::cross(
            b.position - a.position,
            c.position - a.position
        );

        const float magnitude = glm::length(face);

        if (magnitude <= EPSILON)
            return;

        face /= magnitude;

        if (glm::dot(face, outward) < 0.0f)
        {
            std::swap(b, c);
            face = -face;
        }

        if (glm::length(a.normal) <= EPSILON)
            a.normal = face;

        if (glm::length(b.normal) <= EPSILON)
            b.normal = face;

        if (glm::length(c.normal) <= EPSILON)
            c.normal = face;

        vertices.push_back(a);
        vertices.push_back(b);
        vertices.push_back(c);
    };

    // The additional boundary cells close surfaces
    // that intersect the sampled field boundary.

    for (int z = -1; z < n; ++z)
    {
        for (int y = -1; y < n; ++y)
        {
            for (int x = -1; x < n; ++x)
            {
                std::array<GridVertex, 8> cube;

                float minimum = 1.0f;
                float maximum = 0.0f;

                for (int i = 0; i < 8; ++i)
                {
                    const int gx = x + CORNERS[i][0];
                    const int gy = y + CORNERS[i][1];
                    const int gz = z + CORNERS[i][2];

                    cube[i].value = sample(
                        resource,
                        gx,
                        gy,
                        gz
                    );

                    minimum = std::min(
                        minimum,
                        cube[i].value
                    );

                    maximum = std::max(
                        maximum,
                        cube[i].value
                    );
                }

                if (
                    minimum >= threshold ||
                    maximum < threshold
                )
                    continue;

                for (int i = 0; i < 8; ++i)
                {
                    const int gx = x + CORNERS[i][0];
                    const int gy = y + CORNERS[i][1];
                    const int gz = z + CORNERS[i][2];

                    cube[i].position =
                        glm::vec3(gx, gy, gz) * step -
                        glm::vec3(resource.extent);

                    cube[i].gradient = gradient(
                        resource,
                        gx,
                        gy,
                        gz
                    );
                }

                for (const auto& tetra : TETRAHEDRA)
                {
                    int inside[4]{};
                    int outside[4]{};

                    int insideCount = 0;
                    int outsideCount = 0;

                    glm::vec3 insideCenter(0.0f);
                    glm::vec3 outsideCenter(0.0f);

                    for (int j = 0; j < 4; ++j)
                    {
                        const int index = tetra[j];

                        if (
                            cube[index].value >=
                            threshold
                        )
                        {
                            inside[insideCount++] = index;

                            insideCenter +=
                                cube[index].position;
                        }
                        else
                        {
                            outside[outsideCount++] = index;

                            outsideCenter +=
                                cube[index].position;
                        }
                    }

                    if (
                        insideCount == 0 ||
                        insideCount == 4
                    )
                        continue;

                    insideCenter /=
                        static_cast<float>(insideCount);

                    outsideCenter /=
                        static_cast<float>(outsideCount);

                    const glm::vec3 outward =
                        outsideCenter - insideCenter;

                    if (insideCount == 1)
                    {
                        const auto& a = cube[inside[0]];

                        emitTriangle(
                            intersection(a, cube[outside[0]]),
                            intersection(a, cube[outside[1]]),
                            intersection(a, cube[outside[2]]),
                            outward
                        );
                    }
                    else if (insideCount == 3)
                    {
                        const auto& a = cube[outside[0]];

                        emitTriangle(
                            intersection(a, cube[inside[0]]),
                            intersection(a, cube[inside[1]]),
                            intersection(a, cube[inside[2]]),
                            outward
                        );
                    }
                    else
                    {
                        const Vertex a = intersection(
                            cube[inside[0]],
                            cube[outside[0]]
                        );

                        const Vertex b = intersection(
                            cube[inside[0]],
                            cube[outside[1]]
                        );

                        const Vertex c = intersection(
                            cube[inside[1]],
                            cube[outside[0]]
                        );

                        const Vertex d = intersection(
                            cube[inside[1]],
                            cube[outside[1]]
                        );

                        emitTriangle(a, b, c, outward);
                        emitTriangle(b, d, c, outward);
                    }
                }
            }
        }
    }

    return uploadSurface(
        vertices,
        threshold,
        surface
    );
}

// ============================================================
// MULTILAYER CACHE
// ============================================================

bool AtomicTotalDensityField::prepareLayers(
    int speciesID,
    int layerCount
)
{
    const auto iterator = resources.find(speciesID);

    if (iterator == resources.end())
        return false;

    Resource& resource = iterator->second;

    layerCount = std::clamp(layerCount, 2, 6);

    if (
        resource.layerCount == layerCount &&
        resource.layers.size() ==
            static_cast<std::size_t>(layerCount - 1)
    )
        return true;

    std::vector<Surface> newLayers;

    try
    {
        newLayers.resize(layerCount - 1);

        constexpr float minimumThreshold =
            AtomicTotalDensitySettings::REFERENCE_THRESHOLD;

        const float maximumThreshold = std::max(
            MAXIMUM_LAYER_THRESHOLD,
            minimumThreshold
        );

        for (int i = 1; i < layerCount; ++i)
        {
            const float fraction =
                static_cast<float>(i) /
                static_cast<float>(layerCount - 1);

            const float threshold =
                minimumThreshold *
                std::pow(
                    maximumThreshold / minimumThreshold,
                    fraction
                );

            if (!generateSurface(
                resource,
                threshold,
                newLayers[i - 1]
            ))
            {
                for (auto& layer : newLayers)
                    destroySurface(layer);

                return false;
            }
        }

        for (auto& layer : resource.layers)
            destroySurface(layer);

        resource.layers = std::move(newLayers);
        resource.layerCount = layerCount;

        return true;
    }
    catch (...)
    {
        for (auto& layer : newLayers)
            destroySurface(layer);

        return false;
    }
}

// ============================================================
// SURFACE UPLOAD
// ============================================================

bool AtomicTotalDensityField::uploadSurface(
    const std::vector<Vertex>& vertices,
    float threshold,
    Surface& surface
) noexcept
{
    if (vertices.empty())
        return false;

    if (
        vertices.size() >
        static_cast<std::size_t>(
            std::numeric_limits<GLsizei>::max()
        )
    )
        return false;

    if (
        vertices.size() >
        static_cast<std::size_t>(
            std::numeric_limits<GLsizeiptr>::max()
        ) / sizeof(Vertex)
    )
        return false;

    GLint previousVAO = 0;
    GLint previousVBO = 0;

    glGetIntegerv(
        GL_VERTEX_ARRAY_BINDING,
        &previousVAO
    );

    glGetIntegerv(
        GL_ARRAY_BUFFER_BINDING,
        &previousVBO
    );

    Surface result;

    glGenVertexArrays(1, &result.vao);
    glGenBuffers(1, &result.vbo);

    if (result.vao == 0 || result.vbo == 0)
    {
        destroySurface(result);
        return false;
    }

    glBindVertexArray(result.vao);

    glBindBuffer(
        GL_ARRAY_BUFFER,
        result.vbo
    );

    const GLsizeiptr bytes =
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(Vertex)
        );

    glBufferData(
        GL_ARRAY_BUFFER,
        bytes,
        vertices.data(),
        GL_STATIC_DRAW
    );

    GLint64 uploadedBytes = 0;

    glGetBufferParameteri64v(
        GL_ARRAY_BUFFER,
        GL_BUFFER_SIZE,
        &uploadedBytes
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(
            offsetof(Vertex, position)
        )
    );

    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(
            offsetof(Vertex, normal)
        )
    );

    glBindVertexArray(
        static_cast<GLuint>(previousVAO)
    );

    glBindBuffer(
        GL_ARRAY_BUFFER,
        static_cast<GLuint>(previousVBO)
    );

    if (uploadedBytes != bytes)
    {
        destroySurface(result);
        return false;
    }

    result.vertexCount =
        static_cast<int>(vertices.size());

    result.threshold = threshold;

    destroySurface(surface);

    surface = result;

    return true;
}

// ============================================================
// TEXTURE UPLOAD
// ============================================================

unsigned int AtomicTotalDensityField::uploadTexture(
    int resolution,
    const float* values
) noexcept
{
    GLint previousTexture = 0;
    GLint previousBuffer = 0;

    glGetIntegerv(
        GL_TEXTURE_BINDING_3D,
        &previousTexture
    );

    glGetIntegerv(
        GL_PIXEL_UNPACK_BUFFER_BINDING,
        &previousBuffer
    );

    constexpr GLenum unpackParameters[] =
    {
        GL_UNPACK_ALIGNMENT,
        GL_UNPACK_ROW_LENGTH,
        GL_UNPACK_IMAGE_HEIGHT,
        GL_UNPACK_SKIP_PIXELS,
        GL_UNPACK_SKIP_ROWS,
        GL_UNPACK_SKIP_IMAGES,
        GL_UNPACK_SWAP_BYTES
    };

    GLint previousUnpack[7]{};

    for (int i = 0; i < 7; ++i)
    {
        glGetIntegerv(
            unpackParameters[i],
            &previousUnpack[i]
        );
    }

    GLuint texture = 0;

    glGenTextures(1, &texture);

    if (texture == 0)
        return 0;

    glBindTexture(GL_TEXTURE_3D, texture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (int i = 1; i < 7; ++i)
        glPixelStorei(unpackParameters[i], 0);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_R,
        GL_CLAMP_TO_EDGE
    );

    glTexImage3D(
        GL_TEXTURE_3D,
        0,
        GL_R32F,
        resolution,
        resolution,
        resolution,
        0,
        GL_RED,
        GL_FLOAT,
        values
    );

    GLint width = 0;
    GLint height = 0;
    GLint depth = 0;

    glGetTexLevelParameteriv(
        GL_TEXTURE_3D, 0, GL_TEXTURE_WIDTH, &width
    );

    glGetTexLevelParameteriv(
        GL_TEXTURE_3D, 0, GL_TEXTURE_HEIGHT, &height
    );

    glGetTexLevelParameteriv(
        GL_TEXTURE_3D, 0, GL_TEXTURE_DEPTH, &depth
    );

    for (int i = 0; i < 7; ++i)
    {
        glPixelStorei(
            unpackParameters[i],
            previousUnpack[i]
        );
    }

    glBindBuffer(
        GL_PIXEL_UNPACK_BUFFER,
        static_cast<GLuint>(previousBuffer)
    );

    glBindTexture(
        GL_TEXTURE_3D,
        static_cast<GLuint>(previousTexture)
    );

    if (
        width != resolution ||
        height != resolution ||
        depth != resolution
    )
    {
        glDeleteTextures(1, &texture);
        return 0;
    }

    return texture;
}

// ============================================================
// RESOURCE MANAGEMENT
// ============================================================

const AtomicTotalDensityField::Resource*
AtomicTotalDensityField::find(
    int speciesID
) const noexcept
{
    const auto iterator = resources.find(speciesID);

    return iterator != resources.end()
        ? &iterator->second
        : nullptr;
}

bool AtomicTotalDensityField::isPrepared(
    int speciesID,
    AtomicTotalDensityQuality quality
) const noexcept
{
    const auto* resource = find(speciesID);

    return
        resource != nullptr &&
        resource->texture != 0 &&
        resource->exterior.vao != 0 &&
        resource->exterior.vertexCount > 0 &&
        resource->resolution ==
            AtomicTotalDensitySettings::getResolution(
                quality
            );
}

void AtomicTotalDensityField::destroySurface(
    Surface& surface
) noexcept
{
    if (surface.vao != 0)
        glDeleteVertexArrays(1, &surface.vao);

    if (surface.vbo != 0)
        glDeleteBuffers(1, &surface.vbo);

    surface = {};
}

void AtomicTotalDensityField::destroyResource(
    Resource& resource
) noexcept
{
    destroySurface(resource.exterior);

    for (auto& layer : resource.layers)
        destroySurface(layer);

    if (resource.texture != 0)
        glDeleteTextures(1, &resource.texture);

    resource = {};
}

void AtomicTotalDensityField::release(
    int speciesID
) noexcept
{
    const auto iterator = resources.find(speciesID);

    if (iterator == resources.end())
        return;

    destroyResource(iterator->second);

    resources.erase(iterator);
}

void AtomicTotalDensityField::clear() noexcept
{
    for (auto& entry : resources)
        destroyResource(entry.second);

    resources.clear();
}