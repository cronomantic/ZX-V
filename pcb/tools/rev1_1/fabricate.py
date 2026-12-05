"""fabricate.py - Los ficheros para fabricar y montar la placa de ZX-V, revisión 1.1, con cualquier fabricante,
y la comprobación de que están bien (contra la placa, no contra lo que dice kicad-cli al terminar).

    python pcb/tools/rev1_1/fabricate.py            genera pcb/fabrication_v1.1 y lo comprueba
    python pcb/tools/rev1_1/fabricate.py --check    solo comprueba lo que ya hay

La revisión 1.1 es un diseño de referencia: no se ha fabricado ni probado (D125). Sale en
`pcb/fabrication_v1.1/`:

- `zxv-gerber.zip` (y la carpeta `gerber/`): los Gerber (dos capas, máscara, serigrafía, pasta y contorno), los
  taladros (Excellon, mm; metalizados y no, aparte) y el fichero de trabajo. El origen, la esquina delantera
  izquierda de la placa (abajo a la izquierda en el visor), el mismo que el de las posiciones.
- `zxv-bom.csv`: la lista de material genérica, en el formato que pide PCBWay para el montaje «turn-key» (que vale
  para casi cualquier montador: compra por el número del fabricante): línea, cantidad, referencias, número,
  descripción, encapsulado, tipo (SMD, THT o mixta), fabricante, número del fabricante (MPN), número del
  distribuidor, y una segunda fuente. Las piezas que pone quien la monta van marcadas en «Notes». Sale de las
  piezas de la placa y de `piezas.py`.
- `zxv-centroid.csv`: dónde va cada pieza SMD (Designator, Mid X, Mid Y, Layer, Rotation), en mm desde el
  origen de los Gerber, con el giro de KiCad.
- `zxv-assembly.pdf`: el plano de montaje (el cuerpo, los pads y la referencia de cada pieza, y el contorno).
- `zxv-schematic.pdf`: el esquema.
- `jlcpcb/`: lo mismo para JLCPCB, con sus números LCSC y sus columnas: `zxv-bom-jlcpcb.csv` (una fila por número
  LCSC) y `zxv-cpl-jlcpcb.csv`. Solo lo SMD (lo THT y las Pico, a mano), con el giro de la huella de JLCPCB.

**El giro de JLCPCB.** JLCPCB coloca cada pieza según su propia huella (la de EasyEDA), que no siempre está girada
como la de KiCad ni tiene el origen en el mismo sitio. GIRO_JLC dice, por huella, cuánto girar la de JLCPCB y dónde
cae su origen en la nuestra (medido pad a pad). POR_MIRAR: las que no se pudieron medir (su huella de EasyEDA no se
pudo bajar): van con 0° y hay que mirarlas en la vista previa del pedido.
"""
import csv
import io
import json
import math
import os
import re
import subprocess
import sys
import tempfile
import zipfile

sys.stdout.reconfigure(encoding='utf-8')

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import piezas as PZ                                       # noqa: E402

PROY = os.path.join(TOOLS, '..', '..', 'ZX-V', 'ZX-V_v1.1')
FAB = os.path.normpath(os.path.join(TOOLS, '..', '..', 'fabrication_v1.1'))
JLC = os.path.join(FAB, 'jlcpcb')
PCB = os.path.join(PROY, 'ZX-V_v1.1.kicad_pcb')
SCH = os.path.join(PROY, 'ZX-V_v1.1.kicad_sch')
CLI = os.environ.get('KICAD_CLI', r'C:\KiCad\10.0\bin\kicad-cli.exe')
PY = os.environ.get('KICAD_PYTHON', r'C:\KiCad\10.0\bin\python.exe')
NOMBRE = 'ZX-V_v1.1'
W, H = 100.0, 100.0

CAPAS = 'F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts'
CPL_CAB = 'Designator,Mid X,Mid Y,Layer,Rotation'
BOM_CAB = ('Item,Qty,Designator,Part Number,Description,Package,Type,Manufacturer,Manufacturer Part Number,'
           'Distributor,Distributor Part Number,Alt Manufacturer,Alt Manufacturer Part Number,Alt Distributor,'
           'Alt Distributor Part Number,Notes')
