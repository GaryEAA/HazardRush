#pragma once

#include "../Escenario.h"
#include "../Efectos.h"
#include "../Ajustes.h"    
#include "Edificio.h"
#include "Generador.h"
#include "Jugador.h"
#include "Humo.h"
#include "Fuego.h"
#include "DibujoEdificio.h"
#include "DibujoProps.h"
#include "HUDIncendio.h"

class EscenarioIncendio : public Escenario
{
public:
    Edificio edificio;
    DibujoEdificio dibujo;
    SistemaHumo humo;
    SistemaFuego fuego;
    Particulas particulas;
    Jugador jug;
    Camera cam;
    Ambiente amb;
    Billboards bbLlamas, bbHumo;
    MallaDinamica mallaHumo;
    DatosHUD datos;
    Dificultad dif;
    Azar az;

    EstadoJuego est = JUGANDO;
    Resultado res;
    float t = 0.0f;
    bool alarma = false, energia = true;
    float tCorte = 20.0f;
    float velBase = 1.0f, humoBase = 1.0f;
    std::string salidaUsada;
    float danoHumo = 0.0f, danoFuego = 0.0f;
    float tMensaje = 0.0f; std::string mensaje;
    float acumHumoMalla = 1.0f;
    int pisoInicial = 0;
    bool primerCorte = false, primerFuego = false;
    float tiempoAgachado = 0.0f, tiempoEnHumo = 0.0f;
    bool vioMapa = false;
    bool ventilacionAvisada = false;

    const char* nombre() const override { return "Incendio en oficinas"; }
    const char* resumen() const override { return "Edificio (en la version inicial: 1 piso): encuentra la salida antes de que el humo y el fuego te alcancen."; }
    EstadoJuego estado() const override { return est; }
    Resultado resultado() const override { return res; }
    Camera* camara() override { return &cam; }
    Ambiente ambiente() const override { return amb; }

    void mensajeTemporal(const std::string& m, float dur = 3.0f) { mensaje = m; tMensaje = dur; }

    // --- inicio
    bool posLibre(int p, float x, float z, float r) const
    {
        glm::vec2 q(x, z);
        const Piso& pi = edificio.pisos[p];
        for (const Colisionador& c : pi.muros) { glm::vec2 a = q; if (empujar(a, r, c)) return false; }
        for (const Prop& pr : pi.props) { glm::vec2 a = q; if (pr.solido && empujar(a, r, cajaProp(pr))) return false; }
        for (const Puerta& pu : edificio.puertas) { if (pu.piso != p || pu.tipo == P_ARCO) continue; glm::vec2 a = q; if (empujar(a, r, cajaPuerta(pu))) return false; }
        return true;
    }

    // Flood-fill fino (0.25 m): el jugador debe poder llegar caminando hasta el pasillo (no quedar encerrado por muebles)
    bool alcanzaPasillo(int p, float x0, float z0) const
    {
        const float h = 0.25f;
        int nx = (int)(edificio.W / h), nz = (int)(edificio.D / h);
        std::vector<uint8_t> vis(nx * nz, 0);
        std::vector<int> pila;
        auto id = [&](int i, int j) { return j * nx + i; };
        int si = (int)(x0 / h), sj = (int)(z0 / h);
        pila.push_back(id(si, sj)); vis[id(si, sj)] = 1;
        int iter = 0;
        while (!pila.empty() && iter++ < 60000)
        {
            int c = pila.back(); pila.pop_back();
            int i = c % nx, j = c / nx;
            float x = (i + 0.5f) * h, z = (j + 0.5f) * h;
            if (z >= edificio.zc0 + 0.5f && z <= edificio.zc1 - 0.5f) return true;
            const int di[4] = { 1, -1, 0, 0 }, dj[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++)
            {
                int a = i + di[k], b = j + dj[k];
                if (a < 0 || b < 0 || a >= nx || b >= nz || vis[id(a, b)]) continue;
                float px = (a + 0.5f) * h, pz = (b + 0.5f) * h;
                // las puertas se consideran abiertas (el jugador las abre)
                glm::vec2 q(px, pz); bool bloq = false;
                const Piso& pi = edificio.pisos[p];
                for (const Colisionador& cc : pi.muros) { glm::vec2 t = q; if (empujar(t, 0.27f, cc)) { bloq = true; break; } }
                if (!bloq) for (const Prop& pr : pi.props) { if (!pr.solido) continue; glm::vec2 t = q; if (empujar(t, 0.27f, cajaProp(pr))) { bloq = true; break; } }
                if (bloq) continue;
                vis[id(a, b)] = 1; pila.push_back(id(a, b));
            }
        }
        return false;
    }

