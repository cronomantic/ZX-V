"""pairs.py - Los pares diferenciales de la placa de ZX-V (rev 2), rutados por
coordenadas, que Freerouting no sabe hacer: los cuatro del HDMI y los cinco del
USB (la subida de la CPU al hub y las cuatro bajadas a los USB-A).

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev2/pairs.py pcb/ZX-V/ZX-V_v2/ZX-V_v2.kicad_pcb

- Cada tramo (de dos pads a otros dos) es una línea central con giros de 45°,
  y las dos líneas del par, paralelas a ella a la misma distancia (con
  inglete en cada esquina: la separación no cambia al girar). De cada pad a
  su línea, y de su línea al pad, un codo de 45°, igual en las dos.
- En cada giro, la línea de dentro se queda más corta; la que sale más corta
  lleva ondas en U, redondeadas (por fuera, lejos de la otra), que la igualan. Cada tramo, por separado; salvo los que van abiertos (del diodo de
  protección al conector, a 1,9 mm): su desfase lo compensa el tramo acoplado
  de su mismo par (`grupo`), y el par entero queda igual.
- HDMI: los de la rev 1, movidos enteros con la ULA (DX).
- USB de subida: de GP14 y GP15 de la CPU, hacia fuera, a sus 22 Ω; de ahí,
  sin tocar la esquina del microSD, entre dos pines de su columna (17 y 16), por debajo de la CPU, y entre otros
  dos (33 y 34) al hueco entre las Pico, hasta los pines 15/16 del hub. Por eso
  el par es de 0,2 mm: cabe en el hueco de 0,94 mm entre dos pines.
- USB de bajada: de la fila de delante del hub, cada par a su USBLC6 sin
  cruces (de izquierda a derecha, J10, J4, J9 y J11); cada línea pasa por
  encima de las dos patas de su lado del USBLC6 (1 y 6, 3 y 4), y sus pines del
  medio (masa y VBUS) bajan por una vía entre las dos líneas.
- La alimentación del hub (VDD5 y VD33F), a mano hasta sus condensadores:
  Freerouting no mete bien las pistas de 0,8 mm en pines de 0,635.
- Donde las dos líneas no van juntas (al salir de los pads y en las ondas),
  una zona de reglas «Abanico», en F.Cu y sin prohibir nada: las reglas del
  .kicad_dru miden la separación del par fuera de ellas.
- Debajo de los pares, en B.Cu, una zona sin pistas ni vías: el plano de
  masa, entero. La del USB tiene ventanas donde otras pistas tienen que
  cruzarla (las que salen de los pines de la CPU por B.Cu, y a lo largo de las
  bajadas) y en los diodos de protección.
- Vías a masa junto a los pads de masa del conector HDMI y de R1 y R2 (las
  del CC del USB-C, que el VBUS deja sin plano); puentes de masa (el del
  microSD, entre sus dos pads; los del USB-C, a su carcasa).

Las pistas quedan bloqueadas (y el DSN de route.py las protege). Se puede
volver a pasar: quita antes lo suyo. Dice el largo de cada línea.
"""
import json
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

# Los del HDMI, en las coordenadas de la rev 1 (se mueven enteros con la ULA: DX).
# Cada tramo: de dos pads (P, N) a otros dos, por la línea central (giros de 45°).
# P va a la izquierda en el sentido de la marcha (como lo están los pads).
# sal/lle: el codo de cada pad a su línea, 'recto' o 'diag' primero.
# onda: (tramo recto de la línea central, distancia desde su principio) donde va la onda.
HDMI_REV1 = [
    # HDMI, de la ULA a las resistencias: de dos pines seguidos, que se juntan por igual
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
    # HDMI, de las resistencias al conector: en diagonal, y se abren al llegar (masa en medio)
    dict(par='D2', medidas=HDMI, de=(('R27', '2'), ('R28', '2')), a=(('J7', '1'), ('J7', '3')),
         centro=[(26.105, 17.6), (26.105, 17.4), (30.0, 13.505), (30.0, 10.9)], sal='diag', lle='diag'),
    dict(par='D1', medidas=HDMI, de=(('R29', '2'), ('R30', '2')), a=(('J7', '4'), ('J7', '6')),
         centro=[(30.1, 17.6), (30.1, 15.0), (31.5, 13.6), (31.5, 10.9)], sal='diag', lle='diag'),
    dict(par='D0', medidas=HDMI, de=(('R23', '2'), ('R24', '2')), a=(('J7', '7'), ('J7', '9')),
         centro=[(34.3, 17.6), (34.3, 15.0), (33.0, 13.7), (33.0, 10.9)], sal='diag', lle='diag'),
    dict(par='CK', medidas=HDMI, de=(('R25', '2'), ('R26', '2')), a=(('J7', '10'), ('J7', '12')),
         centro=[(38.3, 17.6), (38.3, 17.4), (34.5, 13.6), (34.5, 10.9)], sal='diag', lle='diag'),
]
DX = 12.4                       # lo que se ha movido el bloque del HDMI (place.py)
USB = (0.2, 0.15)               # el par del USB: cabe entre dos pines de la Pico (0,94 mm de hueco)
ESD = (0.2, 1.7)                # por el diodo de protección y hasta el conector: las líneas, a 1,9 mm