# El paréntesis de la columna del BOM de JLCPCB es el ancho (U+FF08/FF09), como en su plantilla
JLC_PIEZA = 'JLCPCB Part #' + chr(0xFF08) + 'optional' + chr(0xFF09)
JLC_BOM_CAB = 'Comment,Designator,Footprint,' + JLC_PIEZA

# Lo que pone quien la monta (aunque el montador pudiera): las Pico (se compran aparte; la de la CPU, en zócalo si
# es una Pico 2 W), los LED (su altura decide si asoman por la caja), J5 (su sitio contra el borde) y J6 (sin montar)
NOTAS = {'U1': 'Not placed: Raspberry Pi Pico 2 or Pico 2 W, fitted by the builder (soldered flush or in sockets)',
         'U2': 'Not placed: Raspberry Pi Pico 2, fitted by the builder (soldered flush or in sockets)',
         'LED': 'Not placed: fitted by the builder (legs bent 90 deg, 2 mm above the board; tip 1 mm out of the case)',
         'J5': 'Not placed: fitted by the builder (pins through the case slot)',
         'J6': 'Not fitted (optional)'}

# huella: (giro que se suma, (x, y) del origen de la de JLCPCB en la nuestra, en mm)
GIRO_JLC = {
    'SOT-23': (180, (0.0, 0.0)),                                   # Q1, D4 (los de la revisión 1)
    'SOIC-8_3.9x4.9mm_P1.27mm': (270, (0.0, 0.0)),                 # U3 (probado en la revisión 1)
    'D_SOD-123': (0, (0.0, 0.0)),                                  # D1-D3
    'Crystal_SMD_3215-2Pin_3.2x1.5mm_HandSolder': (180, (0.0, 0.0)),   # Y1 (sin polaridad)
    'microSD_HC_Hirose_DM3AT-SF-PEJM5': (0, (-0.075, -0.175)),     # J3 (el de la revisión 1)
    'SOT-23-6': (270, (0.0, 0.0)),                                 # D5 (medido con C21713975, otro USBLC6 con la misma huella)
    # J7: la huella de EasyEDA del HC-HDMI0019T-1 (C7501809), la que usaba la revisión 1 (zxv:HDMI_A_HC-HDMI0019T-1),
    # girada 90° casa con la de Molex: los 19 pads de señal a 0,025 mm y las patas a 0,04 (27-11-2026)
    'HDMI_A_Molex_208658-1001_Horizontal': (90, (0.02, 0.0)),
    'BatteryHolder_CR2032-BS-6-1': (0, (0.0, 0.0)),                # BT1: la huella es la de EasyEDA (revisión 1)
}
# Las que no se pudieron medir (su huella de EasyEDA no se pudo bajar): 0°, y a mirar en la vista previa
POR_MIRAR = {
    'USB_C_Receptacle_GCT_USB4125-xx-x_6P_TopMnt_Horizontal': 'J1: que los seis pads caigan sobre los suyos y la boca dé al borde de atrás',
    'CP_Elec_6.3x7.7': 'C22: el + (la marca) a la derecha, hacia el VBUS (uno de 6,3 × 5,4, medido, iba a 0°)',
}
# Las de dos pads sin polaridad: da igual a 0 que a 180°
SIN_POLARIDAD = ('C_', 'R_', 'Fuse_', 'L_')
# Las líneas con la fecha de cuando se hicieron, que cambian cada vez
FECHA = re.compile(r'CreationDate|^G04 Created by|^; DRILL file .* date |^%TF\.CreationDate')


def cli(args):
    r = subprocess.run([CLI] + args, capture_output=True)
    if r.returncode != 0:
        print(r.stdout.decode('utf-8', 'replace')[-600:], r.stderr.decode('utf-8', 'replace')[-600:])
        raise SystemExit('kicad-cli falló: ' + ' '.join(args[:3]))


