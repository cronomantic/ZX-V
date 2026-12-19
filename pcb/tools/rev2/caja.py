"""caja.py - La caja de la placa de ZX-V (revisión 2), para imprimirla en 3D en JLC3DP. Con build123d.

    ~/caja-venv/bin/python pcb/tools/rev2/caja.py PLACA.json PLACA.step SALIDA/ AUX/ [zocalo]

(en Linux o WSL, con build123d: `python3 -m venv ~/caja-venv && ~/caja-venv/bin/pip install build123d`).
PLACA.json lo hace caja_datos.py y PLACA.step, kicad-cli (la placa con sus piezas). Todo, desde la raíz del
repositorio, con KiCad 10 (en Windows, kicad-cli y el Python de KiCad están en C:/KiCad/10.0/bin):

    kicad-cli pcb export step -f --user-origin 100x50mm -o T/zxv.step pcb/ZX-V/ZX-V_v2/ZX-V_v2.kicad_pcb
    <python de KiCad> pcb/tools/rev2/caja_datos.py pcb/ZX-V/ZX-V_v2/ZX-V_v2.kicad_pcb T/placa.json
    ~/caja-venv/bin/python pcb/tools/rev2/caja.py T/placa.json T/zxv.step pcb/fabrication_v2/caja T/aux
    ~/caja-venv/bin/python pcb/tools/rev2/caja.py T/placa.json T/zxv.step pcb/fabrication_v2/caja T/aux zocalo
    ~/caja-venv/bin/python pcb/tools/rev2/caja_vista.py pcb/fabrication_v2/caja T/aux

(kicad-cli avisa de los modelos 3D que no encuentra: los que faltan van con las medidas de su hoja,
PIEZAS_HOJA, o de su modelo, SIN_MODELO.) Deja en SALIDA/ la base y la tapa en STEP y en STL; en AUX/, la caja
con la placa dentro en STEP y la placa y sus piezas en STL (para mirarla y para las vistas), y dice:
- cada boca: su pieza, su lado, su tamaño y si es una muesca desde el corte o un agujero cerrado;
- lo que la caja toca de la placa o de sus piezas (tiene que ser nada: `choques: -`).

Con `zocalo`, solo la tapa, más alta, para las dos Pico en zócalos o en tiras de pines (su placa, PICO_ZOCALO mm
por encima de la nuestra): `zxv-caja-tapa-zocalo`. La base es la misma.

La caja, de la guía de diseño de JLC3DP (pieza de unos 120 mm; vale para resina, nailon y filamento): pared
PARED (2,0) y HOLGURA (0,5) entre la caja y la placa o sus piezas; su cara de fuera, a SALIDA (2,5) del canto,
donde llegan las bocas de los conectores (place.py). Dos piezas, base y tapa, que se juntan en CORTE (la cara
de arriba de la placa): la placa apoya en cuatro columnas de la base y la aprietan cuatro tornillos M3 x 10
por debajo, que pasan por sus taladros (H1-H4) y roscan en columnas de la tapa (taladro guía de GUIA mm, para
tornillo de rosca chapa, o el de un inserto a calor con INSERTO).

Las bocas salen del modelo de cada pieza: el trozo que cruza la pared, agrandado HOLGURA. Las piezas que no
tienen modelo (J1, J8, SW1, SW2) o lo tienen mal colocado (J7, el HDMI de EasyEDA, 3,22 mm hundido) van con
las medidas de su hoja de datos (PIEZAS_HOJA). Casos aparte (BOCAS): los LED y el jack, redondas; el USB-C,
del tamaño del cuerpo del enchufe (no llega a la cara de fuera); J5, una
ranura para el conector hembra del cable del adaptador; la microSD, la ranura de la tarjeta.

Coordenadas: x a la derecha, y hacia atrás (la Y de KiCad, cambiada de signo: la del STEP), z hacia arriba,
la cara de abajo de la placa en z = 0; el origen, la esquina trasera izquierda de la placa.
"""
import json
import math
import os
import re
import sys

from OCP.ShapeFix import ShapeFix_Solid
from build123d import (Box, Compound, Cylinder, Polygon, Pos, RectangleRounded, Solid, Sphere, export_step,
                       export_stl, extrude, import_step, Rot, scale)

