
#include "AtomRenderer.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace
{
    constexpr unsigned int MAX_REFERENCE_DEPTH = 8;

    constexpr float SELECTION_RADIUS = 0.1f;

    const glm::vec4 SELECTION_COLOR(
        1.0f, 0.85f, 0.20f, 1.0f
    );

    float sanitize(
        float value,
        float fallback,
        float minimum,
        float maximum
    ) noexcept
    {
        return std::isfinite(value)
            ? std::clamp(value, minimum, maximum)
            : fallback;
    }

    float positiveValue(double value) noexcept
    {
        if (!std::isfinite(value) || value <= 0.0)
            return 0.0f;

        const float result =
            static_cast<float>(value);

        return std::isfinite(result)
            ? result
            : 0.0f;
    }

    class RenderState
    {
    public:
        RenderState() noexcept
        {
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            blend = glIsEnabled(GL_BLEND);
            cull = glIsEnabled(GL_CULL_FACE);

            pointSize =
                glIsEnabled(GL_PROGRAM_POINT_SIZE);

            glGetIntegerv(GL_CURRENT_PROGRAM, &program);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);

            glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
            glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);

            glGetIntegerv(
                GL_BLEND_SRC_RGB, &blendSourceRGB
            );

            glGetIntegerv(
                GL_BLEND_DST_RGB, &blendDestinationRGB
            );

            glGetIntegerv(
                GL_BLEND_SRC_ALPHA, &blendSourceAlpha
            );

            glGetIntegerv(
                GL_BLEND_DST_ALPHA, &blendDestinationAlpha
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_RGB, &blendEquationRGB
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha
            );

            glGetIntegerv(GL_POLYGON_MODE, polygonMode);
        }

        ~RenderState()
        {
            glDepthMask(depthMask);
            glDepthFunc(depthFunction);

            glBlendFuncSeparate(
                blendSourceRGB,
                blendDestinationRGB,
                blendSourceAlpha,
                blendDestinationAlpha
            );

            glBlendEquationSeparate(
                blendEquationRGB,
                blendEquationAlpha
            );

            restore(GL_DEPTH_TEST, depthTest);
            restore(GL_BLEND, blend);
            restore(GL_CULL_FACE, cull);
            restore(GL_PROGRAM_POINT_SIZE, pointSize);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                polygonMode[0]
            );

            glBindVertexArray(
                static_cast<unsigned int>(vao)
            );

            glUseProgram(
                static_cast<unsigned int>(program)
            );
        }

        RenderState(const RenderState&) = delete;

        RenderState& operator=(
            const RenderState&
        ) = delete;

    private:
        GLint program = 0;
        GLint vao = 0;

        GLint depthFunction = GL_LESS;

        GLint blendSourceRGB = GL_ONE;
        GLint blendDestinationRGB = GL_ZERO;

        GLint blendSourceAlpha = GL_ONE;
        GLint blendDestinationAlpha = GL_ZERO;

        GLint blendEquationRGB = GL_FUNC_ADD;
        GLint blendEquationAlpha = GL_FUNC_ADD;

        GLint polygonMode[2]{
            GL_FILL,
            GL_FILL
        };

        GLboolean depthMask = GL_TRUE;

        GLboolean depthTest = GL_FALSE;
        GLboolean blend = GL_FALSE;
        GLboolean cull = GL_FALSE;
        GLboolean pointSize = GL_FALSE;

        static void restore(
            GLenum capability,
            GLboolean enabled
        ) noexcept
        {
            if (enabled)
                glEnable(capability);
            else
                glDisable(capability);
        }
    };
}

