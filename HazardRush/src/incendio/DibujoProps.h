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
    const unsigned int BL = T.blanco, MT = T.metal, MD = T.puerta;   // liso, metal, madera
    const glm::vec3 MADERA(0.75f, 0.55f, 0.38f), NEGRO(0.08f), OSCURO(0.22f), GRIS(0.55f), BLANCO(0.9f);
    const float rmin = std::min(lx, lz);

    // cuatro patas en las esquinas de un rectangulo de w x d
    auto patas = [&](float w, float d, float alto, float g, glm::vec3 col)
        {
            for (int ix = -1; ix <= 1; ix += 2)
                for (int iz = -1; iz <= 1; iz += 2)
                    b.caja(ix * (w - g) * 0.5f, 0.0f, iz * (d - g) * 0.5f, g, alto, g, col, MT, 0.4f, 32.0f);
        };

    // LED: encendido solo si hay energia
    auto led = [&](float x, float y, float z, glm::vec3 col, float fuerza)
        {
            if (energia && quemado < 0.5f) b.luzE(x, y, z, 0.025f, 0.018f, 0.012f, col, fuerza);
            else b.caja(x, y, z, 0.025f, 0.018f, 0.012f, OSCURO, BL);
        };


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
    case PR_SOFA:
    {
        glm::vec3 tela = colorAzar(pr.semilla, 1) * 0.6f;
        b.caja(0, 0.08f, 0, lx, 0.27f, lz, tela, BL);                                  // base
        b.caja(0, 0.35f, -lz * 0.36f, lx, 0.50f, lz * 0.28f, tela, BL);                // respaldo
        for (int k = -1; k <= 1; k += 2)
        {
            b.caja(k * (lx * 0.5f - 0.09f), 0.35f, lz * 0.14f, 0.18f, 0.25f, lz * 0.72f, tela * 0.85f, BL); // brazos
            b.caja(k * (lx - 0.38f) * 0.25f, 0.35f, lz * 0.13f, (lx - 0.40f) * 0.5f, 0.12f, lz * 0.70f, tela * 1.15f, BL); // cojines
        }
        patas(lx * 0.95f, lz * 0.9f, 0.08f, 0.06f, NEGRO);
        break;
    }
    case PR_MESA_REUNION:
    {
        b.caja(0, 0.72f, 0, lx, 0.06f, lz, MADERA * 0.8f, MD, 0.35f, 48.0f);
        for (int k = -1; k <= 1; k += 2)
        {
            b.cil(k * lx * 0.30f, 0.0f, 0, 0.07f, 0.72f, OSCURO, MT);
            b.caja(k * lx * 0.30f, 0.0f, 0, 0.12f, 0.04f, lz * 0.6f, OSCURO, MT);
        }
        for (int k = -1; k <= 1; k++)   // hojas sobre la mesa
            b.caja(k * lx * 0.28f, 0.781f, lz * 0.2f, 0.21f, 0.004f, 0.28f, BLANCO, BL);
        break;
    }
    case PR_PLANTA:
    {
        glm::vec3 hoja(0.18f, 0.48f, 0.18f);
        b.cil(0, 0, 0, rmin * 0.28f, 0.35f, glm::vec3(0.6f, 0.3f, 0.18f), BL);   // maceta
        b.cil(0, 0.35f, 0, 0.025f, 0.40f, glm::vec3(0.35f, 0.23f, 0.12f), BL);   // tallo
        b.esfera(0, 0.85f, 0, rmin * 0.34f, hoja, BL);
        b.esfera(rmin * 0.15f, 1.03f, 0.03f, rmin * 0.24f, hoja * 1.2f, BL);
        b.esfera(-rmin * 0.16f, 0.98f, -0.05f, rmin * 0.22f, hoja * 0.85f, BL);
        break;
    }
    case PR_IMPRESORA:
    {
        b.caja(0, 0, 0, lx * 0.9f, 0.60f, lz * 0.9f, OSCURO * 1.5f, MT);               // mueble
        b.caja(0, 0.60f, 0, lx * 0.85f, 0.30f, lz * 0.8f, BLANCO * 0.85f, BL, 0.3f);   // equipo
        b.caja(0, 0.90f, -lz * 0.05f, lx * 0.75f, 0.05f, lz * 0.65f, OSCURO, BL);      // tapa
        b.caja(0, 0.70f, lz * 0.42f, lx * 0.5f, 0.015f, lz * 0.14f, BLANCO, BL);       // bandeja
        led(lx * 0.28f, 0.82f, lz * 0.40f + 0.008f, glm::vec3(0.1f, 1.0f, 0.2f), 2.0f);
        break;
    }
    case PR_DISPENSADOR:
    {
        b.caja(0, 0, 0, lx * 0.8f, 1.0f, lz * 0.8f, BLANCO, BL, 0.3f, 32.0f);
        b.cil(0, 1.0f, 0, rmin * 0.28f, 0.42f, glm::vec3(0.35f, 0.6f, 0.9f), BL, 0.6f, 64.0f);   // botellon
        b.caja(0, 0.68f, lz * 0.40f, lx * 0.5f, 0.2f, 0.01f, OSCURO, BL);
        b.caja(-lx * 0.1f, 0.78f, lz * 0.40f + 0.02f, 0.04f, 0.04f, 0.04f, glm::vec3(0.1f, 0.3f, 0.9f), BL);
        b.caja(lx * 0.1f, 0.78f, lz * 0.40f + 0.02f, 0.04f, 0.04f, 0.04f, glm::vec3(0.9f, 0.1f, 0.1f), BL);
        break;
    }
    case PR_REFRIGERADOR:
    {
        b.caja(0, 0, 0, lx, 1.80f, lz * 0.92f, BLANCO * 0.9f, MT, 0.5f, 48.0f);
        b.caja(0, 1.20f, lz * 0.46f, lx, 0.015f, 0.01f, OSCURO, BL);          // division de puertas
        b.caja(lx * 0.35f, 1.30f, lz * 0.48f, 0.03f, 0.30f, 0.03f, OSCURO, MT);
        b.caja(lx * 0.35f, 0.70f, lz * 0.48f, 0.03f, 0.40f, 0.03f, OSCURO, MT);
        break;
    }
    case PR_MESON:   // cocina: mueble bajo, lavadero y microondas
    {
        b.caja(0, 0, 0, lx, 0.86f, lz * 0.92f, MADERA, MD);
        b.caja(0, 0.86f, 0, lx, 0.05f, lz, OSCURO * 1.4f, BL, 0.5f, 64.0f);
        b.caja(0, 0.06f, lz * 0.46f, 0.012f, 0.76f, 0.008f, NEGRO, BL);
        for (int k = -1; k <= 1; k += 2)
            b.caja(k * 0.07f, 0.55f, lz * 0.46f + 0.012f, 0.025f, 0.18f, 0.02f, GRIS, MT);
        b.caja(-lx * 0.22f, 0.911f, 0, lx * 0.30f, 0.006f, lz * 0.6f, GRIS, MT, 0.7f, 64.0f);   // lavadero
        b.cil(-lx * 0.22f, 0.91f, -lz * 0.36f, 0.018f, 0.24f, GRIS, MT, 0.8f, 64.0f);            // cano
        b.caja(-lx * 0.22f, 1.13f, -lz * 0.25f, 0.025f, 0.025f, lz * 0.24f, GRIS, MT, 0.8f);
        b.caja(lx * 0.25f, 0.91f, -lz * 0.1f, lx * 0.32f, 0.26f, lz * 0.55f, OSCURO, MT, 0.4f); // microondas
        b.caja(lx * 0.22f, 0.95f, -lz * 0.1f + lz * 0.278f, lx * 0.2f, 0.18f, 0.006f, NEGRO, BL, 0.7f, 64.0f);
        break;
    }
    case PR_SERVIDOR:   // rack con LEDs que parpadean
    {
        b.caja(0, 0, 0, lx * 0.95f, 2.0f, lz * 0.9f, OSCURO * 0.7f, MT, 0.4f, 32.0f);
        for (int n = 0; n < 9; n++)
        {
            float y = 0.15f + n * 0.20f;
            b.caja(0, y, lz * 0.45f, lx * 0.82f, 0.15f, 0.02f, OSCURO, MT, 0.3f);
            for (int k = 0; k < 4; k++)
            {
                float fase = (float)((pr.semilla + n * 13u + k * 7u) % 100u);
                bool on = std::sin(t * (2.0f + k * 1.7f) + fase) > -0.3f;
                glm::vec3 col = (k == 3) ? glm::vec3(1.0f, 0.6f, 0.05f) : glm::vec3(0.1f, 1.0f, 0.25f);
                led(-lx * 0.30f + k * 0.06f, y + 0.065f, lz * 0.45f + 0.017f, col, on ? 2.5f : 0.15f);
            }
        }
        break;
    }
    case PR_BASURERO:
    {
        b.cil(0, 0, 0, rmin * 0.35f, 0.50f, OSCURO * 1.6f, MT);
        b.cil(0, 0.50f, 0, rmin * 0.38f, 0.04f, NEGRO, BL);
        break;
    }
    case PR_EXTINTOR:
    {
        glm::vec3 rojo(0.85f, 0.05f, 0.03f);
        b.cil(0, 0.08f, 0, 0.09f, 0.45f, rojo, BL, 0.6f, 64.0f);
        b.esfera(0, 0.53f, 0, 0.09f, rojo, BL, 0.5f);
        b.cil(0, 0.60f, 0, 0.025f, 0.07f, NEGRO, MT);                 // valvula
        b.caja(0.04f, 0.67f, 0, 0.14f, 0.025f, 0.03f, NEGRO, BL);     // palanca
        b.caja(0.10f, 0.25f, 0, 0.025f, 0.38f, 0.025f, NEGRO, BL);    // manguera
        b.caja(0, 0, 0, 0.22f, 0.08f, 0.22f, OSCURO, MT);             // soporte
        break;
    }
    case PR_CAJAS:
    {
        glm::vec3 carton(0.65f, 0.47f, 0.26f), cinta(0.8f, 0.7f, 0.45f);
        auto cajaCarton = [&](float x, float y, float z, float w, float h, float d, float tono)
            {
                b.caja(x, y, z, w, h, d, carton * tono, BL);
                b.caja(x, y + h, z, w * 0.14f, 0.004f, d, cinta, BL);
            };
        cajaCarton(-lx * 0.24f, 0.0f, 0.0f, lx * 0.48f, 0.42f, lz * 0.85f, 1.0f);
        cajaCarton(lx * 0.25f, 0.0f, lz * 0.05f, lx * 0.46f, 0.36f, lz * 0.75f, 0.85f);
        cajaCarton(-lx * 0.10f, 0.424f, -lz * 0.04f, lx * 0.50f, 0.32f, lz * 0.65f, 1.12f);
        break;
    }
    case PR_CUBICULO:   // cubiculo de bano: paredes, puerta e inodoro
    {
        glm::vec3 panel(0.5f, 0.62f, 0.68f);
        patas(lx, lz, 0.15f, 0.04f, GRIS);
        for (int k = -1; k <= 1; k += 2)
        {
            b.caja(k * (lx * 0.5f - 0.02f), 0.15f, 0, 0.04f, 1.80f, lz, panel, BL, 0.3f);
            b.caja(k * lx * 0.40f, 0.15f, lz * 0.5f - 0.02f, lx * 0.18f, 1.80f, 0.04f, panel, BL, 0.3f);
        }
        b.caja(0, 0.20f, lz * 0.5f - 0.02f, lx * 0.60f, 1.70f, 0.03f, panel * 0.8f, BL, 0.3f);   // puerta
        b.caja(lx * 0.2f, 1.00f, lz * 0.5f + 0.005f, 0.04f, 0.1f, 0.02f, GRIS, MT, 0.7f);
        b.cil(0, 0, -lz * 0.15f, 0.12f, 0.30f, BLANCO, BL, 0.6f, 64.0f);                         // inodoro
        b.cil(0, 0.30f, -lz * 0.15f, 0.20f, 0.10f, BLANCO, BL, 0.6f, 64.0f);
        b.caja(0, 0.38f, -lz * 0.38f, 0.42f, 0.36f, 0.17f, BLANCO, BL, 0.6f, 64.0f);             // tanque
        break;
    }
    case PR_LAVAMANOS:
    {
        b.cil(0, 0, -lz * 0.1f, 0.07f, 0.75f, BLANCO, BL, 0.6f, 64.0f);
        b.caja(0, 0.75f, 0, lx * 0.85f, 0.12f, lz * 0.85f, BLANCO, BL, 0.6f, 64.0f);
        b.caja(0, 0.871f, lz * 0.05f, lx * 0.60f, 0.005f, lz * 0.50f, GRIS * 1.2f, BL, 0.7f, 64.0f);
        b.cil(0, 0.87f, -lz * 0.30f, 0.018f, 0.15f, GRIS, MT, 0.8f, 64.0f);
        b.caja(0, 1.00f, -lz * 0.22f, 0.025f, 0.025f, lz * 0.18f, GRIS, MT, 0.8f, 64.0f);
        b.caja(0, 1.20f, -lz * 0.46f, lx * 0.80f, 0.65f, 0.03f, glm::vec3(0.55f, 0.7f, 0.78f), BL, 1.0f, 128.0f);  // espejo
        break;
    }
    case PR_BANCA:
    {
        patas(lx * 0.9f, lz * 0.8f, 0.42f, 0.06f, OSCURO);
        for (int k = -1; k <= 1; k++)
            b.caja(0, 0.42f, k * lz * 0.33f, lx, 0.05f, lz * 0.28f, MADERA, MD);
        break;
    }
    case PR_COLUMNA:
    {
        b.caja(0, 0, 0, lx, ALTO_LIBRE, lz, glm::vec3(0.7f), BL);
        b.caja(0, 0, 0, lx * 1.04f, 0.10f, lz * 1.04f, OSCURO, BL);   // zocalo
        break;
    }
    case PR_RECEPCION:
    {
        b.caja(0, 0, lz * 0.30f, lx, 1.05f, lz * 0.22f, MADERA * 0.8f, MD);           // frente alto
        b.caja(0, 1.05f, lz * 0.30f, lx, 0.05f, lz * 0.36f, OSCURO, BL, 0.5f, 64.0f);
        b.caja(0, 0.72f, -lz * 0.05f, lx * 0.96f, 0.05f, lz * 0.50f, MADERA, MD);     // zona de trabajo
        for (int k = -1; k <= 1; k += 2)
            b.caja(k * (lx * 0.5f - 0.03f), 0, 0, 0.06f, 0.95f, lz * 0.80f, MADERA * 0.7f, MD);
        b.caja(-lx * 0.2f, 0.77f, -lz * 0.02f, 0.04f, 0.12f, 0.04f, NEGRO, BL);       // monitor
        b.caja(-lx * 0.2f, 0.86f, -lz * 0.02f, 0.45f, 0.28f, 0.03f, NEGRO, BL, 0.4f, 48.0f);
        break;
    }
    default:
        b.caja(0, 0, 0, lx, (pr.tipo == PR_COLUMNA ? ALTO_LIBRE : 0.9f), lz, glm::vec3(0.55f), T.metal);
    }
}

