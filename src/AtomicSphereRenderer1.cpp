#include "AtomicSphereRenderer1.h"
#include "AtomicColorPalette.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>
#include <iostream>
#include <utility>

// ============================================================
// SPECIALIZED SHADER PROGRAM
// ============================================================

namespace
{
    constexpr const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;

        out vec3 vLocalPosition;
        out vec3 vWorldPosition;
        out vec3 vNormal;

        void main()
        {
            vec4 worldPosition =
                uModel * vec4(aPosition, 1.0);

            vLocalPosition = aPosition;
            vWorldPosition = worldPosition.xyz;
            vNormal = aNormal;

            gl_Position =
                uViewProjection * worldPosition;
        }
    )GLSL";

    constexpr const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec3 vLocalPosition;
        in vec3 vWorldPosition;
        in vec3 vNormal;

        uniform vec4 uViewOrigin;

        uniform vec3 uCameraRight;
        uniform vec3 uCameraUp;

        uniform vec3 uColor;
        uniform vec3 uTextColor;

        uniform float uOpacity;
        uniform int uSkin;

        uniform sampler2D uChemicalTexture;
        uniform float uChemicalAspect;

        out vec4 fragmentColor;

        const int CLASSIC  = 0;
        const int CHEMICAL = 1;
        const int OUTLINE  = 2;
        const int GLASS    = 3;

        // ====================================================
        // VECTOR UTILITIES
        // ====================================================

        vec3 safeNormalize(vec3 value)
        {
            float magnitude = length(value);

            if (magnitude <= 0.000001)
                return vec3(0.0, 0.0, 1.0);

            return value / magnitude;
        }

        vec3 getViewDirection()
        {
            return safeNormalize(
                uViewOrigin.xyz -
                vWorldPosition * uViewOrigin.w
            );
        }

        vec3 getLightDirection(vec3 view)
        {
            return safeNormalize(
                -0.45 * uCameraRight +
                 0.65 * uCameraUp +
                 view
            );
        }

        // ====================================================
        // CLASSIC SKIN
        // ====================================================

        vec3 classicColor(
            vec3 normal,
            vec3 view
        )
        {
            vec3 light = getLightDirection(view);

            float diffuse = max(
                dot(normal, light),
                0.0
            );

            vec3 halfway =
                safeNormalize(light + view);

            float specular = pow(
                max(dot(normal, halfway), 0.0),
                36.0
            );

            if (diffuse <= 0.0)
                specular = 0.0;

            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float rim = pow(
                1.0 - facing,
                3.0
            );

            vec3 body =
                uColor * (0.38 + 0.62 * diffuse);

            vec3 reflection =
                vec3(1.0) * specular * 0.18;

            vec3 edge =
                uColor * rim * 0.10;

            return clamp(
                body + reflection + edge,
                0.0,
                1.0
            );
        }

        // ====================================================
        // CHEMICAL SKIN
        // ====================================================

        vec3 chemicalColor(vec3 baseColor)
        {
            // Camera-aligned projection onto the sphere.

            vec2 projected = vec2(
                dot(vLocalPosition, uCameraRight),
                dot(vLocalPosition, uCameraUp)
            );

            float aspect = max(
                uChemicalAspect,
                0.01
            );

            float labelWidth = min(
                1.45,
                0.82 * aspect
            );

            float labelHeight =
                labelWidth / aspect;

            vec2 uv =
                projected /
                vec2(labelWidth, labelHeight) +
                vec2(0.5);

            // FreeType bitmaps are stored top-down.

            uv.y = 1.0 - uv.y;

            float coverage = texture(
                uChemicalTexture,
                uv
            ).r;

            if (
                uv.x < 0.0 ||
                uv.x > 1.0 ||
                uv.y < 0.0 ||
                uv.y > 1.0
            )
            {
                coverage = 0.0;
            }

            return mix(
                baseColor,
                uTextColor,
                coverage
            );
        }

        // ====================================================
        // OUTLINE SKIN
        // ====================================================

        float outlineCoverage(float facing)
        {
            float derivative = max(
                fwidth(facing),
                0.00001
            );

            float width =
                derivative * 1.5;

            return 1.0 - smoothstep(
                max(
                    width - derivative * 0.5,
                    0.0
                ),
                width + derivative * 0.5,
                abs(facing)
            );
        }

        // ====================================================
        // GLASS SKIN
        // ====================================================

        vec4 glassColor(
            vec3 normal,
            vec3 view
        )
        {
            float facing = clamp(
                dot(normal, view),
                0.0,
                1.0
            );

            float fresnel = pow(
                1.0 - facing,
                3.0
            );

            vec3 light =
                getLightDirection(view);

            vec3 halfway =
                safeNormalize(light + view);

            float reflection = pow(
                max(dot(normal, halfway), 0.0),
                64.0
            );

            if (dot(normal, light) <= 0.0)
                reflection = 0.0;

            vec3 body =
                uColor * 0.65;

            vec3 edge = mix(
                uColor,
                vec3(1.0),
                0.45
            );

            vec3 color = mix(
                body,
                edge,
                fresnel
            );

            color +=
                vec3(1.0) *
                reflection *
                0.45;

            float alpha =
                uOpacity *
                (
                    0.10 +
                    0.55 * fresnel +
                    0.20 * reflection
                );

            return vec4(color, alpha);
        }

        // ====================================================
        // FRAGMENT OUTPUT
        // ====================================================

        void main()
        {
            vec3 normal =
                safeNormalize(vNormal);

            vec3 view =
                getViewDirection();

            float facing =
                dot(normal, view);

            float contour =
                outlineCoverage(facing);

            vec3 base =
                classicColor(normal, view);

            vec3 chemical = base;

            if (uSkin == CHEMICAL)
                chemical = chemicalColor(base);

            // Avoid duplicate front/back alpha accumulation.

            if (!gl_FrontFacing)
                discard;

            vec4 result;

            if (uSkin == CHEMICAL)
            {
                result = vec4(
                    chemical,
                    uOpacity
                );
            }
            else if (uSkin == OUTLINE)
            {
                result = vec4(
                    mix(
                        uColor,
                        vec3(1.0),
                        0.25
                    ),
                    contour * uOpacity
                );
            }
            else if (uSkin == GLASS)
            {
                result = glassColor(
                    normal,
                    view
                );
            }
            else
            {
                result = vec4(
                    base,
                    uOpacity
                );
            }

            if (result.a <= 0.001)
                discard;

            fragmentColor = clamp(
                result,
                0.0,
                1.0
            );
        }
    )GLSL";

    // ========================================================
    // NUMERICAL UTILITIES
    // ========================================================

    float validRadius(double radius) noexcept
    {
        if (
            !std::isfinite(radius) ||
            radius <= 0.0 ||
            radius >
                static_cast<double>(
                    std::numeric_limits<float>::max()
                )
        )
        {
            return 0.0f;
        }

        return static_cast<float>(radius);
    }

    bool isFinite(
        const glm::vec3& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }

    bool isFinite(
        const glm::vec4& value
    ) noexcept
    {
        return
            std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z) &&
            std::isfinite(value.w);
    }

    glm::vec3 safeNormalize(
        const glm::vec3& value,
        const glm::vec3& fallback
    ) noexcept
    {
        if (!isFinite(value))
            return fallback;

        const float magnitude =
            glm::length(value);

        if (
            !std::isfinite(magnitude) ||
            magnitude <= 0.000001f
        )
        {
            return fallback;
        }

        return value / magnitude;
    }

    float getOpacity(
        const AtomicSphereSettings& settings
    ) noexcept
    {
        return AtomicColorPalette::normalize(
            settings.opacity,
            1.0f
        );
    }

    // ========================================================
    // GLYPH BITMAP
    // ========================================================

    struct GlyphBitmap
    {
        int x = 0;
        int y = 0;

        int width = 0;
        int height = 0;

        std::vector<unsigned char> pixels;
    };

    bool appendGlyphs(
        FT_Face face,
        const std::string& text,
        unsigned int pixelSize,
        int baseline,
        int& penX,
        std::vector<GlyphBitmap>& glyphs
    )
    {
        if (
            FT_Set_Pixel_Sizes(
                face,
                0,
                pixelSize
            ) != 0
        )
        {
            return false;
        }

        FT_UInt previous = 0;

        for (unsigned char character : text)
        {
            const FT_UInt index =
                FT_Get_Char_Index(
                    face,
                    character
                );

            if (index == 0)
                return false;

            if (
                previous != 0 &&
                FT_HAS_KERNING(face)
            )
            {
                FT_Vector kerning{};

                if (
                    FT_Get_Kerning(
                        face,
                        previous,
                        index,
                        FT_KERNING_DEFAULT,
                        &kerning
                    ) == 0
                )
                {
                    penX += static_cast<int>(
                        kerning.x / 64
                    );
                }
            }

            if (
                FT_Load_Glyph(
                    face,
                    index,
                    FT_LOAD_DEFAULT |
                    FT_LOAD_NO_BITMAP
                ) != 0
            )
            {
                return false;
            }

            if (
                FT_Render_Glyph(
                    face->glyph,
                    FT_RENDER_MODE_NORMAL
                ) != 0
            )
            {
                return false;
            }

            const FT_GlyphSlot slot =
                face->glyph;

            const FT_Bitmap& bitmap =
                slot->bitmap;

            GlyphBitmap glyph;

            glyph.x =
                penX + slot->bitmap_left;

            glyph.y =
                baseline - slot->bitmap_top;

            glyph.width =
                static_cast<int>(bitmap.width);

            glyph.height =
                static_cast<int>(bitmap.rows);

            if (
                glyph.width > 0 &&
                glyph.height > 0
            )
            {
                if (
                    bitmap.pixel_mode !=
                    FT_PIXEL_MODE_GRAY ||
                    bitmap.buffer == nullptr
                )
                {
                    return false;
                }

                glyph.pixels.resize(
                    static_cast<std::size_t>(glyph.width) *
                    static_cast<std::size_t>(glyph.height)
                );

                for (
                    int row = 0;
                    row < glyph.height;
                    ++row
                )
                {
                    const unsigned char* source =
                        bitmap.buffer +
                        static_cast<std::ptrdiff_t>(row) *
                        bitmap.pitch;

                    unsigned char* destination =
                        glyph.pixels.data() +
                        static_cast<std::size_t>(row) *
                        glyph.width;

                    std::copy_n(
                        source,
                        glyph.width,
                        destination
                    );
                }

                glyphs.push_back(
                    std::move(glyph)
                );
            }

            penX += static_cast<int>(
                slot->advance.x / 64
            );

            previous = index;
        }

        return true;
    }

    // ========================================================
    // TEXTURE BINDING STATE
    // ========================================================

    class TextureBindingGuard
    {
    public:
        TextureBindingGuard()
        {
            glGetIntegerv(
                GL_ACTIVE_TEXTURE,
                &activeTexture
            );

            glActiveTexture(GL_TEXTURE0);

            glGetIntegerv(
                GL_TEXTURE_BINDING_2D,
                &textureBinding
            );

            glGetIntegerv(
                GL_SAMPLER_BINDING,
                &samplerBinding
            );

            glBindSampler(0, 0);
        }

        ~TextureBindingGuard()
        {
            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_2D,
                static_cast<GLuint>(textureBinding)
            );

            glBindSampler(
                0,
                static_cast<GLuint>(samplerBinding)
            );

            glActiveTexture(
                static_cast<GLenum>(activeTexture)
            );
        }

        TextureBindingGuard(
            const TextureBindingGuard&
        ) = delete;

        TextureBindingGuard& operator=(
            const TextureBindingGuard&
        ) = delete;

    private:
        GLint activeTexture = GL_TEXTURE0;
        GLint textureBinding = 0;
        GLint samplerBinding = 0;
    };

    // ========================================================
    // PIXEL UPLOAD STATE
    // ========================================================

    class PixelUploadGuard
    {
    public:
        PixelUploadGuard()
        {
            glGetIntegerv(
                GL_UNPACK_ALIGNMENT,
                &alignment
            );

            glGetIntegerv(
                GL_UNPACK_ROW_LENGTH,
                &rowLength
            );

            glGetIntegerv(
                GL_UNPACK_SKIP_PIXELS,
                &skipPixels
            );

            glGetIntegerv(
                GL_UNPACK_SKIP_ROWS,
                &skipRows
            );

            glGetIntegerv(
                GL_PIXEL_UNPACK_BUFFER_BINDING,
                &buffer
            );

            glBindBuffer(
                GL_PIXEL_UNPACK_BUFFER,
                0
            );

            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
        }

        ~PixelUploadGuard()
        {
            glPixelStorei(
                GL_UNPACK_ALIGNMENT,
                alignment
            );

            glPixelStorei(
                GL_UNPACK_ROW_LENGTH,
                rowLength
            );

            glPixelStorei(
                GL_UNPACK_SKIP_PIXELS,
                skipPixels
            );

            glPixelStorei(
                GL_UNPACK_SKIP_ROWS,
                skipRows
            );

            glBindBuffer(
                GL_PIXEL_UNPACK_BUFFER,
                static_cast<GLuint>(buffer)
            );
        }

        PixelUploadGuard(
            const PixelUploadGuard&
        ) = delete;

        PixelUploadGuard& operator=(
            const PixelUploadGuard&
        ) = delete;

    private:
        GLint alignment = 4;
        GLint rowLength = 0;
        GLint skipPixels = 0;
        GLint skipRows = 0;
        GLint buffer = 0;
    };
}

