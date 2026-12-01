"""Genera las texturas procedurales (tileables) y carteles del proyecto.
Requiere: numpy, pillow
Uso: python herramientas/generar_texturas.py res/Texture
"""
import sys
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont

salida = sys.argv[1] if len(sys.argv) > 1 else "res/Texture"
os.makedirs(salida, exist_ok=True)
rng = np.random.default_rng(7)
N = 512


def obtener_ruta_fuente():
    candidatas = [
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/calibrib.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ]
    for ruta in candidatas:
        if os.path.exists(ruta):
            return ruta
    return None


FUENTE = obtener_ruta_fuente()
if FUENTE is None:
    print("AVISO: no se encontro ninguna fuente TTF; se usara la fuente por defecto de Pillow.")


def fuente(tam):
    if FUENTE:
        return ImageFont.truetype(FUENTE, tam)
    try:
        return ImageFont.load_default(size=tam)   # Pillow >= 10.1 respeta el tamano
    except TypeError:
        return ImageFont.load_default()


def ruido_tileable(n, pot=2.0):
    """Ruido que se repite sin costuras (filtro en frecuencia)."""
    b = rng.normal(size=(n, n))
    f = np.fft.fft2(b)
    fx = np.fft.fftfreq(n)[:, None]
    fy = np.fft.fftfreq(n)[None, :]
    r = np.sqrt(fx * fx + fy * fy)
    r[0, 0] = 1.0
    f = f / (r ** pot)
    f[0, 0] = 0
    o = np.real(np.fft.ifft2(f))
    o = (o - o.min()) / (o.max() - o.min() + 1e-8)
    return o.astype(np.float32)


def mezcla(color, escala=0.12, pot=(1.2, 1.8, 2.4), grano=5):
    n = sum(ruido_tileable(N, p) * w for p, w in zip(pot, (0.5, 0.3, 0.2)))
    n = (n - n.mean()) * escala * 255 * 2
    out = np.zeros((N, N, 3), np.float32)
    for i in range(3):
        out[..., i] = color[i] + n + rng.normal(0, grano, (N, N))
    return out


def guardar(nombre, arr):
    arr = np.clip(arr, 0, 255).astype(np.uint8)
    im = Image.fromarray(arr)
    ruta = os.path.join(salida, nombre)
    im.save(ruta, quality=94) if nombre.endswith(".jpg") else im.save(ruta)


# ---------- SUPERFICIES (sin cambios) ----------
yy, xx = np.mgrid[0:N, 0:N]

a = mezcla((84, 94, 114), escala=0.09, pot=(1.1, 1.7, 2.3), grano=10)
a += (np.sin(yy * np.pi / 2.0) * 6.0 + np.cos(xx * np.pi / 2.0) * 6.0)[..., None]
for k in range(0, N, 256):
    a[k:k + 2, :, :] -= 18
    a[:, k:k + 2, :] -= 18
guardar("alfombra.jpg", a)

b = mezcla((206, 202, 192), escala=0.055, pot=(1.2, 1.8, 2.5), grano=4)
paso_b = 128
for row in range(0, N, paso_b):
    for col in range(0, N, paso_b):
        delta = rng.uniform(-7.0, 7.0)
        b[row:row + paso_b, col:col + paso_b, :] += delta
        b[row:row + 3, col:col + paso_b, :] -= 68
        b[row:row + paso_b, col:col + 3, :] -= 68
        b[row + 3:row + 5, col + 3:col + paso_b - 1, :] += 14
        b[row + 3:row + paso_b - 1, col + 3:col + 5, :] += 14
guardar("baldosa.jpg", b)

p = mezcla((228, 222, 206), escala=0.055, pot=(1.0, 1.6, 2.4), grano=5)
p += ((ruido_tileable(N, 0.8) - 0.5) * 14.0)[..., None]
guardar("pared.jpg", p)

c = mezcla((144, 144, 140), escala=0.12, pot=(1.0, 1.6, 2.2), grano=8)
for k in range(0, N, 128):
    c[k:k + 2, :, :] -= 42
    c[k + 2:k + 4, :, :] += 12
