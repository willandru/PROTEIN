#include "TextRenderer.h"

#include <glad/glad.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

namespace
{
    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec4 vertex;

        uniform mat4 projection;

        out vec2 texCoords;

        void main()
        {
            gl_Position =
                projection * vec4(vertex.xy, 0.0, 1.0);

            texCoords = vertex.zw;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec2 texCoords;

        uniform sampler2D glyphTexture;
        uniform vec3 textColor;

        out vec4 fragmentColor;

        void main()
        {
            float alpha =
                texture(glyphTexture, texCoords).r;

            fragmentColor = vec4(textColor, alpha);
        }
    )";

    unsigned int compileShader(
        unsigned int type,
        const char* source
    )
    {
        unsigned int shader = glCreateShader(type);

        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        int success = 0;

        glGetShaderiv(
            shader,
            GL_COMPILE_STATUS,
            &success
        );

        if (!success)
        {
            char log[2048];

            glGetShaderInfoLog(
                shader,
                sizeof(log),
                nullptr,
                log
            );

            std::cerr << log << '\n';

            glDeleteShader(shader);

            return 0;
        }

        return shader;
    }
}

TextRenderer::~TextRenderer()
{
    cleanup();
}

std::vector<std::uint32_t>
TextRenderer::decodeUTF8(
    const std::string& text
)
{
    std::vector<std::uint32_t> result;

    for (std::size_t i = 0; i < text.size();)
    {
        unsigned char first =
            static_cast<unsigned char>(text[i]);

        std::uint32_t codepoint = 0;

        std::size_t length = 0;

        if (first < 0x80)
        {
            codepoint = first;
            length = 1;
        }
        else if ((first & 0xE0) == 0xC0)
        {
            codepoint = first & 0x1F;
            length = 2;
        }
        else if ((first & 0xF0) == 0xE0)
        {
            codepoint = first & 0x0F;
            length = 3;
        }
        else if ((first & 0xF8) == 0xF0)
        {
            codepoint = first & 0x07;
            length = 4;
        }
        else
        {
            result.push_back('?');
            ++i;
            continue;
        }

        if (i + length > text.size())
        {
            result.push_back('?');
            break;
        }

        bool valid = true;

        for (std::size_t j = 1; j < length; ++j)
        {
            unsigned char next =
                static_cast<unsigned char>(text[i + j]);

            if ((next & 0xC0) != 0x80)
            {
                valid = false;
                break;
            }

            codepoint =
                (codepoint << 6) | (next & 0x3F);
        }

        if (!valid ||
            (length == 2 && codepoint < 0x80) ||
            (length == 3 && codepoint < 0x800) ||
            (length == 4 && codepoint < 0x10000) ||
            codepoint > 0x10FFFF ||
            (codepoint >= 0xD800 && codepoint <= 0xDFFF))
        {
            result.push_back('?');
            ++i;
            continue;
        }

        result.push_back(codepoint);

        i += length;
    }

    return result;
}

const TextRenderer::Glyph*
TextRenderer::findGlyph(
    std::uint32_t codepoint
) const
{
    auto it = glyphs.find(codepoint);

    if (it != glyphs.end())
        return &it->second;

    it = glyphs.find('?');

    return it == glyphs.end()
        ? nullptr
        : &it->second;
}

bool TextRenderer::createProgram()
{
    unsigned int vertex =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    unsigned int fragment =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (!vertex || !fragment)
    {
        if (vertex)
            glDeleteShader(vertex);

        if (fragment)
            glDeleteShader(fragment);

        return false;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    int success = 0;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        char log[2048];

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << log << '\n';
    }

    return success != 0;
}

