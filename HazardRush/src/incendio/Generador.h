#pragma once

#include "Edificio.h"
#include <queue>
#include <functional>

// --- grafo
inline int nodoId(const Edificio& e, int p, int x, int z) { return (p * e.D + z) * e.W + x; }

// BFS desde las salidas. dist[nodo] = pasos (celdas) hasta salir; -1 si no llega.
inline std::vector<int> campoDistancias(const Edificio& e, bool contarAtascadas)
{
    int total = e.nPisos * e.W * e.D;
    std::vector<int> dist(total, -1);
    std::queue<int> q;
    for (int idp : e.salidas)
    {
        const Puerta& pu = e.puertas[idp];
        if (pu.atascada && !contarAtascadas) continue;
        for (int k = 0; k < pu.ancho; k++)
        {
            int x = pu.horizontal ? pu.i + k : (pu.i == 0 ? 0 : e.W - 1);
            int z = pu.horizontal ? (pu.j == 0 ? 0 : e.D - 1) : pu.j + k;
            int n = nodoId(e, pu.piso, x, z);
            if (dist[n] < 0) { dist[n] = 0; q.push(n); }
        }
    }
    const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
    while (!q.empty())
    {
        int n = q.front(); q.pop();
        int x = n % e.W, z = (n / e.W) % e.D, p = n / (e.W * e.D);
        for (int d = 0; d < 4; d++)
        {
            int nx = x + dx[d], nz = z + dz[d];
            if (!e.dentro(nx, nz) || e.pisos[p].tipo[e.idx(nx, nz)] == C_VACIO) continue;
            if (!e.transitable(p, x, z, d, contarAtascadas)) continue;
            int m = nodoId(e, p, nx, nz);
            if (dist[m] < 0) { dist[m] = dist[n] + 1; q.push(m); }
        }
        if (e.pisos[p].tipo[e.idx(x, z)] == C_NUCLEO)
            for (int dp = -1; dp <= 1; dp += 2)
            {
                int pp = p + dp;
                if (pp < 0 || pp >= e.nPisos) continue;
                int m = nodoId(e, pp, x, z);
                if (dist[m] < 0) { dist[m] = dist[n] + 1; q.push(m); }
            }
    }
    return dist;
}

inline std::vector<int> distanciasDesde(const Edificio& e, int p0, int x0, int z0, bool contarAtascadas)
{
    int total = e.nPisos * e.W * e.D;
    std::vector<int> dist(total, -1);
    std::queue<int> q;
    int s = nodoId(e, p0, x0, z0);
    dist[s] = 0; q.push(s);
    const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
    while (!q.empty())
    {
        int n = q.front(); q.pop();
        int x = n % e.W, z = (n / e.W) % e.D, p = n / (e.W * e.D);
        for (int d = 0; d < 4; d++)
        {
            int nx = x + dx[d], nz = z + dz[d];
            if (!e.dentro(nx, nz) || e.pisos[p].tipo[e.idx(nx, nz)] == C_VACIO) continue;
            if (!e.transitable(p, x, z, d, contarAtascadas)) continue;
            int m = nodoId(e, p, nx, nz);
            if (dist[m] < 0) { dist[m] = dist[n] + 1; q.push(m); }
        }
        if (e.pisos[p].tipo[e.idx(x, z)] == C_NUCLEO)
            for (int dp = -1; dp <= 1; dp += 2)
            {
                int pp = p + dp;
                if (pp < 0 || pp >= e.nPisos) continue;
                int m = nodoId(e, pp, x, z);
                if (dist[m] < 0) { dist[m] = dist[n] + 1; q.push(m); }
            }
    }
    return dist;
}

// --- generador
class Generador
{
public:
    Edificio& e;
    Azar az;
    std::vector<std::vector<uint8_t>> ocupado;   // celdas reservadas para props, por piso
    std::vector<std::vector<uint8_t>> frente;    // celdas delante de puertas (libres)
    std::vector<std::function<void()>> porAmueblar;   // salas pendientes de amueblar

    Generador(Edificio& edificio, uint32_t semilla) : e(edificio), az(semilla) {}

    // --- utilidades
    int nuevaZona(int piso, int tipo, float cx, float cz)
    {
        Zona z; z.piso = piso; z.tipo = tipo; z.centro = glm::vec2(cx, cz);
        e.zonas.push_back(z);
        return (int)e.zonas.size() - 1;
    }

    void conectarZonas(int a, int b)
    {
        if (a < 0 || b < 0 || a == b) return;
        auto& va = e.zonas[a].vecinas; auto& vb = e.zonas[b].vecinas;
        if (std::find(va.begin(), va.end(), b) == va.end()) va.push_back(b);
        if (std::find(vb.begin(), vb.end(), a) == vb.end()) vb.push_back(a);
    }

    int crearPuerta(int p, bool horiz, int i, int j, int ancho, int tipo, int lado, const char* rotulo = "")
    {
        Puerta pu;
        pu.piso = p; pu.horizontal = horiz; pu.i = i; pu.j = j; pu.ancho = ancho; pu.tipo = tipo; pu.lado = lado;
        pu.inflamable = (tipo == P_OFICINA);
        pu.rotulo = rotulo;
        if (horiz) pu.centro = glm::vec3(i + ancho * 0.5f, 0, (float)j);
        else pu.centro = glm::vec3((float)i, 0, j + ancho * 0.5f);
        if (tipo == P_ARCO) pu.abierta = pu.objetivo = 1.0f;
        e.puertas.push_back(pu);
        int id = (int)e.puertas.size() - 1;
        for (int k = 0; k < ancho; k++)
        {
            if (horiz) e.bordeH(p, i + k, j) = (int16_t)(id + 2);
            else e.bordeV(p, i, j + k) = (int16_t)(id + 2);
        }
        return id;
    }

    void reservar(int p, float x0, float z0, float x1, float z1, bool esFrente = false)
    {
        for (int z = (int)std::floor(z0); z <= (int)std::floor(z1 - 0.001f); z++)
            for (int x = (int)std::floor(x0); x <= (int)std::floor(x1 - 0.001f); x++)
                if (e.dentro(x, z))
                {
                    ocupado[p][e.idx(x, z)] = 1;
                    if (esFrente) frente[p][e.idx(x, z)] = 1;
                }
    }
    bool libre(int p, float x0, float z0, float x1, float z1)
    {
        for (int z = (int)std::floor(z0); z <= (int)std::floor(z1 - 0.001f); z++)
            for (int x = (int)std::floor(x0); x <= (int)std::floor(x1 - 0.001f); x++)
                if (!e.dentro(x, z) || ocupado[p][e.idx(x, z)]) return false;
        return true;
    }

