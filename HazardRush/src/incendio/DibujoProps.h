#pragma once

#include "Edificio.h"
#include "../Render.h"

struct Pincel
{
    Shader& s; const Recursos& r; glm::mat4 base; float quemado; float t; bool luz;
    // caja local: centro (cx,cz), base y0, tamano
    void caja(float cx, float y0, float cz, float sx, float sy, float sz, glm::vec3 col, unsigned int tex,
        float espec = 0.1f, float brillo = 16.0f, float emision = 0.0f) const
    {
        glm::mat4 m = glm::translate(base, glm::vec3(cx, y0, cz));
        m = glm::scale(m, glm::vec3(sx, sy, sz));
        glm::vec3 c = col * (1.0f - 0.88f * quemado);
        pintar(s, r.cubo, m, c, tex, espec * (1.0f - quemado), brillo, emision, 1.0f);
    }
    void cil(float cx, float y0, float cz, float rad, float alto, glm::vec3 col, unsigned int tex,
        float espec = 0.2f, float brillo = 24.0f, float emision = 0.0f) const
    {
        glm::mat4 m = glm::translate(base, glm::vec3(cx, y0, cz));
        m = glm::scale(m, glm::vec3(rad, alto, rad));
        glm::vec3 c = col * (1.0f - 0.88f * quemado);
        pintar(s, r.cilindro, m, c, tex, espec, brillo, emision, 1.0f);
    }
    void esfera(float cx, float cy, float cz, float rad, glm::vec3 col, unsigned int tex, float espec = 0.05f) const
    {
        glm::mat4 m = glm::translate(base, glm::vec3(cx, cy, cz));
        m = glm::scale(m, glm::vec3(rad));
        glm::vec3 c = col * (1.0f - 0.88f * quemado);
        pintar(s, r.esfera, m, c, tex, espec, 10.0f, 0.0f, 1.0f);
    }
    void luzE(float cx, float y0, float cz, float sx, float sy, float sz, glm::vec3 col, float fuerza) const
    {
        s.setInt("modo", MODO_EMISIVO);
        glm::mat4 m = glm::translate(base, glm::vec3(cx, y0, cz));
        m = glm::scale(m, glm::vec3(sx, sy, sz));
        pintar(s, r.cubo, m, col, r.tex.blanco, 0, 1, fuerza, 1.0f);
        s.setInt("modo", MODO_OBJETO);
    }
};

inline glm::vec3 colorAzar(uint32_t semilla, int k)
{
    Azar a(semilla * 2654435761u + k * 97u + 3u);
    return glm::vec3(a.rango(0.25f, 0.9f), a.rango(0.25f, 0.9f), a.rango(0.25f, 0.9f));
}

inline void dibujarProp(Shader& s, const Recursos& r, const Prop& pr, float t, bool energia)
{
    if (pr.estado == 3) return;   // tomado por el jugador
    float quemado = 0.0f;
    if (pr.inflamable)
    {
        if (pr.estado == 2) quemado = 1.0f;
        else if (pr.combIni > 0.0f) quemado = limitar(1.0f - pr.comb / pr.combIni, 0.0f, 1.0f) * 0.9f;
        quemado = std::max(quemado, limitar(pr.calor / std::max(pr.ignicion, 0.1f), 0.0f, 1.0f) * 0.35f);
    }
    float y0 = pr.piso * ALTO_PISO;
    glm::mat4 base = glm::translate(glm::mat4(1.0f), glm::vec3(pr.pos.x, y0, pr.pos.z));
    base = glm::rotate(base, pr.rot * PI * 0.5f, glm::vec3(0, 1, 0));
    bool impar = pr.rot % 2 == 1;
    float lx = impar ? pr.tam.y : pr.tam.x, lz = impar ? pr.tam.x : pr.tam.y;
    Pincel b{ s, r, base, quemado, t, energia };
    s.setInt("modo", MODO_OBJETO);
    const Texturas& T = r.tex;

    if (pr.estado == 2)   // restos carbonizados
    {
        b.caja(0, 0, 0, lx * 0.9f, 0.14f, lz * 0.9f, glm::vec3(0.5f), T.escombro, 0.0f, 4.0f, 0.0f);
        b.s.setInt("modo", MODO_OBJETO);
        // brasas
        b.luzE(0.1f * lx, 0.12f, 0.0f, 0.12f, 0.03f, 0.1f, glm::vec3(1.0f, 0.25f, 0.05f), 1.6f + 0.6f * std::sin(t * 3.0f + pr.semilla));
        return;
    }

    switch (pr.tipo)
    {
    default:
        b.caja(0, 0, 0, lx, (pr.tipo == PR_COLUMNA ? ALTO_LIBRE : 0.9f), lz, glm::vec3(0.55f), T.metal);
    }
}

