#pragma once
#include "Contratos.h"
#include "Render.h"
#include "Camera.hpp"
struct Billboards;

class Escenario
{
public:
    virtual ~Escenario() {}

    virtual const char* nombre() const = 0;
    virtual const char* resumen() const = 0;
    virtual bool disponible() const { return true; }

    virtual void iniciar(const Dificultad& d, uint32_t semilla) = 0;
    virtual void actualizar(const Entradas& e, float dt) = 0;
    virtual EstadoJuego estado() const = 0;
    virtual Resultado resultado() const { return Resultado(); }

    virtual Camera* camara() { return nullptr; }          // camara (primera persona)
    virtual Ambiente ambiente() const { return Ambiente(); }

    virtual void dibujar(Shader& s, const Recursos& r, float tiempo) {}
    virtual void dibujarHUD(Shader& s, const Recursos& r, float tiempo) {}
    virtual std::string titulo() const { return nombre(); }
};

class EscenarioPendiente : public Escenario
{
public:
    EscenarioPendiente(const char* nombre, const char* resumen) : nombre_(nombre), resumen_(resumen) {}
    const char* nombre() const override { return nombre_; }
    const char* resumen() const override { return resumen_; }
    bool disponible() const override { return false; }
    void iniciar(const Dificultad&, uint32_t) override {}
    void actualizar(const Entradas&, float) override {}
    EstadoJuego estado() const override { return JUGANDO; }

private:
    const char* nombre_;
    const char* resumen_;
};
