#pragma once

#include "Edificio.h"
#include "Jugador.h"
#include "../HUD.h"

struct DatosHUD
{
    const Edificio* e = nullptr;
    const Jugador* j = nullptr;
    const Camera* cam = nullptr;
    float tiempo = 0.0f;
    bool alarma = false;
    bool energia = true;
    std::string mensaje; float tMensaje = 0.0f;
    std::string pista;                 // "[E] Abrir puerta"
    bool mostrarPlano = false;
    int fuegosApagados = 0;
    float humo = 0.0f;
};

inline const char* nombreTipoSala(int tipo)
{
    switch (tipo)
    {
    case S_OFICINA:    return "OFICINA";
    case S_REUNION:    return "REUNION";
    case S_COCINA:     return "COCINA";
    case S_SERVIDORES: return "SERVIDORES";
    case S_BANO:       return "BANO";
    case S_ARCHIVO:    return "ARCHIVO";
    case S_LOBBY:      return "LOBBY";
    case S_PASILLO:    return "PASILLO";
    case S_NUCLEO:     return "ESCALERA";
    case S_DEPOSITO:   return "DEPOSITO";
    default:           return "ZONA";
    }
}

inline void triangulo2D(Shader& shader, glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, glm::vec3 color, float alfa = 1.0f)
{
    static GLuint vao = 0, vbo = 0;
    if (vao == 0)
    {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6, nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, (void*)0);
        glBindVertexArray(0);
    }

    float verts[6] = {
        p0.x, p0.y,
        p1.x, p1.y,
        p2.x, p2.y
    };

    shader.use();
    shader.setInt("modo", MODO_HUD);
    shader.setMat4("model", glm::mat4(1.0f));
    shader.setVec3("colorBase", color);
    shader.setFloat("alfa", alfa);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

inline void dibujarTrianguloJugador(Shader& s, glm::vec2 origen, glm::vec2 dir, float tam)
{
    float lenDir = glm::length(dir);
    glm::vec2 d = (lenDir > 0.001f) ? (dir / lenDir) : glm::vec2(0.0f, 1.0f);
    glm::vec2 perp(-d.y, d.x);

    // Triangulo isosceles alargado: punta bien marcada y base estrecha
    float largo = std::max(0.042f, tam * 2.10f);
    float medioAncho = std::max(0.014f, tam * 0.68f);

    glm::vec2 punta = origen + d * (largo * 0.72f);
    glm::vec2 baseCentro = origen - d * (largo * 0.28f);
    glm::vec2 baseIzq = baseCentro + perp * medioAncho;
    glm::vec2 baseDer = baseCentro - perp * medioAncho;

    // Base oscura sutil para dar contraste sobre pasillos o salas
    triangulo2D(s,
        origen + d * (largo * 0.78f),
        baseCentro + perp * (medioAncho * 1.18f) - d * 0.004f,
        baseCentro - perp * (medioAncho * 1.18f) - d * 0.004f,
        glm::vec3(0.04f, 0.14f, 0.22f), 0.95f);

    // Cuerpo principal del triangulo isosceles
    triangulo2D(s, punta, baseIzq, baseDer, glm::vec3(0.20f, 0.95f, 1.0f), 1.0f);

    // Punta frontal resaltada para leer la direccion de inmediato
    glm::vec2 puntaResaltada = origen + d * (largo * 0.72f);
    glm::vec2 frenteIzq = origen + d * (largo * 0.18f) + perp * (medioAncho * 0.36f);
    glm::vec2 frenteDer = origen + d * (largo * 0.18f) - perp * (medioAncho * 0.36f);
    triangulo2D(s, puntaResaltada, frenteIzq, frenteDer, glm::vec3(0.90f, 1.0f, 1.0f), 1.0f);
}

