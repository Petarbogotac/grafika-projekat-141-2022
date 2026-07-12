#include <glad/glad.h>
#include <engine/core/Engine.hpp>

#include <array>
#include <memory>
#include <chrono>
#include <string_view>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class GarageController final : public engine::core::Controller {
public:
    std::string_view name() const override {
        return "GarageController";
    }

protected:
    void initialize() override {
        engine::graphics::OpenGL::enable_depth_testing();

        CHECKED_GL_CALL(glEnable, GL_BLEND);
        CHECKED_GL_CALL(glBlendFunc, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        const auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();

        m_shader = resources->shader("garage");
        m_floor_texture = resources->texture("floor");
        m_wall_texture = resources->texture("wall");
        m_garage_door_texture = resources->texture("garage_door");

        setup_cube();
    }

    void poll_events() override {
        const auto platform = engine::core::Controller::get<engine::platform::PlatformController>();

        if (platform->key(engine::platform::KeyId::KEY_E).state() == engine::platform::Key::State::JustPressed
            && m_lamp_event_stage == 0) {
            m_lamp_pending_on = !m_lamp_on;

            // Ako je lampa upaljena, ugasi je odmah bez treperenja
            if (!m_lamp_pending_on) {
                m_lamp_on = false;
                m_lamp_event_stage = 2;
                m_lamp_event_start_time = std::chrono::steady_clock::now();
            }
            // Ako je lampa ugašena, pokreni treperenje pre paljenja
            else {
                m_lamp_event_stage = 1;
                m_lamp_event_start_time = std::chrono::steady_clock::now();
            }
        }

        if (platform->key(engine::platform::KeyId::KEY_R).state() == engine::platform::Key::State::JustPressed
            && m_car_event_stage == 0) {
            m_car_event_stage = 1;
            m_car_event_start_time = std::chrono::steady_clock::now();
        }
    }

    void update() override {
        if (m_lamp_event_stage != 0) {
            const float elapsed = lamp_event_elapsed_seconds();

            // treperenje pre paljenja
            if (m_lamp_event_stage == 1 && elapsed >= m_lamp_flicker_duration_seconds) {
                m_lamp_on = true;
                m_lamp_event_stage = 2;
                m_lamp_event_start_time = std::chrono::steady_clock::now();
            }

            // kratka stabilizacija nakon promene stanja
            else if (m_lamp_event_stage == 2 && elapsed >= m_lamp_stabilization_duration_seconds) {
                m_lamp_event_stage = 0;
            }
        }

        if (m_car_event_stage != 0) {
            const float elapsed = car_event_elapsed_seconds();

            // cekanje 2 sekunde nakon pritiska na R
            if (m_car_event_stage == 1 && elapsed >= m_car_wait_seconds) {
                m_car_event_stage = 2;
                m_car_event_start_time = std::chrono::steady_clock::now();
            }

            // auto se rotira za 360 stepeni
            else if (m_car_event_stage == 2 && elapsed >= m_car_rotation_duration_seconds) {
                m_car_event_stage = 0;
            }
        }
    }

    void draw() override {
        CHECKED_GL_CALL(glClearColor, 0.05F, 0.05F, 0.05F, 1.0F);
        engine::graphics::OpenGL::clear_buffers();

        const auto platform = engine::core::Controller::get<engine::platform::PlatformController>();

        const float width = static_cast<float>(platform->window()->width());
        const float height = static_cast<float>(platform->window()->height());

        const glm::mat4 view =
                glm::lookAt(glm::vec3(0.0F, 2.2F, 8.0F), glm::vec3(0.0F, 1.5F, 0.0F), glm::vec3(0.0F, 1.0F, 0.0F));

        const glm::mat4 projection = glm::perspective(glm::radians(45.0F), width / height, 0.1F, 100.0F);

        m_shader->use();

        m_shader->set_mat4("view", view);
        m_shader->set_mat4("projection", projection);

        m_shader->set_vec3("light_direction", glm::vec3(0.35F, 1.0F, 0.25F));
        m_shader->set_vec3("light_color", glm::vec3(0.55F, 0.55F, 0.60F));
        m_shader->set_float("ambient_strength", 0.5F);

        m_shader->set_vec3("point_light_position", glm::vec3(0.0F, 4.00F, -0.6F));
        m_shader->set_vec3("point_light_color", glm::vec3(1.0F, 0.82F, 0.45F));
        m_shader->set_float("point_light_strength", current_lamp_strength());

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);

        draw_textured_cube(
            glm::vec3(0.0F, 2.5F, -5.0F),
            glm::vec3(8.0F, 5.0F, 0.15F),
            glm::vec3(0.85F, 0.85F, 0.85F),
            m_wall_texture,
            0.30F
        );

        draw_textured_cube(
            glm::vec3(0.0F, -0.05F, 0.0F),
            glm::vec3(8.0F, 0.1F, 10.0F),
            glm::vec3(1.0F, 1.0F, 1.0F),
            m_floor_texture,
            0.35F
        );

        draw_textured_cube(
            glm::vec3(-4.0F, 2.5F, 0.0F),
            glm::vec3(0.15F, 5.0F, 10.0F),
            glm::vec3(0.85F, 0.85F, 0.85F),
            m_wall_texture,
            0.30F
        );

        draw_textured_cube(
            glm::vec3(4.0F, 2.5F, 0.0F),
            glm::vec3(0.15F, 5.0F, 10.0F),
            glm::vec3(0.85F, 0.85F, 0.85F),
            m_wall_texture,
            0.30F
        );

        draw_textured_cube(
            glm::vec3(0.0F, 5.0F, 0.0F),
            glm::vec3(8.0F, 0.15F, 10.0F),
            glm::vec3(0.80F, 0.80F, 0.80F),
            m_wall_texture,
            0.30F
        );

        draw_garage_door();

        draw_shelf();

        draw_lamp();

        draw_car();

        CHECKED_GL_CALL(glBindVertexArray, 0);
    }

    void end_draw() override {
        engine::core::Controller::get<engine::platform::PlatformController>()->swap_buffers();
    }

    void terminate() override {
        if (m_cube_vbo != 0) {
            CHECKED_GL_CALL(glDeleteBuffers, 1, &m_cube_vbo);
        }

        if (m_cube_vao != 0) {
            CHECKED_GL_CALL(glDeleteVertexArrays, 1, &m_cube_vao);
        }
    }