    // coloca un prop (centro cx,cz ; huella sx,sz ya orientada). rot solo guarda el giro visual
    Prop* poner(int p, int tipo, float cx, float cz, float sx, float sz, int rot, bool solido, bool inflam,
        float comb, float ignicion, float humo, bool reservarCeldas = true, int zonaId = -1)
    {
        if (reservarCeldas)
        {
            if (!libre(p, cx - sx * 0.5f, cz - sz * 0.5f, cx + sx * 0.5f, cz + sz * 0.5f)) return nullptr;
            // un props pequeño puede compartir celda; reserva por celdas completas solo si es grande
            reservar(p, cx - sx * 0.5f, cz - sz * 0.5f, cx + sx * 0.5f, cz + sz * 0.5f);
        }
        Prop pr; pr.tipo = tipo; pr.piso = p; pr.pos = glm::vec3(cx, 0, cz); pr.tam = glm::vec2(sx, sz); pr.rot = rot;
        pr.solido = solido; pr.inflamable = inflam; pr.comb = comb; pr.combIni = comb; pr.ignicion = ignicion; pr.humo = humo;
        pr.semilla = (uint32_t)(az.siguiente() * 1e7f) + 1;
        int xi = (int)std::floor(cx), zi = (int)std::floor(cz);
        pr.zona = e.dentro(xi, zi) ? e.pisos[p].zona[e.idx(xi, zi)] : zonaId;
        e.pisos[p].props.push_back(pr);
        return &e.pisos[p].props.back();
    }

    // --- construccion
    void generar(const Dificultad& dif)
    {
        int suma = dif.fuego + dif.bloqueo + dif.visibilidad;
        e.nPisos = MULTIPISO ? 2 + std::min(2, suma / 2) : 1;
        e.W = 44 + az.entero(9);
        e.zc0 = 7; e.zc1 = 10; e.D = 17;
        e.pisos.assign(e.nPisos, Piso());
        int N = e.W * e.D;
        ocupado.assign(e.nPisos, std::vector<uint8_t>(N, 0));
        frente.assign(e.nPisos, std::vector<uint8_t>(N, 0));
        for (auto& pi : e.pisos)
        {
            pi.tipo.assign(N, C_VACIO); pi.zona.assign(N, -1);
            pi.bh.assign((e.D + 1) * e.W, 0); pi.bv.assign(e.D * (e.W + 1), 0);
        }

        definirNucleos();
        for (int p = 0; p < e.nPisos; p++) construirPiso(p);
        for (int p = 0; p < e.nPisos; p++) { colocarLucesPiso(p); }
        calcularColisionadores();
        bloquear(dif);
        carteles();
    }

    void definirNucleos()
    {
        if (e.nPisos == 1) { e.nucleos.clear(); return; }   // un solo piso: sin escaleras
        bool tresNucleos = e.nPisos >= 3 || az.siguiente() < 0.5f;
        Nucleo a; a.x0 = 0; a.zBorde = e.zc0; a.lado = -1; a.letra = 'A';
        Nucleo b; b.x0 = e.W - 4; b.zBorde = e.zc1; b.lado = +1; b.letra = 'B';
        e.nucleos = { a, b };
        if (tresNucleos)
        {
            Nucleo c; c.x0 = e.W / 2 - 6 + az.entero(4); c.zBorde = e.zc0; c.lado = -1; c.letra = 'C';
            e.nucleos.push_back(c);
        }

        // Limitar cantidad de escaleras segun altura y ancho del edificio
        size_t maxN = 2;
        if (e.nPisos <= 2 && e.W < 48) maxN = 1;
        else if (e.W < 46) maxN = 1;
        if (e.nucleos.size() > maxN) e.nucleos.resize(maxN);
    }

    bool enNucleo(int x, int z) const
    {
        for (const Nucleo& n : e.nucleos)
        {
            if (x < n.x0 || x >= n.x0 + 4) continue;
            if (n.lado < 0 && z >= n.zBorde - 7 && z < n.zBorde) return true;
            if (n.lado > 0 && z >= n.zBorde && z < n.zBorde + 7) return true;
        }
        return false;
    }

    void fijarMuroH(int p, int x0, int x1, int j) { for (int x = x0; x < x1; x++) if (e.bordeH(p, x, j) == 0) e.bordeH(p, x, j) = 1; }
    void fijarMuroV(int p, int i, int z0, int z1) { for (int z = z0; z < z1; z++) if (e.bordeV(p, i, z) == 0) e.bordeV(p, i, z) = 1; }

    // parte un segmento [a,b) en anchos de sala
    std::vector<std::pair<int, int>> partir(int a, int b)
    {
        std::vector<std::pair<int, int>> r;
        int x = a;
        while (x < b)
        {
            int w = b - x;
            int s = 5 + az.entero(5);
            if (w - s < 4) s = w;
            if (s > 12) s = w / 2;
            r.push_back({ x, x + s });
            x += s;
        }
        return r;
    }

    int tipoDeSala(int p, int w, std::vector<int>& pendientes)
    {
        if (!pendientes.empty() && az.siguiente() < 0.5f)
        {
            int k = az.entero((int)pendientes.size());
            int t = pendientes[k];
            if (t == S_SERVIDORES && w > 7) return S_OFICINA;
            if (t == S_REUNION && w < 6) return S_OFICINA;
            pendientes.erase(pendientes.begin() + k);
            return t;
        }
        float r = az.siguiente();
        if (r < 0.60f) return S_OFICINA;
        if (r < 0.75f) return S_ARCHIVO;
        if (r < 0.88f) return S_REUNION;
        return S_DEPOSITO;
    }

