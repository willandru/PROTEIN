#pragma once

#include <string>
#include <unordered_map>
#include <cstdint>
#include <vector>

class TextRenderer
{
public:
    TextRenderer() = default;
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool initialize(const std::string& fontPath);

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

    std::unordered_map<std::uint32_t, Glyph> glyphs;

    unsigned int program = 0;
    unsigned int vao = 0;
    unsigned int vbo = 0;

    static constexpr int FONT_SIZE = 48;

    static std::vector<std::uint32_t> decodeUTF8(
        const std::string& text
    );

    const Glyph* findGlyph(
        std::uint32_t codepoint
    ) const;

    bool createProgram();

    void cleanup();
};