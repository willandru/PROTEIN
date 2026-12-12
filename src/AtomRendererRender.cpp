#include "AtomRenderer.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    // ========================================================
    // SELECTION VERTEX SHADER
    // ========================================================

    constexpr const char* SELECTION_VERTEX_SHADER = R"GLSL(

        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;

        out vec3 vWorldPosition;
        out vec3 vNormal;

        void main()
        {
            vec4 world =
                uModel * vec4(aPosition, 1.0);

            vWorldPosition = world.xyz;

            vNormal = aNormal;

            gl_Position =
                uViewProjection * world;
        }

    )GLSL";

    // ========================================================
    // SELECTION FRAGMENT SHADER
    // ========================================================

    constexpr const char* SELECTION_FRAGMENT_SHADER = R"GLSL(

        #version 330 core

        in vec3 vWorldPosition;
        in vec3 vNormal;

        uniform vec4 uViewOrigin;

        uniform vec3 uColor;

        uniform float uOpacity;
        uniform float uLineWidth;

        out vec4 fragmentColor;

        void main()
        {
            if (!gl_FrontFacing)
                discard;

            vec3 normal =
                normalize(vNormal);

            vec3 view =
                uViewOrigin.xyz -
                vWorldPosition * uViewOrigin.w;

            float magnitude = length(view);

            if (magnitude <= 1e-10)
                view = vec3(0.0, 0.0, 1.0);
            else
                view /= magnitude;

            float facing = abs(
                dot(normal, view)
            );

            float width = max(
                fwidth(facing) * uLineWidth,
                0.0001
            );

            float contour =
                1.0 - smoothstep(
                    0.0,
                    width,
                    facing
                );

            float alpha =
                contour * uOpacity;

            if (alpha <= 0.001)
                discard;

            fragmentColor = vec4(
                uColor,
                alpha
            );
        }

    )GLSL";

    // ========================================================
    // OPENGL STATE MANAGEMENT
    // ========================================================

    class RenderState
    {
    public:

        RenderState() noexcept
        {
            depthTest =
                glIsEnabled(GL_DEPTH_TEST);

            blending =
                glIsEnabled(GL_BLEND);

            culling =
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

            glGetIntegerv(
                GL_ARRAY_BUFFER_BINDING,
                &arrayBuffer
            );

            glGetBooleanv(
                GL_DEPTH_WRITEMASK,
                &depthMask
            );

            glGetIntegerv(
                GL_DEPTH_FUNC,
                &depthFunction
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

            glGetIntegerv(
                GL_POLYGON_MODE,
                polygonMode
            );

            glGetIntegerv(
                GL_FRONT_FACE,
                &frontFace
            );

            glGetIntegerv(
                GL_CULL_FACE_MODE,
                &cullFaceMode
            );

            glGetFloatv(
                GL_LINE_WIDTH,
                &lineWidth
            );

            glGetFloatv(
                GL_POINT_SIZE,
                &fixedPointSize
            );

            glGetIntegerv(
                GL_ACTIVE_TEXTURE,
                &activeTexture
            );

            glActiveTexture(GL_TEXTURE0);

            glGetIntegerv(
                GL_TEXTURE_BINDING_2D,
                &texture2D
            );

            glGetIntegerv(
                GL_TEXTURE_BINDING_3D,
                &texture3D
            );

            glActiveTexture(
                static_cast<GLenum>(
                    activeTexture
                )
            );
        }

        ~RenderState()
        {
            restore(
                GL_DEPTH_TEST,
                depthTest
            );

            restore(
                GL_BLEND,
                blending
            );

            restore(
                GL_CULL_FACE,
                culling
            );

            restore(
                GL_PROGRAM_POINT_SIZE,
                pointSize
            );

            glDepthMask(depthMask);

            glDepthFunc(
                static_cast<GLenum>(
                    depthFunction
                )
            );

            glFrontFace(
                static_cast<GLenum>(
                    frontFace
                )
            );

            glCullFace(
                static_cast<GLenum>(
                    cullFaceMode
                )
            );

            glLineWidth(lineWidth);

            glPointSize(fixedPointSize);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                static_cast<GLenum>(
                    polygonMode[0]
                )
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
                GL_TEXTURE_2D,
                static_cast<GLuint>(texture2D)
            );

            glBindTexture(
                GL_TEXTURE_3D,
                static_cast<GLuint>(texture3D)
            );

            glActiveTexture(
                static_cast<GLenum>(
                    activeTexture
                )
            );

            glBindVertexArray(
                static_cast<GLuint>(vao)
            );

            glBindBuffer(
                GL_ARRAY_BUFFER,
                static_cast<GLuint>(arrayBuffer)
            );

            glUseProgram(
                static_cast<GLuint>(program)
            );
        }

        RenderState(const RenderState&) = delete;

        RenderState& operator=(
            const RenderState&
        ) = delete;

        // ====================================================
        // COMMON RENDERING STATE
        // ====================================================

        void configure() const noexcept
        {
            glEnable(GL_DEPTH_TEST);

            glEnable(GL_PROGRAM_POINT_SIZE);

            glDisable(GL_CULL_FACE);

            glDepthFunc(GL_LEQUAL);

            glFrontFace(GL_CCW);

            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );

            glBlendEquationSeparate(
                GL_FUNC_ADD,
                GL_FUNC_ADD
            );
        }

        // ====================================================
        // OPAQUE PASS
        // ====================================================

        void opaque() const noexcept
        {
            configure();

            glDisable(GL_BLEND);

            glDepthMask(GL_TRUE);
        }

        // ====================================================
        // TRANSPARENT PASS
        // ====================================================

        void transparent() const noexcept
        {
            configure();

            glEnable(GL_BLEND);

            glDepthMask(GL_FALSE);

            glBlendFuncSeparate(
                GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA,
                GL_ONE,
                GL_ONE_MINUS_SRC_ALPHA
            );
        }

    private:

        GLboolean depthTest = GL_FALSE;

        GLboolean blending = GL_FALSE;

        GLboolean culling = GL_FALSE;

        GLboolean pointSize = GL_FALSE;

        GLboolean depthMask = GL_TRUE;

        GLint depthFunction = GL_LESS;

        GLint program = 0;

        GLint vao = 0;

        GLint arrayBuffer = 0;

        GLint sourceRGB = GL_ONE;

        GLint destinationRGB = GL_ZERO;

        GLint sourceAlpha = GL_ONE;

        GLint destinationAlpha = GL_ZERO;

        GLint equationRGB = GL_FUNC_ADD;

        GLint equationAlpha = GL_FUNC_ADD;

        GLint frontFace = GL_CCW;

        GLint cullFaceMode = GL_BACK;

        GLint activeTexture = GL_TEXTURE0;

        GLint texture2D = 0;

        GLint texture3D = 0;

        GLfloat lineWidth = 1.0f;

        GLfloat fixedPointSize = 1.0f;

        GLint polygonMode[2]{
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
// SELECTION SHADER INITIALIZATION
// ============================================================

bool AtomRenderer::initializeSelection()
{
    if (
        !selectionShader.initialize(
            SELECTION_VERTEX_SHADER,
            SELECTION_FRAGMENT_SHADER
        )
    )
    {
        return false;
    }

    selectionUniforms.viewProjection =
        selectionShader.getUniformLocation(
            "uViewProjection"
        );

    selectionUniforms.model =
        selectionShader.getUniformLocation(
            "uModel"
        );

    selectionUniforms.viewOrigin =
        selectionShader.getUniformLocation(
            "uViewOrigin"
        );

    selectionUniforms.color =
        selectionShader.getUniformLocation(
            "uColor"
        );

    selectionUniforms.opacity =
        selectionShader.getUniformLocation(
            "uOpacity"
        );

    selectionUniforms.lineWidth =
        selectionShader.getUniformLocation(
            "uLineWidth"
        );

    return
        selectionUniforms.viewProjection >= 0 &&
        selectionUniforms.model >= 0 &&
        selectionUniforms.viewOrigin >= 0 &&
        selectionUniforms.color >= 0 &&
        selectionUniforms.opacity >= 0 &&
        selectionUniforms.lineWidth >= 0;
}

// ============================================================
// NUCLEAR REPRESENTATION
// ============================================================

void AtomRenderer::renderNucleus(
    const SpeciesGeometry& data,
    const glm::vec3& center,
    const glm::mat4& viewProjection
) const
{
    if (
        !data.species ||
        !settings.nucleus.visible
    )
    {
        return;
    }

    if (
        sanitize(
            settings.nucleus.opacity,
            1.0f,
            0.0f,
            1.0f
        ) <= MINIMUM_OPACITY
    )
    {
        return;
    }

    nucleusRenderer.render(
        *data.species,
        center,
        viewProjection,
        geometry,
        unitSphere,
        settings.nucleus
    );
}

// ============================================================
// ELECTRONIC REPRESENTATION
// ============================================================

void AtomRenderer::renderElectronicGeometry(
    const SpeciesGeometry& data,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    bool opaquePass
) const
{
    if (!data.species)
        return;

    const auto& species =
        *data.species;

    switch (settings.mode)
    {
        // ====================================================
        // 1. ATOMIC SPHERE
        // ====================================================

        case AtomicRenderMode::AtomicSphere:
        {
            const bool opaque =
                AtomicSphereRenderer1::isOpaque(
                    settings.sphere
                );

            if (opaque != opaquePass)
                return;

            sphereRenderer.render(
                species,
                center,
                viewProjection,
                unitSphere,
                settings.sphere
            );

            break;
        }

        // ====================================================
        // 2. ATOMIC ORBITALS
        // ====================================================

        case AtomicRenderMode::AtomicOrbitals:
        {
            std::vector<Orbital> selectedOrbitals;

            selectedOrbitals.reserve(
                data.orbitals.size()
            );

            for (const auto& orbital : data.orbitals)
            {
                if (
                    !AtomicOrbitalsRenderer2::isVisible(
                        orbital,
                        settings.orbitals
                    )
                )
                {
                    continue;
                }

                if (
                    AtomicOrbitalsRenderer2::getOpacity(
                        orbital,
                        settings.orbitals
                    ) <= MINIMUM_OPACITY
                )
                {
                    continue;
                }

                const bool opaque =
                    AtomicOrbitalsRenderer2::isOpaque(
                        orbital,
                        settings.orbitals
                    );

                if (opaque != opaquePass)
                    continue;

                selectedOrbitals.push_back(
                    orbital
                );
            }

            if (selectedOrbitals.empty())
                return;

            orbitalsRenderer.render(
                species,
                selectedOrbitals,
                center,
                viewProjection,
                unitSphere,
                resources,
                settings.orbitals
            );

            break;
        }

        // ====================================================
        // 3. PROBABILITY CLOUD
        // ====================================================

        case AtomicRenderMode::ProbabilityCloud:
        {
            if (opaquePass)
                return;

            if (
                getCloudOpacity() <=
                MINIMUM_OPACITY
            )
            {
                return;
            }

            if (
                settings.probabilityCloud.skin ==
                    AtomicProbabilityCloudSkin::Energy &&
                !cloudRenderer.supportsEnergy(
                    species.species_id
                )
            )
            {
                return;
            }

            cloudRenderer.render(
                species,
                data.orbitals,
                center,
                viewProjection,
                resources,
                settings.probabilityCloud
            );

            break;
        }

        // ====================================================
        // 4. TOTAL ELECTRONIC DENSITY
        // ====================================================

        case AtomicRenderMode::TotalDensity:
        {
            const float opacity =
                getDensityOpacity();

            if (opacity <= MINIMUM_OPACITY)
                return;

            const auto skin =
                settings.totalDensity.skin;

            // Isosurfaces and cross sections can be
            // rendered as opaque representations.
            //
            // Multilayer and volumetric representations
            // require transparent composition.

            const bool opaque =
                opacity >= 1.0f &&
                (
                    skin ==
                        AtomicTotalDensitySkin::Isosurface ||
                    skin ==
                        AtomicTotalDensitySkin::CrossSection
                );

            if (opaque != opaquePass)
                return;

            if (
                !densityRenderer.isPrepared(
                    species.species_id,
                    settings.totalDensity.quality
                )
            )
            {
                return;
            }

            densityRenderer.render(
                species,
                center,
                viewProjection,
                settings.totalDensity
            );

            break;
        }
    }
}

// ============================================================
// CAMERA ORIGIN
//
// Recover the homogeneous camera origin from the
// view-projection transformation.
//
// Perspective camera:
//     w != 0
//
// Orthographic camera:
//     w == 0
// ============================================================

glm::vec4 AtomRenderer::calculateViewOrigin(
    const glm::mat4& viewProjection
) noexcept
{
    const glm::vec4 fallback{
        0.0f,
        0.0f,
        1.0f,
        0.0f
    };

    if (!finiteMatrix(viewProjection))
        return fallback;

    const float determinant =
        glm::determinant(
            viewProjection
        );

    if (
        !std::isfinite(determinant) ||
        determinant == 0.0f
    )
    {
        return fallback;
    }

    glm::vec4 origin =
        glm::inverse(viewProjection) *
        glm::vec4(
            0.0f,
            0.0f,
            -1.0f,
            0.0f
        );

    if (!finiteVector(origin))
        return fallback;

    const float magnitude =
        std::max({
            std::abs(origin.x),
            std::abs(origin.y),
            std::abs(origin.z),
            std::abs(origin.w)
        });

    if (magnitude <= 0.0f)
        return fallback;

    origin /= magnitude;

    if (origin.w < 0.0f)
        origin = -origin;

    return origin;
}

// ============================================================
// SELECTION INDICATOR
// ============================================================

void AtomRenderer::renderSelection(
    const AtomicScene& scene,
    const glm::mat4& viewProjection
) const
{
    const auto& selection =
        settings.selection;

    if (
        !selection.visible ||
        !selectionShader.isValid() ||
        !unitSphere.isTriangleMesh()
    )
    {
        return;
    }

    const auto* selected =
        scene.getSelectedAtom();

    if (!selected)
        return;

    const glm::vec3 position(
        selected->position
    );

    if (!finiteVector(position))
        return;

    // ========================================================
    // SELECTION APPEARANCE
    // ========================================================

    const float opacity =
        sanitize(
            selection.opacity,
            0.85f,
            0.0f,
            1.0f
        );

    const float radius =
        positiveValue(
            selection.radius
        );

    if (
        opacity <= MINIMUM_OPACITY ||
        radius <= 0.0f
    )
    {
        return;
    }

    // ========================================================
    // SELECTION TRANSFORMATION
    // ========================================================

    const glm::mat4 model =
        OrbitalGeometry::makeTransform(
            position,
            glm::mat3(1.0f),
            radius
        );

    if (!finiteMatrix(model))
        return;

    // ========================================================
    // SHADER UNIFORMS
    // ========================================================

    selectionShader.bind();

    selectionShader.setMat4(
        selectionUniforms.viewProjection,
        viewProjection
    );

    selectionShader.setMat4(
        selectionUniforms.model,
        model
    );

    selectionShader.setVec4(
        selectionUniforms.viewOrigin,
        calculateViewOrigin(
            viewProjection
        )
    );

    selectionShader.setVec3(
        selectionUniforms.color,
        sanitizeColor(
            selection.color
        )
    );

    selectionShader.setFloat(
        selectionUniforms.opacity,
        opacity
    );

    selectionShader.setFloat(
        selectionUniforms.lineWidth,
        sanitize(
            selection.lineWidth,
            2.0f,
            0.5f,
            8.0f
        )
    );

    // ========================================================
    // DRAW SELECTION CONTOUR
    // ========================================================

    unitSphere.draw();
}

// ============================================================
// MAIN ATOMIC RENDERING PIPELINE
// ============================================================

void AtomRenderer::render(
    const AtomicScene& scene,
    const glm::mat4& viewProjection,
    int viewportWidth,
    int viewportHeight
) const
{
    // ========================================================
    // RENDERING VALIDATION
    // ========================================================

    if (
        !isValid() ||
        viewportWidth <= 0 ||
        viewportHeight <= 0 ||
        !finiteMatrix(viewProjection) ||
        speciesData.empty()
    )
    {
        return;
    }

    const auto& instances =
        scene.getInstances();

    if (instances.empty())
        return;

    // ========================================================
    // PRESERVE OPENGL STATE
    // ========================================================

    const RenderState previousState;

    previousState.configure();

    // ========================================================
    // COLLECT RENDERABLE ATOMIC INSTANCES
    // ========================================================

    std::vector<VisibleAtom> visible;

    visible.reserve(
        instances.size()
    );

    for (const auto& atom : instances)
    {
        const auto iterator =
            speciesData.find(
                atom.species_id
            );

        if (iterator == speciesData.end())
            continue;

        const glm::vec3 position(
            atom.position
        );

        if (!finiteVector(position))
            continue;

        const glm::vec4 projected =
            viewProjection *
            glm::vec4(
                position,
                1.0f
            );

        if (!finiteVector(projected))
            continue;

        if (std::abs(projected.w) <= 1e-8f)
            continue;

        const float depth =
            projected.z /
            projected.w;

        if (!std::isfinite(depth))
            continue;

        visible.push_back({
            &iterator->second,
            position,
            depth
        });
    }

    if (visible.empty())
        return;

    // ========================================================
    // PREPARE REQUIRED ELECTRONIC FIELDS
    // ========================================================

    prepareActiveResources(
        visible
    );

    previousState.configure();

    // ========================================================
    // NUCLEAR OPACITY CLASSIFICATION
    // ========================================================

    const bool opaqueNucleus =
        AtomicNucleusRenderer::isOpaque(
            settings.nucleus
        );

    // ========================================================
    // PASS 1: OPAQUE GEOMETRY
    //
    // Depth testing: enabled.
    // Depth writing: enabled.
    // Alpha blending: disabled.
    // ========================================================

    previousState.opaque();

    for (const auto& atom : visible)
    {
        if (opaqueNucleus)
        {
            previousState.opaque();

            renderNucleus(
                *atom.data,
                atom.position,
                viewProjection
            );
        }

        previousState.opaque();

        renderElectronicGeometry(
            *atom.data,
            atom.position,
            viewProjection,
            true
        );
    }

    // ========================================================
    // TRANSPARENT INSTANCE SORTING
    //
    // Back-to-front ordering based on the projected
    // depth of each atomic center.
    // ========================================================

    std::stable_sort(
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

    // ========================================================
    // PASS 2: TRANSPARENT GEOMETRY
    //
    // Depth testing: enabled.
    // Depth writing: disabled.
    // Alpha blending: enabled.
    // ========================================================

    previousState.transparent();

    for (const auto& atom : visible)
    {
        if (!opaqueNucleus)
        {
            previousState.transparent();

            renderNucleus(
                *atom.data,
                atom.position,
                viewProjection
            );
        }

        previousState.transparent();

        renderElectronicGeometry(
            *atom.data,
            atom.position,
            viewProjection,
            false
        );
    }

    // ========================================================
    // PASS 3: SELECTION INDICATOR
    // ========================================================

    previousState.transparent();

    renderSelection(
        scene,
        viewProjection
    );

    // ========================================================
    // OPENGL STATE RESTORATION
    //
    // Automatically performed by RenderState.
    // ========================================================
}