#version 450

layout(set = 0, binding = 0) uniform sampler2D source_image;
layout(set = 0, binding = 1) uniform sampler2D destination_image;
layout(set = 0, binding = 2) uniform sampler2D mask_image;

layout(push_constant) uniform CompositeParameters {
    int mode;
    float opacity;
    int use_mask;
} parameters;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 output_color;

float blend_channel(float source, float destination, int mode) {
    if (mode == 1) return source * destination;
    if (mode == 2) return source + destination - source * destination;
    if (mode == 3) return destination <= 0.5
        ? 2.0 * source * destination
        : 1.0 - 2.0 * (1.0 - source) * (1.0 - destination);
    if (mode == 4) return min(source, destination);
    if (mode == 5) return max(source, destination);
    if (mode == 6) return abs(source - destination);
    return source;
}

void main() {
    vec4 source = texture(source_image, uv);
    vec4 destination = texture(destination_image, uv);
    float mask = parameters.use_mask != 0 ? texture(mask_image, uv).a : 1.0;
    float source_alpha = clamp(source.a * parameters.opacity * mask, 0.0, 1.0);
    float destination_alpha = clamp(destination.a, 0.0, 1.0);
    float out_alpha = source_alpha + destination_alpha * (1.0 - source_alpha);
    vec3 source_rgb = source.rgb;
    vec3 destination_rgb = destination.rgb;
    vec3 blended = vec3(
        blend_channel(source_rgb.r, destination_rgb.r, parameters.mode),
        blend_channel(source_rgb.g, destination_rgb.g, parameters.mode),
        blend_channel(source_rgb.b, destination_rgb.b, parameters.mode)
    );
    vec3 premultiplied = source_alpha * (1.0 - destination_alpha) * source_rgb
        + destination_alpha * (1.0 - source_alpha) * destination_rgb
        + source_alpha * destination_alpha * blended;
    output_color = vec4(out_alpha > 0.0 ? premultiplied / out_alpha : vec3(0.0), out_alpha);
}
