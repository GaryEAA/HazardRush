#pragma once
#include "Contratos.h"
#include "Geometria.h"
#include "Texturas.h"

struct Recursos
{
    ObjetoGL cubo, esfera, cilindro, cono, plano, quad;
    Texturas tex;
};

inline Recursos crearRecursos()
{
    Recursos r;
    r.cubo = subirMalla(generarCubo(), GL_TRIANGLES);
    r.esfera = subirMalla(generarEsfera(20, 12), GL_TRIANGLES);
    r.cilindro = subirMalla(generarCilindro(16), GL_TRIANGLES);
    r.cono = subirMalla(generarCono(14), GL_TRIANGLES);
    r.plano = subirMalla(generarPlano(), GL_TRIANGLES);
    r.quad = subirMalla(generarQuad(), GL_TRIANGLES);
    r.tex = cargarTexturasDelProyecto();
    return r;
}

inline void setVec2(Shader& s, const char* nombre, float x, float y)
{
    glUniform2f(glGetUniformLocation(s.ID, nombre), x, y);
}

inline void pintar(Shader& s, const ObjetoGL& o, const glm::mat4& m, glm::vec3 color, unsigned int textura,
    float espec = 0.10f, float brillo = 16.0f, float emision = 0.0f, float alfa = 1.0f, float tx = 0.0f, float ty = 0.0f)
{
    s.setMat4("model", m);
    s.setVec3("colorBase", color);
    s.setFloat("especular", espec);
    s.setFloat("brillo", brillo);
    s.setFloat("emision", emision);
    s.setFloat("alfa", alfa);
    setVec2(s, "tileo", tx, ty);
    usarTextura(textura, 0);
    dibujarObjeto(o);
}

inline void prepararFrame(Shader& s, const glm::mat4& view, const glm::mat4& proyeccion, glm::vec3 camaraPos, float tiempo, const Ambiente& a)
{
    s.use();
    s.setMat4("projection", proyeccion);
    s.setMat4("view", view);
    s.setVec3("camaraPos", camaraPos);
    s.setVec3("luzDir", a.luzDir);
    s.setFloat("luzDirFuerza", a.luzDirFuerza);
    s.setFloat("ambiente", a.ambiente);
    s.setVec3("colorNiebla", a.niebla);
    s.setFloat("nieblaK", a.nieblaK);
    s.setFloat("tiempo", tiempo);
    s.setInt("tex0", 0);

    int n = (int)std::min<size_t>(a.luces.size(), MAX_LUCES);
    float pos[MAX_LUCES * 3] = { 0 }, col[MAX_LUCES * 3] = { 0 }, att[MAX_LUCES] = { 0 };
    for (int i = 0; i < n; i++)
    {
        pos[i * 3] = a.luces[i].pos.x; pos[i * 3 + 1] = a.luces[i].pos.y; pos[i * 3 + 2] = a.luces[i].pos.z;
        col[i * 3] = a.luces[i].color.x; col[i * 3 + 1] = a.luces[i].color.y; col[i * 3 + 2] = a.luces[i].color.z;
        att[i] = a.luces[i].atenuacion;
    }
    s.setInt("nLuces", n);
    glUniform3fv(glGetUniformLocation(s.ID, "luzPos"), MAX_LUCES, pos);
    glUniform3fv(glGetUniformLocation(s.ID, "luzCol"), MAX_LUCES, col);
    glUniform1fv(glGetUniformLocation(s.ID, "luzAtt"), MAX_LUCES, att);
    s.setInt("linternaOn", a.linterna ? 1 : 0);
    s.setVec3("linternaPos", a.linternaPos);
    s.setVec3("linternaDir", a.linternaDir);
}