    void iniciar(const Dificultad& d, uint32_t semilla) override
    {
        dif = d; az = Azar(semilla * 2654435761u + 17u);
        est = JUGANDO; res = Resultado(); t = 0; alarma = false; energia = true; primerCorte = false; primerFuego = false;
        tiempoAgachado = tiempoEnHumo = 0; vioMapa = false; ventilacionAvisada = false; danoHumo = danoFuego = 0; tMensaje = 0;
        particulas.lista.clear();
        dibujo = DibujoEdificio();
        jug = Jugador();

        int pStart = 0, sx = 0, sz = 0; std::vector<int> distSalida;
        for (int intento = 0; intento < 20; intento++)
        {
            edificio = Edificio();
            generarEdificio(edificio, d, semilla + intento * 104729u);
            distSalida = campoDistancias(edificio, false);
            // piso inicial: casi siempre un piso alto
            int nP = edificio.nPisos;
            pStart = (nP == 1 || az.siguiente() < 0.15f) ? 0 : 1 + az.entero(nP - 1);
            bool ok = false;
            for (int k = 0; k < 400 && !ok; k++)
            {
                int x = az.entero(edificio.W), z = az.entero(edificio.D);
                int tz = edificio.pisos[pStart].zona[edificio.idx(x, z)] >= 0 ? edificio.zonas[edificio.pisos[pStart].zona[edificio.idx(x, z)]].tipo : -1;
                if (tz != S_OFICINA && tz != S_REUNION && tz != S_ARCHIVO && tz != S_COCINA && tz != S_DEPOSITO) continue;
                if (!posLibre(pStart, x + 0.5f, z + 0.5f, 0.45f)) continue;
                int dd = distSalida[nodoId(edificio, pStart, x, z)];
                if (dd < 24 + 4 * d.fuego) continue;
                if (!alcanzaPasillo(pStart, x + 0.5f, z + 0.5f)) continue;
                sx = x; sz = z; ok = true;
            }
            if (ok) break;
        }
        pisoInicial = pStart;
        jug.pos = glm::vec3(sx + 0.5f, pStart * ALTO_PISO, sz + 0.5f);
        jug.piso = pStart;
        // mirar hacia el pasillo
        float yaw = (sz < edificio.zc0) ? 90.0f : -90.0f;
        cam = Camera(glm::vec3(jug.pos.x, jug.pos.y + 1.62f, jug.pos.z), glm::vec3(0, 1, 0), yaw, 0.0f);

        humo.iniciar(edificio);
        float vel[3] = { 0.8f, 1.4f, 2.4f };
        fuego.iniciar(edificio, vel[std::max(0, std::min(2, d.fuego))]);
        {
            float fh[3] = { 1.0f, 1.5f, 2.2f };
            fuego.factorHumo = fh[std::max(0, std::min(2, d.visibilidad))];
            velBase = fuego.velocidad; humoBase = fuego.factorHumo; aplicarAjustes();
        }
        elegirOrigenFuego(pStart, sx, sz);
        // el incendio ya lleva un rato cuando suena la alarma (mas tiempo = mas dificil)
        { float previo[3] = { 25.0f, 40.0f, 60.0f }; float tp = previo[std::max(0, std::min(2, d.fuego))]; for (float x = 0; x < tp; x += 0.1f) { fuego.actualizar(0.1f, humo); humo.actualizar(0.1f); } }
        tCorte = 16.0f + az.siguiente() * 12.0f;
        mensajeTemporal("ALARMA! Sal del edificio. Mira los carteles verdes.", 5.0f);
    }

    void elegirOrigenFuego(int pStart, int sx, int sz)
    {
        std::vector<int> dd = distanciasDesde(edificio, pStart, sx, sz, false);
        std::vector<int> dSal = campoDistancias(edificio, false);
        int dRuta = dSal[nodoId(edificio, pStart, sx, sz)];
        struct Cand { int p; int idx; int dist; };
        std::vector<Cand> cands;
        int zonaJug = edificio.pisos[pStart].zona[edificio.idx(sx, sz)];
        for (int lim = 0; lim < 3 && cands.empty(); lim++)
        {
            int minD = lim == 0 ? 8 : (lim == 1 ? 6 : 2), maxD = lim == 0 ? 26 : 60;
            for (int p = std::max(0, pStart - 1); p <= pStart; p++)
                for (size_t i = 0; i < edificio.pisos[p].props.size(); i++)
                {
                    const Prop& pr = edificio.pisos[p].props[i];
                    if (!pr.inflamable || pr.comb < 25.0f || pr.zona == zonaJug) continue;   // el origen debe tener combustible suficiente
                    int x = (int)pr.pos.x, z = (int)pr.pos.z;
                    if (!edificio.dentro(x, z)) continue;
                    int d = dd[nodoId(edificio, p, x, z)];
                    if (d < minD || d > maxD) continue;
                    // preferir objetos cerca de la ruta mas corta hacia la salida (el fuego se interpone)
                    int ds = dSal[nodoId(edificio, p, x, z)];
                    if (lim == 0 && (ds < 0 || d + ds > dRuta + 2)) continue;
                    int zt = pr.zona >= 0 ? edificio.zonas[pr.zona].tipo : -1;
                    if (zt == S_NUCLEO) continue;
                    if (p != pStart && az.siguiente() < 0.6f) continue;   // mas probable en el mismo piso
                    cands.push_back({ p, (int)i, d });
                }
        }
        if (cands.empty()) { cands.push_back({ pStart, 0, 0 }); }
        Cand c = cands[az.entero((int)cands.size())];
        fuego.encender(edificio.pisos[c.p].props[c.idx], 0.3f);
        // la puerta de la sala en llamas queda abierta (alguien salio corriendo): el humo sale al pasillo
        int zf = edificio.pisos[c.p].props[c.idx].zona;
        for (Puerta& pu : edificio.puertas) if ((pu.zonaA == zf || pu.zonaB == zf) && pu.tipo == P_OFICINA && !pu.atascada) pu.abierta = pu.objetivo = 1.0f;
    }

