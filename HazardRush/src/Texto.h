#pragma once
#include "Contratos.h"
#include "Geometria.h"
#include "stb_easy_font.h"

struct MotorTexto
{
    unsigned int vao = 0, vbo = 0, ebo = 0;
};

inline MotorTexto& motorTexto()
{
    static MotorTexto m;
    return m;
}

inline void iniciarTexto()
{
    MotorTexto& m = motorTexto();
    const int maxCuadros = 4096;
    std::vector<unsigned int> idx;
    idx.reserve(maxCuadros * 6);
    for (unsigned int q = 0; q < (unsigned int)maxCuadros; q++)
        idx.insert(idx.end(), { q * 4, q * 4 + 1, q * 4 + 2, q * 4, q * 4 + 2, q * 4 + 3 });

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glGenBuffers(1, &m.ebo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, maxCuadros * 4 * FLOATS_POR_VERTICE * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);

    int paso = FLOATS_POR_VERTICE * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, paso, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, paso, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, paso, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, paso, (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glBindVertexArray(0);
}

inline float anchoTexto(const std::string& texto, float escala)
{
    return (float)stb_easy_font_width((char*)texto.c_str()) * escala;
}

inline float altoTexto(const std::string& texto, float escala)
{
    return (float)stb_easy_font_height((char*)texto.c_str()) * escala;
}

inline void textoPlano(Shader& s, const std::string& texto, float xpx, float ypx, float escala, glm::vec3 color, float alfa)
{
    static char buffer[65536];
    unsigned char col[4] = { 255, 255, 255, 255 };
    int cuadros = stb_easy_font_print(0.0f, 0.0f, (char*)texto.c_str(), col, buffer, sizeof(buffer));
    if (cuadros <= 0)
        return;
    cuadros = std::min(cuadros, 4096);

    const Pantalla2D& p = pantalla2D();
    std::vector<float> v;
    v.reserve((size_t)cuadros * 4 * FLOATS_POR_VERTICE);
    for (int i = 0; i < cuadros * 4; i++)
    {
        const float* f = (const float*)(buffer + i * 16);
        float px = xpx + f[0] * escala;
        float py = ypx + f[1] * escala;
        float nx = px / p.ancho * 2.0f - 1.0f;
        float ny = 1.0f - py / p.alto * 2.0f;
        v.insert(v.end(), { nx, ny, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f });
    }

    MotorTexto& m = motorTexto();
    s.setInt("modo", MODO_HUD);
    s.setVec3("colorBase", color);
    s.setFloat("alfa", alfa);
    s.setMat4("model", glm::mat4(1.0f));
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, v.size() * sizeof(float), v.data());
    glDrawElements(GL_TRIANGLES, cuadros * 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

inline void dibujarTexto(Shader& s, const std::string& texto, float x, float y, float escala, glm::vec3 color = glm::vec3(1.0f),
    float alfa = 1.0f, bool centrado = false, bool sombra = true)
{
    const Pantalla2D& p = pantalla2D();
    float xpx = (x * 0.5f + 0.5f) * p.ancho;
    float ypx = (0.5f - y * 0.5f) * p.alto;
    if (centrado)
        xpx -= anchoTexto(texto, escala) * 0.5f;
    if (sombra)
        textoPlano(s, texto, xpx + escala, ypx + escala, escala, glm::vec3(0.0f), alfa * 0.85f);
    textoPlano(s, texto, xpx, ypx, escala, color, alfa);
}
