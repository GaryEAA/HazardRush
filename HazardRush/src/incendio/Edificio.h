#pragma once

#include "../Contratos.h"

const float ALTO_PISO = 3.2f;     // de suelo a suelo
const float ALTO_LIBRE = 3.0f;    // suelo a cielo raso
const float GROSOR = 0.14f;       // grosor de muros
const int MAX_PISOS = 4;

// 1 = edificio de 2 a 4 pisos con escaleras
// 0 = SOLO planta baja (version inicial). Solo se activará despues de terminar la tarea [O1].
#define MULTIPISO 1

// geometria de la escalera (coordenadas locales u,v del nucleo)
const float NUC_ANCHO = 4.0f;
const float NUC_PROF = 7.0f;
const float ESC_ENTRADA = 1.4f;   // vestibulo plano
const float ESC_TRAMO = 4.0f;     // longitud de cada tramo
const float ESC_SUBE = 1.6f;      // lo que sube cada tramo

enum TipoCelda : uint8_t { C_VACIO = 0, C_PASILLO, C_SALA, C_NUCLEO };
enum TipoSala { S_OFICINA, S_REUNION, S_COCINA, S_SERVIDORES, S_BANO, S_ARCHIVO, S_LOBBY, S_PASILLO, S_NUCLEO, S_DEPOSITO };
enum TipoPuerta { P_OFICINA, P_CORTAFUEGO, P_SALIDA, P_ARCO };   // P_ARCO = vano sin hoja

enum TipoProp
{
    PR_ESCRITORIO, PR_SILLA, PR_ESTANTE, PR_ARCHIVADOR, PR_SOFA, PR_MESA_REUNION, PR_PLANTA,
    PR_IMPRESORA, PR_DISPENSADOR, PR_REFRIGERADOR, PR_MESON, PR_SERVIDOR, PR_BASURERO,
    PR_EXTINTOR, PR_CAJAS, PR_CUBICULO, PR_LAVAMANOS, PR_BANCA, PR_COLUMNA, PR_RECEPCION
};

struct Puerta
{
    int piso = 0;
    bool horizontal = true;   // true: el borde corre a lo largo de x (z = j)
    int i = 0, j = 0;         // horizontal: celdas x=i.., borde z=j ; vertical: borde x=i, celdas z=j..
    int ancho = 1;
    int tipo = P_OFICINA;
    float abierta = 0.0f, objetivo = 0.0f;
    bool atascada = false;    // bloqueada (no se puede abrir)
    bool quemada = false;
    int lado = 1;             // hacia que lado gira la hoja (+1 / -1)
    float tAbierta = 0.0f;
    // fuego sobre la puerta (madera)
    float calor = 0.0f, intens = 0.0f;
    bool inflamable = true;
    bool doble = false;       // entrada principal
    glm::vec3 centro = glm::vec3(0.0f);
    int zonaA = -1, zonaB = -1;
    std::string rotulo;
};

struct Prop
{
    int tipo = PR_CAJAS;
    int piso = 0;
    glm::vec3 pos = glm::vec3(0.0f);  // centro en x,z ; y = suelo del piso
    glm::vec2 tam = glm::vec2(1.0f);  // huella (x,z) ya rotada
    int rot = 0;                      // 0..3 (90 grados)
    int zona = -1;
    bool solido = true;
    bool inflamable = false;
    float comb = 0.0f;                // combustible restante
    float combIni = 0.0f;
    float calor = 0.0f;               // calor acumulado
    float ignicion = 1.0f;            // calor necesario
    float intens = 0.0f;              // 0..1 (llama)
    float humo = 1.0f;                // multiplicador de humo
    uint8_t estado = 0;               // 0 sana, 1 ardiendo, 2 consumida
    uint32_t semilla = 0;
};

struct Zona
{
    int piso = 0;
    int tipo = S_PASILLO;
    glm::vec2 centro = glm::vec2(0.0f);
    int celdas = 0;
    std::vector<int> vecinas;         // zonas conectadas (por puerta o arco)
};

struct Lampara
{
    int piso = 0;
    int zona = 0;
    glm::vec3 pos = glm::vec3(0.0f);
    int tipo = 0;                     // 0 techo, 1 emergencia, 2 alarma
};

