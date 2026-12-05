"""route.py - El rutado de la placa de ZX-V, con Freerouting y el Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/route.py dsn  placa.kicad_pcb   # exporta zxv.dsn (sin GND)
    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/route.py fr   placa.kicad_pcb   # solo Freerouting: zxv.dsn → zxv.ses
    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/route.py auto placa.kicad_pcb   # (lo de antes fuera) dsn + Freerouting + ses + masa
    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/route.py ses  placa.kicad_pcb   # importa zxv.ses y pone la masa
    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/route.py masa placa.kicad_pcb   # solo los planos y el cosido

- GND no se ruta: es un plano en las dos caras, unidas por vías de cosido en
  una rejilla, donde no molestan a ninguna otra red. Al DSN se le quita, y el
  margen de todas las pistas es allí el suyo (0,2 mm), que sus pads no se queden
  con menos.
- Los tramos que Freerouting estrecha al llegar a un pad vuelven al ancho mínimo;
  sus escaleras (pasos cortos en horizontal y vertical), una diagonal; sus
  rodeos y zigzags, el camino más simple que quepa; y sus esquinas a 90°, a 45°.
- Las pistas que ya hay en la placa (las rutadas a mano) van al DSN como
  protegidas: el autorrutador no las toca.
- El DSN y el SES van junto a la placa (zxv.dsn, zxv.ses); no se guardan en git.
"""
import math
import os
import re
import subprocess
import sys

import pcbnew

# Freerouting 2.5, donde lo deja su instalador (o donde diga FREEROUTING)
FREEROUTING = os.environ.get('FREEROUTING', os.path.expandvars(r'%LOCALAPPDATA%\freerouting\freerouting.exe'))
PASADAS = 100
MM = pcbnew.FromMM

PLANO_SEP = 0.3         # separación del plano a lo demás
COSIDO_PASO = 5.0       # rejilla de las vías de cosido
COSIDO_SEP = 0.35       # separación de una vía de cosido a cualquier otra red
COSIDO_PAR = 2.0        # entre dos vías de masa junto a los pares
TALADRO_SEP = 0.35      # de un taladro de cosido a otro taladro (la regla, 0,25)
COSIDO_PAR_SEP = 1.0    # de cada línea del par a su vía
MARGEN = 0.23           # el de Potencia (y GND), y algo más (Freerouting redondea y se queda corto): el de todas las pistas
CHAFLAN = 0.5          # lo que se corta de cada lado en una esquina a 90° (esquinas)
ESCALON = 1.0          # el paso más largo de una escalera de Freerouting (escaleras)
# Debajo del cuerpo de los conectores de carcasa metálica, nada de pistas en F.Cu (el DRC no lo ve: los
# cuerpos no son cobre; el jack, de plástico, sí deja pasar). Solo para Freerouting; cajas en mm desde la esquina
# trasera izquierda, sin los pads
CUERPOS = [
    (13.0, 0.0, 22.0, 4.4),         # J1, USB-C (la carcasa es metálica; detrás de sus pads de señal)
    (26.5, 0.0, 41.5, 7.1),         # J7, HDMI (detrás de sus pines)
    (84.6, 60.1, 97.5, 71.9),       # J3, microSD
    (43.0, 91.0, 57.0, 100.0),      # J4, el USB-A (detrás de sus pines)
    (81.5, 6.6, 84.5, 11.4),        # U3, el reloj
]
RECORTE_SEP = 0.45      # lo que se aparta de un recorte (el de la antena): el margen al borde y medio ancho
ANCHO_MIN = 0.15        # el de la placa: Freerouting estrecha alguna pista al llegar a un pad


# Por qué pin se entra a un grupo de pines ya unidos por pistas fijas (de pairs.py): el único del grupo que ve
# Freerouting ('REF-PAD'). Vacío: el menos encerrado (apretado())
ENTRADAS = set()