inline void dibujarPlano(Shader& s, const DatosHUD& h)
{
    if (!h.e || !h.j) return;
    const Edificio& e = *h.e;
    const Jugador& j = *h.j;
    int p = std::max(0, std::min(e.nPisos - 1, j.piso));
    const Piso& piso = e.pisos[p];

    // Celular horizontal con proporcion mas compacta y realista
    float cw = 1.38f, ch = 1.14f;
    float cx = -cw * 0.5f, cy = -ch * 0.5f;
    rectangulo(s, cx - 0.014f, cy - 0.014f, cw + 0.028f, ch + 0.028f, glm::vec3(0.08f, 0.10f, 0.14f), 0.98f);
    rectangulo(s, cx, cy, cw, ch, glm::vec3(0.22f, 0.26f, 0.33f), 0.98f);

    // Pantalla interior
    float px = cx + 0.072f, py = cy + 0.042f, pw = cw - 0.144f, ph = ch - 0.084f;
    rectangulo(s, px, py, pw, ph, glm::vec3(0.03f, 0.045f, 0.08f), 0.97f);

    // Detalles laterales de celular horizontal
    rectangulo(s, cx + 0.028f, -0.022f, 0.012f, 0.044f, glm::vec3(0.10f, 0.12f, 0.16f), 0.95f);
    rectangulo(s, cx + cw - 0.044f, -0.055f, 0.010f, 0.110f, glm::vec3(0.34f, 0.39f, 0.47f), 0.85f);

    // Barra superior de la pantalla
    float barraSupH = 0.075f;
    rectangulo(s, px, py + ph - barraSupH, pw, barraSupH, glm::vec3(0.06f, 0.09f, 0.14f), 0.98f);

    char titulo[112];
    std::snprintf(titulo, sizeof(titulo), "EVACUACION  |  PISO %d/%d   [M] CERRAR", p + 1, e.nPisos);
    dibujarTexto(s, titulo, 0.0f, py + ph - 0.050f, 1.9f, glm::vec3(1.0f, 0.95f, 0.72f), 1.0f, true);

    // Barra inferior dentro de la pantalla
    float barraInfH = 0.075f;
    rectangulo(s, px, py, pw, barraInfH, glm::vec3(0.06f, 0.09f, 0.14f), 0.98f);
    dibujarTexto(s, "Triangulo: Tu (punta = mirada)   Verde: Salida   Ambar: Cortafuego   Rojo: Bloqueada   Naranja: Fuego",
        0.0f, py + 0.028f, 1.28f, glm::vec3(0.86f, 0.91f, 0.97f), 0.96f, true);

    // Area del plano dentro de la pantalla
    float mx = px + 0.035f;
    float my = py + barraInfH + 0.025f;
    float mw = pw - 0.070f;
    float mh = ph - barraSupH - barraInfH - 0.050f;

    float tam = std::min(mw / (float)e.W, mh / (float)e.D);
    float mapW = tam * e.W;
    float mapH = tam * e.D;
    float ox = mx + (mw - mapW) * 0.5f;
    float oy = my + (mh - mapH) * 0.5f;

    auto aPantalla = [&](float wx, float wz) -> glm::vec2 {
        return glm::vec2(ox + (wx / (float)e.W) * mapW, oy + (1.0f - (wz / (float)e.D)) * mapH);
        };

    // 1. Suelo continuo por filas
    for (int z = 0; z < e.D; z++)
    {
        float ry = oy + (e.D - 1 - z) * tam;
        int x = 0;
        while (x < e.W)
        {
            uint8_t tc = piso.tipo[e.idx(x, z)];
            if (tc == C_VACIO) { x++; continue; }

            int xIni = x;
            while (x < e.W && piso.tipo[e.idx(x, z)] == tc) x++;

            glm::vec3 col(0.14f, 0.17f, 0.22f);
            if (tc == C_PASILLO) col = glm::vec3(0.19f, 0.22f, 0.28f);
            else if (tc == C_NUCLEO) col = glm::vec3(0.16f, 0.29f, 0.44f);

            float rx = ox + xIni * tam;
            float rw = (x - xIni) * tam + 0.0015f;
            rectangulo(s, rx, ry, rw, tam + 0.0015f, col, 0.95f);
        }
    }

    // 2. Muros reales
    float grosorMuro = std::max(0.003f, tam * 0.14f);
    glm::vec3 colMuro(0.72f, 0.77f, 0.85f);

    for (int jz = 0; jz <= e.D; jz++)
    {
        int x = 0;
        while (x < e.W)
        {
            if (e.bordeH(p, x, jz) != 1) { x++; continue; }
            int xIni = x;
            while (x < e.W && e.bordeH(p, x, jz) == 1) x++;
            glm::vec2 a = aPantalla((float)xIni, (float)jz);
            glm::vec2 b = aPantalla((float)x, (float)jz);
            rectangulo(s, a.x, a.y - grosorMuro * 0.5f, b.x - a.x + grosorMuro, grosorMuro, colMuro, 0.95f);
        }
    }

    for (int ix = 0; ix <= e.W; ix++)
    {
        int z = 0;
        while (z < e.D)
        {
            if (e.bordeV(p, ix, z) != 1) { z++; continue; }
            int zIni = z;
            while (z < e.D && e.bordeV(p, ix, z) == 1) z++;
            glm::vec2 a = aPantalla((float)ix, (float)zIni);
            glm::vec2 b = aPantalla((float)ix, (float)z);
            float topY = std::min(a.y, b.y);
            float hSeg = std::fabs(b.y - a.y);
            rectangulo(s, a.x - grosorMuro * 0.5f, topY, grosorMuro, hSeg + grosorMuro, colMuro, 0.95f);
        }
    }

    // 3. Etiquetas de zonas / habitaciones
    for (const Zona& z : e.zonas)
    {
        if (z.piso != p || z.celdas < 4) continue;
        glm::vec2 cp = aPantalla(z.centro.x, z.centro.y);
        glm::vec3 colTxt = (z.tipo == S_NUCLEO) ? glm::vec3(0.65f, 0.92f, 1.0f) : glm::vec3(0.80f, 0.86f, 0.94f);
        dibujarTexto(s, nombreTipoSala(z.tipo), cp.x, cp.y - 0.007f, 1.2f, colTxt, 0.88f, true);
    }

    // 4. Puertas
    float grosorPuerta = std::max(0.005f, tam * 0.22f);
    for (const Puerta& pu : e.puertas)
    {
        if (pu.piso != p || pu.tipo == P_ARCO) continue;

        glm::vec3 colP(0.35f, 0.75f, 1.0f);
        if (pu.tipo == P_SALIDA) colP = glm::vec3(0.15f, 0.95f, 0.35f);
        else if (pu.atascada) colP = glm::vec3(0.95f, 0.18f, 0.18f);
        else if (pu.quemada) colP = glm::vec3(0.45f, 0.25f, 0.15f);
        else if (pu.tipo == P_CORTAFUEGO) colP = glm::vec3(1.0f, 0.65f, 0.15f);

        if (pu.horizontal)
        {
            glm::vec2 a = aPantalla((float)pu.i, (float)pu.j);
            glm::vec2 b = aPantalla((float)(pu.i + pu.ancho), (float)pu.j);
            float expand = (pu.tipo == P_SALIDA) ? tam * 0.45f : 0.0f;
            float hP = (pu.tipo == P_SALIDA) ? grosorPuerta * 1.8f : grosorPuerta;
            rectangulo(s, a.x - expand, a.y - hP * 0.5f, (b.x - a.x) + expand * 2.0f, hP, colP, 1.0f);
        }
        else
        {
            glm::vec2 a = aPantalla((float)pu.i, (float)pu.j);
            glm::vec2 b = aPantalla((float)pu.i, (float)(pu.j + pu.ancho));
            float expand = (pu.tipo == P_SALIDA) ? tam * 0.45f : 0.0f;
            float wP = (pu.tipo == P_SALIDA) ? grosorPuerta * 1.8f : grosorPuerta;
            rectangulo(s, a.x - wP * 0.5f, std::min(a.y, b.y) - expand, wP, std::fabs(b.y - a.y) + expand * 2.0f, colP, 1.0f);
        }
    }

    // 5. Focos activos
    for (const Prop& pr : piso.props)
    {
        if (pr.estado != 1) continue;
        glm::vec2 fp = aPantalla(pr.pos.x, pr.pos.z);
        float rf = std::max(0.010f, tam * 0.65f);
        rectangulo(s, fp.x - rf * 0.5f, fp.y - rf * 0.5f, rf, rf, glm::vec3(1.0f, 0.35f, 0.05f), 0.95f);
    }

    // 6. Triangulo isosceles del jugador orientado hacia donde mira
    glm::vec2 jp = aPantalla(j.pos.x, j.pos.z);
    glm::vec2 dirPant(0.0f, 1.0f);
    if (h.cam)
    {
        glm::vec2 f2(h.cam->Front.x, h.cam->Front.z);
        if (glm::length(f2) > 0.001f)
        {
            f2 = glm::normalize(f2);
            dirPant = glm::normalize(glm::vec2(f2.x, -f2.y));
        }
    }
    dibujarTrianguloJugador(s, jp, dirPant, tam);
}

