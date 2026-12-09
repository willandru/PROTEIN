#include "TextRenderer.h"

#include <glad/glad.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

namespace
{
    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec4 vertex;

        uniform mat4 projection;

        out vec2 textureCoordinates;

        void main()
        {
            gl_Position =
                projection *
                vec4(vertex.xy, 0.0, 1.0);

            textureCoordinates = vertex.zw;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec2 textureCoordinates;

        uniform sampler2D glyphTexture;
        uniform vec3 textColor;

        out vec4 color;

        void main()
        {
            float alpha =
                texture(
                    glyphTexture,
                    textureCoordinates
                ).r;

            color = vec4(textColor, alpha);
        }
    )";

    unsigned int compileShader(
        unsigned int type,
        const char* source)
    {
        unsigned int shader =
            glCreateShader(type);

        glShaderSource(
            shader, 1, &source, nullptr
        );

        glCompileShader(shader);

        int success = 0;

        glGetShaderiv(
            shader,
            GL_COMPILE_STATUS,
            &success
        );

        if (!success)
        {
            char log[2048]{};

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

bool TextRenderer::createProgram()
{
    const unsigned int vertex =
        compileShader(
            GL_VERTEX_SHADER,
            vertexSource
        );

    if (!vertex)
        return false;

    const unsigned int fragment =
        compileShader(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );

    if (!fragment)
    {
        glDeleteShader(vertex);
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
        char log[2048]{};

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << log << '\n';

        glDeleteProgram(program);

        program = 0;

        return false;
    }

    return true;
}

bool TextRenderer::initialize(
    const std::string& fontPath)
{
    if (program)
        return true;

    if (!createProgram())
        return false;

    FT_Library library = nullptr;

    if (FT_Init_FreeType(&library))
    {
        cleanup();
        return false;
    }

    FT_Face face = nullptr;

    if (FT_New_Face(
        library,
        fontPath.c_str(),
        0,
        &face))
    {
        std::cerr
            << "Failed to load font: "
            << fontPath << '\n';

        FT_Done_FreeType(library);

        cleanup();

        return false;
    }

    if (FT_Set_Pixel_Sizes(
        face, 0, FONT_SIZE))
    {
        FT_Done_Face(face);
        FT_Done_FreeType(library);

        cleanup();

        return false;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (unsigned int c = 32; c < 127; ++c)
    {
        if (FT_Load_Char(
            face,
            c,
            FT_LOAD_RENDER))
        {
            continue;
        }

        Glyph glyph;

        glyph.width =
            face->glyph->bitmap.width;

        glyph.height =
            face->glyph->bitmap.rows;

        glyph.bearingX =
            face->glyph->bitmap_left;

        glyph.bearingY =
            face->glyph->bitmap_top;

        glyph.advance =
            static_cast<unsigned int>(
                face->glyph->advance.x
            );

        if (glyph.width > 0 &&
            glyph.height > 0)
        {
            glGenTextures(
                1,
                &glyph.texture
            );

            glBindTexture(
                GL_TEXTURE_2D,
                glyph.texture
            );

            glTexImage2D(
                GL_TEXTURE_2D,
                0,
                GL_R8,
                glyph.width,
                glyph.height,
                0,
                GL_RED,
                GL_UNSIGNED_BYTE,
                face->glyph->bitmap.buffer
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

        glyphs.emplace(
            static_cast<char>(c),
            glyph
        );
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    FT_Done_Face(face);
    FT_Done_FreeType(library);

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

    if (glyphs.empty())
    {
        cleanup();
        return false;
    }

    return true;
}

float TextRenderer::measure(
    const std::string& text,
    float size) const
{
    const float scale =
        size / FONT_SIZE;

    float width = 0.0f;

    for (char c : text)
    {
        const auto iterator =
            glyphs.find(c);

        if (iterator != glyphs.end())
        {
            width +=
                (iterator->second.advance >> 6)
                * scale;
        }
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
    float b) const
{
    if (!program ||
        framebufferWidth <= 0 ||
        framebufferHeight <= 0)
    {
        return;
    }

    const float scale =
        size / FONT_SIZE;

    const glm::mat4 projection =
        glm::ortho(
            0.0f,
            static_cast<float>(framebufferWidth),
            0.0f,
            static_cast<float>(framebufferHeight)
        );

    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glUseProgram(program);

    glUniformMatrix4fv(
        glGetUniformLocation(
            program, "projection"
        ),
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3f(
        glGetUniformLocation(
            program, "textColor"
        ),
        r, g, b
    );

    glUniform1i(
        glGetUniformLocation(
            program, "glyphTexture"
        ),
        0
    );

    glActiveTexture(GL_TEXTURE0);

    glBindVertexArray(vao);

    for (char c : text)
    {
        const auto iterator =
            glyphs.find(c);

        if (iterator == glyphs.end())
            continue;

        const Glyph& glyph =
            iterator->second;

        const float xpos =
            x + glyph.bearingX * scale;

        const float ypos =
            y - (glyph.height - glyph.bearingY)
            * scale;

        const float w =
            glyph.width * scale;

        const float h =
            glyph.height * scale;

        if (glyph.texture)
        {
            const float vertices[6][4] =
            {
                {xpos,     ypos + h, 0.0f, 0.0f},
                {xpos,     ypos,     0.0f, 1.0f},
                {xpos + w, ypos,     1.0f, 1.0f},

                {xpos,     ypos + h, 0.0f, 0.0f},
                {xpos + w, ypos,     1.0f, 1.0f},
                {xpos + w, ypos + h, 1.0f, 0.0f}
            };

            glBindTexture(
                GL_TEXTURE_2D,
                glyph.texture
            );

            glBindBuffer(
                GL_ARRAY_BUFFER,
                vbo
            );

            glBufferSubData(
                GL_ARRAY_BUFFER,
                0,
                sizeof(vertices),
                vertices
            );

            glDrawArrays(
                GL_TRIANGLES,
                0,
                6
            );
        }

        x +=
            (glyph.advance >> 6)
            * scale;
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUseProgram(0);

    glDisable(GL_BLEND);
}

void TextRenderer::cleanup()
{
    for (const auto& entry : glyphs)
    {
        const unsigned int texture =
            entry.second.texture;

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