def dsn(pcbfile, out):
    b = pcbnew.LoadBoard(pcbfile)
    # Las zonas de reglas que no prohíben nada (las «Abanico» de pairs.py) irían como prohibidas
    for z in list(b.Zones()):
        if z.GetIsRuleArea() and not (z.GetDoNotAllowTracks() or z.GetDoNotAllowVias() or z.GetDoNotAllowPads()):
            b.Delete(z)
    # Los recortes dentro de una huella (la antena de la CPU) no llegan al DSN: una zona prohibida encima,
    # con el margen al borde, solo para Freerouting (la placa no se guarda)
    for fp in b.GetFootprints():
        for g in fp.GraphicalItems():
            if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayer() == pcbnew.Edge_Cuts:
                bb = g.GetBoundingBox()
                m = MM(RECORTE_SEP)
                for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                    z = pcbnew.ZONE(b)
                    z.SetIsRuleArea(True)
                    z.SetLayer(layer)
                    z.SetDoNotAllowTracks(True)
                    z.SetDoNotAllowVias(True)
                    z.SetDoNotAllowPads(False)
                    z.SetDoNotAllowZoneFills(False)
                    z.SetDoNotAllowFootprints(False)
                    o = z.Outline()
                    o.NewOutline()
                    for x, y in ((bb.GetLeft() - m, bb.GetTop() - m), (bb.GetRight() + m, bb.GetTop() - m),
                                 (bb.GetRight() + m, bb.GetBottom() + m), (bb.GetLeft() - m, bb.GetBottom() + m)):
                        o.Append(int(x), int(y))
                    b.Add(z)
    # Las zonas de reglas de una huella (la de la antena de la Pico 2 W, en la de la CPU) no llegan al DSN: una
    # zona de la placa igual, solo para Freerouting
    for fp in b.GetFootprints():
        for fz in fp.Zones():
            if not (fz.GetIsRuleArea() and (fz.GetDoNotAllowTracks() or fz.GetDoNotAllowVias())):
                continue
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                if not fz.IsOnLayer(layer):
                    continue
                z = pcbnew.ZONE(b)
                z.SetIsRuleArea(True)
                z.SetLayer(layer)
                z.SetDoNotAllowTracks(fz.GetDoNotAllowTracks())
                z.SetDoNotAllowVias(fz.GetDoNotAllowVias())
                z.SetDoNotAllowPads(False)
                z.SetDoNotAllowZoneFills(False)
                z.SetDoNotAllowFootprints(False)
                z.Outline().AddOutline(fz.Outline().Outline(0))
                b.Add(z)
    # Los arcos (las curvas de las ondas de los pares, de pairs.py): el DSN de KiCad los lleva como una cuerda
    # de punta a punta, y Freerouting no vería lo que abomban (hasta 0,25 mm). Aquí, tramos cortos por el arco
    # (la placa no se guarda; al importar el SES, las pistas fijas siguen siendo las de la placa)
    for t in [t for t in b.GetTracks() if isinstance(t, pcbnew.PCB_ARC)]:
        c, r = t.GetCenter(), t.GetRadius()
        a0 = math.atan2(t.GetStart().y - c.y, t.GetStart().x - c.x)
        am = math.atan2(t.GetMid().y - c.y, t.GetMid().x - c.x)
        a1 = math.atan2(t.GetEnd().y - c.y, t.GetEnd().x - c.x)
        barrido = (a1 - a0) % (2 * math.pi)
        if (am - a0) % (2 * math.pi) > barrido:          # va por el otro lado
            barrido -= 2 * math.pi
        n = max(2, int(abs(barrido) / math.radians(15)) + 1)
        pts = [pcbnew.VECTOR2I(int(c.x + r * math.cos(a0 + barrido * i / n)), int(c.y + r * math.sin(a0 + barrido * i / n)))
               for i in range(n + 1)]
        pts[0], pts[-1] = t.GetStart(), t.GetEnd()
        for p, q in zip(pts, pts[1:]):
            s = pcbnew.PCB_TRACK(b)
            s.SetStart(p)
            s.SetEnd(q)
            s.SetWidth(t.GetWidth())
            s.SetLayer(t.GetLayer())
            s.SetNet(t.GetNet())
            s.SetLocked(t.IsLocked())
            b.Add(s)
        b.Delete(t)
    for x0, y0, x1, y1 in CUERPOS:
        z = pcbnew.ZONE(b)
        z.SetIsRuleArea(True)
        z.SetLayer(pcbnew.F_Cu)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowZoneFills(False)
        z.SetDoNotAllowFootprints(False)
        o = z.Outline()
        o.NewOutline()
        for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
            o.Append(MM(100.0 + x), MM(50.0 + y))
        b.Add(z)
    # Los pines unidos ya por pistas fijas (las de pairs.py) son uno solo para Freerouting: si no, los da por
    # sin unir (no reconoce bien la unión) y no llega a optimizar
    b.BuildConnectivity()
    conn = b.GetConnectivity()
    sobran = set()
    vistos = set()
    todos = [(p.GetPosition(), p.GetNetCode()) for f in b.GetFootprints() for p in f.Pads()]

    def apretado(q):
        """Cuántos pads de otras redes hay a menos de 2 mm: el que queda de un grupo tiene que ser el que tenga
        más sitio, o Freerouting no llega a él y lo da por sin rutar (y no optimiza)"""
        p, n = q.GetPosition(), q.GetNetCode()
        return sum(1 for r, m in todos if m != n and (r.x - p.x) ** 2 + (r.y - p.y) ** 2 < MM(2.0) ** 2)
    for fp in b.GetFootprints():
        for pad in fp.Pads():
            if pad.GetNetname() in ('', 'GND') or pad.m_Uuid.AsString() in vistos:
                continue
            grupo = [pad] + [q for q in conn.GetConnectedItems(pad) if isinstance(q, pcbnew.PAD)]
            for q in grupo:
                vistos.add(q.m_Uuid.AsString())
            if len(grupo) < 2:
                continue
            nombre = {id(q): f'{q.GetParentFootprint().GetReference()}-{q.GetNumber()}' for q in grupo}
            entrada = [q for q in grupo if nombre[id(q)] in ENTRADAS]
            queda = entrada[0] if entrada else min(grupo, key=lambda q: (apretado(q), nombre[id(q)]))
            sobran.update(set(nombre.values()) - {nombre[id(queda)]})
    if not pcbnew.ExportSpecctraDSN(b, out):
        raise SystemExit('no se pudo exportar el DSN')
    s = open(out, encoding='utf-8', errors='replace').read()
    # GND fuera de la red: lo hacen los planos
    s, n = re.subn(r'\n\s*\(net "?GND"?\s*\n\s*\(pins[^)]*\)\s*\)', '', s)
    s = re.sub(r'(\(class \S+(?: [^()\s]+)*?) "?GND"?(?=[\s)])', r'\1', s)
    # Sus pads se quedan sin red, y Freerouting no siempre les guarda el margen
    # de GND (el de Potencia): ese margen, para todo
    s = s.replace('(clearance 150)', f'(clearance {round(MARGEN * 1000)})')
    # Lo que ya está rutado, protegido
    s = s.replace('(type route)', '(type protect)')
    # Los pines ya unidos a mano: uno por grupo; y fuera las redes que se quedan con uno solo (ya completas)
    def red(m):
        pins = m.group(2).split()
        quedan = [q for q in pins if q.strip('"').split('@')[0] not in sobran]   # (U1-36@1: el otro pad del pin)
        if len(quedan) < 2:
            return ''
        return m.group(1) + ' '.join(quedan) + m.group(3)
    s, _ = re.subn(r'(\n\s*\(net "?[^\n]*\n\s*\(pins )([^)]*)(\)\s*\))', red, s)
    open(out, 'w', encoding='utf-8').write(s)
    print(f'DSN: {out} (GND quitado: {n})')


INTENTOS = 3            # Freerouting solo optimiza (endereza las pistas) si acaba la placa entera; cada vez sale distinta


def freerouting(dsnfile, sesfile):
    mejor = None
    for intento in range(1, INTENTOS + 1):
        if os.path.exists(sesfile):
            os.remove(sesfile)
        cmd = [FREEROUTING, '-de', dsnfile, '-do', sesfile, '-mp', str(PASADAS), '--gui.enabled=false']
        print(f'Freerouting (intento {intento}):', ' '.join(cmd))
        r = subprocess.run(cmd, check=False, capture_output=True, text=True, encoding='utf-8', errors='replace')
        log = r.stdout + r.stderr
        sys.stdout.write(log)
        if not os.path.exists(sesfile):
            continue
        m = re.findall(r'final score: [\d.]+ \((\d+) unrouted', log)
        quedan = int(m[-1]) if m else 999
        print(f'intento {intento}: {quedan} conexiones sin rutar' + ('' if quedan else ', optimizada'))
        if mejor is None or quedan < mejor[0]:
            mejor = (quedan, open(sesfile, encoding='utf-8', errors='replace').read())
        if quedan == 0:
            return
    if mejor is None:
        raise SystemExit('Freerouting no dejó el SES')
    open(sesfile, 'w', encoding='utf-8').write(mejor[1])
    print(f'sin una placa entera en {INTENTOS} intentos: la mejor, con {mejor[0]} sin rutar (sin optimizar)')