TRAMOS = [dict(t, centro=[(x + DX, y) for x, y in t['centro']]) for t in HDMI_REV1] + [
    # USB de subida: de GP14/GP15 de la CPU, hacia fuera, a sus 22 Ω; de ahí, entre dos pines de su columna
    # (17 y 16) por debajo de la CPU, y entre otros dos (33 y 34) al hueco entre las Pico, hasta el hub
    dict(par='USB', medidas=USB, de=(('U1', '20'), ('U1', '19')), a=(('R19', '1'), ('R18', '1')),
         centro=[(100.2, 27.64), (102.6, 27.64), (103.3, 28.34), (103.3, 28.6)],
         sal='diag', lle='diag', onda=(0, 0.2)),
    dict(par='USB', medidas=USB, de=(('R19', '2'), ('R18', '2')), a=(('U4', '15'), ('U4', '16')),
         centro=[(103.3, 32.9), (103.3, 33.0), (102.9, 33.4), (101.9, 33.4), (101.5, 33.8), (101.5, 34.56), (100.8, 35.26),
                 (96.96, 35.26), (95.6, 36.62), (95.6, 57.44),
                 (94.9, 58.14), (76.7, 58.14), (76.0, 58.84), (76.0, 64.6), (75.3, 65.3), (73.54, 65.3),
                 (72.84, 66.0), (72.84, 66.3)],
         sal='diag', lle='diag', onda=(8, 12.0)),
    # USB de bajada: de la fila de delante del hub, cada par a su diodo de protección, sin cruces
    # (de izquierda a derecha, J10, J4, J9 y J11); del diodo, por encima de sus pines, al conector
    dict(par='USB', medidas=ESD, de=(('D7', '1'), ('D7', '3')), a=(('J10', '3'), ('J10', '2')),
         centro=[(19.64, 77.0), (13.7, 77.0)], sal='recto', lle='diag', grupo='J10', sin_igualar=True),
    dict(par='USB', medidas=USB, de=(('U4', '5'), ('U4', '4')), a=(('D7', '1'), ('D7', '3')), grupo='J10',
         centro=[(67.125, 74.0), (67.125, 74.6), (66.425, 75.3), (62.2, 75.3), (59.5, 78.0), (23.2, 78.0),
                 (22.2, 77.0), (21.6, 77.0)],
         sal='diag', lle='diag', onda=(4, 10.0)),
    # (J4: tras la protección, las dos líneas se juntan para girar acopladas, y se abren al llegar)
    dict(par='USB', medidas=USB, de=(('D5', '1'), ('D5', '3')), a=(('J4', '3'), ('J4', '2')),
         centro=[(52.1, 80.1), (51.2, 80.1), (50.5, 80.8), (50.5, 84.5)],
         sal='recto', lle='diag', grupo='J4', sin_igualar=True),
    dict(par='USB', medidas=USB, de=(('U4', '7'), ('U4', '6')), a=(('D5', '1'), ('D5', '3')), grupo='J4',
         centro=[(68.395, 74.0), (68.395, 75.8), (67.695, 76.5), (63.4, 76.5), (59.8, 80.1), (58.4, 80.1)],
         sal='diag', lle='diag', onda=[(2, 0.3), (3, 0.3)]),
    dict(par='USB', medidas=ESD, de=(('D6', '1'), ('D6', '3')), a=(('J9', '3'), ('J9', '2')),
         centro=[(69.5, 79.46), (69.5, 85.9)], sal='recto', lle='diag', grupo='J9', sin_igualar=True),
    dict(par='USB', medidas=USB, de=(('U4', '9'), ('U4', '8')), a=(('D6', '1'), ('D6', '3')), grupo='J9',
         centro=[(69.665, 74.0), (69.665, 75.4), (69.5, 75.565), (69.5, 76.9)],
         sal='diag', lle='diag', onda=(0, 0.2)),
    # (J11: la protección, en el hueco entre el hub y la CPU; de ella al conector, el par recto y acoplado
    # por delante de la CPU, y se abre solo al llegar a los pads)
    dict(par='USB', medidas=USB, de=(('D8', '1'), ('D8', '3')), a=(('J11', '3'), ('J11', '2')),
         centro=[(78.6, 77.0), (105.9, 77.0)], sal='recto', lle='diag', grupo='J11', sin_igualar=True),
    dict(par='USB', medidas=USB, de=(('U4', '11'), ('U4', '10')), a=(('D8', '1'), ('D8', '3')), grupo='J11',
         centro=[(70.935, 74.0), (70.935, 76.3), (71.635, 77.0), (71.9, 77.0)],
         sal='diag', lle='diag', onda=(0, 0.2)),
]

# Vías cortas: (red, x del pad, y del pad, x de la vía, y de la vía). La masa y el VBUS de cada diodo de
# protección (sus pines del medio, entre las dos líneas); los pads de masa del HDMI; R1 y R2 (el CC del USB-C)
VBUS = '/Hub USB/USB_VBUS'
VIAS = [('GND', 56.64, 80.1, 57.55, 80.1), (VBUS, 54.36, 80.1, 53.45, 80.1),          # D5 (J4)
        ('GND', 69.5, 79.46, 69.5, 78.45), (VBUS, 69.5, 81.74, 69.5, 82.75),          # D6 (J9)
        ('GND', 19.64, 77.0, 20.6, 77.0), (VBUS, 17.36, 77.0, 16.4, 77.0),            # D7 (J10)
        ('GND', 74.26, 77.0, 73.3, 77.0), (VBUS, 76.54, 77.0, 77.5, 77.0),         # D8 (J11)
        ] + [('GND', x + DX, 8.1, x + DX, 6.8) for x in (30.0, 31.5, 33.0, 34.5, 37.5)] + [
        ('GND', 103.6, 11.5, 102.3, 11.5), ('GND', 100.6, 11.5, 99.3, 11.5)]   # (al lado: delante, el VBUS de J1)
# Puentes de masa, sin vía: los pads 6 y 9 del microSD, por la derecha de los contactos; los pads de masa
# del USB-C, a su carcasa (de taladro)
PUENTES = [[(103.34, 44.62), (104.2, 44.62), (104.6, 45.02), (104.6, 47.38), (104.2, 47.78), (103.34, 47.78)],
           [(105.85, 8.245), (106.7, 7.4)], [(99.35, 8.245), (98.5, 7.4)]]