    // --- actualizacion
    void actualizar(const Entradas& in, float dt) override
    {
        t += dt;
        // ---- mouse (clase Camera)
        cam.ProcessMouseMovement(in.mouseX, in.mouseY);

        // ---- eventos de tiempo
        if (!alarma && t > 2.0f) alarma = true;
        if (energia && t > tCorte + ajustes().corteExtra) { energia = false; mensajeTemporal("SE CORTO LA LUZ - enciende tu linterna [F]", 4.0f); }
        if (tMensaje > 0) tMensaje -= dt;

        if (est == JUGANDO) moverJugador(in, dt);

        // ---- simulacion
        aplicarAjustes();
        fuego.actualizar(dt, humo);
        humo.actualizar(dt);
        // ductos de ventilacion: pasado un tiempo reparten humo por todo el edificio (quedarse escondido ya no sirve xd)
        {
            float tV[3] = { 80.0f, 60.0f, 45.0f };
            float t0 = tV[std::max(0, std::min(2, dif.fuego))] * ajustes().ventMult;
            if (t > t0)
            {
                float r = 0.0035f * fuego.factorHumo * (1.0f + (t - t0) / 60.0f) * dt;
                for (int p = 0; p < edificio.nPisos; p++)
                    for (int c = 0; c < edificio.W * edificio.D; c++)
                        if (edificio.pisos[p].tipo[c] != C_VACIO) humo.d[p][c] = std::min(1.0f, humo.d[p][c] + r);
                if (!ventilacionAvisada) { ventilacionAvisada = true; mensajeTemporal("El humo entra por los ductos de ventilacion: no te quedes!", 4.0f); }
            }
        }
        actualizarPuertas(dt);
        actualizarJugadorDano(dt);
        if (in.linterna) jug.linterna = !jug.linterna;
        if (in.interactuar && est == JUGANDO) interactuar();
        if (in.mapa) { datos.mostrarPlano = !datos.mostrarPlano; if (datos.mostrarPlano) vioMapa = true; }
        if (est == JUGANDO) usarExtintor(in, dt);
        emitirParticulas(dt);
        float techo = jug.piso * ALTO_PISO + ALTO_LIBRE;
        particulas.actualizar(dt, techo);
        llenarInfo();
        comprobarFin();
        armarAmbiente();
    }

    void aplicarAjustes()
    {
        const Ajustes& a = ajustes();
        fuego.velocidad = velBase * a.velFuego;
        fuego.factorHumo = humoBase * a.humo;
        fuego.kCalor = a.kCalor;
        fuego.kConsumo = a.kConsumo;
    }

    void llenarInfo()
    {
        InfoDebug& i = ajustes().info;
        i.piso = jug.piso; i.nPisos = edificio.nPisos; i.salud = jug.salud; i.t = t;
        i.energia = energia; i.alarma = alarma;
        int n = 0;
        for (int p = 0; p < edificio.nPisos; p++) for (const Prop& pr : edificio.pisos[p].props) if (pr.estado == 1) n++;
        i.ardiendo = n;
    }

