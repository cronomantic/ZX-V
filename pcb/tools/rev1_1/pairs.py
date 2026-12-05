"""pairs.py - Los pares diferenciales de la placa de ZX-V (revisión 1.1), rutados por
coordenadas, que Freerouting no sabe hacer: los cuatro del HDMI y el del USB.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/pairs.py pcb/ZX-V/ZX-V_v1.1/ZX-V_v1.1.kicad_pcb

- Cada tramo (de dos pads a otros dos) es una línea central con giros de 45°,
  y las dos líneas del par, paralelas a ella a la misma distancia (con
  inglete en cada esquina: la separación no cambia al girar). De cada pad a
  su línea, y de su línea al pad, un codo de 45°, igual en las dos.
- En cada giro, la línea de dentro se queda más corta; la que sale más corta
  lleva ondas en U, redondeadas (arcos de KiCad), que la igualan. Cada tramo, por separado; salvo el que
  va abierto (de la protección al conector, a 1,9 mm): su desfase lo compensa el tramo acoplado de su mismo
  par (`grupo`), y el par entero queda igual.
- HDMI: los de la revisión 1 (la ULA y sus resistencias están donde allí; el conector, más cerca del canto).
- USB: de GP14 y GP15 de la CPU, por dentro de su columna de pines, a sus 22 Ω, a la protección (USBLC6:
  cada línea pasa por encima de las dos patas de su lado, 1 y 6, 3 y 4; sus pines del medio, masa y VBUS,
  bajan por una vía entre las dos líneas) y al USB-A.
- Donde las dos líneas no van juntas (al salir de los pads y en las ondas),
  una zona de reglas «Abanico», en F.Cu y sin prohibir nada: las reglas del
  .kicad_dru miden la separación del par fuera de ellas.
- Debajo de los pares, en B.Cu, una zona sin pistas ni vías: el plano de
  masa, entero. La del USB tiene ventanas donde otras pistas tienen que cruzarla.
- Vías a masa junto a los pads de masa del conector HDMI, de R1 y R2 (las del CC del USB-C) y de C8;
  puentes de masa (el del microSD, entre sus dos pads; los del USB-C, a su carcasa).

Las pistas quedan bloqueadas (y el DSN de route.py las protege). Se puede
volver a pasar: quita antes lo suyo. Dice el largo de cada línea.
"""
import math
import os
import sys

import pcbnew

X0, Y0 = 100.0, 50.0
MM = pcbnew.FromMM
R2 = math.sqrt(2)

HDMI = (0.2, 0.15)          # ancho y separación del par (las de place.py, PARES)
ONDA_R = 0.25               # el radio de la vuelta de arriba de la onda
ONDA_F = 0.15               # el de las curvas con las que sale de la línea y vuelve a ella
ONDA_H = 0.6                # lo más que sale una onda
ONDA_HUECO = 0.2            # entre dos ondas seguidas
TOLERANCIA = 0.02           # la diferencia de largo que no se iguala
PLANO_SEP = 0.5             # lo que la zona de B.Cu sobresale del cobre del par

