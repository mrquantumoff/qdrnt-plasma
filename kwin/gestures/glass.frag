// SPDX-License-Identifier: GPL-3.0-or-later
#version 440

// The blurred wallpaper where the window covers it, coloured as the blur effect does

layout(location = 0) in vec2 position;
layout(location = 1) in vec2 onScreen;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    float saturation;
    float contrast;
    float brightness;
    vec2 size;
    // the wallpaper on the screen: x, y, width, height, as parts of the screen
    vec4 card;
};
layout(binding = 1) uniform sampler2D source;

void main()
{
    vec3 color = texture(source, clamp((onScreen - card.xy) / card.zw, 0.0, 1.0)).rgb * brightness;
    color = mix(vec3(dot(color, vec3(0.2126, 0.7152, 0.0722))), color, saturation);
    color = clamp((color - 0.5) * contrast + 0.5, 0.0, 1.0);

    vec2 q = abs(position - 0.5 * size) - 0.5 * size + radius;
    float distance = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
    float alpha = clamp(0.5 - distance / fwidth(distance), 0.0, 1.0);
    fragColor = vec4(color, 1.0) * alpha * qt_Opacity;
}