def ses(pcbfile, sesfile):
    b = pcbnew.LoadBoard(pcbfile)
    if not pcbnew.ImportSpecctraSES(b, sesfile):
        raise SystemExit('no se pudo importar el SES')
    # Freerouting une los dos pads de cada pin de la Pico (el de taladro y el almenado), que ya
    # se tocan: esos tramos sobran (y en un par, cuentan como trozo sin acoplar)
    pads = [p for f in b.GetFootprints() for p in f.Pads()]
    sobran = []
    for t in b.GetTracks():
        if isinstance(t, pcbnew.PCB_VIA) or t.IsLocked() or t.GetLength() > MM(1.0):
            continue
        suyos = [p for p in pads if p.GetNetCode() == t.GetNetCode() and p.IsOnLayer(t.GetLayer())]
        a = [p for p in suyos if p.HitTest(t.GetStart())]
        c = [p for p in suyos if p.HitTest(t.GetEnd())]
        if any(p.m_Uuid != q.m_Uuid and p.GetParentFootprint() == q.GetParentFootprint()
               and p.GetNumber() == q.GetNumber() for p in a for q in c):
            sobran.append(t)
    for t in sobran:
        b.Delete(t)
    if sobran:
        print(f'{len(sobran)} tramos entre los dos pads de un mismo pin, fuera')
    # Las redes de los pares (las rutadas por pairs.py, fijas) ya están completas: lo que Freerouting les
    # añada sobra (y descuadra su largo)
    pares = {t.GetNetCode() for t in b.GetTracks() if t.IsLocked() and t.GetNetClassName() in ('HDMI', 'USB')}
    extra = [t for t in b.GetTracks() if not t.IsLocked() and t.GetNetCode() in pares]
    for t in extra:
        b.Delete(t)
    if extra:
        print(f'{len(extra)} tramos o vías de más en los pares, fuera')
    print(f'{vias_sueltas(b)} vías con pistas en una sola cara, fuera')
    print(f'{colgantes(b)} tramos sueltos, fuera')
    print(f'{escaleras(b)} escaleras, en diagonal')
    print(f'{enderezar(b)} cadenas con rodeos, enderezadas')
    print(f'{esquinas(b)} esquinas a 90°, a 45°')
    n = 0
    for t in b.GetTracks():
        if not isinstance(t, pcbnew.PCB_VIA) and t.GetWidth() < MM(ANCHO_MIN):
            t.SetWidth(MM(ANCHO_MIN))
            n += 1
    if n:
        print(f'{n} tramos estrechos, a {ANCHO_MIN} mm')
    print(f'{ensanchar(b)} tramos estrechados por Freerouting, a su ancho (o al mayor que cabe)')
    pcbnew.SaveBoard(pcbfile, b)
    print('SES importado:', sesfile)


ANCHOS = (0.8, 0.6, 0.5, 0.4, 0.3, 0.25, 0.2)    # los que se prueban, de mayor a menor
# El ancho y la separación de cada clase (las de place.py)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from place import CLASES  # noqa: E402
ANCHO_CLASE = {nombre: (pcbnew.FromMM(ancho), pcbnew.FromMM(sep)) for nombre, ancho, sep, *_ in CLASES}
# Las clases que, después de rutar, se ensanchan más allá de su ancho, donde quepa. Ninguna: ensanchar tramo a
# tramo deja cambios de ancho por el camino (el +5V quedó de 0,5 / 0,6 / 0,8). Las líneas de tensión van fijas, de
# un solo ancho, en pairs.py (26-11-2026)
ENSANCHAR = {}


def ensanchar(b):
    """Cada pista más estrecha que su clase (Freerouting las estrecha al llegar a un pad, y a veces de más),
    al mayor ancho de ANCHOS que quepa, sin pasar del de su clase: sin cambios de ancho innecesarios."""
    ds = b.GetDesignSettings()
    edge = b.GetBoardEdgesBoundingBox()
    margen_borde = ds.m_CopperEdgeClearance
    otros = []                                       # (capa, caja, forma, red) de pads, pistas y vías
    for fp in b.GetFootprints():
        for p in fp.Pads():
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                if p.IsOnLayer(layer):
                    otros.append((layer, p.GetBoundingBox(), p.GetEffectiveShape(layer), p.GetNetCode()))
    for t in b.GetTracks():
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            if t.IsOnLayer(layer):
                otros.append((layer, t.GetBoundingBox(), t.GetEffectiveShape(layer), t.GetNetCode()))
    vedas = [z for z in b.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]
    for fp in b.GetFootprints():
        vedas += [z for z in fp.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]
    n = 0
    for t in list(b.GetTracks()):
        if isinstance(t, pcbnew.PCB_VIA) or t.IsLocked():
            continue
        ancho_clase, sep = ANCHO_CLASE.get(t.GetNetClassName(), (MM(0.2), MM(0.15)))
        ancho_clase = max(ancho_clase, ENSANCHAR.get(t.GetNetClassName(), 0))
        if t.GetWidth() >= ancho_clase:
            continue
        sep = sep + MM(0.01)                         # aquí la geometría es exacta: el margen de su clase basta
        layer = t.GetLayer()
        mejor = antes = t.GetWidth()
        for w in ANCHOS:
            w = MM(w)
            if w > ancho_clase or w <= mejor:
                continue
            t.SetWidth(w)
            forma = t.GetEffectiveShape(layer)
            caja = t.GetBoundingBox()
            caja.Inflate(sep)
            ok = (caja.GetLeft() > edge.GetLeft() + margen_borde - sep and caja.GetRight() < edge.GetRight() - margen_borde + sep
                  and caja.GetTop() > edge.GetTop() + margen_borde - sep and caja.GetBottom() < edge.GetBottom() - margen_borde + sep)
            if ok:
                for ly, bb, sh, net in otros:
                    if ly == layer and net != t.GetNetCode() and bb.Intersects(caja) and forma.Collide(sh, sep):
                        ok = False
                        break
            if ok:
                for z in vedas:
                    if z.IsOnLayer(layer) and z.Outline().Collide(forma):
                        ok = False
                        break
            if ok:
                mejor = w
                break
        if mejor != antes:
            n += 1
        t.SetWidth(mejor)
    return n


def vias_sueltas(b):
    """Las vías que Freerouting deja con pistas en una sola cara (sin pad de taladro ni pista en la otra):
    no unen nada, y el DRC las da por colgadas. Fuera (las de masa y las fijas, no: van a los planos)."""
    fuera = []
    for v in [t for t in b.GetTracks() if isinstance(t, pcbnew.PCB_VIA)]:
        if v.IsLocked() or v.GetNetname() == 'GND':
            continue
        p, r = v.GetPosition(), v.GetWidth(pcbnew.F_Cu) // 2
        caras = set()
        for t in b.GetTracks():
            if isinstance(t, pcbnew.PCB_VIA) or t.GetNetCode() != v.GetNetCode():
                continue
            if any(abs(q.x - p.x) <= r and abs(q.y - p.y) <= r for q in (t.GetStart(), t.GetEnd())):
                caras.add(t.GetLayer())
        for fp in b.GetFootprints():
            for pad in fp.Pads():
                if pad.GetNetCode() == v.GetNetCode() and pad.HitTest(p):
                    caras.update(l for l in (pcbnew.F_Cu, pcbnew.B_Cu) if pad.IsOnLayer(l))
        if len(caras) <= 1:
            fuera.append(v)
    for v in fuera:
        b.Delete(v)
    return len(fuera)