AtomRenderer::~AtomRenderer()
{
    cleanup();
}

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog
)
{
    cleanup();

    try
    {
        if (!geometry.initialize(catalog))
        {
            throw std::runtime_error(
                "Invalid atomic geometry catalog"
            );
        }

        if (!shader.initialize())
        {
            throw std::runtime_error(
                "Cannot initialize atomic shader"
            );
        }

        unitSphere = AtomicMesh::createUnitSphere();

        if (!unitSphere.isTriangleMesh())
        {
            throw std::runtime_error(
                "Cannot create shared unit sphere"
            );
        }

        uploadResources(catalog);
        prepareSpecies(catalog);

        std::cout
            << "Atomic renderer initialized\n"
            << "Electronic renderers: 5\n"
            << "Complementary renderers: 2\n"
            << "Species: "
            << speciesData.size() << '\n'
            << "Uploaded geometry meshes: "
            << resources.size() << '\n';

        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Atomic renderer initialization failed: "
            << error.what() << '\n';

        cleanup();

        return false;
    }
}

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog,
    const std::string& geometryPath
)
{
    static_cast<void>(geometryPath);

    return initialize(catalog);
}

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog,
    const OrbitalGeometry& library
)
{
    static_cast<void>(library);

    return initialize(catalog);
}

void AtomRenderer::uploadResources(
    const AtomicCatalog& catalog
)
{
    resources.reserve(
        catalog.getGeometryCount()
    );

    for (const auto& resource :
         catalog.getGeometryResources())
    {
        const bool triangles =
            resource.primitive ==
            AtomicGeometryPrimitive::Triangles;

        const bool points =
            resource.primitive ==
            AtomicGeometryPrimitive::Points;

        if (!triangles && !points)
            continue;

        auto mesh =
            AtomicMesh::createResource(resource);

        if (!mesh.isValid())
        {
            throw std::runtime_error(
                "Invalid geometry mesh: " +
                std::to_string(resource.geometry_id)
            );
        }

        const auto inserted =
            resources.emplace(
                resource.geometry_id,
                std::move(mesh)
            );

        if (!inserted.second)
        {
            throw std::runtime_error(
                "Duplicated geometry resource: " +
                std::to_string(resource.geometry_id)
            );
        }
    }
}

void AtomRenderer::prepareSpecies(
    const AtomicCatalog& catalog
)
{
    speciesData.reserve(
        catalog.getSpeciesCount()
    );

    for (const auto& species : catalog.getSpecies())
    {
        auto inserted =
            speciesData.try_emplace(
                species.species_id
            );

        if (!inserted.second)
        {
            throw std::runtime_error(
                "Duplicated atomic species: " +
                std::to_string(species.species_id)
            );
        }

        auto& data = inserted.first->second;

        data.species = &species;

        data.orbitals =
            geometry.generate(species);

        data.markers =
            AtomicMarkersRenderer::prepare(
                data.orbitals
            );

        if (
            data.markers.electronCount !=
            static_cast<std::size_t>(species.electrons)
        )
        {
            throw std::runtime_error(
                "Invalid electron marker count: " +
                species.symbol
            );
        }

        const std::size_t vacancyCount =
            data.markers.occupiedVacancyCount +
            data.markers.emptyVacancyCount;

        if (
            vacancyCount !=
            static_cast<std::size_t>(
                species.vacancyCount()
            )
        )
        {
            throw std::runtime_error(
                "Invalid vacancy marker count: " +
                species.symbol
            );
        }

        prepareExtents(data);
    }
}

float AtomRenderer::getPointExtent(
    const AtomicGeometryResource& resource,
    std::size_t pointCount
) noexcept
{
    const std::size_t count =
        std::min(
            pointCount,
            resource.vertices.size()
        );

    float extent = 0.0f;

    for (std::size_t i = 0; i < count; ++i)
    {
        const float distance =
            glm::length(
                OrbitalGeometry::toVector(
                    resource.vertices[i]
                )
            );

        if (std::isfinite(distance))
            extent = std::max(extent, distance);
    }

    return extent;
}