// ============================================================
// LIFECYCLE
// ============================================================

AtomicSphereRenderer1::~AtomicSphereRenderer1()
{
    clear();
}

bool AtomicSphereRenderer1::initialize(
    const std::string& fontPath
)
{
    clear();

    if (
        !shader.initialize(
            VERTEX_SHADER,
            FRAGMENT_SHADER
        )
    )
    {
        return false;
    }

    if (!locateUniforms())
    {
        clear();
        return false;
    }

    if (!initializeFont(fontPath))
    {
        clear();
        return false;
    }

    return true;
}

bool AtomicSphereRenderer1::initializeFont(
    const std::string& fontPath
)
{
    if (fontPath.empty())
    {
        std::cerr
            << "Atomic sphere: empty font path\n";

        return false;
    }

    if (
        FT_Init_FreeType(
            &fontLibrary
        ) != 0
    )
    {
        fontLibrary = nullptr;

        std::cerr
            << "Atomic sphere: FreeType initialization failed\n";

        return false;
    }

    if (
        FT_New_Face(
            fontLibrary,
            fontPath.c_str(),
            0,
            &fontFace
        ) != 0
    )
    {
        fontFace = nullptr;

        std::cerr
            << "Atomic sphere: unable to load font: "
            << fontPath
            << '\n';

        return false;
    }

    if (
        FT_Select_Charmap(
            fontFace,
            FT_ENCODING_UNICODE
        ) != 0
    )
    {
        return false;
    }

    return true;
}

