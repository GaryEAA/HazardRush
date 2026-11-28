#pragma once

#include "Edificio.h"

const float HUMO_DIFUSION = 0.65f;
const float HUMO_ESCAPE = 0.35f;
const float HUMO_SUBIDA = 0.25f;
const float HUMO_DISIPACION = 0.0012f;
const float HUMO_DT_MAX = 0.2f;

struct SistemaHumo
{
    std::vector<std::vector<float>> d;
    const Edificio* e = nullptr;
    float tiempoMax = 0.0f;

    void iniciar(const Edificio& ed)
    {
        e = &ed;
        d.assign(ed.nPisos, std::vector<float>(ed.W * ed.D, 0.0f));
        cambio.assign(ed.W * ed.D, 0.0f);
    }

    float en(int p, int x, int z) const
    {
        if (!e->dentro(x, z) || p < 0 || p >= e->nPisos) return 0.0f;
        return d[p][e->idx(x, z)];
    }

    // profundidad de la capa (m) en una posicion cualquiera (bilineal por celdas)
    float densidadEn(int p, float x, float z) const
    {
        float fx = x - 0.5f, fz = z - 0.5f;
        int x0 = (int)std::floor(fx), z0 = (int)std::floor(fz);
        float tx = fx - x0, tz = fz - z0;
        float a = en(p, x0, z0), b = en(p, x0 + 1, z0);
        float c = en(p, x0, z0 + 1), f = en(p, x0 + 1, z0 + 1);
        return (a * (1 - tx) + b * tx) * (1 - tz) + (c * (1 - tx) + f * tx) * tz;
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
        while (dt > 0.0f)
        {
            float paso = std::min(dt, HUMO_DT_MAX);
            pasoSimulacion(paso);
            dt -= paso;
        }
    }

private:
    std::vector<float> cambio;

    float pasoEntreCeldas(int p, int x, int z, int dir) const
    {
        float paso = e->pasoHumo(p, x, z, dir);
        return paso * paso;
    }

    bool esInterior(int p, int x, int z) const
    {
        return e->dentro(x, z) && e->pisos[p].tipo[e->idx(x, z)] != C_VACIO;
    }

    void pasoSimulacion(float dt)
    {
        for (int p = 0; p < e->nPisos; p++)
        {
            difundirPiso(p, dt);
            subirPorEscaleras(p, dt);
        }
        for (auto& piso : d)
            for (float& v : piso)
                v = std::max(0.0f, v - HUMO_DISIPACION * dt);
    }

    void difundirPiso(int p, float dt)
    {
        std::vector<float>& D = d[p];
        std::fill(cambio.begin(), cambio.end(), 0.0f);

        for (int z = 0; z < e->D; z++)
            for (int x = 0; x < e->W; x++)
            {
                if (!esInterior(p, x, z)) continue;
                int a = e->idx(x, z);

                const int dirs[2] = { 0, 2 };
                for (int k : dirs)
                {
                    int nx = x + (k == 0 ? 1 : 0), nz = z + (k == 2 ? 1 : 0);
                    float paso = pasoEntreCeldas(p, x, z, k);
                    if (paso <= 0.0f) continue;
                    if (!esInterior(p, nx, nz)) continue;
                    int b = e->idx(nx, nz);
                    float flujo = HUMO_DIFUSION * paso * (D[a] - D[b]) * dt;
                    cambio[a] -= flujo;
                    cambio[b] += flujo;
                }

                for (int k = 0; k < 4; k++)
                {
                    int nx = x + (k == 0 ? 1 : (k == 1 ? -1 : 0));
                    int nz = z + (k == 2 ? 1 : (k == 3 ? -1 : 0));
                    if (esInterior(p, nx, nz)) continue;
                    const Puerta* pu = e->puertaEn(p, x, z, k);
                    if (!pu || pu->tipo != P_SALIDA) continue;
                    cambio[a] -= HUMO_ESCAPE * pasoEntreCeldas(p, x, z, k) * D[a] * dt;
                }
            }

        for (int c = 0; c < e->W * e->D; c++)
            D[c] = limitar(D[c] + cambio[c], 0.0f, 1.0f);
    }

    void subirPorEscaleras(int p, float dt)
    {
        if (p + 1 >= e->nPisos) return;
        for (int c = 0; c < e->W * e->D; c++)
        {
            if (e->pisos[p].tipo[c] != C_NUCLEO || e->pisos[p + 1].tipo[c] != C_NUCLEO) continue;
            float& abajo = d[p][c];
            float& arriba = d[p + 1][c];
            float sube = std::min(abajo, HUMO_SUBIDA * abajo * (1.0f - arriba) * dt);
            abajo -= sube;
            arriba = std::min(1.0f, arriba + sube);
        }
    }
};