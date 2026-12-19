"""silkscreen.py - La serigrafía de la placa de ZX-V, con el Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev2/silkscreen.py pcb/ZX-V/ZX-V_v2/ZX-V_v2.kicad_pcb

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
W, H = 120.0, 100.0
F, B = pcbnew.F_SilkS, pcbnew.B_SilkS
MM = pcbnew.FromMM

# (texto, x, y, altura, ángulo, capa). Placa de la revisión 2 (120 x 100, la de place.py)
TEXTOS = [
    # El proyecto, a la izquierda, entre la pila y la ULA (el logotipo, en LOGOS)
    ('Cronomantic · v0.2 · 2026', 29.3, 39.0, 0.9, 90, F),
    # Qué es cada Pico, delante de cada una
    ('ULA', 36.5, 81.4, 2.0, 0, F),
    ('video & sound', 36.5, 84.6, 1.0, 0, F),
    ('CPU', 89.4, 82.6, 2.0, 0, F),
    ('BASIC & programs', 89.4, 85.8, 1.0, 0, F),
    # Conectores
    ('5 V', 93.6, 7.0, 1.0, 0, F),
    ('HDMI', 36.5, 12.0, 1.2, 0, F),           # junto a J7 (2,5 mm más atrás desde el 27-11: la caja)
    ('AUDIO', 75.6, 16.8, 1.0, 0, F),
    ('USB', 60.0, 76.8, 1.2, 0, F),
    ('microSD', 111.0, 32.0, 1.0, 0, F),
    ('+', 10.0, 23.0, 1.5, 0, F),                 # el polo + de la pila (su pad de arriba)
    ('MODE', 19.4, 8.2, 0.8, 0, F),               # el botón de detrás
    # Delante: el encendido (la palanca a la derecha es ON) y su LED; el reinicio y los LED de actividad
    ('OFF', 14.9, 94.8, 0.8, 0, F),
    ('ON', 19.3, 94.8, 0.8, 0, F),
    ('POWER', 25.55, 92.4, 0.8, 0, F),
    ('SD', 87.77, 92.4, 0.8, 0, F),
    ('LINK', 92.87, 92.4, 0.8, 0, F),
    ('RESET', 100.65, 92.4, 0.8, 0, F),
    # J5 (UART, acodada, en el borde de atrás): el nombre de cada pin, delante de sus taladros
    ('UART', 30.0, 13.2, 0.8, 0, F),
    ('GND', 27.46, 11.4, 0.8, 0, F), ('TX', 30.0, 11.4, 0.8, 0, F), ('RX', 32.54, 11.4, 0.8, 0, F),
    # J6 (I2C, sin montar): debajo de la suya
    ('I2C', 25.3, 19.3, 0.8, 0, F),
    ('3V3', 13.5, 21.9, 0.8, 0, F), ('GND', 16.04, 21.9, 0.8, 0, F),
    ('SDA', 18.58, 21.9, 0.8, 0, F), ('SCL', 21.12, 21.9, 0.8, 0, F),
    # Dónde va el número de pedido del fabricante, debajo de cada Pico (queda tapado): la marca de
    # JLCPCB y la de PCBWay (al pedir, «especificar posición»; si no, lo ponen donde quieren)
    ('JLCJLCJLCJLC', 89.4, 60.0, 1.0, 0, F),
    ('WayWayWay', 46.4, 56.0, 1.0, 0, F),
    # Detrás (con el logotipo encima)
    ('v0.2 · 2026 · Cronomantic', 36.0, 90.0, 1.0, 0, B),
    ('zx-v.org', 36.0, 92.2, 1.0, 0, B),           # la web (26-11-2026: no depende de dónde esté el código)
]
# El logotipo (el de docs/images/logo-light.svg, en sus unidades: 212 x 81, y hacia abajo): las letras, y la
# franja del Spectrum en cuatro trozos (en la serigrafía, de un solo color, separados por un hueco)
LOGO = [
    [(0, 0), (44, 0), (44, 11), (15, 49), (44, 49), (44, 60), (0, 60), (0, 49), (29, 11), (0, 11)],
    [(56, 0), (69, 0), (78, 20), (87, 0), (100, 0), (85, 30), (100, 60), (87, 60), (78, 40), (69, 60), (56, 60),
     (71, 30)],
    [(120, 25), (148, 25), (148, 36), (120, 36)],
    [(168, 0), (181, 0), (190, 44), (199, 0), (212, 0), (197, 60), (183, 60)],
] + [[(x0, 72), (x1, 72), (x1, 81), (x0, 81)] for x0, x1 in ((0, 51), (55, 104), (108, 157), (161, 212))]
# (ancho en mm, x, y del centro, ángulo, capa): delante, en vertical junto a la pila (se lee de abajo arriba);
# detrás, en horizontal
LOGOS = [(14.0, 25.5, 39.0, 90, F), (20.0, 36.0, 84.6, 0, B)]
# Referencias en un sitio fijo (x, y, ángulo), donde el reparto automático las dejaría ambiguas
REF_FIJAS = {'R22': (87.7, 89.0, 90), 'R39': (95.6, 89.0, 90),    # las de los LED de actividad, a un lado
             # la columna junto a la ULA (R42, R43, C26, R31): a la izquierda está el texto del autor y la del
             # hueco libre caía junto a otra pieza (la de R42, a 5,5 mm, entre R43 y C26); a su derecha, cada una
             # a su altura, entre la pieza y los pines de la ULA
             'R42': (33.9, 44.3, 90), 'R43': (33.9, 48.3, 90), 'C26': (33.9, 52.3, 90), 'R31': (33.9, 56.3, 90),
             # las que caían junto a otra pieza (repaso del 26-11-2026, refs_cerca): la fila de resistencias del
             # microSD, cada una encima de la suya (estaban corridas una: «R4» encima de R3); R21, debajo (estaba
             # dentro de U3, bajo el chip); las del filtro del HDMI, junto a la suya (R34 estaba encima de R33, R38
             # dentro del contorno de J8, C13 entre C13 y R38)
             # (y 50,79: «R4» cabe entre las vías de SD_MOSI y SD_CS; a 50,55 tocaba la primera, 27-11-2026)
             'R3': (105.0, 50.79, 0), 'R4': (107.75, 50.79, 0), 'R5': (111.0, 50.79, 0), 'R6': (114.0, 50.79, 0),
             'R21': (11.0, 66.8, 0), 'R34': (63.4, 12.6, 0), 'R38': (69.1, 12.65, 0), 'C13': (65.6, 8.1, 0),
             # la fila de resistencias del hub (R49, R50, R46, R47): entre tantas vías fijas, el colocador las ponía
             # entre dos piezas o sin sitio; R49 a su izquierda, R50 encima, R46 debajo (encima tiene dos vías)
             'R49': (64.9, 55.6, 0), 'R50': (69.4, 53.3, 0), 'R46': (71.95, 57.85, 0),
             # R51, encima (27-11-2026: el colocador la puso a su izquierda, sobre la vía fija del 3,3 V del hub)
             'R51': (74.14, 49.33, 0),
             # J5 (la UART, acodada, en el borde de atrás), debajo de su rótulo: el colocador la ponía junto a J7
             'J5': (30.0, 14.6, 0),
             'C20': (68.6, 65.3, 0)}   # debajo: encima está la vía de su masa
# Referencias solo en la capa de montaje (F.Fab, la que la huella dibuja en el cuerpo): los LED, que ya llevan encima su rótulo (POWER, SD,
# LINK) y no tienen al lado sitio para la suya sin confundirla con la de otra pieza
REF_FAB = {'LED1', 'LED2', 'LED3',
           # J3 (el microSD: lo de debajo es la fila de sus resistencias) y C18 (entre C20 y C17, encima, no cabe
           # sin pisar sus referencias, y debajo hay una vía; a un lado se leía como de C17)
           'J3', 'C18'}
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
            x, y, ang = REF_FIJAS[fp.GetReference()]
            r.SetLayer(F)
            r.SetVisible(True)
            r.SetTextSize(pcbnew.VECTOR2I(MM(REF), MM(REF)))
            r.SetTextThickness(MM(0.12))
            r.SetKeepUpright(True)
            r.SetTextAngleDegrees(ang)
            r.SetPosition(pcbnew.VECTOR2I(MM(X0 + x), MM(Y0 + y)))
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