    void construirPiso(int p)
    {
        Piso& pi = e.pisos[p];
        int W = e.W, D = e.D;
        // 1) celdas
        for (int z = 0; z < D; z++)
            for (int x = 0; x < W; x++)
                pi.tipo[e.idx(x, z)] = (z >= e.zc0 && z < e.zc1) ? C_PASILLO : C_SALA;
        int zPas = nuevaZona(p, S_PASILLO, W * 0.5f, (e.zc0 + e.zc1) * 0.5f);
        for (int x = 0; x < W; x++) for (int z = e.zc0; z < e.zc1; z++) pi.zona[e.idx(x, z)] = (int16_t)zPas;

        // 2) muros exteriores y limites del pasillo
        fijarMuroH(p, 0, W, 0); fijarMuroH(p, 0, W, D);
        fijarMuroV(p, 0, 0, D); fijarMuroV(p, W, 0, D);
        fijarMuroH(p, 0, W, e.zc0); fijarMuroH(p, 0, W, e.zc1);

        // 3) nucleos
        std::vector<int> zonaNucleo(e.nucleos.size());
        for (size_t k = 0; k < e.nucleos.size(); k++)
        {
            Nucleo& n = e.nucleos[k];
            int zN = nuevaZona(p, S_NUCLEO, n.x0 + 2.0f, n.zBorde + n.lado * 3.5f);
            zonaNucleo[k] = zN;
            int z0 = n.lado < 0 ? n.zBorde - 7 : n.zBorde;
            for (int z = z0; z < z0 + 7; z++)
                for (int x = n.x0; x < n.x0 + 4; x++) { pi.tipo[e.idx(x, z)] = C_NUCLEO; pi.zona[e.idx(x, z)] = (int16_t)zN; }
            fijarMuroV(p, n.x0, z0, z0 + 7); fijarMuroV(p, n.x0 + 4, z0, z0 + 7);
            fijarMuroH(p, n.x0, n.x0 + 4, n.lado < 0 ? z0 : z0 + 7);
            int idp = crearPuerta(p, true, n.x0 + 2, n.zBorde, 1, P_CORTAFUEGO, (n.lado < 0) ? -1 : +1, "");
            e.puertas[idp].lado = (n.lado < 0) ? -1 : +1;
            e.puertas[idp].zonaA = zN; e.puertas[idp].zonaB = zPas;
            n.puerta[p] = idp;
            conectarZonas(zN, zPas);
            reservar(p, (float)n.x0, (float)n.zBorde - (n.lado > 0 ? 0 : 1.0f), (float)n.x0 + 4, (float)n.zBorde + (n.lado > 0 ? 1.0f : 0), true);
        }

        // 4) salas norte y sur
        std::vector<int> pend = { S_BANO, S_SERVIDORES, S_REUNION, S_COCINA };
        if (p == 0) pend.insert(pend.begin(), S_LOBBY);   // se coloca aparte
        pend.erase(std::remove(pend.begin(), pend.end(), (int)S_LOBBY), pend.end());
        for (int lado = -1; lado <= 1; lado += 2)
        {
            // segmentos libres de nucleos
            std::vector<std::pair<int, int>> segs;
            std::vector<std::pair<int, int>> bloqueados;
            for (const Nucleo& n : e.nucleos) if (n.lado == lado) bloqueados.push_back({ n.x0, n.x0 + 4 });
            std::sort(bloqueados.begin(), bloqueados.end());
            int x = 0;
            for (auto& b : bloqueados) { if (b.first > x) segs.push_back({ x, b.first }); x = b.second; }
            if (x < W) segs.push_back({ x, W });

            for (auto& sg : segs)
            {
                std::vector<std::pair<int, int>> salas;
                if (p == 0 && lado > 0)
                {
                    int ancho = sg.second - sg.first;
                    int lw = 12;
                    int lx = sg.first + (ancho - lw) / 2;
                    if (lx > sg.first) { auto s1 = partir(sg.first, lx); salas.insert(salas.end(), s1.begin(), s1.end()); }
                    salas.push_back({ lx, lx + lw });
                    if (lx + lw < sg.second) { auto s2 = partir(lx + lw, sg.second); salas.insert(salas.end(), s2.begin(), s2.end()); }
                }
                else salas = partir(sg.first, sg.second);

                for (auto& s : salas)
                {
                    bool lobby = (p == 0 && lado > 0 && s.second - s.first == 12);
                    int w = s.second - s.first;
                    int tipo = lobby ? S_LOBBY : tipoDeSala(p, w, pend);
                    construirSala(p, lado, s.first, s.second, tipo, zPas);
                }
            }
        }
        // amueblar cuando ya existen todas las puertas internas
        for (auto& amoblar : porAmueblar) amoblar();
        porAmueblar.clear();

        // 5) salidas (planta baja)
        if (p == 0)
        {
            int zCentro = e.zc0 + (e.zc1 - e.zc0 - 1) / 2;
            int id1 = crearPuerta(0, false, 0, zCentro, 1, P_SALIDA, -1, "SALIDA OESTE");
            int id2 = crearPuerta(0, false, W, zCentro, 1, P_SALIDA, +1, "SALIDA ESTE");
            e.salidas.push_back(id1); e.salidas.push_back(id2);
            e.puertas[id1].zonaA = zPas; e.puertas[id2].zonaA = zPas;
            // principal: centro del lobby
            for (int x = 0; x < W; x++) {}
            int lx = -1;
            for (const Zona& zn : e.zonas) if (zn.piso == 0 && zn.tipo == S_LOBBY) lx = (int)zn.centro.x;
            if (lx >= 0)
            {
                int id3 = crearPuerta(0, true, lx - 2, e.D, 4, P_SALIDA, +1, "SALIDA PRINCIPAL");
                e.puertas[id3].doble = true;
                e.salidas.push_back(id3);
            }
        }
        // 6) esquinas internas del pasillo (extremos): reservar frente a salidas
        for (int idp : e.salidas)
        {
            const Puerta& pu = e.puertas[idp];
            if (pu.piso != p) continue;
            if (pu.horizontal) reservar(p, (float)pu.i, (float)pu.j - 1.5f, (float)pu.i + pu.ancho, (float)pu.j, true);
            else reservar(p, pu.i == 0 ? 0.0f : (float)pu.i - 1.5f, (float)pu.j, pu.i == 0 ? 1.5f : (float)pu.i, (float)pu.j + pu.ancho, true);
        }
        colocarPropsPasillo(p, zPas);
    }