# Cada tramo: de dos pads (P, N) a otros dos, por la línea central (giros de 45°).
# P va a la izquierda en el sentido de la marcha (como lo están los pads).
# sal/lle: el codo de cada pad a su línea, 'recto' o 'diag' primero.
# onda: (tramo recto de la línea central, distancia desde su principio) donde va la onda.
USB = (0.2, 0.15)               # el par del USB
ESD = (0.2, 1.7)                # por el diodo de protección y hasta el conector: las líneas, a 1,9 mm
TRAMOS = [
    # HDMI, de la ULA a las resistencias (como en la revisión 1): de dos pines seguidos, que se juntan por igual
    dict(par='D2', medidas=HDMI, de=(('U2', '21'), ('U2', '22')), a=(('R27', '1'), ('R28', '1')),
         centro=[(26.4, 27.14), (27.0, 27.14), (27.6, 26.54), (27.6, 24.8), (26.105, 23.305), (26.105, 22.2)],
         sal='recto', lle='diag', onda=(2, 0.4)),
    dict(par='D1', medidas=HDMI, de=(('U2', '24'), ('U2', '25')), a=(('R29', '1'), ('R30', '1')),
         centro=[(26.4, 34.76), (28.0, 34.76), (28.6, 34.16), (28.6, 23.4), (29.2, 22.8), (29.5, 22.8),
                 (30.1, 22.2), (30.1, 22.0)],
         sal='recto', lle='diag', onda=(2, 2.5)),
    dict(par='D0', medidas=HDMI, de=(('U2', '16'), ('U2', '17')), a=(('R23', '1'), ('R24', '1')),
         centro=[(41.6, 34.76), (40.0, 34.76), (39.4, 34.16), (39.4, 23.6), (38.8, 23.0), (34.9, 23.0),
                 (34.3, 22.4), (34.3, 22.0)],
         sal='recto', lle='diag', onda=(2, 2.5)),
    dict(par='CK', medidas=HDMI, de=(('U2', '19'), ('U2', '20')), a=(('R25', '1'), ('R26', '1')),
         centro=[(41.6, 27.14), (41.0, 27.14), (40.4, 26.54), (40.4, 22.8), (39.8, 22.2), (38.9, 22.2),
                 (38.3, 21.6), (38.3, 21.5)],
         sal='recto', lle='diag', onda=(2, 1.2)),
    # HDMI, de las resistencias al conector: en diagonal, y se abren al llegar, con la masa en medio (los pads del
    # conector, en una fila a 0,5 mm; cada par, a 1 mm, con su masa entre los dos)
    dict(par='D2', medidas=HDMI, de=(('R27', '2'), ('R28', '2')), a=(('J7', '1'), ('J7', '3')),
         centro=[(26.105, 17.6), (26.105, 17.4), (30.0, 13.505), (30.0, 11.0)], sal='diag', lle='diag'),
    dict(par='D1', medidas=HDMI, de=(('R29', '2'), ('R30', '2')), a=(('J7', '4'), ('J7', '6')),
         centro=[(30.1, 17.6), (30.1, 15.0), (31.5, 13.6), (31.5, 11.0)], sal='diag', lle='diag'),
    dict(par='D0', medidas=HDMI, de=(('R23', '2'), ('R24', '2')), a=(('J7', '7'), ('J7', '9')),
         centro=[(34.3, 17.6), (34.3, 15.0), (33.0, 13.7), (33.0, 11.0)], sal='diag', lle='diag'),
    dict(par='CK', medidas=HDMI, de=(('R25', '2'), ('R26', '2')), a=(('J7', '10'), ('J7', '12')),
         centro=[(38.3, 17.6), (38.3, 17.4), (34.5, 13.6), (34.5, 11.0)], sal='diag', lle='diag'),
    # USB: de GP14 y GP15 de la CPU, por dentro de su columna de pines (fuera de la zona de la antena de la
    # Pico 2 W, que acaba en x = 73), a sus 22 Ω; de ahí, a su protección (D5) y, por encima de sus patas, al
    # USB-A. Del diodo al conector van abiertos (a 1,9 mm): su desfase lo compensa el tramo de antes (grupo J4)
    dict(par='USB', medidas=USB, de=(('U1', '19'), ('U1', '20')), a=(('R18', '1'), ('R19', '1')),
         centro=[(73.9, 27.14), (73.6, 27.14), (73.4, 27.34), (73.4, 79.0), (72.8, 79.6), (59.0, 79.6)],
         sal='recto', lle='diag', onda=(2, 20.0)),
    dict(par='USB', medidas=ESD, de=(('D5', '1'), ('D5', '3')), a=(('J4', '3'), ('J4', '2')),
         centro=[(50.0, 82.863), (50.0, 88.0)], sal='recto', lle='diag', grupo='J4', sin_igualar=True),
    dict(par='USB', medidas=USB, de=(('R18', '2'), ('R19', '2')), a=(('D5', '1'), ('D5', '3')), grupo='J4',
         centro=[(55.0, 79.6), (50.6, 79.6), (50.0, 80.2), (50.0, 80.4)],
         sal='diag', lle='diag', onda=(0, 0.6)),
]

# Vías cortas: (red, x del pad, y del pad, x de la vía, y de la vía). La masa y el VBUS de la protección (sus pines
# del medio, entre las dos líneas); los pads de masa del HDMI; R1 y R2 (el CC del USB-C) y C8 (el reloj)
VBUS = '/Pico CPU/USB_VBUS'
VIAS = [('GND', 50.0, 82.863, 50.0, 81.75), (VBUS, 50.0, 85.137, 50.0, 86.4),                       # D5
        ] + [('GND', x, 8.855, x, 6.6) for x in (30.0, 31.5, 33.0, 34.5, 37.5)] + [                      # J7
        ('GND', 16.5, 11.5, 16.5, 10.2), ('GND', 13.5, 11.5, 13.5, 10.2),                                 # R1, R2
        ('GND', 83.04, 14.5, 84.3, 14.5)]                                                                 # C8