PARED = 2.0            # mm (JLC3DP, pieza de unos 100-200 mm: 2,0 en MJF, SLS y FDM; 1,5 en SLA)
HOLGURA = 0.5          # entre piezas que encajan (FDM 0,5; SLA 0,2; MJF 0,2-0,4): vale para todas
SALIDA = PARED + HOLGURA   # la cara de fuera, desde el canto de la placa (place.py)
SUELO = 2.0            # el suelo de la base
BAJO = 3.0             # de la cara de arriba del suelo a la de abajo de la placa (las patas de lo THT)
TECHO = 2.0            # el techo de la tapa
AIRE = 0.8             # de la pieza más alta al techo
COLUMNA = 7.0          # diámetro de las columnas de los tornillos
PASO = 3.4             # el taladro de paso del M3 en la base
CABEZA = (6.2, 3.0)    # el alojamiento de la cabeza del tornillo, por debajo (diámetro, hondo)
GUIA = 2.5             # el taladro guía en la tapa para un M3 de rosca chapa (con inserto a calor: INSERTO)
INSERTO = None         # (diámetro, hondo) del inserto a calor M3, p. ej. (4.0, 5.7); None, rosca chapa
PUENTE = 1.0           # el material mínimo entre el corte y una boca cerrada; si queda menos, la boca es una muesca
TAPON_USBC = (13.0, 7.0)   # el hueco del cuerpo del enchufe USB-C (ancho, alto). Medido el 18-12-2026 en el
                           # cable del usuario: 10 x 7; se deja en 13 para cables de cuerpo más ancho
PICO_ZOCALO = (8.5, 4.0)   # con `zocalo`: la placa de cada Pico, a 8,5 mm de la nuestra (zócalo de 8,5), y lo que
                           # sube sobre ella: 1,0 de placa y 3,0 del botón BOOTSEL (medido: 4 mm con ellas a ras)
PICO_ALTO = 4.0            # lo más alto de una Pico soldada a ras, sobre nuestra placa (el BOOTSEL, medido)

# Las piezas sin modelo 3D, o con él mal, de su hoja de datos: alto del cuerpo sobre la placa y, si lo tiene,
# lo que asoma por la pared (ancho, alto sobre la placa de su centro, alto propio)
PIEZAS_HOJA = {
    'J1': dict(alto=3.26, boca=1.98),                       # HRO TYPE-C-31-M-12 (C165948): boca de 8,34 x 2,56 a 0,70
                                                            # de la placa (su centro, a 1,98)
    'J8': dict(alto=5.0, redonda=(5.0, 2.5)),               # PJ-320D (C431535): morro de 5,0, centro a 2,5
    'SW1': dict(alto=7.4, boton=(2.4, 4.0, 2.4)),           # Omron B3F-3152 (C231320): botón de 2,4, centro a 4,0
    'SW2': dict(alto=7.4, boton=(2.4, 4.0, 2.4)),
    # los LED de 3 mm tumbados: el modelo de KiCad es una cáscara abierta. Medido en rodajas (27-11-2026): el
    # cuerpo, de 3,0 con el centro a 2,0 sobre la placa; la pestaña (3,4 x 3,8), dentro del canto
    'LED1': dict(alto=3.9, redonda=(3.0, 2.0)), 'LED2': dict(alto=3.9, redonda=(3.0, 2.0)),
    'LED3': dict(alto=3.9, redonda=(3.0, 2.0)),
    # (en la placa, la punta de los LED a 4,0 del canto y la pestaña a 4,0 de alto: medido el 18-12-2026)
}
HDMI_SUBE = 3.22       # el modelo de J7 (de EasyEDA) va hundido: su cuerpo, de 6,0 (C7501809), empieza en la placa
# Los modelos de pcb/ZX-V/ZX-V_v2/zxv.3dshapes (de EasyEDA) no se publican: sin ellos, cada pieza es una caja con las
# medidas de su modelo (x0, y0, x1, y1 en la placa; z0, z1 sobre ella) y su boca, el trozo del modelo que cruza la
# pared (u0, u1 a lo largo de ella, en x o en y de la placa; z0, z1), para que la caja salga igual. Medidos el
# 18-12-2026 en los modelos (el del HDMI, ya subido HDMI_SUBE)
SIN_MODELO = {
    'BT1': dict(caja=(5.999, 23.650, 22.000, 54.950, -0.085, 5.515)),                                       # el portapilas
    'J7': dict(caja=(38.897, -1.290, 53.903, 10.810, -2.305, 5.990), boca=(38.900, 53.900, 0.440, 5.990)),     # el HDMI
    'SW3': dict(caja=(12.800, 96.349, 21.400, 103.450, -2.449, 4.745), boca=(12.800, 21.400, 0.045, 4.735)),   # el deslizante
    'J4': dict(caja=(42.400, 88.830, 58.600, 103.580, -0.655, 7.595), boca=(43.950, 57.050, 1.275, 6.995)),    # los USB-A
    'J9': dict(caja=(61.400, 88.830, 77.600, 103.580, -0.655, 7.595), boca=(62.950, 76.050, 1.275, 6.995)),
    'J10': dict(caja=(-3.585, 68.900, 11.165, 85.100, -0.655, 7.595), boca=(70.450, 83.550, 1.275, 6.995)),
    'J11': dict(caja=(108.835, 68.900, 123.585, 85.100, -0.655, 7.595), boca=(70.450, 83.550, 1.275, 6.995)),
}

