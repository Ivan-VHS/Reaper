#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec4 inTangent;
layout(location = 3) in vec2 inUv;

layout(set = 0, binding = 0, std140) uniform SceneBlock {
    mat4 viewProjection;
    mat4 model;
    mat4 normalMatrix;
    vec4 cameraPosition;
    mat4 lightViewProjection;
} scene;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec4 worldTangent;
layout(location = 3) out vec2 uv;
layout(location = 4) out vec4 lightSpacePosition;

void main() {
    vec4 world = scene.model * vec4(inPosition, 1.0);
    mat3 normalTransform = mat3(scene.normalMatrix);
    vec3 normal = normalize(normalTransform * inNormal);
    vec3 tangent = normalize(normalTransform * inTangent.xyz);

    worldPosition = world.xyz;
    worldNormal = normal;
    worldTangent = vec4(tangent, inTangent.w);
    uv = inUv;
    lightSpacePosition = scene.lightViewProjection * world;
    gl_Position = scene.viewProjection * world;
}
