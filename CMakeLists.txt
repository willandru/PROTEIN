cmake_minimum_required(VERSION 3.20)

project(PROTEIN LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(externals/glfw-3.4)

add_library(glad STATIC
    externals/glad/src/glad.c
)

target_include_directories(glad PUBLIC
    externals/glad/include
)

set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)

add_subdirectory(externals/ft2143/freetype-2.14.3)

find_package(OpenGL REQUIRED)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_executable(PROTEIN ${SOURCE_FILES})

target_include_directories(PROTEIN PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/externals/glm"
    "${CMAKE_CURRENT_SOURCE_DIR}/externals"
)

target_compile_definitions(PROTEIN PRIVATE
    PROTEIN_FONT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/Agdasima/Agdasima-Regular.ttf"
    PROTEIN_ATOMIC_DATA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/py/data/atomic_species.csv"
    PROTEIN_ATOMIC_GEOMETRY_PATH="${CMAKE_CURRENT_SOURCE_DIR}/py/data/atomic_geometry.csv"
)

if(MSVC)
    target_compile_options(PROTEIN PRIVATE
        /utf-8
    )
endif()

target_link_libraries(PROTEIN PRIVATE
    glfw
    glad
    freetype
    OpenGL::GL
)