# Puentes de masa, sin vía: los pads 6 y 9 del microSD, por la derecha de los contactos (las pistas de alrededor le
# dejaban sin plano); los pads de masa del USB-C (A12, B12), a su carcasa (de taladro: el VBUS los encierra)
PUENTES = [[(83.34, 68.72), (84.2, 68.72), (84.6, 69.12), (84.6, 71.48), (84.2, 71.88), (83.34, 71.88)],
           [(14.75, 5.13), (13.18, 5.13)], [(20.25, 5.13), (21.82, 5.13)]]
P5V, P3V3 = '+5V', '+3V3'
PISTAS = []
VIAS_POT = []
RUN = '/Pico CPU/RUN'
VBUS_IN = '/Alimentación/VBUS_IN'

# El SWD de la CPU: los pads del extremo (los de la Pico 2) y los agujeros de en medio (los de la Pico 2 W) son
# la misma red, y Freerouting no los une: los del extremo caen en la zona de la antena (sin pistas; la huella le
# abre una muesca sobre cada uno, para que la pista salga del centro del pad: si no, Freerouting no lo da por unido). Cada uno sube
# por encima de ella y baja por el pasillo entre la columna de pines de la CPU y la zona (x 58,5) hasta su agujero:
# SWDIO por F.Cu y SWCLK por B.Cu (si no, se cruzarían)
SWD_DIO, SWD_CLK = '/Pico CPU/SWD_C_DIO', '/Pico CPU/SWD_C_CLK'
VIAS += [(SWD_CLK, 68.54, 25.3, 68.54, 22.9)]
PISTAS += [(SWD_DIO, 0.2, [(63.46, 25.3), (63.46, 23.8), (63.06, 23.4), (59.1, 23.4), (58.5, 24.0), (58.5, 34.6),
                           (60.34, 36.44), (60.34, 44.3)]),
           (SWD_CLK, 0.2, [(68.54, 22.9), (59.1, 22.9), (58.5, 23.5), (58.5, 34.6), (65.42, 41.52), (65.42, 44.3)], 'B')]
# El HDMI: los pines 18 (+5 V) y 19 (HPD) solo salen hacia dentro, y F2 está a la derecha: el HPD baja enseguida
# por una vía a B.Cu (y va por detrás, por debajo del conector), y el +5 V sube recto y va en diagonal a F2
HPD, HDMI5V = '/Pico ULA/HDMI_HPD', 'Net-(J7-+5V)'
VIAS += [(HPD, 38.8, 10.8, 38.8, 10.8)]
PISTAS += [(HPD, 0.2, [(38.5, 8.855), (38.5, 10.5), (38.8, 10.8)]),
           (HDMI5V, 0.3, [(38.0, 8.855), (38.0, 11.7), (39.975, 13.675), (39.975, 14.35)])]
# El VBUS del USB-A hasta C22 (220 µF, delante a la izquierda: junto al conector no cabe), fijo: de 0,8 mm (la
# clase Potencia), Freerouting no lo saca de C22. Del + de C22 a una vía y, por B.Cu, por delante de la ULA, al pin 1
# de J4 (de taladro); lo demás del VBUS (F1, C5, C7, la vía de D5) lo une Freerouting junto al conector
VIAS_POT += [(VBUS, 19.9, 81.0)]
PISTAS += [(VBUS, 0.8, [(17.2, 81.0), (19.9, 81.0)]),
           (VBUS, 0.8, [(19.9, 81.0), (19.9, 84.2), (20.7, 85.0), (44.1, 85.0), (46.5, 87.4), (46.5, 89.46)], 'B')]
# El tronco del +5V, fijo: de Q1 a F1 (el puerto USB, hasta 2 A), recto por el borde izquierdo, por B.Cu, de 1,5 mm
# (unos 59 mm, ~19 mΩ). Con F1 junto al conector, Freerouting lo hacía de 0,5 mm y 89 mm (88 mΩ: 0,18 V a 2 A), y un
# tronco ancho hasta allí cerraba el paso por delante de la ULA. Las ramas a las Pico (D1, D2), al HDMI (D3) y al LED
# (R44), que llevan poco, las hace Freerouting. De F1, el VBUS baja por una vía a la línea de B.Cu de C22 a J4
VIAS_POT += [(P5V, 8.6, 20.2), (P5V, 5.0, 77.8), (VBUS, 6.5, 84.0)]
PISTAS += [(P5V, 0.8, [(7.938, 18.0), (7.938, 19.538), (8.6, 20.2)]),
           (P5V, 1.5, [(8.6, 20.2), (5.0, 23.8), (5.0, 77.8)], 'B'),
           (P5V, 1.0, [(5.0, 77.8), (5.0, 78.0), (6.5, 79.5), (6.5, 79.51)]),
           (VBUS, 0.8, [(6.5, 82.49), (6.5, 84.0)]),
           (VBUS, 0.8, [(6.5, 84.0), (7.5, 85.0), (20.7, 85.0)], 'B')]
