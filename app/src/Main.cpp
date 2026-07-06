#include <glad/glad.h>
#include <engine/core/Engine.hpp>

#include <array>
#include <memory>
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

        m_shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("garage");

        setup_cube();
    }

    void draw() override {
        CHECKED_GL_CALL(glClearColor, 0.05F, 0.05F, 0.05F, 1.0F);
        engine::graphics::OpenGL::clear_buffers();

        const auto platform = engine::core::Controller::get<engine::platform::PlatformController>();

        const float width  = static_cast<float>(platform->window()->width());
        const float height = static_cast<float>(platform->window()->height());

        const glm::mat4 view =
                glm::lookAt(glm::vec3(0.0F, 2.2F, 8.0F), glm::vec3(0.0F, 1.5F, 0.0F), glm::vec3(0.0F, 1.0F, 0.0F));

        const glm::mat4 projection = glm::perspective(glm::radians(45.0F), width / height, 0.1F, 100.0F);

        m_shader->use();

        m_shader->set_mat4("view", view);
        m_shader->set_mat4("projection", projection);

        m_shader->set_vec3("light_direction", glm::vec3(-0.3F, -1.0F, -0.4F));
        m_shader->set_vec3("light_color", glm::vec3(1.0F, 0.95F, 0.85F));
        m_shader->set_float("ambient_strength", 0.35F);

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);

        draw_cube(glm::vec3(0.0F, -0.05F, 0.0F), glm::vec3(8.0F, 0.1F, 10.0F), glm::vec3(0.42F, 0.42F, 0.42F));

        draw_cube(glm::vec3(0.0F, 2.5F, -5.0F), glm::vec3(8.0F, 5.0F, 0.15F), glm::vec3(0.50F, 0.50F, 0.48F));

        draw_cube(glm::vec3(-4.0F, 2.5F, 0.0F), glm::vec3(0.15F, 5.0F, 10.0F), glm::vec3(0.46F, 0.46F, 0.44F));

        draw_cube(glm::vec3(4.0F, 2.5F, 0.0F), glm::vec3(0.15F, 5.0F, 10.0F), glm::vec3(0.46F, 0.46F, 0.44F));

        draw_cube(glm::vec3(0.0F, 5.0F, 0.0F), glm::vec3(8.0F, 0.15F, 10.0F), glm::vec3(0.36F, 0.36F, 0.35F));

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

    void draw_cube(const glm::vec3 &position, const glm::vec3 &scale, const glm::vec3 &color) const {
        glm::mat4 model(1.0F);
        model = glm::translate(model, position);
        model = glm::scale(model, scale);

        m_shader->set_mat4("model", model);
        m_shader->set_vec3("object_color", color);

        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
    }

    unsigned m_cube_vao{0};
    unsigned m_cube_vbo{0};

    engine::resources::Shader *m_shader{nullptr};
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