# La alimentación del hub, a mano (Freerouting no mete bien las de 0,8 mm en pines de 0,635): VDD5 (pin 20) y
# VD33F (pin 21), cada uno a su condensador de 100 nF justo detrás, y de él al de 10 µF; el +5V baja por una vía
P5V, H3V3 = '+5V', '/Hub USB/HUB_3V3'
PISTAS = [(P5V, 0.3, [(70.7, 64.04), (70.7, 64.6), (69.98, 65.32), (69.98, 67.4)]),
          (P5V, 0.5, [(72.8, 64.04), (70.7, 64.04)]),
          (H3V3, 0.3, [(68.6, 64.04), (68.6, 64.6), (69.35, 65.35), (69.35, 67.4)]),
          (H3V3, 0.5, [(66.5, 64.04), (68.6, 64.04)])]
# La tapa del cristal del hub (sus pads 2 y 4, de masa), cada uno a una vía: entre las pistas de XIN y XOUT
# el plano no llega
VIAS += [('GND', 63.2, 72.5, 63.2, 72.5), ('GND', 59.4, 69.3, 59.4, 69.3)]
PISTAS += [('GND', 0.25, [(62.5, 71.65), (63.2, 72.35), (63.2, 72.5)]), ('GND', 0.25, [(60.3, 69.95), (59.65, 69.3), (59.4, 69.3)])]
# R50 (DRV a masa): su masa, hacia delante, por una pista directa a la de C18 (por una vía caía en una isla
# del plano, entre las pistas del hub); y la masa del reloj (U3, pin 4), por una vía hacia el lado libre:
# entre sus pistas el plano no llega
PISTAS += [('GND', 0.3, [(69.9, 56.5), (69.9, 61.16), (70.7, 61.96)])]
VIAS += [('GND', 9.0, 60.9, 7.6, 60.9)]
# C21 (el condensador del VBUS de J11): su masa, por una vía (entre las pistas del VBUS el plano no llega)
VIAS += [('GND', 103.0, 81.5, 101.9, 81.5)]
# La masa de los condensadores del hub (C19, C20, C18 con R50, C17): con el +5V a 0,8 mm el plano a veces no les
# llega (Freerouting cierra el +5V y el 3,3 V del hub alrededor). Unidas entre sí por una pista, y con tres vías
# detrás (la de C19, en el hueco del plano entre OVCJ y BUSJ; la de C18, lejos de VBUSM; detrás de C17 no: por ahí
# entra el +5V)
PISTAS += [('GND', 0.5, [(66.5, 61.96), (72.8, 61.96)])]
VIAS += [('GND', 67.0, 60.9, 67.0, 60.9), ('GND', 68.6, 61.96, 68.6, 60.9), ('GND', 70.4, 60.9, 70.4, 60.9)]
PISTAS += [('GND', 0.25, [(66.5, 61.96), (66.5, 61.4), (67.0, 60.9)]), ('GND', 0.25, [(70.7, 61.96), (70.7, 61.2), (70.4, 60.9)])]   # a 45°
# C10 y R35 (las masas del filtro del audio izquierdo): el tronco del +5V pasa por debajo entre las dos y a la
# derecha está la zona sin cobre de la antena; a veces se quedaban sin plano. Unidas por arriba, y una vía a la
# izquierda de C10 y otra encima de R35 (entre el tronco y la antena)
PISTAS += [('GND', 0.4, [(65.4, 17.3), (67.4, 17.3)])]
VIAS += [('GND', 65.4, 17.3, 64.1, 17.3), ('GND', 67.4, 17.3, 67.4, 16.2)]
# C2 (el condensador del +5V junto a Q1): su masa, por una vía detrás de él (a su izquierda, la zona sin cobre
# de la antena; entre ella y el +5V, a veces el plano no llega: 27-11-2026)
VIAS += [('GND', 111.5, 20.763, 111.5, 19.3)]
# R43 (el HPD a masa), que con C26 debajo se queda sin plano: su masa, por una vía a su izquierda
VIAS += [('GND', 31.9, 49.3, 30.6, 49.3)]
# La entrada de la alimentación (VBUS_IN), a mano: sus pistas de potencia no salen de los pads finos del USB-C.
# Sus dos VBUS (A4/B9 y A9/B4), unidos por B.Cu (una vía bajo cada uno); de ahí, a C1, a la fuente de Q1 y a
# R40 y C16 (el arranque suave de Q1)
VBUS_IN = '/Alimentación/VBUS_IN'
VIAS += [(VBUS_IN, 100.2, 8.2, 100.2, 9.6, 0.5), (VBUS_IN, 105.1, 8.2, 105.1, 9.6, 0.5)]   # (por detrás, los pivotes del conector)
PISTAS += [(VBUS_IN, 0.5, [(100.2, 9.6), (105.1, 9.6)], 'B'),
           (VBUS_IN, 0.5, [(105.1, 9.6), (108.6, 9.6), (108.6, 13.5), (106.6, 13.5)]),
           (VBUS_IN, 0.5, [(108.6, 12.5), (111.8, 12.5), (111.8, 13.3), (111.5, 13.6), (111.5, 15.8), (113.9, 15.8)])]