# (sus redes, en la lista de las que se borran antes de volver a ponerlas)
BUS_FIJO = {'redes': [SWD_DIO, SWD_CLK, HPD, HDMI5V]}

# Ventanas en la zona sin pistas bajo el USB (B.Cu), para lo que tiene que cruzarlo: (x0, y0, x1, y1). El par baja
# por dentro de la columna derecha de la CPU y parte la placa: lo cruzan, por B.Cu, las líneas del enlace y la UART
# que salen de esa columna hacia la izquierda (una ventana a la altura de cada pin), y el +3V3, SD_CD, LED_SD, el
# RUN y LED_LINK hacia delante a la derecha
_W = 0.9
VENTANAS = ([(72.2, y - _W, 74.6, y + _W) for y in (33.49, 36.03, 38.57, 41.11, 44.0, 46.19, 48.73, 51.27, 53.81,
                                                     56.35, 58.89, 61.43, 66.0, 70.5, 75.0)]
            + [(x - _W, 78.6, x + _W, 80.6) for x in (62.0, 66.0, 70.0)]
            # la protección: su masa y su VBUS bajan por aquí
            + [(48.4, 81.2, 51.6, 87.0)])
ZONA = 'Pares: plano de masa entero'
# Sin vías (las pistas sí): el hueco de debajo de cada pieza de la columna del microSD, donde va su referencia
# (silkscreen.py; la columna no tiene sitio a los lados), el rótulo del I2C... (x0, y0, x1, y1)
SIN_VIAS = ([(78.7, y + 0.95, 81.3, y + 1.95) for y in (56.5, 59.9, 63.3, 66.7, 70.1, 76.9)] + [(82.4, 20.2, 84.8, 21.4)]
            # y el rótulo de cada Pico en su huella («Pico 2 (no W)», «Pico 2 or 2 W»), que dice cuál va en cada hueco
            + [(27.0, 49.1, 41.0, 50.9), (59.0, 49.1, 73.0, 50.9)])
ABANICO = 'Abanico'           # el nombre que usa el .kicad_dru


def pt(x, y):
    return pcbnew.VECTOR2I(MM(X0 + x), MM(Y0 + y))


def izquierda(a, b):
    """La normal a la izquierda de a→b, en el sentido de la marcha (y crece hacia abajo)."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dy)
    return dy / L, -dx / L


def paralela(c, d):
    """La línea a d de la central c (a su izquierda si d > 0), con inglete en cada vértice."""
    out = []
    for i, p in enumerate(c):
        if i == 0:
            n = izquierda(c[0], c[1])
            out.append((p[0] + d * n[0], p[1] + d * n[1]))
        elif i == len(c) - 1:
            n = izquierda(c[-2], c[-1])
            out.append((p[0] + d * n[0], p[1] + d * n[1]))
        else:
            n1, n2 = izquierda(c[i - 1], p), izquierda(p, c[i + 1])
            k = d / (1 + n1[0] * n2[0] + n1[1] * n2[1])
            out.append((p[0] + k * (n1[0] + n2[0]), p[1] + k * (n1[1] + n2[1])))
    return out


def codo(a, b, primero):
    """De a a b con un tramo recto (horizontal o vertical) y uno a 45°."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    m = min(abs(dx), abs(dy))
    diag = (math.copysign(m, dx), math.copysign(m, dy))
    mid = (a[0] + diag[0], a[1] + diag[1]) if primero == 'diag' else (b[0] - diag[0], b[1] - diag[1])
    pts = [a]
    for p in (mid, b):
        if math.dist(p, pts[-1]) > 1e-4:
            pts.append(p)
    return pts


# Los arcos de las ondas: su punto medio (redondeado). Una polilínea lleva cada arco como tres puntos seguidos
# (principio, medio, final) y se pone en la placa como un arco de KiCad (PCB_ARC), como lo hace su sintonizador
# de largo en estilo redondo; con tramos rectos cortos quedaban cuerdas en ángulos sueltos
ARCOS = set()


