# Simulador de Gestion de Riesgos

**Escenario 1: Incendio en oficinas.** Primera persona, edificio de **2, 3 o 4 pisos segun la dificultad** (no te dicen en cual estas), varias
escaleras y salidas, fuego que se propaga por objetos, humo que sube por las escaleras, corte de luz, puertas que se abren/cierran, carteles
de salida y plano de evacuacion.

**Escenario 2 y 3: Sismo y Tsunami** están fuera del alcance por el momento. 
## Controles
| Tecla | Accion |
|---|---|
| Mouse | mirar (clase `Camera`) |
| W A S D | mover |
| Shift | correr (gasta resistencia) |
| Ctrl / C | agacharse (el humo sube: abajo hay aire) |
| E | abrir/cerrar puerta, tomar extintor |
| F - M | linterna - plano de evacuacion|
| Clic izq. | rociar extintor |
| B | activar/desactivar bloom |
| P - R - Esc | pausa - reiniciar - menu |
| F1 | panel de calibracion (ImGui) |

## 4. Mapa de archivos
```
HazardRush.cpp              ventana, callbacks (mouse como en main_camara.txt), menu, bucle, post-proceso
src/Camera.hpp              Camera de clase (Yaw/Pitch, ProcessMouseMovement, GetViewMatrix)
src/Efectos.h               [avanzado] FBO HDR + bloom, billboards (llamas/chispas/humo), particulas
src/Ajustes.h               valores ajustables en vivo (multiplicadores) + #define PANEL_DEBUG (0 = version final sin panel)
src/PanelDebug.h            panel ImGui (F1): sliders de calibracion y estado en solo lectura
vendor/imgui/               Dear ImGui (de clase). Include dir: $(ProjectDir)vendor\imgui
src/Render.h  Geometria.h   cubo/esfera/cilindro/cono, pintar(...), luces al shader
src/HUD.h Texto.h Menu.h    HUD 2D, texto (stb_easy_font), menus
src/incendio/
  Edificio.h                DATOS del edificio (celdas, bordes/muros, puertas, props, zonas)  <- el "contrato"
  Generador.h               generacion PROCEDURAL + validacion de rutas (BFS)
  Jugador.h                 primera persona: colision, escaleras (alturaSuelo), puertas
  Fuego.h / Humo.h          fuego por objetos / humo por capas
  DibujoEdificio.h          mallas estaticas (muros, suelos, escaleras)
  DibujoProps.h             muebles, puertas, carteles, lamparas (cubos y cilindros)
  HUDIncendio.h             HUD y plano de evacuacion
  Incendio.h                el escenario: junta todo (actualizar / dibujar)
res/Shader/                 vertexShader / fragmentShader (Phong + 12 luces + linterna + llama) / post.vs/.fs (bloom)
```
**Contrato:** nadie toca `Edificio.h` sin avisar. Los companeros solo leen sus datos (`Prop`, `Puerta`, `Cartel`, `Lampara`).

## TABLERO DE TAREAS

### PRINCIPAL = lo necesario para presentar  (version inicial: 1 piso)
| ID | Tarea | Quien | Donde | Usa de clase | Versión inicial | Estado |
|---|---|---|---|---|---|---|
| P1 | **Camara primera persona**: mover la vista con el mouse | Gary Añanga | `Incendio.h` -> `actualizar()` (1 linea) y callback en `HazardRush.cpp` | `Camera`, `main_camara.txt` | sin mouse | ✅ |
| P2 | **Muebles con cubos**: escritorio (con monitor centrado y teclado), silla, estante, archivador | Alejandra Quiroz | `DibujoProps.h` -> `dibujarProp()` | `MULTIPLES_CUBOS` (translate/rotate/scale), texturas | todo es caja gris | ⬜ |
| P3 | **Puertas que giran** sobre la bisagra al abrirse | Jadhe Sotelo | `DibujoProps.h` -> `dibujarPuerta()` | matrices: rotate sobre un pivote | la hoja desaparece | 🔄 |
| P4 | **Texturas y carteles**: elegir/ajustar texturas de suelo, pared, techo; carteles de salida | Sin asignar | `herramientas/generar_texturas.py`, `res/Texture` | texturas, UV | ya hay texturas, pero es mejorable | ⬜ |
| P5 | **HUD y menus**: barras, mensajes, pantalla de resultado | Sin asignar | `HUDIncendio.h`, `Menu.h` | `rectangulo()`, texto | funciona, pero falta personalizarlo | ⬜ |
| P6 | **Fuego que se propaga + humo que se difunde** | Miguel Clavo | `Fuego.h`, `Humo.h` | - (logica) | arde solo el origen y el humo no se difunde | 🔄 |
| P7 | Integracion, balance (dificultad) y prueba de 5 partidas completas | Sin asignar | `Incendio.h` | (depende de que las partes anteriores estén terminadas) | - | ⬜ |

