#version 330 core
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 norm;
uniform mat4 model_view, projection;
uniform float morph;
uniform bool core;
out vec3 frag_norm, frag_pos;

void main() {
    float radius = 0.78 * morph;
    vec3 morphed_pos = pos * radius;
    vec3 normal = norm;
    if (!core && morph > 0.0) {
        float r = max(length(pos), 1e-6);
        vec3 radial = pos / r;
        const float epsilon = 0.12;
        float inv = inversesqrt(r*r + epsilon*epsilon);
        float tangent_scale = 1.0 - morph + radius * inv;
        float radial_scale = 1.0 - morph + radius * epsilon*epsilon * inv*inv*inv;
        morphed_pos = pos * tangent_scale;

        vec3 parallel = radial * dot(norm, radial);
        normal = normalize(tangent_scale * parallel + radial_scale * (norm - parallel));
        vec3 sphere_normal = dot(normal, radial) < 0.0 ? -radial : radial;
        float seam = 1.0 - smoothstep(0.0, 0.08 * morph, length(morphed_pos) - radius);
        normal = normalize(mix(normal, sphere_normal, seam));
    } else if (!core) {
        morphed_pos = pos;
    }
    frag_norm = mat3(model_view) * normal;
    frag_pos = (model_view * vec4(morphed_pos, 1.0)).xyz;
    gl_Position = projection * vec4(frag_pos, 1.0);
}