bool TextRenderer::initialize(
    const std::string& fontPath
)
{
    cleanup();

    if (!createProgram())
        return false;

    FT_Library library;

    if (FT_Init_FreeType(&library))
        return false;

    FT_Face face;

    if (FT_New_Face(
        library,
        fontPath.c_str(),
        0,
        &face
    ))
    {
        FT_Done_FreeType(library);
        return false;
    }

    if (FT_Set_Pixel_Sizes(face, 0, FONT_SIZE))
    {
        FT_Done_Face(face);
        FT_Done_FreeType(library);

        return false;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    auto loadGlyph = [&](std::uint32_t codepoint)
    {
        if (FT_Get_Char_Index(face, codepoint) == 0)
            return;

        if (FT_Load_Char(
            face,
            codepoint,
            FT_LOAD_RENDER
        ))
            return;

        Glyph glyph;

        glyph.width = face->glyph->bitmap.width;
        glyph.height = face->glyph->bitmap.rows;

        glyph.bearingX = face->glyph->bitmap_left;
        glyph.bearingY = face->glyph->bitmap_top;

        glyph.advance =
            static_cast<unsigned int>(
                face->glyph->advance.x
            );

        if (glyph.width > 0 && glyph.height > 0)
        {
            glGenTextures(1, &glyph.texture);

            glBindTexture(
                GL_TEXTURE_2D,
                glyph.texture
            );

            std::vector<unsigned char> pixels(
                glyph.width * glyph.height
            );

            const auto& bitmap = face->glyph->bitmap;

            for (int y = 0; y < glyph.height; ++y)
            {
                const unsigned char* row =
                    bitmap.buffer + y * bitmap.pitch;

                for (int x = 0; x < glyph.width; ++x)
                {
                    pixels[y * glyph.width + x] =
                        row[x];
                }
            }

            glTexImage2D(
                GL_TEXTURE_2D,
                0,
                GL_R8,
                glyph.width,
                glyph.height,
                0,
                GL_RED,
                GL_UNSIGNED_BYTE,
                pixels.data()
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_S,
                GL_CLAMP_TO_EDGE
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_T,
                GL_CLAMP_TO_EDGE
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_MIN_FILTER,
                GL_LINEAR
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_MAG_FILTER,
                GL_LINEAR
            );
        }

        glyphs.emplace(codepoint, glyph);
    };

    for (std::uint32_t c = 32; c <= 255; ++c)
        loadGlyph(c);

    for (std::uint32_t c = 0x2070; c <= 0x209F; ++c)
        loadGlyph(c);

    loadGlyph(0x2212);

    glBindTexture(GL_TEXTURE_2D, 0);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    FT_Done_Face(face);
    FT_Done_FreeType(library);

    if (glyphs.empty())
        return false;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(float) * 6 * 4,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glVertexAttribPointer(
        0,
        4,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

float TextRenderer::measure(
    const std::string& text,
    float size
) const
{
    float scale = size / FONT_SIZE;
    float width = 0.0f;

    for (auto codepoint : decodeUTF8(text))
    {
        const Glyph* glyph = findGlyph(codepoint);

        if (glyph)
            width += glyph->advance / 64.0f * scale;
    }

    return width;
}

void TextRenderer::render(
    const std::string& text,
    float x,
    float y,
    float size,
    int framebufferWidth,
    int framebufferHeight,
    float r,
    float g,
    float b
) const
{
    if (!program ||
        framebufferWidth <= 0 ||
        framebufferHeight <= 0)
        return;

    float scale = size / FONT_SIZE;

    glm::mat4 projection = glm::ortho(
        0.0f,
        static_cast<float>(framebufferWidth),
        0.0f,
        static_cast<float>(framebufferHeight)
    );

    GLboolean depthEnabled =
        glIsEnabled(GL_DEPTH_TEST);

    GLboolean blendEnabled =
        glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glUseProgram(program);

    glUniformMatrix4fv(
        glGetUniformLocation(program, "projection"),
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3f(
        glGetUniformLocation(program, "textColor"),
        r, g, b
    );

    glUniform1i(
        glGetUniformLocation(program, "glyphTexture"),
        0
    );

    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao);

    for (auto codepoint : decodeUTF8(text))
    {
        const Glyph* glyph = findGlyph(codepoint);

        if (!glyph)
            continue;

        float xpos =
            x + glyph->bearingX * scale;

        float ypos =
            y - (glyph->height - glyph->bearingY) * scale;

        float width = glyph->width * scale;
        float height = glyph->height * scale;

        if (glyph->texture)
        {
            float vertices[6][4] =
            {
                {xpos, ypos + height, 0.0f, 0.0f},
                {xpos, ypos, 0.0f, 1.0f},
                {xpos + width, ypos, 1.0f, 1.0f},

                {xpos, ypos + height, 0.0f, 0.0f},
                {xpos + width, ypos, 1.0f, 1.0f},
                {xpos + width, ypos + height, 1.0f, 0.0f}
            };

            glBindTexture(
                GL_TEXTURE_2D,
                glyph->texture
            );

            glBindBuffer(GL_ARRAY_BUFFER, vbo);

            glBufferSubData(
                GL_ARRAY_BUFFER,
                0,
                sizeof(vertices),
                vertices
            );

            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        x += glyph->advance / 64.0f * scale;
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    if (depthEnabled)
        glEnable(GL_DEPTH_TEST);

    if (!blendEnabled)
        glDisable(GL_BLEND);
}

void TextRenderer::cleanup()
{
    for (const auto& entry : glyphs)
    {
        unsigned int texture = entry.second.texture;

        if (texture)
            glDeleteTextures(1, &texture);
    }

    glyphs.clear();

    if (vbo)
        glDeleteBuffers(1, &vbo);

    if (vao)
        glDeleteVertexArrays(1, &vao);

    if (program)
        glDeleteProgram(program);

    vbo = 0;
    vao = 0;
    program = 0;
}