// clang-format off
#include <glad/glad.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <engine/graphics/GraphicsController.hpp>
#include <engine/graphics/OpenGL.hpp>
#include <engine/platform/PlatformController.hpp>
#include <engine/resources/Skybox.hpp>
#include <engine/resources/Texture.hpp>
#include <engine/resources/Shader.hpp>

#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <array>

namespace engine::graphics {
    void GraphicsController::initialize() {
        const int opengl_initialized = gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);
        RG_GUARANTEE(opengl_initialized, "OpenGL failed to init!");

        auto platform = engine::core::Controller::get<platform::PlatformController>();
        auto handle = platform->window()->handle_();
        m_perspective_params.FOV = glm::radians(m_camera.Zoom);
        m_perspective_params.Width = static_cast<float>(platform->window()->width());
        m_perspective_params.Height = static_cast<float>(platform->window()->height());
        m_perspective_params.Near = 0.1f;
        m_perspective_params.Far = 100.f;
        m_ortho_params.Bottom = 0.0f;
        m_ortho_params.Top = static_cast<float>(platform->window()->height());
        m_ortho_params.Left = 0.0f;
        m_ortho_params.Right = static_cast<float>(platform->window()->width());
        m_ortho_params.Near = 0.1f;
        m_ortho_params.Far = 100.0f;

        platform->register_platform_event_observer(std::make_unique<GraphicsPlatformEventObserver>(this));
        CHECKED_GL_CALL(glViewport, 0, 0, platform->window()->width(), platform->window()->height());

        OpenGL::enable_depth_testing();

        CHECKED_GL_CALL(glEnable, GL_BLEND);
        CHECKED_GL_CALL(glBlendFunc, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        setup_cube();

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        (void) io;
        RG_GUARANTEE(ImGui_ImplGlfw_InitForOpenGL(handle, true), "ImGUI failed to initialize for OpenGL");
        RG_GUARANTEE(ImGui_ImplOpenGL3_Init("#version 330 core"), "ImGUI failed to initialize for OpenGL");
    }

    void GraphicsController::terminate() {
        if (m_cube_vbo != 0) {
            CHECKED_GL_CALL(glDeleteBuffers, 1, &m_cube_vbo);
            m_cube_vbo = 0;
        }

        if (m_cube_vao != 0) {
            CHECKED_GL_CALL(glDeleteVertexArrays, 1, &m_cube_vao);
            m_cube_vao = 0;
        }

        if (ImGui::GetCurrentContext()) {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
        }
    }

    void GraphicsPlatformEventObserver::on_window_resize(int width, int height) {
        m_graphics->perspective_params().Width = static_cast<float>(width);
        m_graphics->perspective_params().Height = static_cast<float>(height);
        m_graphics->orthographic_params().Right = static_cast<float>(width);
        m_graphics->orthographic_params().Top = static_cast<float>(height);
        CHECKED_GL_CALL(glViewport, 0, 0, width, height);
    }

    std::string_view GraphicsController::name() const {
        return "GraphicsController";
    }