// --- puertas
// --- puertas
inline void dibujarPuerta(Shader& s, const Recursos& r, const Puerta& pu, float t)
{
    (void)t;
    if (pu.tipo == P_ARCO || pu.quemada) return;

    float y0 = pu.piso * ALTO_PISO;
    float alto = 2.08f;
    float grosor = 0.05f;

    float apertura = limitar((float)pu.abierta, 0.0f, 1.0f);
    float angulo = glm::radians(90.0f) * apertura;

    s.setInt("modo", MODO_OBJETO);
    unsigned int tex = pu.tipo == P_OFICINA ? r.tex.puerta : r.tex.metal;

    // Una hoja: la bisagra esta en 'bisagra'; sentido=+1 se extiende hacia +eje, -1 hacia -eje.
    // Las dos hojas de una puerta doble giran hacia el mismo lado.
    auto hoja = [&](glm::vec3 bisagra, float sentido, float largo, bool manija)
        {
            glm::mat4 m0 = glm::translate(glm::mat4(1.0f), bisagra);
            m0 = glm::rotate(m0, sentido * angulo, glm::vec3(0, 1, 0));

            glm::mat4 m;
            if (pu.horizontal)
            {
                m = glm::translate(m0, glm::vec3(sentido * largo * 0.5f, 0.0f, 0.0f));
                m = glm::scale(m, glm::vec3(largo, alto, grosor));
            }
            else
            {
                m = glm::translate(m0, glm::vec3(0.0f, 0.0f, sentido * largo * 0.5f));
                m = glm::scale(m, glm::vec3(grosor, alto, largo));
            }
            pintar(s, r.cubo, m, glm::vec3(0.8f), tex, 0.2f, 30.0f, 0.0f, 1.0f);

            if (manija)   // barra vertical cerca del centro de la puerta
            {
                glm::mat4 h;
                if (pu.horizontal)
                {
                    h = glm::translate(m0, glm::vec3(sentido * (largo - 0.10f), 0.85f, 0.0f));
                    h = glm::scale(h, glm::vec3(0.04f, 0.35f, grosor + 0.08f));
                }
                else
                {
                    h = glm::translate(m0, glm::vec3(0.0f, 0.85f, sentido * (largo - 0.10f)));
                    h = glm::scale(h, glm::vec3(grosor + 0.08f, 0.35f, 0.04f));
                }
                pintar(s, r.cubo, h, glm::vec3(0.75f), r.tex.metal, 0.8f, 64.0f, 0.0f, 1.0f);
            }
        };

    float a0 = pu.horizontal ? (float)pu.i : (float)pu.j;     // inicio del vano
    float a1 = a0 + pu.ancho;                                  // fin del vano
    float fijo = pu.horizontal ? (float)pu.j : (float)pu.i;    // posicion del muro

    auto punto = [&](float a) -> glm::vec3
        {
            return pu.horizontal ? glm::vec3(a, y0, fijo) : glm::vec3(fijo, y0, a);
        };

    if (pu.doble)
    {
        float largo = pu.ancho * 0.5f - 0.03f - 0.005f;        // deja 1 cm de luz en el centro
        hoja(punto(a0 + 0.03f), +1.0f, largo, true);
        hoja(punto(a1 - 0.03f), -1.0f, largo, true);
    }
    else
    {
        hoja(punto(a0 + 0.03f), +1.0f, pu.ancho - 0.06f, false);
    }
}

