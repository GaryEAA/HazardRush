#pragma once

#include "Edificio.h"
#include "../Render.h"

struct Lote
{
    Malla3D m;
    ObjetoGL o;
    unsigned int tex = 0;
    glm::vec3 color = glm::vec3(1.0f);
    float espec = 0.05f, brillo = 12.0f;
    bool vidrio = false;
    void subir() { if (!m.indices.empty()) o = subirMalla(m, GL_TRIANGLES); }
};

enum LoteId { L_PARED, L_CONCRETO, L_ALFOMBRA, L_BALDOSA, L_TECHO, L_ZOCALO, L_METAL, L_FACHADA, L_VIDRIO, L_N };

struct MallasPiso { Lote lotes[L_N]; };

// --- constructores de malla
inline void cara(Malla3D& m, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n, float tile)
{
    unsigned int base = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
    glm::vec3 pts[4] = { a, b, c, d };
    for (int i = 0; i < 4; i++)
    {
        glm::vec2 uv;
        if (std::fabs(n.x) > 0.5f) uv = glm::vec2(pts[i].z, pts[i].y);
        else if (std::fabs(n.z) > 0.5f) uv = glm::vec2(pts[i].x, pts[i].y);
        else uv = glm::vec2(pts[i].x, pts[i].z);
        agregarVertice(m, pts[i], glm::vec3(1.0f), uv / tile, n);
    }
    m.indices.insert(m.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
}

inline void caja(Malla3D& m, float x0, float y0, float z0, float x1, float y1, float z1, float tile = 2.0f)
{
    glm::vec3 p000(x0, y0, z0), p100(x1, y0, z0), p110(x1, y1, z0), p010(x0, y1, z0);
    glm::vec3 p001(x0, y0, z1), p101(x1, y0, z1), p111(x1, y1, z1), p011(x0, y1, z1);
    cara(m, p001, p101, p111, p011, { 0, 0, 1 }, tile);
    cara(m, p100, p000, p010, p110, { 0, 0, -1 }, tile);
    cara(m, p101, p100, p110, p111, { 1, 0, 0 }, tile);
    cara(m, p000, p001, p011, p010, { -1, 0, 0 }, tile);
    cara(m, p011, p111, p110, p010, { 0, 1, 0 }, tile);
    cara(m, p000, p100, p101, p001, { 0, -1, 0 }, tile);
}

inline void planoY(Malla3D& m, float x0, float z0, float x1, float z1, float y, bool arriba, float tile = 2.0f)
{
    if (arriba) cara(m, { x0, y, z1 }, { x1, y, z1 }, { x1, y, z0 }, { x0, y, z0 }, { 0, 1, 0 }, tile);
    else cara(m, { x0, y, z0 }, { x1, y, z0 }, { x1, y, z1 }, { x0, y, z1 }, { 0, -1, 0 }, tile);
}

// rectangulo local del nucleo (u0..u1, v0..v1) -> rectangulo mundo
inline void rectNucleo(const Nucleo& n, float u0, float v0, float u1, float v1, float& x0, float& z0, float& x1, float& z1)
{
    glm::vec2 a = n.aMundo(u0, v0), b = n.aMundo(u1, v1);
    x0 = std::min(a.x, b.x); x1 = std::max(a.x, b.x); z0 = std::min(a.y, b.y); z1 = std::max(a.y, b.y);
}

struct DibujoEdificio
{
    std::vector<MallasPiso> pisos;
    Lote exterior;       // suelo exterior
    Lote lejanos;        // siluetas de edificios lejanos
    ObjetoGL humoMalla;  // capa de humo (dinamica)
    int humoTam = 0;
    bool listo = false;

    // --- construccion
    void construir(const Edificio& e, const Recursos& r)
    {
        pisos.assign(e.nPisos, MallasPiso());
        for (int p = 0; p < e.nPisos; p++)
        {
            MallasPiso& mp = pisos[p];
            mp.lotes[L_PARED].tex = r.tex.pared;
            mp.lotes[L_CONCRETO].tex = r.tex.concreto;
            mp.lotes[L_ALFOMBRA].tex = r.tex.alfombra;
            mp.lotes[L_BALDOSA].tex = r.tex.baldosa; mp.lotes[L_BALDOSA].espec = 0.35f; mp.lotes[L_BALDOSA].brillo = 40.0f;
            mp.lotes[L_TECHO].tex = r.tex.techo;
            mp.lotes[L_ZOCALO].tex = r.tex.madera; mp.lotes[L_ZOCALO].color = glm::vec3(0.35f, 0.3f, 0.28f);
            mp.lotes[L_METAL].tex = r.tex.metal; mp.lotes[L_METAL].color = glm::vec3(0.55f, 0.6f, 0.6f);
            mp.lotes[L_FACHADA].tex = r.tex.fachada;
            mp.lotes[L_VIDRIO].tex = r.tex.blanco; mp.lotes[L_VIDRIO].color = glm::vec3(0.45f, 0.62f, 0.75f); mp.lotes[L_VIDRIO].vidrio = true;
            construirPiso(e, p, mp);
            for (int k = 0; k < L_N; k++) mp.lotes[k].subir();
        }
        // exterior
        exterior.tex = r.tex.asfalto;
        planoY(exterior.m, -70, -60, e.W + 70, e.D + 70, -0.03f, true, 6.0f);
        exterior.subir();
        // acera / vereda
        lejanos.tex = r.tex.fachada; lejanos.color = glm::vec3(0.5f);
        Azar az(e.semilla * 3u + 5u);
        for (int k = 0; k < 16; k++)
        {
            float ang = k * 2.0f * PI / 16.0f + az.rango(-0.1f, 0.1f);
            float rad = 70.0f + az.rango(0, 30);
            float cx = e.W * 0.5f + std::cos(ang) * rad * 1.5f, cz = e.D * 0.5f + std::sin(ang) * rad;
            float w = az.rango(10, 22), h = az.rango(18, 60);
            caja(lejanos.m, cx - w, 0, cz - w, cx + w, h, cz + w, 6.0f);
        }
        lejanos.subir();
        listo = true;
    }

    int materialBorde(const Edificio& e, int p, bool horiz, int i, int j) const
    {
        // 0 pared, 1 concreto (nucleo), 2 fachada (exterior)
        int ca, cb;   // celdas a ambos lados
        int ax, az, bx, bz;
        if (horiz) { ax = i; az = j - 1; bx = i; bz = j; }
        else { ax = i - 1; az = j; bx = i; bz = j; }
        ca = e.dentro(ax, az) ? e.pisos[p].tipo[e.idx(ax, az)] : C_VACIO;
        cb = e.dentro(bx, bz) ? e.pisos[p].tipo[e.idx(bx, bz)] : C_VACIO;
        if (ca == C_VACIO || cb == C_VACIO) return (ca == C_NUCLEO || cb == C_NUCLEO) ? 3 : 2;
        if (ca == C_NUCLEO || cb == C_NUCLEO) return 1;
        return 0;
    }

    void construirPiso(const Edificio& e, int p, MallasPiso& mp)
    {
        const Piso& pi = e.pisos[p];
        float y0 = p * ALTO_PISO;
        float g = GROSOR * 0.5f;
        // ---- suelos y techos
        for (int z = 0; z < e.D; z++)
            for (int x = 0; x < e.W; x++)
            {
                int t = pi.tipo[e.idx(x, z)];
                if (t == C_VACIO || t == C_NUCLEO) continue;
                int zid = pi.zona[e.idx(x, z)];
                int tz = zid >= 0 ? e.zonas[zid].tipo : S_PASILLO;
                bool duro = (t == C_PASILLO) || tz == S_COCINA || tz == S_BANO || tz == S_LOBBY || tz == S_SERVIDORES || tz == S_DEPOSITO;
                planoY(mp.lotes[duro ? L_BALDOSA : L_ALFOMBRA].m, (float)x, (float)z, x + 1.0f, z + 1.0f, y0, true, duro ? 1.5f : 2.0f);
                planoY(mp.lotes[L_TECHO].m, (float)x, (float)z, x + 1.0f, z + 1.0f, y0 + ALTO_LIBRE, false, 2.0f);
            }
        // ---- muros (fusionados por tramos) con ventanas en la fachada
        auto muroH = [&](float xa, float xb, int j, int mat)
        {
            Lote& L = mp.lotes[mat == 1 ? L_CONCRETO : (mat >= 2 ? L_FACHADA : L_PARED)];
            caja(L.m, xa - g, y0, j - g, xb + g, y0 + ALTO_PISO - 0.004f, j + g, 2.0f);
            if (mat == 0) { caja(mp.lotes[L_ZOCALO].m, xa - g - 0.012f, y0, j - g - 0.012f, xb + g + 0.012f, y0 + 0.12f, j + g + 0.012f, 1.0f); }
        };
        auto muroV = [&](int i, float za, float zb, int mat)
        {
            Lote& L = mp.lotes[mat == 1 ? L_CONCRETO : (mat >= 2 ? L_FACHADA : L_PARED)];
            caja(L.m, i - g, y0, za - g, i + g, y0 + ALTO_PISO - 0.004f, zb + g, 2.0f);
            if (mat == 0) { caja(mp.lotes[L_ZOCALO].m, i - g - 0.012f, y0, za - g - 0.012f, i + g + 0.012f, y0 + 0.12f, zb + g + 0.012f, 1.0f); }
        };
        // ---- ventanas centradas por sala
        auto fachadaConVentanas = [&](bool horiz, int fijo, int a, int b)
            {
                Lote& F = mp.lotes[L_FACHADA];
                const float ALF = 0.95f, DIN = 2.2f;
                int w = b - a;
                int n = (w < 2) ? 0 : std::max(1, w / 3);
                float cursor = a - g;
                for (int k = 0; k < n; k++)
                {
                    float ranura = (float)w / n;
                    float centro = a + ranura * (k + 0.5f);
                    float ancho = std::min(2.2f, std::max(1.4f, ranura - 1.2f));
                    float wa = centro - ancho * 0.5f, wb = centro + ancho * 0.5f;
                    if (horiz)
                    {
                        caja(F.m, cursor, y0, fijo - g, wa, y0 + ALTO_PISO, fijo + g, 2.0f);                 // pilar
                        caja(F.m, wa, y0, fijo - g, wb, y0 + ALF, fijo + g, 2.0f);                           // bajo la ventana
                        caja(F.m, wa, y0 + DIN, fijo - g, wb, y0 + ALTO_PISO, fijo + g, 2.0f);               // sobre la ventana
                        cara(mp.lotes[L_VIDRIO].m, { wa, y0 + ALF, (float)fijo }, { wb, y0 + ALF, (float)fijo },
                            { wb, y0 + DIN, (float)fijo }, { wa, y0 + DIN, (float)fijo }, { 0, 0, 1 }, 2.0f);
                    }
                    else
                    {
                        caja(F.m, fijo - g, y0, cursor, fijo + g, y0 + ALTO_PISO, wa, 2.0f);
                        caja(F.m, fijo - g, y0, wa, fijo + g, y0 + ALF, wb, 2.0f);
                        caja(F.m, fijo - g, y0 + DIN, wa, fijo + g, y0 + ALTO_PISO, wb, 2.0f);
                        cara(mp.lotes[L_VIDRIO].m, { (float)fijo, y0 + ALF, wb }, { (float)fijo, y0 + ALF, wa },
                            { (float)fijo, y0 + DIN, wa }, { (float)fijo, y0 + DIN, wb }, { 1, 0, 0 }, 2.0f);
                    }
                    cursor = wb;
                }
                if (horiz) caja(F.m, cursor, y0, fijo - g, b + g, y0 + ALTO_PISO, fijo + g, 2.0f);
                else       caja(F.m, fijo - g, y0, cursor, fijo + g, y0 + ALTO_PISO, b + g, 2.0f);
            };

        for (int j = 0; j <= e.D; j++)
        {
            int x = 0;
            while (x < e.W)
            {
                if (e.bordeH(p, x, j) != 1) { x++; continue; }
                int mat = materialBorde(e, p, true, x, j);
                if (mat == 2)
                {
                    int zr = (j == 0) ? 0 : e.D - 1;
                    int zid = pi.zona[e.idx(x, zr)];
                    int xs = x;
                    while (x < e.W && e.bordeH(p, x, j) == 1 && materialBorde(e, p, true, x, j) == 2
                        && pi.zona[e.idx(x, zr)] == zid) x++;
                    fachadaConVentanas(true, j, xs, x);
                    continue;
                }
                if (mat == 3) { muroH((float)x, x + 1.0f, j, 2); x++; continue; }
                int xs = x;
                while (x < e.W && e.bordeH(p, x, j) == 1 && materialBorde(e, p, true, x, j) == mat) x++;
                muroH((float)xs, (float)x, j, mat);
            }
        }
        for (int i = 0; i <= e.W; i++)
        {
            int z = 0;
            while (z < e.D)
            {
                if (e.bordeV(p, i, z) != 1) { z++; continue; }
                int mat = materialBorde(e, p, false, i, z);
                if (mat == 2)
                {
                    int xr = (i == 0) ? 0 : e.W - 1;
                    int zid = pi.zona[e.idx(xr, z)];
                    int zs = z;
                    while (z < e.D && e.bordeV(p, i, z) == 1 && materialBorde(e, p, false, i, z) == 2
                        && pi.zona[e.idx(xr, z)] == zid) z++;
                    fachadaConVentanas(false, i, zs, z);
                    continue;
                }
                if (mat == 3) { muroV(i, (float)z, z + 1.0f, 2); z++; continue; }
                int zs = z;
                while (z < e.D && e.bordeV(p, i, z) == 1 && materialBorde(e, p, false, i, z) == mat) z++;
                muroV(i, (float)zs, (float)z, mat);
            }
        }
        // ---- marcos y dinteles de puertas
        for (const Puerta& pu : e.puertas)
        {
            if (pu.piso != p) continue;
            int mat = pu.tipo == P_CORTAFUEGO ? L_CONCRETO : (pu.tipo == P_SALIDA ? L_FACHADA : L_PARED);
            float hp = (pu.tipo == P_ARCO) ? 2.5f : 2.1f;
            if (pu.horizontal)
            {
                float xa = (float)pu.i, xb = (float)(pu.i + pu.ancho), z = (float)pu.j;
                caja(mp.lotes[mat].m, xa, y0 + hp, z - g, xb, y0 + ALTO_PISO, z + g, 2.0f);
                if (pu.tipo != P_ARCO)
                {
                    caja(mp.lotes[L_METAL].m, xa - 0.04f, y0, z - g - 0.03f, xa + 0.05f, y0 + hp, z + g + 0.03f, 1.0f);
                    caja(mp.lotes[L_METAL].m, xb - 0.05f, y0, z - g - 0.03f, xb + 0.04f, y0 + hp, z + g + 0.03f, 1.0f);
                    caja(mp.lotes[L_METAL].m, xa, y0 + hp - 0.06f, z - g - 0.03f, xb, y0 + hp, z + g + 0.03f, 1.0f);
                }
            }
            else
            {
                float za = (float)pu.j, zb = (float)(pu.j + pu.ancho), x = (float)pu.i;
                caja(mp.lotes[mat].m, x - g, y0 + hp, za, x + g, y0 + ALTO_PISO, zb, 2.0f);
                if (pu.tipo != P_ARCO)
                {
                    caja(mp.lotes[L_METAL].m, x - g - 0.03f, y0, za - 0.04f, x + g + 0.03f, y0 + hp, za + 0.05f, 1.0f);
                    caja(mp.lotes[L_METAL].m, x - g - 0.03f, y0, zb - 0.05f, x + g + 0.03f, y0 + hp, zb + 0.04f, 1.0f);
                    caja(mp.lotes[L_METAL].m, x - g - 0.03f, y0 + hp - 0.06f, za, x + g + 0.03f, y0 + hp, zb, 1.0f);
                }
            }
        }
        // ---- nucleos de escalera
        for (const Nucleo& n : e.nucleos)
        {
            float x0, z0, x1, z1;
            Malla3D& C = mp.lotes[L_CONCRETO].m;
            rectNucleo(n, 0.0f, 0.0f, NUC_ANCHO, ESC_ENTRADA, x0, z0, x1, z1);
            planoY(C, x0, z0, x1, z1, y0, true, 2.0f);
            planoY(mp.lotes[L_TECHO].m, x0, z0, x1, z1, y0 + ALTO_LIBRE, false, 1.0f);
            caja(C, x0, y0 + ALTO_LIBRE, z0, x1, y0 + ALTO_PISO, z1, 2.0f);
            if (p == 0)
            {
                rectNucleo(n, 0.0f, ESC_ENTRADA, NUC_ANCHO, NUC_PROF, x0, z0, x1, z1);
                planoY(C, x0, z0, x1, z1, y0, true, 2.0f);
                // baranda en planta baja (no hay tramo hacia abajo)
                rectNucleo(n, 2.05f, ESC_ENTRADA, NUC_ANCHO, ESC_ENTRADA + 0.1f, x0, z0, x1, z1);
                caja(mp.lotes[L_METAL].m, x0, y0, z0, x1, y0 + 1.1f, z1, 1.0f);
            }
            if (p == e.nPisos - 1)   // azotea: cierra el pozo
            {
                rectNucleo(n, 0.0f, ESC_ENTRADA, NUC_ANCHO, NUC_PROF, x0, z0, x1, z1);
                planoY(C, x0, z0, x1, z1, y0 + ALTO_LIBRE, false, 2.0f);
                caja(C, x0, y0 + ALTO_LIBRE, z0, x1, y0 + ALTO_PISO, z1, 2.0f);
                rectNucleo(n, 0.0f, ESC_ENTRADA, 1.95f, ESC_ENTRADA + 0.1f, x0, z0, x1, z1);
                caja(mp.lotes[L_METAL].m, x0, y0, z0, x1, y0 + 1.1f, z1, 1.0f);
            }
            // particion central entre tramos
            rectNucleo(n, 1.85f, ESC_ENTRADA, 2.15f, ESC_ENTRADA + ESC_TRAMO, x0, z0, x1, z1);
            caja(C, x0, y0, z0, x1, y0 + ALTO_PISO, z1, 2.0f);
            if (p <= e.nPisos - 2)
            {
                rectNucleo(n, 0.1f, ESC_ENTRADA + ESC_TRAMO, 3.9f, 6.9f, x0, z0, x1, z1);
                caja(C, x0, y0 + ESC_SUBE - 0.2f, z0, x1, y0 + ESC_SUBE, z1, 2.0f);
                const int N = 10;
                for (int s = 0; s < N; s++)
                {
                    float vm = ESC_ENTRADA + (s + 0.5f) * ESC_TRAMO / N;
                    float va = ESC_ENTRADA + s * ESC_TRAMO / N, vb = va + ESC_TRAMO / N;
                    float topI = y0 + alturaTramoIzqLocal(vm) + 0.08f, topD = y0 + alturaTramoDerLocal(vm) + 0.08f;
                    rectNucleo(n, 0.1f, va, 1.85f, vb, x0, z0, x1, z1);
                    caja(C, x0, topI - 0.30f, z0, x1, topI, z1, 1.0f);
                    rectNucleo(n, 2.15f, va, 3.9f, vb, x0, z0, x1, z1);
                    caja(C, x0, topD - 0.30f, z0, x1, topD, z1, 1.0f);
                }
            }
        }
        // techo (azotea) sobre todo el piso superior
        if (p == e.nPisos - 1)
            planoY(mp.lotes[L_CONCRETO].m, -2.0f, -2.0f, e.W + 2.0f, e.D + 2.0f, y0 + ALTO_PISO + 0.01f, true, 4.0f);
    }

    static float alturaTramoIzqLocal(float v) { return ESC_SUBE * (v - ESC_ENTRADA) / ESC_TRAMO; }
    static float alturaTramoDerLocal(float v) { return ESC_SUBE + ESC_SUBE * (ESC_ENTRADA + ESC_TRAMO - v) / ESC_TRAMO; }

    // --- dibujo estatico
    void dibujarEstatico(Shader& s, const Recursos& r, int pisoJ, float /*t*/)
    {
        s.setInt("modo", MODO_OBJETO);
        glm::mat4 I(1.0f);
        for (size_t p = 0; p < pisos.size(); p++)
        {
            if ((int)p < pisoJ - 2 || (int)p > pisoJ + 2) continue;
            for (int k = 0; k < L_N; k++)
            {
                Lote& L = pisos[p].lotes[k];
                if (L.m.indices.empty() || L.vidrio) continue;
                pintar(s, L.o, I, L.color, L.tex, L.espec, L.brillo, 0.0f, 1.0f, 0.0f, 0.0f);
            }
        }
        pintar(s, exterior.o, I, glm::vec3(0.55f), exterior.tex, 0.02f, 8.0f);
        pintar(s, lejanos.o, I, glm::vec3(0.07f, 0.075f, 0.09f), lejanos.tex, 0.0f, 4.0f);
    }

    void dibujarVidrios(Shader& s, int pisoJ)
    {
        s.setInt("modo", MODO_OBJETO);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glm::mat4 I(1.0f);
        Recursos* dummy = nullptr; (void)dummy;
        for (size_t p = 0; p < pisos.size(); p++)
        {
            if ((int)p < pisoJ - 1 || (int)p > pisoJ + 1) continue;
            Lote& L = pisos[p].lotes[L_VIDRIO];
            if (L.m.indices.empty()) continue;
            pintar(s, L.o, I, L.color, L.tex, 0.9f, 80.0f, 0.0f, 0.22f);
        }
        glDepthMask(GL_TRUE);
    }
};
