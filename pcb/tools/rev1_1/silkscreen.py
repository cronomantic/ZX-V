"""silkscreen.py - La serigrafía de la placa de ZX-V (revisión 1.1), con el Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/silkscreen.py pcb/ZX-V/ZX-V_v1.1/ZX-V_v1.1.kicad_pcb

- Los textos propios (TEXTOS): qué es cada Pico, los conectores, los mandos y
  los LED, los pines de las tiras, el autor y la versión; y el logotipo
  (LOGO, LOGOS), delante y detrás. Se rehacen cada vez.
- Las referencias de las piezas, de 0,8 mm, en el primer hueco alrededor de
  cada pieza que no pise un pad, un taladro, la serigrafía de otra pieza,
  otro texto o el borde. Si no cabe en ningún sitio, la referencia pasa a la
  capa de montaje (F.Fab) y se dice.
- La serigrafía de las huellas que sale del canto (los conectores y los LED
  asoman por la caja: place.py), recortada a CANTO mm de él; lo que queda
  entero fuera, quitado. JLCPCB la recortaría igual; así el DRC no avisa.

Después de place.py, que mueve las piezas.
"""
import math
import sys

import pcbnew

X0, Y0 = 100.0, 50.0            # la esquina trasera izquierda (la de place.py)
W, H = 100.0, 100.0
F, B = pcbnew.F_SilkS, pcbnew.B_SilkS
MM = pcbnew.FromMM