for k in range(0, N, 256):
    c[:, k:k + 2, :] -= 35
guardar("concreto.jpg", c)

t = mezcla((230, 230, 225), escala=0.04, pot=(1.2, 1.8, 2.5), grano=4)
t[rng.random((N, N)) < 0.045] -= 32
for k in range(0, N, 256):
    t[k:k + 2, :, :] -= 75
    t[k + 2:k + 6, :, :] = 175
    t[k + 6:k + 8, :, :] -= 55
    t[:, k:k + 2, :] -= 75
    t[:, k + 2:k + 6, :] = 175
    t[:, k + 6:k + 8, :] -= 55
guardar("techo.jpg", t)

m = mezcla((150, 100, 58), 0.05, pot=(2.2, 2.6, 3.0), grano=4)
m += (np.sin(yy / 3.0 + ruido_tileable(N, 1.5) * 18) * 12)[..., None]
for y in range(0, N, 64):
    m[y:y + 2, :, :] -= 50
guardar("madera.jpg", m)

guardar("puerta.jpg", mezcla((108, 72, 44), 0.06, pot=(2.4, 2.8, 3.2), grano=4) + (np.sin(yy / 2.5) * 9)[..., None])
guardar("metal.jpg", mezcla((156, 160, 166), 0.04, grano=3))
guardar("escombro.jpg", mezcla((96, 82, 70), 0.25, pot=(1.0, 1.4, 1.8), grano=24))
guardar("tela.jpg", mezcla((70, 90, 120), 0.06, grano=10))
guardar("asfalto.jpg", mezcla((52, 54, 58), 0.10, pot=(1.0, 1.4, 2.0), grano=14))
guardar("pasto.jpg", mezcla((46, 78, 44), 0.14, pot=(1.2, 1.6, 2.2), grano=14))
guardar("fachada.jpg", mezcla((122, 116, 110), 0.08, grano=7))
guardar("blanco.png", np.full((8, 8, 3), 255))

h = np.zeros((256, 256, 4), np.uint8)
n_humo = ruido_tileable(256, 1.6)
h[..., :3] = (18, 17, 16)
h[..., 3] = (np.clip(n_humo * 1.5 - 0.15, 0, 1) * 255).astype(np.uint8)
Image.fromarray(h).save(os.path.join(salida, "humo.png"))

# ---------- CARTELES DE EVACUACION Y SENALETICA (version corregida) ----------
# Reglas de diseno:
#  * Todo texto se ajusta AUTOMATICAMENTE a su caja (fit_font) -> nunca se sale ni se encima.
#  * Cada cartel se divide en zonas con margenes y huecos fijos (icono | hueco | texto | hueco | flecha).
#  * Cada tipo de cartel tiene paleta y pictograma propios para distinguirlos de un vistazo.
#  * Se guardan como RGB (sin alfa): evita fallos al cargar PNG de 3 vs 4 canales.
VERDE_REAL = (0, 168, 84)      # salida real (clara, brillante)
VERDE_DIR = (8, 92, 52)        # cartel direccional (oscuro)
BLANCO = (255, 255, 255)
NEGRO = (20, 20, 20)
ROJO = (190, 28, 28)
AZUL = (24, 64, 132)
MARGEN = 26


def medir(d, texto, f):
    l, t, r, b = d.textbbox((0, 0), texto, font=f, anchor="ls")
    return l, t, r, b


def fit_font(d, texto, ancho, alto, tam_max, tam_min=10):
    for tam in range(tam_max, tam_min - 1, -1):
        f = fuente(tam)
        l, t, r, b = medir(d, texto, f)
        if (r - l) <= ancho and (b - t) <= alto:
            return f
    return fuente(tam_min)