float AtomRenderer::getResourceExtent(
    const AtomicGeometryResource& resource,
    unsigned int depth
) const noexcept
{
    if (depth >= MAX_REFERENCE_DEPTH)
        return 0.0f;

    switch (resource.primitive)
    {
        case AtomicGeometryPrimitive::Triangles:
        case AtomicGeometryPrimitive::Points:
        case AtomicGeometryPrimitive::SphereInstances:
        {
            return getPointExtent(
                resource,
                resource.vertices.size()
            );
        }

        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            return positiveValue(
                resource.parameters.radius.value_or(0.0)
            );
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            float extent = 0.0f;

            for (const auto& surface :
                 resource.parameters.surfaces)
            {
                extent = std::max(
                    extent,
                    positiveValue(surface.radius)
                );
            }

            return extent;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            if (!resource.parameters.geometry_id)
                return 0.0f;

            const auto* reference =
                geometry.find(
                    *resource.parameters.geometry_id
                );

            if (
                !reference ||
                reference->geometry_id ==
                    resource.geometry_id
            )
            {
                return 0.0f;
            }

            return positiveValue(
                static_cast<double>(
                    getResourceExtent(
                        *reference,
                        depth + 1
                    )
                ) * resource.parameters.scale
            );
        }

        case AtomicGeometryPrimitive::RadialHarmonics:
        {
            const auto* fields = resource.getFields();

            return fields
                ? positiveValue(fields->extent)
                : 0.0f;
        }
    }

    return 0.0f;
}

void AtomRenderer::prepareExtents(
    SpeciesGeometry& data
) const
{
    if (!data.species)
        return;

    const auto& species = *data.species;

    data.orbitalExtents.clear();

    data.orbitalExtents.reserve(
        data.orbitals.size()
    );

    data.nuclearExtent = 0.0f;
    data.densityExtent = 0.0f;

    data.electronMarkerExtent = 0.0f;
    data.occupiedVacancyExtent = 0.0f;
    data.emptyVacancyExtent = 0.0f;

    const auto* nucleus =
        geometry.getNucleus(species);

    if (nucleus && !nucleus->vertices.empty())
    {
        const float radius =
            AtomicNucleusRenderer::getRadius(
                species,
                1.0f
            );

        const float count =
            static_cast<float>(
                nucleus->vertices.size()
            );

        const float particleRadius =
            radius / std::cbrt(count);

        const float positionExtent =
            getPointExtent(
                *nucleus,
                nucleus->vertices.size()
            );

        data.nuclearExtent =
            positionExtent * radius +
            particleRadius;
    }

    const auto* density =
        geometry.getTotalDensity(species);

    if (density)
    {
        data.densityExtent =
            getResourceExtent(*density);
    }

    for (const auto& orbital : data.orbitals)
    {
        OrbitalExtent extent;

        if (orbital.surface)
        {
            extent.surface =
                getResourceExtent(
                    *orbital.surface
                ) * orbital.scale;
        }

        if (orbital.cloud && orbital.occupied())
        {
            extent.cloud =
                getPointExtent(
                    *orbital.cloud,
                    orbital.cloudPointCount()
                ) * orbital.scale;
        }

        data.orbitalExtents.push_back(extent);

        for (std::size_t slot = 0; slot < 2; ++slot)
        {
            const float distance =
                glm::length(
                    orbital.markerPosition(slot)
                );

            if (
                slot <
                static_cast<std::size_t>(
                    orbital.electrons
                )
            )
            {
                data.electronMarkerExtent =
                    std::max(
                        data.electronMarkerExtent,
                        distance
                    );
            }
            else if (orbital.occupied())
            {
                data.occupiedVacancyExtent =
                    std::max(
                        data.occupiedVacancyExtent,
                        distance
                    );
            }
            else
            {
                data.emptyVacancyExtent =
                    std::max(
                        data.emptyVacancyExtent,
                        distance
                    );
            }
        }
    }
}

AtomicSphereRenderer1::RadiusMode
AtomRenderer::getSphereRadiusMode() const noexcept
{
    return static_cast<
        AtomicSphereRenderer1::RadiusMode
    >(settings.radiusMode);
}

void AtomRenderer::renderNucleus(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (
        !settings.showNucleus ||
        !data.species ||
        settings.nuclearScale <= 0.0f
    )
    {
        return;
    }

    AtomicNucleusRenderer::Parameters parameters;

    parameters.scale = settings.nuclearScale;

    parameters.lighting = settings.surfaceLighting;

    nucleusRenderer.render(
        *data.species,
        center,
        geometry,
        unitSphere,
        shader,
        parameters
    );
}

