#pragma once
#include "Contratos.h"
#include "HUD.h"
#include "Escenario.h"

struct EstadoMenu
{
    int escenario = 0;
    int fila = 0;
    Dificultad dif;
    std::string aviso;
    float tAviso = 0.0f;
};

inline void panel(Shader& s, float x, float y, float w, float h, glm::vec3 color, float alfa)
{
    rectangulo(s, x, y, w, h, color, alfa);
}

inline void fondoMenu(Shader& s, float t)
{
    rectangulo(s, -1.0f, -1.0f, 2.0f, 2.0f, glm::vec3(0.07f, 0.08f, 0.12f), 1.0f);
    rectangulo(s, -1.0f, -1.0f, 2.0f, 0.9f, glm::vec3(0.11f, 0.10f, 0.14f), 1.0f);
    rectangulo(s, -1.0f, -0.80f, 2.0f, 0.010f, glm::vec3(0.95f, 0.45f, 0.12f), 0.5f + 0.3f * std::sin(t * 2.0f));
    rectangulo(s, -1.0f, 0.78f, 2.0f, 0.22f, glm::vec3(0.0f), 0.35f);
}

inline void dibujarMenuPrincipal(Shader& s, const EstadoMenu& m, const std::vector<std::unique_ptr<Escenario>>& escenarios, float t)
{
    empezarHUD(s);
    fondoMenu(s, t);
    dibujarTexto(s, "SIMULADOR DE GESTION DE RIESGOS", 0.0f, 0.90f, 5.0f, glm::vec3(1.0f, 0.55f, 0.2f), 1.0f, true);
    dibujarTexto(s, "Aprende a reaccionar ante una emergencia", 0.0f, 0.74f, 2.4f, glm::vec3(0.85f), 1.0f, true);

    dibujarTexto(s, "ELIGE UN ESCENARIO", 0.0f, 0.50f, 3.0f, glm::vec3(1.0f), 1.0f, true);
    for (size_t i = 0; i < escenarios.size(); i++)
    {
        float y = 0.30f - 0.22f * (float)i;
        bool sel = (int)i == m.escenario;
        bool ok = escenarios[i]->disponible();
        panel(s, -0.55f, y - 0.14f, 1.10f, 0.19f, sel ? glm::vec3(0.95f, 0.45f, 0.12f) : glm::vec3(0.18f, 0.19f, 0.25f), sel ? 0.95f : 0.85f);
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%d. %s", (int)i + 1, escenarios[i]->nombre());
        dibujarTexto(s, buf, -0.50f, y, 3.0f, ok ? glm::vec3(1.0f) : glm::vec3(0.55f));
        dibujarTexto(s, ok ? "DISPONIBLE" : "PROXIMAMENTE", 0.20f, y - 0.01f, 1.8f, ok ? glm::vec3(0.5f, 1.0f, 0.6f) : glm::vec3(0.7f, 0.7f, 0.5f), 1.0f, false, true);
    }

    if (m.escenario >= 0 && m.escenario < (int)escenarios.size())
        dibujarTexto(s, escenarios[m.escenario]->resumen(), 0.0f, -0.52f, 2.0f, glm::vec3(0.8f, 0.85f, 1.0f), 1.0f, true);
    if (m.tAviso > 0.0f)
        dibujarTexto(s, m.aviso, 0.0f, -0.64f, 2.2f, glm::vec3(1.0f, 0.8f, 0.3f), 1.0f, true);

    dibujarTexto(s, "ARRIBA / ABAJO elegir     ENTER continuar     ESC salir", 0.0f, -0.90f, 1.8f, glm::vec3(0.7f), 1.0f, true);
    terminarHUD();
}

