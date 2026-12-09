#pragma once

#include <string>
#include <unordered_map>

class TextRenderer
{
public:
    TextRenderer() = default;

    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;

    TextRenderer& operator=(
        const TextRenderer&
    ) = delete;

    bool initialize(
        const std::string& fontPath
    );

    void render(
        const std::string& text,
        float x,
        float y,
        float size,
        int framebufferWidth,
        int framebufferHeight,
        float r = 0.85f,
        float g = 0.85f,
        float b = 0.85f
    ) const;

    float measure(
        const std::string& text,
        float size
    ) const;

private:
    struct Glyph
    {
        unsigned int texture = 0;

        int width = 0;
        int height = 0;

        int bearingX = 0;
        int bearingY = 0;

        unsigned int advance = 0;
    };

    std::unordered_map<char, Glyph> glyphs;

    unsigned int program = 0;
    unsigned int vao = 0;
    unsigned int vbo = 0;

    static constexpr int FONT_SIZE = 48;

    bool createProgram();

    void cleanup();
};