# VBUSM (pin 18 del hub) a su resistencia, R46: entre los condensadores no cabe, y Freerouting no la saca;
# baja por una vía junto al pin, va por B.Cu y sube por otra junto a R46
VBUSM = '/Hub USB/HUB_VBUSM'
VIAS += [(VBUSM, 71.25, 67.4, 71.25, 65.9), (VBUSM, 72.3, 54.5, 72.3, 53.1)]
PISTAS += [(VBUSM, 0.2, [(71.25, 65.9), (71.25, 54.15), (72.3, 53.1)], 'B')]
# El rincón del hub, fijo (26-11-2026): el 3,3 V del hub y sus cuatro líneas de configuración, tal como quedaron
# en una pasada limpia de route.py. Con ellas sueltas, Freerouting cerraba a veces el 3,3 V y el +5V alrededor de
# los condensadores del hub y su masa quedaba aislada (una de cada tres pasadas). Copiado de la placa con un
# guion; para rehacerlo: rutar, mirar, copiar. El +5V del hub lo hace Freerouting
HUB_CONF = ('/Hub USB/HUB_BUSJ', '/Hub USB/HUB_OVCJ', '/Hub USB/HUB_DRV', '/Hub USB/HUB_RST')
HUB_FIJO = [
    (H3V3, 0.5, [(66.535, 60.081), (65.294, 61.322), (65.294, 62.831), (66.5, 64.037)]),   # sin la escalera
    (H3V3, 0.5, [(67.5, 56.5), (67.5, 57.604)]),
    (H3V3, 0.5, [(67.5, 57.604), (67.5, 51.079)], 'B'),
    (H3V3, 0.5, [(67.5, 57.604), (67.888, 57.992)]),
    (H3V3, 0.5, [(67.888, 57.992), (67.888, 58.446)]),
    (H3V3, 0.5, [(67.888, 58.446), (67.888, 58.728)]),
    (H3V3, 0.5, [(67.888, 58.728), (66.535, 60.081)]),
    (H3V3, 0.5, [(70.348, 51.079), (67.5, 51.079)]),
    (H3V3, 0.5, [(70.5, 50.5), (70.5, 50.927)]),
    (H3V3, 0.5, [(70.5, 50.927), (70.348, 51.079)]),
    (H3V3, 0.5, [(72.952, 53.947), (72.952, 56.694)], 'B'),
    (H3V3, 0.5, [(72.952, 56.694), (73.729, 57.471)], 'B'),
    (H3V3, 0.5, [(72.984, 50.927), (70.5, 50.927)]),
    (H3V3, 0.5, [(73.136, 51.079), (72.984, 50.927)]),
    (H3V3, 0.5, [(73.136, 51.079), (73.136, 53.763)], 'B'),
    (H3V3, 0.5, [(73.136, 53.763), (72.952, 53.947)], 'B'),
    (H3V3, 0.5, [(74.7, 56.5), (73.729, 57.471)]),
    ('/Hub USB/HUB_BUSJ', 0.2, [(69.309, 68.543), (69.643, 68.209)], 'B'),
    ('/Hub USB/HUB_BUSJ', 0.2, [(69.52, 68.332), (69.309, 68.543)]),
    ('/Hub USB/HUB_BUSJ', 0.2, [(69.643, 49.551), (69.546, 49.454)], 'B'),
    ('/Hub USB/HUB_BUSJ', 0.2, [(69.643, 68.209), (69.643, 49.551)], 'B'),
    ('/Hub USB/HUB_BUSJ', 0.2, [(70.432, 68.332), (69.52, 68.332)]),
    ('/Hub USB/HUB_BUSJ', 0.2, [(70.5, 48.5), (69.546, 49.454)]),
    ('/Hub USB/HUB_BUSJ', 0.2, [(70.618, 67.4), (70.618, 68.146)]),
    ('/Hub USB/HUB_BUSJ', 0.2, [(70.618, 68.146), (70.432, 68.332)]),
    ('/Hub USB/HUB_DRV', 0.2, [(67.961, 58.234), (67.961, 66.244)], 'B'),
    ('/Hub USB/HUB_DRV', 0.2, [(68.488, 66.244), (67.961, 66.244)]),
    ('/Hub USB/HUB_DRV', 0.2, [(68.713, 66.468), (68.488, 66.244)]),
    ('/Hub USB/HUB_DRV', 0.2, [(68.713, 67.4), (68.713, 66.468)]),
    ('/Hub USB/HUB_DRV', 0.2, [(68.931, 55.469), (68.931, 57.264)], 'B'),
    ('/Hub USB/HUB_DRV', 0.2, [(68.931, 55.469), (69.9, 54.5)]),
    ('/Hub USB/HUB_DRV', 0.2, [(68.931, 57.264), (67.961, 58.234)], 'B'),
    ('/Hub USB/HUB_OVCJ', 0.2, [(66.173, 54.5), (66.173, 68.532)], 'B'),
    ('/Hub USB/HUB_OVCJ', 0.2, [(66.173, 67.4), (66.173, 68.532)]),
    ('/Hub USB/HUB_OVCJ', 0.2, [(67.5, 54.5), (66.173, 54.5)]),
    ('/Hub USB/HUB_RST', 0.2, [(71.887, 68.981), (71.887, 67.4)]),
    ('/Hub USB/HUB_RST', 0.2, [(73.739, 55.461), (74.361, 56.083)], 'B'),
    ('/Hub USB/HUB_RST', 0.2, [(74.054, 68.981), (71.888, 68.981)], 'B'),
    ('/Hub USB/HUB_RST', 0.2, [(74.361, 56.083), (74.361, 62.88)], 'B'),
    ('/Hub USB/HUB_RST', 0.2, [(74.361, 62.88), (76.708, 65.227)], 'B'),
    ('/Hub USB/HUB_RST', 0.2, [(74.7, 54.5), (73.739, 55.461)]),
    ('/Hub USB/HUB_RST', 0.2, [(76.708, 65.227), (76.708, 66.327)], 'B'),
    ('/Hub USB/HUB_RST', 0.2, [(76.708, 66.327), (74.054, 68.981)], 'B'),
]
HUB_FIJO_VIAS = [(H3V3, 67.5, 51.079, 67.5, 51.079), (H3V3, 67.5, 57.604, 67.5, 57.604), (H3V3, 73.136, 51.079, 73.136, 51.079), (H3V3, 73.729, 57.471, 73.729, 57.471), ('/Hub USB/HUB_BUSJ', 69.309, 68.543, 69.309, 68.543), ('/Hub USB/HUB_BUSJ', 69.546, 49.454, 69.546, 49.454), ('/Hub USB/HUB_DRV', 67.961, 66.244, 67.961, 66.244), ('/Hub USB/HUB_DRV', 68.931, 55.469, 68.931, 55.469), ('/Hub USB/HUB_OVCJ', 66.173, 54.5, 66.173, 54.5), ('/Hub USB/HUB_OVCJ', 66.173, 68.532, 66.173, 68.532), ('/Hub USB/HUB_RST', 71.887, 68.981, 71.887, 68.981), ('/Hub USB/HUB_RST', 73.739, 55.461, 73.739, 55.461)]
PISTAS += HUB_FIJO
VIAS += HUB_FIJO_VIAS
# El +5V del hub entra por R46 (la de VBUSM, también en +5V): de R46 a C17 por F.Cu, de pad a pad, la de la pasada
# limpia, sin sus saltitos y de 0,5 como el resto de las ramas del +5V (abajo)
PISTAS += [(P5V, 0.5, [(72.3, 56.5), (72.3, 58.328), (75.0, 61.028), (75.0, 61.837), (72.8, 64.037)])]

