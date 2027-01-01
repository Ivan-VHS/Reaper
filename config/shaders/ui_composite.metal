#include <metal_stdlib>
using namespace metal;

struct CompositeParameters {
    uint blend_mode;
    float opacity;
    uint use_mask;
};

kernel void reaper_ui_composite(
    texture2d<float, access::read> source_image [[texture(0)]],
    texture2d<float, access::read> destination_image [[texture(1)]],
    texture2d<float, access::read> mask_image [[texture(2)]],
    texture2d<float, access::write> output_image [[texture(3)]],
    constant CompositeParameters &parameters [[buffer(0)]],
    uint2 position [[thread_position_in_grid]]) {
    if (position.x >= output_image.get_width() || position.y >= output_image.get_height()) return;
    float4 source = source_image.read(position);
    float4 destination = destination_image.read(position);
    float mask = parameters.use_mask != 0 ? mask_image.read(position).a : 1.0;
    float alpha = clamp(source.a * parameters.opacity * mask, 0.0, 1.0);
    float destination_alpha = clamp(destination.a, 0.0, 1.0);
    float out_alpha = alpha + destination_alpha * (1.0 - alpha);
    float3 mixed = source.rgb;
    if (parameters.blend_mode == 1) mixed = source.rgb * destination.rgb;
    else if (parameters.blend_mode == 2) mixed = source.rgb + destination.rgb - source.rgb * destination.rgb;
    else if (parameters.blend_mode == 6) mixed = abs(source.rgb - destination.rgb);
    float3 premultiplied = alpha * (1.0 - destination_alpha) * source.rgb
        + destination_alpha * (1.0 - alpha) * destination.rgb
        + alpha * destination_alpha * mixed;
    output_image.write(float4(out_alpha > 0.0 ? premultiplied / out_alpha : float3(0.0), out_alpha), position);
}
