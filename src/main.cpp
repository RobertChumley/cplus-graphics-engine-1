#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "../include/gui_context.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

std::string readFile(const char* path)
{
    std::ifstream file(path);

    if (!file)
        throw std::runtime_error(
            std::string("Cannot open: ") + path
        );

    std::stringstream stream;
    stream << file.rdbuf();

    return stream.str();
}

GLuint compileShader(
    GLenum type,
    const std::string& source)
{
    GLuint shader = glCreateShader(type);

    const char* text = source.c_str();

    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(
        shader, GL_COMPILE_STATUS, &success
    );

    if (!success) {
        char log[4096]{};

        glGetShaderInfoLog(
            shader, sizeof(log), nullptr, log
        );

        glDeleteShader(shader);

        throw std::runtime_error(log);
    }

    return shader;
}

class Shader
{
private:
    GLuint program_ = 0;

public:
    Shader(
        const char* vertexPath,
        const char* fragmentPath)
    {
        GLuint vertex = 0;
        GLuint fragment = 0;

        try {
            vertex = compileShader(
                GL_VERTEX_SHADER,
                readFile(vertexPath)
            );

            fragment = compileShader(
                GL_FRAGMENT_SHADER,
                readFile(fragmentPath)
            );

            program_ = glCreateProgram();

            glAttachShader(program_, vertex);
            glAttachShader(program_, fragment);

            glLinkProgram(program_);

            GLint success;

            glGetProgramiv(
                program_,
                GL_LINK_STATUS,
                &success
            );

            if (!success) {
                char log[4096]{};

                glGetProgramInfoLog(
                    program_,
                    sizeof(log),
                    nullptr,
                    log
                );

                throw std::runtime_error(log);
            }
        }
        catch (...) {
            glDeleteShader(vertex);
            glDeleteShader(fragment);
            glDeleteProgram(program_);
            throw;
        }

        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }

    ~Shader()
    {
        glDeleteProgram(program_);
    }

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void bind() const
    {
        glUseProgram(program_);
    }

    void set(
        const char* name,
        const glm::mat4& value) const
    {
        glProgramUniformMatrix4fv(
            program_,
            glGetUniformLocation(program_, name),
            1,
            GL_FALSE,
            glm::value_ptr(value)
        );
    }

    void set(
        const char* name,
        const glm::vec3& value) const
    {
        glProgramUniform3fv(
            program_,
            glGetUniformLocation(program_, name),
            1,
            glm::value_ptr(value)
        );
    }
};
struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
};

struct Geometry
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

class Mesh
{
private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;

    GLsizei indexCount_ = 0;

public:
    explicit Mesh(const Geometry& geometry)
    {
        indexCount_ = static_cast<GLsizei>(
            geometry.indices.size()
        );

        glCreateVertexArrays(1, &vao_);

        glCreateBuffers(1, &vbo_);
        glCreateBuffers(1, &ebo_);

        glNamedBufferStorage(
            vbo_,
            geometry.vertices.size() * sizeof(Vertex),
            geometry.vertices.data(),
            0
        );

        glNamedBufferStorage(
            ebo_,
            geometry.indices.size() * sizeof(uint32_t),
            geometry.indices.data(),
            0
        );

        glVertexArrayVertexBuffer(
            vao_, 0, vbo_, 0, sizeof(Vertex)
        );

        glVertexArrayElementBuffer(vao_, ebo_);

        glEnableVertexArrayAttrib(vao_, 0);

        glVertexArrayAttribFormat(
            vao_,
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            offsetof(Vertex, position)
        );

        glVertexArrayAttribBinding(vao_, 0, 0);

        glEnableVertexArrayAttrib(vao_, 1);

        glVertexArrayAttribFormat(
            vao_,
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            offsetof(Vertex, normal)
        );

        glVertexArrayAttribBinding(vao_, 1, 0);
    }

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    ~Mesh()
    {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        glDeleteBuffers(1, &ebo_);
    }

    void draw() const
    {
        glBindVertexArray(vao_);

        glDrawElements(
            GL_TRIANGLES,
            indexCount_,
            GL_UNSIGNED_INT,
            nullptr
        );
    }
};