# El RUN de las dos Pico, fijo (26-11-2026): el de una pasada limpia (44,8 mm entre las dos Pico y 61 hasta SW1,
# con C25 y C26). Freerouting lo hacía a veces de 165 mm, o lo pasaba bajo un par USB; es la línea que reiniciaba
# las dos Pico al enchufar en caliente: no se deja a la suerte. Copiado de la placa con un guion. Por B.Cu, por
# debajo de la CPU, cruza el par de J11 por su ventana de x 89,5 y sube por una vía en (89,5; 78,5); de ahí a
# C25 y SW1, por F.Cu, entre R22 y R39 y por debajo de C25 (por B.Cu, debajo, va la alimentación de delante)
RUN = '/Pico CPU/RUN'
RUN_FIJO = [
    (RUN, 0.2, [(34.433, 48.73), (31.9, 51.263)]),
    (RUN, 0.2, [(36.71, 48.73), (34.433, 48.73)]),
    (RUN, 0.2, [(37.51, 48.73), (38.78, 50.0)]),
    (RUN, 0.2, [(38.78, 50.0), (59.405, 50.0)]),
    (RUN, 0.2, [(59.405, 50.0), (59.698, 50.293)]),
    (RUN, 0.2, [(59.698, 50.293), (60.463, 50.293)]),
    (RUN, 0.2, [(60.463, 50.293), (61.003, 49.753)]),
    (RUN, 0.2, [(61.003, 49.753), (64.837, 49.753)]),
    (RUN, 0.2, [(64.837, 49.753), (66.391, 48.2)]),
    (RUN, 0.2, [(66.391, 48.2), (66.941, 48.2)]),
    (RUN, 0.2, [(66.941, 48.2), (68.041, 47.1)]),
    (RUN, 0.2, [(68.041, 47.1), (71.448, 47.1)]),
    (RUN, 0.2, [(71.448, 47.1), (73.419, 49.07)]),
    (RUN, 0.2, [(73.419, 49.07), (79.55, 49.07)]),
    (RUN, 0.2, [(79.55, 49.07), (79.71, 49.23)]),
    (RUN, 0.2, [(80.51, 49.23), (85.5, 54.22)], 'B'),
    (RUN, 0.2, [(85.5, 54.22), (85.5, 58.678)], 'B'),
    (RUN, 0.2, [(85.5, 58.678), (89.535, 62.713)], 'B'),
    (RUN, 0.2, [(89.535, 62.713), (89.535, 77.9)], 'B'),
    (RUN, 0.2, [(89.535, 77.9), (89.535, 78.5)], 'B'),
    (RUN, 0.2, [(89.535, 78.5), (89.535, 80.5), (91.5, 82.465), (91.5, 91.5), (101.2, 91.5), (102.0, 90.7)]),
    (RUN, 0.2, [(101.2, 91.5), (101.2, 96.1), (102.9, 97.8)]),
]
PISTAS += RUN_FIJO
VIAS += [(RUN, 89.535, 78.5, 89.535, 78.5)]

# La alimentación de los USB-A y de la CPU, a mano (plano del 26-11-2026, dev/revision-placa-v2.md): F1 delante a
# la derecha. Todo por B.Cu y de vía a vía; los tramos de cada vía a su pad y las ramas del +5V, más abajo.
# - El tronco del +5V, de 1,0: de una vía junto a Q1 baja por el lado derecho (por debajo del microSD y sus
#   resistencias, todo SMD de arriba), cruza el par de J11 por su ventana de x 101 y acaba en una vía junto a F1.
#   74 mm, unos 36 mΩ (el de antes, por el centro, 126 mm y 78 mΩ; el primero, 166 mm y 163 mΩ)
# - La CPU (D1), de 0,8: de la vía de F1 hacia la izquierda, 17 mm
# - El VBUS, de 0,8: de una vía junto a F1, a J11 por la derecha (8 mm) y a la izquierda en una sola línea por
#   detrás de los conectores (y 82-83), con vías junto a J9 y C7, J4 y C5, y C22; cruza los pares de J9 y J4 por
#   sus ventanas y llega a la vía del VBUS de D7 (J10). La vía del VBUS de D5 baja a la línea
VIAS_POT = [(P5V, 115.5, 12.0), (P5V, 101.0, 79.6), (P5V, 84.0, 79.6),
            (VBUS, 96.5, 82.2), (VBUS, 104.6, 83.0), (VBUS, 66.8, 82.2), (VBUS, 46.3, 83.0), (VBUS, 29.2, 83.0),
            (VBUS, 18.009, 74.59)]