def texto_en_caja(d, texto, caja, tam_max, color):
    """Centra el texto (ancho y alto reales del glifo) dentro de la caja."""
    x0, y0, x1, y1 = caja
    f = fit_font(d, texto, x1 - x0, y1 - y0, tam_max)
    l, t, r, b = medir(d, texto, f)
    x = (x0 + x1) / 2 - (l + r) / 2
    y = (y0 + y1) / 2 - (t + b) / 2
    d.text((x, y), texto, font=f, fill=color, anchor="ls")


def borde(d, w, h, color, grosor=5, margen=4):
    d.rounded_rectangle([margen, margen, w - margen - 1, h - margen - 1], radius=10, outline=color, width=grosor)


def flecha(d, caja, dir_, color):
    """Flecha dentro de una caja cuadrada (der, izq, arr, abj)."""
    x0, y0, x1, y1 = caja
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    s = min(x1 - x0, y1 - y0) / 2
    a, c = 0.32, 0.78
    if dir_ == "der":
        pts = [(-1, -a), (0.05, -a), (0.05, -c), (1, 0), (0.05, c), (0.05, a), (-1, a)]
    elif dir_ == "izq":
        pts = [(1, -a), (-0.05, -a), (-0.05, -c), (-1, 0), (-0.05, c), (-0.05, a), (1, a)]
    elif dir_ == "arr":
        pts = [(-a, 1), (-a, -0.05), (-c, -0.05), (0, -1), (c, -0.05), (a, -0.05), (a, 1)]
    else:  # abj
        pts = [(-a, -1), (-a, 0.05), (-c, 0.05), (0, 1), (c, 0.05), (a, 0.05), (a, -1)]
    d.polygon([(cx + px * s, cy + py * s) for px, py in pts], fill=color)


def persona_corriendo(d, caja, color, mirar_izq=False, puerta=True):
    """Pictograma ISO 7010: persona corriendo hacia una puerta. Coordenadas normalizadas."""
    x0, y0, x1, y1 = caja
    sx, sy = x1 - x0, y1 - y0
    s = min(sx, sy)
    ox = x0 + (sx - s) / 2
    oy = y0 + (sy - s) / 2

    def P(u, v):
        if mirar_izq:
            u = 1 - u
        return (ox + u * s, oy + v * s)

    g = max(3, int(s * 0.085))
    if puerta:  # marco de puerta a la derecha (abierto hacia la persona)
        d.line([P(0.64, 0.95), P(0.64, 0.05), P(0.98, 0.05), P(0.98, 0.95)], fill=color, width=g, joint="curve")
    # cabeza
    hx, hy = P(0.36, 0.17)
    r = s * 0.085
    d.ellipse([hx - r, hy - r, hx + r, hy + r], fill=color)
    gt = max(3, int(s * 0.11))
    d.line([P(0.34, 0.29), P(0.27, 0.56)], fill=color, width=gt, joint="curve")                       # torso
    d.line([P(0.33, 0.33), P(0.47, 0.42), P(0.53, 0.33)], fill=color, width=g, joint="curve")         # brazo delante
    d.line([P(0.32, 0.34), P(0.17, 0.46), P(0.11, 0.38)], fill=color, width=g, joint="curve")         # brazo atras
    d.line([P(0.27, 0.56), P(0.43, 0.69), P(0.41, 0.93)], fill=color, width=gt, joint="curve")        # pierna delante
    d.line([P(0.27, 0.56), P(0.14, 0.76), P(0.04, 0.88)], fill=color, width=gt, joint="curve")        # pierna atras


def pictograma_escalera(d, caja, color):
    x0, y0, x1, y1 = caja
    s = min(x1 - x0, y1 - y0)
    n = 4
    paso = s / n
    g = max(3, int(s * 0.1))
    pts = [(x0, y0 + s)]
    for i in range(n):
        pts += [(x0 + i * paso, y0 + s - (i + 1) * paso), (x0 + (i + 1) * paso, y0 + s - (i + 1) * paso)]
    pts.append((x0 + s, y0 + s))
    d.line(pts, fill=color, width=g, joint="curve")
    r = s * 0.09
    hx, hy = x0 + s * 0.30, y0 + s * 0.10
    d.ellipse([hx - r, hy - r, hx + r, hy + r], fill=color)
    d.line([(x0 + s * 0.30, y0 + s * 0.24), (x0 + s * 0.46, y0 + s * 0.52)], fill=color, width=g, joint="curve")