    void construirSala(int p, int lado, int x0, int x1, int tipo, int zPas)
    {
        Piso& pi = e.pisos[p];
        int zA = lado < 0 ? 0 : e.zc1;      // primera fila de la sala
        int zB = lado < 0 ? e.zc0 : e.D;    // fila posterior al fin
        float cx = (x0 + x1) * 0.5f, cz = (zA + zB) * 0.5f;
        int zid = nuevaZona(p, tipo, cx, cz);
        for (int z = zA; z < zB; z++)
            for (int x = x0; x < x1; x++) { pi.tipo[e.idx(x, z)] = C_SALA; pi.zona[e.idx(x, z)] = (int16_t)zid; }
        e.zonas[zid].celdas = (x1 - x0) * (zB - zA);
        // paredes laterales
        fijarMuroV(p, x0, zA, zB); fijarMuroV(p, x1, zA, zB);
        // puerta al pasillo
        int w = x1 - x0;
        int ancho = (tipo == S_LOBBY) ? 4 : ((w % 2 == 0) ? 2 : 1);
        int jb = lado < 0 ? e.zc0 : e.zc1;
        int px = x0 + (w - ancho) / 2;
        if (tipo == S_LOBBY) px = x0 + (w - 4) / 2;
        int idp = crearPuerta(p, true, px, jb, ancho, tipo == S_LOBBY ? P_ARCO : P_OFICINA, lado < 0 ? -1 : +1);
        e.puertas[idp].zonaA = zid; e.puertas[idp].zonaB = zPas;
        const char* nombres[] = { "OFICINAS", "REUNIONES", "COCINA", "SERVIDORES", "BANOS", "ARCHIVO", "RECEPCION", "", "", "DEPOSITO" };
        e.puertas[idp].rotulo = nombres[tipo];
        if (tipo == S_SERVIDORES) { e.puertas[idp].inflamable = false; }
        conectarZonas(zid, zPas);
        // frente de la puerta: libre
        if (lado < 0) reservar(p, (float)px, (float)jb - 1.6f, (float)px + ancho, (float)jb, true);
        else reservar(p, (float)px, (float)jb, (float)px + ancho, (float)jb + 1.6f, true);
        // vecinos de la izquierda: puerta de conexion interna (opcional)
        if (x0 > 0 && tipo != S_BANO && tipo != S_SERVIDORES && tipo != S_LOBBY && !enNucleo(x0 - 1, zA) && az.siguiente() < 0.28f)
        {
            int zl = pi.zona[e.idx(x0 - 1, zA + 3)];
            if (zl >= 0 && e.zonas[zl].tipo != S_BANO && e.zonas[zl].tipo != S_SERVIDORES && e.zonas[zl].tipo != S_NUCLEO && e.zonas[zl].tipo != S_LOBBY)
            {
                int zc = zA + 3;
                if (e.bordeV(p, x0, zc) == 1)
                {
                    int id2 = crearPuerta(p, false, x0, zc, 1, P_OFICINA, +1);
                    e.puertas[id2].zonaA = zid; e.puertas[id2].zonaB = zl;
                    conectarZonas(zid, zl);
                    reservar(p, x0 - 1.0f, (float)zc, x0 + 1.0f, (float)zc + 1, true);
                }
            }
        }
        porAmueblar.push_back([=]() { amueblar(p, lado, x0, x1, zA, zB, tipo, zid); });
    }

    // --- props
    void estacion(int p, float cx, float cz, int rot, int zid)
    {
        // escritorio 1.5 x 0.75 (rot 0/2 -> eje x) con silla del lado abierto
        float sx = 1.5f, sz = 0.75f;
        float sillaZ = (rot == 0) ? +0.75f : -0.75f;
        if (!libre(p, cx - sx * 0.5f, cz - 0.4f, cx + sx * 0.5f, cz + 1.2f * (rot == 0 ? 1 : 0) + 0.4f * (rot == 0 ? 0 : 1)) && false) return;
        float z0 = std::min(cz - sz * 0.5f, cz + sillaZ - 0.3f), z1 = std::max(cz + sz * 0.5f, cz + sillaZ + 0.3f);
        if (!libre(p, cx - sx * 0.5f, z0, cx + sx * 0.5f, z1)) return;
        reservar(p, cx - sx * 0.5f, z0, cx + sx * 0.5f, z1);
        poner(p, PR_ESCRITORIO, cx, cz, sx, sz, rot, true, true, 40.0f, 0.9f, 1.0f, false, zid);
        poner(p, PR_SILLA, cx + (az.siguiente() - 0.5f) * 0.3f, cz + sillaZ, 0.5f, 0.5f, rot, false, true, 14.0f, 0.7f, 1.2f, false, zid);
    }