def _k(p):
    return (round(p[0], 6), round(p[1], 6))


def es_arco(pts, i):
    """¿Empieza en pts[i] un arco (pts[i], pts[i + 1] su medio, pts[i + 2])?"""
    return i + 2 < len(pts) and _k(pts[i + 1]) in ARCOS


def largo_arco(a, m, c):
    """El largo del arco de a a c por m (por su circunferencia)."""
    la, lb, lc = math.dist(a, m), math.dist(m, c), math.dist(a, c)
    area2 = abs((m[0] - a[0]) * (c[1] - a[1]) - (m[1] - a[1]) * (c[0] - a[0]))
    if area2 < 1e-12:
        return la + lb
    R = la * lb * lc / (2 * area2)
    return R * (2 * math.asin(min(1.0, la / (2 * R))) + 2 * math.asin(min(1.0, lb / (2 * R))))


def largo(pts):
    total, i = 0.0, 0
    while i < len(pts) - 1:
        if es_arco(pts, i):
            total += largo_arco(pts[i], pts[i + 1], pts[i + 2])
            i += 2
        else:
            total += math.dist(pts[i], pts[i + 1])
            i += 1
    return total


def ondas(a, b, en, extra, fuera):
    """Los puntos de las ondas que alargan en `extra` el tramo a→b, empezando a `en` de a,
    hacia el lado `fuera` (+1 izquierda, −1 derecha). Cada onda, una U redondeada: sale de la
    línea con un cuarto de círculo de radio f, sube recta, da la vuelta arriba en semicírculo
    de radio r y baja igual (cada arco, tres puntos: principio, medio y final, el medio en ARCOS):
    alarga 2h + (π − 4)(r + f)."""
    L = math.dist(a, b)
    u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
    nl = izquierda(a, b)
    n = (nl[0] * fuera, nl[1] * fuera)
    k = 4 - math.pi
    r, f = ONDA_R, ONDA_F
    cuantas = max(1, math.ceil(extra / (2 * ONDA_H - k * (r + f))))
    e1 = extra / cuantas
    h = (e1 + k * (r + f)) / 2
    if h < r + f:                                    # muy poco: una onda más pequeña, sin tramo recto
        r = f = e1 / (2 * math.pi - 4)
        h = r + f
    ancho = 2 * (r + f)
    if en + cuantas * ancho + (cuantas - 1) * ONDA_HUECO > L - 0.3:
        raise SystemExit(f'no caben las ondas ({extra:.2f} mm) en un tramo de {L:.2f} mm')

    def arco(cx, cy, rad, a0, a1):
        return [(cx + rad * math.cos(math.radians(a)), cy + rad * math.sin(math.radians(a)), a == (a0 + a1) / 2)
                for a in (a0, (a0 + a1) / 2, a1)]

    una = (arco(0, f, f, -90, 0)                     # el cuarto de círculo de la salida
           + arco(f + r, h - r, r, 180, 0)           # la vuelta de arriba (sube por la izquierda, baja por la derecha)
           + arco(2 * r + 2 * f, f, f, 180, 270))    # el de la llegada
    pts = []
    s = en
    for _ in range(cuantas):
        for al, fu, medio in una:
            q = (a[0] + u[0] * (s + al) + n[0] * fu, a[1] + u[1] * (s + al) + n[1] * fu)
            if not pts or math.dist(q, pts[-1]) > 1e-4:
                pts.append(q)
                if medio:
                    ARCOS.add(_k(q))
        s += ancho + ONDA_HUECO
    return pts


def pad_xy(fps, ref, num):
    """El centro del pad (el de taladro, si la huella tiene dos con ese número) y su red."""
    pads = [p for p in fps[ref].Pads() if p.GetNumber() == num]
    pads.sort(key=lambda p: p.GetAttribute() != pcbnew.PAD_ATTRIB_PTH)
    p = pads[0].GetPosition()
    return (round(pcbnew.ToMM(p.x) - X0, 4), round(pcbnew.ToMM(p.y) - Y0, 4)), pads[0].GetNet()