// --- carteles
inline void dibujarCartel(Shader& s, const Recursos& r, const Cartel& c)
{
    glm::vec3 up(0, 1, 0), n = glm::normalize(c.normal);
    glm::vec3 der = glm::normalize(glm::cross(up, n));
    glm::mat4 base(1.0f);
    base[0] = glm::vec4(der, 0); base[1] = glm::vec4(up, 0); base[2] = glm::vec4(n, 0);
    base[3] = glm::vec4(c.pos.x, c.piso * ALTO_PISO + c.elevacion, c.pos.z, 1.0f);

    const float GROSOR_CARTEL = 0.04f;                       // grosor del marco
    const float BORDE_CARTEL = 0.06f;                       // cuanto sobresale el marco (total)
    const float FRENTE_CARTEL = GROSOR_CARTEL * 0.5f + 0.006f; // la cara va por delante del marco

    // Marco
    s.setInt("modo", MODO_OBJETO);
    glm::mat4 marco = glm::scale(base, glm::vec3(c.ancho + BORDE_CARTEL, c.alto + BORDE_CARTEL, GROSOR_CARTEL));
    marco = glm::translate(marco, glm::vec3(0.0f, -0.5f, 0.0f));
    pintar(s, r.cubo, marco, glm::vec3(0.22f, 0.24f, 0.26f), r.tex.metal, 0.3f, 24.0f, 0.0f, 1.0f);

    // Cara
    glm::mat4 frente = glm::translate(base, glm::vec3(0.0f, 0.0f, FRENTE_CARTEL));
    frente = glm::scale(frente, glm::vec3(c.ancho, c.alto, 1.0f));
    frente = glm::translate(frente, glm::vec3(-0.5f, -0.5f, 0.0f));

    unsigned int tex = texturaCartel(c.textura);
    if (c.emisivo)
    {
        s.setInt("modo", MODO_EMISIVO);
        pintar(s, r.quad, frente, glm::vec3(1.0f), tex, 0, 1, 1.35f, 1.0f);
        s.setInt("modo", MODO_OBJETO);
    }
    else
    {
        pintar(s, r.quad, frente, glm::vec3(1.0f), tex, 0.1f, 10.0f, 0.0f, 1.0f);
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