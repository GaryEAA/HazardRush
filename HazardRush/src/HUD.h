#pragma once
#include "Contratos.h"
#include "Geometria.h"
#include "Texto.h"

static ObjetoGL hudQuad;

inline void iniciarHUD()
{
    hudQuad = subirMalla(generarQuad(), GL_TRIANGLES);
}

inline void empezarHUD(Shader& shader)
{
    shader.use();
    glDisable(GL_DEPTH_TEST);
    shader.setInt("modo", MODO_HUD);
    shader.setMat4("projection", glm::mat4(1.0f));
    shader.setMat4("view", glm::mat4(1.0f));
}

inline void terminarHUD()
{
    glEnable(GL_DEPTH_TEST);
}

inline void rectangulo(Shader& shader, float x, float y, float w, float h, glm::vec3 color, float alfa = 1.0f)
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    m = glm::scale(m, glm::vec3(w, h, 1.0f));
    shader.setInt("modo", MODO_HUD);
    shader.setMat4("model", m);
    shader.setVec3("colorBase", color);
    shader.setFloat("alfa", alfa);
    dibujarObjeto(hudQuad);
}

inline void rectanguloPx(Shader& shader, float xpx, float ypx, float wpx, float hpx, glm::vec3 color, float alfa = 1.0f)
{
    const Pantalla2D& p = pantalla2D();
    float x = xpx / p.ancho * 2.0f - 1.0f;
    float y = 1.0f - (ypx + hpx) / p.alto * 2.0f;
    rectangulo(shader, x, y, wpx / p.ancho * 2.0f, hpx / p.alto * 2.0f, color, alfa);
}

inline void barra(Shader& shader, float x, float y, float w, float h, float relleno, glm::vec3 color)
{
    rectangulo(shader, x - 0.004f, y - 0.007f, w + 0.008f, h + 0.014f, glm::vec3(0.05f), 0.75f);
    rectangulo(shader, x, y, w, h, glm::vec3(0.22f), 0.9f);
    rectangulo(shader, x, y, w * limitar(relleno, 0.0f, 1.0f), h, color, 1.0f);
}
