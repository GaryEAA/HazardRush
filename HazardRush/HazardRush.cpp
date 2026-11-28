#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>
#include <memory>

#include "src/Shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "src/Contratos.h"
#include "src/Geometria.h"
#include "src/Texturas.h"
#include "src/Render.h"
#include "src/Texto.h"
#include "src/HUD.h"
#include "src/Camera.hpp"
#include "src/Controles.h"
#include "src/Efectos.h"
#include "src/Escenario.h"
#include "src/Menu.h"
#include "src/incendio/Incendio.h"
#include "src/PanelDebug.h"

#define SCR_WIDTH 1280
#define SCR_HEIGHT 720

float aspecto = (float)SCR_WIDTH / (float)SCR_HEIGHT;
float deltaTime = 0.0f;
float lastFrame = 0.0f;
const float FOV = 72.0f;

PostProceso post;
bool pantallaCambio = false;

void responsive(GLFWwindow* window, int width, int height);
void mouse_cursor_position(GLFWwindow* window, double xpos, double ypos);

int main(int argc, char** argv)
{
	glfwInit();

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Simulador de Gestion de Riesgos", NULL, NULL);

	if (!window)
	{
		std::cout << "Error en la inicializacion de la ventana\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, responsive);
	glfwSetCursorPosCallback(window, mouse_cursor_position);

	if (glewInit() != GLEW_OK)
	{
		std::cout << "Error al iniciar GLEW\n";
		glfwTerminate();
		return -1;
	}

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	int fbw, fbh;
	glfwGetFramebufferSize(window, &fbw, &fbh);
	responsive(window, fbw, fbh);

	Recursos recursos = crearRecursos();
	iniciarHUD();
	iniciarTexto();
	PanelDebug panel;
	panel.iniciar(window);

	Shader myShader("res/Shader/vertexShader.glsl", "res/Shader/fragmentShader.glsl");
	Shader postShader("res/Shader/post.vs", "res/Shader/post.fs");
	post.crear(fbw, fbh);

	std::vector<std::unique_ptr<Escenario>> escenarios;
	escenarios.emplace_back(new EscenarioIncendio());
	escenarios.emplace_back(new EscenarioPendiente("Sismo en la ciudad", "Proximo nivel: sobrevive a un sismo y gestiona la evacuacion."));
	escenarios.emplace_back(new EscenarioPendiente("Tsunami en la costa", "Proximo nivel: decide cuando dar la alarma y a donde evacuar."));

	EstadoMenu menu;
	ModoApp modo = APP_MENU;
	Escenario* actual = nullptr;
	Resultado resultado;
	float tiempoSim = 0.0f;
	float tMenu = 0.0f;
	bool pausa = false;
	float tras = 0.0f;
	bool& bloomOn = ajustes().bloom;

	auto cursor = [&](bool juego)
		{
			glfwSetInputMode(window, GLFW_CURSOR, juego ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
			mouse().primero = true;
		};

	auto empezar = [&]()
		{
			actual = escenarios[menu.escenario].get();
			actual->iniciar(menu.dif, (uint32_t)(glfwGetTime() * 1000.0) ^ (uint32_t)std::time(nullptr));
			tiempoSim = 0.0f;
			pausa = false;
			tras = 0.0f;
			modo = APP_JUEGO;
			panel.abierto = false;
			cursor(true);
		};

	while (!glfwWindowShouldClose(window))
	{
		float currentFrame = (float)glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;
		tMenu += deltaTime;
		if (menu.tAviso > 0.0f)
			menu.tAviso -= deltaTime;

		actualizarTeclas(window);

		int n = (int)escenarios.size();
		if (modo == APP_MENU)
		{
			if (pulsada(GLFW_KEY_DOWN) || pulsada(GLFW_KEY_S)) menu.escenario = (menu.escenario + 1) % n;
			if (pulsada(GLFW_KEY_UP) || pulsada(GLFW_KEY_W)) menu.escenario = (menu.escenario + n - 1) % n;
			if (pulsada(GLFW_KEY_ENTER))
			{
				if (escenarios[menu.escenario]->disponible())
					modo = APP_DIFICULTAD;
				else
				{
					menu.aviso = "Este escenario estara disponible en la siguiente entrega";
					menu.tAviso = 2.5f;
				}
			}
			if (pulsada(GLFW_KEY_ESCAPE))
				glfwSetWindowShouldClose(window, GLFW_TRUE);
		}
		else if (modo == APP_DIFICULTAD)
		{
			int* valores[3] = { &menu.dif.fuego, &menu.dif.bloqueo, &menu.dif.visibilidad };
			if (pulsada(GLFW_KEY_DOWN) || pulsada(GLFW_KEY_S)) menu.fila = (menu.fila + 1) % 3;
			if (pulsada(GLFW_KEY_UP) || pulsada(GLFW_KEY_W)) menu.fila = (menu.fila + 2) % 3;
			if (pulsada(GLFW_KEY_RIGHT) || pulsada(GLFW_KEY_D)) *valores[menu.fila] = std::min(2, *valores[menu.fila] + 1);
			if (pulsada(GLFW_KEY_LEFT) || pulsada(GLFW_KEY_A)) *valores[menu.fila] = std::max(0, *valores[menu.fila] - 1);
			if (pulsada(GLFW_KEY_1)) menu.dif = { 0, 0, 0 };
			if (pulsada(GLFW_KEY_2)) menu.dif = { 1, 1, 1 };
			if (pulsada(GLFW_KEY_3)) menu.dif = { 2, 2, 2 };
			if (pulsada(GLFW_KEY_ENTER)) empezar();
			if (pulsada(GLFW_KEY_ESCAPE)) modo = APP_MENU;
		}
		else if (modo == APP_JUEGO)
		{
			if (pulsada(GLFW_KEY_P)) pausa = !pausa;
			if (pulsada(GLFW_KEY_R)) empezar();
			if (pulsada(GLFW_KEY_B)) bloomOn = !bloomOn;
			if (pulsada(GLFW_KEY_F1)) { panel.abierto = !panel.abierto; cursor(!panel.abierto); }
			if (pulsada(GLFW_KEY_ESCAPE)) { modo = APP_MENU; panel.abierto = false; cursor(false); }
		}
		else if (modo == APP_RESULTADO)
		{
			if (pulsada(GLFW_KEY_ENTER)) empezar();
			if (pulsada(GLFW_KEY_D)) modo = APP_DIFICULTAD;
			if (pulsada(GLFW_KEY_M) || pulsada(GLFW_KEY_ESCAPE)) modo = APP_MENU;
		}

		if (modo == APP_JUEGO && actual)
		{
			Entradas entradas = leerEntradas(window);
			if (panel.abierto) { entradas.mouseX = entradas.mouseY = 0.0f; entradas.rociar = false; }
			float dt = pausa ? 0.0f : deltaTime;
			tiempoSim += dt;
			if (dt > 0.0f)
				actual->actualizar(entradas, dt);
			if (actual->estado() != JUGANDO)
			{
				tras += deltaTime;
				if (tras > 1.8f)
				{
					resultado = actual->resultado();
					modo = APP_RESULTADO;
					cursor(false);
				}
			}

			Ambiente amb = actual->ambiente();
			Camera* cam = actual->camara();
			glm::mat4 view = cam->GetViewMatrix();
			glm::mat4 proj = glm::perspective(glm::radians(FOV), aspecto, 0.05f, 150.0f);

			post.empezar(amb);
			prepararFrame(myShader, view, proj, cam->Position, tiempoSim, amb);
			actual->dibujar(myShader, recursos, tiempoSim);
			post.terminar(postShader, recursos, pantalla2D().ancho, pantalla2D().alto, tiempoSim, amb, bloomOn ? 0.9f : 0.0f);
			actual->dibujarHUD(myShader, recursos, tiempoSim);
			if (pausa)
			{
				empezarHUD(myShader);
				rectangulo(myShader, -1.0f, -0.12f, 2.0f, 0.24f, glm::vec3(0.0f), 0.6f);
				dibujarTexto(myShader, "PAUSA   (P para continuar)", 0.0f, 0.05f, 4.0f, glm::vec3(1.0f), 1.0f, true);
				terminarHUD();
			}
			panel.dibujar(deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f);
		}
		else
		{
			glClearColor(0.07f, 0.08f, 0.12f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			if (modo == APP_MENU)
				dibujarMenuPrincipal(myShader, menu, escenarios, tMenu);
			else if (modo == APP_DIFICULTAD)
				dibujarMenuDificultad(myShader, menu, *escenarios[menu.escenario], tMenu);
			else
				dibujarResultado(myShader, resultado, escenarios[menu.escenario]->titulo(), tMenu);
		}

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	panel.cerrar();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void responsive(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
	pantalla2D().ancho = width;
	pantalla2D().alto = height;
	if (height > 0)
		aspecto = (float)width / (float)height;
	if (width > 0 && height > 0 && (width != post.w || height != post.h))
		post.crear(width, height);
}

void mouse_cursor_position(GLFWwindow* window, double xpos, double ypos)
{
	EstadoMouse& m = mouse();
	if (m.primero) { m.lastX = xpos; m.lastY = ypos; m.primero = false; }
	m.dx += (float)(xpos - m.lastX);
	m.dy += (float)(m.lastY - ypos);
	m.lastX = xpos; m.lastY = ypos;
}