void AtomRenderer::renderElectronicGeometry(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (!data.species)
        return;

    switch (normalizeMode(settings.mode))
    {
        case AtomicRenderMode::AtomicSphere:
        {
            AtomicSphereRenderer1::Parameters parameters;

            parameters.radiusMode =
                getSphereRadiusMode();

            parameters.opacity =
                settings.surfaceOpacity;

            parameters.lighting =
                settings.surfaceLighting;

            sphereRenderer.render(
                *data.species,
                center,
                unitSphere,
                shader,
                parameters
            );

            break;
        }

        case AtomicRenderMode::Shells:
        {
            AtomicShellsRenderer2::Parameters parameters;

            parameters.opacity =
                settings.contourOpacity;

            parameters.contourWidth =
                settings.contourWidth;

            parameters.showVacantOrbitals =
                settings.showVacantOrbitals;

            shellsRenderer.render(
                data.orbitals,
                center,
                unitSphere,
                resources,
                shader,
                parameters
            );

            break;
        }

        case AtomicRenderMode::Orbitals:
        {
            AtomicOrbitalsRenderer3::Parameters parameters;

            parameters.opacity =
                settings.surfaceOpacity;

            parameters.vacantOpacity =
                settings.surfaceOpacity * 0.35f;

            parameters.lighting =
                settings.surfaceLighting;

            parameters.usePhase =
                settings.showOrbitalPhase;

            parameters.showVacantOrbitals =
                settings.showVacantOrbitals;

            orbitalsRenderer.render(
                data.orbitals,
                center,
                unitSphere,
                resources,
                shader,
                parameters
            );

            break;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            AtomicProbabilityCloudRenderer4::Parameters
                parameters;

            parameters.opacity =
                settings.cloudOpacity;

            parameters.pointSize =
                settings.pointSize;

            cloudRenderer.render(
                data.orbitals,
                center,
                resources,
                shader,
                parameters
            );

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            AtomicTotalDensityRenderer5::Parameters
                parameters;

            parameters.opacity =
                settings.surfaceOpacity;

            parameters.lighting =
                settings.surfaceLighting;

            densityRenderer.render(
                *data.species,
                center,
                geometry,
                unitSphere,
                resources,
                shader,
                parameters
            );

            break;
        }

        case AtomicRenderMode::Subshells:
            break;
    }
}

void AtomRenderer::renderMarkers(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (!markerMode(settings.mode))
        return;

    AtomicMarkersRenderer::Parameters parameters;

    parameters.showElectrons =
        settings.showElectronMarkers;

    parameters.showVacancies =
        settings.showElectronVacancies;

    parameters.showVacantOrbitals =
        settings.showVacantOrbitals;

    parameters.electronSize =
        settings.electronMarkerSize;

    parameters.vacancySize =
        settings.vacancyMarkerSize;

    markersRenderer.render(
        data.markers,
        center,
        shader,
        parameters
    );
}

void AtomRenderer::renderSelection(
    const AtomicScene& scene
) const
{
    if (
        !settings.showSelection ||
        !unitSphere.isTriangleMesh()
    )
    {
        return;
    }

    const auto* selected =
        scene.getSelectedAtom();

    if (!selected)
        return;

    AtomicShader::Parameters parameters;

    parameters.model =
        OrbitalGeometry::makeTransform(
            selected->position,
            glm::mat3(1.0f),
            SELECTION_RADIUS
        );

    parameters.color = SELECTION_COLOR;

    parameters.opacity = 0.85f;

    parameters.contourMode = true;
    parameters.contourWidth = 2.0f;

    parameters.lighting = false;
    parameters.usePhase = false;
    parameters.pointMode = false;

    shader.bind();
    shader.apply(parameters);

    unitSphere.draw();
}

