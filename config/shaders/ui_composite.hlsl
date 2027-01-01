Texture2D<float4> SourceImage : register(t0);
Texture2D<float4> DestinationImage : register(t1);
Texture2D<float> MaskImage : register(t2);
SamplerState LinearSampler : register(s0);

cbuffer CompositeParameters : register(b0) {
    uint BlendMode;
    float Opacity;
    uint UseMask;
    float Padding;
};

struct PixelInput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

float BlendChannel(float source, float destination) {
    if (BlendMode == 1) return source * destination;
    if (BlendMode == 2) return source + destination - source * destination;
    if (BlendMode == 3) return destination <= 0.5
        ? 2.0 * source * destination
        : 1.0 - 2.0 * (1.0 - source) * (1.0 - destination);
    if (BlendMode == 4) return min(source, destination);
    if (BlendMode == 5) return max(source, destination);
    if (BlendMode == 6) return abs(source - destination);
    return source;
}

float4 main(PixelInput input) : SV_TARGET {
    float4 source = SourceImage.Sample(LinearSampler, input.uv);
    float4 destination = DestinationImage.Sample(LinearSampler, input.uv);
    float mask = UseMask != 0 ? MaskImage.Sample(LinearSampler, input.uv) : 1.0;
    float alpha = saturate(source.a * Opacity * mask);
    float destinationAlpha = saturate(destination.a);
    float outAlpha = alpha + destinationAlpha * (1.0 - alpha);
    float3 blended = float3(
        BlendChannel(source.r, destination.r),
        BlendChannel(source.g, destination.g),
        BlendChannel(source.b, destination.b));
    float3 premultiplied = alpha * (1.0 - destinationAlpha) * source.rgb
        + destinationAlpha * (1.0 - alpha) * destination.rgb
        + alpha * destinationAlpha * blended;
    return float4(outAlpha > 0.0 ? premultiplied / outAlpha : 0.0, outAlpha);
}