# (texto, x, y, altura, ángulo, capa). Placa de la revisión 1.1 (100 x 100, la de place.py), en inglés
TEXTOS = [
    # El proyecto, a la izquierda, entre la alimentación y C22, junto al logotipo
    ('Cronomantic · v1.1 · 2026', 13.0, 50.0, 0.9, 90, F),
    # Qué es cada Pico, delante de cada una
    ('ULA', 34.0, 80.6, 2.0, 0, F),
    ('video & sound', 33.0, 83.6, 1.0, 0, F),
    ('CPU', 66.0, 82.0, 2.0, 0, F),
    ('BASIC & programs', 66.0, 85.0, 1.0, 0, F),
    # Conectores
    ('5 V', 17.5, 8.3, 1.0, 0, F),
    ('HDMI', 23.0, 9.0, 1.2, 0, F),
    ('AUDIO', 77.6, 2.0, 1.0, 0, F),               # a la derecha del jack, junto al borde
    ('USB', 50.0, 77.0, 1.2, 0, F),
    ('microSD', 91.0, 76.0, 1.0, 0, F),
    ('MODE', 50.6, 7.6, 0.8, 0, F),               # el botón de detrás
    # Delante: el encendido (la palanca a la derecha es ON) y su LED; el reinicio y los LED de actividad
    ('OFF', 10.8, 94.6, 0.8, 0, F),
    ('ON', 15.6, 94.6, 0.8, 0, F),
    ('POWER', 21.77, 93.8, 0.8, 0, F),
    ('RESET', 76.8, 93.0, 0.8, 0, F),
    ('SD', 84.37, 93.8, 0.8, 0, F),
    ('LINK', 89.47, 93.8, 0.8, 0, F),
    # J5 (UART, acodada, en el borde de atrás): el nombre de cada pin, delante de sus taladros
    ('UART', 52.0, 10.2, 0.8, 0, F),
    ('GND', 54.99, 10.2, 0.8, 0, F), ('TX', 57.53, 10.2, 0.8, 0, F), ('RX', 60.07, 10.2, 0.8, 0, F),
    # J6 (I2C, sin montar): encima de la suya
    ('I2C', 83.6, 20.8, 0.8, 0, F),
    ('3V3', 86.5, 18.9, 0.8, 0, F), ('GND', 89.04, 18.9, 0.8, 0, F),
    ('SDA', 91.58, 18.9, 0.8, 0, F), ('SCL', 94.12, 18.9, 0.8, 0, F),
    # Dónde va el número de pedido del fabricante, debajo de cada Pico (queda tapado): la marca de
    # JLCPCB y la de PCBWay (al pedir, «especificar posición»; si no, lo ponen donde quieren)
    ('JLCJLCJLCJLC', 64.0, 57.5, 1.0, 0, F),
    ('WayWayWay', 34.0, 56.0, 1.0, 0, F),
    # Detrás (con el logotipo encima)
    ('v1.1 · 2026 · Cronomantic', 30.0, 90.0, 1.0, 0, B),
    # la web del proyecto, que lleva al fuente (CERN-OHL-W 4.1: quien la fabrique lo deja a la vista; pcb/NOTICE)
    ('zx-v.org', 30.0, 92.2, 1.0, 0, B),
]
LOGO = [
    [(0, 0), (44, 0), (44, 11), (15, 49), (44, 49), (44, 60), (0, 60), (0, 49), (29, 11), (0, 11)],
    [(56, 0), (69, 0), (78, 20), (87, 0), (100, 0), (85, 30), (100, 60), (87, 60), (78, 40), (69, 60), (56, 60),
     (71, 30)],
    [(120, 25), (148, 25), (148, 36), (120, 36)],
    [(168, 0), (181, 0), (190, 44), (199, 0), (212, 0), (197, 60), (183, 60)],
] + [[(x0, 72), (x1, 72), (x1, 81), (x0, 81)] for x0, x1 in ((0, 51), (55, 104), (108, 157), (161, 212))]
# (ancho en mm, x, y del centro, ángulo, capa): delante, en vertical junto a la pila (se lee de abajo arriba);
# detrás, en horizontal
LOGOS = [(14.0, 7.5, 50.0, 90, F), (20.0, 30.0, 84.0, 0, B)]
# Referencias en un sitio fijo (x, y, ángulo), donde el reparto automático las dejaría ambiguas
REF_FIJAS = {
    # el filtro del audio: cada una encima de su pieza
    **{r: (x, y - 1.25, 0) for r, x, y in (
        ('R33', 47.9, 12.6), ('R34', 51.7, 12.6), ('C11', 55.5, 12.6), ('R35', 59.3, 12.6),
        ('C9', 47.9, 16.6), ('C10', 51.7, 16.6), ('R36', 55.5, 16.6), ('R37', 59.3, 16.6),
        ('C12', 47.9, 20.6), ('C13', 51.7, 20.6), ('C14', 55.5, 20.6), ('R38', 59.3, 20.6))},
    # las del microSD (una columna a 3 mm, sin sitio a los lados): cada una justo debajo de la suya
    # (debajo: ahí pairs.py no deja poner vías, SIN_VIAS; si aun así hay una, encima)
    **{r: [(80.0, y + 1.45, 0), (80.0, y - 1.45, 0)] for r, y in (('R3', 56.5), ('R4', 59.9), ('R5', 63.3),
                                                                ('R6', 66.7), ('R7', 70.1), ('C4', 76.9))},
    'R35': (62.45, 12.6, 0), 'R38': (62.45, 20.6, 0),   # a la derecha (encima, una vía del audio)
    'C3': (83.4, 74.4, 0),                         # a la derecha, abajo (debajo y al lado, vías)
    'R10': (48.0, 51.05, 0),                       # encima (debajo, R16)
    'R12': (48.0, 45.95, 0),                       # encima (a los lados, los pines de la ULA y la otra columna)
    'R13': [(52.0, 46.35, 0), (53.6, 46.35, 0), (50.4, 46.35, 0)],   # debajo (encima, R17)
    'SW2': (50.6, 8.8, 0),                         # debajo de su rótulo, MODE
    'SW3': (13.2, 93.4, 0),                        # encima de OFF/ON (a la izquierda está el taladro)
}
# Referencias solo en la capa de montaje (F.Fab, la que la huella dibuja en el cuerpo): los LED, que ya llevan encima
# su rótulo (POWER, SD, LINK) y no tienen al lado sitio para la suya sin confundirla con la de otra pieza; J3 (el
# microSD: lo de al lado es la fila de sus resistencias)
REF_FAB = {'LED1', 'LED2', 'LED3', 'J3', 'J5'}   # J5: su rótulo, UART, y el de cada pin la dicen
REF = 0.8           # altura de las referencias
EMPATE = 0.25       # mm: otra pieza más cerca que la suya por menos de esto, vale (el texto, entre las dos)
SEP = 0.2           # holgura alrededor de cada cosa
CANTO = 0.3         # la serigrafía de las huellas, a esto del canto o más (la de J1 está justo ahí)