void AtomicSphereRenderer1::clear() noexcept
{
    for (auto& entry : chemicalTextures)
    {
        if (entry.second.id != 0)
        {
            glDeleteTextures(
                1,
                &entry.second.id
            );
        }
    }

    chemicalTextures.clear();

    if (fontFace != nullptr)
    {
        FT_Done_Face(fontFace);
        fontFace = nullptr;
    }

    if (fontLibrary != nullptr)
    {
        FT_Done_FreeType(fontLibrary);
        fontLibrary = nullptr;
    }

    shader.clear();

    uniforms = UniformLocations{};
}

bool AtomicSphereRenderer1::isValid()
    const noexcept
{
    return
        shader.isValid() &&
        fontFace != nullptr;
}

bool AtomicSphereRenderer1::locateUniforms()
{
    uniforms.viewProjection =
        shader.getUniformLocation("uViewProjection");

    uniforms.model =
        shader.getUniformLocation("uModel");

    uniforms.viewOrigin =
        shader.getUniformLocation("uViewOrigin");

    uniforms.cameraRight =
        shader.getUniformLocation("uCameraRight");

    uniforms.cameraUp =
        shader.getUniformLocation("uCameraUp");

    uniforms.color =
        shader.getUniformLocation("uColor");

    uniforms.textColor =
        shader.getUniformLocation("uTextColor");

    uniforms.opacity =
        shader.getUniformLocation("uOpacity");

    uniforms.skin =
        shader.getUniformLocation("uSkin");

    uniforms.chemicalTexture =
        shader.getUniformLocation("uChemicalTexture");

    uniforms.chemicalAspect =
        shader.getUniformLocation("uChemicalAspect");

    return
        uniforms.viewProjection >= 0 &&
        uniforms.model >= 0 &&
        uniforms.viewOrigin >= 0 &&
        uniforms.cameraRight >= 0 &&
        uniforms.cameraUp >= 0 &&
        uniforms.color >= 0 &&
        uniforms.textColor >= 0 &&
        uniforms.opacity >= 0 &&
        uniforms.skin >= 0 &&
        uniforms.chemicalTexture >= 0 &&
        uniforms.chemicalAspect >= 0;
}