Geometry createBox(
    float width,
    float height,
    float depth)
{
    Geometry geometry;

    float x = width / 2.0f;
    float y = height / 2.0f;
    float z = depth / 2.0f;

    auto addFace = [&](
        glm::vec3 a,
        glm::vec3 b,
        glm::vec3 c,
        glm::vec3 d,
        glm::vec3 normal)
    {
        uint32_t base = static_cast<uint32_t>(
            geometry.vertices.size()
        );

        geometry.vertices.insert(
            geometry.vertices.end(),
            {
                {a, normal},
                {b, normal},
                {c, normal},
                {d, normal}
            }
        );

        geometry.indices.insert(
            geometry.indices.end(),
            {
                base,
                base + 1,
                base + 2,

                base,
                base + 2,
                base + 3
            }
        );
    };

    // Front
    addFace(
        {-x,-y, z}, { x,-y, z},
        { x, y, z}, {-x, y, z},
        {0,0,1}
    );

    // Back
    addFace(
        { x,-y,-z}, {-x,-y,-z},
        {-x, y,-z}, { x, y,-z},
        {0,0,-1}
    );

    // Right
    addFace(
        {x,-y, z}, {x,-y,-z},
        {x, y,-z}, {x, y, z},
        {1,0,0}
    );

    // Left
    addFace(
        {-x,-y,-z}, {-x,-y, z},
        {-x, y, z}, {-x, y,-z},
        {-1,0,0}
    );

    // Top
    addFace(
        {-x,y, z}, { x,y, z},
        { x,y,-z}, {-x,y,-z},
        {0,1,0}
    );

    // Bottom
    addFace(
        {-x,-y,-z}, { x,-y,-z},
        { x,-y, z}, {-x,-y, z},
        {0,-1,0}
    );

    return geometry;
}

struct SceneObject
{
    const Mesh* mesh;

    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};

    glm::mat4 modelMatrix() const
    {
        glm::mat4 model(1.0f);

        model = glm::translate(
            model, position
        );

        model = glm::rotate(
            model, rotation.x,
            glm::vec3(1,0,0)
        );

        model = glm::rotate(
            model, rotation.y,
            glm::vec3(0,1,0)
        );

        model = glm::rotate(
            model, rotation.z,
            glm::vec3(0,0,1)
        );

        return glm::scale(model, scale);
    }
};

class OrbitCamera
{
public:
    glm::vec3 target{0.0f};

    float distance = 12.0f;
    float yaw = 0.8f;
    float pitch = 0.5f;

    glm::vec3 position() const
    {
        return target + glm::vec3(
            distance * std::cos(pitch) *
                       std::sin(yaw),

            distance * std::sin(pitch),

            distance * std::cos(pitch) *
                       std::cos(yaw)
        );
    }