private:
    void setup_cube() {
        const std::array<float, 216> vertices = {
            -0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F,
            0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F,
            -0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F, -0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F,

            -0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F,
            -0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F, -0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F,

            -0.5F, 0.5F, 0.5F, -1.0F, 0.0F, 0.0F, -0.5F, 0.5F, -0.5F, -1.0F, 0.0F, 0.0F,
            -0.5F, -0.5F, -0.5F, -1.0F, 0.0F, 0.0F, -0.5F, -0.5F, -0.5F, -1.0F, 0.0F, 0.0F,
            -0.5F, -0.5F, 0.5F, -1.0F, 0.0F, 0.0F, -0.5F, 0.5F, 0.5F, -1.0F, 0.0F, 0.0F,

            0.5F, 0.5F, 0.5F, 1.0F, 0.0F, 0.0F, 0.5F, 0.5F, -0.5F, 1.0F, 0.0F, 0.0F,
            0.5F, -0.5F, -0.5F, 1.0F, 0.0F, 0.0F, 0.5F, -0.5F, -0.5F, 1.0F, 0.0F, 0.0F,
            0.5F, -0.5F, 0.5F, 1.0F, 0.0F, 0.0F, 0.5F, 0.5F, 0.5F, 1.0F, 0.0F, 0.0F,

            -0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F, 0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F,
            0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F, 0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F,
            -0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F, -0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F,

            -0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F, 0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F, 0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F,
            -0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F, -0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F,
        };

        CHECKED_GL_CALL(glGenVertexArrays, 1, &m_cube_vao);
        CHECKED_GL_CALL(glGenBuffers, 1, &m_cube_vbo);

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);

        CHECKED_GL_CALL(glBindBuffer, GL_ARRAY_BUFFER, m_cube_vbo);
        CHECKED_GL_CALL(glBufferData, GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(),
                        GL_STATIC_DRAW);

        CHECKED_GL_CALL(glVertexAttribPointer, 0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
        CHECKED_GL_CALL(glEnableVertexAttribArray, 0);

        CHECKED_GL_CALL(
            glVertexAttribPointer,
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(float),
            reinterpret_cast<void *>(3 * sizeof(float))
        );
        CHECKED_GL_CALL(glEnableVertexAttribArray, 1);

        CHECKED_GL_CALL(glBindBuffer, GL_ARRAY_BUFFER, 0);
        CHECKED_GL_CALL(glBindVertexArray, 0);
    }

    void draw_garage_door() const {
        // Velika garažna vrata skoro preko celog zadnjeg zida
        draw_textured_cube(
            glm::vec3(0.0F, 2.25F, -4.82F),
            glm::vec3(6.8F, 4.25F, 0.08F),
            glm::vec3(1.0F, 1.0F, 1.0F),
            m_garage_door_texture,
            0.30F
        );

        const glm::vec3 frame_color(0.08F, 0.08F, 0.08F);

        // Levi okvir
        draw_cube(
            glm::vec3(-3.45F, 2.25F, -4.73F),
            glm::vec3(0.12F, 4.35F, 0.08F),
            frame_color
        );

        // Desni okvir
        draw_cube(
            glm::vec3(3.45F, 2.25F, -4.73F),
            glm::vec3(0.12F, 4.35F, 0.08F),
            frame_color
        );

        // Gornji okvir
        draw_cube(
            glm::vec3(0.0F, 4.42F, -4.73F),
            glm::vec3(7.0F, 0.12F, 0.08F),
            frame_color
        );
    }

    void draw_shelf() const {
        const glm::vec3 wood_color(0.45F, 0.28F, 0.12F);
        const glm::vec3 metal_color(0.10F, 0.10F, 0.11F);

        // Donja polica
        draw_cube(
            glm::vec3(-3.55F, 0.45F, -1.40F),
            glm::vec3(0.70F, 0.08F, 2.40F),
            wood_color
        );

        // Srednja polica
        draw_cube(
            glm::vec3(-3.55F, 1.10F, -1.40F),
            glm::vec3(0.70F, 0.08F, 2.40F),
            wood_color
        );

        // Gornja polica
        draw_cube(
            glm::vec3(-3.55F, 1.75F, -1.40F),
            glm::vec3(0.70F, 0.08F, 2.40F),
            wood_color
        );

        // Prednji levi nogar
        draw_cube(
            glm::vec3(-3.20F, 0.90F, -2.55F),
            glm::vec3(0.08F, 1.80F, 0.08F),
            metal_color
        );

        // Prednji desni nogar
        draw_cube(
            glm::vec3(-3.20F, 0.90F, -0.25F),
            glm::vec3(0.08F, 1.80F, 0.08F),
            metal_color
        );

        // Zadnji levi nogar - bliže levom zidu
        draw_cube(
            glm::vec3(-3.88F, 0.90F, -2.55F),
            glm::vec3(0.08F, 1.80F, 0.08F),
            metal_color
        );

        // Zadnji desni nogar - bliže levom zidu
        draw_cube(
            glm::vec3(-3.88F, 0.90F, -0.25F),
            glm::vec3(0.08F, 1.80F, 0.08F),
            metal_color
        );
    }

    float car_event_elapsed_seconds() const {
        return std::chrono::duration<float>(std::chrono::steady_clock::now() - m_car_event_start_time).count();
    }

    float lamp_event_elapsed_seconds() const {
        return std::chrono::duration<float>(std::chrono::steady_clock::now() - m_lamp_event_start_time).count();
    }

    float current_lamp_strength() const {
        if (m_lamp_event_stage == 1) {
            const float elapsed = lamp_event_elapsed_seconds();
            const int flicker_step = static_cast<int>(elapsed * 14.0F);

            if (flicker_step % 2 == 0) {
                return m_lamp_on_strength;
            }

            return 0.05F;
        }

        if (m_lamp_on) {
            return m_lamp_on_strength;
        }

        return 0.0F;
    }

    void draw_lamp() const {
        const float lamp_strength = current_lamp_strength();

        const glm::vec3 bulb_color =
                lamp_strength > 0.1F ? glm::vec3(1.0F, 0.86F, 0.35F) : glm::vec3(0.35F, 0.35F, 0.32F);

        const float halo_alpha = lamp_strength > 0.1F ? 0.45F : 0.0F;

        // Kabl
        draw_cube(
            glm::vec3(0.0F, 4.65F, -0.6F),
            glm::vec3(0.05F, 0.65F, 0.05F),
            glm::vec3(0.02F, 0.02F, 0.02F)
        );

        // Kućište lampe
        draw_cube(
            glm::vec3(0.0F, 4.30F, -0.6F),
            glm::vec3(0.75F, 0.18F, 0.75F),
            glm::vec3(0.18F, 0.18F, 0.18F)
        );

        // Sijalica
        draw_cube(
            glm::vec3(0.0F, 4.12F, -0.6F),
            glm::vec3(0.35F, 0.25F, 0.35F),
            bulb_color
        );
    }

    void draw_car_part(const glm::vec3 &car_position, const glm::vec3 &local_position, const glm::vec3 &scale,
                       const glm::vec3 &color, float alpha, float car_rotation
    ) const {
        glm::mat4 rotation(1.0F);
        rotation = glm::rotate(rotation, car_rotation, glm::vec3(0.0F, 1.0F, 0.0F));

        const glm::vec3 rotated_position = glm::vec3(rotation * glm::vec4(local_position, 1.0F));

        draw_cube(car_position + rotated_position, scale, color, alpha, car_rotation);
    }

    float current_car_rotation() const {
        const float base_rotation = glm::radians(90.0F);

        if (m_car_event_stage != 2) {
            return base_rotation;
        }

        const float elapsed = car_event_elapsed_seconds();
        const float progress = glm::clamp(elapsed / m_car_rotation_duration_seconds, 0.0F, 1.0F);

        return base_rotation + glm::radians(360.0F) * progress;
    }

    void draw_car() const {
        const glm::vec3 car_position(0.0F, 0.0F, -1.0F);
        const float car_rotation = current_car_rotation();

        // Donje deo
        draw_car_part(
            car_position,
            glm::vec3(0.0F, 0.75F, 0.0F),
            glm::vec3(2.55F, 0.95F, 3.45F),
            glm::vec3(0.10F, 0.22F, 0.42F),
            1.0F,
            car_rotation
        );

        // Hauba
        draw_car_part(
            car_position,
            glm::vec3(0.0F, 1.12F, 1.15F),
            glm::vec3(2.15F, 0.28F, 1.15F),
            glm::vec3(0.07F, 0.16F, 0.32F),
            1.0F,
            car_rotation
        );

        // Gornji deo
        draw_car_part(
            car_position,
            glm::vec3(0.0F, 1.45F, -0.35F),
            glm::vec3(1.65F, 1.05F, 1.55F),
            glm::vec3(0.08F, 0.18F, 0.35F),
            1.0F,
            car_rotation
        );

        // Prednja šoferka
        draw_car_part(
            car_position,
            glm::vec3(0.0F, 1.55F, 0.45F),
            glm::vec3(1.25F, 0.50F, 0.08F),
            glm::vec3(0.35F, 0.65F, 0.90F),
            0.25F,
            car_rotation
        );

        // Zadnje staklo
        draw_car_part(
            car_position,
            glm::vec3(0.0F, 1.55F, -1.20F),
            glm::vec3(1.25F, 0.50F, 0.08F),
            glm::vec3(0.35F, 0.65F, 0.90F),
            0.25F,
            car_rotation
        );

        // Levi bočni prozor
        draw_car_part(
            car_position,
            glm::vec3(-0.86F, 1.50F, -0.35F),
            glm::vec3(0.08F, 0.52F, 0.95F),
            glm::vec3(0.30F, 0.60F, 0.85F),
            0.25F,
            car_rotation
        );

        // Desni bočni prozor
        draw_car_part(
            car_position,
            glm::vec3(0.86F, 1.50F, -0.35F),
            glm::vec3(0.08F, 0.52F, 0.95F),
            glm::vec3(0.30F, 0.60F, 0.85F),
            0.25F,
            car_rotation
        );

        // Prednji levi točak
        draw_car_part(
            car_position,
            glm::vec3(-1.22F, 0.38F, 0.95F),
            glm::vec3(0.38F, 0.68F, 0.68F),
            glm::vec3(0.015F, 0.015F, 0.015F),
            1.0F,
            car_rotation
        );

        // Prednji desni točak
        draw_car_part(
            car_position,
            glm::vec3(1.22F, 0.38F, 0.95F),
            glm::vec3(0.38F, 0.68F, 0.68F),
            glm::vec3(0.015F, 0.015F, 0.015F),
            1.0F,
            car_rotation
        );

        // Zadnji levi točak
        draw_car_part(
            car_position,
            glm::vec3(-1.22F, 0.38F, -1.45F),
            glm::vec3(0.38F, 0.68F, 0.68F),
            glm::vec3(0.015F, 0.015F, 0.015F),
            1.0F,
            car_rotation
        );

        // Zadnji desni točak
        draw_car_part(
            car_position,
            glm::vec3(1.22F, 0.38F, -1.45F),
            glm::vec3(0.38F, 0.68F, 0.68F),
            glm::vec3(0.015F, 0.015F, 0.015F),
            1.0F,
            car_rotation
        );

        // Felne levi prednji
        draw_car_part(
            car_position,
            glm::vec3(-1.43F, 0.38F, 0.95F),
            glm::vec3(0.06F, 0.34F, 0.34F),
            glm::vec3(0.65F, 0.65F, 0.62F),
            1.0F,
            car_rotation
        );

        // Felne desni prednji
        draw_car_part(
            car_position,
            glm::vec3(1.43F, 0.38F, 0.95F),
            glm::vec3(0.06F, 0.34F, 0.34F),
            glm::vec3(0.65F, 0.65F, 0.62F),
            1.0F,
            car_rotation
        );

        // Felne levi zadnji
        draw_car_part(
            car_position,
            glm::vec3(-1.43F, 0.38F, -1.45F),
            glm::vec3(0.06F, 0.34F, 0.34F),
            glm::vec3(0.65F, 0.65F, 0.62F),
            1.0F,
            car_rotation
        );

        // Felne desni zadnji
        draw_car_part(
            car_position,
            glm::vec3(1.43F, 0.38F, -1.45F),
            glm::vec3(0.06F, 0.34F, 0.34F),
            glm::vec3(0.65F, 0.65F, 0.62F),
            1.0F,
            car_rotation
        );

        // Prednji farovi
        draw_car_part(
            car_position,
            glm::vec3(-0.55F, 0.90F, 1.76F),
            glm::vec3(0.35F, 0.18F, 0.08F),
            glm::vec3(1.0F, 0.90F, 0.35F),
            1.0F,
            car_rotation
        );

        draw_car_part(
            car_position,
            glm::vec3(0.55F, 0.90F, 1.76F),
            glm::vec3(0.35F, 0.18F, 0.08F),
            glm::vec3(1.0F, 0.90F, 0.35F),
            1.0F,
            car_rotation
        );

        // Zadnja svetla
        draw_car_part(
            car_position,
            glm::vec3(-0.65F, 0.90F, -1.72F),
            glm::vec3(0.28F, 0.18F, 0.08F),
            glm::vec3(0.95F, 0.03F, 0.03F),
            1.0F,
            car_rotation
        );

        draw_car_part(
            car_position,
            glm::vec3(0.65F, 0.90F, -1.72F),
            glm::vec3(0.28F, 0.18F, 0.08F),
            glm::vec3(0.95F, 0.03F, 0.03F),
            1.0F,
            car_rotation
        );
    }

    void draw_cube(const glm::vec3 &position, const glm::vec3 &scale, const glm::vec3 &color, float alpha = 1.0F,
                   float rotation_y = 0.0F) const {
        glm::mat4 model(1.0F);
        model = glm::translate(model, position);
        model = glm::rotate(model, rotation_y, glm::vec3(0.0F, 1.0F, 0.0F));
        model = glm::scale(model, scale);

        m_shader->set_mat4("model", model);
        m_shader->set_vec3("object_color", color);
        m_shader->set_float("object_alpha", alpha);
        m_shader->set_bool("use_texture", false);

        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
    }

    void draw_textured_cube(const glm::vec3 &position, const glm::vec3 &scale, const glm::vec3 &color,
                            engine::resources::Texture *texture, float texture_repeat, float alpha = 1.0F,
                            float rotation_y = 0.0F
    ) const {
        glm::mat4 model(1.0F);
        model = glm::translate(model, position);
        model = glm::rotate(model, rotation_y, glm::vec3(0.0F, 1.0F, 0.0F));
        model = glm::scale(model, scale);

        texture->bind(GL_TEXTURE0);

        m_shader->set_mat4("model", model);
        m_shader->set_vec3("object_color", color);
        m_shader->set_float("object_alpha", alpha);
        m_shader->set_bool("use_texture", true);
        m_shader->set_int("object_texture", 0);
        m_shader->set_float("texture_repeat", texture_repeat);

        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
    }

    unsigned m_cube_vao{0};
    unsigned m_cube_vbo{0};

    //----------------------------------
    bool m_lamp_on{true};
    bool m_lamp_pending_on{true};

    int m_lamp_event_stage{0};

    std::chrono::steady_clock::time_point m_lamp_event_start_time{std::chrono::steady_clock::now()};

    float m_lamp_flicker_duration_seconds{0.8F};
    float m_lamp_stabilization_duration_seconds{0.35F};

    float m_lamp_on_strength{2.0F};

    //----------------------------------------
    int m_car_event_stage{0};

    std::chrono::steady_clock::time_point m_car_event_start_time{std::chrono::steady_clock::now()};

    float m_car_wait_seconds{2.0F};
    float m_car_rotation_duration_seconds{3.0F};

    //----------------------------------------------
    engine::resources::Shader *m_shader{nullptr};
    engine::resources::Texture *m_floor_texture{nullptr};
    engine::resources::Texture *m_wall_texture{nullptr};
    engine::resources::Texture *m_garage_door_texture{nullptr};
};

class GarageApp final : public engine::core::App {
protected:
    void app_setup() override {
        auto garage_controller = register_controller<GarageController>();
        garage_controller->after(engine::core::Controller::get<engine::core::EngineControllersEnd>());
    }
};

int main(int argc, char **argv) {
    return std::make_unique<GarageApp>()->run(argc, argv);
}
