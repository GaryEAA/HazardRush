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
    case PR_ESCRITORIO:
    {
        const glm::vec3 oscuro(0.19f, 0.20f, 0.23f);

        // Tablero de madera y cuatro patas.
        b.caja(0, 0.66f, 0, lx, 0.06f, lz, glm::vec3(0.93f), T.madera);
        for (float x : { -0.43f, 0.43f })
        {
            for (float z : { -0.39f, 0.39f })
                b.caja(x * lx, 0, z * lz, 0.06f, 0.66f, 0.06f, oscuro, T.metal);
        }

        // Monitor centrado a lo ancho, con la pantalla hacia la silla.
        const float zMonitor = -0.23f * lz;
        b.caja(0, 0.72f, zMonitor, 0.23f * lx, 0.025f, 0.25f * lz, oscuro, T.blanco);
        b.caja(0, 0.745f, zMonitor, 0.035f * lx, 0.10f, 0.05f, oscuro, T.blanco);
        b.caja(0, 0.84f, zMonitor, 0.40f * lx, 0.30f, 0.045f, oscuro, T.blanco);

        const glm::vec3 pantalla = energia
            ? glm::vec3(0.13f, 0.38f, 0.55f)
            : glm::vec3(0.05f);
        b.caja(0, 0.86f, zMonitor + 0.024f, 0.37f * lx, 0.26f, 0.008f, pantalla, T.blanco);

        // Teclado con tres filas de teclas.
        const float zTeclado = 0.20f * lz;
        b.caja(0, 0.72f, zTeclado, 0.34f * lx, 0.018f, 0.23f * lz, oscuro, T.blanco);
        for (int fila = -1; fila <= 1; ++fila)
        {
            const float zTeclas = zTeclado + static_cast<float>(fila) * 0.062f * lz;
            for (int tecla = 0; tecla < 10; ++tecla)
            {
                const float xTecla = (static_cast<float>(tecla) - 4.5f) * 0.031f * lx;
                b.caja(xTecla, 0.738f, zTeclas, 0.025f * lx, 0.006f, 0.048f * lz,
                    glm::vec3(0.64f), T.blanco);
            }
        }
        break;
    }
    case PR_SILLA:
    {
        const glm::vec3 tapiz(0.37f, 0.45f, 0.62f);
        const glm::vec3 estructura(0.25f);

        // Patas, asiento y respaldo.
        for (float x : { -0.37f, 0.37f })
        {
            for (float z : { -0.37f, 0.37f })
                b.caja(x * lx, 0, z * lz, 0.09f * lx, 0.40f, 0.09f * lz, estructura, T.metal);
        }
        b.caja(0, 0.40f, 0, 0.92f * lx, 0.07f, 0.92f * lz, tapiz, T.tela);

        for (float x : { -0.34f, 0.34f })
            b.caja(x * lx, 0.47f, 0.37f * lz, 0.09f * lx, 0.35f, 0.09f * lz, estructura, T.metal);

        b.caja(0, 0.65f, 0.37f * lz, 0.88f * lx, 0.26f, 0.15f * lz, tapiz, T.tela);
        break;
    }
    case PR_ESTANTE:
    {
        const glm::vec3 madera(0.88f, 0.79f, 0.69f);

        // Laterales, fondo y repisas.
        b.caja(-0.46f * lx, 0, 0, 0.08f * lx, 1.65f, lz, madera, T.madera);
        b.caja(0.46f * lx, 0, 0, 0.08f * lx, 1.65f, lz, madera, T.madera);
        b.caja(0, 0, -0.46f * lz, 0.84f * lx, 1.65f, 0.08f * lz, madera, T.madera);

        for (float y : { 0.08f, 0.47f, 0.86f, 1.25f, 1.59f })
            b.caja(0, y, 0.04f * lz, 0.84f * lx, 0.06f, 0.92f * lz, madera, T.madera);
        break;
    }
    case PR_ARCHIVADOR:
    {
        const glm::vec3 cuerpo(0.24f, 0.29f, 0.34f);
        const glm::vec3 azul(0.38f, 0.58f, 0.74f);
        const glm::vec3 plata(0.88f, 0.91f, 0.94f);
        const glm::vec3 etiqueta(0.98f, 0.85f, 0.58f);

        b.caja(0, 0, 0, 0.88f * lx, 0.05f, 0.80f * lz, cuerpo, T.metal);
        b.caja(0, 0.05f, 0, lx, 1.02f, 0.84f * lz, cuerpo, T.metal);
        b.caja(0, 1.07f, 0, lx, 0.035f, lz, plata, T.metal);

        // Cajones en ambas caras para las oficinas a cada lado del pasillo.
        for (float lado : { -1.0f, 1.0f })
        {
            for (int cajon = 0; cajon < 3; ++cajon)
            {
                const float y = 0.10f + static_cast<float>(cajon) * 0.32f;
                b.caja(0, y, lado * 0.44f * lz, 0.90f * lx, 0.28f, 0.06f * lz,
                    azul, T.blanco);
                b.caja(0, y + 0.15f, lado * 0.48f * lz, 0.44f * lx, 0.04f, 0.04f * lz,
                    plata, T.blanco);
                b.caja(0, y + 0.07f, lado * 0.475f * lz, 0.28f * lx, 0.04f, 0.015f * lz,
                    etiqueta, T.blanco);
            }
        }
        break;
    }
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