    void GraphicsController::begin_gui() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void GraphicsController::end_gui() {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void GraphicsController::draw_skybox(const resources::Shader *shader, const resources::Skybox *skybox) {
        glm::mat4 view = glm::mat4(glm::mat3(m_camera.view_matrix()));
        shader->use();
        shader->set_mat4("view", view);
        shader->set_mat4("projection", projection_matrix<>());
        CHECKED_GL_CALL(glDepthFunc, GL_LEQUAL);
        CHECKED_GL_CALL(glBindVertexArray, skybox->vao());
        CHECKED_GL_CALL(glActiveTexture, GL_TEXTURE0);
        CHECKED_GL_CALL(glBindTexture, GL_TEXTURE_CUBE_MAP, skybox->texture());
        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
        CHECKED_GL_CALL(glBindVertexArray, 0);
        CHECKED_GL_CALL(glDepthFunc, GL_LESS); // set depth function back to default
        CHECKED_GL_CALL(glBindTexture, GL_TEXTURE_CUBE_MAP, 0);
    }

    void GraphicsController::clear_screen(const glm::vec4 &clear_color) const {
        CHECKED_GL_CALL(glClearColor, clear_color.r, clear_color.g, clear_color.b, clear_color.a);
        OpenGL::clear_buffers();
    }

    void GraphicsController::setup_cube() {
        const std::array<float, 288> vertices = {
            // positions           // normals            // texture coords
            -0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 0.0F, 0.0F,
            0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 1.0F, 0.0F,
            0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 1.0F, 1.0F,
            0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 1.0F, 1.0F,
            -0.5F, 0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 0.0F, 1.0F,
            -0.5F, -0.5F, -0.5F, 0.0F, 0.0F, -1.0F, 0.0F, 0.0F,

            -0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,
            0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F,
            -0.5F, 0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 0.0F, 1.0F,
            -0.5F, -0.5F, 0.5F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,

            -0.5F, 0.5F, 0.5F, -1.0F, 0.0F, 0.0F, 1.0F, 0.0F,
            -0.5F, 0.5F, -0.5F, -1.0F, 0.0F, 0.0F, 1.0F, 1.0F,
            -0.5F, -0.5F, -0.5F, -1.0F, 0.0F, 0.0F, 0.0F, 1.0F,
            -0.5F, -0.5F, -0.5F, -1.0F, 0.0F, 0.0F, 0.0F, 1.0F,
            -0.5F, -0.5F, 0.5F, -1.0F, 0.0F, 0.0F, 0.0F, 0.0F,
            -0.5F, 0.5F, 0.5F, -1.0F, 0.0F, 0.0F, 1.0F, 0.0F,

            0.5F, 0.5F, 0.5F, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F,
            0.5F, 0.5F, -0.5F, 1.0F, 0.0F, 0.0F, 1.0F, 1.0F,
            0.5F, -0.5F, -0.5F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F,
            0.5F, -0.5F, -0.5F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F,
            0.5F, -0.5F, 0.5F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F,
            0.5F, 0.5F, 0.5F, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F,

            -0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F, 0.0F, 1.0F,
            0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F, 1.0F, 1.0F,
            0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F, 1.0F, 0.0F,
            0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F, 1.0F, 0.0F,
            -0.5F, -0.5F, 0.5F, 0.0F, -1.0F, 0.0F, 0.0F, 0.0F,
            -0.5F, -0.5F, -0.5F, 0.0F, -1.0F, 0.0F, 0.0F, 1.0F,

            -0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F,
            0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F, 1.0F, 1.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F, 1.0F, 0.0F,
            0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F, 1.0F, 0.0F,
            -0.5F, 0.5F, 0.5F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F,
            -0.5F, 0.5F, -0.5F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F,
        };

        CHECKED_GL_CALL(glGenVertexArrays, 1, &m_cube_vao);
        CHECKED_GL_CALL(glGenBuffers, 1, &m_cube_vbo);

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);

        CHECKED_GL_CALL(glBindBuffer, GL_ARRAY_BUFFER, m_cube_vbo);
        CHECKED_GL_CALL(glBufferData, GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(),
                        GL_STATIC_DRAW);

        CHECKED_GL_CALL(glVertexAttribPointer, 0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
        CHECKED_GL_CALL(glEnableVertexAttribArray, 0);

        CHECKED_GL_CALL(
            glVertexAttribPointer,
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            8 * sizeof(float),
            reinterpret_cast<void *>(3 * sizeof(float))
        );
        CHECKED_GL_CALL(glEnableVertexAttribArray, 1);

        CHECKED_GL_CALL(
            glVertexAttribPointer,
            2,
            2,
            GL_FLOAT,
            GL_FALSE,
            8 * sizeof(float),
            reinterpret_cast<void *>(6 * sizeof(float))
        );
        CHECKED_GL_CALL(glEnableVertexAttribArray, 2);

        CHECKED_GL_CALL(glBindBuffer, GL_ARRAY_BUFFER, 0);
        CHECKED_GL_CALL(glBindVertexArray, 0);
    }

    void GraphicsController::draw_cube(
        resources::Shader *shader,
        const glm::vec3 &position,
        const glm::vec3 &scale,
        const glm::vec3 &color,
        float alpha,
        float rotation_y
    ) const {
        glm::mat4 model(1.0F);
        model = glm::translate(model, position);
        model = glm::rotate(model, rotation_y, glm::vec3(0.0F, 1.0F, 0.0F));
        model = glm::scale(model, scale);

        shader->set_mat4("model", model);
        shader->set_vec3("object_color", color);
        shader->set_float("object_alpha", alpha);
        shader->set_bool("use_texture", false);

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);
        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
        CHECKED_GL_CALL(glBindVertexArray, 0);
    }

    void GraphicsController::draw_textured_cube(
        resources::Shader *shader,
        resources::Texture *texture,
        const glm::vec3 &position,
        const glm::vec3 &scale,
        const glm::vec3 &color,
        float texture_repeat,
        float alpha,
        float rotation_y
    ) const {
        glm::mat4 model(1.0F);
        model = glm::translate(model, position);
        model = glm::rotate(model, rotation_y, glm::vec3(0.0F, 1.0F, 0.0F));
        model = glm::scale(model, scale);

        texture->bind(GL_TEXTURE0);

        shader->set_mat4("model", model);
        shader->set_vec3("object_color", color);
        shader->set_float("object_alpha", alpha);
        shader->set_bool("use_texture", true);
        shader->set_int("object_texture", 0);
        shader->set_float("texture_repeat", texture_repeat);

        CHECKED_GL_CALL(glBindVertexArray, m_cube_vao);
        CHECKED_GL_CALL(glDrawArrays, GL_TRIANGLES, 0, 36);
        CHECKED_GL_CALL(glBindVertexArray, 0);
    }
} // namespace engine::graphics