struct Cartel
{
    int piso = 0;
    glm::vec3 pos = glm::vec3(0.0f);  // centro
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 1.0f);
    float ancho = 0.6f, alto = 0.22f;
    std::string textura;
    bool emisivo = true;
    float elevacion = 0.0f;
};

struct Nucleo
{
    int x0 = 0;               // celda x del borde izquierdo
    int zBorde = 0;           // z (entero) del borde del pasillo
    int lado = -1;            // -1: norte (z decrece), +1: sur
    bool atascadoEnPiso[MAX_PISOS] = { false, false, false, false };
    int puerta[MAX_PISOS] = { -1, -1, -1, -1 };
    char letra = 'A';
    // mapa local -> mundo
    glm::vec2 aMundo(float u, float v) const { return glm::vec2((float)x0 + u, (float)zBorde + (float)lado * v); }
};

struct Colisionador { float x0, z0, x1, z1; };   // AABB en planta

struct Piso
{
    std::vector<uint8_t> tipo;      // W*D
    std::vector<int16_t> zona;      // W*D
    std::vector<int16_t> bh;        // (D+1)*W : 0 libre, 1 muro, >=2 puerta(idx+2)
    std::vector<int16_t> bv;        // D*(W+1)
    std::vector<Colisionador> muros;
    std::vector<Colisionador> suelo;     // huecos? (reservado)
    std::vector<Prop> props;
    std::vector<Lampara> lamparas;
    std::vector<Cartel> carteles;
};

struct Edificio
{
    int W = 48, D = 17;
    int nPisos = 2;
    int zc0 = 7, zc1 = 10;       // pasillo: celdas z in [zc0, zc1)
    uint32_t semilla = 1;
    std::vector<Piso> pisos;
    std::vector<Puerta> puertas;
    std::vector<Zona> zonas;
    std::vector<Nucleo> nucleos;
    std::vector<int> salidas;                // indices de puertas P_SALIDA
    std::vector<std::vector<int>> pisoPuertas;

    int idx(int x, int z) const { return z * W + x; }
    bool dentro(int x, int z) const { return x >= 0 && z >= 0 && x < W && z < D; }
    float yPiso(int p) const { return p * ALTO_PISO; }

    int16_t& bordeH(int p, int x, int j) { return pisos[p].bh[j * W + x]; }
    int16_t& bordeV(int p, int i, int z) { return pisos[p].bv[z * (W + 1) + i]; }
    int16_t bordeH(int p, int x, int j) const { return pisos[p].bh[j * W + x]; }
    int16_t bordeV(int p, int i, int z) const { return pisos[p].bv[z * (W + 1) + i]; }

    // Borde cruzado al pasar de (x,z) en direccion d (0:+x 1:-x 2:+z 3:-z). -1 si fuera del mapa
    int16_t borde(int p, int x, int z, int d) const
    {
        switch (d)
        {
        case 0: return bordeV(p, x + 1, z);
        case 1: return bordeV(p, x, z);
        case 2: return bordeH(p, x, z + 1);
        default: return bordeH(p, x, z);
        }
    }

    // Puerta cerrada/abierta? devuelve nullptr si el borde es libre o muro
    const Puerta* puertaEn(int p, int x, int z, int d) const
    {
        int16_t b = borde(p, x, z, d);
        return b >= 2 ? &puertas[b - 2] : nullptr;
    }

    // Se puede pasar caminando entre celdas? (cuenta puertas cerradas como pasables si no estan atascadas)
    bool transitable(int p, int x, int z, int d, bool contarAtascadas = false) const
    {
        int16_t b = borde(p, x, z, d);
        if (b == 0) return true;
        if (b == 1) return false;
        const Puerta& pu = puertas[b - 2];
        if (pu.quemada) return true;
        return contarAtascadas ? true : !pu.atascada;
    }

    float pasoHumo(int p, int x, int z, int d) const   // 0...1 cuanto humo ocalor atraviesa
    {
        int16_t b = borde(p, x, z, d);
        if (b == 0) return 1.0f;
        if (b == 1) return 0.0f;
        const Puerta& pu = puertas[b - 2];
        if (pu.tipo == P_ARCO || pu.quemada) return 1.0f;
        return 0.04f + 0.96f * limitar(pu.abierta * 1.6f, 0.0f, 1.0f);
    }
};