    void amueblar(int p, int lado, int x0, int x1, int zA, int zB, int tipo, int zid)
    {
        int w = x1 - x0;
        float cx = (x0 + x1) * 0.5f;
        float zFondo = lado < 0 ? 0.0f : (float)e.D;   // pared exterior
        float dirF = lado < 0 ? +1.0f : -1.0f;          // hacia dentro desde el fondo
        float zCor = lado < 0 ? (float)e.zc0 : (float)e.zc1;
        float dirC = -dirF;                              // hacia dentro desde el pasillo
        auto pegadoFondo = [&](float prof) { return zFondo + dirF * prof; };
        auto pegadoPas = [&](float prof) { return zCor + dirC * prof; };
        int rotF = lado < 0 ? 0 : 2;

        if (tipo == S_OFICINA)
        {
            // filas de estaciones: 2 filas, separada
            int rot0 = lado < 0 ? 0 : 2;
            for (float zf : { 1.55f, 4.4f })
                for (float xx = x0 + 1.3f; xx < x1 - 1.0f; xx += 2.1f)
                    if (az.siguiente() < 0.85f)
                    {
                        float zc = lado < 0 ? zf : e.D - zf;
                        estacion(p, xx, zc, rot0, zid);
                    }
            // mobiliario de pared
            if (az.siguiente() < 0.8f) poner(p, PR_ARCHIVADOR, x0 + 0.5f, pegadoFondo(0.4f) + dirF * 0.6f, 0.5f, 0.6f, 0, true, true, 30.0f, 0.9f, 1.0f, true, zid);
            if (az.siguiente() < 0.8f) poner(p, PR_PLANTA, x1 - 0.5f, pegadoFondo(0.5f), 0.5f, 0.5f, 0, true, true, 10.0f, 1.6f, 0.7f, true, zid);
            if (az.siguiente() < 0.5f) poner(p, PR_IMPRESORA, x1 - 1.3f, pegadoFondo(0.45f), 0.6f, 0.5f, rotF, true, true, 12.0f, 1.2f, 1.4f, true, zid);
            poner(p, PR_BASURERO, x0 + 0.4f, pegadoPas(0.35f), 0.3f, 0.3f, 0, false, true, 5.0f, 0.5f, 1.0f, true, zid);
        }
        else if (tipo == S_REUNION)
        {
            float mw = std::min(5.0f, w - 2.6f);
            poner(p, PR_MESA_REUNION, cx, (zA + zB) * 0.5f, mw, 1.4f, 0, true, true, 60.0f, 1.0f, 1.0f, true, zid);
            for (int s = 0; s < 2; s++)
                for (float xx = cx - mw * 0.5f + 0.5f; xx < cx + mw * 0.5f - 0.2f; xx += 0.9f)
                    poner(p, PR_SILLA, xx, (zA + zB) * 0.5f + (s ? 1.0f : -1.0f), 0.45f, 0.45f, s ? 0 : 2, false, true, 14.0f, 0.7f, 1.2f, false, zid);
            poner(p, PR_PLANTA, x0 + 0.5f, pegadoFondo(0.5f), 0.5f, 0.5f, 0, true, true, 10.0f, 1.6f, 0.7f, true, zid);
            poner(p, PR_ESTANTE, x1 - 0.4f, (zA + zB) * 0.5f, 0.4f, 1.6f, 3, true, true, 50.0f, 1.1f, 1.0f, true, zid);
        }
        else if (tipo == S_COCINA)
        {
            poner(p, PR_REFRIGERADOR, x0 + 0.5f, pegadoFondo(0.45f), 0.7f, 0.7f, rotF, true, false, 0.0f, 9.0f, 0.5f, true, zid);
            poner(p, PR_MESON, x0 + 2.1f, pegadoFondo(0.4f), 2.2f, 0.7f, rotF, true, true, 25.0f, 1.3f, 1.2f, true, zid);
            poner(p, PR_DISPENSADOR, x1 - 0.5f, pegadoFondo(0.4f), 0.4f, 0.4f, 0, true, false, 0.0f, 9.0f, 0.4f, true, zid);
            float mz = (zA + zB) * 0.5f;
            poner(p, PR_MESA_REUNION, cx, mz + dirF * 0.3f, 1.8f, 1.0f, 0, true, true, 35.0f, 1.0f, 1.0f, true, zid);
            for (float s : { -0.75f, 0.0f, 0.75f }) { poner(p, PR_SILLA, cx + s, mz + dirF * 0.3f - 0.8f, 0.45f, 0.45f, 2, false, true, 14.0f, 0.7f, 1.2f, false, zid); }
        }
        else if (tipo == S_SERVIDORES)
        {
            for (float xx = x0 + 0.8f; xx < x1 - 0.5f; xx += 1.0f)
            {
                poner(p, PR_SERVIDOR, xx, pegadoFondo(0.5f) + dirF * 0.5f, 0.7f, 0.9f, 0, true, true, 18.0f, 1.8f, 2.4f, true, zid);
                poner(p, PR_SERVIDOR, xx, pegadoFondo(0.5f) + dirF * 2.6f, 0.7f, 0.9f, 0, true, true, 18.0f, 1.8f, 2.4f, true, zid);
            }
        }
        else if (tipo == S_BANO)
        {
            int d = (x0 == 0) ? -1 : 1;   // 1: pared izquierda, -1: derecha (evita ventanas)
            for (int k = 0; k < 4; k++)
                poner(p, PR_CUBICULO, (d > 0 ? x0 : x1) + d * 0.67f, zFondo + dirF * (0.57f + k), 1.2f, 1.0f, d > 0 ? 1 : 3, true, false, 0.0f, 9.0f, 0.2f, false, zid);
            for (float xx = x0 + 1.0f; xx < x1 - 0.8f; xx += 1.2f)
                poner(p, PR_LAVAMANOS, xx, pegadoPas(0.33f), 0.7f, 0.5f, lado < 0 ? 2 : 0, true, false, 0.0f, 9.0f, 0.2f, true, zid);
        }
        else if (tipo == S_ARCHIVO)
        {
            for (float zz : { 1.0f, 2.6f, 4.2f })
            {
                float zc = lado < 0 ? zz + 0.3f : e.D - zz - 0.3f;
                for (float xx = x0 + 1.0f; xx < x1 - 0.8f; xx += 1.2f)
                    if (az.siguiente() < 0.9f) poner(p, PR_ESTANTE, xx, zc, 1.0f, 0.45f, lado < 0 ? 0 : 2, true, true, 55.0f, 0.8f, 1.3f, true, zid);
            }
        }
        else if (tipo == S_DEPOSITO)
        {
            for (int k = 0; k < 7; k++)
            {
                float xx = x0 + 0.8f + az.siguiente() * (w - 1.6f);
                float zz = (lado < 0) ? 0.8f + az.siguiente() * 4.0f : e.D - 0.8f - az.siguiente() * 4.0f;
                poner(p, PR_CAJAS, xx, zz, 0.8f, 0.8f, 0, true, true, 30.0f, 0.8f, 1.2f, true, zid);
            }
        }
        else if (tipo == S_LOBBY)
        {
            poner(p, PR_RECEPCION, cx, (zA + zB) * 0.5f + 1.4f, 3.2f, 0.9f, 2, true, true, 45.0f, 1.0f, 1.0f, true, zid);
            poner(p, PR_SOFA, x0 + 1.4f, e.D - 1.2f - 0.3f, 1.8f, 0.8f, 2, true, true, 55.0f, 0.7f, 2.0f, true, zid);
            poner(p, PR_SOFA, x1 - 1.4f, e.D - 1.5f, 1.8f, 0.8f, 2, true, true, 55.0f, 0.7f, 2.0f, true, zid);
            poner(p, PR_PLANTA, x0 + 0.5f, zA + 0.7f, 0.5f, 0.5f, 0, true, true, 10.0f, 1.6f, 0.7f, true, zid);
            poner(p, PR_PLANTA, x1 - 0.5f, zA + 0.7f, 0.5f, 0.5f, 0, true, true, 10.0f, 1.6f, 0.7f, true, zid);
            poner(p, PR_COLUMNA, x0 + 3.0f, zA + 3.0f, 0.5f, 0.5f, 0, true, false, 0.0f, 9.0f, 0.1f, true, zid);
            poner(p, PR_COLUMNA, x1 - 3.0f, zA + 3.0f, 0.5f, 0.5f, 0, true, false, 0.0f, 9.0f, 0.1f, true, zid);
        }
        // extintor opcional en sala grande, junto a la puerta
        if ((tipo == S_OFICINA || tipo == S_COCINA || tipo == S_SERVIDORES) && az.siguiente() < 0.5f)
            poner(p, PR_EXTINTOR, x1 - 0.4f, pegadoPas(0.2f), 0.2f, 0.2f, lado < 0 ? 2 : 0, false, false, 0, 9, 0, true, zid);
    }