def pictograma_ascensor(d, caja, color, fondo):
    x0, y0, x1, y1 = caja
    s = min(x1 - x0, y1 - y0)
    d.rectangle([x0 + s * .12, y0 + s * .05, x0 + s * .88, y0 + s * .95], outline=color, width=max(3, int(s * .07)))
    cx = x0 + s * .5
    d.polygon([(cx, y0 + s * .18), (cx - s * .17, y0 + s * .40), (cx + s * .17, y0 + s * .40)], fill=color)
    d.polygon([(cx, y0 + s * .82), (cx - s * .17, y0 + s * .60), (cx + s * .17, y0 + s * .60)], fill=color)
    d.line([(x0, y0), (x0 + s, y0 + s)], fill=NEGRO, width=max(4, int(s * .12)))
    d.line([(x0 + s, y0), (x0, y0 + s)], fill=NEGRO, width=max(4, int(s * .12)))


def pictograma_extintor(d, caja, color):
    x0, y0, x1, y1 = caja
    sx, sy = x1 - x0, y1 - y0
    d.rounded_rectangle([x0 + sx * .25, y0 + sy * .34, x0 + sx * .75, y0 + sy * .98], radius=int(sx * .12), fill=color)
    d.rectangle([x0 + sx * .40, y0 + sy * .20, x0 + sx * .60, y0 + sy * .36], fill=color)
    d.line([(x0 + sx * .45, y0 + sy * .22), (x0 + sx * .80, y0 + sy * .12), (x0 + sx * .90, y0 + sy * .26)], fill=color, width=max(2, int(sx * .07)))


def franjas(d, caja, c1, c2, ancho=22):
    """Franjas diagonales de peligro dentro de una caja."""
    x0, y0, x1, y1 = caja
    capa = Image.new("RGB", (x1 - x0, y1 - y0), c1)
    dc = ImageDraw.Draw(capa)
    w, h = capa.size
    for k in range(-h, w + h, ancho * 2):
        dc.polygon([(k, h), (k + ancho, h), (k + ancho + h, 0), (k + h, 0)], fill=c2)
    return capa


def nuevo(w, h, fondo):
    im = Image.new("RGB", (w, h), fondo)
    return im, ImageDraw.Draw(im)


def guardar_cartel(im, nombre):
    im.save(os.path.join(salida, nombre))


# ---- SALIDA REAL (verde brillante, borde blanco grueso, pictograma grande) ----
def cartel_salida_real(nombre="salida.png"):
    w, h = 512, 192
    im, d = nuevo(w, h, VERDE_REAL)
    borde(d, w, h, BLANCO, 8, 4)
    borde(d, w, h, (190, 255, 210), 2, 16)
    persona_corriendo(d, (MARGEN + 8, 34, MARGEN + 8 + 124, 158), BLANCO)
    zona_x0 = MARGEN + 8 + 124 + 30
    texto_en_caja(d, "SALIDA", (zona_x0, 34, w - MARGEN - 10, 112), 78, BLANCO)
    texto_en_caja(d, "EXIT", (zona_x0, 120, w - MARGEN - 10, 160), 42, (200, 255, 220))
    guardar_cartel(im, nombre)


