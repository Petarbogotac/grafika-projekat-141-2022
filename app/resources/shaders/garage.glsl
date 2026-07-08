//#shader vertex
#version 330 core

layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 frag_position;
out vec3 normal;

void main() {
    vec4 world_position = model * vec4(a_pos, 1.0);

    frag_position = world_position.xyz;
    normal = mat3(transpose(inverse(model))) * a_normal;

    gl_Position = projection * view * world_position;
}

//#shader fragment
#version 330 core

in vec3 frag_position;
in vec3 normal;

uniform vec3 object_color;
uniform float object_alpha;

uniform vec3 light_direction;
uniform vec3 light_color;
uniform float ambient_strength;

uniform bool use_texture;
uniform sampler2D object_texture;
uniform float texture_repeat;

out vec4 frag_color;

void main() {
    vec3 normalized_normal = normalize(normal);
    vec3 normalized_light_direction = normalize(-light_direction);

    float diffuse_strength = max(dot(normalized_normal, normalized_light_direction), 0.0);

    vec3 ambient = ambient_strength * light_color;
    vec3 diffuse = diffuse_strength * light_color;

    vec3 base_color = object_color;

    if (use_texture) {
        vec2 uv;

        if (abs(normalized_normal.y) > 0.5) {
            uv = frag_position.xz * texture_repeat;
        } else if (abs(normalized_normal.x) > 0.5) {
            uv = frag_position.zy * texture_repeat;
        } else {
            uv = frag_position.xy * texture_repeat;
        }

        base_color = texture(object_texture, uv).rgb * object_color;
    }

    vec3 result = (ambient + diffuse) * base_color;

    frag_color = vec4(result, object_alpha);
}