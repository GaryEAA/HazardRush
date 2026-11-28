#pragma once

#include "Humo.h"

const float FUEGO_ALCANCE = 4.0f;
const float FLASHOVER_HUMO = 0.45f;
const float FLASHOVER_FUEGO = 0.5f;

struct SistemaFuego
{
    Edificio* e = nullptr;
    float velocidad = 1.0f;
    float factorHumo = 1.0f;     // visibilidad: 1.0 / 1.5 / 2.2
    float kCalor = 0.22f, kConsumo = 0.35f;
    int ardiendo = 0;
    std::vector<float> intensZona;   // suma de intensidades por zona

    void iniciar(Edificio& ed, float vel)
    {
        e = &ed; velocidad = vel;
        intensZona.assign(ed.zonas.size(), 0.0f);
    }

    // ---- linea de vista entre dos puntos en planta (no cruza muros ni puertas cerradas)
    bool lineaLibre(int p, float x0, float z0, float x1, float z1) const
    {
        float dx = x1 - x0, dz = z1 - z0;
        float L = std::sqrt(dx * dx + dz * dz);
        int n = std::max(1, (int)(L / 0.4f));
        int cx = (int)std::floor(x0), cz = (int)std::floor(z0);
        for (int k = 1; k <= n; k++)
        {
            float t = (float)k / n;
            int nx = (int)std::floor(x0 + dx * t), nz = (int)std::floor(z0 + dz * t);
            while (cx != nx || cz != nz)
            {
                int sx = nx > cx ? 1 : (nx < cx ? -1 : 0);
                int sz = nz > cz ? 1 : (nz < cz ? -1 : 0);
                // primero en x y luego z (o al reves) : vale cualquiera que sea libre
                bool ok = false;
                if (sx != 0 && e->dentro(cx + sx, cz) && e->pasoHumo(p, cx, cz, sx > 0 ? 0 : 1) > 0.5f) { cx += sx; ok = true; }
                else if (sz != 0 && e->dentro(cx, cz + sz) && e->pasoHumo(p, cx, cz, sz > 0 ? 2 : 3) > 0.5f) { cz += sz; ok = true; }
                if (!ok) return false;
            }
        }
        return true;
    }

    void encender(Prop& pr, float intens = 0.15f)
    {
        pr.estado = 1; pr.intens = intens; pr.calor = std::max(pr.calor, pr.ignicion);
    }

    void actualizar(float dt, SistemaHumo& humo)
    {
        Edificio& E = *e;
        std::fill(intensZona.begin(), intensZona.end(), 0.0f);
        ardiendo = 0;
        for (int p = 0; p < E.nPisos; p++)
            for (const Prop& pr : E.pisos[p].props)
                if (pr.estado == 1 && pr.zona >= 0) { intensZona[pr.zona] += pr.intens; ardiendo++; }
        for (const Puerta& pu : E.puertas)
            if (pu.intens > 0.0f && !pu.quemada)
            {
                if (pu.zonaA >= 0) intensZona[pu.zonaA] += pu.intens * 0.6f;
                if (pu.zonaB >= 0) intensZona[pu.zonaB] += pu.intens * 0.6f;
            }

        for (int p = 0; p < E.nPisos; p++)
        {
            std::vector<Prop>& props = E.pisos[p].props;
            // lista de focos
            struct Foco { float x, z, q; };
            std::vector<Foco> focos;
            for (const Prop& pr : props) if (pr.estado == 1) focos.push_back({ pr.pos.x, pr.pos.z, pr.intens });
            for (const Puerta& pu : E.puertas)
                if (pu.piso == p && pu.intens > 0.2f && !pu.quemada)
                    focos.push_back({ pu.centro.x, pu.centro.z, pu.intens * 0.7f });

            for (Prop& pr : props)
            {
                if (pr.estado == 1)
                {
                    // crece mientras haya combustible
                    pr.intens = std::min(1.0f, pr.intens + dt * velocidad * 0.07f * (0.35f + pr.intens));
                    pr.comb -= pr.intens * dt * kConsumo;
                    humoDe(humo, p, pr, dt);
                    if (pr.comb <= 0.0f) { pr.estado = 2; pr.intens = 0.0f; }
                    continue;
                }
                if (!pr.inflamable || pr.estado == 2) continue;

                float q = 0.0f;

                for (const Foco& f : focos)
                    q += calorRadiante(p, f.x, f.z, f.q, pr.pos.x, pr.pos.z);
                q += calorGasCaliente(p, pr, humo);
                pr.calor += q * dt * velocidad;
                // enfriamiento lento
                pr.calor = std::max(0.0f, pr.calor - 0.004f * dt);
                if (pr.calor >= pr.ignicion) { pr.estado = 1; pr.intens = 0.1f; }
            }
        }

        // puertas de madera: se calientan con los focos de su zona y pueden quemarse
        for (Puerta& pu : E.puertas)
        {
            if (!pu.inflamable || pu.quemada) continue;
            float q = 0.0f;
            for (int zid : { pu.zonaA, pu.zonaB })
            {
                if (zid < 0) continue;
                float dens = 0.0f;
                glm::vec3 c = pu.centro;
                int xi = (int)std::floor(c.x) - (pu.horizontal ? 0 : 1), zz = (int)std::floor(c.z) - (pu.horizontal ? 1 : 0);
                dens = std::max(humo.en(pu.piso, xi, zz), humo.en(pu.piso, xi + (pu.horizontal ? 0 : 1), zz + (pu.horizontal ? 1 : 0)));
                if (intensZona[zid] > 0.3f) q += 0.020f * intensZona[zid] * (0.3f + dens);
            }
            pu.calor += q * dt * velocidad;
            if (pu.calor > 2.0f) pu.intens = std::min(1.0f, pu.intens + dt * 0.08f * velocidad);
            if (pu.intens > 0.0f)
            {
                int xi = (int)std::floor(pu.centro.x), zi = (int)std::floor(pu.centro.z);
                humo.agregar(pu.piso, xi, zi, 0.02f * dt);
                if (pu.intens >= 1.0f) { pu.quemada = true; pu.abierta = pu.objetivo = 1.0f; pu.atascada = false; }
            }
        }
    }

