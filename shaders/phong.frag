#version 330 core
in vec3 frag_norm, frag_pos;
out vec4 out_col;

uniform vec3 light_dir;
uniform float directional_intensity, spot_intensity, shininess;
uniform float beam_slope, transition;

const vec3 object_color = vec3(0.52);

vec3 phong(vec3 normal, vec3 light_dir, vec3 view_dir) {
    float diff_cos = dot(normal, light_dir);
    if (diff_cos <= 0.0) return vec3(0.0);
    vec3 diffuse = object_color * diff_cos;
    vec3 reflect_dir = reflect(-light_dir, normal);
    float reflect_cos = max(dot(reflect_dir, view_dir), 0.0);
    float spec_factor = pow(reflect_cos, shininess);
    vec3 specular = vec3(0.35) * spec_factor;
    return diffuse + specular;
}

void main() {
    vec3 view_dir = normalize(-frag_pos);
    vec3 normal = normalize(frag_norm);
    if (dot(normal, view_dir) < 0.0) normal = -normal;

    vec3 result = directional_intensity * vec3(0.84, 0.92, 1.0) * phong(normal, light_dir, view_dir);

    float radius = -frag_pos.z * beam_slope;
    float r = length(frag_pos.xy) / radius;
    float intensity = transition > 0.0 ? 1.0 - smoothstep(1.0 - transition, 1.0, r)
                                  : 1.0 - step(1.0, r);
    float attenuation = 1.0 / (1.0 + 0.12 * dot(frag_pos, frag_pos));
    result += spot_intensity * intensity * attenuation * vec3(1.0, 0.84, 0.65) * phong(normal, view_dir, view_dir);
    out_col = vec4(pow(result, vec3(1.0 / 2.2)), 1.0);
}