**Presentable =** P1-P7: un piso procedural distinto en cada partida, primera persona, muebles y puertas con tu modelado, fuego que se
propaga, humo, alarma, menu con dificultad y resultado. Los **niveles de dificultad** igual cambian fuego, bloqueos y visibilidad.

### OPCIONAL
| ID | Tarea | Quien | Donde | Dificultad | Estado |
|---|---|---|---|---|---|
| O1 | **Varios pisos y escaleras**: poner `MULTIPISO 1` y completar `alturaSuelo` / mallas de escalera | Gary Añanga | `Edificio.h`, `Jugador.h`, `DibujoEdificio.h` | 🦁 | 🔄 |
| O2 | **Bloom** (framebuffer HDR, extraer brillo, blur gaussiano ping-pong) | Sin asignar | `Efectos.h` -> `PostProceso::terminar` | 🦁 | ⬜ |
| O3 | **Llamas procedurales** (shader) + **chispas y humo** (particulas) | Sin asignar | `fragmentShader.glsl` modo 7, `Efectos.h` | 🦁 | ⬜ |
| O4 | **Linterna** (spot) + **corte de luz** + luces de emergencia | Sin asignar | shader (`linternaOn`), `Incendio.h` | 🐱 | ⬜ |
| O5 | **Mas muebles**: sofa, mesa de reuniones, planta, impresora, servidores con LEDs, cocina, baños... | Sin asignar | `DibujoProps.h` | 🐣 | ⬜ |
| O6 | **Plano de evacuacion** (tecla M) | Sin asignar | `HUDIncendio.h` -> `dibujarPlano` | 🐱 | ⬜ |
| O7 | **Extintor**: tomarlo (E) y rociar (clic) | Sin asignar | `Incendio.h` -> `usarExtintor` | 🐱 | ⬜ |
| O8 | **Puertas cortafuego** que se cierran solas, puertas atascadas/bloqueadas | Sin asignar | `Incendio.h` -> `actualizarPuertas`, `Generador.h` -> `bloquear` | 🐱 | ⬜ |
| O9 | Mas variacion del generador (tipos de sala, distribucion de muebles) | Sin asignar | `Generador.h` | 🐱 | ⬜ |
| O10 | **Panel ImGui de calibracion** (F1): sliders para ajustar la dificultad sin recompilar. Ver `PASO_A_PASO_ImGui.md` | Gary Añanga | `vendor/imgui`, `Ajustes.h`, `PanelDebug.h`, `main.cpp` | 🐱 | ✅ |
| O11 | **Siguiente escenario**: Sismo (reusa Jugador, HUD, menus; solo cambia la simulacion) | No hay valiente | clase `Escenario` | 💀 | ⬜ |

