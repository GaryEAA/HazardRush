#pragma once
#include "Contratos.h"

struct EstadoTeclas
{
    bool actual[GLFW_KEY_LAST + 1] = { false };
    bool previa[GLFW_KEY_LAST + 1] = { false };
};

inline EstadoTeclas& teclas()
{
    static EstadoTeclas t;
    return t;
}

inline void actualizarTeclas(GLFWwindow* window)
{
    EstadoTeclas& t = teclas();
    for (int k = 32; k <= GLFW_KEY_LAST; k++)
    {
        t.previa[k] = t.actual[k];
        t.actual[k] = glfwGetKey(window, k) == GLFW_PRESS;
    }
}

inline bool pulsada(int tecla) { EstadoTeclas& t = teclas(); return t.actual[tecla] && !t.previa[tecla]; }
inline bool sostenida(int tecla) { return teclas().actual[tecla]; }

struct EstadoMouse { float dx = 0.0f, dy = 0.0f; bool primero = true; double lastX = 0.0, lastY = 0.0; };
inline EstadoMouse& mouse() { static EstadoMouse m; return m; }

inline Entradas leerEntradas(GLFWwindow* window)
{
    Entradas e;
    if (sostenida(GLFW_KEY_W) || sostenida(GLFW_KEY_UP)) e.avance += 1.0f;
    if (sostenida(GLFW_KEY_S) || sostenida(GLFW_KEY_DOWN)) e.avance -= 1.0f;
    if (sostenida(GLFW_KEY_D) || sostenida(GLFW_KEY_RIGHT)) e.lateral += 1.0f;
    if (sostenida(GLFW_KEY_A) || sostenida(GLFW_KEY_LEFT)) e.lateral -= 1.0f;
    e.correr = sostenida(GLFW_KEY_LEFT_SHIFT) || sostenida(GLFW_KEY_RIGHT_SHIFT);
    e.agachar = sostenida(GLFW_KEY_LEFT_CONTROL) || sostenida(GLFW_KEY_C);
    e.interactuar = pulsada(GLFW_KEY_E);
    e.linterna = pulsada(GLFW_KEY_F);
    e.mapa = pulsada(GLFW_KEY_M);
    e.rociar = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    EstadoMouse& m = mouse();
    e.mouseX = m.dx; e.mouseY = m.dy;
    m.dx = m.dy = 0.0f;
    return e;
}