    void moverJugador(const Entradas& in, float dt)
    {
        jug.agachado = in.agachar;
        jug.corriendo = in.correr && !jug.agachado && jug.resistencia > 1.0f && (in.avance != 0 || in.lateral != 0);
        float vel = (jug.agachado ? 1.35f : (jug.corriendo ? 4.3f : 2.6f)) * ajustes().velCamina;
        glm::vec3 f(cam.Front.x, 0, cam.Front.z); f = glm::normalize(f);
        glm::vec3 r(cam.Right.x, 0, cam.Right.z); r = glm::normalize(r);
        glm::vec3 dir = f * in.avance + r * in.lateral;
        float l = glm::length(dir);
        if (l > 0.01f) dir /= l;
        glm::vec2 delta(dir.x * vel * dt, dir.z * vel * dt);
        std::vector<int> tocadas;
        glm::vec3 antes = jug.pos;
        // ejes separados para deslizar
        bool m1 = Fisica::mover(edificio, jug, delta, 0.28f, &tocadas);
        if (!m1) { Fisica::mover(edificio, jug, glm::vec2(delta.x, 0), 0.28f, &tocadas) || Fisica::mover(edificio, jug, glm::vec2(0, delta.y), 0.28f, &tocadas); }
        float recorrido = glm::length(glm::vec2(jug.pos.x - antes.x, jug.pos.z - antes.z));
        jug.vel = recorrido / std::max(dt, 1e-4f);
        for (int id : tocadas)
        {
            Puerta& pu = edificio.puertas[id];
            if (pu.atascada) { if (tMensaje <= 0) mensajeTemporal(pu.tipo == P_SALIDA || pu.tipo == P_CORTAFUEGO ? "BLOQUEADA: busca otra ruta" : "La puerta esta trabada", 2.0f); }
            else if (pu.objetivo < 0.5f) { pu.objetivo = 1.0f; pu.tAbierta = 0.0f; }
        }
        jug.piso = std::max(0, std::min(edificio.nPisos - 1, (int)std::floor(jug.pos.y / ALTO_PISO + 0.02f)));
        if (jug.corriendo) jug.resistencia = std::max(0.0f, jug.resistencia - 18.0f * dt);
        else jug.resistencia = std::min(100.0f, jug.resistencia + 12.0f * dt);
        float objetivoOjos = jug.agachado ? 1.05f : 1.62f;
        jug.ojos += (objetivoOjos - jug.ojos) * std::min(1.0f, 9.0f * dt);
        jug.pasos += recorrido * 2.2f;
        float bob = std::sin(jug.pasos * 1.6f) * 0.022f * std::min(1.0f, jug.vel / 3.0f);
        cam.Position = glm::vec3(jug.pos.x, jug.pos.y + jug.ojos + bob, jug.pos.z);
        if (jug.agachado) tiempoAgachado += dt;
    }

    void actualizarPuertas(float dt)
    {
        for (Puerta& pu : edificio.puertas)
        {
            if (pu.tipo == P_ARCO || pu.quemada) continue;
            if (pu.atascada) { pu.objetivo = 0.0f; pu.tAbierta = 0.0f; }
            if (pu.abierta < pu.objetivo) pu.abierta = std::min(pu.objetivo, pu.abierta + dt * 2.0f);
            else if (pu.abierta > pu.objetivo) pu.abierta = std::max(pu.objetivo, pu.abierta - dt * 2.0f);
            if (pu.abierta > 0.5f)
            {
                pu.tAbierta += dt;
                // las puertas cortafuego se cierran solas si nadie esta cerca
                if (pu.tipo == P_CORTAFUEGO && pu.tAbierta > 2.5f && pu.piso == jug.piso)
                {
                    float dx = pu.centro.x - jug.pos.x, dz = pu.centro.z - jug.pos.z;
                    if (dx * dx + dz * dz > 2.4f * 2.4f) pu.objetivo = 0.0f;
                }
                else if (pu.tipo == P_CORTAFUEGO && pu.tAbierta > 2.5f && pu.piso != jug.piso) pu.objetivo = 0.0f;
            }
            else pu.tAbierta = 0.0f;
        }
    }

    Puerta* puertaMirada(float alcance)
    {
        Puerta* mejor = nullptr; float md = 1e9f;
        for (Puerta& pu : edificio.puertas)
        {
            if (pu.piso != jug.piso || pu.tipo == P_ARCO) continue;
            glm::vec3 c = pu.centro; c.y = pu.piso * ALTO_PISO + 1.0f;
            glm::vec3 v = c - cam.Position;
            float d = glm::length(v);
            if (d > alcance + pu.ancho * 0.5f) continue;
            if (d > 0.01f && glm::dot(v / d, cam.Front) < 0.55f) continue;
            if (d < md) { md = d; mejor = &pu; }
        }
        return mejor;
    }

    Prop* extintorMirado()
    {
        if (jug.tieneExtintor) return nullptr;
        Prop* mejor = nullptr; float md = 1e9f;
        for (Prop& pr : edificio.pisos[jug.piso].props)
        {
            if (pr.tipo != PR_EXTINTOR || pr.estado == 3) continue;
            glm::vec3 c(pr.pos.x, jug.piso * ALTO_PISO + 0.95f, pr.pos.z);
            glm::vec3 v = c - cam.Position; float d = glm::length(v);
            if (d > 2.4f || glm::dot(v / std::max(d, 0.01f), cam.Front) < 0.6f) continue;
            if (d < md) { md = d; mejor = &pr; }
        }
        return mejor;
    }

