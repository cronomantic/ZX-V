"""Lo que el DRC no mira de la placa de la revisión 2 (Python de KiCad; no cambia nada):

    revisar.py placa.kicad_pcb

1. Tramos fuera de 0, 45 o 90 grados: el enrutador de KiCad no los haría (los arcos de las ondas de los
   pares, aparte). Separa los fijos (pairs.py) de los de Freerouting.
2. Referencias que no están junto a su pieza: la pieza más cercana a su texto (por el borde de sus pads,
   en la misma cara) no es la suya, o está a más de LEJOS mm. Las de piezas grandes (la pila, las Pico)
   salen siempre: mirarlas con la imagen.
3. Vías que tocan un texto de serigrafía: sus trazos, no su caja (que lleva el hueco de los rasgos que bajan),
   a menos de TOCA mm.
4. La caja (impresa en 3D, su cara de fuera a SALIDA mm del canto, place.py): cuánto sale cada pieza del
   borde (su cuerpo, la capa Fab, o su patio si no la dibuja) y si llega a lo que pide (CAJA): las bocas de
   los conectores, a la cara de fuera; los LED, 1 mm más; los mandos, por fuera. Y sus pads, a CANTO mm o
   más del canto.

Al final, un resumen. Sale con 1 si hay tramos fuera de ángulo, referencias junto a otra pieza más
cerca que la suya (por más de EMPATE mm) o una pieza del borde que no llega a la caja. Pasarlo antes de enseñar una placa, con el DRC.
"""
import math
import sys

import pcbnew

LEJOS = 3.0          # mm del texto a los pads de su pieza
EMPATE = 0.25        # mm: otra pieza a menos de esto de diferencia, es un empate (el texto, entre las dos)
ANGULO = 0.5         # grados de tolerancia
TOCA = 0.05          # mm de una vía a los trazos de un texto
SALIDA = 2.5         # la cara de fuera de la caja, desde el canto (place.py)
CANTO = 0.3          # mm de un pad al canto (JLCPCB)
CAPAS = {'F.Fab': pcbnew.F_Fab, 'F.CrtYd': pcbnew.F_CrtYd}
# ref: (capa del cuerpo, cuánto tiene que salir como mínimo, máximo), en mm desde el canto. Las bocas, a la
# cara de fuera (menos 0,1 de lo que redondea el patio); el USB-C (J1) no llega (dev/revision-placa-v2.md §15):
# la caja le deja una boca del tamaño del enchufe
CAJA = {
    'J4': ('F.CrtYd', SALIDA - 0.1, SALIDA + 0.5), 'J9': ('F.CrtYd', SALIDA - 0.1, SALIDA + 0.5),
    'J10': ('F.CrtYd', SALIDA - 0.1, SALIDA + 0.5), 'J11': ('F.CrtYd', SALIDA - 0.1, SALIDA + 0.5),
    'J7': ('F.CrtYd', SALIDA - 0.1, SALIDA + 0.5), 'J8': ('F.Fab', SALIDA - 0.1, SALIDA + 0.5),
    'LED1': ('F.Fab', SALIDA + 0.9, SALIDA + 1.5), 'LED2': ('F.Fab', SALIDA + 0.9, SALIDA + 1.5),
    'LED3': ('F.Fab', SALIDA + 0.9, SALIDA + 1.5),
    'SW1': ('F.Fab', SALIDA + 0.5, 99), 'SW2': ('F.Fab', SALIDA + 0.5, 99), 'SW3': ('F.Fab', SALIDA + 0.5, 99),
    'J3': ('F.CrtYd', -0.2, 0.5),                    # la microSD, a ras: la tarjeta asoma
    'J5': ('F.Fab', SALIDA - 0.7, SALIDA),           # la UART: la punta de los pines, dentro de su ranura
    'J1': ('F.Fab', -0.6, 99),                       # el USB-C: no llega (la caja le deja la boca)
}
X0, Y0 = 100.0, 50.0
mm = pcbnew.ToMM


def xy(p):
    return f'({mm(p.x) - X0:.2f}, {mm(p.y) - Y0:.2f})'


def angulos(b):
    malos = []
    for t in b.GetTracks():
        if isinstance(t, (pcbnew.PCB_VIA, pcbnew.PCB_ARC)):
            continue
        dx, dy = mm(t.GetEnd().x - t.GetStart().x), mm(t.GetEnd().y - t.GetStart().y)
        if math.hypot(dx, dy) < 0.005:
            continue
        a = math.degrees(math.atan2(dy, dx)) % 45
        if min(a, 45 - a) > ANGULO:
            malos.append(t)
    fijos = [t for t in malos if t.IsLocked()]
    print(f'1. tramos fuera de 0/45/90°: {len(fijos)} fijos, {len(malos) - len(fijos)} de Freerouting')
    for t in malos:
        print(f'     {"fijo" if t.IsLocked() else "FR  "} {t.GetNetname()}: {xy(t.GetStart())} → {xy(t.GetEnd())}')
    return len(malos)