// ============================================================
// ATOMIC RADII
// ============================================================

bool AtomicSphereRenderer1::supports(
    const AtomicSpecies& species,
    AtomicSphereRadius radius
) noexcept
{
    return getRadius(
        species,
        radius
    ) > 0.0f;
}

float AtomicSphereRenderer1::getRadius(
    const AtomicSpecies& species,
    AtomicSphereRadius radius
) noexcept
{
    switch (radius)
    {
        case AtomicSphereRadius::Mean:
            return validRadius(
                species.atomic_radii.mean
            );

        case AtomicSphereRadius::RMS:
            return validRadius(
                species.atomic_radii.rms
            );

        case AtomicSphereRadius::Probability90:
            return validRadius(
                species.atomic_radii.r90
            );

        case AtomicSphereRadius::Probability95:
            return validRadius(
                species.atomic_radii.r95
            );

        case AtomicSphereRadius::Probability99:
            return validRadius(
                species.atomic_radii.r99
            );

        case AtomicSphereRadius::Covalent:
            return validRadius(
                species.covalent_radius.value_or(0.0)
            );

        case AtomicSphereRadius::VanDerWaals:
            return validRadius(
                species.vdw_radius.value_or(0.0)
            );
    }

    return 0.0f;
}

// ============================================================
// COLOR RESOLUTION
// ============================================================

