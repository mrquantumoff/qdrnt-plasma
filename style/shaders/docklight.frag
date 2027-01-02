// SPDX-License-Identifier: GPL-3.0-or-later
#version 440

// The light of the pointer on the outline of an icon and on the rest of it

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float grain;
    float rim;
    float fill;
    vec2 size;
    vec2 at;
    // the wave of a click: where it began, how far it is, and how wide behind and before that
    vec2 pulseAt;
    float pulse;
    float front;
    float band;
    float soft;
};
layout(binding = 1) uniform sampler2D source;

float falloff(float part)
{
    float rest = 1.0 - min(part * part, 1.0);
    return rest * rest;
}

void main()
{
    vec2 position = qt_TexCoord0 * size;
    float here = texture(source, qt_TexCoord0).a;

    // how much of the icon ends within the width of the line
    const int steps = 12;
    vec2 width = 1.6 * grain / size;
    float around = 0.0;
    for (int i = 0; i < steps; ++i) {
        float angle = 6.2831853 * float(i) / float(steps);
        vec2 to = qt_TexCoord0 + vec2(cos(angle), sin(angle)) * width;
        bool outside = any(lessThan(to, vec2(0.0))) || any(greaterThan(to, vec2(1.0)));
        around += outside ? 0.0 : texture(source, to).a;
    }
    float line = here * clamp(2.2 * (1.0 - around / float(steps)), 0.0, 1.0);

    float away = distance(position, at) / max(size.x, size.y);
    float above = 0.85 * rim * line * mix(0.3, 1.0, falloff(away / 1.1));
    float below = 0.2 * fill * here * mix(0.25, 1.0, falloff(away / 1.0));
    float light = above + below * (1.0 - above);

    float ahead = distance(position, pulseAt) - front;
    float passing = pulse * falloff(ahead > 0.0 ? ahead / soft : ahead / band) * max(0.34 * here, 0.9 * line);
    fragColor = vec4(passing + light * (1.0 - passing)) * qt_Opacity;
}