### Orden y dependencias
```
P0 -> { P1, P2, P3, P4, P5, P6 }  (se hacen EN PARALELO, no se pisan: cada uno edita su archivo)  -> P7 integracion
O1 (pisos) -> O8 (cortafuego en nucleos) ;  O3 depende de P6 ;  O4/O5/O6/O7 son independientes entre si
```
## Cómo funciona
- **Generador procedural coherente:** un pasillo central; a cada lado, salas con puertas (oficina, reuniones, cocina, servidores, baños, archivo, depósito); 2-3 **núcleos de escalera** a los extremos/centro;
  en planta baja un lobby con salida principal y dos salidas en los extremos. Despues se **valida con BFS** que toda celda tenga ruta de salida; si no, se regenera. Los bloqueos nunca eliminan todas las rutas.
- **Pisos segun dificultad:** `pisos = 2 + min(2, (fuego+bloqueo+visibilidad)/2)` -> fácil 2, normal 3, difícil 4. El jugador aparece en un piso al azar y lo deduce por los carteles "PISO n" y el plano.
- **Escaleras:** cada tramo sube 1.6 m; la altura del suelo es una función de (x, z) (`alturaSuelo`), asi que el jugador "camina" la rampa y solo ve escalones.
- **Fuego por objetos:** cada mueble tiene combustible y temperatura de ignición. Los que arden irradian calor ~ `intensidad * (1 - d/4)^2` a los que estan en linea de vista (sin muros ni puertas cerradas). El gas caliente
  de una sala llena de humo calienta todo (flashover). Las puertas de madera tambien arden.
- **Humo por capas:** cada celda guarda que fraccion de la altura esta llena de humo (capa bajo el techo). Se difunde (muros lo frenan, puertas cerradas casi lo detienen) y **sube por las escaleras**. Si el humo llega a tus ojos
  te hace daño y te quita la vista; **agacharte** te mete debajo de la capa mientras no este muy baja. Tras un tiempo, el humo entra por los ductos de ventilación: quedarse escondido no funcionará 😈.
- **Luces:** hasta 12 luces puntuales (solo las de tu zona y las zonas conectadas por puertas abiertas, para que no "traspasen" muros) + linterna con cono.
- **Efectos:** bloom (HDR + blur gaussiano), llamas procedurales, chispas y humo.

## Parámetros para ajustar la dificultad
Con el panel ImGui (**F1** en partida) casi todos se ajustan **en vivo** como multiplicadores; al encontrar un valor bueno, se pasa al código con el botón *Imprimir en consola*. El menu de dificultad (Facil/Normal/Dificil) se mantiene: define lo estructural (pisos, bloqueos, visibilidad) y el panel solo afina encima.
| Parámetro | Valor | Archivo |
|---|---|---|
| Velocidad del fuego (Lenta/Normal/Rapida) | x0.8 / x1.4 / x2.4 (panel: x0.2–3) | `Incendio.h` (`vel[3]`) |
| Tiempo de fuego previo a la alarma | 25 / 40 / 60 s | `Incendio.h` (`previo[3]`) |
| Humo producido (visibilidad 0/1/2) | x1.0 / x1.5 / x2.2 | `Incendio.h` (`fh[3]`), `Fuego.h` |
| Ductos de ventilacion empiezan a los | 80 / 60 / 45 s | `Incendio.h` (`tV[3]`) |
| Calor transmitido | `kCalor (0.22) * intens * (1 - d/4)^2` por s | `Fuego.h` (`kCalor`) |
| Consumo de combustible | `kConsumo (0.35) * intensidad` por s | `Fuego.h` (`kConsumo`) |
| Daño humo / fuego | `5.5 h^2 + 1.2 h` / `16 * calor` por s | `Incendio.h` -> `actualizarJugadorDano` |
| Velocidades | camina 2.6, corre 4.3, agachado 1.35 (m/s) | `Incendio.h` -> `moverJugador` |
| Corte de luz | entre 16 y 28 s | `Incendio.h` (`tCorte`) |
| Puntaje | `200 + 4*salud + 40*puertas cerradas (max 5) + 60*fuegos apagados + max(0, 400 - 2.2*t)`; A >= 1000, B >= 800, C >= 550 | `Incendio.h` -> `finalizar` |