PISTAS += [(P5V, 1.0, [(115.5, 12.0), (116.0, 12.5), (116.0, 61.0), (101.0, 76.0), (101.0, 79.6)], 'B'),
           (P5V, 0.8, [(101.0, 79.6), (84.0, 79.6)], 'B'),
           (VBUS, 0.8, [(96.5, 82.2), (97.3, 83.0), (104.6, 83.0)], 'B'),
           (VBUS, 0.8, [(96.5, 82.2), (56.0, 82.2), (55.2, 83.0), (22.4, 83.0), (16.4, 77.0)], 'B'),
           (VBUS, 0.8, [(53.45, 80.1), (53.45, 83.0)], 'B')]
# El VBUS, completo: los tramos cortos de cada vía a su pad (Freerouting los rutea de 0,8, la clase Potencia, y no
# le caben al llegar a los pads; con el VBUS entero fijo, la red sale del DSN y no los toca). J10 y C6, por encima
# de D7, como en una pasada limpia
PISTAS += [(VBUS, 0.8, [(96.5, 79.6), (96.5, 82.2)]),                                   # F1
           (VBUS, 0.8, [(104.6, 83.0), (104.6, 81.0), (107.1, 81.0)]),                  # J11
           (VBUS, 0.8, [(103.0, 83.537), (104.063, 83.537), (104.6, 83.0)]),            # C21
           (VBUS, 0.8, [(99.5, 85.037), (101.6, 85.037), (103.0, 83.637)]),             # C24
           (VBUS, 0.8, [(77.5, 77.0), (77.5, 82.2)], 'B'),                              # D8 (su vía) a la línea
           (VBUS, 0.8, [(66.8, 82.2), (66.0, 83.0), (66.0, 88.58)]),                   # J9
           (VBUS, 0.8, [(66.0, 83.0), (64.6, 83.0)]),                                   # C7
           (VBUS, 0.8, [(46.3, 83.0), (44.8, 83.0)]),                                   # C5
           (VBUS, 0.8, [(46.3, 83.0), (47.0, 83.7), (47.0, 88.58)]),                    # J4
           (VBUS, 0.8, [(29.2, 83.0), (26.8, 83.0)]),                                   # C22
           (VBUS, 0.8, [(16.4, 77.0), (18.009, 77.0), (18.009, 74.59)], 'B'),           # D7 a la vía de J10
           (VBUS, 0.8, [(18.009, 74.59), (18.009, 74.071), (16.938, 73.0), (16.438, 73.5), (11.415, 73.5)])]  # C6, J10

