"""Genera las texturas procedurales (tileables) del proyecto.
Requiere: numpy, pillow
"""
import sys, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont

salida = sys.argv[1] if len(sys.argv) > 1 else "res/Texture"
os.makedirs(salida, exist_ok=True)
rng = np.random.default_rng(7)
FUENTE = "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"
N = 512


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
    o = (o - o.min()) / (o.max() - o.min())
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
    im.save(ruta, quality=93) if nombre.endswith(".jpg") else im.save(ruta)


# ---------- superficies ----------
# alfombra de oficina (gris azulado con trama fina)
a = mezcla((74, 82, 98), 0.07, grano=9)
yy, xx = np.mgrid[0:N, 0:N]
a += ((xx // 2 + yy // 2) % 2)[..., None] * 5
guardar("alfombra.jpg", a)

# baldosa de pasillo (gres claro con juntas)
b = mezcla((196, 192, 182), 0.04, grano=3)
for k in range(0, N, 128):
    b[k:k + 3, :, :] -= 70
    b[:, k:k + 3, :] -= 70
guardar("baldosa.jpg", b)

# pared pintada (crema) con zocalo marcado abajo
p = mezcla((224, 218, 202), 0.035, grano=3)
guardar("pared.jpg", p)

# pared de concreto (nucleos de escalera)
c = mezcla((142, 142, 138), 0.10, pot=(1.0, 1.6, 2.2), grano=7)
for k in range(0, N, 256):
    c[k:k + 2, :, :] -= 40
guardar("concreto.jpg", c)

# techo falso con paneles
t = mezcla((226, 226, 220), 0.03, grano=3)
for k in range(0, N, 256):
    t[k:k + 4, :, :] -= 60
    t[:, k:k + 4, :] -= 60
guardar("techo.jpg", t)

# madera
m = mezcla((150, 100, 58), 0.05, pot=(2.2, 2.6, 3.0), grano=4)
veta = np.sin(yy / 3.0 + ruido_tileable(N, 1.5) * 18) * 12
m += veta[..., None]
for y in range(0, N, 64):
    m[y:y + 2, :, :] -= 50
guardar("madera.jpg", m)

guardar("puerta.jpg", mezcla((104, 70, 42), 0.05, pot=(2.4, 2.8, 3.2), grano=4) + (np.sin(yy / 2.5) * 8)[..., None])
guardar("metal.jpg", mezcla((150, 152, 158), 0.03, grano=3))
guardar("escombro.jpg", mezcla((96, 82, 70), 0.25, pot=(1.0, 1.4, 1.8), grano=24))
guardar("tela.jpg", mezcla((70, 90, 120), 0.06, grano=10))
guardar("asfalto.jpg", mezcla((52, 54, 58), 0.10, pot=(1.0, 1.4, 2.0), grano=14))
guardar("pasto.jpg", mezcla((46, 78, 44), 0.14, pot=(1.2, 1.6, 2.2), grano=14))
guardar("fachada.jpg", mezcla((118, 112, 106), 0.07, grano=6))
guardar("blanco.png", np.full((8, 8, 3), 255))

# hollin / humo (alfa suave y tileable)
h = np.zeros((256, 256, 4), np.uint8)

N = 256  # (humo)
n = ruido_tileable(256, 1.6)
h[..., :3] = (18, 17, 16)
h[..., 3] = (np.clip(n * 1.5 - 0.15, 0, 1) * 255).astype(np.uint8)
Image.fromarray(h).save(os.path.join(salida, "humo.png"))

# ---------- carteles ----------
def fuente(tam):
    return ImageFont.truetype(FUENTE, tam)


def centrado(d, texto, y, tam, w, color=(255, 255, 255, 255)):
    f = fuente(tam)
    tw = d.textlength(texto, font=f)
    d.text(((w - tw) / 2, y), texto, font=f, fill=color)


def flecha(d, cx, cy, s, dir_, color):
    """dir_: 'izq','der','arr','abj'"""
    if dir_ == "der":
        pts = [(cx - s, cy - s * .3), (cx, cy - s * .3), (cx, cy - s * .8), (cx + s, cy), (cx, cy + s * .8), (cx, cy + s * .3), (cx - s, cy + s * .3)]
    elif dir_ == "izq":
        pts = [(cx + s, cy - s * .3), (cx, cy - s * .3), (cx, cy - s * .8), (cx - s, cy), (cx, cy + s * .8), (cx, cy + s * .3), (cx + s, cy + s * .3)]
    elif dir_ == "arr":
        pts = [(cx - s * .3, cy + s), (cx - s * .3, cy), (cx - s * .8, cy), (cx, cy - s), (cx + s * .8, cy), (cx + s * .3, cy), (cx + s * .3, cy + s)]
    else:
        pts = [(cx - s * .3, cy - s), (cx - s * .3, cy), (cx - s * .8, cy), (cx, cy + s), (cx + s * .8, cy), (cx + s * .3, cy), (cx + s * .3, cy - s)]
    d.polygon(pts, fill=color)


def cartel_salida(nombre, dir_):
    w, h = 512, 192
    im = Image.new("RGBA", (w, h), (18, 150, 78, 255))
    d = ImageDraw.Draw(im)
    d.rectangle([5, 5, w - 6, h - 6], outline=(255, 255, 255, 255), width=5)
    # hombrecito corriendo (simple)
    x0 = 40 if dir_ != "izq" else 300
    # texto
    centrado(d, "SALIDA", 18, 84, w)
    centrado(d, "EXIT", 124, 40, w)
    if dir_ in ("izq", "der"):
        flecha(d, 440 if dir_ == "der" else 72, 96, 42, dir_, (255, 255, 255, 255))
    elif dir_ in ("arr", "abj"):
        flecha(d, 440, 96, 42, dir_, (255, 255, 255, 255))
        flecha(d, 72, 96, 42, dir_, (255, 255, 255, 255))
    im.save(os.path.join(salida, nombre))


cartel_salida("salida.png", "ninguna")
cartel_salida("salida_izq.png", "izq")
cartel_salida("salida_der.png", "der")
cartel_salida("salida_abj.png", "abj")


def cartel(nombre, fondo, linea1, linea2=None, borde=(255, 255, 255, 255), w=512, h=192, t1=84, t2=40, col=(255, 255, 255, 255)):
    im = Image.new("RGBA", (w, h), fondo + (255,))
    d = ImageDraw.Draw(im)
    d.rectangle([5, 5, w - 6, h - 6], outline=borde, width=5)
    if linea2:
        centrado(d, linea1, 16, t1, w, col)
        centrado(d, linea2, h - t2 - 22, t2, w, col)
    else:
        centrado(d, linea1, (h - t1) // 2 - 10, t1, w, col)
    im.save(os.path.join(salida, nombre))


cartel("bloqueada.png", (170, 30, 30), "BLOQUEADA", "NO PASAR", t1=72)
cartel("nucleo.png", (18, 150, 78), "ESCALERA", "DE EMERGENCIA", t1=76, t2=40)
cartel("ascensor.png", (190, 40, 40), "NO USAR", "ASCENSOR", t1=76, t2=44)
cartel("extintor.png", (190, 30, 30), "EXTINTOR", None, t1=70, w=256, h=96)
for i in range(1, 5):
    cartel("piso%d.png" % i, (24, 60, 120), "PISO %d" % i, None, t1=84, w=384, h=192)
for nombre, txt in (("r_oficina", "OFICINAS"), ("r_reunion", "REUNIONES"), ("r_cocina", "COCINA"),
                    ("r_servidores", "SERVIDORES"), ("r_bano", "BANOS"), ("r_archivo", "ARCHIVO"),
                    ("r_lobby", "RECEPCION"), ("r_nucleo", "ESCALERA")):
    cartel(nombre + ".png", (60, 62, 70), txt, None, t1=64, w=384, h=112, borde=(200, 200, 205, 255))

# pictograma: "no usar fuego" / uso: panel de plano de evacuacion
cartel("aviso.png", (210, 150, 20), "RUTA DE", "EVACUACION", t1=70, t2=44, col=(20, 20, 20, 255), borde=(20, 20, 20, 255))

# cuadro decorativo
q = Image.new("RGB", (256, 192), (230, 226, 214))
d = ImageDraw.Draw(q)
for i in range(7):
    c = tuple(int(v) for v in rng.integers(60, 200, 3))
    x = int(rng.integers(10, 200)); y = int(rng.integers(10, 130))
    d.rectangle([x, y, x + int(rng.integers(20, 60)), y + int(rng.integers(20, 50))], fill=c)
d.rectangle([0, 0, 255, 191], outline=(60, 40, 30), width=8)
q.save(os.path.join(salida, "cuadro.jpg"))

# gotita / suave circular (para particulas, se usa en shader pero se deja disponible)
print("texturas listas en", salida)
