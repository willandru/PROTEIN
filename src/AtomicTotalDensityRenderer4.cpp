#include "AtomicTotalDensityRenderer4.h"

#include <glad/glad.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace
{
    constexpr float MINIMUM_OPACITY = 0.001f;

    bool finiteVector(
        const glm::vec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    bool finiteVector(
        const glm::vec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    bool finiteMatrix(
        const glm::mat4& matrix
    ) noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            if (!finiteVector(matrix[i]))
                return false;
        }

        return true;
    }

    // ========================================================
    // OPENGL STATE
    // ========================================================

    class DensityRenderState
    {
    public:

        explicit DensityRenderState(bool opaque)
        {
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            blend = glIsEnabled(GL_BLEND);
            cull = glIsEnabled(GL_CULL_FACE);

            glGetBooleanv(
                GL_DEPTH_WRITEMASK,
                &depthMask
            );

            glGetIntegerv(
                GL_DEPTH_FUNC,
                &depthFunction
            );

            glGetIntegerv(
                GL_CURRENT_PROGRAM,
                &program
            );

            glGetIntegerv(
                GL_VERTEX_ARRAY_BINDING,
                &vao
            );

            glGetIntegerv(
                GL_ACTIVE_TEXTURE,
                &activeTexture
            );

            glGetIntegerv(
                GL_POLYGON_MODE,
                polygonMode
            );

            glGetIntegerv(
                GL_CULL_FACE_MODE,
                &cullMode
            );

            glGetIntegerv(
                GL_FRONT_FACE,
                &frontFace
            );

            glGetIntegerv(
                GL_BLEND_SRC_RGB,
                &sourceRGB
            );

            glGetIntegerv(
                GL_BLEND_DST_RGB,
                &destinationRGB
            );

            glGetIntegerv(
                GL_BLEND_SRC_ALPHA,
                &sourceAlpha
            );

            glGetIntegerv(
                GL_BLEND_DST_ALPHA,
                &destinationAlpha
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_RGB,
                &equationRGB
            );

            glGetIntegerv(
                GL_BLEND_EQUATION_ALPHA,
                &equationAlpha
            );

            glActiveTexture(GL_TEXTURE0);

            glGetIntegerv(
                GL_TEXTURE_BINDING_3D,
                &texture
            );

            glEnable(GL_DEPTH_TEST);

            glDepthFunc(GL_LEQUAL);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );

            glFrontFace(GL_CCW);

            glDisable(GL_CULL_FACE);

            if (opaque)
            {
                glDisable(GL_BLEND);
                glDepthMask(GL_TRUE);
            }
            else
            {
                glEnable(GL_BLEND);
                glDepthMask(GL_FALSE);

                glBlendEquationSeparate(
                    GL_FUNC_ADD,
                    GL_FUNC_ADD
                );

                glBlendFuncSeparate(
                    GL_SRC_ALPHA,
                    GL_ONE_MINUS_SRC_ALPHA,
                    GL_ONE,
                    GL_ONE_MINUS_SRC_ALPHA
                );
            }
        }

        ~DensityRenderState()
        {
            restore(GL_DEPTH_TEST, depthTest);
            restore(GL_BLEND, blend);
            restore(GL_CULL_FACE, cull);

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(depthFunction)
            );

            glCullFace(
                static_cast<GLenum>(cullMode)
            );

            glFrontFace(
                static_cast<GLenum>(frontFace)
            );

            glPolygonMode(
                GL_FRONT_AND_BACK,
                static_cast<GLenum>(polygonMode[0])
            );

            glBlendFuncSeparate(
                static_cast<GLenum>(sourceRGB),
                static_cast<GLenum>(destinationRGB),
                static_cast<GLenum>(sourceAlpha),
                static_cast<GLenum>(destinationAlpha)
            );

            glBlendEquationSeparate(
                static_cast<GLenum>(equationRGB),
                static_cast<GLenum>(equationAlpha)
            );

            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_3D,
                static_cast<GLuint>(texture)
            );

            glActiveTexture(
                static_cast<GLenum>(activeTexture)
            );

            glBindVertexArray(
                static_cast<GLuint>(vao)
            );

            glUseProgram(
                static_cast<GLuint>(program)
            );
        }

        DensityRenderState(
            const DensityRenderState&
        ) = delete;

        DensityRenderState& operator=(
            const DensityRenderState&
        ) = delete;

    private:

        GLboolean depthTest = GL_FALSE;
        GLboolean blend = GL_FALSE;
        GLboolean cull = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;
        GLint vao = 0;

        GLint activeTexture = GL_TEXTURE0;
        GLint texture = 0;

        GLint cullMode = GL_BACK;
        GLint frontFace = GL_CCW;

        GLint sourceRGB = GL_ONE;
        GLint destinationRGB = GL_ZERO;

        GLint sourceAlpha = GL_ONE;
        GLint destinationAlpha = GL_ZERO;

        GLint equationRGB = GL_FUNC_ADD;
        GLint equationAlpha = GL_FUNC_ADD;

        GLint polygonMode[2]
        {
            GL_FILL,
            GL_FILL
        };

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