# Las ramas del +5V y el +3V3, fijos (26-11-2026, repaso de la tarde). Freerouting los hacía con cambios de ancho
# por el camino (0,5 / 0,6 / 0,8) y saltitos, y el +3V3 daba la vuelta por delante entre J4 y J9 y junto al borde.
# Todo de 0,5 (la clase; ninguna rama lleva más de 0,3 A), vías de 0,6, fuera de las referencias (J8, R5):
# - +5V: Q1 a la vía del tronco (1,0, la corriente de todo) y sus condensadores (C2, C15); arriba, por B.Cu (por
#   encima del fin de la línea de R40 y por debajo de las vías de masa de J1) y por F.Cu entre las resistencias del
#   HDMI hasta D3 (entre los pads S y R del jack); de D3, por B.Cu, al hub (por F.Cu a R46) y a la izquierda, por
#   entre los blindajes de J7 y por debajo del cuerpo de J5 (por delante de sus taladros), hasta
#   la ULA (D2) y el LED de encendido (R44), este por F.Cu rodeando C22 por la derecha y por debajo (antes pasaba
#   entre sus pads), y a R44 por la izquierda (por la derecha baja la pista de R44 a LED3).
#   F1 y D1, de la vía de su tronco a su pad, de 0,8 como él
# - +3V3: sale del pin 36 de la CPU. A la derecha (el microSD y sus resistencias, R7, C3, C4), por F.Cu bajo la
#   CPU. A la izquierda (el reloj por D4, R20, R21, J6) no hay paso por arriba (el hub y el bus entre las Pico) ni
#   entre la ULA y los pares: baja por B.Cu, cruza el par de J9 por su ventana, salta por F.Cu la línea del VBUS
#   junto a C7 y va recta por B.Cu por debajo de ella (y 84,4) hasta el borde izquierdo; sube por debajo de J10 (sus
#   pads son de F.Cu), entre sus taladros y sus pads, a
#   una vía entre R21 y R20 (debajo de R21 va su referencia) y de ahí, por F.Cu, a R20 y D4; J6, por B.Cu desde D4
P3V3 = '+3V3'
RAMAS = [
    (P5V, 1.0, [(113.688, 11.5), (114.188, 12.0), (115.5, 12.0)]),                                     # Q1
    (P5V, 0.5, [(115.5, 12.0), (115.5, 18.5), (114.7, 19.3), (113.518, 19.3), (112.725, 20.093), (112.725, 22.838),
                (111.5, 22.838)]),                                                                       # C2
    (P5V, 0.5, [(112.725, 22.838), (113.95, 22.838)]),                                                 # C15
    (P5V, 0.5, [(115.5, 12.0), (115.5, 11.403), (112.993, 8.897), (112.334, 8.897), (109.525, 11.706),
                (108.631, 12.6), (88.65, 12.6), (83.3, 7.25)], 'B'),
    (P5V, 0.5, [(83.3, 7.25), (80.3, 4.25), (67.838, 4.25), (66.694, 5.394), (56.867, 5.394),
                (55.757, 6.504), (55.757, 8.35)]),                                                     # D3
    (P5V, 0.5, [(55.9, 8.35), (56.745, 9.195), (59.864, 9.195)]),
    (P5V, 0.5, [(59.864, 9.195), (59.864, 39.023), (67.361, 46.52)], 'B'),                           # al hub (la vía de D3,
    # entre la línea del UART y la vía del audio)
    (P5V, 0.5, [(67.361, 46.52), (72.171, 46.52), (72.569, 46.918)]),
    (P5V, 0.5, [(72.569, 46.918), (71.117, 48.37), (71.117, 53.179)], 'B'),
    (P5V, 0.5, [(71.117, 53.179), (71.117, 55.317), (72.3, 56.5)]),                                    # R46
    (P5V, 0.5, [(59.864, 9.195), (55.489, 4.82), (26.5, 4.82), (26.0, 5.32), (26.0, 70.544)], 'B'),  # a la ULA
    (P5V, 0.5, [(26.0, 70.544), (26.0, 80.4)], 'B'),
    (P5V, 0.5, [(26.0, 70.544), (31.9, 70.544)]),                                                      # D2
    (P5V, 0.5, [(26.0, 80.4), (29.5, 80.4), (30.5, 81.4), (30.5, 86.0), (29.9, 86.6), (25.4, 86.6), (24.8, 87.2),
                (24.8, 88.6), (26.2, 90.0), (26.8, 90.0)]),                                            # R44
    (P5V, 0.8, [(101.0, 79.6), (99.488, 79.6)]),                                                       # F1
    (P5V, 0.8, [(84.0, 79.6), (82.0, 79.6)]),                                                          # D1
    (P3V3, 0.5, [(80.51, 64.47), (85.662, 69.623), (94.07, 69.623), (95.705, 71.258), (95.705, 75.411),
                 (96.374, 76.08), (100.69, 76.08), (103.3, 73.47), (103.3, 61.7), (105.0, 60.0), (109.25, 60.0)]),
    (P3V3, 0.5, [(109.25, 60.0), (111.0, 60.0)]),                                                       # C3, C4
    (P3V3, 0.5, [(109.25, 60.0), (109.25, 54.5)]),
    (P3V3, 0.5, [(105.0, 54.5), (109.25, 54.5)]),                                                       # R3-R6
    (P3V3, 0.5, [(109.25, 54.5), (114.0, 54.5)]),
    (P3V3, 0.5, [(109.25, 54.5), (109.25, 51.15)]),          # la vía, entre la línea DAT1 y los pads de R4 y R5
    (P3V3, 0.5, [(109.25, 51.15), (109.25, 49.33), (102.168, 42.248)], 'B'),                          # J3
    (P3V3, 0.5, [(102.168, 42.248), (102.345, 42.425), (103.345, 42.425)]),
    (P3V3, 0.5, [(80.51, 64.47), (76.62, 68.36), (76.62, 75.259), (72.506, 79.373), (63.0, 79.373)], 'B'),
    (P3V3, 0.5, [(63.0, 79.373), (63.0, 84.4)]),
    (P3V3, 0.5, [(63.0, 84.4), (10.0, 84.4), (8.6, 83.0), (8.6, 69.4), (12.5, 65.5)], 'B'),
    (P3V3, 0.5, [(11.0, 65.5), (12.5, 65.5)]),                                                         # R21
    (P3V3, 0.5, [(12.5, 65.5), (22.91, 65.5), (23.68, 64.73), (23.68, 56.648), (22.716, 55.684),
                 (21.295, 55.684)]),                                                                     # R20
    (P3V3, 0.5, [(21.295, 55.684), (20.929, 55.684), (20.562, 56.05)]),                                # D4
    (P3V3, 0.5, [(21.295, 55.684), (21.295, 55.188)]),
    (P3V3, 0.5, [(21.295, 55.188), (13.5, 47.393), (13.5, 19.3)], 'B'),                               # J6
]
PISTAS += RAMAS
VIAS += [(n, x, y, x, y) for n, x, y in (
    (P5V, 83.3, 7.25), (P5V, 59.864, 9.195), (P5V, 67.361, 46.52), (P5V, 72.569, 46.918), (P5V, 71.117, 53.179),
    (P5V, 26.0, 70.544), (P5V, 26.0, 80.4),
    (P3V3, 63.0, 79.373), (P3V3, 63.0, 84.4), (P3V3, 12.5, 65.5), (P3V3, 21.295, 55.188), (P3V3, 109.25, 51.15),
    (P3V3, 102.168, 42.248))]

# El bus entre las Pico, fijo (27-11-2026): CPU_D0-D7, LINK_*, SND_LINK y las cuatro líneas SWD. Con los
# conectores movidos para la caja, Freerouting dejaba en cada pasada una de ellas sin rutar (CPU_D3 y
# SWD_U_CLK seis intentos seguidos; después CPU_D2), aunque por el centro no cambió nada: va al límite ahí.
# Copiado de la placa del commit 6d063df (la que rutaba entera) con fijar.py, en bus_fijo.json; para
# rehacerlo: rutar, mirar, `fijar.py PLACA bus_fijo.json '^/Pico CPU/CPU_D[0-7]$' '^/Pico CPU/LINK_'
# '^/Pico CPU/SND_LINK$' '^/Pico CPU/SWD_'`
BUS_FIJO = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bus_fijo.json'),
                          encoding='utf-8'))
PISTAS += [(t['red'], t['ancho'], [tuple(t['de']), tuple(t['a'])]) + (('B',) if t['cara'] == 'B.Cu' else ())
           for t in BUS_FIJO['pistas']]
VIAS += [(v['red'], v['xy'][0], v['xy'][1], v['xy'][0], v['xy'][1]) for v in BUS_FIJO['vias']]

