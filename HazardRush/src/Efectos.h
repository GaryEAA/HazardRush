#pragma once

#include "Contratos.h"
#include "Geometria.h"
#include "Render.h"
#include "Camera.hpp"

struct PostProceso
{
    unsigned int fbo = 0, color = 0, profundidad = 0;
    unsigned int fboB[2] = { 0, 0 }, texB[2] = { 0, 0 };
    int w = 0, h = 0, bw = 0, bh = 0;
    bool activo = true;

    static unsigned int texturaHDR(int ancho, int alto)
    {
        unsigned int t;
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, ancho, alto, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return t;
    }

    void liberar()
    {
        if (fbo) { glDeleteFramebuffers(1, &fbo); glDeleteTextures(1, &color); glDeleteRenderbuffers(1, &profundidad); }
        if (fboB[0]) { glDeleteFramebuffers(2, fboB); glDeleteTextures(2, texB); }
        fbo = 0; fboB[0] = 0;
    }

    void crear(int ancho, int alto)
    {
        if (ancho <= 0 || alto <= 0) return;
        liberar();
        w = ancho; h = alto; bw = std::max(1, ancho / 2); bh = std::max(1, alto / 2);
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        color = texturaHDR(w, h);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
        glGenRenderbuffers(1, &profundidad);
        glBindRenderbuffer(GL_RENDERBUFFER, profundidad);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidad);
        bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glGenFramebuffers(2, fboB);
        for (int i = 0; i < 2; i++)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, fboB[i]);
            texB[i] = texturaHDR(bw, bh);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texB[i], 0);
            ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        activo = ok;
        if (!ok) std::printf("Aviso: framebuffer HDR no disponible, se dibuja sin bloom\n");
    }

    void empezar(const Ambiente& a)
    {
        if (!activo) { glClearColor(a.fondo.x, a.fondo.y, a.fondo.z, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); return; }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, w, h);
        glClearColor(a.fondo.x, a.fondo.y, a.fondo.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void terminar(Shader& post, const Recursos& r, int anchoPantalla, int altoPantalla, float tiempo, const Ambiente& a, float bloom)
    {
        if (!activo) return;
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);

        post.use();
        post.setInt("escena", 0);
        post.setInt("brillo", 1);
        post.setFloat("tiempo", tiempo);

        GLint locTexel = glGetUniformLocation(post.ID, "texel");

        // 0: Extraer brillo HDR en fboB[0] (resolucion bw x bh)
        glViewport(0, 0, bw, bh);
        if (locTexel >= 0) glUniform2f(locTexel, 1.0f / (float)bw, 1.0f / (float)bh);

        glBindFramebuffer(GL_FRAMEBUFFER, fboB[0]);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        post.setInt("paso", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, color);
        dibujarObjeto(r.quad);

        // 1 y 2: Blur gaussiano ping-pong (horizontal -> vertical) en varias pasadas
        const int iteraciones = 4;
        bool leerDeCero = true;
        for (int k = 0; k < iteraciones; k++)
        {
            // Blur horizontal (paso = 1)
            glBindFramebuffer(GL_FRAMEBUFFER, leerDeCero ? fboB[1] : fboB[0]);
            glClear(GL_COLOR_BUFFER_BIT);
            post.setInt("paso", 1);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, leerDeCero ? texB[0] : texB[1]);
            dibujarObjeto(r.quad);

            // Blur vertical (paso = 2)
            glBindFramebuffer(GL_FRAMEBUFFER, leerDeCero ? fboB[0] : fboB[1]);
            glClear(GL_COLOR_BUFFER_BIT);
            post.setInt("paso", 2);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, leerDeCero ? texB[1] : texB[0]);
            dibujarObjeto(r.quad);

            leerDeCero = true;
        }

        // 3: Componer escena HDR + bloom difuminado sobre la pantalla
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, anchoPantalla, altoPantalla);
        if (locTexel >= 0) glUniform2f(locTexel, 1.0f / (float)anchoPantalla, 1.0f / (float)altoPantalla);
        post.setInt("paso", 3);
        post.setFloat("bloomFuerza", bloom);
        post.setFloat("humo", a.humoJugador);
        post.setFloat("dano", a.dano);
        post.setFloat("exposicion", 1.0f);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, color);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texB[0]);
        dibujarObjeto(r.quad);

        glActiveTexture(GL_TEXTURE0);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
    }
};

