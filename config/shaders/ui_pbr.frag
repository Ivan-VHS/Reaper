#version 450
#extension GL_EXT_nonuniform_qualifier : require

const float PI = 3.14159265358979323846;

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec4 worldTangent;
layout(location = 3) in vec2 uv;
layout(location = 4) in vec4 lightSpacePosition;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0, std140) uniform SceneBlock {
    mat4 viewProjection;
    mat4 model;
    mat4 normalMatrix;
    vec4 cameraPosition;
    mat4 lightViewProjection;
} scene;

layout(set = 0, binding = 1, std140) uniform LightBlock {
    vec4 directionAndIntensity;
    vec4 colorAndPadding;
    vec4 shadowSettings;
} light;

layout(set = 1, binding = 0) uniform samplerCube irradianceMap;
layout(set = 1, binding = 1) uniform samplerCube prefilteredEnvironment;
layout(set = 1, binding = 2) uniform sampler2D brdfLut;
layout(set = 1, binding = 3) uniform sampler2D materialTextures[];
layout(set = 1, binding = 4) uniform sampler2D shadowMap;
layout(set = 1, binding = 6) uniform sampler2D shadowMomentsMap;

layout(set = 1, binding = 5, std140) uniform MaterialBlock {
    vec4 albedoMetallic;
    vec4 emissiveRoughness;
    vec4 surfaceAoAndPadding;
    uvec4 textureIndicesAndFlags;
} material;

float distributionGgx(float nDotH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float nDotH2 = nDotH * nDotH;
    float denominator = nDotH2 * (a2 - 1.0) + 1.0;
    return a2 / max(PI * denominator * denominator, 0.000001);
}

float geometrySchlickGgx(float nDotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return nDotV / max(nDotV * (1.0 - k) + k, 0.000001);
}

float geometrySmith(float nDotV, float nDotL, float roughness) {
    return geometrySchlickGgx(nDotV, roughness) * geometrySchlickGgx(nDotL, roughness);
}

vec3 fresnelSchlick(float cosine, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosine, 0.0, 1.0), 5.0);
}

float pcfShadow(vec3 projected) {
    if (projected.z > 1.0 || any(lessThan(projected.xy, vec2(0.0))) ||
        any(greaterThan(projected.xy, vec2(1.0)))) return 1.0;
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float visible = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float closest = texture(shadowMap, projected.xy + vec2(x, y) * texel).r;
            visible += projected.z - light.shadowSettings.y <= closest ? 1.0 : 0.0;
        }
    }
    return visible / 9.0;
}

float vsmShadow(vec3 projected) {
    if (projected.z > 1.0 || any(lessThan(projected.xy, vec2(0.0))) ||
        any(greaterThan(projected.xy, vec2(1.0)))) return 1.0;
    vec2 moments = texture(shadowMomentsMap, projected.xy).rg;
    float receiverDepth = projected.z - light.shadowSettings.y;
    if (receiverDepth <= moments.x) return 1.0;
    float variance = max(moments.y - moments.x * moments.x, light.shadowSettings.z);
    float difference = receiverDepth - moments.x;
    float probability = variance / (variance + difference * difference);
    return clamp((probability - 0.2) / 0.8, 0.0, 1.0);
}

void main() {
    vec3 albedo = material.albedoMetallic.rgb;
    float metallic = clamp(material.albedoMetallic.a, 0.0, 1.0);
    float roughness = clamp(material.emissiveRoughness.a, 0.04, 1.0);
    float ao = clamp(material.surfaceAoAndPadding.x, 0.0, 1.0);
    vec3 emissive = material.emissiveRoughness.rgb;

    vec3 n = normalize(worldNormal);
    if ((material.textureIndicesAndFlags.z & 1u) != 0u) {
        vec3 t = normalize(worldTangent.xyz - n * dot(n, worldTangent.xyz));
        vec3 b = normalize(cross(n, t)) * worldTangent.w;
        vec3 tangentNormal = texture(
            materialTextures[nonuniformEXT(material.textureIndicesAndFlags.x)], uv).xyz * 2.0 - 1.0;
        n = normalize(mat3(t, b, n) * tangentNormal);
    }
    if ((material.textureIndicesAndFlags.z & 2u) != 0u) {
        ao *= texture(
            materialTextures[nonuniformEXT(material.textureIndicesAndFlags.y)], uv).r;
    }

    vec3 v = normalize(scene.cameraPosition.xyz - worldPosition);
    vec3 l = normalize(-light.directionAndIntensity.xyz);
    vec3 h = normalize(v + l);
    float nDotV = max(dot(n, v), 0.001);
    float nDotL = max(dot(n, l), 0.0);
    float nDotH = max(dot(n, h), 0.0);
    float hDotV = max(dot(h, v), 0.0);

    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 f = fresnelSchlick(hDotV, f0);
    float d = distributionGgx(nDotH, roughness);
    float g = geometrySmith(nDotV, nDotL, roughness);
    vec3 specular = (d * g * f) / max(4.0 * nDotV * max(nDotL, 0.001), 0.001);
    vec3 kd = (vec3(1.0) - f) * (1.0 - metallic);
    vec3 radiance = light.colorAndPadding.rgb * light.directionAndIntensity.w;
    vec3 direct = (kd * albedo / PI + specular) * radiance * nDotL;

    vec3 reflection = reflect(-v, n);
    vec3 diffuseIbl = texture(irradianceMap, n).rgb * albedo;
    vec3 prefiltered = textureLod(prefilteredEnvironment, reflection, roughness * 8.0).rgb;
    vec2 brdf = texture(brdfLut, vec2(nDotV, roughness)).rg;
    vec3 specularIbl = prefiltered * (f * brdf.x + brdf.y);
    vec3 ambient = (kd * diffuseIbl + specularIbl) * ao;

    vec3 projectedShadow = lightSpacePosition.xyz / max(lightSpacePosition.w, 0.0001);
    projectedShadow = projectedShadow * 0.5 + 0.5;
    float shadow = 1.0;
    if (light.shadowSettings.x > 1.5) shadow = vsmShadow(projectedShadow);
    else if (light.shadowSettings.x > 0.5) shadow = pcfShadow(projectedShadow);

    /* Keep the UI pass linear/HDR; composite and tone-map after the UI layer. */
    vec3 linearColor = ambient + direct * shadow + emissive;
    outColor = vec4(linearColor, 1.0);
}
