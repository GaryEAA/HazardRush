#pragma once

#include "Edificio.h"
#include "../Camera.hpp"

struct Jugador
{
    glm::vec3 pos = glm::vec3(0.0f);      // pies
    float ojos = 1.62f;                   // altura actual de los ojos
    float salud = 100.0f;
    float resistencia = 100.0f;
    bool agachado = false;
    bool corriendo = false;
    bool linterna = false;
    float bateria = 100.0f;
    bool tieneExtintor = false;
    float cargaExtintor = 0.0f;
    float pasos = 0.0f;                   // fase del balanceo de la camara
    float vel = 0.0f;
    int piso = 0;
    int puertasCerradas = 0;
    float tiempoRespiracion = 0.0f;

    float alturaOjos() const { return ojos; }
};

// --- geometria de escalera
struct LocalNucleo { bool dentro; float u, v; };

inline LocalNucleo aLocal(const Nucleo& n, float x, float z)
{
    float u = x - (float)n.x0;
    float v = n.lado * (z - (float)n.zBorde);
    return { u >= 0.0f && u <= NUC_ANCHO && v >= 0.0f && v <= NUC_PROF, u, v };
}

inline float alturaTramoIzq(float v) { return ESC_SUBE * (v - ESC_ENTRADA) / ESC_TRAMO; }
inline float alturaTramoDer(float v) { return ESC_SUBE + ESC_SUBE * (ESC_ENTRADA + ESC_TRAMO - v) / ESC_TRAMO; }

// Altura de suelo caminable en (x,z) para un jugador cuyos pies estan en y. Devuelve false si no hay suelo.
inline bool alturaSuelo(const Edificio& e, float x, float z, float y, float& salida)
{
    if (x < -0.4f || z < -0.4f || x > e.W + 0.4f || z > e.D + 0.4f)
    {
        salida = 0.0f;
        return true;
    }

    for (const Nucleo& n : e.nucleos)
    {
        LocalNucleo l = aLocal(n, x, z);
        if (!l.dentro) continue;

        float mejor = y;
        float mejorScore = 1e9f;
        bool hay = false;

        for (int k = 0; k < e.nPisos; k++)
        {
            float yk = k * ALTO_PISO;
            float s = yk;
            bool valida = false;

            if (l.v < ESC_ENTRADA)
            {
                s = yk;
                valida = true;
            }
            else if (k <= e.nPisos - 2)
            {
                if (l.v < ESC_ENTRADA + ESC_TRAMO)
                {
                    if (l.u <= 1.95f) { s = yk + alturaTramoIzq(l.v); valida = true; }
                    else if (l.u >= 2.05f) { s = yk + alturaTramoDer(l.v); valida = true; }
                    else { s = yk + ESC_SUBE * 0.5f; valida = true; }
                }
                else if (l.v <= 6.95f)
                {
                    s = yk + ESC_SUBE;
                    valida = true;
                }
            }
            else
            {
                if (l.v < ESC_ENTRADA + ESC_TRAMO && l.u >= 2.05f)
                {
                    s = yk + alturaTramoDer(l.v) - ESC_SUBE;
                    valida = true;
                }
                else
                {
                    s = yk;
                    valida = true;
                }
            }

            if (!valida) continue;

            float diff = s - y;
            if (diff > 0.85f) continue;
            if (diff < -2.2f) continue;

            float score = std::fabs(diff);
            if (score < mejorScore)
            {
                mejorScore = score;
                mejor = s;
                hay = true;
            }
        }

        if (hay)
        {
            salida = mejor;
            return true;
        }
    }

    int k = (int)std::floor(y / ALTO_PISO + 0.5f);
    k = std::max(0, std::min(e.nPisos - 1, k));
    salida = k * ALTO_PISO;
    return true;
}

// --- colision circulo vs AABB
inline bool empujar(glm::vec2& p, float r, const Colisionador& c)
{
    float cx = std::max(c.x0, std::min(p.x, c.x1));
    float cz = std::max(c.z0, std::min(p.y, c.z1));
    float dx = p.x - cx, dz = p.y - cz;
    float d2 = dx * dx + dz * dz;
    if (d2 >= r * r) return false;
    if (d2 > 1e-8f)
    {
        float d = std::sqrt(d2), k = (r - d) / d;
        p.x += dx * k; p.y += dz * k;
    }
    else
    {
        // centro dentro de la caja: sacar por el lado mas cercano
        float izq = p.x - c.x0, der = c.x1 - p.x, arr = p.y - c.z0, aba = c.z1 - p.y;
        float m = std::min(std::min(izq, der), std::min(arr, aba));
        if (m == izq) p.x = c.x0 - r; else if (m == der) p.x = c.x1 + r;
        else if (m == arr) p.y = c.z0 - r; else p.y = c.z1 + r;
    }
    return true;
}