struct MallaDinamica
{
    ObjetoGL o;
    bool creada = false;
    void subir(const Malla3D& m)
    {
        if (!creada)
        {
            glGenVertexArrays(1, &o.VAO); glGenBuffers(1, &o.VBO); glGenBuffers(1, &o.EBO);
            glBindVertexArray(o.VAO);
            glBindBuffer(GL_ARRAY_BUFFER, o.VBO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, o.EBO);
            int paso = FLOATS_POR_VERTICE * sizeof(float);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, paso, (void*)0); glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, paso, (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, paso, (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
            glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, paso, (void*)(8 * sizeof(float))); glEnableVertexAttribArray(3);
            glBindVertexArray(0);
            creada = true;
        }
        glBindVertexArray(o.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, o.VBO);
        glBufferData(GL_ARRAY_BUFFER, m.vertices.size() * sizeof(float), m.vertices.data(), GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, o.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.indices.size() * sizeof(unsigned int), m.indices.data(), GL_DYNAMIC_DRAW);
        o.cantidad = (int)m.indices.size();
        glBindVertexArray(0);
    }
};

enum TipoBillboard { BB_LLAMA = 0, BB_CHISPA = 1, BB_HUMO = 2 };

struct Billboards
{
    Malla3D m;
    MallaDinamica gpu;
    void limpiar() { m.vertices.clear(); m.indices.clear(); }

    void agregar(glm::vec3 c, const Camera& cam, float ancho, float alto, glm::vec3 color, float alfa, int tipo, float semilla, bool cilindrico)
    {
        glm::vec3 der = cilindrico ? glm::normalize(glm::vec3(cam.Right.x, 0.0f, cam.Right.z)) : cam.Right;
        glm::vec3 arr = cilindrico ? glm::vec3(0, 1, 0) : cam.Up;
        glm::vec3 base = (tipo == BB_LLAMA) ? c : c - arr * (alto * 0.5f);
        glm::vec3 a = base - der * (ancho * 0.5f), b = base + der * (ancho * 0.5f);
        glm::vec3 d = a + arr * alto, cc = b + arr * alto;
        unsigned int i0 = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
        glm::vec3 dato((float)alfa, (float)tipo, semilla);
        agregarVertice(m, a, color, { 0, 0 }, dato);
        agregarVertice(m, b, color, { 1, 0 }, dato);
        agregarVertice(m, cc, color, { 1, 1 }, dato);
        agregarVertice(m, d, color, { 0, 1 }, dato);
        m.indices.insert(m.indices.end(), { i0, i0 + 1, i0 + 2, i0, i0 + 2, i0 + 3 });
    }

    void dibujar(Shader& s, const Recursos& r)
    {
        if (m.indices.empty()) return;
        gpu.subir(m);
        s.setInt("modo", MODO_BILLBOARD);
        s.setMat4("model", glm::mat4(1.0f));
        usarTextura(r.tex.blanco, 0);
        dibujarObjeto(gpu.o);
        s.setInt("modo", MODO_OBJETO);
    }
};

struct Particula
{
    glm::vec3 pos, vel;
    float vida, vidaMax, tam;
    int tipo;
    glm::vec3 color;
    float semilla;
    float gravedad;
};

struct Particulas
{
    std::vector<Particula> lista;
    Azar az{ 777u };
    const size_t MAXIMO = 900;