    void colocarPropsPasillo(int p, int zPas)
    {
        auto hayPared = [&](float x, bool norte)
            {
                int j = norte ? e.zc0 : e.zc1;
                return e.bordeH(p, (int)(x - 0.3f), j) == 1 && e.bordeH(p, (int)(x + 0.3f), j) == 1;
            };

        for (int k = 0; k < 4; k++)
        {
            float x = 6.0f + az.siguiente() * (e.W - 12.0f);
            bool norte = az.siguiente() < 0.5f;
            float z = norte ? e.zc0 + 0.18f : e.zc1 - 0.18f;
            if (hayPared(x, norte) && libre(p, x - 0.2f, z - 0.2f, x + 0.2f, z + 0.2f))
            {
                reservar(p, x - 0.3f, z - 0.3f, x + 0.3f, z + 0.3f);
                poner(p, PR_EXTINTOR, x, z, 0.2f, 0.2f, norte ? 0 : 2, false, false, 0, 9, 0, false, zPas);
            }
        }
        for (int k = 0; k < 3; k++)
        {
            float x = 8.0f + az.siguiente() * (e.W - 16.0f);
            bool norte = az.siguiente() < 0.5f;
            float z = norte ? e.zc0 + 0.45f : e.zc1 - 0.45f;
            int tipo = (k == 0) ? PR_DISPENSADOR : PR_PLANTA;
            bool infl = tipo != PR_DISPENSADOR;
            if (!hayPared(x, norte)) continue;
            poner(p, tipo, x, z, 0.5f, 0.5f, norte ? 0 : 2, true, infl, infl ? 14.0f : 0.0f, infl ? 1.4f : 9.0f, 0.7f, true, zPas);
        }
    }

    // --- luces
    void colocarLucesPiso(int p)
    {
        Piso& pi = e.pisos[p];
        for (size_t zi = 0; zi < e.zonas.size(); zi++)
        {
            const Zona& zn = e.zonas[zi];
            if (zn.piso != p) continue;
            if (zn.tipo == S_PASILLO)
            {
                for (float x = 3.0f; x < e.W; x += 5.0f)
                {
                    Lampara l; l.piso = p; l.zona = (int)zi; l.pos = glm::vec3(x, ALTO_LIBRE - 0.05f, (e.zc0 + e.zc1) * 0.5f); l.tipo = 0; pi.lamparas.push_back(l);
                }
                for (float x = 12.0f; x < e.W; x += 12.0f)
                {
                    Lampara l; l.piso = p; l.zona = (int)zi; l.pos = glm::vec3(x, 2.5f, e.zc0 + 0.1f); l.tipo = 1; pi.lamparas.push_back(l);
                }
            }
            else if (zn.tipo == S_NUCLEO)
            {
                for (const Nucleo& n : e.nucleos)
                    if (std::fabs(n.aMundo(2.0f, 3.5f).x - zn.centro.x) < 0.1f && std::fabs(n.aMundo(2.0f, 3.5f).y - zn.centro.y) < 0.1f)
                    {
                        glm::vec2 a = n.aMundo(2.0f, 0.9f), b = n.aMundo(2.0f, 6.8f);
                        Lampara l; l.piso = p; l.zona = (int)zi; l.tipo = 1;
                        l.pos = glm::vec3(a.x, 2.6f, a.y); pi.lamparas.push_back(l);
                        l.pos = glm::vec3(b.x, 2.8f, b.y); pi.lamparas.push_back(l);
                    }
            }
            else
            {
                // sala: lamparas cada ~4 m en x
                int x0 = 9999, x1 = -1, z0 = 9999, z1 = -1;
                for (int z = 0; z < e.D; z++) for (int x = 0; x < e.W; x++)
                    if (pi.zona[e.idx(x, z)] == (int16_t)zi) { x0 = std::min(x0, x); x1 = std::max(x1, x + 1); z0 = std::min(z0, z); z1 = std::max(z1, z + 1); }
                if (x1 < 0) continue;
                int n = std::max(1, (x1 - x0) / 4);
                for (int k = 0; k < n; k++)
                {
                    Lampara l; l.piso = p; l.zona = (int)zi; l.tipo = 0;
                    l.pos = glm::vec3(x0 + (k + 0.5f) * (x1 - x0) / n, ALTO_LIBRE - 0.05f, (z0 + z1) * 0.5f);
                    pi.lamparas.push_back(l);
                }
            }
        }

        // alarma/estrobo junto a cada puerta de nucleo y salidas
        for (const Nucleo& n : e.nucleos)
        {
            Lampara l; l.piso = p; l.zona = 0; l.tipo = 2;
            glm::vec2 c = n.aMundo(2.0f, 0.0f);
            l.pos = glm::vec3(c.x, 2.7f, (e.zc0 + e.zc1) * 0.5f);
            for (size_t zi = 0; zi < e.zonas.size(); zi++) if (e.zonas[zi].piso == p && e.zonas[zi].tipo == S_PASILLO) l.zona = (int)zi;
            pi.lamparas.push_back(l);
        }
    }