PIEZAS = r'''
import pcbnew, json, sys
b = pcbnew.LoadBoard(sys.argv[1])
o = b.GetDesignSettings().GetAuxOrigin()
out = []
for f in b.GetFootprints():
    if f.IsBoardOnly():
        continue
    lc = f.GetField('LCSC')
    p = f.GetPosition()
    pth = any(q.GetAttribute() == pcbnew.PAD_ATTRIB_PTH and q.GetNumber() != '' for q in f.Pads())
    out.append(dict(ref=f.GetReference(), valor=f.GetValue(), huella=f.GetFPID().GetUniStringLibItemName(),
                    lcsc=lc.GetText() if lc else '', smd=bool(f.GetAttributes() & pcbnew.FP_SMD), pth=pth,
                    dnp=f.IsDNP(), x=pcbnew.ToMM(p.x - o.x), y=pcbnew.ToMM(o.y - p.y), giro=f.GetOrientationDegrees(),
                    pads=len(f.Pads()), cara='Top' if f.GetLayer() == pcbnew.F_Cu else 'Bottom'))
print(json.dumps(out))
'''


def piezas():
    """Las piezas de la placa, con el Python de KiCad (el de este script puede ser otro). x, y: mm desde el origen
    auxiliar (la esquina delantera izquierda), y hacia arriba: el sistema de los Gerber."""
    r = subprocess.run([PY, '-c', PIEZAS, PCB], capture_output=True)
    linea = [l for l in r.stdout.decode('utf-8', 'replace').splitlines() if l.startswith('[')]
    if not linea:
        print(r.stderr.decode('utf-8', 'replace')[-800:])
        raise SystemExit('no se pudo leer la placa')
    return json.loads(linea[-1])


def clave(ref):
    m = re.match(r'([A-Z]+)(\d+)', ref)
    return (m.group(1), int(m.group(2))) if m else (ref, 0)


def tipo(p):
    if p['smd']:
        return 'Hybrid' if p['pth'] else 'SMD'
    return 'THT'


def girar(x, y, a):
    """El giro de KiCad (positivo en sentido antihorario a la vista), con y hacia arriba."""
    c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
    return x * c - y * s, x * s + y * c


def fmt_giro(r):
    r %= 360
    return ('%d' % r) if r == int(r) else '%.2f' % r


# ---------------------------------------------------------------- el paquete genérico

def bom(ps, ruta):
    grupos = {}
    for p in ps:
        grupos.setdefault(p['lcsc'] or p['ref'], []).append(p)
    filas = sorted(grupos.items(), key=lambda kv: clave(sorted(kv[1], key=lambda p: clave(p['ref']))[0]['ref']))
    with io.open(ruta, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(BOM_CAB.split(','))
        for i, (k, grupo) in enumerate(filas, 1):
            grupo.sort(key=lambda p: clave(p['ref']))
            p = grupo[0]
            desc, fuentes = PZ.PIEZAS[k]
            a = fuentes[0]
            b = fuentes[1] if len(fuentes) > 1 else ('', '', '', '', '')
            nota = NOTAS.get(p['ref']) or (NOTAS['LED'] if p['ref'].startswith('LED') else '')
            if p['dnp'] and not nota:
                raise SystemExit(f'{p["ref"]}: DNP sin nota')
            w.writerow([i, len(grupo), ' '.join(q['ref'] for q in grupo), a[1] or p['valor'], desc, p['huella'],
                        tipo(p), a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], nota])