void AtomRenderer::render(
    const AtomicScene& scene,
    const glm::mat4& viewProjection,
    int viewportWidth,
    int viewportHeight
) const
{
    if (
        !shader.isValid() ||
        !unitSphere.isValid() ||
        viewportWidth <= 0 ||
        viewportHeight <= 0 ||
        speciesData.empty()
    )
    {
        return;
    }

    const RenderState previousState;

    shader.bind();
    shader.setViewProjection(viewProjection);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);

    glDisable(GL_CULL_FACE);

    glDepthFunc(GL_LEQUAL);

    glPolygonMode(
        GL_FRONT_AND_BACK,
        GL_FILL
    );

    glBlendEquation(GL_FUNC_ADD);

    glBlendFuncSeparate(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA,
        GL_ONE,
        GL_ONE_MINUS_SRC_ALPHA
    );

    struct VisibleAtom
    {
        const SpeciesGeometry* data = nullptr;

        glm::vec3 position{0.0f};

        float depth = 0.0f;
    };

    const auto& instances =
        scene.getInstances();

    std::vector<VisibleAtom> visible;

    visible.reserve(instances.size());

    for (const auto& atom : instances)
    {
        const auto iterator =
            speciesData.find(atom.species_id);

        if (iterator == speciesData.end())
            continue;

        const glm::vec4 projected =
            viewProjection *
            glm::vec4(atom.position, 1.0f);

        if (
            !std::isfinite(projected.z) ||
            !std::isfinite(projected.w)
        )
        {
            continue;
        }

        const float depth =
            std::abs(projected.w) > 1e-8f
                ? projected.z / projected.w
                : projected.z;

        if (!std::isfinite(depth))
            continue;

        visible.push_back({
            &iterator->second,
            atom.position,
            depth
        });
    }

    // Pass 1: opaque complementary geometry.

    glDepthMask(GL_TRUE);

    for (const auto& atom : visible)
    {
        renderNucleus(
            *atom.data,
            atom.position
        );

        renderMarkers(
            *atom.data,
            atom.position
        );
    }

    // Pass 2: transparent electronic geometry.
    // Draw distant atoms before closer atoms.

    std::stable_sort(
        visible.begin(),
        visible.end(),
        [](const VisibleAtom& a, const VisibleAtom& b)
        {
            return a.depth > b.depth;
        }
    );

    glDepthMask(GL_FALSE);

    for (const auto& atom : visible)
    {
        renderElectronicGeometry(
            *atom.data,
            atom.position
        );
    }

    // Pass 3: selection indicator.

    renderSelection(scene);
}

float AtomRenderer::getRadius(
    int speciesId
) const
{
    const auto iterator =
        speciesData.find(speciesId);

    if (iterator == speciesData.end())
        return 0.0f;

    const auto& data = iterator->second;

    if (!data.species)
        return 0.0f;

    float radius = 0.0f;

    if (settings.showNucleus)
    {
        radius = positiveValue(
            static_cast<double>(data.nuclearExtent) *
            settings.nuclearScale
        );
    }

    switch (normalizeMode(settings.mode))
    {
        case AtomicRenderMode::AtomicSphere:
        {
            if (settings.surfaceOpacity > 0.0f)
            {
                radius = std::max(
                    radius,
                    AtomicSphereRenderer1::getRadius(
                        *data.species,
                        getSphereRadiusMode()
                    )
                );
            }

            break;
        }

        case AtomicRenderMode::Shells:
        case AtomicRenderMode::Orbitals:
        {
            const float opacity =
                settings.mode == AtomicRenderMode::Orbitals
                    ? settings.surfaceOpacity
                    : settings.contourOpacity;

            if (opacity <= 0.0f)
                break;

            for (std::size_t i = 0;
                 i < data.orbitals.size();
                 ++i)
            {
                const auto& orbital =
                    data.orbitals[i];

                if (
                    !orbital.occupied() &&
                    !settings.showVacantOrbitals
                )
                {
                    continue;
                }

                radius = std::max(
                    radius,
                    data.orbitalExtents[i].surface
                );
            }

            break;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            if (settings.cloudOpacity <= 0.0f)
                break;

            for (std::size_t i = 0;
                 i < data.orbitals.size();
                 ++i)
            {
                if (!data.orbitals[i].occupied())
                    continue;

                radius = std::max(
                    radius,
                    data.orbitalExtents[i].cloud
                );
            }

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            if (settings.surfaceOpacity > 0.0f)
            {
                radius = std::max(
                    radius,
                    data.densityExtent
                );
            }

            break;
        }

        case AtomicRenderMode::Subshells:
            break;
    }

    if (markerMode(settings.mode))
    {
        if (settings.showElectronMarkers)
        {
            radius = std::max(
                radius,
                data.electronMarkerExtent
            );
        }

        if (settings.showElectronVacancies)
        {
            radius = std::max(
                radius,
                data.occupiedVacancyExtent
            );

            if (settings.showVacantOrbitals)
            {
                radius = std::max(
                    radius,
                    data.emptyVacancyExtent
                );
            }
        }
    }

    return radius;
}