    void chispa(glm::vec3 p, float fuerza)
    {
        if (lista.size() >= MAXIMO) return;
        Particula q;
        q.pos = p; q.tipo = BB_CHISPA; q.semilla = az.siguiente() * 50.0f;
        q.vel = glm::vec3(az.rango(-1.6f, 1.6f) * fuerza, az.rango(1.5f, 3.4f) * fuerza, az.rango(-1.6f, 1.6f) * fuerza);
        q.vidaMax = q.vida = az.rango(0.35f, 0.85f);
        q.tam = az.rango(0.03f, 0.065f);
        q.color = glm::vec3(1.0f, az.rango(0.45f, 0.75f), 0.18f);
        q.gravedad = 5.5f;
        lista.push_back(q);
    }
    void humo(glm::vec3 p, float tam, float vida)
    {
        if (lista.size() >= MAXIMO) return;
        Particula q;
        q.pos = p; q.tipo = BB_HUMO; q.semilla = az.siguiente() * 50.0f;
        q.vel = glm::vec3(az.rango(-0.25f, 0.25f), az.rango(0.65f, 1.25f), az.rango(-0.25f, 0.25f));
        q.vidaMax = q.vida = vida;
        q.tam = tam;
        float g = az.rango(0.08f, 0.18f);
        q.color = glm::vec3(g, g, g * 0.96f);
        q.gravedad = -0.25f;
        lista.push_back(q);
    }
    void espuma(glm::vec3 p, glm::vec3 dir)
    {
        if (lista.size() >= MAXIMO) return;
        Particula q;
        q.pos = p; q.tipo = BB_HUMO; q.semilla = az.siguiente() * 50.0f;
        q.vel = dir * az.rango(4.0f, 6.0f) + glm::vec3(az.rango(-0.4f, 0.4f), az.rango(-0.2f, 0.4f), az.rango(-0.4f, 0.4f));
        q.vidaMax = q.vida = az.rango(0.5f, 0.9f);
        q.tam = az.rango(0.12f, 0.25f);
        q.color = glm::vec3(0.9f, 0.92f, 0.95f);
        q.gravedad = 1.5f;
        lista.push_back(q);
    }

    void actualizar(float dt, float techoY)
    {
        for (size_t i = 0; i < lista.size();)
        {
            Particula& q = lista[i];
            q.vida -= dt;
            if (q.vida <= 0.0f) { lista[i] = lista.back(); lista.pop_back(); continue; }
            float k = 1.0f - (q.vida / std::max(q.vidaMax, 0.001f));
            q.vel.y -= q.gravedad * dt;
            if (q.tipo == BB_CHISPA)
            {
                q.vel.x *= (1.0f - 1.5f * dt);
                q.vel.z *= (1.0f - 1.5f * dt);
            }
            else
            {
                q.vel.x += std::sin(k * 8.0f + q.semilla) * 0.35f * dt;
                q.vel.z += std::cos(k * 7.0f + q.semilla) * 0.35f * dt;
                q.vel *= (1.0f - 0.5f * dt);
            }
            q.pos += q.vel * dt;
            if (q.pos.y > techoY - 0.05f) { q.pos.y = techoY - 0.05f; if (q.vel.y > 0.0f) q.vel.y = 0.0f; q.vel.x += 0.3f * dt; }
            i++;
        }
    }

    void agregarA(Billboards& chispas, Billboards& humos, const Camera& cam, float t)
    {
        (void)t;
        for (const Particula& q : lista)
        {
            float f = q.vida / q.vidaMax;
            if (q.tipo == BB_CHISPA)
                chispas.agregar(q.pos, cam, q.tam, q.tam, q.color, f, BB_CHISPA, q.semilla, false);
            else
            {
                float cre = 1.0f + (1.0f - f) * 1.8f;
                humos.agregar(q.pos, cam, q.tam * cre, q.tam * cre, q.color, std::min(1.0f, f * 1.4f) * 0.55f, BB_HUMO, q.semilla, false);
            }
        }
    }
};
