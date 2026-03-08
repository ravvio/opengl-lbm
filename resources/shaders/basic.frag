#version 330 core

uniform vec2 u_window_size;
uniform float u_pressure[80 * 60];
uniform float u_freedom[80 * 60];

layout(location = 0) out vec4 color;

void main() {
    vec2 coord = vec2(
        gl_FragCoord.x / u_window_size.x,
        1.0 - (gl_FragCoord.y / u_window_size.y)
    );

    int x = int(coord.x * 80);
    int y = int(coord.y * 60);

    if (u_freedom[x * 60 + y] == 0) {
        color = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    int resolution = 12;
    float val = floor(u_pressure[x * 60 + y] * resolution) / resolution;
    color = vec4(0, 0, val, 1.0);
}