bool AtomRenderer::markerMode(
    AtomicRenderMode mode
) noexcept
{
    mode = normalizeMode(mode);

    return
        mode == AtomicRenderMode::Shells ||
        mode == AtomicRenderMode::Orbitals ||
        mode == AtomicRenderMode::ProbabilityCloud;
}

AtomicRenderMode AtomRenderer::normalizeMode(
    AtomicRenderMode mode
) noexcept
{
    if (mode == AtomicRenderMode::Subshells)
        return AtomicRenderMode::Shells;

    return mode;
}

bool AtomRenderer::supportsRenderMode(
    AtomicRenderMode mode
) const noexcept
{
    switch (normalizeMode(mode))
    {
        case AtomicRenderMode::AtomicSphere:
        case AtomicRenderMode::Shells:
        case AtomicRenderMode::Orbitals:
        case AtomicRenderMode::ProbabilityCloud:
        case AtomicRenderMode::TotalDensity:
            return true;

        case AtomicRenderMode::Subshells:
            break;
    }

    return false;
}

void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    if (supportsRenderMode(mode))
        settings.mode = normalizeMode(mode);
}

AtomicRenderMode AtomRenderer::getRenderMode() const
{
    return settings.mode;
}

void AtomRenderer::setRadiusMode(
    AtomicRadiusMode mode
)
{
    const int value = static_cast<int>(mode);

    if (value >= 0 && value <= 5)
        settings.radiusMode = mode;
}

AtomicRadiusMode AtomRenderer::getRadiusMode() const
{
    return settings.radiusMode;
}

void AtomRenderer::setSettings(
    const AtomicRenderSettings& value
)
{
    const AtomicRenderMode previousMode =
        settings.mode;

    const AtomicRadiusMode previousRadius =
        settings.radiusMode;

    settings = value;

    settings.mode =
        normalizeMode(settings.mode);

    if (!supportsRenderMode(settings.mode))
        settings.mode = previousMode;

    const int radiusMode =
        static_cast<int>(settings.radiusMode);

    if (radiusMode < 0 || radiusMode > 5)
        settings.radiusMode = previousRadius;

    settings.nuclearScale =
        std::isfinite(settings.nuclearScale)
            ? std::max(settings.nuclearScale, 0.0f)
            : 1.0f;

    settings.surfaceOpacity =
        sanitize(
            settings.surfaceOpacity,
            0.30f,
            0.0f,
            1.0f
        );

    settings.cloudOpacity =
        sanitize(
            settings.cloudOpacity,
            0.13f,
            0.0f,
            1.0f
        );

    settings.pointSize =
        sanitize(
            settings.pointSize,
            2.0f,
            1.0f,
            32.0f
        );

    settings.contourOpacity =
        sanitize(
            settings.contourOpacity,
            0.90f,
            0.0f,
            1.0f
        );

    settings.contourWidth =
        sanitize(
            settings.contourWidth,
            1.5f,
            0.5f,
            8.0f
        );

    settings.electronMarkerSize =
        sanitize(
            settings.electronMarkerSize,
            6.0f,
            1.0f,
            32.0f
        );

    settings.vacancyMarkerSize =
        sanitize(
            settings.vacancyMarkerSize,
            6.0f,
            1.0f,
            32.0f
        );
}

const AtomicRenderSettings&
AtomRenderer::getSettings() const
{
    return settings;
}

void AtomRenderer::cleanup() noexcept
{
    speciesData.clear();
    resources.clear();

    unitSphere.clear();
    shader.clear();

    geometry.clear();
}