    void interactuar()
    {
        if (Prop* ex = extintorMirado())
        {
            ex->estado = 3; ex->solido = false;
            jug.tieneExtintor = true; jug.cargaExtintor = 100.0f;
            mensajeTemporal("Tomaste el extintor: mantene clic izquierdo para rociar la base del fuego", 4.0f);
            return;
        }
        Puerta* pu = puertaMirada(2.4f);
        if (!pu) return;
        if (pu->atascada) { pu->objetivo = 0.0f; mensajeTemporal("Esta puerta esta BLOQUEADA", 2.0f); return; }
        if (pu->objetivo > 0.5f)
        {
            pu->objetivo = 0.0f;
            if (fuego.ardiendo > 0 && jug.puertasCerradas < 12) jug.puertasCerradas++;
            mensajeTemporal("Puerta cerrada: frena el humo y el fuego", 2.0f);
        }
        else { pu->objetivo = 1.0f; pu->tAbierta = 0.0f; }
    }

    void usarExtintor(const Entradas& in, float dt)
    {
        if (!jug.tieneExtintor || !in.rociar || jug.cargaExtintor <= 0.0f) return;
        jug.cargaExtintor = std::max(0.0f, jug.cargaExtintor - 9.0f * dt);
        glm::vec3 boca = cam.Position + cam.Front * 0.6f - glm::vec3(0, 0.25f, 0) + cam.Right * 0.18f;
        for (int k = 0; k < 3; k++) particulas.espuma(boca, cam.Front);
        for (Prop& pr : edificio.pisos[jug.piso].props)
        {
            if (pr.estado != 1) continue;
            glm::vec3 c(pr.pos.x, jug.piso * ALTO_PISO + 0.5f, pr.pos.z);
            glm::vec3 v = c - cam.Position; float d = glm::length(v);
            if (d > 4.5f || glm::dot(v / std::max(d, 0.01f), cam.Front) < 0.82f) continue;
            pr.intens -= (0.55f * (1.0f - d / 5.0f)) * dt * 2.0f;
            if (pr.intens <= 0.03f) { pr.estado = 0; pr.intens = 0; pr.calor = 0; pr.ignicion *= 2.5f; jug.puertasCerradas += 0; res.fuegosApagados++; mensajeTemporal("Fuego controlado", 2.0f); }
        }
    }

    void actualizarJugadorDano(float dt)
    {
        if (est != JUGANDO) { datos.humo = 0; return; }
        int p = jug.piso;
        int cx = (int)std::floor(jug.pos.x), cz = (int)std::floor(jug.pos.z);
        float dens = humo.en(p, cx, cz);
        float bottom = ALTO_LIBRE - SistemaHumo::profundidad(dens);
        float ojosRel = jug.pos.y + jug.ojos - p * ALTO_PISO;
        float expo = limitar((ojosRel - bottom) / 0.5f, 0.0f, 1.0f);
        float humoJ = dens * expo;
        float calor = fuego.calorEn(p, jug.pos.x, jug.pos.z, humo);
        float dmgHumo = (5.5f * humoJ * humoJ + 1.2f * humoJ) * ajustes().danoHumo;
        float dmgFuego = 16.0f * calor * ajustes().danoFuego;
        danoHumo += dmgHumo * dt; danoFuego += dmgFuego * dt;
        if (!ajustes().invulnerable) jug.salud -= (dmgHumo + dmgFuego) * dt;
        if (humoJ > 0.25f) tiempoEnHumo += dt;
        ajustes().info.humoJ = humoJ; ajustes().info.calor = calor;
        datos.humo = humoJ;
        amb.humoJugador = humoJ;
        if (jug.salud <= 0.0f)
        {
            jug.salud = 0;
            est = PERDIDO;
            res.gano = false;
            res.causa = danoFuego > danoHumo ? "Causa: quemaduras por el fuego" : "Causa: inhalacion de humo";
            res.consejo = danoFuego > danoHumo ? "Aleja la ruta de las llamas: el calor radiante hiere a varios metros." : "El humo sube: agachate (Ctrl) y evita subir por las escaleras.";
            finalizar();
        }
    }

    void comprobarFin()
    {
        if (est != JUGANDO) return;
        if (jug.pos.x < -0.35f || jug.pos.x > edificio.W + 0.35f || jug.pos.z < -0.35f || jug.pos.z > edificio.D + 0.35f)
        {
            est = GANADO; res.gano = true;
            float mejor = 1e9f; salidaUsada = "Salida";
            for (int idp : edificio.salidas)
            {
                const Puerta& pu = edificio.puertas[idp];
                float d = glm::length(glm::vec2(pu.centro.x - jug.pos.x, pu.centro.z - jug.pos.z));
                if (d < mejor) { mejor = d; salidaUsada = pu.rotulo; }
            }
            res.salida = salidaUsada;
            res.consejo = vioMapa ? "Muy bien: conocer el plano del edificio salva tiempo." : "Consejo: revisa el plano de evacuacion (M) apenas suene la alarma.";
            if (tiempoEnHumo > 1.0f && tiempoAgachado < 1.0f) res.consejo = "En humo denso agachate (Ctrl): el aire limpio esta cerca del piso.";
            finalizar();
        }
    }