// ============================================================
// LIFECYCLE
// ============================================================

AtomicTotalDensityRenderer4::~AtomicTotalDensityRenderer4()
{
    clear();
}

bool AtomicTotalDensityRenderer4::initialize()
{
    clear();

    if (!shader.initialize())
        return false;

    glGenVertexArrays(
        1,
        &sectionVAO
    );

    if (sectionVAO == 0)
    {
        clear();
        return false;
    }

    return true;
}

void AtomicTotalDensityRenderer4::clear() noexcept
{
    fields.clear();

    if (sectionVAO != 0)
    {
        glDeleteVertexArrays(
            1,
            &sectionVAO
        );

        sectionVAO = 0;
    }

    shader.clear();
}

bool AtomicTotalDensityRenderer4::isValid() const noexcept
{
    return
        shader.isValid() &&
        sectionVAO != 0;
}

// ============================================================
// FIELD INTERFACE
// ============================================================

bool AtomicTotalDensityRenderer4::supports(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry
) noexcept
{
    return AtomicTotalDensityField::supports(
        species,
        geometry
    );
}

double AtomicTotalDensityRenderer4::evaluateDensity(
    const AtomicFieldParameters& field,
    const glm::dvec3& position
) noexcept
{
    return AtomicTotalDensityField::evaluateDensity(
        field,
        position
    );
}

bool AtomicTotalDensityRenderer4::prepare(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry,
    AtomicTotalDensityQuality quality
)
{
    if (!isValid())
        return false;

    return fields.prepare(
        species,
        geometry,
        quality
    );
}

bool AtomicTotalDensityRenderer4::isPrepared(
    int speciesID,
    AtomicTotalDensityQuality quality
) const noexcept
{
    return fields.isPrepared(
        speciesID,
        quality
    );
}

float AtomicTotalDensityRenderer4::getExtent(
    int speciesID
) const noexcept
{
    const auto* resource = fields.find(speciesID);

    return resource != nullptr
        ? resource->extent
        : 0.0f;
}

float AtomicTotalDensityRenderer4::getMaximumDensity(
    int speciesID
) const noexcept
{
    const auto* resource = fields.find(speciesID);

    return resource != nullptr
        ? resource->maximumDensity
        : 0.0f;
}

void AtomicTotalDensityRenderer4::release(
    int speciesID
) noexcept
{
    fields.release(speciesID);
}

void AtomicTotalDensityRenderer4::clearFields() noexcept
{
    fields.clear();
}

// ============================================================
// APPEARANCE
// ============================================================

float AtomicTotalDensityRenderer4::getOpacity(
    const AtomicTotalDensitySettings& settings
) noexcept
{
    float opacity = 0.0f;

    switch (settings.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:

            opacity = settings.isosurface.opacity;

            break;

        case AtomicTotalDensitySkin::Multilayer:

            opacity = settings.multilayer.opacity;

            break;

        case AtomicTotalDensitySkin::CrossSection:

            opacity = settings.crossSection.opacity;

            break;
    }

    return std::isfinite(opacity)
        ? std::clamp(opacity, 0.0f, 1.0f)
        : 0.0f;
}

bool AtomicTotalDensityRenderer4::isOpaque(
    const AtomicTotalDensitySettings& settings
) noexcept
{
    return
        settings.skin !=
            AtomicTotalDensitySkin::Multilayer &&
        getOpacity(settings) >= 1.0f;
}

// ============================================================
// FRUSTUM CULLING
// ============================================================

bool AtomicTotalDensityRenderer4::isVisible(
    const glm::vec3& center,
    float extent,
    const glm::mat4& viewProjection
) noexcept
{
    if (
        !std::isfinite(extent) ||
        extent <= 0.0f
    )
        return false;

    std::array<glm::vec4, 8> corners;

    std::size_t index = 0;

    for (int z = -1; z <= 1; z += 2)
    {
        for (int y = -1; y <= 1; y += 2)
        {
            for (int x = -1; x <= 1; x += 2)
            {
                const glm::vec3 offset =
                    glm::vec3(x, y, z) * extent;

                corners[index] =
                    viewProjection *
                    glm::vec4(
                        center + offset,
                        1.0f
                    );

                if (!finiteVector(corners[index]))
                    return false;

                ++index;
            }
        }
    }

    const auto outside =
        [&corners](auto predicate)
    {
        return std::all_of(
            corners.begin(),
            corners.end(),
            predicate
        );
    };

    return !(
        outside(
            [](const glm::vec4& p)
            {
                return p.x < -p.w;
            }
        ) ||
        outside(
            [](const glm::vec4& p)
            {
                return p.x > p.w;
            }
        ) ||
        outside(
            [](const glm::vec4& p)
            {
                return p.y < -p.w;
            }
        ) ||
        outside(
            [](const glm::vec4& p)
            {
                return p.y > p.w;
            }
        ) ||
        outside(
            [](const glm::vec4& p)
            {
                return p.z < -p.w;
            }
        ) ||
        outside(
            [](const glm::vec4& p)
            {
                return p.z > p.w;
            }
        )
    );
}