def colgantes(b):
    """Los tramos con una punta que no toca nada de su red (ni pad, ni vía, ni otra pista): restos de
    Freerouting. Fuera, una y otra vez, hasta que no quede ninguno."""
    total = 0
    pads = [p for f in b.GetFootprints() for p in f.Pads()]
    while True:
        tracks = list(b.GetTracks())
        fuera = []
        for t in tracks:
            if isinstance(t, pcbnew.PCB_VIA) or t.IsLocked():
                continue
            for q in (t.GetStart(), t.GetEnd()):
                tocado = False
                for o in tracks:
                    if o is t or o.GetNetCode() != t.GetNetCode():
                        continue
                    if isinstance(o, pcbnew.PCB_VIA):
                        tocado = o.HitTest(q, 0)
                    elif o.GetLayer() == t.GetLayer():
                        tocado = any(abs(e.x - q.x) <= MM(0.01) and abs(e.y - q.y) <= MM(0.01)
                                     for e in (o.GetStart(), o.GetEnd())) or o.HitTest(q, 0)
                    if tocado:
                        break
                if not tocado:
                    tocado = any(p.GetNetCode() == t.GetNetCode() and p.IsOnLayer(t.GetLayer()) and p.HitTest(q)
                                 for p in pads)
                if not tocado:
                    fuera.append(t)
                    break
        if not fuera:
            return total
        for t in fuera:
            b.Delete(t)
        total += len(fuera)


def escaleras(b):
    """Freerouting deja a veces escaleras (pasos cortos, horizontal y vertical, uno tras otro)
    donde iría una diagonal: cada tramo de tres o más pasos de menos de ESCALON mm que en total
    avanza a 45° se cambia por la diagonal, con el ancho mayor de los pasos."""
    def k(v):
        return (round(v.x / 1000), round(v.y / 1000))              # al µm
    pads = [p for f in b.GetFootprints() for p in f.Pads()]
    vias = {k(v.GetPosition()) for v in b.GetTracks() if isinstance(v, pcbnew.PCB_VIA)}
    grupos = {}
    for t in b.GetTracks():
        if type(t) is pcbnew.PCB_TRACK and not t.IsLocked():
            grupos.setdefault((t.GetNetCode(), t.GetLayer()), []).append(t)
    hechas = 0
    for ts in grupos.values():
        nodo = {}
        for t in ts:
            for p in (k(t.GetStart()), k(t.GetEnd())):
                nodo.setdefault(p, []).append(t)

        def paso(p):
            """¿Se puede pasar por p sin dejar nada colgado? (dos pistas, sin vía ni pad)"""
            return (len(nodo[p]) == 2 and p not in vias
                    and not any(q.HitTest(pcbnew.VECTOR2I(p[0] * 1000, p[1] * 1000)) for q in pads))
        vistos = set()
        for t0 in ts:
            if id(t0) in vistos:
                continue
            # La cadena entera por la que pasa t0
            cad, pts = [t0], [k(t0.GetStart()), k(t0.GetEnd())]
            vistos.add(id(t0))
            for lado in (0, 1):
                while True:
                    p = pts[-1] if lado else pts[0]
                    if not paso(p):
                        break
                    sig = [t for t in nodo[p] if id(t) not in vistos]
                    if not sig:
                        break
                    t = sig[0]
                    vistos.add(id(t))
                    q = k(t.GetEnd()) if k(t.GetStart()) == p else k(t.GetStart())
                    if lado:
                        cad.append(t)
                        pts.append(q)
                    else:
                        cad.insert(0, t)
                        pts.insert(0, q)
            # Los tramos en escalera, dentro de la cadena
            i = 0
            while i < len(cad):
                j = i
                while j < len(cad):
                    a, c = pts[j], pts[j + 1]
                    hv = 'h' if a[1] == c[1] else 'v' if a[0] == c[0] else None
                    if hv is None or cad[j].GetLength() > MM(ESCALON):
                        break
                    if j > i:
                        pa, pc = pts[j - 1], pts[j]
                        if hv == ('h' if pa[1] == pc[1] else 'v'):
                            break
                    j += 1
                a, c = pts[i], pts[j]
                dx, dy = abs(c[0] - a[0]), abs(c[1] - a[1])
                if j - i >= 3 and abs(dx - dy) <= 20:              # 45°, a 0,02 mm
                    w = max(t.GetWidth() for t in cad[i:j])
                    nt = pcbnew.PCB_TRACK(b)
                    nt.SetStart(pcbnew.VECTOR2I(a[0] * 1000, a[1] * 1000))
                    nt.SetEnd(pcbnew.VECTOR2I(c[0] * 1000, c[1] * 1000))
                    nt.SetWidth(w)
                    nt.SetLayer(cad[i].GetLayer())
                    nt.SetNet(cad[i].GetNet())
                    b.Add(nt)
                    for t in cad[i:j]:
                        b.Delete(t)
                    hechas += 1
                    i = j
                else:
                    i += 1
    return hechas


