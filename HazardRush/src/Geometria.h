#pragma once
#include "Contratos.h"

const int FLOATS_POR_VERTICE = 11;

inline void agregarVertice(Malla3D& m, glm::vec3 p, glm::vec3 color, glm::vec2 uv, glm::vec3 n)
{
    m.vertices.insert(m.vertices.end(), { p.x, p.y, p.z, color.x, color.y, color.z, uv.x, uv.y, n.x, n.y, n.z });
}

inline void agregarCara(Malla3D& m, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n)
{
    unsigned int base = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
    glm::vec3 blanco(1.0f);
    agregarVertice(m, a, blanco, { 0.0f, 0.0f }, n);
    agregarVertice(m, b, blanco, { 1.0f, 0.0f }, n);
    agregarVertice(m, c, blanco, { 1.0f, 1.0f }, n);
    agregarVertice(m, d, blanco, { 0.0f, 1.0f }, n);
    m.indices.insert(m.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
}

inline Malla3D generarCubo()
{
    Malla3D m;
    glm::vec3 p000(-0.5f, 0.0f, -0.5f), p100(0.5f, 0.0f, -0.5f), p110(0.5f, 1.0f, -0.5f), p010(-0.5f, 1.0f, -0.5f);
    glm::vec3 p001(-0.5f, 0.0f, 0.5f), p101(0.5f, 0.0f, 0.5f), p111(0.5f, 1.0f, 0.5f), p011(-0.5f, 1.0f, 0.5f);
    agregarCara(m, p001, p101, p111, p011, { 0.0f, 0.0f, 1.0f });
    agregarCara(m, p100, p000, p010, p110, { 0.0f, 0.0f, -1.0f });
    agregarCara(m, p101, p100, p110, p111, { 1.0f, 0.0f, 0.0f });
    agregarCara(m, p000, p001, p011, p010, { -1.0f, 0.0f, 0.0f });
    agregarCara(m, p011, p111, p110, p010, { 0.0f, 1.0f, 0.0f });
    agregarCara(m, p000, p100, p101, p001, { 0.0f, -1.0f, 0.0f });
    return m;
}

inline Malla3D generarEsfera(int sectores, int stacks)
{
    Malla3D m;
    for (int i = 0; i <= stacks; ++i)
    {
        float va = PI / 2.0f - i * PI / stacks;
        float xz = std::cos(va), y = std::sin(va);
        for (int j = 0; j <= sectores; ++j)
        {
            float a = j * 2.0f * PI / sectores;
            glm::vec3 p(xz * std::cos(a), y, -xz * std::sin(a));
            agregarVertice(m, p, glm::vec3(1.0f), { (float)j / sectores, 1.0f - (float)i / stacks }, p);
        }
    }
    for (int i = 0; i < stacks; ++i)
    {
        int k1 = i * (sectores + 1), k2 = k1 + sectores + 1;
        for (int j = 0; j < sectores; ++j, ++k1, ++k2)
        {
            if (i != 0)
                m.indices.insert(m.indices.end(), { (unsigned)k1, (unsigned)k2, (unsigned)k1 + 1 });
            if (i != stacks - 1)
                m.indices.insert(m.indices.end(), { (unsigned)k1 + 1, (unsigned)k2, (unsigned)k2 + 1 });
        }
    }
    return m;
}

inline Malla3D generarCilindro(int segmentos)
{
    Malla3D m;
    glm::vec3 blanco(1.0f);
    for (int k = 0; k <= segmentos; k++)
    {
        float a = 2.0f * PI * k / segmentos;
        float c = std::cos(a), s = -std::sin(a);
        float u = (float)k / segmentos;
        agregarVertice(m, { c, 0.0f, s }, blanco, { u, 0.0f }, { c, 0.0f, s });
        agregarVertice(m, { c, 1.0f, s }, blanco, { u, 1.0f }, { c, 0.0f, s });
    }
    for (int k = 0; k < segmentos; k++)
    {
        unsigned int a = k * 2;
        m.indices.insert(m.indices.end(), { a, a + 2, a + 1, a + 1, a + 2, a + 3 });
    }
    unsigned int centroInf = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
    agregarVertice(m, { 0.0f, 0.0f, 0.0f }, blanco, { 0.5f, 0.5f }, { 0.0f, -1.0f, 0.0f });
    unsigned int centroSup = centroInf + 1;
    agregarVertice(m, { 0.0f, 1.0f, 0.0f }, blanco, { 0.5f, 0.5f }, { 0.0f, 1.0f, 0.0f });
    unsigned int aroInf = centroSup + 1;
    for (int k = 0; k <= segmentos; k++)
    {
        float a = 2.0f * PI * k / segmentos;
        float c = std::cos(a), s = -std::sin(a);
        agregarVertice(m, { c, 0.0f, s }, blanco, { 0.5f + 0.5f * c, 0.5f + 0.5f * s }, { 0.0f, -1.0f, 0.0f });
        agregarVertice(m, { c, 1.0f, s }, blanco, { 0.5f + 0.5f * c, 0.5f + 0.5f * s }, { 0.0f, 1.0f, 0.0f });
    }
    for (int k = 0; k < segmentos; k++)
    {
        unsigned int i0 = aroInf + k * 2;
        m.indices.insert(m.indices.end(), { centroInf, i0 + 2, i0 });
        m.indices.insert(m.indices.end(), { centroSup, i0 + 1, i0 + 3 });
    }
    return m;
}

inline Malla3D generarCono(int segmentos)
{
    Malla3D m;
    glm::vec3 blanco(1.0f);
    unsigned int cima = 0;
    agregarVertice(m, { 0.0f, 1.0f, 0.0f }, blanco, { 0.5f, 1.0f }, { 0.0f, 1.0f, 0.0f });
    for (int k = 0; k <= segmentos; k++)
    {
        float a = 2.0f * PI * k / segmentos;
        float c = std::cos(a), s = -std::sin(a);
        glm::vec3 n = glm::normalize(glm::vec3(c, 0.5f, s));
        agregarVertice(m, { c, 0.0f, s }, blanco, { (float)k / segmentos, 0.0f }, n);
    }
    for (int k = 0; k < segmentos; k++)
        m.indices.insert(m.indices.end(), { cima, (unsigned)(k + 2), (unsigned)(k + 1) });
    unsigned int centro = (unsigned int)(m.vertices.size() / FLOATS_POR_VERTICE);
    agregarVertice(m, { 0.0f, 0.0f, 0.0f }, blanco, { 0.5f, 0.5f }, { 0.0f, -1.0f, 0.0f });
    for (int k = 0; k <= segmentos; k++)
    {
        float a = 2.0f * PI * k / segmentos;
        agregarVertice(m, { std::cos(a), 0.0f, -std::sin(a) }, blanco, { 0.5f, 0.5f }, { 0.0f, -1.0f, 0.0f });
    }
    for (int k = 0; k < segmentos; k++)
        m.indices.insert(m.indices.end(), { centro, centro + 1 + k, centro + 2 + k });
    return m;
}

inline Malla3D generarQuad()
{
    Malla3D m;
    agregarCara(m, { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f });
    return m;
}

inline Malla3D generarPlano()
{
    Malla3D m;
    agregarCara(m, { -0.5f, 0.0f, 0.5f }, { 0.5f, 0.0f, 0.5f }, { 0.5f, 0.0f, -0.5f }, { -0.5f, 0.0f, -0.5f }, { 0.0f, 1.0f, 0.0f });
    return m;
}

inline ObjetoGL subirMalla(const Malla3D& malla, GLenum primitiva)
{
    ObjetoGL o;
    o.primitiva = primitiva;
    o.cantidad = (int)malla.indices.size();

    glGenVertexArrays(1, &o.VAO);
    glGenBuffers(1, &o.VBO);
    glGenBuffers(1, &o.EBO);
    glBindVertexArray(o.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, o.VBO);
    glBufferData(GL_ARRAY_BUFFER, malla.vertices.size() * sizeof(float), malla.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, o.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, malla.indices.size() * sizeof(unsigned int), malla.indices.data(), GL_STATIC_DRAW);

    int paso = FLOATS_POR_VERTICE * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, paso, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, paso, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, paso, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, paso, (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);

    glBindVertexArray(0);
    return o;
}

inline void dibujarObjeto(const ObjetoGL& o)
{
    glBindVertexArray(o.VAO);
    glDrawElements(o.primitiva, o.cantidad, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}