// --- puertas
inline void dibujarPuerta(Shader& s, const Recursos& r, const Puerta& pu, float t)
{
    (void)t;
    if (pu.tipo == P_ARCO || pu.quemada) return;

    float y0 = pu.piso * ALTO_PISO;
    float largo = pu.ancho - 0.06f; 
    float alto = 2.08f;
    float grosor = 0.05f;

    float apertura = limitar((float)pu.abierta, 0.0f, 1.0f);
    float angulo = glm::radians(90.0f) * apertura;

    glm::vec3 bisagra;   
    glm::vec3 centro;   
    glm::vec3 escala;

    if (pu.horizontal)   
    {
        bisagra = glm::vec3(pu.i + 0.03f, y0, (float)pu.j);
        centro = glm::vec3(largo * 0.5f, 0.0f, 0.0f);
        escala = glm::vec3(largo, alto, grosor);
    }
    else                 
    {
        bisagra = glm::vec3((float)pu.i, y0, pu.j + 0.03f);
        centro = glm::vec3(0.0f, 0.0f, largo * 0.5f);
        escala = glm::vec3(grosor, alto, largo);
    }

    glm::mat4 m = glm::translate(glm::mat4(1.0f), bisagra);   
    m = glm::rotate(m, angulo, glm::vec3(0, 1, 0));          
    m = glm::translate(m, centro);                            
    m = glm::scale(m, escala);                                

    s.setInt("modo", MODO_OBJETO);
    unsigned int tex = pu.tipo == P_OFICINA ? r.tex.puerta : r.tex.metal;
    pintar(s, r.cubo, m, glm::vec3(0.8f), tex, 0.2f, 30.0f, 0.0f, 1.0f);
}

// --- carteles
inline void dibujarCartel(Shader& s, const Recursos& r, const Cartel& c)
{
    glm::vec3 up(0, 1, 0), n = glm::normalize(c.normal);
    glm::vec3 der = glm::normalize(glm::cross(up, n));
    glm::mat4 M(1.0f);
    M[0] = glm::vec4(der, 0); M[1] = glm::vec4(up, 0); M[2] = glm::vec4(n, 0);
    M[3] = glm::vec4(c.pos.x, c.piso * ALTO_PISO + c.elevacion, c.pos.z, 1.0f);
    M = glm::scale(M, glm::vec3(c.ancho, c.alto, 1.0f));
    M = glm::translate(M, glm::vec3(-0.5f, -0.5f, 0.0f));
    unsigned int tex = texturaCartel(c.textura);
    if (c.emisivo)
    {
        s.setInt("modo", MODO_EMISIVO);
        pintar(s, r.quad, M, glm::vec3(1.0f), tex, 0, 1, 1.25f, 1.0f);
        s.setInt("modo", MODO_OBJETO);
    }
    else
    {
        s.setInt("modo", MODO_OBJETO);
        pintar(s, r.quad, M, glm::vec3(1.0f), tex, 0.1f, 10.0f, 0.0f, 1.0f);
    }
}

// --- lamparas (solo el modelo, porque la luz real la reparte Incendio.h)
inline void dibujarLampara(Shader& s, const Recursos& r, const Lampara& l, bool energia, float t)
{
    glm::mat4 m(1.0f);
    s.setInt("modo", MODO_EMISIVO);
    if (l.tipo == 0)
    {
        m = glm::translate(m, glm::vec3(l.pos.x, l.piso * ALTO_PISO + l.pos.y, l.pos.z));
        m = glm::scale(m, glm::vec3(1.1f, 0.04f, 0.35f));
        glm::vec3 c = energia ? glm::vec3(1.0f, 0.97f, 0.88f) : glm::vec3(0.15f);
        pintar(s, r.cubo, m, c, r.tex.blanco, 0, 1, energia ? 2.2f : 0.1f, 1.0f);
    }
    else if (l.tipo == 1)
    {
        m = glm::translate(m, glm::vec3(l.pos.x, l.piso * ALTO_PISO + l.pos.y, l.pos.z));
        m = glm::scale(m, glm::vec3(0.22f, 0.12f, 0.08f));
        glm::vec3 c = energia ? glm::vec3(0.4f) : glm::vec3(1.0f, 0.95f, 0.8f);
        pintar(s, r.cubo, m, c, r.tex.blanco, 0, 1, energia ? 0.2f : 2.5f, 1.0f);
    }
    else
    {
        float p = 0.5f + 0.5f * std::sin(t * 7.0f);
        m = glm::translate(m, glm::vec3(l.pos.x, l.piso * ALTO_PISO + l.pos.y, l.pos.z));
        m = glm::scale(m, glm::vec3(0.16f, 0.16f, 0.16f));
        pintar(s, r.cubo, m, glm::vec3(1.0f, 0.05f, 0.03f), r.tex.blanco, 0, 1, 0.3f + 2.5f * p, 1.0f);
    }
    s.setInt("modo", MODO_OBJETO);
}
