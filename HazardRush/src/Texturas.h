#pragma once
#include <iostream>
#include <map>
#include <string>
#include "stb_image/stb_image.h"
#include "Contratos.h"
#include <unordered_map>
#include <string>

inline unsigned int cargarTextura(const char* ruta)
{
    static std::map<std::string, unsigned int> cache;
    auto it = cache.find(ruta);
    if (it != cache.end())
        return it->second;

    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int ancho, alto, canales;
    unsigned char* datos = stbi_load(ruta, &ancho, &alto, &canales, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (datos)
    {
        GLenum formato = canales == 1 ? GL_RED : (canales == 4 ? GL_RGBA : GL_RGB);
        glTexImage2D(GL_TEXTURE_2D, 0, formato, ancho, alto, 0, formato, GL_UNSIGNED_BYTE, datos);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "No se pudo cargar: " << ruta << "\n";
        unsigned char gris[3] = { 128, 128, 128 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, gris);
    }
    stbi_image_free(datos);
    cache[ruta] = id;
    return id;
}

struct Texturas
{
    unsigned int alfombra, baldosa, pared, concreto, techo, madera, puerta, metal, escombro, tela;
    unsigned int asfalto, pasto, fachada, blanco, humo, cuadro;
};

// carteles (salida.png, piso1.png ...)
inline unsigned int texturaCartel(const std::string& nombre)
{
    static std::unordered_map<std::string, unsigned int> cache;
    auto it = cache.find(nombre);
    if (it != cache.end()) return it->second;

    unsigned int id = cargarTextura(("res/Texture/" + nombre).c_str());
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    cache[nombre] = id;
    return id;
}

inline Texturas cargarTexturasDelProyecto()
{
    stbi_set_flip_vertically_on_load(true);
    Texturas t;
    t.alfombra = cargarTextura("res/Texture/alfombra.jpg");
    t.baldosa = cargarTextura("res/Texture/baldosa.jpg");
    t.pared = cargarTextura("res/Texture/pared.jpg");
    t.concreto = cargarTextura("res/Texture/concreto.jpg");
    t.techo = cargarTextura("res/Texture/techo.jpg");
    t.madera = cargarTextura("res/Texture/madera.jpg");
    t.puerta = cargarTextura("res/Texture/puerta.jpg");
    t.metal = cargarTextura("res/Texture/metal.jpg");
    t.escombro = cargarTextura("res/Texture/escombro.jpg");
    t.tela = cargarTextura("res/Texture/tela.jpg");
    t.asfalto = cargarTextura("res/Texture/asfalto.jpg");
    t.pasto = cargarTextura("res/Texture/pasto.jpg");
    t.fachada = cargarTextura("res/Texture/fachada.jpg");
    t.blanco = cargarTextura("res/Texture/blanco.png");
    t.humo = cargarTextura("res/Texture/humo.png");
    t.cuadro = cargarTextura("res/Texture/cuadro.jpg");
    return t;
}

inline void usarTextura(unsigned int id, int unidad = 0)
{
    glActiveTexture(GL_TEXTURE0 + unidad);
    glBindTexture(GL_TEXTURE_2D, id);
}