// ============================================================
// SURFACE DRAWING
// ============================================================

void AtomicTotalDensityRenderer4::drawSurface(
    const AtomicTotalDensityField::Surface& surface,
    float colorPosition
) const noexcept
{
    if (
        surface.vao == 0 ||
        surface.vertexCount <= 0
    )
        return;

    shader.configureSurface(
        surface.threshold,
        colorPosition
    );

    glBindVertexArray(surface.vao);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        surface.vertexCount
    );
}

// ============================================================
// ISOSURFACE
// ============================================================

void AtomicTotalDensityRenderer4::renderIsosurface(
    const AtomicTotalDensityField::Resource& resource
) const noexcept
{
    glEnable(GL_CULL_FACE);

    glCullFace(GL_BACK);

    drawSurface(
        resource.exterior,
        0.0f
    );
}

// ============================================================
// MULTILAYER
// ============================================================

void AtomicTotalDensityRenderer4::renderMultilayer(
    const AtomicTotalDensityField::Resource& resource
) const noexcept
{
    glEnable(GL_CULL_FACE);

    const int count =
        static_cast<int>(resource.layers.size());

    const float denominator =
        static_cast<float>(std::max(count, 1));

    // Render back-facing surfaces:
    // exterior to interior.

    glCullFace(GL_FRONT);

    drawSurface(
        resource.exterior,
        0.0f
    );

    for (int i = 0; i < count; ++i)
    {
        const float colorPosition =
            static_cast<float>(i + 1) /
            denominator;

        drawSurface(
            resource.layers[i],
            colorPosition
        );
    }

    // Render front-facing surfaces:
    // interior to exterior.

    glCullFace(GL_BACK);

    for (int i = count - 1; i >= 0; --i)
    {
        const float colorPosition =
            static_cast<float>(i + 1) /
            denominator;

        drawSurface(
            resource.layers[i],
            colorPosition
        );
    }

    drawSurface(
        resource.exterior,
        0.0f
    );
}

// ============================================================
// CROSS SECTION
// ============================================================

void AtomicTotalDensityRenderer4::renderCrossSection(
    const AtomicTotalDensityField::Resource& resource
) const noexcept
{
    glDisable(GL_CULL_FACE);

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_3D,
        resource.texture
    );

    glBindVertexArray(sectionVAO);

    glDrawArrays(
        GL_TRIANGLE_STRIP,
        0,
        4
    );
}

// ============================================================
// MAIN RENDER
// ============================================================

void AtomicTotalDensityRenderer4::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const AtomicTotalDensitySettings& settings
) const
{
    if (!isValid())
        return;

    if (
        !finiteVector(center) ||
        !finiteMatrix(viewProjection)
    )
        return;

    if (
        getOpacity(settings) <=
        MINIMUM_OPACITY
    )
        return;

    if (!fields.isPrepared(
        species.species_id,
        settings.quality
    ))
        return;

    const auto* resource =
        fields.find(species.species_id);

    if (resource == nullptr)
        return;

    const float gridStep =
        2.0f * resource->extent /
        static_cast<float>(
            resource->resolution - 1
        );

    if (!isVisible(
        center,
        resource->extent + gridStep,
        viewProjection
    ))
        return;

    // Additional surfaces are generated only when
    // the selected number of layers changes.

    if (
        settings.skin ==
        AtomicTotalDensitySkin::Multilayer
    )
    {
        if (!fields.prepareLayers(
            species.species_id,
            settings.multilayer.layers
        ))
            return;

        resource = fields.find(species.species_id);

        if (resource == nullptr)
            return;
    }

    DensityRenderState state(
        isOpaque(settings)
    );

    shader.bind();

    shader.configureGeometry(
        viewProjection,
        center,
        resource->extent,
        resource->resolution
    );

    shader.configureAppearance(
        species,
        settings
    );

    switch (settings.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:

            renderIsosurface(*resource);

            break;

        case AtomicTotalDensitySkin::Multilayer:

            renderMultilayer(*resource);

            break;

        case AtomicTotalDensitySkin::CrossSection:

            renderCrossSection(*resource);

            break;
    }
}