// SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
// SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
#version 440

// The light of the pointer on the edge of a rounded rectangle and on the rest of it, and the wave of a click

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
    // the wave of a click: premultiplied on the rim, how much of that there is on the rest,
    // where it began, how far it is, and how wide behind and before that
    vec4 pulse;
    vec4 wave;
    float soft;
    float pulseFill;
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

    float ahead = distance(position, wave.xy) - wave.z;
    float off = min(ahead > 0.0 ? ahead / soft : -ahead / wave.w, 1.0);
    vec4 passing = pulse * (1.0 - off * off) * (1.0 - off * off) * mix(pulseFill * inside, 1.0, line);
    fragColor = passing + fragColor * (1.0 - passing.a);
}