def esquinas(b):
    """Las esquinas a 90° (dos pistas de la misma red y cara, sin pad ni vía en el vértice), a 45°:
    cada pista se acorta lo mismo (CHAFLAN mm, o el 40 % de la más corta) y se unen en diagonal; si la diagonal
    cae en una zona sin pistas (las de debajo de los pares: una esquina junto a su ventana), más pequeña o nada
    (26-11-2026: dos esquinas, la del RUN y la de CPU_D1, salían 0,13 mm de su ventana)."""
    def k(v):
        return (round(v.x / 1000), round(v.y / 1000))
    pads = [p for f in b.GetFootprints() for p in f.Pads()]
    vias = {k(v.GetPosition()) for v in b.GetTracks() if isinstance(v, pcbnew.PCB_VIA)}
    ns = b.GetDesignSettings().m_NetSettings
    vedas = [z for z in b.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]
    for fp in b.GetFootprints():
        vedas += [z for z in fp.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]

    def margen(it):
        return ns.GetNetClassByName(it.GetNetClassName()).GetClearance()
    nodo, mismas = {}, {}
    for t in b.GetTracks():
        if type(t) is pcbnew.PCB_TRACK:
            mismas.setdefault((t.GetNetCode(), t.GetLayer()), []).append(t)
        if type(t) is pcbnew.PCB_TRACK and not t.IsLocked():
            for p in (t.GetStart(), t.GetEnd()):
                nodo.setdefault((t.GetNetCode(), t.GetLayer(), k(p)), []).append(t)
    hechas = 0
    for (_, _, p), ts in nodo.items():
        if len(ts) != 2 or p in vias:
            continue
        P = pcbnew.VECTOR2I(p[0] * 1000, p[1] * 1000)
        if any(q.HitTest(P) for q in pads):
            continue
        a, c = ts
        if any(t.HitTest(P) for t in mismas.get((a.GetNetCode(), a.GetLayer()), []) if t not in (a, c)):
            continue                                 # una T: otra pista de la red pasa por el vértice
        # el otro extremo de cada una, y su dirección desde el vértice
        oa = a.GetEnd() if k(a.GetStart()) == p else a.GetStart()
        oc = c.GetEnd() if k(c.GetStart()) == p else c.GetStart()
        u = (oa.x - P.x, oa.y - P.y)
        v = (oc.x - P.x, oc.y - P.y)
        lu, lv = (u[0] ** 2 + u[1] ** 2) ** 0.5, (v[0] ** 2 + v[1] ** 2) ** 0.5
        if not lu or not lv or abs(u[0] * v[0] + u[1] * v[1]) > 0.05 * lu * lv:
            continue
        # La diagonal recorta la esquina por dentro: si ahí hay algo de otra red, más pequeña
        w = min(a.GetWidth(), c.GetWidth())
        mio = margen(a)
        ajenos = [(q.GetEffectiveShape(a.GetLayer()), max(mio, margen(q)))
                  for q in pads + list(b.GetTracks())
                  if q.GetNetCode() != a.GetNetCode() and q.IsOnLayer(a.GetLayer())
                  and q.GetBoundingBox().Distance(P) < MM(3)]
        s = min(MM(CHAFLAN), 0.4 * lu, 0.4 * lv)
        while s >= MM(0.1):
            na = pcbnew.VECTOR2I(int(P.x + u[0] / lu * s), int(P.y + u[1] / lu * s))
            nc = pcbnew.VECTOR2I(int(P.x + v[0] / lv * s), int(P.y + v[1] / lv * s))
            seg = pcbnew.SHAPE_SEGMENT(na, nc, w)
            if not any(sh.Collide(seg, m) for sh, m in ajenos) and                not any(z.IsOnLayer(a.GetLayer()) and z.Outline().Collide(seg) for z in vedas):
                break
            s /= 2
        else:
            continue
        for t, n in ((a, na), (c, nc)):
            if k(t.GetStart()) == p:
                t.SetStart(n)
            else:
                t.SetEnd(n)
        d = pcbnew.PCB_TRACK(b)
        d.SetStart(na)
        d.SetEnd(nc)
        d.SetWidth(w)
        d.SetLayer(a.GetLayer())
        d.SetNet(a.GetNet())
        b.Add(d)
        hechas += 1
    return hechas


CELDA = 2.0            # la rejilla del índice de obstáculos (enderezar), en mm
HUECO_SEP = 0.3        # de una pista a un taladro sin cobre (los pivotes de los conectores)


