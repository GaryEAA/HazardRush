#pragma once
// ============================================================================
//  Ajustes en vivo (calibracion).  Los valores por defecto = el juego tal cual.
//  El panel ImGui (F1) modifica esta estructura; Incendio.h / Fuego.h la leen.
//  Poner PANEL_DEBUG en 0 para la version final: el panel desaparece (y ImGui no se compila).
// ============================================================================
#define PANEL_DEBUG 1

struct InfoDebug               // la llena el escenario cada frame (solo lectura en el panel)
{
    int piso = 0, nPisos = 0, ardiendo = 0;
    float salud = 100.0f, humoJ = 0.0f, calor = 0.0f, t = 0.0f;
    bool energia = true, alarma = false;
};

struct Ajustes
{
    // ---- fuego / humo
    float velFuego = 1.0f;     // multiplica la velocidad del fuego elegida por la dificultad
    float humo = 1.0f;         // multiplica el humo producido
    float kCalor = 0.22f;      // calor irradiado entre objetos (Fuego.h)
    float kConsumo = 0.35f;    // consumo de combustible (Fuego.h)
    // ---- tiempos
    float corteExtra = 0.0f;   // segundos extra antes del corte de luz
    float ventMult = 1.0f;     // multiplica el tiempo de inicio de los ductos de ventilacion
    // ---- jugador
    float velCamina = 1.0f;    // multiplica camina/corre/agachado
    float danoHumo = 1.0f;
    float danoFuego = 1.0f;
    bool invulnerable = false; // para recorrer el edificio sin morir (pruebas)
    // ---- video
    bool bloom = true;         // tecla B tambien
    // ---- info
    InfoDebug info;

    void restaurar() { bool b = bloom; *this = Ajustes(); bloom = b; }
};

inline Ajustes& ajustes() { static Ajustes a; return a; }