# Las bocas que no son la silueta de la pieza
BOCAS = {
    'LED1': 'redonda', 'LED2': 'redonda', 'LED3': 'redonda', 'J8': 'redonda',
    'J1': 'tapon', 'J5': 'dupont', 'J3': 'tarjeta',
}
DUPONT = (7.62, 2.54)  # el conector hembra de 3 pines del cable del adaptador (ancho, alto)
# J5 la suelda quien monta la placa, y su altura cambia: en el modelo, los pines a 1,27 sobre la placa; en la placa
# del usuario (18-12-2026), a 3-4 mm. La ranura, desde el corte hasta lo que pide el pin más alto
J5_PINES = (1.27, 4.0)  # los centros de los pines, de la placa: el más bajo y el más alto que la ranura admite
# La microSD (con la tarjeta puesta) asoma 1 mm o menos del canto (medido el 18-12-2026; la capa Fab dice 4,8), al
# menos 1,5 por dentro de la cara de fuera: un rebaje redondeado alrededor de su ranura (ancho, alto, hondo en el centro) para que llegue
# la yema del dedo
REBAJE_TARJETA = (20.0, 8.0, SALIDA - 1.0)     # None, sin él

# La forma (27-11-2026, inspirada en los ordenadores domésticos de los 80, sin copiar ninguno):
CUNA = 5.0             # la tapa, en cuña: su cara de arriba sube esto de delante a detrás (0: plana)
BISEL = 1.5            # el chaflán del canto de arriba de delante (0: sin él)
BISEL_BASE = 1.5       # y el del canto de abajo de delante, en la base: de lado, la caja entera hace cuña
LABIO = (1.0, 1.5, 0.2)    # el rebaje tapa-base: el labio de la base (grueso, alto) y su holgura con la tapa
                           # (0,2: resina o nailon; con filamento, 0,5). La pared de la tapa queda en 0,8 ahí
# Rasgos del Spectrum +2 y +3 (27-11-2026, a petición del usuario), a la medida de esta caja: los dientes de los
# cantos (una fila de muescas en el canto de arriba de detrás y en el de abajo de delante: la caja entera), la
# franja de detrás (separada por una línea a lo ancho) y las bandas de los lados de la cara de arriba (líneas a lo
# ancho en los márgenes, a izquierda y derecha del logotipo). Grabados de 1,0 mm o más (JLC3DP)
DIENTES = dict(ancho=1.2, paso=2.6, hondo=1.2, alto=2.0)          # None, sin ellos
FRANJA_DETRAS = dict(desde=9.0, ancho=1.2, margen=6.0, hondo=1.0)  # la línea, a `desde` mm del canto de detrás
BANDAS = dict(ancho=1.2, paso=4.0, desde=16.0, hasta=92.0, lado=22.0, margen=6.0, hondo=1.0)   # None, sin ellas

# El logotipo, grabado en la tapa (el de docs/images/logo-light.svg: las letras y la franja de cuatro colores,
# con un hueco entre colores para poder pintarlos). JLC3DP pide a un grabado 1,0 mm de hondo y 1,0 de ancho con
# filamento (0,8 con resina o nailon): a 60 mm de ancho, el hueco más fino (entre colores) sale de 1,13. Debajo,
# el techo se engruesa LOGO_REFUERZO por dentro, para que no quede en 1 mm
LOGO = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'docs', 'images', 'logo-light.svg')
LOGO_ANCHO = 60.0      # mm
LOGO_CENTRO = None     # (x, y) en la placa; None, el centro de la tapa
LOGO_HONDO = 1.0
LOGO_REFUERZO = 1.0
LOGO_HUECO = 4.0       # entre los colores de la franja, en unidades del SVG (como en la serigrafía)


def logotipo():
    """Los polígonos del logotipo, del SVG, en sus unidades (x a la derecha, y hacia abajo), con su caja."""
    svg = open(LOGO, encoding='utf-8').read()
    polis = [[tuple(map(float, p.split(','))) for p in m.split()] for m in re.findall(r'<polygon points="([^"]+)"', svg)]
    rects = [tuple(map(float, r)) for r in
             re.findall(r'<rect x="([-\d.]+)" y="([-\d.]+)" width="([-\d.]+)" height="([-\d.]+)"', svg)]
    franja = sorted((r for r in rects if r[1] > 60), key=lambda r: r[0])
    for i, (x, y, w, h) in enumerate(rects):
        if (x, y, w, h) in franja:
            j = franja.index((x, y, w, h))
            x0 = x + (LOGO_HUECO / 2 if j > 0 else 0)
            x1 = x + w - (LOGO_HUECO / 2 if j < len(franja) - 1 else 0)
        else:
            x0, x1 = x, x + w
        polis.append([(x0, y), (x1, y), (x1, y + h), (x0, y + h)])
    xs = [p[0] for q in polis for p in q]
    ys = [p[1] for q in polis for p in q]
    return polis, (min(xs), min(ys), max(xs), max(ys))