glm::vec3 AtomicSphereRenderer1::getColor(
    const AtomicSpecies& species,
    const AtomicSphereSettings& settings
) noexcept
{
    switch (settings.colorMode)
    {
        case AtomicSphereColorMode::CPK:
        {
            return AtomicColorPalette::cpk(
                species.protons
            );
        }

        case AtomicSphereColorMode::Procedural:
        {
            return AtomicColorPalette::procedural(
                species.protons
            );
        }

        case AtomicSphereColorMode::Custom:
        {
            return AtomicColorPalette::sanitize(
                settings.color
            );
        }
    }

    return AtomicColorPalette::cpk(
        species.protons
    );
}

// ============================================================
// CHEMICAL IDENTITY
// ============================================================

std::string AtomicSphereRenderer1::getChemicalSymbol(
    const AtomicSpecies& species
)
{
    return species.element_symbol;
}

std::string AtomicSphereRenderer1::getChargeLabel(
    const AtomicSpecies& species
)
{
    const long long charge =
        static_cast<long long>(species.protons) -
        static_cast<long long>(species.electrons);

    if (charge == 0)
        return {};

    const long long magnitude =
        charge > 0
            ? charge
            : -charge;

    std::string result;

    if (magnitude > 1)
    {
        result =
            std::to_string(magnitude);
    }

    result +=
        charge > 0
            ? '+'
            : '-';

    return result;
}

// ============================================================
// CHEMICAL TEXTURE GENERATION
// ============================================================