inline Colisionador cajaProp(const Prop& pr)
{
    float hx = pr.tam.x * 0.5f * 0.92f, hz = pr.tam.y * 0.5f * 0.92f;
    return { pr.pos.x - hx, pr.pos.z - hz, pr.pos.x + hx, pr.pos.z + hz };
}

inline Colisionador cajaPuerta(const Puerta& pu)
{
    float g = 0.06f;
    if (pu.horizontal) return { (float)pu.i, pu.j - g, (float)(pu.i + pu.ancho), pu.j + g };
    return { pu.i - g, (float)pu.j, pu.i + g, (float)(pu.j + pu.ancho) };
}

    struct Fisica
    {
        // intenta mover; devuelve true si se movio. Abre puertas si se empuja contra ellas.
        static bool mover(Edificio& e, Jugador& j, glm::vec2 delta, float radio, std::vector<int>* puertasTocadas = nullptr)
        {
            int p = (int)std::floor(j.pos.y / ALTO_PISO + 0.5f);
            p = std::max(0, std::min(e.nPisos - 1, p));
            Piso& pi = e.pisos[p];
            glm::vec2 q(j.pos.x + delta.x, j.pos.z + delta.y);
            for (int it = 0; it < 3; it++)
            {
                for (const Colisionador& c : pi.muros)
                    if (q.x > c.x0 - radio - 0.1f && q.x < c.x1 + radio + 0.1f && q.y > c.z0 - radio - 0.1f && q.y < c.z1 + radio + 0.1f)
                        empujar(q, radio, c);
                for (const Prop& pr : pi.props)
                {
                    if (!pr.solido || pr.estado == 2) continue;
                    if (std::fabs(pr.pos.x - q.x) > 2.5f || std::fabs(pr.pos.z - q.y) > 2.5f) continue;
                    empujar(q, radio, cajaProp(pr));
                }
                for (size_t id = 0; id < e.puertas.size(); id++)
                {
                    const Puerta& pu = e.puertas[id];
                    if (pu.piso != p || pu.tipo == P_ARCO) continue;
                    if (pu.abierta > 0.72f || pu.quemada) continue;
                    Colisionador c = cajaPuerta(pu);
                    if (empujar(q, radio, c) && puertasTocadas) puertasTocadas->push_back((int)id);
                }
                for (const Nucleo& n : e.nucleos)
                {
                    glm::vec2 a = n.aMundo(1.85f, ESC_ENTRADA), b = n.aMundo(2.15f, ESC_ENTRADA + ESC_TRAMO);
                    Colisionador c = { std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x), std::max(a.y, b.y) };
                    empujar(q, radio, c);

                    if (p == e.nPisos - 1)
                    {
                        glm::vec2 va = n.aMundo(0.0f, ESC_ENTRADA), vb = n.aMundo(1.95f, ESC_ENTRADA + 0.15f);
                        Colisionador baranda = { std::min(va.x, vb.x), std::min(va.y, vb.y), std::max(va.x, vb.x), std::max(va.y, vb.y) };
                        empujar(q, radio, baranda);
                    }

                    if (p == 0)
                    {
                        glm::vec2 ba = n.aMundo(2.05f, ESC_ENTRADA), bb = n.aMundo(NUC_ANCHO, ESC_ENTRADA + 0.15f);
                        Colisionador barandaPB = { std::min(ba.x, bb.x), std::min(ba.y, bb.y), std::max(ba.x, bb.x), std::max(ba.y, bb.y) };
                        empujar(q, radio, barandaPB);
                    }
                }
            }
            float h;
            if (!alturaSuelo(e, q.x, q.y, j.pos.y, h)) return false;
            j.pos.x = q.x;
            j.pos.z = q.y;
            j.pos.y = h;
            j.piso = std::max(0, std::min(e.nPisos - 1, (int)std::floor(j.pos.y / ALTO_PISO + 0.05f)));
            return true;
        }
    };
