#version 450

layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 textColor;
layout(location = 0) out vec4 outColor;
layout(set = 0, binding = 0) uniform sampler2D msdfAtlas;
layout(push_constant) uniform TextPush {
    vec2 atlasSize;
    float pxRange;
} textPush;

float median3(float a, float b, float c) {
    return max(min(a, b), min(max(a, b), c));
}

void main() {
    vec3 sampleValue = texture(msdfAtlas, uv).rgb;
    float signedDistance = median3(sampleValue.r, sampleValue.g, sampleValue.b) - 0.5;
    vec2 unitRange = vec2(textPush.pxRange) / textPush.atlasSize;
    vec2 screenTexSize = 1.0 / fwidth(uv);
    float screenPixelRange = max(0.5 * dot(unitRange, screenTexSize), 1.0);
    float opacity = clamp(signedDistance * screenPixelRange + 0.5, 0.0, 1.0);
    outColor = vec4(textColor.rgb, textColor.a * opacity);
}