def nombre(s):
    """El nombre de la huella como lo pone kicad-cli en el STEP (los puntos, a guiones bajos)."""
    return s.replace('.', '_')


def cerrar(sh):
    """Un sólido de una cáscara; si sale del revés (o no cierra), la caja de la cáscara."""
    bb = sh.bounding_box()
    try:
        s = Solid(ShapeFix_Solid().SolidFromShell(sh.wrapped))     # (ShapeFix le da la vuelta si hace falta)
        if 0 < s.volume <= bb.size.X * bb.size.Y * bb.size.Z * 1.01:
            return s
    except Exception:
        pass
    return Pos(bb.center()) * Box(max(bb.size.X, 0.01), max(bb.size.Y, 0.01), max(bb.size.Z, 0.01))


def lado(p, W, H):
    x0, y0, x1, y1 = p['cuerpo']
    sale = {'detras': -y0, 'delante': y1 - H, 'izquierda': -x0, 'derecha': x1 - W}
    return max(sale, key=sale.get), max(sale.values())


def caja_xy(x0, y0, x1, y1, z0, z1):
    """Una caja en coordenadas de la placa (y hacia delante) a la de build123d (Y hacia atrás)."""
    return Pos((x0 + x1) / 2, -(y0 + y1) / 2, (z0 + z1) / 2) * Box(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0))