def enderezar(b):
    """Los rodeos y zigzags que deja Freerouting (sobre todo en las pistas gruesas, que esquivan vías y
    pivotes que luego no están, o por poco): cada cadena de tramos de una red y cara (sin vía, pad ni
    derivación en medio) se recorre y cada trozo se cambia por el camino más simple a 0/45/90° entre sus
    puntas (una recta, o una recta y una diagonal) si tiene menos tramos y no toca nada: otras redes con su
    margen, taladros, el borde y sus recortes, las zonas prohibidas y los cuerpos de los conectores."""
    def k(v):
        return (round(v.x / 1000), round(v.y / 1000))              # al µm
    # Los tramos de menos de una micra (Freerouting deja alguno): sobran, y aquí, redondeado al µm, serían
    # un nudo de una sola punta
    for t in [t for t in b.GetTracks() if type(t) is pcbnew.PCB_TRACK and not t.IsLocked()
              and k(t.GetStart()) == k(t.GetEnd())]:
        b.Delete(t)
    ds = b.GetDesignSettings()
    borde_sep = ds.m_CopperEdgeClearance
    celda = MM(CELDA)
    indice = {}                                       # (capa, cx, cy) -> [(caja, forma, red, margen)]

    def meter(layer, caja, forma, red, margen):
        for cx in range(caja.GetLeft() // celda, caja.GetRight() // celda + 1):
            for cy in range(caja.GetTop() // celda, caja.GetBottom() // celda + 1):
                indice.setdefault((layer, cx, cy), []).append((caja, forma, red, margen))

    def sep_de(it):
        return max(ANCHO_CLASE.get(it.GetNetClassName(), (0, MM(0.2)))[1], MM(MARGEN))
    pads = [p for f in b.GetFootprints() for p in f.Pads()]
    for p in pads:
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            if p.IsOnLayer(layer):
                meter(layer, p.GetBoundingBox(), p.GetEffectiveShape(layer), p.GetNetCode(), sep_de(p))
        if p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
            h = p.GetEffectiveHoleShape()
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                meter(layer, p.GetBoundingBox(), h, -1, MM(HUECO_SEP))
    for t in b.GetTracks():
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            if t.IsOnLayer(layer):
                meter(layer, t.GetBoundingBox(), t.GetEffectiveShape(layer), t.GetNetCode(), sep_de(t))
    bordes = [g for g in b.GetDrawings() if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayer() == pcbnew.Edge_Cuts]
    for fp in b.GetFootprints():
        bordes += [g for g in fp.GraphicalItems() if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayer() == pcbnew.Edge_Cuts]
    for g in bordes:
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            meter(layer, g.GetBoundingBox(), g.GetEffectiveShape(), -1, borde_sep)
    vedas = [z for z in b.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]
    for fp in b.GetFootprints():
        vedas += [z for z in fp.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowTracks()]
    cuerpos = []
    for x0, y0, x1, y1 in CUERPOS:
        s = pcbnew.SHAPE_POLY_SET()
        s.NewOutline()
        for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
            s.Append(MM(100.0 + x), MM(50.0 + y))
        cuerpos.append(s)

    def libre(a, c, w, layer, red, sep):
        """¿Cabe un tramo de a a c, de ancho w, en layer, sin tocar nada ajeno?"""
        seg = pcbnew.SHAPE_SEGMENT(pcbnew.VECTOR2I(a[0] * 1000, a[1] * 1000),
                                   pcbnew.VECTOR2I(c[0] * 1000, c[1] * 1000), w)
        caja = seg.BBox()
        cerca = seg.BBox()
        cerca.Inflate(MM(1.0))
        vistos = set()
        for cx in range(caja.GetLeft() // celda - 1, caja.GetRight() // celda + 2):
            for cy in range(caja.GetTop() // celda - 1, caja.GetBottom() // celda + 2):
                for o in indice.get((layer, cx, cy), ()):
                    if id(o) in vistos:
                        continue
                    vistos.add(id(o))
                    bb, forma, net, m = o
                    if net == red:
                        continue
                    m = max(m, sep) if net >= 0 else m
                    if bb.Intersects(cerca) and seg.Collide(forma, m):
                        return False
        for z in vedas:
            if z.IsOnLayer(layer) and z.Outline().Collide(seg):
                return False
        if layer == pcbnew.F_Cu:
            for s in cuerpos:
                if s.Collide(seg):
                    return False
        return True

    def caminos(a, c):
        """Los caminos a 0/45/90° de a a c: una recta, o una recta y una diagonal (en los dos órdenes)."""
        dx, dy = c[0] - a[0], c[1] - a[1]
        ax, ay = abs(dx), abs(dy)
        if ax <= 1 or ay <= 1 or abs(ax - ay) <= 1:
            return [[a, c]]
        sx, sy = (1 if dx > 0 else -1), (1 if dy > 0 else -1)
        d = min(ax, ay)
        m1 = (a[0] + sx * d, a[1] + sy * d)           # primero la diagonal
        m2 = (c[0] - sx * d, c[1] - sy * d)           # primero la recta
        return [[a, m1, c], [a, m2, c]]

    grupos = {}
    for t in b.GetTracks():
        if type(t) is pcbnew.PCB_TRACK and not t.IsLocked():
            grupos.setdefault((t.GetNetCode(), t.GetLayer()), []).append(t)
    vias = {k(v.GetPosition()) for v in b.GetTracks() if isinstance(v, pcbnew.PCB_VIA)}
    hechas = 0
    for (red, layer), ts in grupos.items():
        nodo = {}
        for t in ts:
            for p in (k(t.GetStart()), k(t.GetEnd())):
                nodo.setdefault(p, []).append(t)
        # lo de la red que puede tocar una cadena por el medio (y entonces no se mueve): otras pistas fijas,
        # vías y pads
        mias = [t for t in b.GetTracks() if t.GetNetCode() == red and t.IsOnLayer(layer)
                and (isinstance(t, pcbnew.PCB_VIA) or t.IsLocked())]
        mias += [p for p in pads if p.GetNetCode() == red and p.IsOnLayer(layer)]

        def paso(p):
            P = pcbnew.VECTOR2I(p[0] * 1000, p[1] * 1000)
            return len(nodo[p]) == 2 and p not in vias and not any(q.HitTest(P) for q in pads if q.IsOnLayer(layer))
        vistos, borradas = set(), set()
        for t0 in ts:
            if id(t0) in vistos:
                continue
            cad, pts = [t0], [k(t0.GetStart()), k(t0.GetEnd())]
            vistos.add(id(t0))
            for lado in (0, 1):
                while True:
                    p = pts[-1] if lado else pts[0]
                    if not paso(p):
                        break
                    sig = [t for t in nodo[p] if id(t) not in vistos]
                    if not sig:
                        break
                    t = sig[0]
                    vistos.add(id(t))
                    q = k(t.GetEnd()) if k(t.GetStart()) == p else k(t.GetStart())
                    if lado:
                        cad.append(t)
                        pts.append(q)
                    else:
                        cad.insert(0, t)
                        pts.insert(0, q)
            if len(cad) < 2:
                continue
            # Algo de la red tocando la cadena por el medio de un tramo (una T a otra pista): no se toca
            tocan = False
            for t in cad:
                sh = t.GetEffectiveShape(layer)
                for o in mias:
                    if o.GetBoundingBox().Intersects(t.GetBoundingBox()) and o.GetEffectiveShape(layer).Collide(sh, 0):
                        oP = [k(o.GetPosition())] if not isinstance(o, pcbnew.PCB_TRACK) or isinstance(o, pcbnew.PCB_VIA) \
                            else [k(o.GetStart()), k(o.GetEnd())]
                        if isinstance(o, pcbnew.PAD):
                            if o.HitTest(pcbnew.VECTOR2I(pts[0][0] * 1000, pts[0][1] * 1000)) or \
                               o.HitTest(pcbnew.VECTOR2I(pts[-1][0] * 1000, pts[-1][1] * 1000)):
                                continue
                        elif any(q in (pts[0], pts[-1]) for q in oP):
                            continue
                        tocan = True
                        break
                if tocan:
                    break
            for t in ts:
                if id(t) in {id(c) for c in cad} or id(t) in borradas:
                    continue
                for q in (t.GetStart(), t.GetEnd()):
                    if k(q) not in (pts[0], pts[-1]) and any(c.HitTest(q, 0) for c in cad):
                        tocan = True
            if tocan:
                continue
            anchos = [t.GetWidth() for t in cad]
            sep = sep_de(cad[0])
            nuevos, i, cambio = [pts[0]], 0, False
            while i < len(pts) - 1:
                hecho = False
                for j in range(len(pts) - 1, i + 1, -1):
                    w = max(anchos[i:j])
                    for cam in caminos(pts[i], pts[j]):
                        if len(cam) - 1 >= j - i:
                            continue
                        if all(libre(cam[n], cam[n + 1], w, layer, red, sep) for n in range(len(cam) - 1)):
                            nuevos += [(q, w) for q in cam[1:]]
                            i, hecho, cambio = j, True, True
                            break
                    if hecho:
                        break
                if not hecho:
                    nuevos.append((pts[i + 1], anchos[i]))
                    i += 1
            if not cambio:
                continue
            net = cad[0].GetNet()
            for t in cad:
                borradas.add(id(t))
                b.Delete(t)
            prev = nuevos[0]
            for q, w in nuevos[1:]:
                if q == prev:
                    continue
                nt = pcbnew.PCB_TRACK(b)
                nt.SetStart(pcbnew.VECTOR2I(prev[0] * 1000, prev[1] * 1000))
                nt.SetEnd(pcbnew.VECTOR2I(q[0] * 1000, q[1] * 1000))
                nt.SetWidth(w)
                nt.SetLayer(layer)
                nt.SetNet(net)
                b.Add(nt)
                meter(layer, nt.GetBoundingBox(), nt.GetEffectiveShape(layer), red, sep)
                prev = q
            hechas += 1
    return hechas


def _seg_dist(p, a, b):
    ax, ay, bx, by, px, py = a.x, a.y, b.x, b.y, p[0], p[1]
    dx, dy = bx - ax, by - ay
    L = dx * dx + dy * dy
    t = 0 if L == 0 else max(0, min(1, ((px - ax) * dx + (py - ay) * dy) / L))
    qx, qy = ax + t * dx, ay + t * dy
    return ((px - qx) ** 2 + (py - qy) ** 2) ** 0.5


def unir_masa(b):
    """Los pads de masa que el plano deja aislados (en una isla entre pistas), unidos con un tramo recto a la
    vía o el pad de masa más cercano del plano grande, si el camino está libre. Devuelve (unidos, sin unir)."""
    gnd = b.FindNet('GND')
    b.BuildConnectivity()
    conn = b.GetConnectivity()
    pads = [p for f in b.GetFootprints() for p in f.Pads() if p.GetNetCode() == gnd.GetNetCode()]
    vias = [v for v in b.GetTracks() if isinstance(v, pcbnew.PCB_VIA) and v.GetNetCode() == gnd.GetNetCode()]

    def grupo(it):
        return {q.m_Uuid.AsString() for q in conn.GetConnectedItems(it)} | {it.m_Uuid.AsString()}
    tam = {p.m_Uuid.AsString(): len([q for q in conn.GetConnectedItems(p) if isinstance(q, pcbnew.PAD)]) for p in pads}
    principal = max(pads, key=lambda p: tam[p.m_Uuid.AsString()])
    del_plano = grupo(principal)
    otros = []
    for fp in b.GetFootprints():
        for q in fp.Pads():
            if q.GetNetCode() != gnd.GetNetCode():
                for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                    if q.IsOnLayer(layer):
                        otros.append((layer, q.GetBoundingBox(), q.GetEffectiveShape(layer)))
    for tr in b.GetTracks():
        if tr.GetNetCode() != gnd.GetNetCode():
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                if tr.IsOnLayer(layer):
                    otros.append((layer, tr.GetBoundingBox(), tr.GetEffectiveShape(layer)))
    unidos, sin = 0, []
    for p in pads:
        if p.m_Uuid.AsString() in del_plano:
            continue
        hecho = False
        destinos = [v.GetPosition() for v in vias if v.m_Uuid.AsString() in del_plano]
        destinos += [q.GetPosition() for q in pads if q.m_Uuid.AsString() in del_plano]
        destinos.sort(key=lambda d: (d.x - p.GetPosition().x) ** 2 + (d.y - p.GetPosition().y) ** 2)
        for d in destinos[:12]:
            if ((d.x - p.GetPosition().x) ** 2 + (d.y - p.GetPosition().y) ** 2) ** 0.5 > MM(5):
                break
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                if not p.IsOnLayer(layer):
                    continue
                tr = pcbnew.PCB_TRACK(b)
                tr.SetStart(p.GetPosition())
                tr.SetEnd(d)
                tr.SetWidth(MM(0.3))
                tr.SetLayer(layer)
                tr.SetNet(gnd)
                forma, caja = tr.GetEffectiveShape(layer), tr.GetBoundingBox()
                caja.Inflate(MM(MARGEN))
                if any(ly == layer and bb.Intersects(caja) and forma.Collide(sh, MM(MARGEN)) for ly, bb, sh in otros):
                    continue
                tr.SetLocked(True)
                b.Add(tr)
                unidos += 1
                hecho = True
                break
            if hecho:
                break
        if not hecho:
            q = p.GetPosition()
            sin.append(f'{p.GetParentFootprint().GetReference()}.{p.GetNumber()} ({pcbnew.ToMM(q.x) - 100:.1f}, {pcbnew.ToMM(q.y) - 50:.1f})')
    return unidos, sin


def masa(pcbfile):
    b = pcbnew.LoadBoard(pcbfile)
    gnd = b.FindNet('GND')
    # Fuera los planos y el cosido de antes
    for z in list(b.Zones()):
        if not z.GetIsRuleArea() and z.GetNetname() == 'GND':
            b.Delete(z)
    # (las de cosido son las de GND fijas sin pista: las que llevan, de pairs.py, se quedan)
    puntas = {(p.x, p.y) for t in b.GetTracks() if not isinstance(t, pcbnew.PCB_VIA) and t.GetNetname() == 'GND'
              for p in (t.GetStart(), t.GetEnd())}
    for t in list(b.GetTracks()):
        if (isinstance(t, pcbnew.PCB_VIA) and t.GetNetname() == 'GND' and t.IsLocked()
                and (t.GetPosition().x, t.GetPosition().y) not in puntas):
            b.Delete(t)
    # Un pad con un solo radio de alivio térmico está conectado: los pequeños
    # quedan así a menudo entre pistas, y con alivio se sueldan a mano
    b.GetDesignSettings().m_MinResolvedSpokes = 1
    edge = b.GetBoardEdgesBoundingBox()
    # Los planos: todo el contorno, en las dos caras
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        z = pcbnew.ZONE(b)
        z.SetLayer(layer)
        z.SetNet(gnd)
        z.SetLocalClearance(MM(PLANO_SEP))
        z.SetMinThickness(MM(0.25))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetThermalReliefGap(MM(0.3))
        z.SetThermalReliefSpokeWidth(MM(0.4))
        z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
        z.SetAssignedPriority(0)
        o = z.Outline()
        o.NewOutline()
        for x, y in ((edge.GetLeft(), edge.GetTop()), (edge.GetRight(), edge.GetTop()),
                     (edge.GetRight(), edge.GetBottom()), (edge.GetLeft(), edge.GetBottom())):
            o.Append(x, y)
        b.Add(z)
    # El cosido: una rejilla de vías de GND donde no haya nada de otra red cerca
    via_d, via_drill = MM(0.6), MM(0.3)
    sep = MM(COSIDO_SEP) + via_d // 2
    obst = []                                            # (tipo, caja, red)
    for fp in b.GetFootprints():
        for p in fp.Pads():
            obst.append(('pad', p.GetBoundingBox(), p.GetNetname()))
        cy = fp.GetCourtyard(pcbnew.F_CrtYd)
        if cy.OutlineCount() and not fp.GetReference().startswith(('U1', 'U2', 'H')):
            obst.append(('patio', cy.BBox(), '*'))       # nada de vías debajo de las piezas SMD
        for z in fp.Zones():
            if z.GetIsRuleArea():
                obst.append(('veda', z.GetBoundingBox(), '*'))
        # los textos de serigrafía (la referencia y los de la huella): una vía encima no deja leerlos
        for t in [fp.Reference()] + [g for g in fp.GraphicalItems() if isinstance(g, pcbnew.PCB_TEXT)]:
            if t.IsVisible() and t.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
                obst.append(('texto', t.GetBoundingBox(), '*'))
    for t in b.GetDrawings():
        if isinstance(t, pcbnew.PCB_TEXT) and t.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            obst.append(('texto', t.GetBoundingBox(), '*'))
    areas =[z for z in b.Zones() if z.GetIsRuleArea() and z.GetDoNotAllowVias()]   # las de la placa, por su forma
    tracks = [t for t in b.GetTracks() if not isinstance(t, pcbnew.PCB_VIA)]
    vias = [t for t in b.GetTracks() if isinstance(t, pcbnew.PCB_VIA)]

    taladros = [(p.GetPosition(), max(p.GetDrillSize().x, p.GetDrillSize().y) // 2)
                for fp in b.GetFootprints() for p in fp.Pads() if p.GetDrillSize().x > 0]

    def libre(x, y, patios=True, sep=sep, textos=None):
        textos = patios if textos is None else textos
        for c, r in taladros:
            if ((c.x - x) ** 2 + (c.y - y) ** 2) ** 0.5 < r + via_drill // 2 + MM(TALADRO_SEP):
                return False
        for kind, bb, net in obst:
            if net == 'GND' or (kind == 'patio' and not patios) or (kind == 'texto' and not textos):
                continue
            if bb.GetLeft() - sep < x < bb.GetRight() + sep and bb.GetTop() - sep < y < bb.GetBottom() + sep:
                return False
        for z in areas:
            if z.Outline().Collide(pcbnew.VECTOR2I(int(x), int(y)), via_d // 2):
                return False
        for t in tracks:
            if t.GetNetname() != 'GND' and _seg_dist((x, y), t.GetStart(), t.GetEnd()) < sep + t.GetWidth() // 2:
                return False
        for v in vias:
            if ((v.GetPosition().x - x) ** 2 + (v.GetPosition().y - y) ** 2) ** 0.5 < sep + v.GetWidth(pcbnew.F_Cu) // 2:
                return False
        return True

    def poner(x, y):
        v = pcbnew.PCB_VIA(b)
        v.SetPosition(pcbnew.VECTOR2I(int(x), int(y)))
        v.SetWidth(via_d)
        v.SetDrill(via_drill)
        v.SetNet(gnd)
        v.SetLocked(True)                                # las de cosido, marcadas como fijas
        b.Add(v)
        vias.append(v)

    n = 0
    step = MM(COSIDO_PASO)
    x = edge.GetLeft() + MM(3)
    while x < edge.GetRight() - MM(3):
        y = edge.GetTop() + MM(3)
        while y < edge.GetBottom() - MM(3):
            if libre(x, y):
                poner(x, y)
                n += 1
            y += step
        x += step
    # La costura junto a los pares: a los dos lados, cada COSIDO_PAR mm, que el cobre de masa de
    # al lado del par quede unido al plano de debajo
    par = 0
    for t in tracks:
        if not (t.IsLocked() and t.GetNetClassName() in ('HDMI', 'USB')):
            continue
        a, c = t.GetStart(), t.GetEnd()
        L = ((c.x - a.x) ** 2 + (c.y - a.y) ** 2) ** 0.5
        if L < MM(0.5):
            continue
        ux, uy = (c.x - a.x) / L, (c.y - a.y) / L
        s = MM(0.25)
        while s < L:
            for lado in (1, -1):
                x = a.x + ux * s + uy * lado * MM(COSIDO_PAR_SEP)
                y = a.y + uy * s - ux * lado * MM(COSIDO_PAR_SEP)
                lejos = all(((v.GetPosition().x - x) ** 2 + (v.GetPosition().y - y) ** 2) ** 0.5 >= MM(COSIDO_PAR)
                            for v in vias if v.GetNetname() == 'GND')
                if lejos and libre(x, y):
                    poner(x, y)
                    par += 1
            s += MM(0.25)
    pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    # Las islas: los trozos de plano que no son el grande de su cara (los que
    # quedan, porque tocan algún pad de GND) llevan una vía donde caiga sobre
    # el plano de la otra cara
    planos = {z.GetLayer(): z for z in b.Zones() if not z.GetIsRuleArea() and z.GetNetname() == 'GND'}
    r = via_d // 2
    islas, sin = 0, []
    for layer, z in planos.items():
        mio = z.GetFilledPolysList(layer)
        otro = planos[pcbnew.B_Cu if layer == pcbnew.F_Cu else pcbnew.F_Cu].GetFilledPolysList(
            pcbnew.B_Cu if layer == pcbnew.F_Cu else pcbnew.F_Cu)
        if not mio.OutlineCount():
            continue
        grande = max(range(mio.OutlineCount()), key=lambda i: mio.Outline(i).Area())
        for i in range(mio.OutlineCount()):
            if i == grande:
                continue
            bb = mio.Outline(i).BBox()
            hecho = False
            for textos in (True, False):         # mejor donde no pise un texto de serigrafía; si no, donde quepa
                yy = bb.GetTop()
                while yy <= bb.GetBottom() and not hecho:
                    xx = bb.GetLeft()
                    while xx <= bb.GetRight() and not hecho:
                        pts = [pcbnew.VECTOR2I(int(xx + dx), int(yy + dy))
                               for dx, dy in ((0, 0), (r, 0), (-r, 0), (0, r), (0, -r))]
                        if (all(mio.Contains(q, i) for q in pts) and all(otro.Contains(q) for q in pts)
                                and libre(xx, yy, patios=False, sep=MM(MARGEN) + via_d // 2, textos=textos)):
                            poner(xx, yy)                # (el margen justo)
                            islas += 1
                            hecho = True
                        xx += MM(0.1)
                    yy += MM(0.1)
                if hecho:
                    break
            if not hecho:
                c = bb.Centre()
                sin.append(f'{b.GetLayerName(layer)} ({pcbnew.ToMM(c.x) - 100:.1f}, {pcbnew.ToMM(c.y) - 50:.1f})')
    if islas:
        pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    # Las de cosido que no caen en el plano de las dos caras (entre pistas, el relleno no llega) no unen nada
    sueltas = 0
    for v in list(b.GetTracks()):
        if (isinstance(v, pcbnew.PCB_VIA) and v.GetNetname() == 'GND' and v.IsLocked()
                and (v.GetPosition().x, v.GetPosition().y) not in puntas
                and not all(planos[l].GetFilledPolysList(l).Contains(v.GetPosition()) for l in planos)):
            b.Delete(v)
            sueltas += 1
    if sueltas:
        pcbnew.ZONE_FILLER(b).Fill(b.Zones())
        print(f'{sueltas} vías de cosido sin plano en las dos caras, fuera')
    unidos, sin_unir = unir_masa(b)
    if unidos:
        pcbnew.ZONE_FILLER(b).Fill(b.Zones())
        print(f'{unidos} pads de masa aislados, unidos al plano con un tramo')
    if sin_unir:
        print('pads de masa aislados, sin camino al plano:', ', '.join(sin_unir))
    pcbnew.SaveBoard(pcbfile, b)
    print(f'masa: planos en F.Cu y B.Cu, {n} vías de cosido, {par} junto a los pares, {islas} en islas')
    if sin:
        print('islas sin sitio para una vía:', ', '.join(sin))


def limpiar(pcbfile):
    """Antes de rutar de nuevo: fuera lo que rutó Freerouting la vez anterior (lo que no está fijo) y los
    planos; lo trazado a mano (pairs.py, fijo) se queda."""
    b = pcbnew.LoadBoard(pcbfile)
    n = 0
    for t in list(b.GetTracks()):
        if not t.IsLocked():
            b.Delete(t)
            n += 1
    for z in list(b.Zones()):
        if not z.GetIsRuleArea() and z.GetNetname() == 'GND':
            b.Delete(z)
    pcbnew.SaveBoard(pcbfile, b)
    print(f'{n} pistas y vías de antes, fuera')


def main(cmd, pcbfile):
    here = os.path.dirname(os.path.abspath(pcbfile))
    d, s = os.path.join(here, 'zxv.dsn'), os.path.join(here, 'zxv.ses')
    if cmd == 'auto':
        limpiar(pcbfile)
    if cmd in ('dsn', 'auto'):
        dsn(pcbfile, d)
    if cmd in ('fr', 'auto'):
        freerouting(d, s)
    if cmd in ('ses', 'auto'):
        ses(pcbfile, s)
    if cmd in ('ses', 'auto', 'masa'):
        masa(pcbfile)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