def centroid(ps, ruta):
    with io.open(ruta, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(CPL_CAB.split(','))
        for p in sorted((p for p in ps if p['smd'] and not p['dnp']), key=lambda p: clave(p['ref'])):
            w.writerow([p['ref'], '%.4f' % p['x'], '%.4f' % p['y'], p['cara'], fmt_giro(p['giro'])])


# ---------------------------------------------------------------- el de JLCPCB

def jlc_montadas(ps):
    """Lo que monta JLCPCB: lo SMD que no es DNP (lo THT, a mano: la revisión 1.1 no depende de su montaje)."""
    return sorted((p for p in ps if p['smd'] and not p['dnp']), key=lambda p: clave(p['ref']))


def jlc_cpl(ps, ruta):
    with io.open(ruta, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(CPL_CAB.split(','))
        for p in jlc_montadas(ps):
            giro, (tx, ty) = GIRO_JLC.get(p['huella'], (0, (0.0, 0.0)))
            dx, dy = girar(tx, -ty, p['giro'])             # (tx, ty: en la huella, con y hacia abajo)
            w.writerow([p['ref'], '%.4fmm' % (p['x'] + dx), '%.4fmm' % (p['y'] + dy), p['cara'],
                        fmt_giro(p['giro'] + giro)])


def jlc_bom(ps, ruta):
    filas = {}
    for p in jlc_montadas(ps):
        filas.setdefault(p['lcsc'], []).append(p)
    with io.open(ruta, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(JLC_BOM_CAB.split(','))
        for lcsc, grupo in sorted(filas.items(), key=lambda kv: clave(kv[1][0]['ref'])):
            w.writerow([grupo[0]['valor'], ','.join(p['ref'] for p in grupo), grupo[0]['huella'], lcsc])


# ---------------------------------------------------------------- generar y comprobar

def gerbers(gerb):
    """Los Gerber y los taladros de la placa, en gerb, con el origen en el auxiliar (la esquina delantera izquierda)."""
    cli(['pcb', 'export', 'gerbers', '--layers', CAPAS, '--subtract-soldermask', '--no-protel-ext',
         '--use-drill-file-origin', '-o', gerb, PCB])
    cli(['pcb', 'export', 'drill', '--format', 'excellon', '--drill-origin', 'plot', '--excellon-units', 'mm',
         '--excellon-separate-th', '--generate-map', '--map-format', 'gerberx2', '-o', gerb, PCB])


def sin_fecha(ruta):
    return [l for l in io.open(ruta, encoding='utf-8', errors='replace').read().splitlines() if not FECHA.search(l)]


def ficheros(ps, d, dj):
    bom(ps, os.path.join(d, 'zxv-bom.csv'))
    centroid(ps, os.path.join(d, 'zxv-centroid.csv'))
    jlc_bom(ps, os.path.join(dj, 'zxv-bom-jlcpcb.csv'))
    jlc_cpl(ps, os.path.join(dj, 'zxv-cpl-jlcpcb.csv'))


def generar():
    os.makedirs(JLC, exist_ok=True)
    gerb = os.path.join(FAB, 'gerber')
    os.makedirs(gerb, exist_ok=True)
    for f in os.listdir(gerb):
        os.remove(os.path.join(gerb, f))
    gerbers(gerb)
    with zipfile.ZipFile(os.path.join(FAB, 'zxv-gerber.zip'), 'w', zipfile.ZIP_DEFLATED) as zf:
        for f in sorted(os.listdir(gerb)):
            zf.write(os.path.join(gerb, f), f)
    ficheros(piezas(), FAB, JLC)
    # El plano de montaje: el cuerpo, los pads y la referencia de cada pieza y el contorno, en negro, a toda la hoja
    cli(['pcb', 'export', 'pdf', '--layers', 'F.Fab,Edge.Cuts', '--mode-single', '--black-and-white', '--scale', '0',
         '--exclude-value', '--sketch-pads-on-fab-layers', '-o', os.path.join(FAB, 'zxv-assembly.pdf'), PCB])
    cli(['sch', 'export', 'pdf', '-o', os.path.join(FAB, 'zxv-schematic.pdf'), SCH])


def comprobar():
    ok = True

    def di(nombre, bien, detalle):
        print('   %-34s %-3s %s' % (nombre, 'ok' if bien else 'NO', detalle))
        return bien

    gerb = os.path.join(FAB, 'gerber')
    for c in ('F_Cu', 'B_Cu', 'F_Paste', 'B_Paste', 'F_Silkscreen', 'B_Silkscreen', 'F_Mask', 'B_Mask', 'Edge_Cuts'):
        p = os.path.join(gerb, '%s-%s.gbr' % (NOMBRE, c))
        n = os.path.getsize(p) if os.path.exists(p) else 0
        ops = len(re.findall(r'D0[123]\*', io.open(p, encoding='utf-8', errors='replace').read())) if n else 0
        ok &= di('capa %s' % c, n > 0 and (ops > 0 or c == 'B_Paste'), '%d bytes, %d trazos' % (n, ops))

    g = io.open(os.path.join(gerb, '%s-Edge_Cuts.gbr' % NOMBRE), encoding='utf-8').read()
    dec = int(re.search(r'%FSLAX\d(\d)', g).group(1))
    pts = [(int(x) / 10 ** dec, int(y) / 10 ** dec) for x, y in re.findall(r'^X(-?\d+)Y(-?\d+)D0[123]\*', g, re.M)]
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    ok &= di('contorno', abs(max(xs) - min(xs) - W) < 0.15 and abs(max(ys) - min(ys) - H) < 0.15
             and abs(min(xs)) < 0.15 and abs(min(ys)) < 0.15,
             '%.2f x %.2f mm, desde (%.2f, %.2f)' % (max(xs) - min(xs), max(ys) - min(ys), min(xs), min(ys)))
    taladros = sum(len(re.findall(r'^X[-\d.]+Y[-\d.]+', io.open(os.path.join(gerb, f), encoding='utf-8').read(),
                                  re.M)) for f in os.listdir(gerb) if f.endswith('.drl'))
    ok &= di('taladros', taladros > 300, '%d en los ficheros de taladro' % taladros)
    drl = sorted(f for f in os.listdir(gerb) if f.endswith('.drl'))
    ok &= di('metalizados y sin metalizar', drl == ['%s-NPTH.drl' % NOMBRE, '%s-PTH.drl' % NOMBRE], ', '.join(drl))
    j = json.load(io.open(os.path.join(gerb, '%s-job.gbrjob' % NOMBRE), encoding='utf-8'))
    gs = j['GeneralSpecs']
    ok &= di('fichero de trabajo', gs['LayerNumber'] == 2,
             '%d capas, %.1f x %.1f mm, %s mm de grueso' % (gs['LayerNumber'], gs['Size']['X'], gs['Size']['Y'],
                                                            gs['BoardThickness']))
    with zipfile.ZipFile(os.path.join(FAB, 'zxv-gerber.zip')) as zf:
        dentro = set(zf.namelist())
    ok &= di('zip', dentro == set(os.listdir(gerb)), '%d ficheros' % len(dentro))

    ps = piezas()
    # El BOM genérico: todas las piezas, una vez cada una, cada fila con su número y dos fuentes
    ruta = os.path.join(FAB, 'zxv-bom.csv')
    cab = io.open(ruta, encoding='utf-8').readline().strip()
    filas = list(csv.DictReader(io.open(ruta, encoding='utf-8'))) if cab == BOM_CAB else []
    refs = [r for f in filas for r in f['Designator'].split()]
    todas = {p['ref'] for p in ps}
    ok &= di('BOM: piezas', cab == BOM_CAB and sorted(refs) == sorted(todas) and len(refs) == len(set(refs)),
             '%d filas, %d piezas; faltan %s, sobran %s' % (len(filas), len(refs), sorted(todas - set(refs)) or '-',
                                                          sorted(set(refs) - todas) or '-'))
    sin2 = [f['Designator'] for f in filas if not f['Alt Manufacturer'] and not f['Notes']]
    ok &= di('BOM: dos fuentes', not sin2, 'con una sola: %s' % (sin2 or '-'))
    ok &= di('BOM: MPN', all(f['Manufacturer Part Number'] for f in filas if not f['Notes'].startswith('Not')),
             'cada fila montada con su número de fabricante')
    # Las posiciones: lo SMD montado, ni más ni menos
    ruta = os.path.join(FAB, 'zxv-centroid.csv')
    cab = io.open(ruta, encoding='utf-8').readline().strip()
    cf = list(csv.DictReader(io.open(ruta, encoding='utf-8'))) if cab == CPL_CAB else []
    van = {p['ref'] for p in ps if p['smd'] and not p['dnp']}
    hay = {r['Designator'] for r in cf}
    dentro = all(0 <= float(r['Mid X']) <= W and 0 <= float(r['Mid Y']) <= H for r in cf)
    ok &= di('posiciones', cab == CPL_CAB and hay == van and dentro,
             '%d SMD, todas dentro de la placa: %s' % (len(hay), 'sí' if dentro else 'NO'))

    # JLCPCB
    ruta = os.path.join(JLC, 'zxv-cpl-jlcpcb.csv')
    cab = io.open(ruta, encoding='utf-8').readline().strip()
    jf = list(csv.DictReader(io.open(ruta, encoding='utf-8'))) if cab == CPL_CAB else []
    giros = [float(r['Rotation']) for r in jf] or [0.0]
    ok &= di('JLCPCB: CPL', cab == CPL_CAB and {r['Designator'] for r in jf} == van and 0 <= min(giros)
             and max(giros) < 360 and all(r['Mid X'].endswith('mm') for r in jf), '%d piezas' % len(jf))
    sin = sorted(p['ref'] for p in jlc_montadas(ps) if not p['lcsc'])
    ok &= di('JLCPCB: LCSC', not sin, 'sin número: %s' % (sin or '-'))
    ruta = os.path.join(JLC, 'zxv-bom-jlcpcb.csv')
    cab = io.open(ruta, encoding='utf-8').readline().strip()
    en = {}
    if cab == JLC_BOM_CAB:
        for r in csv.DictReader(io.open(ruta, encoding='utf-8')):
            for ref in r['Designator'].split(','):
                en[ref] = r[JLC_PIEZA]
    ok &= di('JLCPCB: BOM', cab == JLC_BOM_CAB and set(en) == van,
             '%d números LCSC para %d piezas' % (len(set(en.values())), len(en)))
    nuevas = sorted({p['huella'] for p in jlc_montadas(ps) if p['huella'] not in GIRO_JLC and p['huella'] not in POR_MIRAR
                     and (p['pads'] > 2 or not p['huella'].startswith(SIN_POLARIDAD))})
    ok &= di('JLCPCB: giros', not nuevas, 'sin medir ni en POR_MIRAR: %s' % (nuevas or '-'))
    print('   %-34s     %s' % ('JLCPCB: por mirar en la vista previa', '; '.join(POR_MIRAR.values())))

    # Al día con la placa: lo mismo que saldría ahora, salvo las fechas
    with tempfile.TemporaryDirectory() as tmp:
        gerbers(tmp)
        viejos = sorted(f for f in os.listdir(tmp)
                        if not os.path.exists(os.path.join(gerb, f))
                        or sin_fecha(os.path.join(tmp, f)) != sin_fecha(os.path.join(gerb, f)))
        os.makedirs(os.path.join(tmp, 'j'))
        ficheros(ps, tmp, os.path.join(tmp, 'j'))
        for f, d in (('zxv-bom.csv', FAB), ('zxv-centroid.csv', FAB), ('zxv-bom-jlcpcb.csv', JLC),
                     ('zxv-cpl-jlcpcb.csv', JLC)):
            t = os.path.join(tmp, 'j' if d == JLC else '', f)
            if sin_fecha(t) != sin_fecha(os.path.join(d, f)):
                viejos.append(f)
    ok &= di('al día con la placa', not viejos, 'distintos de la placa: %s' % (viejos or '-'))
    for f, minimo in (('zxv-schematic.pdf', 50000), ('zxv-assembly.pdf', 20000)):
        p = os.path.join(FAB, f)
        ok &= di(f, os.path.exists(p) and os.path.getsize(p) > minimo,
                 '%d bytes' % (os.path.getsize(p) if os.path.exists(p) else 0))
    return ok


if __name__ == '__main__':
    if '--check' not in sys.argv:
        generar()
    print('PAQUETES DE FABRICACIÓN, comprobados contra la placa')
    raise SystemExit(0 if comprobar() else 1)