    // --- colisiones
    void calcularColisionadores()
    {
        for (int p = 0; p < e.nPisos; p++)
        {
            Piso& pi = e.pisos[p];
            float g = GROSOR * 0.5f;
            for (int j = 0; j <= e.D; j++)
            {
                int x = 0;
                while (x < e.W)
                {
                    if (e.bordeH(p, x, j) != 1) { x++; continue; }
                    int xs = x;
                    while (x < e.W && e.bordeH(p, x, j) == 1) x++;
                    pi.muros.push_back({ xs - g, j - g, x + g, j + g });
                }
            }
            for (int i = 0; i <= e.W; i++)
            {
                int z = 0;
                while (z < e.D)
                {
                    if (e.bordeV(p, i, z) != 1) { z++; continue; }
                    int zs = z;
                    while (z < e.D && e.bordeV(p, i, z) == 1) z++;
                    pi.muros.push_back({ i - g, zs - g, i + g, z + g });
                }
            }
        }
    }

    // --- bloqueos y validacion
    bool hayRutaDesdeCualquier()
    {
        // toda celda caminable debe tener ruta de salida (sin contar atascadas) en el diseno sin bloqueos
        std::vector<int> d = campoDistancias(e, true);
        for (int p = 0; p < e.nPisos; p++)
            for (int z = 0; z < e.D; z++)
                for (int x = 0; x < e.W; x++)
                    if (e.pisos[p].tipo[e.idx(x, z)] != C_VACIO && d[nodoId(e, p, x, z)] < 0) return false;
        return true;
    }

    void bloquear(const Dificultad& dif)
    {
        int n = dif.bloqueo <= 0 ? 0 : (dif.bloqueo == 1 ? 1 : 3);
        if (n <= 0) return;

        auto tieneRutaTodosLosPisos = [&]() -> bool
            {
                std::vector<int> d = campoDistancias(e, false);
                for (int p = 0; p < e.nPisos; p++)
                {
                    bool algun = false;
                    for (int z = 0; z < e.D && !algun; z++)
                        for (int x = 0; x < e.W && !algun; x++)
                            if (e.pisos[p].tipo[e.idx(x, z)] == C_PASILLO && d[nodoId(e, p, x, z)] >= 0)
                                algun = true;
                    if (!algun) return false;
                }
                return true;
            };

        for (int k = 0; k < n; k++)
        {
            bool nucleo = !e.nucleos.empty() && az.siguiente() < 0.65f;
            if (nucleo)
            {
                int ni = az.entero((int)e.nucleos.size());
                int p = az.entero(e.nPisos);
                int idp = (p >= 0 && p < 8) ? e.nucleos[ni].puerta[p] : -1;
                if (idp >= 0 && idp < (int)e.puertas.size())
                {
                    bool prevAtascada = e.puertas[idp].atascada;
                    bool prevAtascadoNuc = e.nucleos[ni].atascadoEnPiso[p];
                    e.puertas[idp].atascada = true;
                    e.nucleos[ni].atascadoEnPiso[p] = true;
                    if (!tieneRutaTodosLosPisos())
                    {
                        e.puertas[idp].atascada = prevAtascada;
                        e.nucleos[ni].atascadoEnPiso[p] = prevAtascadoNuc;
                    }
                }
            }
            else if (!e.salidas.empty())
            {
                int s = e.salidas[az.entero((int)e.salidas.size())];
                if (s >= 0 && s < (int)e.puertas.size())
                {
                    bool prevAtascada = e.puertas[s].atascada;
                    e.puertas[s].atascada = true;
                    if (!tieneRutaTodosLosPisos())
                    {
                        e.puertas[s].atascada = prevAtascada;
                    }
                }
            }
        }
    }
    