inline void dibujarMenuDificultad(Shader& s, const EstadoMenu& m, const Escenario& esc, float t)
{
    empezarHUD(s);
    fondoMenu(s, t);
    dibujarTexto(s, esc.nombre(), 0.0f, 0.90f, 4.5f, glm::vec3(1.0f, 0.55f, 0.2f), 1.0f, true);
    dibujarTexto(s, "SELECCIONA LA DIFICULTAD", 0.0f, 0.62f, 3.0f, glm::vec3(1.0f), 1.0f, true);

    const char* titulos[3] = { "Velocidad del fuego", "Rutas bloqueadas", "Visibilidad" };
    int valores[3] = { m.dif.fuego, m.dif.bloqueo, m.dif.visibilidad };
    const char* textos[3] = { nombreFuego(m.dif.fuego), nombreBloqueo(m.dif.bloqueo), nombreVisibilidad(m.dif.visibilidad) };

    for (int i = 0; i < 3; i++)
    {
        float y = 0.34f - 0.20f * (float)i;
        bool sel = i == m.fila;
        panel(s, -0.62f, y - 0.12f, 1.24f, 0.17f, sel ? glm::vec3(0.95f, 0.45f, 0.12f) : glm::vec3(0.18f, 0.19f, 0.25f), sel ? 0.95f : 0.85f);
        dibujarTexto(s, titulos[i], -0.58f, y, 2.8f);
        dibujarTexto(s, std::string("<  ") + textos[i] + "  >", 0.14f, y, 2.8f, glm::vec3(1.0f), 1.0f, false, true);
        for (int k = 0; k < 3; k++)
            rectangulo(s, 0.14f + 0.05f * (float)k, y - 0.095f, 0.04f, 0.018f, k <= valores[i] ? glm::vec3(1.0f) : glm::vec3(0.35f), 1.0f);
    }

    dibujarTexto(s, "Atajos:  1 FACIL    2 NORMAL    3 DIFICIL", 0.0f, -0.34f, 2.2f, glm::vec3(0.85f, 0.9f, 1.0f), 1.0f, true);
    dibujarTexto(s, "Mas dificultad = edificio mas alto (2, 3 o 4 pisos). Cada simulacro genera un edificio distinto y no te dicen en que piso estas.", 0.0f, -0.52f, 1.5f, glm::vec3(0.75f), 1.0f, true);
    dibujarTexto(s, "ENTER comenzar     ARRIBA / ABAJO elegir     IZQ / DER cambiar     ESC volver", 0.0f, -0.90f, 1.8f, glm::vec3(0.7f), 1.0f, true);
    terminarHUD();
}

inline void dibujarResultado(Shader& s, const Resultado& r, const std::string& nombreEscenario, float t)
{
    empezarHUD(s);
    fondoMenu(s, t);
    glm::vec3 color = r.gano ? glm::vec3(0.35f, 0.95f, 0.5f) : glm::vec3(1.0f, 0.35f, 0.3f);
    dibujarTexto(s, r.gano ? "SALVASTE LA VIDA!" : "NO LOGRASTE SALIR", 0.0f, 0.92f, 5.0f, color, 1.0f, true);
    dibujarTexto(s, nombreEscenario, 0.0f, 0.74f, 2.2f, glm::vec3(0.8f), 1.0f, true);

    panel(s, -0.60f, -0.18f, 1.20f, 0.85f, glm::vec3(0.14f, 0.15f, 0.20f), 0.92f);
    char buf[128];
    float y = 0.56f;
    std::snprintf(buf, sizeof(buf), "Tiempo:  %d s", (int)r.tiempo);
    dibujarTexto(s, buf, -0.54f, y, 2.8f); y -= 0.13f;
    std::snprintf(buf, sizeof(buf), "Salud restante:  %d%%", (int)r.salud);
    dibujarTexto(s, buf, -0.54f, y, 2.8f); y -= 0.13f;
    std::snprintf(buf, sizeof(buf), "Puertas cerradas a tiempo:  %d    Fuegos apagados:  %d", r.puertasCerradas, r.fuegosApagados);
    dibujarTexto(s, buf, -0.54f, y, 2.2f); y -= 0.13f;
    if (r.gano)
    {
        std::snprintf(buf, sizeof(buf), "Salida usada:  %s", r.salida.c_str());
        dibujarTexto(s, buf, -0.54f, y, 2.8f); y -= 0.13f;
    }
    else if (!r.causa.empty())
    {
        dibujarTexto(s, r.causa, -0.54f, y, 2.4f, glm::vec3(1.0f, 0.6f, 0.5f)); y -= 0.13f;
    }
    std::snprintf(buf, sizeof(buf), "Puntaje:  %d", r.puntaje);
    dibujarTexto(s, buf, -0.54f, y, 2.8f, glm::vec3(1.0f, 0.9f, 0.4f));

    std::snprintf(buf, sizeof(buf), "%c", r.nota);
    dibujarTexto(s, "NOTA", 0.38f, 0.56f, 2.4f, glm::vec3(0.8f));
    dibujarTexto(s, buf, 0.40f, 0.44f, 9.0f, color);

    dibujarTexto(s, r.consejo, 0.0f, -0.46f, 1.7f, glm::vec3(0.85f, 0.9f, 1.0f), 1.0f, true);
    dibujarTexto(s, "ENTER nuevo simulacro     D dificultad     M menu", 0.0f, -0.90f, 2.0f, glm::vec3(0.8f), 1.0f, true);
    terminarHUD();
}
