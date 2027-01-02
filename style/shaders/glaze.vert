// SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
// SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
#version 440

layout(location = 0) in vec4 vertex;
layout(location = 1) in vec2 coord;
layout(location = 0) out vec2 position;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    vec4 rim;
    vec4 fill;
    vec2 size;
    vec2 at;
    vec2 far;
    vec2 reach;
    vec4 corners;
    vec4 pulse;
    vec4 wave;
    float soft;
    float pulseFill;
    float pixel;
};

void main()
{
    position = coord;
    gl_Position = qt_Matrix * vertex;
}