    float calorRadiante(int p, float fx, float fz, float q, float x, float z) const
    {
        float dx = x - fx, dz = z - fz;
        float d = std::sqrt(dx * dx + dz * dz);
        if (d > FUEGO_ALCANCE || d < 0.01f) return 0.0f;
        if (!lineaLibre(p, fx, fz, x, z)) return 0.0f;
        float k = 1.0f - d / FUEGO_ALCANCE;
        return q * k * k * kCalor;
    }

    float calorGasCaliente(int p, const Prop& pr, const SistemaHumo& humo) const
    {
        if (pr.zona < 0) return 0.0f;
        int xi = (int)std::floor(pr.pos.x), zi = (int)std::floor(pr.pos.z);
        float dens = humo.en(p, xi, zi);
        float fuegoSala = intensZona[pr.zona];
        if (dens <= FLASHOVER_HUMO || fuegoSala <= FLASHOVER_FUEGO) return 0.0f;
        float exceso = dens - 0.4f;
        return 0.035f * exceso * exceso * 4.0f * std::min(fuegoSala, 3.0f);
    }

    void humoDe(SistemaHumo& humo, int p, const Prop& pr, float dt) const
    {
        int xi = (int)std::floor(pr.pos.x), zi = (int)std::floor(pr.pos.z);
        humo.agregar(p, xi, zi, 0.7f * factorHumo * pr.intens * pr.humo * dt * (0.8f + 0.4f * velocidad));
    }

    // calor que siente alguien en (x,z) (dano por radiacion), 0..~1.5
    float calorEn(int p, float x, float z, const SistemaHumo& humo) const
    {
        float c = 0.0f;
        for (const Prop& pr : e->pisos[p].props)
        {
            if (pr.estado != 1) continue;
            float dx = pr.pos.x - x, dz = pr.pos.z - z;
            float d = std::sqrt(dx * dx + dz * dz);
            if (d > 3.8f) continue;
            if (d > 0.8f && !lineaLibre(p, pr.pos.x, pr.pos.z, x, z)) continue;
            float k = 1.0f - d / 3.8f;
            c += pr.intens * k * k;
        }
        int zid = e->pisos[p].zona[e->idx(std::max(0, std::min(e->W - 1, (int)x)), std::max(0, std::min(e->D - 1, (int)z)))];
        float dens = humo.en(p, (int)x, (int)z);
        if (zid >= 0 && dens > 0.6f && intensZona[zid] > 1.0f) c += 0.25f * dens * std::min(intensZona[zid], 3.0f) * 0.4f;
        return c;
    }
};