    void finalizar()
    {
        res.tiempo = t; res.salud = jug.salud;
        res.puertasCerradas = jug.puertasCerradas;
        res.pisosBajados = std::max(0, pisoInicial - jug.piso);
        float p = 200.0f + jug.salud * 4.0f + std::min(5, jug.puertasCerradas) * 40.0f + res.fuegosApagados * 60.0f + std::max(0.0f, 400.0f - t * 2.2f);
        if (!res.gano) p = std::min(p * 0.25f, 250.0f);
        res.puntaje = (int)p;
        res.nota = !res.gano ? 'F' : (res.puntaje >= 1000 ? 'A' : (res.puntaje >= 800 ? 'B' : (res.puntaje >= 550 ? 'C' : 'D')));
    }

    // --- particulas
    void emitirParticulas(float dt)
    {
        int pj = jug.piso;
        for (int p = std::max(0, pj - 1); p <= std::min(edificio.nPisos - 1, pj + 1); p++)
            for (const Prop& pr : edificio.pisos[p].props)
            {
                if (pr.estado != 1) continue;
                float dx = pr.pos.x - jug.pos.x, dz = pr.pos.z - jug.pos.z;
                if (dx * dx + dz * dz > 30.0f * 30.0f) continue;
                float y = p * ALTO_PISO + 0.8f + pr.intens * 0.5f;
                if (az.siguiente() < pr.intens * 7.0f * dt)
                    particulas.chispa(glm::vec3(pr.pos.x + az.rango(-0.3f, 0.3f), y, pr.pos.z + az.rango(-0.3f, 0.3f)), 0.7f + pr.intens);
                if (az.siguiente() < pr.intens * 4.0f * dt)
                    particulas.humo(glm::vec3(pr.pos.x, y + 0.6f, pr.pos.z), az.rango(0.6f, 1.1f), az.rango(3.0f, 5.5f));
            }
    }

    // --- luces y ambiente
    void armarAmbiente()
    {
        int p = jug.piso;
        int cx = std::max(0, std::min(edificio.W - 1, (int)jug.pos.x)), cz = std::max(0, std::min(edificio.D - 1, (int)jug.pos.z));
        int zj = edificio.pisos[p].zona[edificio.idx(cx, cz)];
        std::vector<int> zonas;
        if (zj >= 0)
        {
            zonas.push_back(zj);
            for (int v : edificio.zonas[zj].vecinas) zonas.push_back(v);
        }
        auto enZonas = [&](int z) { return std::find(zonas.begin(), zonas.end(), z) != zonas.end(); };
        // las vecinas cuentan solo si la puerta que las une esta (algo) abierta
        for (size_t i = 1; i < zonas.size();)
        {
            bool abierta = false;
            for (const Puerta& pu : edificio.puertas)
                if ((pu.zonaA == zj && pu.zonaB == zonas[i]) || (pu.zonaB == zj && pu.zonaA == zonas[i]))
                    if (pu.abierta > 0.15f || pu.tipo == P_ARCO || pu.quemada) abierta = true;
            if (!abierta) zonas.erase(zonas.begin() + i); else i++;
        }
        struct Cand { LuzPuntual l; float score; };
        std::vector<Cand> cs;
        glm::vec3 pc = cam.Position;
        for (const Lampara& lm : edificio.pisos[p].lamparas)
        {
            if (!enZonas(lm.zona)) continue;
            glm::vec3 pos(lm.pos.x, p * ALTO_PISO + lm.pos.y, lm.pos.z);
            LuzPuntual l; l.pos = pos;
            bool nucleo = edificio.zonas[lm.zona].tipo == S_NUCLEO;
            if (lm.tipo == 0)
            {
                if (!energia) continue;
                l.color = glm::vec3(1.0f, 0.95f, 0.85f) * 0.95f; l.atenuacion = 0.085f;
            }
            else if (lm.tipo == 1)
            {
                if (energia && !nucleo) continue;
                if (energia) { l.color = glm::vec3(1.0f, 0.95f, 0.85f) * 0.55f; l.atenuacion = 0.10f; }
                else { l.color = glm::vec3(1.0f, 0.78f, 0.45f) * 0.50f; l.atenuacion = 0.35f; }
                if (nucleo) l.pos.y = p * ALTO_PISO + lm.pos.y;
            }
            else
            {
                if (!alarma) continue;
                float pul = 0.5f + 0.5f * std::sin(t * 7.0f);
                l.color = glm::vec3(1.0f, 0.08f, 0.04f) * (0.25f + 1.0f * pul);
                l.atenuacion = energia ? 0.25f : 0.5f;
            }
            float d = glm::length(pos - pc);
            cs.push_back({ l, d });
        }
        // llamas: luz naranja parpadeante (prioridad alta)
        for (const Prop& pr : edificio.pisos[p].props)
        {
            if (pr.estado != 1 || !enZonas(pr.zona)) continue;
            LuzPuntual l;
            float flick = 0.8f + 0.25f * std::sin(t * 13.0f + pr.semilla) + 0.15f * std::sin(t * 29.0f + pr.semilla * 3.0f);
            l.pos = glm::vec3(pr.pos.x, p * ALTO_PISO + 1.0f, pr.pos.z);
            l.color = glm::vec3(1.0f, 0.42f, 0.12f) * (0.7f + 2.4f * pr.intens) * flick;
            l.atenuacion = 0.10f;
            cs.push_back({ l, glm::length(l.pos - pc) * 0.5f });
        }
        std::sort(cs.begin(), cs.end(), [](const Cand& a, const Cand& b) { return a.score < b.score; });
        amb.luces.clear();
        for (size_t i = 0; i < cs.size() && (int)i < MAX_LUCES; i++) amb.luces.push_back(cs[i].l);
        amb.ambiente = energia ? 0.10f : 0.012f;
        amb.luzDirFuerza = 0.0f;
        amb.linterna = jug.linterna;
        amb.linternaPos = cam.Position - cam.Up * 0.15f + cam.Right * 0.1f;
        amb.linternaDir = cam.Front;
        float h = amb.humoJugador;
        amb.nieblaK = 0.010f + 0.55f * h;
        amb.niebla = glm::mix(glm::vec3(0.02f, 0.02f, 0.025f), glm::vec3(0.09f, 0.085f, 0.08f), h);
        amb.fondo = glm::vec3(0.01f, 0.012f, 0.025f);
        amb.dano = limitar((55.0f - jug.salud) / 55.0f, 0.0f, 1.0f);
    }

