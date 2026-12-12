#pragma once
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <stdexcept>

class GuiContext
{
public:
    explicit GuiContext(GLFWwindow* window)
    {
        IMGUI_CHECKVERSION();

        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();

        io.ConfigFlags |=
            ImGuiConfigFlags_NavEnableKeyboard;

        io.ConfigFlags |=
            ImGuiConfigFlags_DockingEnable;

        ImGui::StyleColorsDark();

        if (!ImGui_ImplGlfw_InitForOpenGL(
                window, true))
        {
            ImGui::DestroyContext();
            throw std::runtime_error(
                "ImGui GLFW initialization failed"
            );
        }

        if (!ImGui_ImplOpenGL3_Init("#version 450"))
        {
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();

            throw std::runtime_error(
                "ImGui OpenGL initialization failed"
            );
        }
    }

    GuiContext(const GuiContext&) = delete;
    GuiContext& operator=(const GuiContext&) = delete;

    ~GuiContext()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();

        ImGui::DestroyContext();
    }

    void beginFrame()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        ImGui::NewFrame();
    }

    void endFrame()
    {
        ImGui::Render();

        ImGui_ImplOpenGL3_RenderDrawData(
            ImGui::GetDrawData()
        );
    }
};
