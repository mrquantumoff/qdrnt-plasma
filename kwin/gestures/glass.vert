// SPDX-License-Identifier: GPL-3.0-or-later
#version 440

layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;
layout(location = 0) out vec2 position;
layout(location = 1) out vec2 onScreen;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    float saturation;
    float contrast;
    float brightness;
    vec2 size;
    vec4 card;
};

void main()
{
    gl_Position = qt_Matrix * qt_Vertex;
    position = qt_MultiTexCoord0 * size;
    onScreen = vec2(0.5 + 0.5 * gl_Position.x, 0.5 + 0.5 * gl_Position.y);
}