    // --- dibujo
    void construirCapaHumo(const Recursos& r)
    {
        (void)r;
        Malla3D m;
        const Edificio& E = edificio;
        int pj = jug.piso;
        for (int p = std::max(0, pj - 1); p <= std::min(E.nPisos - 1, pj + 1); p++)
        {
            float yTecho = p * ALTO_PISO + ALTO_LIBRE;
            for (int z = 0; z < E.D; z++)
                for (int x = 0; x < E.W; x++)
                {
                    if (E.pisos[p].tipo[E.idx(x, z)] == C_VACIO) continue;
                    float dc = humo.en(p, x, z);
                    if (dc < 0.03f) continue;
                    // altura en las 4 esquinas, promediando solo vecinos conectados
                    float dep[2][2];
                    for (int cz2 = 0; cz2 < 2; cz2++)
                        for (int cx2 = 0; cx2 < 2; cx2++)
                        {
                            int sx = cx2 ? 1 : -1, sz = cz2 ? 1 : -1;
                            float suma = dc; int n = 1;
                            if (E.dentro(x + sx, z) && E.pasoHumo(p, x, z, sx > 0 ? 0 : 1) > 0.5f) { suma += humo.en(p, x + sx, z); n++; }
                            if (E.dentro(x, z + sz) && E.pasoHumo(p, x, z, sz > 0 ? 2 : 3) > 0.5f) { suma += humo.en(p, x, z + sz); n++; }
                            dep[cz2][cx2] = SistemaHumo::profundidad(suma / n);
                        }
                    auto vtx = [&](float vx, float vz, float depth)
                    {
                        float a = limitar(depth / 0.5f, 0.0f, 1.0f);
                        agregarVertice(m, glm::vec3(vx, yTecho - depth, vz), glm::vec3(a, 0, 0), glm::vec2(vx, vz), glm::vec3(0, -1, 0));
                    };
                    unsigned int i0 = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
                    vtx((float)x, (float)z, dep[0][0]); vtx(x + 1.0f, (float)z, dep[0][1]);
                    vtx(x + 1.0f, z + 1.0f, dep[1][1]); vtx((float)x, z + 1.0f, dep[1][0]);
                    m.indices.insert(m.indices.end(), { i0, i0 + 1, i0 + 2, i0, i0 + 2, i0 + 3 });
                }
        }
        mallaHumo.subir(m);
    }

