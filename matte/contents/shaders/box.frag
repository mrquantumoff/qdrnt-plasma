/*
 * A window as if it had been painted without transparency: where glass lets something
 * through, the pixel keeps its own colour and becomes opaque.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#version 140

#include "colormanagement.glsl"
#include "saturation.glsl"

uniform sampler2D sampler;
in vec2 texcoord0;
uniform vec4 modulation;
uniform int textureWidth;
uniform int textureHeight;

// the frame of a decorated window inside the texture, in pixels, and its corners; no radius: no decoration
uniform float left;
uniform float top;
uniform float right;
uniform float bottom;
uniform float radius;

out vec4 fragColor;

// 1 in a decorated window, 0 in its shadow and outside of its round corners
float inside()
{
    if (radius <= 0.0) {
        return 0.0;
    }
    // the picture is stored from the bottom up
    vec2 point = vec2(texcoord0.x, 1.0 - texcoord0.y) * vec2(float(textureWidth), float(textureHeight));
    vec2 corner = abs(point - vec2(left + right, top + bottom) / 2.0) - vec2(right - left, bottom - top) / 2.0 + radius;
    float distance = length(max(corner, 0.0)) + min(max(corner.x, corner.y), 0.0) - radius;
    return clamp(-distance, 0.0, 1.0);
}

void main(void)
{
    vec4 result = texture(sampler, texcoord0);
    // Shadows stay below 0.45, glass is at 0.75. A decorated window has no shadow inside, so there
    // even a faint terminal becomes solid. A hole, such as a screen recorder's, stays one.
    float solid = max(clamp((result.a - 0.45) / 0.2, 0.0, 1.0), inside() * clamp((result.a - 0.02) / 0.1, 0.0, 1.0));
    result = mix(result, vec4(result.rgb / max(result.a, 0.01), 1.0), solid);

    // the rest is what KWin does with every window
    result = encodingToNits(result, sourceNamedTransferFunction, sourceTransferFunctionParams.x, sourceTransferFunctionParams.y);
    result.rgb = (colorimetryTransform * vec4(result.rgb, 1.0)).rgb;
    result = adjustSaturation(result);
    result *= modulation;
    result.rgb = doTonemapping(result.rgb);
    fragColor = nitsToDestinationEncoding(result);
}
