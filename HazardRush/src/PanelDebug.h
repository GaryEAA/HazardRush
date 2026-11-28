#pragma once
// ============================================================================
//  Panel de depuracion / calibracion con Dear ImGui  (tecla F1 en partida)
//  Mismos widgets que en clase: Begin/End, Checkbox, SliderFloat, Text, Button.
// ============================================================================
#include <GLFW/glfw3.h>
#include <cstdio>
#include "Ajustes.h"

#if PANEL_DEBUG
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

struct PanelDebug
{
    bool abierto = false;

    void iniciar(GLFWwindow* window)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;                       // no crear imgui.ini
        // 'true' = ImGui instala sus callbacks y ENCADENA los que ya pusimos (el del mouse de la camara)
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 330");
        ImGui::StyleColorsDark();
    }

    void dibujar(float fps)
    {
        if (!abierto) return;
        Ajustes& a = ajustes();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(12, 12), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(480, 560), ImGuiCond_FirstUseEver);
        ImGui::Begin("Calibracion  (F1 para cerrar)");
        ImGui::PushItemWidth(210);

        if (ImGui::CollapsingHeader("Estado (solo lectura)", ImGuiTreeNodeFlags_DefaultOpen))
        {
            const InfoDebug& i = a.info;
            ImGui::Text("FPS: %.0f", fps);
            ImGui::Text("Tiempo: %.1f s   Piso: %d / %d", i.t, i.piso + 1, i.nPisos);
            ImGui::Text("Salud: %.0f   Objetos ardiendo: %d", i.salud, i.ardiendo);
            ImGui::Text("Humo en tus ojos: %.2f   Calor: %.2f", i.humoJ, i.calor);
            ImGui::Text("Alarma: %s   Luz: %s", i.alarma ? "si" : "no", i.energia ? "si" : "CORTADA");
        }
        if (ImGui::CollapsingHeader("Fuego y humo", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SliderFloat("Velocidad del fuego x", &a.velFuego, 0.2f, 3.0f);
            ImGui::SliderFloat("Humo producido x", &a.humo, 0.2f, 3.0f);
            ImGui::SliderFloat("Calor entre objetos", &a.kCalor, 0.05f, 0.60f);
            ImGui::SliderFloat("Consumo combustible", &a.kConsumo, 0.05f, 1.0f);
        }
        if (ImGui::CollapsingHeader("Tiempos", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SliderFloat("Corte de luz + (s)", &a.corteExtra, 0.0f, 120.0f);
            ImGui::SliderFloat("Ventilacion: inicio x", &a.ventMult, 0.3f, 4.0f);
            ImGui::TextDisabled("(el corte y la ventilacion se ven en la siguiente partida/segundo)");
        }
        if (ImGui::CollapsingHeader("Jugador", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SliderFloat("Velocidad x", &a.velCamina, 0.5f, 2.0f);
            ImGui::SliderFloat("Dano del humo x", &a.danoHumo, 0.0f, 3.0f);
            ImGui::SliderFloat("Dano del fuego x", &a.danoFuego, 0.0f, 3.0f);
            ImGui::Checkbox("Invulnerable (para probar)", &a.invulnerable);
        }
        ImGui::Checkbox("Bloom (B)", &a.bloom);
        if (ImGui::Button("Restaurar valores")) a.restaurar();
        ImGui::SameLine();
        if (ImGui::Button("Imprimir en consola"))
            std::printf("[AJUSTES] velFuego=%.2f humo=%.2f kCalor=%.3f kConsumo=%.3f corteExtra=%.1f ventMult=%.2f velCamina=%.2f danoHumo=%.2f danoFuego=%.2f\n",
                        a.velFuego, a.humo, a.kCalor, a.kConsumo, a.corteExtra, a.ventMult, a.velCamina, a.danoHumo, a.danoFuego);
        ImGui::PopItemWidth();
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void cerrar()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
};
#else
struct PanelDebug   // version final: no hace nada
{
    bool abierto = false;
    void iniciar(GLFWwindow*) {}
    void dibujar(float) {}
    void cerrar() {}
};
#endif