    glm::mat4 viewMatrix() const
    {
        return glm::lookAt(
            position(),
            target,
            glm::vec3(0,1,0)
        );
    }
};
/*void drawViewport(
    Renderer& renderer,
    RenderTarget& target,
    const Scene& scene,
    const Camera& camera)
{
    ImGui::Begin("3D Viewport");

    ImVec2 available =
        ImGui::GetContentRegionAvail();

    int width = static_cast<int>(available.x);
    int height = static_cast<int>(available.y);

    if (width > 0 && height > 0)
    {
        target.resizeIfNeeded(width, height);

        target.bind();

        glViewport(0, 0, width, height);

        renderer.render(scene, camera);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImGui::Image(
            (ImTextureID)(intptr_t)target.colorTexture(),
            available,
            ImVec2(0, 1),
            ImVec2(1, 0)
        );
    }

    ImGui::End();
}*/
void run(GLFWwindow* window)
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    Shader shader(
        "shaders/mesh.vert",
        "shaders/mesh.frag"
    );

    Mesh cube(createBox(1, 1, 1));

    std::vector<SceneObject> scene;

    // Construct a wall of independently
    // transformed engineering panels.
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 6; ++col) {

            SceneObject panel;

            panel.mesh = &cube;

            panel.position = {
                (col - 2.5f) * 1.25f,
                (row - 1.5f) * 0.85f,
                0.0f
            };

            panel.scale = {
                1.2f,
                0.8f,
                0.15f
            };

            panel.color = {
                0.30f + row * 0.10f,
                0.50f,
                0.75f
            };

            scene.push_back(panel);
        }
    }

    SceneObject floor;

    floor.mesh = &cube;
    floor.position = {0,-2.0f,0};
    floor.scale = {12,0.1f,8};
    floor.color = {0.35f,0.35f,0.35f};

    scene.push_back(floor);

    OrbitCamera camera;

    double previousTime = glfwGetTime();
    GuiContext gui(window);



    while (!glfwWindowShouldClose(window)) {


        glfwPollEvents();
        gui.beginFrame();
        ImGui::ShowDemoWindow();
        gui.endFrame();
        int width, height;

        glfwGetFramebufferSize(
            window, &width, &height
        );

        if (width == 0 || height == 0)
            continue;
        glViewport(0, 0, width, height);
        glfwSwapBuffers(window);

        /*double currentTime = glfwGetTime();

        float dt = static_cast<float>(
            currentTime - previousTime
        );

        previousTime = currentTime;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE)
            == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(
                window, GLFW_TRUE
            );
        }

        if (glfwGetKey(window, GLFW_KEY_LEFT)
            == GLFW_PRESS)
            camera.yaw -= dt;

        if (glfwGetKey(window, GLFW_KEY_RIGHT)
            == GLFW_PRESS)
            camera.yaw += dt;

        if (glfwGetKey(window, GLFW_KEY_UP)
            == GLFW_PRESS)
            camera.pitch += dt;

        if (glfwGetKey(window, GLFW_KEY_DOWN)
            == GLFW_PRESS)
            camera.pitch -= dt;

        if (glfwGetKey(window, GLFW_KEY_W)
            == GLFW_PRESS)
            camera.distance -= 5.0f * dt;

        if (glfwGetKey(window, GLFW_KEY_S)
            == GLFW_PRESS)
            camera.distance += 5.0f * dt;

        camera.pitch = glm::clamp(
            camera.pitch, -1.5f, 1.5f
        );

        camera.distance = glm::clamp(
            camera.distance, 2.0f, 100.0f
        );

        bool wireframe =
            glfwGetKey(window, GLFW_KEY_F)
            == GLFW_PRESS;

        glPolygonMode(
            GL_FRONT_AND_BACK,
            wireframe ? GL_LINE : GL_FILL
        );

        int width, height;

        glfwGetFramebufferSize(
            window, &width, &height
        );

        if (width == 0 || height == 0)
            continue;

        glViewport(0, 0, width, height);

        glClearColor(
            0.06f, 0.08f, 0.12f, 1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        glm::mat4 projection =
            glm::perspective(
                glm::radians(45.0f),
                static_cast<float>(width) / height,
                0.1f,
                200.0f
            );

        shader.bind();

        shader.set(
            "uView", camera.viewMatrix()
        );

        shader.set(
            "uProjection", projection
        );

        shader.set(
            "uCameraPosition", camera.position()
        );

        shader.set(
            "uLightPosition",
            glm::vec3(4,6,5)
        );

        shader.set(
            "uLightColor", glm::vec3(1)
        );

        for (const SceneObject& object : scene)
        {
            shader.set(
                "uModel", object.modelMatrix()
            );

            shader.set(
                "uObjectColor", object.color
            );

            object.mesh->draw();
        }*/

        //glfwSwapBuffers(window);


    }
}

/*int main()
{
    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed\n";
        return 1;
    }

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR, 4
    );

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR, 5
    );

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWwindow* window = glfwCreateWindow(
        1280,
        800,
        "Engineering Visualization Engine",
        nullptr,
        nullptr
    );

    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSwapInterval(1);

    std::cout
        << "OpenGL: "
        << glGetString(GL_VERSION)
        << '\n';

    int result = 0;

    try {
        run(window);
    }
    catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        result = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return result;
}*/

static void glfw_error_callback(int error, const char* description) {
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main() {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed\n";
        return 1;
    }

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR, 4
    );

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR, 5
    );

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    // Explicitly request OpenGL 3.3 Core Profile
    const char* glsl_version = "#version 330";


    GLFWwindow* window = glfwCreateWindow(1280, 720, "Dear ImGui Quick Start", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSwapInterval(1);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    bool show_demo = true;
    float slider_val = 0.5f;
    int counter = 0;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        if (show_demo) {
            ImGui::ShowDemoWindow(&show_demo);
        }

        ImGui::Begin("Control Panel");
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
        ImGui::SliderFloat("Float Value", &slider_val, 0.0f, 1.0f);
        if (ImGui::Button("Increment")) {
            counter++;
        }
        ImGui::SameLine();
        ImGui::Text("Count: %d", counter);
        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.15f, 0.15f, 0.18f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}