# UART_RX, fija (27-11-2026): con J5 en el borde de atrás y el bus fijo, Freerouting no la sacaba. De su pin, a
# la izquierda del final de LINK_BACK (en F.Cu, x 29, por fuera de la columna de R32, R42...) y, por debajo de
# R32, el camino de la placa de 6d063df hasta la CPU (sus dos vías y el rodeo junto a su pin, tal cual)
RX = '/Pico CPU/UART_RX'
PISTAS += [
    (RX, 0.2, [(32.54, 8.0), (32.54, 9.0), (29.0, 12.54), (29.0, 40.981), (29.493, 41.474), (33.948, 41.474),
               (35.447, 39.975), (51.449, 39.975), (53.855, 42.381), (59.48, 42.381), (60.104, 43.006),
               (62.031, 43.006)]),
    (RX, 0.2, [(62.031, 43.006), (66.223, 47.197), (67.633, 47.197), (76.912, 37.918), (93.084, 37.918),
               (93.707, 38.541), (96.594, 38.541), (97.266, 37.869)], 'B'),
    (RX, 0.2, [(97.266, 37.869), (100.206, 37.869), (105.433, 32.641), (105.433, 31.319), (105.183, 31.069),
               (101.51, 31.069), (101.124, 31.454), (101.124, 32.351), (100.895, 32.58), (100.5, 32.58),
               (99.09, 33.99)]),
]
VIAS += [(RX, 62.031, 43.006, 62.031, 43.006), (RX, 97.266, 37.869, 97.266, 37.869)]
# C12 (el filtro del audio derecho): su masa, por una vía detrás de él (con el +5V entre los pads del jack, el
# plano no le llegaba)
VIAS += [('GND', 61.2, 9.362, 61.2, 8.1)]

# Ventanas en la zona sin pistas bajo el USB (B.Cu), para lo que tiene que cruzarlo: (x0, y0, x1, y1)
_W = 0.9
VENTANAS = (
    # bajo la CPU: a la altura de cada pin de su columna derecha (salen de ellos por B.Cu hacia la izquierda)
    [(94.4, y - _W, 96.8, y + _W) for y in (36.53, 39.07, 41.61, 46.69, 49.23, 51.77, 54.31)]
    + [(x - _W, 57.0, x + _W, 59.2) for x in (82.0, 86.0, 92.0)]
    # en el hueco, a la altura de los pines de la columna izquierda de la CPU
    + [(74.9, y - _W, 77.1, y + _W) for y in (59.39, 64.47)]
    # a lo largo de las bajadas
    + [(x - _W, 76.9, x + _W, 79.1) for x in range(26, 59, 4)]
    + [(x - _W, 75.9, x + _W, 78.1) for x in range(81, 102, 4)]
    + [(62.1, 75.0, 63.9, 79.5)]
    # los diodos de protección: su VBUS y su masa bajan por aquí
    + [(52.8, 78.0, 58.3, 82.2), (67.6, 77.8, 71.4, 83.4), (15.6, 75.2, 21.4, 78.8), (72.6, 75.2, 78.2, 78.8)]
    # el VBUS de F1 a J4 (y de ahí a C22 y J10), por debajo del par de D5 a J4: sin esta ventana daba la vuelta
    # a todo el frente (114 mm en vez de unos 15; repaso del 26-11-2026)
    # y el +3V3 de la izquierda, por debajo de esa línea (y 84,4), bajo el final del mismo par
    + [(47.5, 81.9, 55.6, 84.9)])

ZONA = 'Pares: plano de masa entero'
# La masa de los condensadores del hub (C17-C20), garantizada (26-11-2026): en B.Cu, sus vías de masa caen en tiras
# de plano entre las líneas fijas de configuración; las tiras, y el paso por debajo del hub hasta el plano entero de
# los pares USB, sin pistas, para que Freerouting no las corte (la masa de los condensadores quedaba aislada).
# (x0, y0, x1, y1)
MASA_HUB = [(66.55, 58.6, 67.6, 66.0), (68.2, 58.6, 69.3, 66.0), (69.95, 58.6, 70.95, 65.4), (64.5, 69.4, 73.8, 73.6)]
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
                and t.GetLength() < MM(2.0)) or (t.IsLocked() and t.GetNetname() in (VBUSM, VBUS_IN)):
            sitios += [t.GetStart(), t.GetEnd()]
    # (y todo lo de las redes del bus fijo: pistas y vías, las fijas de antes y lo que hubiera rutado Freerouting)
    nets |= set(BUS_FIJO['redes']) | {RX}
    for t in list(b.GetTracks()):
        if t.GetNetname() in nets or (t.GetNetname() in ('GND', VBUS, P5V, P3V3, H3V3, VBUSM, VBUS_IN, RUN) + HUB_CONF and t.IsLocked()
                                      and not isinstance(t, pcbnew.PCB_VIA)):
            b.Delete(t)
    for v in list(b.GetTracks()):
        if isinstance(v, pcbnew.PCB_VIA) and v.IsLocked() and v.GetNetname() != 'GND':
            # las fijas que no son de masa son todas de aquí (se vuelven a poner): una que no está en las
            # listas es un resto (alguna pasada de Freerouting las deja fijas, colgando; el 27-11-2026, una de
            # UART_RX encima de un pad de J5)
            b.Delete(v)
        elif isinstance(v, pcbnew.PCB_VIA) and v.GetNetname() in ('GND', VBUS, P5V, P3V3, H3V3, VBUSM, VBUS_IN, RUN) + HUB_CONF:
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

    for x0, y0, x1, y1 in MASA_HUB:
        z = pcbnew.ZONE(b)
        z.SetIsRuleArea(True)
        z.SetLayer(pcbnew.B_Cu)
        z.SetZoneName(f'{ZONA} (hub)')
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(False)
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