def lineas(t, fps, sesgo=0.0):
    """Las dos líneas del tramo (P, N), con la onda en la más corta, y los trozos en que no van
    juntas (las salidas de los pads, la onda): listas de puntos. `sesgo`: lo que P tiene que quedar más
    larga que N (para compensar el desfase de otro tramo del mismo par); `onda`, una o varias
    (tramo recto, distancia desde su principio), que se reparten lo que falta."""
    w, g = t['medidas']
    d = (w + g) / 2
    c = t['centro']
    ini = {'P': pad_xy(fps, *t['de'][0])[0], 'N': pad_xy(fps, *t['de'][1])[0]}
    fin = {'P': pad_xy(fps, *t['a'][0])[0], 'N': pad_xy(fps, *t['a'][1])[0]}
    medio = {'P': paralela(c, d), 'N': paralela(c, -d)}

    def entera(k, m):
        return codo(ini[k], m[0], t['sal'])[:-1] + m + codo(m[-1], fin[k], t['lle'])[1:]

    sueltos = [codo(ini['P'], medio['P'][0], t['sal']) + codo(ini['N'], medio['N'][0], t['sal']),
               codo(medio['P'][-1], fin['P'], t['lle']) + codo(medio['N'][-1], fin['N'], t['lle'])]
    L = {k: largo(entera(k, medio[k])) for k in 'PN'}
    dif = L['P'] - L['N'] - sesgo
    corta = 'N' if dif > 0 else 'P'
    extra = abs(dif)
    if extra > TOLERANCIA and not t.get('sin_igualar'):
        if 'onda' not in t:
            raise SystemExit(f"{t['par']}: {extra:.2f} mm de diferencia, y el tramo no tiene sitio para la onda")
        sitios = t['onda'] if isinstance(t['onda'], list) else [t['onda']]
        larga = 'N' if corta == 'P' else 'P'
        for i, en in sorted(sitios, reverse=True):            # de atrás adelante: los índices no cambian
            m = medio[corta]
            o = ondas(m[i], m[i + 1], en, extra / len(sitios), +1 if corta == 'P' else -1)
            medio[corta] = m[:i + 1] + o + m[i + 1:]
            # La otra línea, partida enfrente de la onda: ese trozo tampoco va acoplado
            q = medio[larga]
            u = ((q[i + 1][0] - q[i][0]) / math.dist(q[i], q[i + 1]), (q[i + 1][1] - q[i][1]) / math.dist(q[i], q[i + 1]))
            frente = [(q[i][0] + u[0] * s, q[i][1] + u[1] * s)
                      for s in ((p[0] - q[i][0]) * u[0] + (p[1] - q[i][1]) * u[1] for p in (o[0], o[-1]))]
            medio[larga] = q[:i + 1] + frente + q[i + 1:]
            sueltos.append(o + frente)
    return {k: entera(k, medio[k]) for k in 'PN'}, sueltos