AtomicSphereRenderer1::ChemicalTexture
AtomicSphereRenderer1::createChemicalTexture(
    const std::string& symbol,
    const std::string& charge
) const
{
    ChemicalTexture result;

    if (
        fontFace == nullptr ||
        symbol.empty()
    )
    {
        return result;
    }

    constexpr unsigned int SYMBOL_SIZE = 128;
    constexpr unsigned int CHARGE_SIZE = 68;

    constexpr int SYMBOL_BASELINE = 128;
    constexpr int CHARGE_BASELINE = 62;

    constexpr int PADDING = 8;

    std::vector<GlyphBitmap> glyphs;

    int penX = 0;

    if (
        !appendGlyphs(
            fontFace,
            symbol,
            SYMBOL_SIZE,
            SYMBOL_BASELINE,
            penX,
            glyphs
        )
    )
    {
        return result;
    }

    if (!charge.empty())
    {
        penX += 4;

        if (
            !appendGlyphs(
                fontFace,
                charge,
                CHARGE_SIZE,
                CHARGE_BASELINE,
                penX,
                glyphs
            )
        )
        {
            return result;
        }
    }

    if (glyphs.empty())
        return result;

    int minX = std::numeric_limits<int>::max();
    int minY = std::numeric_limits<int>::max();

    int maxX = std::numeric_limits<int>::min();
    int maxY = std::numeric_limits<int>::min();

    for (const GlyphBitmap& glyph : glyphs)
    {
        minX = std::min(
            minX,
            glyph.x
        );

        minY = std::min(
            minY,
            glyph.y
        );

        maxX = std::max(
            maxX,
            glyph.x + glyph.width
        );

        maxY = std::max(
            maxY,
            glyph.y + glyph.height
        );
    }

    const int width =
        maxX - minX + PADDING * 2;

    const int height =
        maxY - minY + PADDING * 2;

    if (
        width <= 0 ||
        height <= 0
    )
    {
        return result;
    }

    GLint maximumTextureSize = 0;

    glGetIntegerv(
        GL_MAX_TEXTURE_SIZE,
        &maximumTextureSize
    );

    if (
        width > maximumTextureSize ||
        height > maximumTextureSize
    )
    {
        return result;
    }

    std::vector<unsigned char> pixels(
        static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height),
        0
    );

    // Compose all glyphs into a single alpha mask.

    for (const GlyphBitmap& glyph : glyphs)
    {
        const int destinationX =
            glyph.x - minX + PADDING;

        const int destinationY =
            glyph.y - minY + PADDING;

        for (
            int y = 0;
            y < glyph.height;
            ++y
        )
        {
            for (
                int x = 0;
                x < glyph.width;
                ++x
            )
            {
                const std::size_t sourceIndex =
                    static_cast<std::size_t>(y) *
                    glyph.width + x;

                const std::size_t destinationIndex =
                    static_cast<std::size_t>(
                        destinationY + y
                    ) * width +
                    destinationX + x;

                pixels[destinationIndex] =
                    std::max(
                        pixels[destinationIndex],
                        glyph.pixels[sourceIndex]
                    );
            }
        }
    }

    // Upload the texture while preserving OpenGL state.

    TextureBindingGuard textureState;
    PixelUploadGuard pixelState;

    glGenTextures(
        1,
        &result.id
    );

    if (result.id == 0)
        return result;

    glBindTexture(
        GL_TEXTURE_2D,
        result.id
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_R8,
        width,
        height,
        0,
        GL_RED,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );

    GLint uploadedWidth = 0;
    GLint uploadedHeight = 0;

    glGetTexLevelParameteriv(
        GL_TEXTURE_2D,
        0,
        GL_TEXTURE_WIDTH,
        &uploadedWidth
    );

    glGetTexLevelParameteriv(
        GL_TEXTURE_2D,
        0,
        GL_TEXTURE_HEIGHT,
        &uploadedHeight
    );

    if (
        uploadedWidth != width ||
        uploadedHeight != height
    )
    {
        glDeleteTextures(
            1,
            &result.id
        );

        return ChemicalTexture{};
    }

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_BORDER
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_BORDER
    );

    constexpr float borderColor[4] = {
        0.0f,
        0.0f,
        0.0f,
        0.0f
    };

    glTexParameterfv(
        GL_TEXTURE_2D,
        GL_TEXTURE_BORDER_COLOR,
        borderColor
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glGenerateMipmap(
        GL_TEXTURE_2D
    );

    result.aspectRatio =
        static_cast<float>(width) /
        static_cast<float>(height);

    return result;
}

// ============================================================
// CHEMICAL TEXTURE CACHE
// ============================================================

const AtomicSphereRenderer1::ChemicalTexture*
AtomicSphereRenderer1::getChemicalTexture(
    const AtomicSpecies& species
) const
{
    const std::string symbol =
        getChemicalSymbol(species);

    const std::string charge =
        getChargeLabel(species);

    const std::string key =
        symbol + ":" + charge;

    const auto existing =
        chemicalTextures.find(key);

    if (
        existing !=
        chemicalTextures.end()
    )
    {
        return
            existing->second.id != 0
                ? &existing->second
                : nullptr;
    }

    auto insertion =
        chemicalTextures.try_emplace(key);

    auto& texture =
        insertion.first->second;

    texture = createChemicalTexture(
        symbol,
        charge
    );

    if (texture.id == 0)
    {
        std::cerr
            << "Atomic sphere: unable to generate chemical texture: "
            << key
            << '\n';

        return nullptr;
    }

    return &texture;
}

// ============================================================
// OPACITY CLASSIFICATION
// ============================================================

bool AtomicSphereRenderer1::isOpaque(
    const AtomicSphereSettings& settings
) noexcept
{
    const bool solid =
        settings.skin == AtomicSphereSkin::Classic ||
        settings.skin == AtomicSphereSkin::Chemical;

    return
        solid &&
        getOpacity(settings) >= 1.0f;
}