def main(datos, step, salida, aux, zocalo=False):
    os.makedirs(salida, exist_ok=True)
    os.makedirs(aux, exist_ok=True)
    d = json.load(open(datos, encoding='utf-8'))
    W, H, T, R = d['placa']['ancho'], d['placa']['alto'], d['placa']['grueso'], d['placa']['radio']
    piezas = {p['ref']: p for p in d['piezas']}

    # ---- La placa y sus piezas, del STEP; cada modelo, con su referencia (por la huella y el sitio)
    placa = import_step(step)
    modelos = {}
    libres = list(placa.children)
    cuerpo_placa = next(c for c in libres if c.label.endswith('_PCB'))
    libres.remove(cuerpo_placa)
    for ref, p in piezas.items():
        cand = [c for c in libres if c.label == nombre(p['huella'])]
        if not cand:
            continue
        x0, y0, x1, y1 = p['cuerpo'] if p['cuerpo'] else (p['x'], p['y'], p['x'], p['y'])
        cx, cy = (x0 + x1) / 2, -(y0 + y1) / 2

        def dist(c):
            b = c.bounding_box()
            return math.hypot(b.center().X - cx, b.center().Y - cy)
        c = min(cand, key=dist)
        libres.remove(c)
        # (los modelos de KiCad de los LED vienen en caras sueltas, sin sólidos: se cierran, o se toma su caja)
        sol = [s for s in c.solids()] or [cerrar(sh) for sh in c.shells()]
        if ref == 'J7':
            sol = [Pos(0, 0, HDMI_SUBE) * s for s in sol]
        modelos[ref] = sol
    # Los modelos que no casan por nombre con su huella (las Pico: «RaspberryPi_Pico»): entran igual, sin
    # referencia, en los choques y en las vistas
    for i, c in enumerate(libres):
        modelos[f'({c.label} {i})'] = [s for s in c.solids()] or [cerrar(sh) for sh in c.shells()]
    # Las que no tienen modelo: su cuerpo (la capa Fab), del alto de su hoja; lo que sale por la pared, aparte
    for ref, h in PIEZAS_HOJA.items():
        p = piezas[ref]
        x0, y0, x1, y1 = p['cuerpo']
        l, _ = lado(p, W, H)
        if 'boton' in h:
            a, zc, alto = h['boton']
            # el cuerpo, hasta el canto; el botón, de ahí hacia fuera
            if l == 'detras':
                cx = (x0 + x1) / 2
                sol = [caja_xy(x0, 0, x1, y1, T, T + h['alto']), caja_xy(cx - a / 2, y0, cx + a / 2, 0, T + zc - alto / 2, T + zc + alto / 2)]
            else:
                cx = (x0 + x1) / 2
                sol = [caja_xy(x0, y0, x1, H, T, T + h['alto']), caja_xy(cx - a / 2, H, cx + a / 2, y1, T + zc - alto / 2, T + zc + alto / 2)]
        elif 'redonda' in h:
            # el cuerpo, hasta el canto; el morro, un cilindro de ahí hacia fuera
            dia, zc = h['redonda']
            cx = (x0 + x1) / 2
            ya, yb = (y0, 0) if l == 'detras' else (H, y1)
            sol = [caja_xy(x0, max(y0, 0), x1, min(y1, H), T, T + h['alto']),
                   Pos(cx, -(ya + yb) / 2, T + zc) * Rot(90, 0, 0) * Cylinder(dia / 2, abs(yb - ya))]
        else:
            sol = [caja_xy(x0, y0, x1, y1, T, T + h['alto'])]
        modelos[ref] = sol

    sin_modelo = [r_ for r_ in SIN_MODELO if r_ not in modelos]
    for ref in sin_modelo:
        # el cuerpo, hasta la cara de dentro de la pared; lo que la cruza, del tamaño de su boca
        x0, y0, x1, y1, za, zb = SIN_MODELO[ref]['caja']
        cx0, cy0, cx1, cy1 = max(x0, -HOLGURA), max(y0, -HOLGURA), min(x1, W + HOLGURA), min(y1, H + HOLGURA)
        sol = [caja_xy(cx0, cy0, cx1, cy1, T + za, T + zb)]
        if 'boca' in SIN_MODELO[ref]:
            b0, b1, ba, bb_ = SIN_MODELO[ref]['boca']
            l, _ = lado(piezas[ref], W, H)
            fuera = {'detras': (b0, y0, b1, cy0), 'delante': (b0, cy1, b1, y1),
                     'izquierda': (x0, b0, cx0, b1), 'derecha': (cx1, b0, x1, b1)}[l]
            sol.append(caja_xy(*fuera, T + ba, T + bb_))
        modelos[ref] = sol
    if sin_modelo:
        print('sin modelo (una caja de sus medidas):', ' '.join(sin_modelo))

    if zocalo:
        # las dos Pico en zócalos: su placa y lo de encima, una caja sobre su sitio
        sube, encima = PICO_ZOCALO
        for u in ('U1', 'U2'):
            x0, y0, x1, y1 = piezas[u]['cuerpo']
            modelos[f'{u} (en zócalo)'] = [caja_xy(x0, y0, x1, y1, T + sube, T + sube + encima)]
    else:
        # a ras: el BOOTSEL, más alto que el modelo de la Pico (una caja de su alto medido sobre su sitio)
        for u in ('U1', 'U2'):
            x0, y0, x1, y1 = piezas[u]['cuerpo']
            modelos[f'{u} (a ras)'] = [caja_xy(x0, y0, x1, y1, T, T + PICO_ALTO)]
    alto_max = max(s.bounding_box().max.Z for ss in modelos.values() for s in ss)
    z_suelo = -BAJO                                            # la cara de arriba del suelo
    z0 = z_suelo - SUELO
    # La cara de arriba de la tapa, un plano que sube CUNA de delante (Yf) a detrás (Yb); el techo, TECHO por
    # debajo. Su altura delante, la justa para que cada pieza tenga AIRE encima donde el techo está más bajo
    Yf, Yb = -(H + SALIDA), SALIDA
    k = CUNA / (Yb - Yf)
    necesita = 0.0
    for ss in modelos.values():
        for s_ in ss:
            bb = s_.bounding_box()
            y_min = max(bb.min.Y, -(H + HOLGURA))
            necesita = max(necesita, bb.max.Z + AIRE - k * (y_min - Yf))
    zt_f = math.ceil(necesita * 10) / 10                       # el techo, delante (por dentro)
    z1_f = zt_f + TECHO                                        # la cara de arriba, delante
    z1 = z1_f + CUNA                                           # la cara de arriba, detrás (lo más alto)

    def bajo(zf):
        """Todo lo que queda por debajo del plano de la cara de arriba, bajado a zf (en el canto de delante)."""
        return Pos(W / 2, Yf, zf) * Rot(math.degrees(math.atan(k)), 0, 0) * Pos(0, 0, -500) * Box(2000, 2000, 1000)

    def capa(za, zb):
        """La capa entre dos planos paralelos a la cara de arriba (za < zb, alturas en el canto de delante)."""
        return bajo(zb) - bajo(za)

    # ---- La caja entera, y la base y la tapa (el corte, en la cara de arriba de la placa)
    def redondeado(ancho, alto, radio, za, zb):
        return Pos(W / 2, -H / 2, za) * extrude(RectangleRounded(ancho, alto, radio), amount=zb - za)

    def anillo(o_dentro, o_fuera, za, zb):
        return (redondeado(W + 2 * o_fuera, H + 2 * o_fuera, R + o_fuera, za, zb)
                - redondeado(W + 2 * o_dentro, H + 2 * o_dentro, R + o_dentro, za, zb))

    fuera = redondeado(W + 2 * SALIDA, H + 2 * SALIDA, R + SALIDA, z0, z1 + 2) & bajo(z1_f)
    dentro = redondeado(W + 2 * HOLGURA, H + 2 * HOLGURA, R + HOLGURA, z_suelo, z1 + 2) & bajo(zt_f)
    if BISEL:
        fuera -= Pos(W / 2, Yf, z1_f) * Rot(45, 0, 0) * Box(2000, BISEL * math.sqrt(2), BISEL * math.sqrt(2))
    if BISEL_BASE:
        fuera -= Pos(W / 2, Yf, z0) * Rot(45, 0, 0) * Box(2000, BISEL_BASE * math.sqrt(2), BISEL_BASE * math.sqrt(2))
    corte = T
    base = (fuera - dentro) & caja_xy(-10, -10, W + 10, H + 10, z0 - 1, corte)
    tapa = (fuera - dentro) & caja_xy(-10, -10, W + 10, H + 10, corte, z1 + 3)
    if LABIO:
        grueso, alto_l, ajuste = LABIO
        base += anillo(HOLGURA, HOLGURA + grueso, corte, corte + alto_l)
        tapa -= anillo(HOLGURA - 0.01, HOLGURA + grueso + ajuste, corte - 0.01, corte + alto_l + ajuste)

    # ---- Las columnas y los tornillos
    for t in d['taladros']:
        x, y = t['x'], -t['y']
        base += Pos(x, y, (z_suelo + 0) / 2) * Cylinder(COLUMNA / 2, -z_suelo)
        base -= Pos(x, y, (z0 + 0) / 2) * Cylinder(PASO / 2, -z0 + 0.01)
        base -= Pos(x, y, z0 + CABEZA[1] / 2) * Cylinder(CABEZA[0] / 2, CABEZA[1])
        tapa += (Pos(x, y, (T + z1 + 2) / 2) * Cylinder(COLUMNA / 2, z1 + 2 - T)) & bajo(zt_f + 0.5)
        d_guia, hondo = INSERTO if INSERTO else (GUIA, 8.0)
        tapa -= Pos(x, y, T + hondo / 2) * Cylinder(d_guia / 2, hondo)

    def grabar(pts, hondo):
        """Un polígono (en la placa: y hacia delante), grabado `hondo` en la cara de arriba de la tapa."""
        q = [(x, -y) for x, y in pts]
        if sum(a_[0] * b_[1] - b_[0] * a_[1] for a_, b_ in zip(q, q[1:] + q[:1])) < 0:
            q.reverse()            # (en sentido horario, el sólido sale del revés y la tapa no se graba)
        prisma = Pos(0, 0, z0 - 1) * extrude(Polygon(*q, align=None), amount=z1 + 5 - z0)
        return prisma & capa(z1_f - hondo, z1_f + 0.5)

    # ---- El logotipo, grabado en el techo (y el techo, más grueso por dentro debajo)
    polis, (lx0, ly0, lx1, ly1) = logotipo()
    esc = LOGO_ANCHO / (lx1 - lx0)
    cx, cy = LOGO_CENTRO if LOGO_CENTRO else (W / 2, H / 2)
    mx, my = (lx0 + lx1) / 2, (ly0 + ly1) / 2
    alto_logo = (ly1 - ly0) * esc
    refuerzo = caja_xy(cx - LOGO_ANCHO / 2 - 2, cy - alto_logo / 2 - 2, cx + LOGO_ANCHO / 2 + 2, cy + alto_logo / 2 + 2,
                       z0, z1 + 5)
    tapa += refuerzo & capa(zt_f - LOGO_REFUERZO, zt_f + 0.01)
    for q in polis:
        tapa -= grabar([(cx + (u - mx) * esc, cy + (v - my) * esc) for u, v in q], LOGO_HONDO)

    # ---- La franja de detrás y las bandas de los lados (en la tapa)
    if FRANJA_DETRAS:
        f = FRANJA_DETRAS
        y_ = -SALIDA + f['desde']
        tapa -= grabar([(f['margen'] - SALIDA, y_), (W + SALIDA - f['margen'], y_),
                        (W + SALIDA - f['margen'], y_ + f['ancho']), (f['margen'] - SALIDA, y_ + f['ancho'])],
                       f['hondo'])
    if BANDAS:
        e = BANDAS
        y_ = e['desde']
        while y_ + e['ancho'] <= e['hasta']:
            for x0_ in (e['margen'] - SALIDA, W + SALIDA - e['margen'] - e['lado']):
                tapa -= grabar([(x0_, y_), (x0_ + e['lado'], y_), (x0_ + e['lado'], y_ + e['ancho']),
                                (x0_, y_ + e['ancho'])], e['hondo'])
            y_ += e['paso']

    # ---- Los dientes: muescas en el canto de arriba de detrás (tapa) y en el de abajo de delante (base), en lo
    # recto de cada canto (no en las esquinas redondeadas)
    if DIENTES:
        dt = DIENTES
        x_ = -SALIDA + R + SALIDA + dt['paso'] / 2
        detras, delante = [], []
        while x_ + dt['ancho'] < W + SALIDA - (R + SALIDA):
            detras.append(Pos(x_ + dt['ancho'] / 2, Yb - dt['hondo'] / 2 + 0.5, z1 - dt['alto'] / 2 + 1)
                          * Box(dt['ancho'], dt['hondo'] + 1, dt['alto'] + 2))
            delante.append(Pos(x_ + dt['ancho'] / 2, Yf + dt['hondo'] / 2 - 0.5, z0 + dt['alto'] / 2 - 1)
                           * Box(dt['ancho'], dt['hondo'] + 1, dt['alto'] + 2))
            x_ += dt['paso']
        tapa -= Compound(detras)
        base -= Compound(delante)

    # ---- Las bocas
    informe = []
    for ref, sol in sorted(modelos.items()):
        if ref not in piezas:
            continue
        p = piezas[ref]
        if not p['cuerpo']:
            continue
        l, sale = lado(p, W, H)
        if sale < -0.6 and ref not in BOCAS:
            continue                                  # no llega al borde
        # el trozo de la pared (de su cara de dentro a la de fuera), en coordenadas de la placa
        if l == 'detras':
            losa = caja_xy(-5, -SALIDA, W + 5, -HOLGURA + 0.01, z0, z1)
        elif l == 'delante':
            losa = caja_xy(-5, H + HOLGURA - 0.01, W + 5, H + SALIDA, z0, z1)
        elif l == 'izquierda':
            losa = caja_xy(-SALIDA, -5, -HOLGURA + 0.01, H + 5, z0, z1)
        else:
            losa = caja_xy(W + HOLGURA - 0.01, -5, W + SALIDA, H + 5, z0, z1)
        tipo = BOCAS.get(ref, 'silueta')
        if tipo in ('tapon', 'tarjeta'):
            # el USB-C y la microSD no llegan a la pared: su cara del borde (el último medio milímetro de su modelo;
            # la capa Fab de la microSD dibuja también la tarjeta puesta)
            mb = Compound(sol).bounding_box()
            borde = {'detras': Pos(mb.center().X, mb.max.Y - 0.25, mb.center().Z) * Box(mb.size.X + 1, 0.5, mb.size.Z + 1),
                     'delante': Pos(mb.center().X, mb.min.Y + 0.25, mb.center().Z) * Box(mb.size.X + 1, 0.5, mb.size.Z + 1),
                     'izquierda': Pos(mb.min.X + 0.25, mb.center().Y, mb.center().Z) * Box(0.5, mb.size.Y + 1, mb.size.Z + 1),
                     'derecha': Pos(mb.max.X - 0.25, mb.center().Y, mb.center().Z) * Box(0.5, mb.size.Y + 1, mb.size.Z + 1)}[l]
            trozo = [s & borde for s in sol]
        else:
            trozo = [s & losa for s in sol]
        trozo = [t for t in trozo if t is not None and t.volume > 1e-6]
        if not trozo:
            continue
        bb = Compound(trozo).bounding_box()
        # a lo largo de la pared (u) y en alto (z)
        if l in ('detras', 'delante'):
            u0, u1 = bb.min.X, bb.max.X
        else:
            u0, u1 = bb.min.Y, bb.max.Y
        v0, v1 = bb.min.Z, bb.max.Z
        if ref in sin_modelo and 'boca' in SIN_MODELO[ref]:
            b0, b1, za, zb = SIN_MODELO[ref]['boca']
            u0, u1 = (b0, b1) if l in ('detras', 'delante') else (-b1, -b0)
            v0, v1 = T + za, T + zb
        uc, vc = (u0 + u1) / 2, (v0 + v1) / 2
        if tipo == 'redonda':
            if ref in PIEZAS_HOJA and 'redonda' in PIEZAS_HOJA[ref]:
                dia, zc = PIEZAS_HOJA[ref]['redonda']
                vc = T + zc
            else:
                dia = max(u1 - u0, v1 - v0)
            ancho, alto = dia + 2 * HOLGURA, dia + 2 * HOLGURA
        elif tipo == 'tapon':
            ancho, alto = TAPON_USBC
            vc = T + PIEZAS_HOJA[ref]['boca']
        elif tipo == 'dupont':
            ancho = DUPONT[0] + 2 * HOLGURA
            abajo_, arriba_ = T + J5_PINES[0] - DUPONT[1] / 2 - HOLGURA, T + J5_PINES[1] + DUPONT[1] / 2 + HOLGURA
            vc, alto = (abajo_ + arriba_) / 2, arriba_ - abajo_
        else:
            ancho, alto = (u1 - u0) + 2 * HOLGURA, (v1 - v0) + 2 * HOLGURA
        abajo, arriba = vc - alto / 2, vc + alto / 2
        muesca = abajo - corte < PUENTE
        if muesca:
            abajo = min(abajo, corte - 0.4)          # hasta el corte, y un poco de la base (las tolerancias)
        # el hueco, a través de la pared (de dentro del hueco entre la pared y la placa a fuera)
        if l in ('detras', 'delante'):
            ys = (-SALIDA - 1, -HOLGURA + 0.5) if l == 'detras' else (H + HOLGURA - 0.5, H + SALIDA + 1)
            rect = lambda za, zb: caja_xy(uc - ancho / 2, ys[0], uc + ancho / 2, ys[1], za, zb)
            eje = Pos(uc, -(ys[0] + ys[1]) / 2, vc) * Rot(90, 0, 0)
        else:
            xs = (-SALIDA - 1, -HOLGURA + 0.5) if l == 'izquierda' else (W + HOLGURA - 0.5, W + SALIDA + 1)
            rect = lambda za, zb: caja_xy(xs[0], -uc - ancho / 2, xs[1], -uc + ancho / 2, za, zb)
            eje = Pos((xs[0] + xs[1]) / 2, uc, vc) * Rot(0, 90, 0)
        if tipo == 'redonda':
            hueco = eje * Cylinder(ancho / 2, SALIDA + 2)
            if muesca:
                hueco += rect(abajo, vc)          # la muesca, del círculo al corte
        else:
            hueco = rect(abajo, arriba)
        extra = ''
        if tipo == 'tarjeta' and REBAJE_TARJETA:
            # el rebaje: un elipsoide centrado en la boca que entra `hondo` en la cara de fuera (la microSD va en
            # el lado derecho)
            ra, rz, hondo = REBAJE_TARJETA
            r = ((ra / 2) ** 2 + hondo ** 2) / (2 * hondo)           # la esfera que corta una cuerda `ra` a `hondo`
            e = SALIDA + r - hondo                                   # su centro, desde el canto de la placa
            centro = {'detras': (uc, e), 'delante': (uc, -(H + e)), 'izquierda': (-e, uc), 'derecha': (W + e, uc)}[l]
            hueco += Pos(*centro, vc) * scale(Sphere(r), by=(1, 1, rz / ra))
            extra = f'; rebaje para el dedo de {ra:.0f} x {rz:.0f} mm, {hondo:.1f} de hondo'
        base -= hueco
        tapa -= hueco
        informe.append(f'{ref:5} {l:9} {tipo:8} {ancho:5.2f} x {alto:5.2f} mm, de z {abajo - T:+.2f} a {arriba - T:+.2f} '
                       f'sobre la placa' + (' (muesca desde el corte)' if muesca else '') + extra)

    # ---- Lo que la caja toca de la placa y sus piezas
    choques = []
    for nombre_, sol in [('placa', [s for s in cuerpo_placa.solids()])] + sorted(modelos.items()):
        v = 0.0
        for s in sol:
            for parte in (base, tapa):
                try:
                    i = parte & s
                    v += i.volume if i is not None else 0
                except Exception:
                    pass
        if v > 1e-3:
            choques.append(f'{nombre_} {v:.3f} mm3')

    print(f'caja: {W + 2 * SALIDA:.1f} x {H + 2 * SALIDA:.1f} mm, de {z1_f - z0:.1f} de alto delante a {z1 - z0:.1f} '
          f'detrás (base {corte - z0:.1f}); la pieza más alta, a {alto_max - T:.2f} sobre la placa')
    print('bocas:')
    for i in informe:
        print('   ', i)
    print(f'logotipo: {LOGO_ANCHO:.0f} x {alto_logo:.1f} mm, grabado {LOGO_HONDO} mm, en ({cx:.1f}, {cy:.1f}); '
          f'el hueco más fino, {LOGO_HUECO * esc:.2f} mm')
    print('choques:', ', '.join(choques) or '-')
    # cada pieza, un sólido cerrado y válido (lo que JLC3DP puede imprimir)
    for n_, parte in (('base', base), ('tapa', tapa)):
        print(f'{n_}: {len(parte.solids())} sólido(s), {"válida" if parte.is_valid else "NO VÁLIDA"}, '
              f'{parte.volume / 1000:.1f} cm3')

    if zocalo:                   # solo la tapa (la base es la misma)
        export_step(tapa, os.path.join(salida, 'zxv-caja-tapa-zocalo.step'))
        export_stl(tapa, os.path.join(salida, 'zxv-caja-tapa-zocalo.stl'))
        return
    export_step(base, os.path.join(salida, 'zxv-caja-base.step'))
    export_step(tapa, os.path.join(salida, 'zxv-caja-tapa.step'))
    export_stl(base, os.path.join(salida, 'zxv-caja-base.stl'))
    export_stl(tapa, os.path.join(salida, 'zxv-caja-tapa.stl'))
    # (sin las cajas del alto de las Pico a ras: solo cuentan para el techo y los choques)
    dibujo = [s for r_, ss in modelos.items() if not r_.endswith('(a ras)') for s in ss]
    todo = Compound([base, tapa, cuerpo_placa] + dibujo)
    export_step(todo, os.path.join(aux, 'zxv-caja-montada.step'))
    # para las vistas (caja_vista.py): la placa y sus piezas (con las correcciones de aquí), en STL
    export_stl(Compound([s for s in cuerpo_placa.solids()]), os.path.join(aux, 'zxv-placa.stl'))
    export_stl(Compound(dibujo), os.path.join(aux, 'zxv-piezas.stl'),
               tolerance=0.05)

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], len(sys.argv) > 5 and sys.argv[5] == 'zocalo')