def recortar(b):
    """La serigrafía de las huellas, dentro del canto: cada línea, recortada a la placa (menos CANTO)."""
    x0, y0, x1, y1 = X0 + CANTO, Y0 + CANTO, X0 + W - CANTO, Y0 + H - CANTO
    cortadas, quitadas, fuera = set(), set(), []
    # Los rectángulos que salen del canto (los pines de J5, la tira acodada), a sus cuatro lados
    rects = []
    for fp in b.GetFootprints():
        for g in fp.GraphicalItems():
            if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayer() in (F, B) and g.GetShape() == pcbnew.SHAPE_T_RECT:
                bb = g.GetBoundingBox()
                if (pcbnew.ToMM(bb.GetLeft()) < x0 or pcbnew.ToMM(bb.GetRight()) > x1 or
                        pcbnew.ToMM(bb.GetTop()) < y0 or pcbnew.ToMM(bb.GetBottom()) > y1):
                    rects.append((fp, g))
    for fp, g in rects:
        esq = [pcbnew.VECTOR2I(int(c.x), int(c.y)) for c in g.GetRectCorners()]
        for a, c in zip(esq, esq[1:] + esq[:1]):
            s = pcbnew.PCB_SHAPE(fp)
            s.SetShape(pcbnew.SHAPE_T_SEGMENT)
            s.SetLayer(g.GetLayer())
            s.SetWidth(g.GetWidth())
            s.SetStart(a)
            s.SetEnd(c)
            fp.Add(s)
        fp.Delete(g)
    for fp in b.GetFootprints():
        for g in fp.GraphicalItems():
            if not isinstance(g, pcbnew.PCB_SHAPE) or g.GetLayer() not in (F, B):
                continue
            bb = g.GetBoundingBox()
            m = pcbnew.ToMM(g.GetWidth()) / 2
            if (pcbnew.ToMM(bb.GetLeft()) + m >= x0 - 1e-3 and pcbnew.ToMM(bb.GetRight()) - m <= x1 + 1e-3 and
                    pcbnew.ToMM(bb.GetTop()) + m >= y0 - 1e-3 and pcbnew.ToMM(bb.GetBottom()) - m <= y1 + 1e-3):
                continue
            if g.GetShape() != pcbnew.SHAPE_T_SEGMENT:
                print(f'aviso: {fp.GetReference()}: un trazo ({g.GetShapeStr()}) de su serigrafía sale del canto')
                continue
            # Liang-Barsky, con el grosor dentro
            ax, ay = pcbnew.ToMM(g.GetStart().x), pcbnew.ToMM(g.GetStart().y)
            dx, dy = pcbnew.ToMM(g.GetEnd().x) - ax, pcbnew.ToMM(g.GetEnd().y) - ay
            t0, t1 = 0.0, 1.0
            for p, q in ((-dx, ax - (x0 + m)), (dx, (x1 - m) - ax), (-dy, ay - (y0 + m)), (dy, (y1 - m) - ay)):
                if abs(p) < 1e-9:
                    if q < 0:
                        t0, t1 = 1.0, 0.0
                elif p < 0:
                    t0 = max(t0, q / p)
                else:
                    t1 = min(t1, q / p)
            if t1 - t0 < 1e-3 or math.hypot(dx, dy) * (t1 - t0) < 0.2:
                fuera.append((fp, g))         # (quitarlas mientras se recorre la huella rompe el recorrido)
                quitadas.add(fp.GetReference())
                continue
            g.SetStart(pcbnew.VECTOR2I(MM(ax + t0 * dx), MM(ay + t0 * dy)))
            g.SetEnd(pcbnew.VECTOR2I(MM(ax + t1 * dx), MM(ay + t1 * dy)))
            cortadas.add(fp.GetReference())
    for fp, g in fuera:
        fp.Delete(g)
    print('serigrafía recortada en el canto:', ', '.join(sorted(cortadas)) or '-',
          '; quitada entera:', ', '.join(sorted(quitadas)) or '-')


def box(b, grow=0.0):
    g = MM(grow)
    return (b.GetLeft() - g, b.GetTop() - g, b.GetRight() + g, b.GetBottom() + g)


def hit(a, b):
    return a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]


def shape_boxes(sh, grow):
    """Las cajas de un dibujo: un segmento por cada lado si es un contorno."""
    w = sh.GetWidth() / 2 + MM(grow)
    if sh.GetShape() == pcbnew.SHAPE_T_SEGMENT:
        s, e = sh.GetStart(), sh.GetEnd()
        return [(min(s.x, e.x) - w, min(s.y, e.y) - w, max(s.x, e.x) + w, max(s.y, e.y) + w)]
    if sh.GetShape() == pcbnew.SHAPE_T_RECTANGLE and not sh.IsSolidFill():
        c = sh.GetRectCorners()
        out = []
        for a, b in zip(c, list(c[1:]) + [c[0]]):
            out.append((min(a.x, b.x) - w, min(a.y, b.y) - w, max(a.x, b.x) + w, max(a.y, b.y) + w))
        return out
    return [box(sh.GetBoundingBox(), grow)]