inline void dibujarHUDJuego(Shader& s, const DatosHUD& h)
{
    empezarHUD(s);
    const Jugador& j = *h.j;
    // mira
    rectangulo(s, -0.003f, -0.005f, 0.006f, 0.010f, glm::vec3(1.0f), 0.7f);
    // barras
    barra(s, -0.95f, -0.93f, 0.40f, 0.035f, j.salud / 100.0f, j.salud > 35.0f ? glm::vec3(0.3f, 0.85f, 0.35f) : glm::vec3(0.95f, 0.2f, 0.15f));
    dibujarTexto(s, "SALUD", -0.95f, -0.88f, 2.0f, glm::vec3(1.0f));
    barra(s, -0.95f, -0.80f, 0.40f, 0.018f, j.resistencia / 100.0f, glm::vec3(0.95f, 0.85f, 0.3f));
    dibujarTexto(s, "RESISTENCIA", -0.95f, -0.765f, 1.6f, glm::vec3(0.9f));
    if (j.tieneExtintor)
    {
        barra(s, -0.45f, -0.93f, 0.25f, 0.035f, j.cargaExtintor / 100.0f, glm::vec3(0.9f, 0.9f, 0.95f));
        dibujarTexto(s, "EXTINTOR (clic izq.)", -0.45f, -0.88f, 1.8f, glm::vec3(1.0f, 0.4f, 0.4f));
    }
    dibujarTexto(s, j.linterna ? "[F] Linterna: ON" : "[F] Linterna: OFF", 0.60f, -0.90f, 1.8f, glm::vec3(0.9f));
    dibujarTexto(s, "[M] Plano de evacuacion   [E] Interactuar   [Ctrl] Agacharse", 0.0f, 0.96f, 1.6f, glm::vec3(0.8f, 0.85f, 1.0f), 0.85f, true);
    if (h.alarma)
    {
        float p = 0.5f + 0.5f * std::sin(h.tiempo * 7.0f);
        rectangulo(s, -0.45f, 0.82f, 0.90f, 0.09f, glm::vec3(0.7f, 0.05f, 0.05f), 0.55f + 0.3f * p);
        dibujarTexto(s, "ALARMA DE INCENDIO - EVACUE EL EDIFICIO", 0.0f, 0.88f, 2.6f, glm::vec3(1.0f), 1.0f, true);
    }
    if (h.humo > 0.25f)
        dibujarTexto(s, "HUMO DENSO: AGACHATE (Ctrl) Y CUBRE TU RESPIRACION", 0.0f, 0.70f, 2.2f, glm::vec3(1.0f, 0.8f, 0.3f), 0.5f + 0.5f * std::min(1.0f, h.humo * 2.0f), true);
    if (!h.pista.empty())
        dibujarTexto(s, h.pista, 0.0f, -0.25f, 2.6f, glm::vec3(1.0f, 1.0f, 0.6f), 1.0f, true);
    if (h.tMensaje > 0.0f)
        dibujarTexto(s, h.mensaje, 0.0f, 0.45f, 3.0f, glm::vec3(1.0f, 0.9f, 0.5f), std::min(1.0f, h.tMensaje), true);
    if (h.mostrarPlano) dibujarPlano(s, h);
    terminarHUD();
}