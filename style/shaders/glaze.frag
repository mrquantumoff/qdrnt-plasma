// SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
// SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
#version 440

// The light of the pointer on the edge of a rounded rectangle and on the rest of it

layout(location = 0) in vec2 position;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    // both premultiplied
    vec4 rim;
    vec4 fill;
    vec2 size;
    vec2 at;
    // how much there is of the rim and the fill far from the pointer, and where that begins
    vec2 far;
    vec2 reach;
    // radii, from the top left one on, clockwise
    vec4 corners;
    // the size of one on the screen
    float pixel;
};

void main()
{
    vec2 side = position - 0.5 * size;
    vec2 ends = side.x < 0.0 ? corners.xw : corners.yz;
    float radius = side.y < 0.0 ? ends.x : ends.y;
    vec2 q = abs(side) - 0.5 * size + radius;
    float edge = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
    float inside = clamp(0.5 - edge / pixel, 0.0, 1.0);
    float line = inside * clamp(1.5 + (edge + 1.0 - pixel) / pixel, 0.0, 1.0);

    vec2 part = min(vec2(distance(position, at)) / reach, 1.0);
    vec2 light = mix(far, vec2(1.0), (1.0 - part * part) * (1.0 - part * part));
    vec4 below = fill * light.y * inside;
    vec4 above = rim * light.x * line;
    fragColor = above + below * (1.0 - above.a);
}