    void dibujar(Shader& s, const Recursos& r, float tiempo) override
    {
        if (!dibujo.listo) dibujo.construir(edificio, r);
        int pj = jug.piso;
        glm::vec3 pc = cam.Position;
        s.setInt("modo", MODO_OBJETO);
        dibujo.dibujarEstatico(s, r, pj, tiempo);
        for (int p = std::max(0, pj - 1); p <= std::min(edificio.nPisos - 1, pj + 1); p++)
        {
            Piso& pi = edificio.pisos[p];
            for (const Lampara& l : pi.lamparas)
            {
                if (std::fabs(l.pos.x - pc.x) > 32 || std::fabs(l.pos.z - pc.z) > 32) continue;
                dibujarLampara(s, r, l, energia, tiempo);
            }
            for (const Cartel& c : pi.carteles)
            {
                if (std::fabs(c.pos.x - pc.x) > 30 || std::fabs(c.pos.z - pc.z) > 30) continue;
                dibujarCartel(s, r, c);
            }
            for (const Prop& pr : pi.props)
            {
                if (std::fabs(pr.pos.x - pc.x) > 28 || std::fabs(pr.pos.z - pc.z) > 28) continue;
                dibujarProp(s, r, pr, tiempo, energia);
            }
        }
        for (const Puerta& pu : edificio.puertas)
        {
            if (pu.piso < pj - 1 || pu.piso > pj + 1) continue;
            if (std::fabs(pu.centro.x - pc.x) > 30 || std::fabs(pu.centro.z - pc.z) > 30) continue;
            dibujarPuerta(s, r, pu, tiempo);
        }
        s.setInt("modo", MODO_OBJETO);
        dibujo.dibujarVidrios(s, pj);

        // capa de humo
        acumHumoMalla += 0.016f;
        construirCapaHumo(r);
        if (mallaHumo.o.cantidad > 0)
        {
            glDepthMask(GL_FALSE);
            s.setInt("modo", MODO_TRANSLUCIDO);
            pintar(s, mallaHumo.o, glm::mat4(1.0f), glm::vec3(0.16f, 0.15f, 0.14f), r.tex.humo, 0, 1, 0, 0.9f);
            glDepthMask(GL_TRUE);
            s.setInt("modo", MODO_OBJETO);
        }

        // billboards: humo, luego llamas+chispas (aditivo)
        bbHumo.limpiar(); bbLlamas.limpiar();
        Billboards chispas;
        Billboards& fl = bbLlamas;
        for (int p = std::max(0, pj - 1); p <= std::min(edificio.nPisos - 1, pj + 1); p++)
            for (const Prop& pr : edificio.pisos[p].props)
            {
                if (pr.estado != 1) continue;
                float dx = pr.pos.x - pc.x, dz = pr.pos.z - pc.z;
                if (dx * dx + dz * dz > 30.0f * 30.0f) continue;
                float yb = p * ALTO_PISO + (pr.tipo == PR_ESCRITORIO || pr.tipo == PR_MESA_REUNION ? 0.72f : (pr.tipo == PR_SILLA ? 0.4f : 0.1f));
                float area = std::max(0.3f, pr.tam.x * pr.tam.y);
                int n = 1 + (int)(pr.intens * area * 2.0f);
                n = std::min(n, 4);
                for (int k = 0; k < n; k++)
                {
                    Azar a(pr.semilla + k * 31u);
                    glm::vec3 base(pr.pos.x + a.rango(-0.35f, 0.35f) * pr.tam.x, yb, pr.pos.z + a.rango(-0.35f, 0.35f) * pr.tam.y);
                    float h = (0.45f + 1.55f * pr.intens) * a.rango(0.8f, 1.2f);
                    h = std::min(h, p * ALTO_PISO + ALTO_LIBRE - yb - 0.05f);
                    float w = (0.45f + 0.5f * pr.intens) * a.rango(0.8f, 1.2f);
                    fl.agregar(base, cam, w, h, glm::vec3(1.0f), 1.0f, BB_LLAMA, a.rango(0, 40), true);
                }
            }
        for (const Puerta& pu : edificio.puertas)
        {
            if (pu.intens < 0.1f || pu.quemada || pu.piso < pj - 1 || pu.piso > pj + 1) continue;
            glm::vec3 base(pu.centro.x, pu.piso * ALTO_PISO, pu.centro.z);
            fl.agregar(base, cam, 0.9f, 0.8f + 1.2f * pu.intens, glm::vec3(1.0f), 1.0f, BB_LLAMA, pu.i * 3.7f, true);
        }
        particulas.agregarA(chispas, bbHumo, cam, tiempo);

        glDepthMask(GL_FALSE);
        bbHumo.dibujar(s, r);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        bbLlamas.dibujar(s, r);
        chispas.dibujar(s, r);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        s.setInt("modo", MODO_OBJETO);
    }

    void dibujarHUD(Shader& s, const Recursos& r, float tiempo) override
    {
        (void)r;
        datos.e = &edificio; datos.j = &jug; datos.cam = &cam; datos.tiempo = tiempo;
        datos.alarma = alarma; datos.energia = energia;
        datos.mensaje = mensaje; datos.tMensaje = tMensaje;
        datos.pista.clear();
        if (est == JUGANDO)
        {
            if (Prop* ex = extintorMirado()) { (void)ex; datos.pista = "[E] Tomar extintor"; }
            else if (Puerta* pu = puertaMirada(2.2f)) datos.pista = pu->atascada ? "Puerta BLOQUEADA" : (pu->objetivo > 0.5f ? "[E] Cerrar puerta" : "[E] Abrir puerta");
        }
        dibujarHUDJuego(s, datos);
    }
};