// ============================================================
// CAMERA ORIGIN
// ============================================================

glm::vec4 AtomicSphereRenderer1::calculateViewOrigin(
    const glm::mat4& viewProjection
) noexcept
{
    const glm::vec4 fallback(
        0.0f,
        0.0f,
        1.0f,
        0.0f
    );

    const float determinant =
        glm::determinant(viewProjection);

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

    if (!isFinite(origin))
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
// CAMERA BASIS
// ============================================================

void AtomicSphereRenderer1::calculateCameraBasis(
    const glm::mat4& viewProjection,
    glm::vec3& right,
    glm::vec3& up
) noexcept
{
    right = safeNormalize(
        glm::vec3(
            viewProjection[0][0],
            viewProjection[1][0],
            viewProjection[2][0]
        ),
        glm::vec3(
            1.0f,
            0.0f,
            0.0f
        )
    );

    up = glm::vec3(
        viewProjection[0][1],
        viewProjection[1][1],
        viewProjection[2][1]
    );

    up -= right * glm::dot(
        up,
        right
    );

    up = safeNormalize(
        up,
        glm::vec3(
            0.0f,
            1.0f,
            0.0f
        )
    );
}

// ============================================================
// SPHERE RENDERING
// ============================================================

void AtomicSphereRenderer1::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const glm::mat4& viewProjection,
    const AtomicMesh& unitSphere,
    const AtomicSphereSettings& settings
) const
{
    if (
        !isValid() ||
        !unitSphere.isValid() ||
        !unitSphere.isTriangleMesh() ||
        !isFinite(center)
    )
    {
        return;
    }

    const float radius =
        getRadius(
            species,
            settings.radius
        );

    if (radius <= 0.0f)
        return;

    const float opacity =
        getOpacity(settings);

    if (opacity <= 0.001f)
        return;

    int skin = std::clamp(
        static_cast<int>(settings.skin),
        0,
        3
    );

    // Resolve the surface color independently
    // from the selected skin.

    const glm::vec3 color =
        getColor(
            species,
            settings
        );

    // Select the most readable chemical label.

    const glm::vec3 textColor =
        AtomicColorPalette::contrastingText(
            color
        );

    // Generate the chemical texture only when required.

    const ChemicalTexture* texture = nullptr;

    if (
        skin ==
        static_cast<int>(
            AtomicSphereSkin::Chemical
        )
    )
    {
        texture =
            getChemicalTexture(species);

        if (texture == nullptr)
        {
            skin = static_cast<int>(
                AtomicSphereSkin::Classic
            );
        }
    }

    // Transform the shared unit sphere.
    // World-space unit: angstrom.

    glm::mat4 model(1.0f);

    model[0][0] = radius;
    model[1][1] = radius;
    model[2][2] = radius;

    model[3] = glm::vec4(
        center,
        1.0f
    );

    glm::vec3 cameraRight;
    glm::vec3 cameraUp;

    calculateCameraBasis(
        viewProjection,
        cameraRight,
        cameraUp
    );

    const glm::vec4 viewOrigin =
        calculateViewOrigin(
            viewProjection
        );

    TextureBindingGuard textureState;

    shader.bind();

    shader.setMat4(
        uniforms.viewProjection,
        viewProjection
    );

    shader.setMat4(
        uniforms.model,
        model
    );

    shader.setVec4(
        uniforms.viewOrigin,
        viewOrigin
    );

    shader.setVec3(
        uniforms.cameraRight,
        cameraRight
    );

    shader.setVec3(
        uniforms.cameraUp,
        cameraUp
    );

    shader.setVec3(
        uniforms.color,
        color
    );

    shader.setVec3(
        uniforms.textColor,
        textColor
    );

    shader.setFloat(
        uniforms.opacity,
        opacity
    );

    shader.setInt(
        uniforms.skin,
        skin
    );

    shader.setInt(
        uniforms.chemicalTexture,
        0
    );

    shader.setFloat(
        uniforms.chemicalAspect,
        texture != nullptr
            ? texture->aspectRatio
            : 1.0f
    );

    glBindTexture(
        GL_TEXTURE_2D,
        texture != nullptr
            ? texture->id
            : 0
    );

    unitSphere.draw();
}