def dist_pads(fp, x, y):
    d = 1e9
    for pd in fp.Pads():
        bb = pd.GetBoundingBox()
        dx = max(mm(bb.GetX()) - x, 0, x - mm(bb.GetRight()))
        dy = max(mm(bb.GetY()) - y, 0, y - mm(bb.GetBottom()))
        d = min(d, math.hypot(dx, dy))
    return d


def referencias(b):
    fps = [f for f in b.GetFootprints() if f.Pads()]
    malas, lejos = [], []
    for fp in fps:
        r = fp.Reference()
        if not r.IsVisible() or r.GetLayer() not in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            continue
        c = r.GetBoundingBox().GetCenter()
        x, y = mm(c.x), mm(c.y)
        mio = dist_pads(fp, x, y)
        otro = min(((dist_pads(f, x, y), f.GetReference()) for f in fps if f is not fp and f.GetSide() == fp.GetSide()),
                   default=(1e9, ''))
        linea = f'{fp.GetReference():6} en ({x - X0:.1f}, {y - Y0:.1f}): a {mio:.1f} mm de la suya, {otro[1]} a {otro[0]:.1f}'
        if otro[0] < mio - EMPATE:
            malas.append(linea)
        elif mio > LEJOS:
            lejos.append(linea)
    print(f'2. referencias junto a otra pieza: {len(malas)}; lejos de la suya (mirar): {len(lejos)}')
    for linea in malas:
        print('     MAL   ' + linea)
    for linea in lejos:
        print('     lejos ' + linea)
    return len(malas)


def vias_en_textos(b):
    textos = []
    for fp in b.GetFootprints():
        for t in [fp.Reference()] + [g for g in fp.GraphicalItems() if isinstance(g, pcbnew.PCB_TEXT)]:
            if t.IsVisible() and t.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
                textos.append((t.GetShownText(False), t.GetEffectiveTextShape()))
    for t in b.GetDrawings():
        if isinstance(t, pcbnew.PCB_TEXT) and t.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            textos.append((t.GetShownText(False), t.GetEffectiveTextShape()))
    toca = []
    for v in b.GetTracks():
        if isinstance(v, pcbnew.PCB_VIA):
            forma = v.GetEffectiveShape(pcbnew.F_Cu)
            for s, trazos in textos:
                if trazos.Collide(forma, pcbnew.FromMM(TOCA)):
                    toca.append(f'«{s}»: vía {"fija" if v.IsLocked() else "de Freerouting"} de {v.GetNetname()} en {xy(v.GetPosition())}')
    print(f'3. vías que tocan un texto: {len(toca)}')
    for linea in toca:
        print('     ' + linea)
    return len(toca)


def caja(b):
    e = b.GetBoardEdgesBoundingBox()
    ancho = b.GetDesignSettings().GetLineThickness(pcbnew.Edge_Cuts) / 2
    L, T, R, B = mm(e.GetLeft() + ancho), mm(e.GetTop() + ancho), mm(e.GetRight() - ancho), mm(e.GetBottom() - ancho)
    malas = []
    print(f'4. la caja (su cara de fuera a {SALIDA} mm del canto):')
    for fp in sorted(b.GetFootprints(), key=lambda f: f.GetReference()):
        ref = fp.GetReference()
        if ref not in CAJA:
            continue
        capa, minimo, maximo = CAJA[ref]
        cuerpo = [g.GetBoundingBox() for g in fp.GraphicalItems() if g.GetLayer() == CAPAS[capa]
                  and not isinstance(g, pcbnew.PCB_TEXT)]
        x0 = min(mm(c.GetLeft()) for c in cuerpo); x1 = max(mm(c.GetRight()) for c in cuerpo)
        y0 = min(mm(c.GetTop()) for c in cuerpo); y1 = max(mm(c.GetBottom()) for c in cuerpo)
        sale = {'detrás': T - y0, 'delante': y1 - B, 'izquierda': L - x0, 'derecha': x1 - R}
        lado = max(sale, key=sale.get)
        pads = [p.GetBoundingBox() for p in fp.Pads()]
        canto = min(min(mm(p.GetLeft()) - L, R - mm(p.GetRight()), mm(p.GetTop()) - T, B - mm(p.GetBottom()))
                    for p in pads)
        bien = minimo <= sale[lado] <= maximo and canto >= CANTO - 0.005
        print(f'     {ref:5} {lado:9} {sale[lado]:+5.2f} mm (pide {minimo:+.2f} a {maximo:+.2f}); '
              f'pads a {canto:.2f} del canto  {"bien" if bien else "MAL"}')
        if not bien:
            malas.append(ref)
    return len(malas)


def main(pcbfile):
    b = pcbnew.LoadBoard(pcbfile)
    a = angulos(b)
    r = referencias(b)
    v = vias_en_textos(b)
    c = caja(b)
    arcos = sum(1 for t in b.GetTracks() if isinstance(t, pcbnew.PCB_ARC))
    print(f'resumen: {a} tramos fuera de ángulo, {r} referencias junto a otra pieza, {v} vías en textos, '
          f'{c} piezas del borde que no llegan a la caja, {arcos} arcos')
    return 1 if a or r or c else 0


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    sys.exit(main(sys.argv[1]))
