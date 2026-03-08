#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

#include "gfx/gfx.h"

#define SIZE_X 80
#define SIZE_Y 60

int main() {
  GLFWwindow *window;

  // Initialize GLFW
  if (!glfwInit()) {
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  // Create a window
  window = glfwCreateWindow(800, 600, "Test", NULL, NULL);
  if (!window) {
    glfwTerminate();
    return -1;
  }
  // Make window's the current context
  glfwMakeContextCurrent(window);

  // Initialie GLEW
  GLenum err = glewInit();

  if (err != GLEW_OK && err != 4) {
    fprintf(stderr, "[e] error: %s, code: %d\n", glewGetErrorString(err), err);
    glfwTerminate();
    return -1;
  }
  fprintf(stdout, "[i] status: Using GLEW %s\n", glewGetString(GLEW_VERSION));

  // Define points
  float positions[8] = {
      -1, -1, // 0
      1,  -1, // 1
      1,  1,  // 2
      -1, 1   // 3
  };
  u_int32_t indices[6] = {
      0, 1, 2, 2, 3, 0,
  };

  u_int32_t vertex_arr_buf;
  glGenVertexArrays(1, &vertex_arr_buf);
  glBindVertexArray(vertex_arr_buf);

  GFX_VertexBuffer vb =
      gfx_vertex_buffer_create(positions, 4 * 2 * sizeof(float));

  // Layout
  GFX_VertexLayout layout = gfx_vertex_layout_create();
  gfx_vertex_layout_push_f32(&layout, 2);

  // VAO
  GFX_VertexArray vao = gfx_vertex_array_create();
  gfx_vertex_array_add_buffer(&vao, &vb, &layout);

  // Index buffer
  GFX_IndexBuffer ib = gfx_index_buffer_create(indices, 6);

  // Create shader
  GFX_Shader shader = gfx_shader_create("./resources/shaders/basic.vert",
                                        "./resources/shaders/basic.frag");
  gfx_shader_uniform_set_2f(&shader, "u_window_size", 800.0, 600.0);

  // Set clear color
  glClearColor(0.1, 0.25, 0.35, 1.0);

  // SIMULATION

  const float gravity = -9.806;
  const float density = 10000;
  const float grid_size = 0.05;
  const float overrelaxation = 1.9;
  const float iterations = 100;
  const float delta = 1.0 / 120.0;

  const float cp = density * gravity / delta;

  float vx[SIZE_X * SIZE_Y] = {};
  float vy[SIZE_X * SIZE_Y] = {};
  float freedom[SIZE_X * SIZE_Y] = {};
  float pressure[SIZE_X * SIZE_Y] = {};

  float pressure_gradient[SIZE_X * SIZE_Y] = {};

  // Init
  for (u_int32_t x = 0; x < SIZE_X; ++x) {
    for (u_int32_t y = 0; y < SIZE_Y; ++y) {
      vx[x * SIZE_Y + y] = 0.0;
      vy[x * SIZE_Y + y] = 0.0;
      pressure[x * SIZE_Y + y] = 0.0;
      pressure_gradient[x * SIZE_Y + y] = 0.0;

      if (x == 0 || y == 0 || x == SIZE_X - 1 || y == SIZE_Y - 1) {
        freedom[x * SIZE_Y + y] = 0;
      } else if (x > 25 && x < 30 && y > 30 && y < 40) {
        freedom[x * SIZE_Y + y] = 0;
      } else {
        freedom[x * SIZE_Y + y] = 1;
      }
    }
  }

  gfx_shader_uniform_set_vec_1f(&shader, "u_freedom", SIZE_X * SIZE_Y,
                                freedom);

  // Unbind
  gfx_vertex_buffer_unbind();
  gfx_index_buffer_unbind();
  gfx_vertex_array_unbind();
  gfx_shader_unbind();

  while (!glfwWindowShouldClose(window)) {

    // SIMULATION
    for (u_int32_t x = 0; x < SIZE_X; ++x) {
      for (u_int32_t y = 0; y < SIZE_Y; ++y) {
        pressure[x * SIZE_Y + y] = 0.0;
      }
    }

    // Integration
    for (u_int32_t x = 1; x < SIZE_X - 1; ++x) {
      for (u_int32_t y = 1; y < SIZE_Y - 1; ++y) {
        if (freedom[x * SIZE_Y + y] != 0 && freedom[x * SIZE_Y + y - 1] != 0) {
          vy[x * SIZE_Y + y] += gravity * delta;
        }
      }
    }

    // Solve compression
    for (u_int32_t i = 0; i < iterations; ++i) {
      for (u_int32_t x = 1; x < SIZE_X - 1; ++x) {
        for (u_int32_t y = 1; y < SIZE_Y - 1; ++y) {
          if (freedom[x * SIZE_Y + y] == 0) {
            continue;
          }

          // Compute freedom factor
          const float sx0 = freedom[(x - 1) * SIZE_Y + y];
          const float sx1 = freedom[(x + 1) * SIZE_Y + y];
          const float sy0 = freedom[x * SIZE_Y + y - 1];
          const float sy1 = freedom[x * SIZE_Y + y + 1];

          const float s = sx0 + sx1 + sy0 + sy1;
          if (s <= 0) {
            continue;
          }

          // Compute divergence and apply overrelaxation
          const float divergence = vx[(x + 1) * SIZE_Y + y] -
                                   vx[x * SIZE_Y + y] + vy[x * SIZE_Y + y + 1] -
                                   vy[x * SIZE_Y + y];

          float dp = -divergence / s;
          dp *= overrelaxation;

          pressure[x * SIZE_Y + y] += cp * dp;

          vx[x * SIZE_Y + y] += -dp * sx0;
          vx[(x + 1) * SIZE_Y + y] += dp * sx1;

          vy[x * SIZE_Y + y] += -dp * sy0;
          vy[x * SIZE_Y + y + 1] += dp * sy1;
        }
      }
    }

    // Set gradient
    float min = pressure[0];
    float max = pressure[0];
    for (u_int32_t x = 1; x < SIZE_X - 1; ++x) {
      for (u_int32_t y = 1; y < SIZE_Y - 1; ++y) {
        min = fmin(min, pressure[x * SIZE_Y + y]);
        max = fmax(max, pressure[x * SIZE_Y + y]);
      }
    }
    float s = max - min;

    for (u_int32_t x = 1; x < SIZE_X - 1; ++x) {
      for (u_int32_t y = 1; y < SIZE_Y - 1; ++y) {
        pressure_gradient[x * SIZE_Y + y] =
            (pressure[x * SIZE_Y + y] - min) / s;
      }
    }

    gfx_shader_uniform_set_vec_1f(&shader, "u_pressure", SIZE_X * SIZE_Y,
                                  pressure_gradient);

    // RENDER

    glClear(GL_COLOR_BUFFER_BIT);

    gfx_shader_bind(&shader);
    gfx_vertex_array_bind(&vao);
    gfx_index_buffer_bind(&ib);
    GLCall(glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, NULL));

    // Swap front and back buffers
    glfwSwapBuffers(window);
    // Poll for and process events
    glfwPollEvents();
  }

  gfx_vertex_buffer_destroy(&vb);
  gfx_index_buffer_destroy(&ib);
  gfx_vertex_array_destroy(&vao);
  gfx_shader_destroy(&shader);

  glfwTerminate();

  return 0;
}
