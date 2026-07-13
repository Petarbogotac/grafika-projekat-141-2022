//#shader vertex
#version 330 core

layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 frag_position;
out vec3 normal;
out vec2 tex_coord;

void main() {
    vec4 world_position = model * vec4(a_pos, 1.0);

    frag_position = world_position.xyz;
    normal = mat3(transpose(inverse(model))) * a_normal;
    tex_coord = a_tex_coord;

    gl_Position = projection * view * world_position;
}

//#shader fragment
#version 330 core

in vec3 frag_position;
in vec3 normal;
in vec2 tex_coord;

uniform vec3 object_color;
uniform float object_alpha;

uniform vec3 light_direction;
uniform vec3 light_color;
uniform float ambient_strength;

uniform vec3 point_light_position;
uniform vec3 point_light_color;
uniform float point_light_strength;

uniform bool use_texture;
uniform sampler2D object_texture;
uniform float texture_repeat;

out vec4 frag_color;

void main() {
    vec3 normalized_normal = normalize(normal);

    vec3 base_color = object_color;

    if (use_texture) {
        base_color = texture(object_texture, tex_coord * texture_repeat).rgb * object_color;
    }

    vec3 normalized_light_direction = normalize(-light_direction);
    float directional_diffuse_strength = max(dot(normalized_normal, normalized_light_direction), 0.0);

    vec3 ambient = ambient_strength * light_color;
    vec3 directional_diffuse = directional_diffuse_strength * light_color;

    vec3 point_direction = point_light_position - frag_position;
    float distance_to_light = length(point_direction);
    vec3 normalized_point_direction = normalize(point_direction);

    float point_diffuse_strength = max(dot(normalized_normal, normalized_point_direction), 0.0);

    float attenuation = 1.0 / (1.0 + 0.35 * distance_to_light + 0.14 * distance_to_light * distance_to_light);

    vec3 point_diffuse = point_diffuse_strength * point_light_color * attenuation * point_light_strength;

    vec3 result = (ambient + directional_diffuse + point_diffuse) * base_color;

    frag_color = vec4(result, object_alpha);
}