def logo(b, ancho, x, y, ang, layer):
    """El logotipo como polígonos rellenos: `ancho` en mm, centrado en (x, y); a 90°, se lee de abajo arriba.
    Detrás, en espejo (para leerlo desde abajo)."""
    s = ancho / 212.0
    out = []
    for poly in LOGO:
        sh = pcbnew.PCB_SHAPE(b, pcbnew.SHAPE_T_POLY)
        sh.SetLayer(layer)
        sh.SetWidth(0)
        sh.SetFilled(True)
        pts = []
        for u, v in poly:
            du, dv = (u - 106.0) * s, (v - 40.5) * s
            if layer == B:
                du = -du
            px, py = (x + dv, y - du) if ang == 90 else (x + du, y + dv)
            pts.append(pcbnew.VECTOR2I(MM(X0 + px), MM(Y0 + py)))
        sh.SetPolyPoints(pts)
        b.Add(sh)
        out.append(box(sh.GetBoundingBox(), SEP))
    return out


def main(pcbfile):
    b = pcbnew.LoadBoard(pcbfile)
    recortar(b)
    # Los textos propios se rehacen
    for d in list(b.GetDrawings()):
        if isinstance(d, (pcbnew.PCB_TEXT, pcbnew.PCB_SHAPE)) and d.GetLayer() in (F, B):
            b.Delete(d)
    edge = (MM(X0 + 0.6), MM(Y0 + 0.6), MM(X0 + W - 0.6), MM(Y0 + H - 0.6))
    obst = {F: [], B: []}
    for fp in b.GetFootprints():
        for p in fp.Pads():
            for layer in (F, B):
                if p.IsOnLayer(pcbnew.F_Cu if layer == F else pcbnew.B_Cu) or p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
                    obst[layer].append(box(p.GetBoundingBox(), SEP))
        for g in fp.GraphicalItems():
            if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayer() in (F, B):
                obst[g.GetLayer()] += shape_boxes(g, 0.1)
            elif isinstance(g, pcbnew.PCB_TEXT) and g.GetLayer() in (F, B) and g.IsVisible():
                obst[g.GetLayer()].append(box(g.GetBoundingBox(), SEP))
    # El logotipo
    for ancho, x, y, ang, layer in LOGOS:
        for bb in logo(b, ancho, x, y, ang, layer):
            if any(hit(bb, o) for o in obst[layer]):
                print('aviso: el logotipo toca algo')
                break
    for d in b.GetDrawings():
        if isinstance(d, pcbnew.PCB_SHAPE) and d.GetLayer() in (F, B):
            obst[d.GetLayer()].append(box(d.GetBoundingBox(), SEP))
    # Los textos propios
    for txt, x, y, h, ang, layer in TEXTOS:
        t = pcbnew.PCB_TEXT(b)
        t.SetText(txt)
        t.SetLayer(layer)
        t.SetTextSize(pcbnew.VECTOR2I(MM(h), MM(h)))
        t.SetTextThickness(MM(max(0.12, h * 0.15)))
        t.SetTextAngleDegrees(ang)
        t.SetMirrored(layer == B)
        t.SetPosition(pcbnew.VECTOR2I(MM(X0 + x), MM(Y0 + y)))
        b.Add(t)
        bb = box(t.GetBoundingBox(), SEP)
        for o in obst[layer]:
            if hit(bb, o):
                print(f'aviso: el texto «{txt}» toca algo')
                break
        obst[layer].append(bb)
    # Las vías: las referencias no van encima (van tapadas, pero no se lee el texto). Por eso este paso se repite
    # después de rutar (guía §2, 8b): antes, las vías son las de la pasada anterior
    vias = [box(v.GetBoundingBox(), 0.05) for v in b.GetTracks() if isinstance(v, pcbnew.PCB_VIA)]
    # Y nunca donde la pieza más cercana no sea la suya (por el borde de los pads, en su cara): una referencia
    # junto a otra pieza engaña al montar (26-11-2026: «R4» encima de R3, «R21» bajo U3...)
    pads_de = {f.GetReference(): [box(p.GetBoundingBox()) for p in f.Pads()] for f in b.GetFootprints() if f.Pads()}

    def dist(cajas, x, y):
        return min(math.hypot(max(c[0] - x, 0, x - c[2]), max(c[1] - y, 0, y - c[3])) for c in cajas)

    def engana(ref, bb):
        x, y = (bb[0] + bb[2]) / 2, (bb[1] + bb[3]) / 2
        mia = dist(pads_de[ref], x, y)
        return any(dist(c, x, y) < mia - MM(EMPATE) for r2, c in pads_de.items() if r2 != ref)
    # Las referencias: primero las fijas, luego las piezas grandes
    fps = sorted(b.GetFootprints(), key=lambda f: (f.GetReference() not in REF_FIJAS, -f.GetBoundingBox(False).GetArea()))
    fab = []
    for fp in fps:
        if fp.IsBoardOnly():
            fp.Reference().SetVisible(False)
            continue
        r = fp.Reference()
        if fp.GetReference() in REF_FAB:          # (la huella ya la lleva en F.Fab, dentro del cuerpo)
            r.SetLayer(pcbnew.F_Fab)
            r.SetVisible(False)
            continue
        if fp.GetReference() in REF_FIJAS:
            # un sitio, o varios: el primero sin una vía debajo (si todos la tienen, el primero)
            sitios = REF_FIJAS[fp.GetReference()]
            sitios = sitios if isinstance(sitios, list) else [sitios]
            r.SetLayer(F)
            r.SetVisible(True)
            r.SetTextSize(pcbnew.VECTOR2I(MM(REF), MM(REF)))
            r.SetTextThickness(MM(0.12))
            r.SetKeepUpright(True)
            for x, y, ang in sitios + [sitios[0]]:
                r.SetTextAngleDegrees(ang)
                r.SetPosition(pcbnew.VECTOR2I(MM(X0 + x), MM(Y0 + y)))
                if not any(hit(box(r.GetBoundingBox()), v) for v in vias):
                    break
            obst[F].append(box(r.GetBoundingBox(), SEP))
            continue
        r.SetLayer(F)
        r.SetVisible(True)
        r.SetTextSize(pcbnew.VECTOR2I(MM(REF), MM(REF)))
        r.SetTextThickness(MM(0.12))
        r.SetKeepUpright(True)
        cy = fp.GetCourtyard(pcbnew.F_CrtYd)
        fb = box(cy.BBox()) if cy.OutlineCount() else box(fp.GetBoundingBox(False))
        cx, cyy = (fb[0] + fb[2]) // 2, (fb[1] + fb[3]) // 2
        done = False
        for ang in (0, 90):
            r.SetTextAngleDegrees(ang)
            r.SetPosition(pcbnew.VECTOR2I(cx, cyy))
            tb = box(r.GetBoundingBox())
            tw, th = tb[2] - tb[0], tb[3] - tb[1]
            g = MM(SEP)
            cands = []
            for d in (0, th, 2 * th):                      # cada vez un poco más lejos
                for k in (0, -0.5, 0.5, -1, 1, -1.5, 1.5):
                    cands += [(cx + int(k * tw), fb[1] - g - d - th // 2), (cx + int(k * tw), fb[3] + g + d + th // 2),
                              (fb[2] + g + d + tw // 2, cyy + int(k * th)), (fb[0] - g - d - tw // 2, cyy + int(k * th))]
            if (fb[2] - fb[0]) > 3 * tw and (fb[3] - fb[1]) > 3 * th:
                cands.append((cx, cyy))                      # en las piezas grandes, también dentro
            for evita_vias in (True, False):          # mejor sin vía debajo; si no, con ella antes que lejos
                for px, py in cands:
                    r.SetPosition(pcbnew.VECTOR2I(px, py))
                    bb = box(r.GetBoundingBox(), SEP)
                    if bb[0] < edge[0] or bb[1] < edge[1] or bb[2] > edge[2] or bb[3] > edge[3]:
                        continue
                    if any(hit(bb, o) for o in obst[F]):
                        continue
                    if evita_vias and any(hit(box(r.GetBoundingBox()), v) for v in vias):
                        continue
                    if fp.Pads() and engana(fp.GetReference(), box(r.GetBoundingBox())):
                        continue
                    obst[F].append(bb)
                    done = True
                    break
                if done:
                    break
            if done:
                break
        if not done:
            r.SetLayer(pcbnew.F_Fab)
            fab.append(fp.GetReference())
    pcbnew.SaveBoard(pcbfile, b)
    print('referencias solo en F.Fab (no caben):', fab or '-')


if __name__ == '__main__':
    main(sys.argv[1])