# ---- DIRECCIONAL (verde oscuro, flecha en recuadro claro, con huecos amplios) ----
def cartel_direccion(nombre, dir_):
    w, h = 512, 192
    im, d = nuevo(w, h, VERDE_DIR)
    borde(d, w, h, (200, 235, 214), 3, 6)
    lado = 112                      # recuadro de la flecha
    hueco = 28                      # separacion entre bloques
    icono = 84
    y_c = h // 2
    cuadro = lambda x: (x, y_c - lado // 2, x + lado, y_c + lado // 2)
    if dir_ in ("izq", "der"):
        if dir_ == "izq":
            xa = MARGEN                              # flecha a la izquierda
            xi = xa + lado + hueco                    # icono
            xt = xi + icono + hueco                   # texto
            caja_t = (xt, 30, w - MARGEN, 162)
            mirar = True
        else:
            xt = MARGEN
            caja_t_x1 = None
            xi = w - MARGEN - lado - hueco - icono    # icono antes de la flecha
            xa = w - MARGEN - lado
            caja_t = (xt, 30, xi - hueco, 162)
            mirar = False
        cx0, cy0, cx1, cy1 = cuadro(xa)
        d.rounded_rectangle([cx0, cy0, cx1, cy1], radius=14, fill=BLANCO)
        flecha(d, (cx0 + 18, cy0 + 18, cx1 - 18, cy1 - 18), dir_, VERDE_DIR)
        persona_corriendo(d, (xi, y_c - icono // 2, xi + icono, y_c + icono // 2), BLANCO, mirar_izq=mirar)
        tx0, ty0, tx1, ty1 = caja_t
        texto_en_caja(d, "SALIDA", (tx0, ty0, tx1, 108), 64, BLANCO)
        texto_en_caja(d, "EXIT", (tx0, 116, tx1, 156), 38, (200, 235, 214))
    else:  # arr / abj: flecha vertical a la derecha, icono a la izquierda, texto al centro
        xi = MARGEN
        xa = w - MARGEN - lado
        xt = xi + icono + hueco
        cx0, cy0, cx1, cy1 = cuadro(xa)
        d.rounded_rectangle([cx0, cy0, cx1, cy1], radius=14, fill=BLANCO)
        flecha(d, (cx0 + 18, cy0 + 18, cx1 - 18, cy1 - 18), dir_, VERDE_DIR)
        persona_corriendo(d, (xi, y_c - icono // 2, xi + icono, y_c + icono // 2), BLANCO)
        texto_en_caja(d, "SALIDA", (xt, 30, xa - hueco, 108), 64, BLANCO)
        texto_en_caja(d, "EXIT", (xt, 116, xa - hueco, 156), 38, (200, 235, 214))
    guardar_cartel(im, nombre)


cartel_salida_real("salida.png")
cartel_direccion("salida_izq.png", "izq")
cartel_direccion("salida_der.png", "der")
cartel_direccion("salida_abj.png", "abj")
cartel_direccion("salida_arr.png", "arr")


# ---- ESCALERA DE EMERGENCIA (fondo BLANCO, texto verde: ya no se confunde con SALIDA) ----
def cartel_escalera(nombre="nucleo.png"):
    w, h = 512, 192
    im, d = nuevo(w, h, (244, 246, 244))
    borde(d, w, h, VERDE_DIR, 8, 4)
    pictograma_escalera(d, (MARGEN + 8, 40, MARGEN + 8 + 112, 152), VERDE_DIR)
    x0 = MARGEN + 8 + 112 + 30
    texto_en_caja(d, "ESCALERA", (x0, 34, w - MARGEN - 10, 100), 70, VERDE_DIR)
    texto_en_caja(d, "DE EMERGENCIA", (x0, 108, w - MARGEN - 10, 158), 40, VERDE_DIR)
    guardar_cartel(im, nombre)


# ---- NO USAR ASCENSOR (rojo, pictograma tachado) ----
def cartel_ascensor(nombre="ascensor.png"):
    w, h = 512, 192
    im, d = nuevo(w, h, ROJO)
    borde(d, w, h, BLANCO, 6, 4)
    pictograma_ascensor(d, (MARGEN + 8, 38, MARGEN + 8 + 116, 154), BLANCO, ROJO)
    x0 = MARGEN + 8 + 116 + 30
    texto_en_caja(d, "NO USAR", (x0, 34, w - MARGEN - 10, 100), 72, BLANCO)
    texto_en_caja(d, "ASCENSOR", (x0, 108, w - MARGEN - 10, 158), 50, BLANCO)
    guardar_cartel(im, nombre)


# ---- BLOQUEADA (franjas diagonales rojo/blanco arriba y abajo) ----
def cartel_bloqueada(nombre="bloqueada.png"):
    w, h = 512, 192
    im, d = nuevo(w, h, (175, 28, 28))
    im.paste(franjas(d, (0, 0, w, 26), ROJO, BLANCO, 14), (0, 0))
    im.paste(franjas(d, (0, 0, w, 26), ROJO, BLANCO, 14), (0, h - 26))
    d = ImageDraw.Draw(im)
    texto_en_caja(d, "BLOQUEADA", (MARGEN, 40, w - MARGEN, 108), 76, BLANCO)
    texto_en_caja(d, "NO PASAR", (MARGEN, 112, w - MARGEN, 152), 42, BLANCO)
    guardar_cartel(im, nombre)


def cartel_extintor(nombre="extintor.png"):
    w, h = 256, 96
    im, d = nuevo(w, h, ROJO)
    borde(d, w, h, BLANCO, 4, 3)
    pictograma_extintor(d, (14, 14, 14 + 52, h - 12), BLANCO)
    texto_en_caja(d, "EXTINTOR", (14 + 52 + 14, 14, w - 16, h - 14), 40, BLANCO)
    guardar_cartel(im, nombre)


def cartel_piso(n):
    w, h = 384, 192
    im, d = nuevo(w, h, AZUL)
    borde(d, w, h, BLANCO, 5, 4)
    texto_en_caja(d, "PISO", (MARGEN, 24, w - MARGEN, 64), 36, (190, 210, 240))
    texto_en_caja(d, str(n), (MARGEN, 68, w - MARGEN, h - 24), 110, BLANCO)
    guardar_cartel(im, "piso%d.png" % n)


def cartel_rotulo(nombre, txt):
    w, h = 384, 112
    im, d = nuevo(w, h, (56, 58, 66))
    borde(d, w, h, (200, 200, 205), 4, 4)
    texto_en_caja(d, txt, (MARGEN, 18, w - MARGEN, h - 18), 60, BLANCO)
    guardar_cartel(im, nombre + ".png")


def cartel_aviso(nombre="aviso.png"):
    w, h = 512, 192
    im, d = nuevo(w, h, (230, 170, 20))
    im.paste(franjas(d, (0, 0, w, 22), (230, 170, 20), NEGRO, 12), (0, 0))
    im.paste(franjas(d, (0, 0, w, 22), (230, 170, 20), NEGRO, 12), (0, h - 22))
    d = ImageDraw.Draw(im)
    texto_en_caja(d, "RUTA DE", (MARGEN, 36, w - MARGEN, 98), 68, NEGRO)
    texto_en_caja(d, "EVACUACI\u00d3N", (MARGEN, 104, w - MARGEN, 158), 54, NEGRO)
    guardar_cartel(im, nombre)


cartel_escalera()
cartel_ascensor()
cartel_bloqueada()
cartel_extintor()
for i in range(1, 5):
    cartel_piso(i)
for nombre, txt in (("r_oficina", "OFICINAS"), ("r_reunion", "REUNIONES"), ("r_cocina", "COCINA"),
                    ("r_servidores", "SERVIDORES"), ("r_bano", "BA\u00d1OS"), ("r_archivo", "ARCHIVO"),
                    ("r_lobby", "RECEPCI\u00d3N"), ("r_nucleo", "ESCALERA")):
    cartel_rotulo(nombre, txt)
cartel_aviso()

# Cuadro decorativo
q = Image.new("RGB", (256, 192), (230, 226, 214))
d = ImageDraw.Draw(q)
for i in range(7):
    c = tuple(int(v) for v in rng.integers(60, 200, 3))
    x = int(rng.integers(10, 200))
    y = int(rng.integers(10, 130))
    d.rectangle([x, y, x + int(rng.integers(20, 60)), y + int(rng.integers(20, 50))], fill=c)
d.rectangle([0, 0, 255, 191], outline=(60, 40, 30), width=8)
q.save(os.path.join(salida, "cuadro.jpg"))

print("Texturas y carteles generados correctamente en:", salida)