def main(pcbfile):
    b = pcbnew.LoadBoard(pcbfile)
    fps = {f.GetReference(): f for f in b.GetFootprints()}
    gnd = b.FindNet('GND')
    # Fuera lo de antes: las pistas de estas redes, los puentes y vías de masa, las zonas
    nets = set()
    for t in TRAMOS:
        for ref, num in t['de'] + t['a']:
            nets.add(pad_xy(fps, ref, num)[1].GetNetname())
    # Las vías de antes: las de la lista y las de un tramo corto bloqueado (el de un pad a su vía) de una
    # pasada anterior, aunque la vía ya no esté en la lista (las de cosido de route.py no tienen tramo)
    sitios = [pt(vx, vy) for _, _, _, vx, vy, *_ in VIAS] + [pt(x, y) for _, x, y in VIAS_POT]
    for t in b.GetTracks():
        if (not isinstance(t, pcbnew.PCB_VIA) and t.IsLocked() and t.GetNetname() in ('GND', VBUS, P5V)
                and t.GetLength() < MM(2.0)) or (t.IsLocked() and t.GetNetname() == VBUS_IN):
            sitios += [t.GetStart(), t.GetEnd()]
    # (y todo lo de las redes con pistas fijas: las de antes y lo que hubiera rutado Freerouting)
    nets |= set(BUS_FIJO['redes'])
    for t in list(b.GetTracks()):
        if t.GetNetname() in nets or (t.GetNetname() in ('GND', VBUS, P5V, P3V3, VBUS_IN, RUN) and t.IsLocked()
                                      and not isinstance(t, pcbnew.PCB_VIA)):
            b.Delete(t)
    for v in list(b.GetTracks()):
        if isinstance(v, pcbnew.PCB_VIA) and v.IsLocked() and v.GetNetname() != 'GND':
            # las fijas que no son de masa son todas de aquí (se vuelven a poner): una que no está en las
            # listas es un resto (alguna pasada de Freerouting las deja fijas, colgando; el 27-11-2026, una de
            # UART_RX encima de un pad de J5)
            b.Delete(v)
        elif isinstance(v, pcbnew.PCB_VIA) and v.GetNetname() in ('GND', VBUS, P5V, P3V3, VBUS_IN, RUN):
            p = v.GetPosition()
            if any(abs(p.x - s.x) < MM(0.05) and abs(p.y - s.y) < MM(0.05) for s in sitios):
                b.Delete(v)
            elif v.IsLocked() and v.GetNetname() == 'GND':
                # las de cosido de la pasada anterior (route.py masa las vuelve a poner): si una pista de aquí
                # pasa por encima de una, KiCad, al guardar, la da por unida y la pasa a GND
                b.Delete(v)
    for z in list(b.Zones()):
        if z.GetIsRuleArea() and (z.GetZoneName().startswith(ZONA) or z.GetZoneName() == ABANICO):
            b.Delete(z)

    def pista(a, c, w, net):
        tr = pcbnew.PCB_TRACK(b)
        tr.SetStart(pt(*a))
        tr.SetEnd(pt(*c))
        tr.SetWidth(MM(w))
        tr.SetLayer(pcbnew.F_Cu)
        tr.SetNet(net)
        tr.SetLocked(True)
        b.Add(tr)
        return tr

    def arco_pista(a, m, c, w, net):
        tr = pcbnew.PCB_ARC(b)
        tr.SetStart(pt(*a))
        tr.SetMid(pt(*m))
        tr.SetEnd(pt(*c))
        tr.SetWidth(MM(w))
        tr.SetLayer(pcbnew.F_Cu)
        tr.SetNet(net)
        tr.SetLocked(True)
        b.Add(tr)
        return tr

    def abanico(pts, w):
        m = w / 2 + 0.05
        x0, x1 = min(p[0] for p in pts) - m, max(p[0] for p in pts) + m
        y0, y1 = min(p[1] for p in pts) - m, max(p[1] for p in pts) + m
        z = pcbnew.ZONE(b)
        z.SetIsRuleArea(True)
        z.SetLayer(pcbnew.F_Cu)
        z.SetZoneName(ABANICO)
        for f in (z.SetDoNotAllowTracks, z.SetDoNotAllowVias, z.SetDoNotAllowPads, z.SetDoNotAllowZoneFills,
                  z.SetDoNotAllowFootprints):
            f(False)
        o = z.Outline()
        o.NewOutline()
        for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
            o.Append(MM(X0 + x), MM(Y0 + y))
        z.SetLocked(True)
        b.Add(z)

    grupos = {'HDMI': [], 'USB': []}
    pads = {'HDMI': [], 'USB': []}                 # también bajo los pads: entre los dos de una resistencia
    informe = []
    desfase = {}                                  # grupo: P - N de su tramo sin igualar
    for t in TRAMOS:
        w = t['medidas'][0]
        ls, sueltos = lineas(t, fps, 0.0 if t.get('sin_igualar') else -desfase.get(t.get('grupo'), 0.0))
        if t.get('sin_igualar'):
            desfase[t['grupo']] = largo(ls['P']) - largo(ls['N'])
        for ref, num in t['de'] + t['a']:
            pads['USB' if t['par'] == 'USB' else 'HDMI'] += [p for p in fps[ref].Pads() if p.GetNumber() == num]
        if t['medidas'][1] > 1.0:                # abierto entero (por la protección, al conector)
            sueltos = sueltos + [ls['P'] + ls['N']]
        for pts in sueltos:
            abanico(pts, w)
        for k, de in zip('PN', t['de']):
            net = pad_xy(fps, *de)[1]
            # Un vértice en el centro de cada pad de la red por el que pase la línea (el de los
            # diodos del USB): Freerouting no da el pad por conectado si la pista solo lo cruza
            centros = [pad_xy(fps, f.GetReference(), p.GetNumber())[0] for f in fps.values() for p in f.Pads()
                       if p.GetNetCode() == net.GetNetCode()]
            pts = [ls[k][0]]
            for p, q in zip(ls[k], ls[k][1:]):
                L = math.dist(p, q)
                if L < 1e-6:
                    continue
                for c in sorted(centros, key=lambda c: math.dist(p, c)):
                    s = ((c[0] - p[0]) * (q[0] - p[0]) + (c[1] - p[1]) * (q[1] - p[1])) / (L * L)
                    if 0.01 < s < 0.99 and math.dist(c, (p[0] + s * (q[0] - p[0]), p[1] + s * (q[1] - p[1]))) < 0.005:
                        pts.append(c)
                pts.append(q)
            ls[k] = pts
            i, L = 0, ls[k]
            while i < len(L) - 1:
                if es_arco(L, i):
                    grupos['USB' if t['par'] == 'USB' else 'HDMI'].append(arco_pista(L[i], L[i + 1], L[i + 2], w, net))
                    i += 2
                    continue
                if math.dist(L[i], L[i + 1]) > 1e-4:
                    grupos['USB' if t['par'] == 'USB' else 'HDMI'].append(pista(L[i], L[i + 1], w, net))
                i += 1
        lp, ln = largo(ls['P']), largo(ls['N'])
        informe.append(f"{t['par']:3} {t['de'][0][0]:>3} → {t['a'][0][0]:<3}  P {lp:6.2f}  N {ln:6.2f}  "
                       f"diferencia {abs(lp - ln):.3f} mm")
    for red, px, py, vx, vy, *ancho in VIAS:
        n = b.FindNet(red)
        if (px, py) != (vx, vy):            # (una vía sola: sin tramo)
            pista((px, py), (vx, vy), ancho[0] if ancho else 0.25, n)
        v = pcbnew.PCB_VIA(b)
        v.SetPosition(pt(vx, vy))
        v.SetWidth(MM(0.6))
        v.SetDrill(MM(0.3))
        v.SetNet(n)
        v.SetLocked(True)
        b.Add(v)
    for red, x, y in VIAS_POT:                  # las de la alimentación: las de la clase Potencia (0,8 / 0,4)
        v = pcbnew.PCB_VIA(b)
        v.SetPosition(pt(x, y))
        v.SetWidth(MM(0.8))
        v.SetDrill(MM(0.4))
        v.SetNet(b.FindNet(red))
        v.SetLocked(True)
        b.Add(v)
    for pts in PUENTES:
        for a, c in zip(pts, pts[1:]):
            pista(a, c, 0.25, gnd)
    for red, w, pts, *cara in PISTAS:
        n = b.FindNet(red)
        for a, c in zip(pts, pts[1:]):
            tr = pista(a, c, w, n)
            if cara == ['B']:
                tr.SetLayer(pcbnew.B_Cu)

    # Debajo, en B.Cu, sin pistas ni vías (el plano sí)
    for nombre, tracks in grupos.items():
        ps = pcbnew.SHAPE_POLY_SET()
        for it in tracks + pads[nombre]:
            it.TransformShapeToPolygon(ps, pcbnew.F_Cu, MM(PLANO_SEP), MM(0.005), pcbnew.ERROR_OUTSIDE)
        ps.Simplify()
        if nombre == 'USB':
            for x0, y0, x1, y1 in VENTANAS:
                r = pcbnew.SHAPE_POLY_SET()
                r.NewOutline()
                for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
                    r.Append(MM(X0 + x), MM(Y0 + y))
                ps.BooleanSubtract(r)
        for i in range(ps.OutlineCount()):         # una zona por trozo: el DSN solo lleva el primero
            z = pcbnew.ZONE(b)
            z.SetIsRuleArea(True)
            z.SetLayer(pcbnew.B_Cu)
            z.SetZoneName(f'{ZONA} ({nombre})')
            z.SetDoNotAllowTracks(True)
            z.SetDoNotAllowVias(True)
            z.SetDoNotAllowPads(False)
            z.SetDoNotAllowZoneFills(False)
            z.SetDoNotAllowFootprints(False)
            o = z.Outline()
            o.AddOutline(ps.Outline(i))
            for j in range(ps.HoleCount(i)):
                o.AddHole(ps.Hole(i, j))
            z.SetLocked(True)
            b.Add(z)

    for x0, y0, x1, y1 in SIN_VIAS:
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            z = pcbnew.ZONE(b)
            z.SetIsRuleArea(True)
            z.SetLayer(layer)
            z.SetZoneName(f'{ZONA} (sin vías)')
            z.SetDoNotAllowTracks(False)
            z.SetDoNotAllowVias(True)
            z.SetDoNotAllowPads(False)
            z.SetDoNotAllowZoneFills(False)
            z.SetDoNotAllowFootprints(False)
            o = z.Outline()
            o.NewOutline()
            for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
                o.Append(MM(X0 + x), MM(Y0 + y))
            z.SetLocked(True)
            b.Add(z)

    pcbnew.SaveBoard(pcbfile, b)
    print('\n'.join(informe))


if __name__ == '__main__':
    main(sys.argv[1])
