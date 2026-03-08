cmake_minimum_required(VERSION 3.27)
project(opengl-lbm C)
set(CMAKE_C_STANDARD 99)

# Add OpenGL
find_package(OpenGL REQUIRED)

# Add GLFW
include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY "https://github.com/glfw/glfw"
    GIT_TAG "3.4"
    GIT_PROGRESS TRUE
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)

# Add GLEW
find_package(GLEW REQUIRED)

# Add GFX
set(GFXSOURCES ./gfx/gfx_renderer.c ./gfx/gfx_vertex_buffer.c ./gfx/gfx_index_buffer.c ./gfx/gfx_vertex_array.c ./gfx/gfx_shader.c ./gfx/gfx.h)
add_library(gfx ${GFXSOURCES})
target_include_directories(gfx PUBLIC ./gfx)
target_link_libraries(gfx PRIVATE OpenGL::GL glfw GLEW::glew)

# Add executable
add_executable(opengl-lbm main.c)
target_compile_options(opengl-lbm PUBLIC)
target_include_directories(opengl-lbm PUBLIC . ./gfx)
target_link_libraries(opengl-lbm PRIVATE OpenGL::GL glfw GLEW::glew gfx)

if(MSVC)
  set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
else()
  set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
  set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
endif()

file(
    COPY ${CMAKE_CURRENT_SOURCE_DIR}/resources
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
)
