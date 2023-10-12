#version 450

layout(set = 0, binding = 0) uniform CameraVectors {
    vec4 forwards;
    vec4 right;
    vec4 up;
} cameraData;

layout(location = 0) out vec3 forwards;

const vec2 screen_corners[6] = vec2[](
	vec2(-1.0, -1.0), // top left
	vec2(-1.0,  1.0),
	vec2( 1.0,  1.0),
	vec2( 1.0,  1.0),
	vec2( 1.0, -1.0),
	vec2(-1.0, -1.0)
);


void main() {
    vec2 pos = screen_corners[gl_VertexIndex];
    gl_Position = vec4(pos, 0.0, 1.0);
    // z = 1: straight up, but in Vulkan -1 is up (i.e. - pos.y * camData.up)
    forwards = normalize(cameraData.forwards + pos.x * cameraData.right - pos.y
             * cameraData.up).xyz;
}

