#pragma once

#include "AtomicSpecies.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "AtomicSphereSettings.h"

#include <glm/glm.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <string>
#include <unordered_map>

class AtomicSphereRenderer1
{
public:
    AtomicSphereRenderer1() = default;

    ~AtomicSphereRenderer1();

    AtomicSphereRenderer1(
        const AtomicSphereRenderer1&
    ) = delete;

    AtomicSphereRenderer1& operator=(
        const AtomicSphereRenderer1&
    ) = delete;

    bool initialize(
        const std::string& fontPath
    );

    void clear() noexcept;

    bool isValid() const noexcept;

    static bool supports(
        const AtomicSpecies& species,
        AtomicSphereRadius radius
    ) noexcept;

    static float getRadius(
        const AtomicSpecies& species,
        AtomicSphereRadius radius
    ) noexcept;

    static glm::vec3 getColor(
        const AtomicSpecies& species,
        const AtomicSphereSettings& settings
    ) noexcept;

    static std::string getChemicalSymbol(
        const AtomicSpecies& species
    );

    static std::string getChargeLabel(
        const AtomicSpecies& species
    );

    static bool isOpaque(
        const AtomicSphereSettings& settings
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        const AtomicMesh& unitSphere,
        const AtomicSphereSettings& settings
    ) const;

private:
    struct ChemicalTexture
    {
        unsigned int id = 0;

        float aspectRatio = 1.0f;
    };

    struct UniformLocations
    {
        int viewProjection = -1;
        int model = -1;
        int viewOrigin = -1;

        int cameraRight = -1;
        int cameraUp = -1;

        int color = -1;
        int textColor = -1;

        int opacity = -1;
        int skin = -1;

        int chemicalTexture = -1;
        int chemicalAspect = -1;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    FT_Library fontLibrary = nullptr;
    FT_Face fontFace = nullptr;

    mutable std::unordered_map<
        std::string,
        ChemicalTexture
    > chemicalTextures;

    bool initializeFont(
        const std::string& fontPath
    );

    bool locateUniforms();

    const ChemicalTexture* getChemicalTexture(
        const AtomicSpecies& species
    ) const;

    ChemicalTexture createChemicalTexture(
        const std::string& symbol,
        const std::string& charge
    ) const;

    static glm::vec4 calculateViewOrigin(
        const glm::mat4& viewProjection
    ) noexcept;

    static void calculateCameraBasis(
        const glm::mat4& viewProjection,
        glm::vec3& right,
        glm::vec3& up
    ) noexcept;
};