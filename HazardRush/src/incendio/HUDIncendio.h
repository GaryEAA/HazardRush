#pragma once
// HUD del escenario (2D en coordenadas NDC).
// Solo ASCII (stb_easy_font no tiene tildes).
#include "Edificio.h"
#include "Jugador.h"
#include "../HUD.h"

struct DatosHUD
{
    const Edificio* e = nullptr;
    const Jugador* j = nullptr;
    const Camera* cam = nullptr;
    float tiempo = 0.0f;
    bool alarma = false;
    bool energia = true;
    std::string mensaje; float tMensaje = 0.0f;
    std::string pista;                 // "[E] Abrir puerta"
    bool mostrarPlano = false;
    int fuegosApagados = 0;
    float humo = 0.0f;
};

inline void dibujarPlano(Shader& s, const DatosHUD& h)
{
    rectangulo(s, -0.6f, -0.2f, 1.2f, 0.4f, glm::vec3(0.05f, 0.07f, 0.12f), 0.9f);
    dibujarTexto(s, "PLANO (pendiente: tarea O6)", 0.0f, 0.0f, 3.0f, glm::vec3(1.0f), 1.0f, true);
}

inline void dibujarHUDJuego(Shader& s, const DatosHUD& h)
{
    empezarHUD(s);
    const Jugador& j = *h.j;
    // mira
    rectangulo(s, -0.003f, -0.005f, 0.006f, 0.010f, glm::vec3(1.0f), 0.7f);
    // barras
    barra(s, -0.95f, -0.93f, 0.40f, 0.035f, j.salud / 100.0f, j.salud > 35.0f ? glm::vec3(0.3f, 0.85f, 0.35f) : glm::vec3(0.95f, 0.2f, 0.15f));
    dibujarTexto(s, "SALUD", -0.95f, -0.88f, 2.0f, glm::vec3(1.0f));
    barra(s, -0.95f, -0.80f, 0.40f, 0.018f, j.resistencia / 100.0f, glm::vec3(0.95f, 0.85f, 0.3f));
    dibujarTexto(s, "RESISTENCIA", -0.95f, -0.765f, 1.6f, glm::vec3(0.9f));
    if (j.tieneExtintor)
    {
        barra(s, -0.45f, -0.93f, 0.25f, 0.035f, j.cargaExtintor / 100.0f, glm::vec3(0.9f, 0.9f, 0.95f));
        dibujarTexto(s, "EXTINTOR (clic izq.)", -0.45f, -0.88f, 1.8f, glm::vec3(1.0f, 0.4f, 0.4f));
    }
    dibujarTexto(s, j.linterna ? "[F] Linterna: ON" : "[F] Linterna: OFF", 0.60f, -0.90f, 1.8f, glm::vec3(0.9f));
    dibujarTexto(s, "[M] Plano de evacuacion   [E] Interactuar   [Ctrl] Agacharse", 0.0f, 0.96f, 1.6f, glm::vec3(0.8f, 0.85f, 1.0f), 0.85f, true);
    if (h.alarma)
    {
        float p = 0.5f + 0.5f * std::sin(h.tiempo * 7.0f);
        rectangulo(s, -0.45f, 0.82f, 0.90f, 0.09f, glm::vec3(0.7f, 0.05f, 0.05f), 0.55f + 0.3f * p);
        dibujarTexto(s, "ALARMA DE INCENDIO - EVACUE EL EDIFICIO", 0.0f, 0.88f, 2.6f, glm::vec3(1.0f), 1.0f, true);
    }
    if (h.humo > 0.25f)
        dibujarTexto(s, "HUMO DENSO: AGACHATE (Ctrl) Y CUBRE TU RESPIRACION", 0.0f, 0.70f, 2.2f, glm::vec3(1.0f, 0.8f, 0.3f), 0.5f + 0.5f * std::min(1.0f, h.humo * 2.0f), true);
    if (!h.pista.empty())
        dibujarTexto(s, h.pista, 0.0f, -0.25f, 2.6f, glm::vec3(1.0f, 1.0f, 0.6f), 1.0f, true);
    if (h.tMensaje > 0.0f)
        dibujarTexto(s, h.mensaje, 0.0f, 0.45f, 3.0f, glm::vec3(1.0f, 0.9f, 0.5f), std::min(1.0f, h.tMensaje), true);
    if (h.mostrarPlano) dibujarPlano(s, h);
    terminarHUD();
}
