#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <memory>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"

const float PI = 3.14159265359f;

const int MODO_OBJETO = 0;
const int MODO_SIN_LUZ = 3;
const int MODO_HUD = 4;
const int MODO_TRANSLUCIDO = 5;
const int MODO_EMISIVO = 6;
const int MODO_BILLBOARD = 7;
const int MAX_LUCES = 12;

struct Malla3D
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
};

struct ObjetoGL
{
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;
    int cantidad = 0;
    GLenum primitiva = GL_TRIANGLES;
};

inline float limitar(float v, float minimo, float maximo)
{
    return v < minimo ? minimo : (v > maximo ? maximo : v);
}

inline float suave(float a, float b, float x)
{
    float t = limitar((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float mezclar(float a, float b, float t)
{
    return a + (b - a) * t;
}

struct Azar
{
    uint32_t s;
    explicit Azar(uint32_t semilla = 12345u) : s(semilla ? semilla : 1u) {}
    float siguiente()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (s & 0xFFFFFF) / 16777216.0f;
    }
    float rango(float a, float b) { return a + (b - a) * siguiente(); }
    int entero(int n) { return std::min((int)(siguiente() * n), n - 1); }
};

struct Pantalla2D
{
    int ancho = 1280;
    int alto = 720;
};

inline Pantalla2D& pantalla2D()
{
    static Pantalla2D p;
    return p;
}

struct Dificultad
{
    int fuego = 1;
    int bloqueo = 1;
    int visibilidad = 1;
};

inline const char* nombreFuego(int n)
{
    const char* v[3] = { "Lenta", "Normal", "Rapida" };
    return v[n <= 0 ? 0 : (n >= 2 ? 2 : 1)];
}

inline const char* nombreBloqueo(int n)
{
    const char* v[3] = { "Ninguna", "Algunas", "Muchas" };
    return v[n <= 0 ? 0 : (n >= 2 ? 2 : 1)];
}

inline const char* nombreVisibilidad(int n)
{
    const char* v[3] = { "Buena", "Reducida", "Casi nula" };
    return v[n <= 0 ? 0 : (n >= 2 ? 2 : 1)];
}

enum ModoApp
{
    APP_MENU, APP_DIFICULTAD, APP_JUEGO, APP_RESULTADO
};

enum EstadoJuego
{
    JUGANDO, GANADO, PERDIDO
};

struct Entradas
{
    float avance = 0.0f;      // W/S
    float lateral = 0.0f;     // A/D
    bool correr = false;
    bool agachar = false;
    bool interactuar = false; // E (un solo frame)
    bool linterna = false;    // F (un solo frame)
    bool mapa = false;        // M (un solo frame)
    bool rociar = false;      // clic izquierdo sostenido
    float mouseX = 0.0f;      // desplazamiento acumulado del mouse
    float mouseY = 0.0f;
};

struct Resultado
{
    bool gano = false;
    float tiempo = 0.0f;
    float salud = 0.0f;
    int puertasCerradas = 0;
    int fuegosApagados = 0;
    int pisosBajados = 0;
    std::string salida;
    std::string causa;
    std::string consejo;
    int puntaje = 0;
    char nota = 'D';
};

struct LuzPuntual
{
    glm::vec3 pos = glm::vec3(0.0f);
    glm::vec3 color = glm::vec3(1.0f);
    float atenuacion = 0.05f; // mayor = luz mas corta
};

struct Ambiente
{
    glm::vec3 fondo = glm::vec3(0.02f, 0.02f, 0.03f);
    glm::vec3 niebla = glm::vec3(0.03f, 0.03f, 0.035f);
    float nieblaK = 0.02f;
    glm::vec3 centroNiebla = glm::vec3(0.0f);
    glm::vec3 luzDir = glm::normalize(glm::vec3(0.3f, 0.9f, 0.2f));
    float luzDirFuerza = 0.0f;
    float ambiente = 0.12f;
    std::vector<LuzPuntual> luces;
    // linterna (spot)
    bool linterna = false;
    glm::vec3 linternaPos = glm::vec3(0.0f);
    glm::vec3 linternaDir = glm::vec3(0.0f, 0.0f, -1.0f);
    float humoJugador = 0.0f; // 0...1 densidad que respira o ve el jugador
    float dano = 0.0f;        // 0...1 viñeta roja
};
