#pragma once

#include "Edificio.h"

struct SistemaHumo
{
    std::vector<std::vector<float>> d;
    const Edificio* e = nullptr;
    float tiempoMax = 0.0f;

    void iniciar(const Edificio& ed)
    {
        e = &ed;
        d.assign(ed.nPisos, std::vector<float>(ed.W * ed.D, 0.0f));
    }

    float en(int p, int x, int z) const
    {
        if (!e->dentro(x, z) || p < 0 || p >= e->nPisos) return 0.0f;
        return d[p][e->idx(x, z)];
    }

    // profundidad de la capa (m) en una posicion cualquiera (bilineal por celdas)
    float densidadEn(int p, float x, float z) const
    {
        int xi = (int)std::floor(x), zi = (int)std::floor(z);
        return en(p, xi, zi);
    }

    static float profundidad(float dens) { return dens * 2.9f; }

    void agregar(int p, int x, int z, float cantidad)
    {
        if (!e->dentro(x, z)) return;
        float& v = d[p][e->idx(x, z)];
        v = std::min(1.0f, v + cantidad);
    }

    void actualizar(float dt)
    {
        for (auto& piso : d) for (float& v : piso) v = std::max(0.0f, v - 0.0012f * dt);
    }
};
