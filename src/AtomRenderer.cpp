#include "AtomRenderer.h"

#include <glad/glad.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace
{
    constexpr float ELECTRON_MARKER_SIZE = 6.0f;
    constexpr float VACANCY_MARKER_SIZE = 6.0f;

    constexpr float VACANT_SURFACE_FACTOR = 0.35f;
    constexpr float VACANT_CLOUD_FACTOR = 0.30f;

    constexpr float SELECTION_RADIUS = 0.1f;

    const glm::vec4 PROTON_COLOR(
        0.12f, 0.35f, 1.0f, 1.0f
    );

    const glm::vec4 NEUTRON_COLOR(
        0.95f, 0.95f, 0.95f, 1.0f
    );

    const glm::vec4 ELECTRON_COLOR(
        1.0f, 0.08f, 0.08f, 1.0f
    );

    const glm::vec4 VACANCY_COLOR(
        0.0f, 0.0f, 0.0f, 1.0f
    );

    const glm::vec4 DENSITY_COLOR(
        0.55f, 0.35f, 0.85f, 1.0f
    );

    const glm::vec4 CLOUD_COLOR(
        0.65f, 0.55f, 0.95f, 1.0f
    );

    const glm::vec4 ATOMIC_COLOR(
        0.45f, 0.65f, 0.85f, 1.0f
    );

    const glm::vec4 SELECTION_COLOR(
        1.0f, 0.85f, 0.20f, 1.0f
    );

    const glm::vec4 POSITIVE_PHASE_COLOR(
        0.18f, 0.42f, 0.95f, 1.0f
    );

    const glm::vec4 NEGATIVE_PHASE_COLOR(
        0.95f, 0.22f, 0.20f, 1.0f
    );

    glm::mat4 translation(
        const glm::vec3& position
    ) noexcept
    {
        glm::mat4 result(1.0f);

        result[3] = glm::vec4(
            position,
            1.0f
        );

        return result;
    }

    glm::mat4 uniformScale(
        float scale
    ) noexcept
    {
        glm::mat4 result(1.0f);

        result[0][0] = scale;
        result[1][1] = scale;
        result[2][2] = scale;

        return result;
    }

    float optionalRadius(
        const std::optional<double>& radius,
        float fallback
    ) noexcept
    {
        return radius
            ? static_cast<float>(*radius)
            : fallback;
    }

    bool markerMode(
        AtomicRenderMode mode
    ) noexcept
    {
        return
            mode == AtomicRenderMode::Shells ||
            mode == AtomicRenderMode::Subshells ||
            mode == AtomicRenderMode::Orbitals ||
            mode == AtomicRenderMode::ProbabilityCloud;
    }

    bool visibleOccupation(
        int electrons,
        bool showVacant
    ) noexcept
    {
        return electrons > 0 || showVacant;
    }

    float surfaceOpacity(
        int electrons,
        float opacity
    ) noexcept
    {
        return electrons > 0
            ? opacity
            : opacity * VACANT_SURFACE_FACTOR;
    }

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

    class RenderState
    {
    public:
        RenderState() noexcept
        {
            depthTest =
                glIsEnabled(GL_DEPTH_TEST);

            blend =
                glIsEnabled(GL_BLEND);

            cull =
                glIsEnabled(GL_CULL_FACE);

            pointSize =
                glIsEnabled(GL_PROGRAM_POINT_SIZE);

            glGetIntegerv(
                GL_CURRENT_PROGRAM,
                &program
            );

            glGetIntegerv(
                GL_VERTEX_ARRAY_BINDING,
                &vao
            );

            glGetBooleanv(
                GL_DEPTH_WRITEMASK,
                &depthMask
            );

            glGetIntegerv(
                GL_BLEND_SRC_RGB,
                &blendSourceRGB
            );

            glGetIntegerv(
                GL_BLEND_DST_RGB,
                &blendDestinationRGB
            );

            glGetIntegerv(
                GL_BLEND_SRC_ALPHA,
                &blendSourceAlpha
            );

            glGetIntegerv(
                GL_BLEND_DST_ALPHA,
                &blendDestinationAlpha
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_RGB,
                &blendEquationRGB
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_ALPHA,
                &blendEquationAlpha
            );

            glGetIntegerv(
                GL_POLYGON_MODE,
                polygonMode
            );
        }

        ~RenderState()
        {
            glDepthMask(depthMask);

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

            restore(
                GL_DEPTH_TEST,
                depthTest
            );

            restore(
                GL_BLEND,
                blend
            );

            restore(
                GL_CULL_FACE,
                cull
            );

            restore(
                GL_PROGRAM_POINT_SIZE,
                pointSize
            );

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
        RenderState& operator=(const RenderState&) = delete;

    private:
        GLint program = 0;
        GLint vao = 0;

        GLint blendSourceRGB = 0;
        GLint blendDestinationRGB = 0;
        GLint blendSourceAlpha = 0;
        GLint blendDestinationAlpha = 0;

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

        unitSphere =
            AtomicMesh::createUnitSphere();

        if (!unitSphere.isValid())
        {
            throw std::runtime_error(
                "Cannot create shared unit sphere"
            );
        }

        uploadResources(catalog);
        prepareSpecies(catalog);

        std::cout
            << "Atomic renderer initialized\n"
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
            << error.what()
            << '\n';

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
    if (!geometry.getUnitSphere())
    {
        throw std::runtime_error(
            "Missing shared sphere resource"
        );
    }

    resources.reserve(
        catalog.getGeometryCount()
    );

    for (
        const auto& resource :
        catalog.getGeometryResources()
    )
    {
        const bool isMesh =
            resource.primitive ==
            AtomicGeometryPrimitive::Triangles;

        const bool isCloud =
            resource.primitive ==
            AtomicGeometryPrimitive::Points;

        if (!isMesh && !isCloud)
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

        resources.emplace(
            resource.geometry_id,
            std::move(mesh)
        );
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

        auto& data = inserted.first->second;

        data.species = &species;

        data.displayRadius =
            optionalRadius(
                species.atomic_radius,
                0.0f
            );

        const auto orbitals =
            geometry.generate(species);

        data.orbitals.reserve(
            orbitals.size()
        );

        std::vector<glm::vec3>
            electronPositions;

        std::vector<glm::vec3>
            vacancyPositions;

        electronPositions.reserve(
            static_cast<std::size_t>(
                species.electrons
            )
        );

        vacancyPositions.reserve(
            static_cast<std::size_t>(
                species.vacancyCount()
            )
        );

        for (const auto& orbital : orbitals)
        {
            if (!orbital.data)
            {
                throw std::runtime_error(
                    "Missing atomic orbital data"
                );
            }

            OrbitalInstance instance;

            instance.data = orbital.data;

            instance.electrons =
                orbital.electrons;

            instance.surfaceId =
                orbital.data->surface_id;

            instance.cloudId =
                orbital.data->cloud_id;

            instance.transform =
                orbital.modelMatrix(
                    glm::vec3(0.0f)
                );

            data.orbitals.push_back(instance);

            for (int slot = 0; slot < 2; ++slot)
            {
                const glm::vec3 position =
                    orbital.markerPosition(
                        static_cast<std::size_t>(
                            slot
                        )
                    );

                const float radius =
                    glm::length(position);

                if (slot < orbital.electrons)
                {
                    electronPositions.push_back(
                        position
                    );

                    data.electronMarkerRadius =
                        std::max(
                            data.electronMarkerRadius,
                            radius
                        );
                }
                else
                {
                    vacancyPositions.push_back(
                        position
                    );

                    data.vacancyMarkerRadius =
                        std::max(
                            data.vacancyMarkerRadius,
                            radius
                        );
                }
            }
        }

        data.electronMarkers =
            AtomicMesh::createPoints(
                electronPositions
            );

        data.vacancyMarkers =
            AtomicMesh::createPoints(
                vacancyPositions
            );

        const auto* nucleus =
            geometry.find(
                species.nuclear_geometry_id
            );

        if (!nucleus)
        {
            throw std::runtime_error(
                "Missing nuclear geometry"
            );
        }

        if (
            nucleus->parameters.particle_types.size()
            != nucleus->vertices.size()
        )
        {
            throw std::runtime_error(
                "Invalid nuclear particle geometry"
            );
        }

        data.nucleons.reserve(
            nucleus->vertices.size()
        );

        for (
            std::size_t i = 0;
            i < nucleus->vertices.size();
            ++i
        )
        {
            Marker marker;

            marker.position =
                OrbitalGeometry::toVector(
                    nucleus->vertices[i]
                );

            marker.color =
                nucleus->parameters.particle_types[i] ==
                    AtomicParticleType::Proton
                ? PROTON_COLOR
                : NEUTRON_COLOR;

            data.nucleons.push_back(marker);
        }
    }
}

void AtomRenderer::draw(
    const AtomicMesh& mesh,
    AtomicShader::Parameters parameters
) const
{
    if (
        !mesh.isValid() ||
        parameters.opacity <= 0.0f
    )
    {
        return;
    }

    parameters.pointMode =
        mesh.isPointCloud();

    shader.apply(parameters);

    mesh.draw();
}

void AtomRenderer::drawSphere(
    const glm::vec3& center,
    float radius,
    const glm::vec4& color,
    float opacity,
    bool lighting
) const
{
    if (radius <= 0.0f)
        return;

    AtomicShader::Parameters parameters;

    parameters.model =
        translation(center) *
        uniformScale(radius);

    parameters.color = color;
    parameters.opacity = opacity;
    parameters.lighting = lighting;

    draw(
        unitSphere,
        parameters
    );
}

void AtomRenderer::drawResource(
    int geometryId,
    const glm::mat4& transform,
    const glm::vec4& color,
    float opacity,
    float pointSize,
    bool usePhase
) const
{
    const auto* resource =
        geometry.find(geometryId);

    if (!resource || opacity <= 0.0f)
        return;

    const auto& data =
        resource->parameters;

    AtomicShader::Parameters parameters;

    parameters.model = transform;
    parameters.color = color;
    parameters.opacity = opacity;
    parameters.pointSize = pointSize;

    switch (resource->primitive)
    {
        case AtomicGeometryPrimitive::Triangles:
        case AtomicGeometryPrimitive::Points:
        {
            const auto it =
                resources.find(geometryId);

            if (it == resources.end())
                return;

            parameters.lighting =
                resource->primitive ==
                AtomicGeometryPrimitive::Triangles;

            parameters.usePhase =
                usePhase && resource->hasPhase();

            draw(
                it->second,
                parameters
            );

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            if (!data.radius)
                return;

            parameters.model =
                transform *
                uniformScale(
                    static_cast<float>(
                        *data.radius
                    )
                );

            parameters.lighting = true;

            draw(
                unitSphere,
                parameters
            );

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            for (
                auto it = data.surfaces.rbegin();
                it != data.surfaces.rend();
                ++it
            )
            {
                const auto& surface = *it;

                parameters.model =
                    transform *
                    uniformScale(
                        static_cast<float>(
                            surface.radius
                        )
                    );

                parameters.color = color;

                if (usePhase)
                {
                    if (surface.phase > 0)
                    {
                        parameters.color =
                            POSITIVE_PHASE_COLOR;
                    }
                    else if (surface.phase < 0)
                    {
                        parameters.color =
                            NEGATIVE_PHASE_COLOR;
                    }
                }

                parameters.lighting = true;

                parameters.reverseNormal =
                    !surface.outward;

                draw(
                    unitSphere,
                    parameters
                );
            }

            break;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            if (!data.geometry_id)
                return;

            const glm::mat4 referenceTransform =
                OrbitalGeometry::makeTransform(
                    glm::vec3(0.0f),
                    OrbitalGeometry::toMatrix(
                        data.rotation
                    ),
                    static_cast<float>(
                        data.scale
                    )
                );

            drawResource(
                *data.geometry_id,
                transform * referenceTransform,
                color,
                opacity,
                pointSize,
                usePhase
            );

            break;
        }

        case AtomicGeometryPrimitive::SphereInstances:
        {
            // Nuclear and orbital markers are
            // handled by their dedicated methods.

            break;
        }
    }
}

void AtomRenderer::renderNucleus(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (
        !settings.showNucleus ||
        !data.species ||
        data.nucleons.empty()
    )
    {
        return;
    }

    const float radius =
        static_cast<float>(
            data.species->nuclear_radius
        ) * settings.nuclearScale;

    if (radius <= 0.0f)
        return;

    const float count =
        static_cast<float>(
            data.nucleons.size()
        );

    const float particleRadius =
        count == 1.0f
        ? radius
        : radius / std::cbrt(count);

    for (const auto& nucleon : data.nucleons)
    {
        drawSphere(
            center + nucleon.position * radius,
            particleRadius,
            nucleon.color,
            1.0f
        );
    }
}

void AtomRenderer::renderElectronicGeometry(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (!data.species)
        return;

    const auto& species = *data.species;

    const glm::mat4 atomTransform =
        translation(center);

    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:
        {
            if (!species.atomic_radius)
                break;

            drawSphere(
                center,
                selectAtomicRadius(data),
                ATOMIC_COLOR,
                settings.surfaceOpacity
            );

            break;
        }

        case AtomicRenderMode::Shells:
        {
            for (
                auto it = species.shells.rbegin();
                it != species.shells.rend();
                ++it
            )
            {
                if (
                    !visibleOccupation(
                        it->electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                drawSphere(
                    center,
                    selectRadius(it->radii),
                    shellColor(it->n),
                    surfaceOpacity(
                        it->electrons,
                        settings.surfaceOpacity
                    )
                );
            }

            break;
        }

        case AtomicRenderMode::Subshells:
        {
            for (
                auto it = species.subshells.rbegin();
                it != species.subshells.rend();
                ++it
            )
            {
                if (
                    !visibleOccupation(
                        it->electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                drawSphere(
                    center,
                    selectRadius(it->radii),
                    subshellColor(it->l),
                    surfaceOpacity(
                        it->electrons,
                        settings.surfaceOpacity
                    )
                );
            }

            break;
        }

        case AtomicRenderMode::Orbitals:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (
                    !visibleOccupation(
                        orbital.electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                drawResource(
                    orbital.surfaceId,
                    atomTransform * orbital.transform,
                    glm::vec4(1.0f),
                    surfaceOpacity(
                        orbital.electrons,
                        settings.surfaceOpacity
                    ),
                    settings.pointSize,
                    true
                );
            }

            break;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (
                    !visibleOccupation(
                        orbital.electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                const float opacity =
                    orbital.electrons > 0
                    ? settings.cloudOpacity
                    : settings.cloudOpacity *
                        VACANT_CLOUD_FACTOR;

                drawResource(
                    orbital.cloudId,
                    atomTransform * orbital.transform,
                    CLOUD_COLOR,
                    opacity,
                    settings.pointSize,
                    false
                );
            }

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            if (
                species.electrons == 0 ||
                !species.density_geometry_id
            )
            {
                break;
            }

            drawResource(
                *species.density_geometry_id,
                atomTransform,
                DENSITY_COLOR,
                settings.surfaceOpacity,
                settings.pointSize,
                false
            );

            break;
        }
    }
}

void AtomRenderer::renderMarkers(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (!markerMode(settings.mode))
        return;

    AtomicShader::Parameters parameters;

    parameters.model =
        translation(center);

    if (settings.showElectronMarkers)
    {
        parameters.color =
            ELECTRON_COLOR;

        parameters.pointSize =
            ELECTRON_MARKER_SIZE;

        draw(
            data.electronMarkers,
            parameters
        );
    }

    if (settings.showElectronVacancies)
    {
        parameters.color =
            VACANCY_COLOR;

        parameters.pointSize =
            VACANCY_MARKER_SIZE;

        draw(
            data.vacancyMarkers,
            parameters
        );
    }
}

void AtomRenderer::renderSelection(
    const AtomicScene& scene
) const
{
    if (!settings.showSelection)
        return;

    const auto* selected =
        scene.getSelectedAtom();

    if (!selected)
        return;

    GLint previousPolygonMode[2];

    glGetIntegerv(
        GL_POLYGON_MODE,
        previousPolygonMode
    );

    glPolygonMode(
        GL_FRONT_AND_BACK,
        GL_LINE
    );

    drawSphere(
        selected->position,
        SELECTION_RADIUS,
        SELECTION_COLOR,
        0.65f,
        false
    );

    glPolygonMode(
        GL_FRONT_AND_BACK,
        previousPolygonMode[0]
    );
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
        viewportWidth <= 0 ||
        viewportHeight <= 0 ||
        speciesData.empty()
    )
    {
        return;
    }

    const RenderState previousState;

    shader.bind();

    shader.setViewProjection(
        viewProjection
    );

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);

    glDisable(GL_CULL_FACE);

    glPolygonMode(
        GL_FRONT_AND_BACK,
        GL_FILL
    );

    glBlendEquation(GL_FUNC_ADD);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_TRUE);

    const auto& instances =
        scene.getInstances();

    struct VisibleAtom
    {
        const SpeciesGeometry* data = nullptr;

        glm::vec3 position{0.0f};

        float depth = 0.0f;
    };

    std::vector<VisibleAtom> visible;

    visible.reserve(
        instances.size()
    );

    for (const auto& atom : instances)
    {
        const auto it =
            speciesData.find(atom.species_id);

        if (it == speciesData.end())
            continue;

        renderNucleus(
            it->second,
            atom.position
        );

        renderMarkers(
            it->second,
            atom.position
        );

        const glm::vec4 projected =
            viewProjection *
            glm::vec4(
                atom.position,
                1.0f
            );

        const float depth =
            std::abs(projected.w) > 1e-8f
            ? projected.z / projected.w
            : projected.z;

        visible.push_back({
            &it->second,
            atom.position,
            depth
        });
    }

    std::sort(
        visible.begin(),
        visible.end(),
        [](
            const VisibleAtom& a,
            const VisibleAtom& b
        )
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

    renderSelection(scene);
}

float AtomRenderer::selectRadius(
    const AtomicRadii& radii
) const noexcept
{
    switch (settings.radiusMode)
    {
        case AtomicRadiusMode::Mean:
            return static_cast<float>(
                radii.mean
            );

        case AtomicRadiusMode::Probability90:
            return static_cast<float>(
                radii.r90
            );

        case AtomicRadiusMode::Probability95:
            return static_cast<float>(
                radii.r95
            );

        case AtomicRadiusMode::Probability99:
            return static_cast<float>(
                radii.r99
            );

        case AtomicRadiusMode::Covalent:
        case AtomicRadiusMode::VanDerWaals:
            return static_cast<float>(
                radii.r95
            );
    }

    return static_cast<float>(
        radii.r95
    );
}

float AtomRenderer::selectAtomicRadius(
    const SpeciesGeometry& data
) const noexcept
{
    if (
        !data.species ||
        !data.species->atomic_radius
    )
    {
        return 0.0f;
    }

    const auto& species = *data.species;

    switch (settings.radiusMode)
    {
        case AtomicRadiusMode::Covalent:
            return optionalRadius(
                species.covalent_radius,
                data.displayRadius
            );

        case AtomicRadiusMode::VanDerWaals:
            return optionalRadius(
                species.vdw_radius,
                data.displayRadius
            );

        case AtomicRadiusMode::Mean:
        case AtomicRadiusMode::Probability90:
        case AtomicRadiusMode::Probability95:
        case AtomicRadiusMode::Probability99:
            return data.displayRadius;
    }

    return data.displayRadius;
}

float AtomRenderer::getRadius(
    int speciesId
) const
{
    const auto it =
        speciesData.find(speciesId);

    if (it == speciesData.end())
        return 0.0f;

    const auto& data = it->second;

    if (!data.species)
        return 0.0f;

    const auto& species = *data.species;

    float radius = 0.0f;

    if (settings.showNucleus)
    {
        radius =
            static_cast<float>(
                species.nuclear_radius
            ) * settings.nuclearScale;

        if (!data.nucleons.empty())
        {
            const float count =
                static_cast<float>(
                    data.nucleons.size()
                );

            const float particleRadius =
                count == 1.0f
                ? radius
                : radius / std::cbrt(count);

            float nuclearExtent = radius;

            for (const auto& nucleon : data.nucleons)
            {
                nuclearExtent =
                    std::max(
                        nuclearExtent,
                        glm::length(nucleon.position) *
                            radius + particleRadius
                    );
            }

            radius = nuclearExtent;
        }
    }

    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:
        {
            radius =
                std::max(
                    radius,
                    selectAtomicRadius(data)
                );

            break;
        }

        case AtomicRenderMode::Shells:
        {
            for (const auto& shell : species.shells)
            {
                if (
                    !visibleOccupation(
                        shell.electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                radius =
                    std::max(
                        radius,
                        selectRadius(shell.radii)
                    );
            }

            break;
        }

        case AtomicRenderMode::Subshells:
        {
            for (
                const auto& subshell :
                species.subshells
            )
            {
                if (
                    !visibleOccupation(
                        subshell.electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                radius =
                    std::max(
                        radius,
                        selectRadius(subshell.radii)
                    );
            }

            break;
        }

        case AtomicRenderMode::Orbitals:
        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (
                    !orbital.data ||
                    !visibleOccupation(
                        orbital.electrons,
                        settings.showVacantOrbitals
                    )
                )
                {
                    continue;
                }

                const float orbitalRadius =
                    settings.mode ==
                        AtomicRenderMode::Orbitals
                    ? static_cast<float>(
                        orbital.data->radii.r90
                    )
                    : static_cast<float>(
                        orbital.data->radii.r99
                    );

                radius =
                    std::max(
                        radius,
                        orbitalRadius
                    );
            }

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            if (species.density_geometry_id)
            {
                radius =
                    std::max(
                        radius,
                        data.displayRadius
                    );
            }

            break;
        }
    }

    if (markerMode(settings.mode))
    {
        if (settings.showElectronMarkers)
        {
            radius =
                std::max(
                    radius,
                    data.electronMarkerRadius
                );
        }

        if (settings.showElectronVacancies)
        {
            radius =
                std::max(
                    radius,
                    data.vacancyMarkerRadius
                );
        }
    }

    return radius;
}

glm::vec4 AtomRenderer::shellColor(int n)
{
    static const std::array<glm::vec4, 7> colors =
    {{
        {0.25f, 0.55f, 0.95f, 1.0f},
        {0.20f, 0.80f, 0.65f, 1.0f},
        {0.95f, 0.75f, 0.20f, 1.0f},
        {0.90f, 0.40f, 0.30f, 1.0f},
        {0.65f, 0.35f, 0.90f, 1.0f},
        {0.35f, 0.80f, 0.90f, 1.0f},
        {0.85f, 0.50f, 0.75f, 1.0f}
    }};

    const int index =
        std::max(n - 1, 0) %
        static_cast<int>(colors.size());

    return colors[
        static_cast<std::size_t>(index)
    ];
}

glm::vec4 AtomRenderer::subshellColor(int l)
{
    static const std::array<glm::vec4, 4> colors =
    {{
        {0.25f, 0.55f, 0.95f, 1.0f},
        {0.25f, 0.85f, 0.55f, 1.0f},
        {0.95f, 0.60f, 0.20f, 1.0f},
        {0.70f, 0.35f, 0.90f, 1.0f}
    }};

    const int index =
        std::max(l, 0) %
        static_cast<int>(colors.size());

    return colors[
        static_cast<std::size_t>(index)
    ];
}

bool AtomRenderer::supportsRenderMode(
    AtomicRenderMode mode
) const noexcept
{
    switch (mode)
    {
        case AtomicRenderMode::AtomicSphere:
        case AtomicRenderMode::Shells:
        case AtomicRenderMode::Subshells:
        case AtomicRenderMode::Orbitals:
        case AtomicRenderMode::ProbabilityCloud:
        case AtomicRenderMode::TotalDensity:
            return true;
    }

    return false;
}

void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    if (supportsRenderMode(mode))
        settings.mode = mode;
}

AtomicRenderMode AtomRenderer::getRenderMode() const
{
    return settings.mode;
}

void AtomRenderer::setRadiusMode(
    AtomicRadiusMode mode
)
{
    const int value =
        static_cast<int>(mode);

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

    if (!supportsRenderMode(settings.mode))
        settings.mode = previousMode;

    const int radiusMode =
        static_cast<int>(
            settings.radiusMode
        );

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