    // --- carteles
    void carteles()
    {
        std::vector<int> d = campoDistancias(e, true);   // el cartel no sabe que hay bloqueos
        float zN = e.zc0 + 0.06f, zS = e.zc1 - 0.06f;
        for (int p = 0; p < e.nPisos; p++)
        {
            Piso& pi = e.pisos[p];

            // hay pared maciza detras de un cartel centrado en cx? (sur=true -> pared sur del pasillo)
            auto paredLibre = [&](float cx, bool sur, float semiancho) -> bool
                {
                    int j = sur ? e.zc1 : e.zc0;
                    for (float dx = -semiancho; dx <= semiancho + 0.001f; dx += 0.25f)
                    {
                        int xi = (int)std::floor(cx + dx);
                        if (xi < 0 || xi >= e.W || e.bordeH(p, xi, j) != 1) return false;
                    }
                    return true;
                };
            // choca con otro cartel ya puesto en la misma pared?
            auto choca = [&](float cx, float z, float ancho) -> bool
                {
                    for (const Cartel& o : pi.carteles)
                        if (std::fabs(o.pos.z - z) < 0.3f && std::fabs(o.pos.x - cx) < (o.ancho + ancho) * 0.5f + 0.4f) return true;
                    return false;
                };

            // sobre cada puerta de nucleo (escalera)
            for (const Nucleo& n : e.nucleos)
            {
                int idp = n.puerta[p];
                glm::vec2 cc = n.aMundo(2.0f, 0.0f);
                float zCara = cc.y + (n.lado < 0 ? 0.08f : -0.08f);
                glm::vec3 normCara(0.0f, 0.0f, n.lado < 0 ? 1.0f : -1.0f);

                float xPuerta = (idp >= 0 && idp < (int)e.puertas.size()) ? e.puertas[idp].centro.x : cc.x;
                bool puertaALaDerecha = (xPuerta >= n.x0 + 1.5f);
                float xNum = puertaALaDerecha ? (n.x0 + 0.85f) : (n.x0 + 3.15f);

                Cartel c; c.piso = p; c.textura = "nucleo.png"; c.ancho = 0.9f; c.alto = 0.34f; c.elevacion = 2.45f;
                c.pos = glm::vec3(xPuerta, 0.0f, zCara);
                c.normal = normCara;
                pi.carteles.push_back(c);

                Cartel num; num.piso = p; num.textura = "piso" + std::to_string(p + 1) + ".png";
                num.ancho = 0.55f; num.alto = 0.27f; num.elevacion = 2.05f;
                num.pos = glm::vec3(xNum, 0.0f, zCara);
                num.normal = normCara;
                pi.carteles.push_back(num);

                // dentro del nucleo, en el muro del fondo
                Cartel in; in.piso = p; in.textura = "piso" + std::to_string(p + 1) + ".png";
                in.ancho = 1.0f; in.alto = 0.42f; in.elevacion = 2.45f;
                glm::vec2 f = n.aMundo(2.0f, 6.88f);
                in.pos = glm::vec3(f.x, 0.0f, f.y);
                in.normal = normCara;
                in.emisivo = false;
                pi.carteles.push_back(in);
            }

            // SALIDA real (planta baja)
            if (p == 0)
                for (int idp : e.salidas)
                {
                    const Puerta& pu = e.puertas[idp];
                    Cartel c; c.piso = 0; c.textura = "salida.png"; c.ancho = 0.9f; c.alto = 0.34f; c.elevacion = 2.5f;
                    if (pu.horizontal) { c.pos = glm::vec3(pu.i + pu.ancho * 0.5f, 0, e.D - 0.1f); c.normal = glm::vec3(0, 0, -1); }
                    else if (pu.i == 0) { c.pos = glm::vec3(0.1f, 0, pu.j + pu.ancho * 0.5f); c.normal = glm::vec3(1, 0, 0); }
                    else { c.pos = glm::vec3(e.W - 0.1f, 0, pu.j + pu.ancho * 0.5f); c.normal = glm::vec3(-1, 0, 0); }
                    pi.carteles.push_back(c);
                }

            // FLECHAS de direccion
            const int   SEP_MIN = 13;
            const float RADIO_PUERTA = 4.5f;
            std::vector<float> xsPuertas;
            for (const Nucleo& n : e.nucleos) xsPuertas.push_back(n.x0 + 2.0f);
            if (p == 0) { xsPuertas.push_back(0.0f); xsPuertas.push_back((float)e.W); }

            auto estorbaLampara = [&](float cx, bool norte)
                {
                    float zp = norte ? zN : zS;
                    for (const Lampara& l : pi.lamparas)
                        if (l.tipo == 1 && std::fabs(l.pos.x - cx) < 1.3f && std::fabs(l.pos.z - zp) < 0.6f) return true;
                    return false;
                };

            int zc = e.zc0 + 1;
            int ultimoX = -1000, paso = 0;
            for (int x = 5; x < e.W - 4; x++)
            {
                if (x - ultimoX < SEP_MIN) continue;
                float cx = x + 0.5f;
                bool cerca = false;
                for (float xp : xsPuertas) if (std::fabs(cx - xp) < RADIO_PUERTA) { cerca = true; break; }
                if (cerca) continue;

                int dc = d[nodoId(e, p, x, zc)];
                if (dc < 0) continue;
                int dl = d[nodoId(e, p, x - 1, zc)];
                int dr = d[nodoId(e, p, x + 1, zc)];
                int dir = 0;
                if (dl >= 0 && dl < dc && (dr < 0 || dl <= dr)) dir = -1;
                else if (dr >= 0 && dr < dc) dir = +1;
                if (dir == 0) continue;

                // lado preferido; si ahi no hay pared o hay lampara, probar el otro
                bool norte = (paso % 2 == 0);
                if (!paredLibre(cx, !norte, 0.45f) || estorbaLampara(cx, norte)) norte = !norte;
                if (!paredLibre(cx, !norte, 0.45f) || estorbaLampara(cx, norte)) continue;

                Cartel c; c.piso = p; c.ancho = 0.75f; c.alto = 0.28f; c.elevacion = 2.3f;
                c.pos = glm::vec3(cx, 0, norte ? zN : zS);
                c.normal = glm::vec3(0, 0, norte ? 1.0f : -1.0f);
                glm::vec3 der = glm::cross(glm::vec3(0, 1, 0), c.normal);
                bool derecha = (der.x * dir) > 0;
                c.textura = derecha ? "salida_der.png" : "salida_izq.png";
                pi.carteles.push_back(c);
                ultimoX = x; paso++;
            }

            // cartel de ascensor
            {
                const float AW = 0.5f;
                bool puesto = false;
                for (int k = 0; k < e.W / 2 && !puesto; k++)
                    for (int sgn = -1; sgn <= 1 && !puesto; sgn += 2)
                    {
                        float cx = e.W * 0.5f + sgn * k;
                        if (!paredLibre(cx, true, AW * 0.5f + 0.2f) || choca(cx, zS, AW)) continue;
                        Cartel asc; asc.piso = p; asc.textura = "ascensor.png"; asc.ancho = AW; asc.alto = 0.19f; asc.elevacion = 1.6f; asc.emisivo = false;
                        asc.pos = glm::vec3(cx, 0, zS); asc.normal = glm::vec3(0, 0, -1);
                        pi.carteles.push_back(asc);
                        puesto = true;
                    }
            }

            // rotulo sobre cada extintor
            for (const Prop& pr : pi.props)
                if (pr.tipo == PR_EXTINTOR)
                {
                    Cartel c; c.piso = p; c.textura = "extintor.png"; c.ancho = 0.4f; c.alto = 0.15f; c.elevacion = 1.95f; c.emisivo = false;
                    float haciaFuera = (pr.rot == 2) ? -1.0f : 1.0f;
                    c.pos = glm::vec3(pr.pos.x, 0, std::round(pr.pos.z) + haciaFuera * 0.08f); c.normal = glm::vec3(0, 0, haciaFuera);
                    pi.carteles.push_back(c);
                }
        }
    }
};

inline void generarEdificio(Edificio& e, const Dificultad& dif, uint32_t semilla)
{
    for (int intento = 0; intento < 12; intento++)
    {
        Edificio nuevo;
        nuevo.semilla = semilla + intento * 7919u;
        Generador g(nuevo, nuevo.semilla);
        g.generar(dif);
        // validacion: sin bloqueos toda celda debe poder salir
        for (auto& pu : nuevo.puertas) (void)pu;
        std::vector<int> d = campoDistancias(nuevo, true);
        bool ok = true;
        for (int p = 0; p < nuevo.nPisos && ok; p++)
            for (int z = 0; z < nuevo.D && ok; z++)
                for (int x = 0; x < nuevo.W && ok; x++)
                    if (nuevo.pisos[p].tipo[nuevo.idx(x, z)] != C_VACIO && d[nodoId(nuevo, p, x, z)] < 0) ok = false;
        if (ok) { e = nuevo; return; }
    }
    // ultimo recurso (no deberia ocurrir)
    Generador g(e, semilla); g.generar(dif);
}