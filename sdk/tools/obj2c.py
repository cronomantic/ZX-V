#!/usr/bin/env python3
# SPDX-License-Identifier: MIT (como el SDK, sdk/LICENSE).
"""Convierte un modelo Wavefront .obj (el de Blender y casi todos los
programas de 3D) en C para zxv_3d.h.

    obj2c.py MODELO.obj SALIDA.c NOMBRE [opciones]

Sale const zxv_3d_model NOMBRE, un solo bloque de datos (zxv_3d.h, D220): los
vértices en enteros de 16 bits, en trozos de hasta --chunk (256; de 32 a
256, no más que ZXV_3D_CHUNK del programa), y las caras con sus colores y
los índices de sus vértices en un byte, dentro de su trozo; los vértices que
usan caras de dos trozos, en los dos. Las caras no convexas (una L, una sierra) y las de más de
32 lados se parten en triángulos (cortando orejas) que luego se juntan en
trozos convexos de hasta 32 lados; las que no tienen área se quitan. El
modelo se centra (sin --keep-origin) y se escala para que su lado más largo
mida --size (en unidades del mundo, por defecto 2). Se pasa del .obj (y
arriba, z hacia la cámara) al de zxv_3d (z hacia delante) dándole la vuelta
a la z; como así el modelo se ve igual, las caras del .obj (en el sentido
contrario al reloj vistas desde fuera) se dan la vuelta para quedar en el
del reloj.

Los colores de cada cara salen de su material (usemtl):
  - un material llamado zxv_OSCURO_CLARO (zxv_1_9, por ejemplo), esos
    colores de ZX-V; con _two, _flat o _decal detrás (zxv_2_10_two), esas
    opciones (abajo);
  - si no, el color difuso (Kd) de su .mtl (mtllib): el más parecido de los
    16 y su pareja (el mismo color con brillo y sin él) son el claro y el
    oscuro;
  - --mat NOMBRE=OSCURO,CLARO[,two][,flat][,decal] para cambiar uno: two, se
    ve por los dos lados; flat, sin luz; decal, va pegado encima de otra
    cara (una puerta en una pared) y se dibuja después de ella (sale justo
    detrás de su cara, la del mismo lado y en su plano, aunque en el .obj
    esté en otro sitio);
  - sin material, --default OSCURO,CLARO (por defecto 1,9: azul).

Opciones: --size S, --keep-origin, --mat ..., --default ..., --two-sided
(todas las caras, de los dos lados), --bsp, --bsp-whole, --chunk N.

Con --bsp, el árbol de las caras (en el bloque, con ZXV_3D_HAS_BSP): las
caras se ordenan en un árbol por sus planos (partiendo las que se cruzan con
el plano de otra), y zxv_3d dibuja el modelo en el orden correcto desde
cualquier lado, aunque tenga caras grandes o no sea convexo, y sin mezclarlo
con los demás. También con --bas (D220). Con --bsp-whole (D221), el
árbol se hace de otra forma: el casco de una sala primero, sin partir caras
si se puede y, si hay que partir, sin juntas en T (las rendijas de puntos
que dejan); para lo que con --bsp sale con rendijas. --bsp, como siempre.

Con --bas, sale ZX Basic para zxv3d.bas (en el fork de ZX Basic, ZX-V D111)
en lugar de C: el mismo bloque en la matriz NOMBRE (UByte) y el SUB
NOMBRE_model(n), que lo pone como el modelo n de MODEL3D:

    obj2c.py casa.obj casa.bas casa --bas
    #include "casa.bas"
    casa_model(0)
"""
import math
import os
import re
import sys

# La cabecera del bloque de zxv_3d.h (D221): la firma "ZX3D", su versión y lo
# que ocupa.
MAGIC = 0x4433585A                                      # "ZX3D" en little-endian
VERSION = 1
HEAD = 32

# Los 16 colores de siempre (spec §4.1): el nivel normal es 0xD7.
PALETTE = []
for i in range(16):
    lv = 0xFF if i & 8 else 0xD7
    PALETTE.append(((lv if i & 2 else 0), (lv if i & 4 else 0), (lv if i & 1 else 0)))


def die(msg):
    raise SystemExit("obj2c: " + msg)


def nearest(rgb):
    best, bi = None, 0
    for i, p in enumerate(PALETTE):
        if i == 8:                                      # el negro brillante es el negro
            continue
        d = sum((a - b) ** 2 for a, b in zip(rgb, p))
        if best is None or d < best:
            best, bi = d, i
    return bi


def colours_of_kd(kd):
    """El más parecido y su pareja del mismo color: con brillo, el claro (y sin
    brillo, el oscuro); sin brillo, el oscuro (y con brillo, el claro)."""
    c = nearest(tuple(max(0, min(255, round(v * 255))) for v in kd))
    if c == 0:
        return 0, 0
    return (c - 8, c) if c >= 9 else (c, c + 8)


def read_mtl(path):
    mats, cur = {}, None
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            for line in f:
                p = line.split()
                if not p:
                    continue
                if p[0] == "newmtl":
                    cur = " ".join(p[1:])
                elif p[0] == "Kd" and cur is not None and len(p) >= 4:
                    mats[cur] = tuple(float(v) for v in p[1:4])
    except OSError:
        print(f"obj2c: aviso: no se puede leer {path}", file=sys.stderr)
    return mats


# --- Caras: convexas o no, partirlas --------------------------------------------------

def newell(p):
    """La normal de toda la cara (Newell): vale también con vértices en línea
    o una cara no convexa."""
    n = [0, 0, 0]
    for i in range(len(p)):
        a, b = p[i], p[(i + 1) % len(p)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2])
        n[1] += (a[2] - b[2]) * (a[0] + b[0])
        n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return n


class Flat:
    """Los vértices de una cara vistos en el plano en que más se ven (sin el
    eje de la componente más larga de la normal; u y v, los otros dos en
    orden) y s, el sentido, como en zxv_3d (lib/3d.c), con enteros exactos."""

    def __init__(self, p):
        n = newell(p)
        drop = max(range(3), key=lambda k: abs(n[k]))
        self.p, self.u, self.v = p, (drop + 1) % 3, (drop + 2) % 3
        self.s = (n[drop] > 0) - (n[drop] < 0)

    def cross(self, ia, ib, ic):
        a, b, c, u, v = self.p[ia], self.p[ib], self.p[ic], self.u, self.v
        return ((b[u] - a[u]) * (c[v] - a[v]) - (b[v] - a[v]) * (c[u] - a[u])) * self.s

    def convex(self, ring):
        """¿Convexo el polígono de esos vértices? Todas las vueltas hacia el
        mismo lado y una sola vuelta entera (una estrella da dos)."""
        n, changes, first, last = len(ring), 0, 0, 0
        for i in range(n):
            if self.cross(ring[i - 1], ring[i], ring[(i + 1) % n]) < 0:
                return False
            du = self.p[ring[(i + 1) % n]][self.u] - self.p[ring[i]][self.u]
            sg = (du > 0) - (du < 0)
            if sg:
                if not first:
                    first = sg
                elif sg != last:
                    changes += 1
                last = sg
        if first and first != last:
            changes += 1
        return changes <= 2

    def in_tri(self, ip, ia, ib, ic):
        p = self.p[ip]
        if any(p == self.p[k] for k in (ia, ib, ic)):
            return False
        return self.cross(ia, ib, ip) >= 0 and self.cross(ib, ic, ip) >= 0 and self.cross(ic, ia, ip) >= 0

    def crosses_itself(self):
        """¿Se cruzan dos lados que no son vecinos?"""
        n, u, v = len(self.p), self.u, self.v

        def orient(a, b, c):
            d = (b[u] - a[u]) * (c[v] - a[v]) - (b[v] - a[v]) * (c[u] - a[u])
            return (d > 0) - (d < 0)
        for i in range(n):
            a, b = self.p[i], self.p[(i + 1) % n]
            for j in range(i + 2, n):
                if i == 0 and j == n - 1:
                    continue
                c, d = self.p[j], self.p[(j + 1) % n]
                if orient(a, b, c) * orient(a, b, d) < 0 and orient(c, d, a) * orient(c, d, b) < 0:
                    return True
        return False

    def triangles(self):
        """Cortando orejas (un vértice convexo sin otro dentro de su
        triángulo); los vértices en línea se quitan sin triángulo. Si no hay
        oreja (se cruza consigo misma), por cualquier vértice."""
        w, out = list(range(len(self.p))), []
        while len(w) >= 3:
            m, pick, any_ = len(w), None, None
            for i in range(m):
                ia, ib, ic = w[i - 1], w[i], w[(i + 1) % m]
                cr = self.cross(ia, ib, ic)
                if cr < 0:
                    continue
                if any_ is None:
                    any_ = i
                if cr == 0 or m == 3 or not any(self.in_tri(k, ia, ib, ic) for k in w if k not in (ia, ib, ic)):
                    pick = i
                    break
            if pick is None:
                pick = any_ if any_ is not None else 0
            ia, ib, ic = w[pick - 1], w[pick], w[(pick + 1) % m]
            if self.cross(ia, ib, ic):
                out.append([ia, ib, ic])
            if m == 3:
                break
            del w[pick]
        return out

    def pieces(self, most):
        """La cara en trozos convexos de hasta most lados: en triángulos y
        luego, mientras se pueda, dos vecinos juntos en uno."""
        parts = self.triangles()
        merged = True
        while merged:
            merged = False
            for i in range(len(parts)):
                for j in range(i + 1, len(parts)):
                    joined = self.join(parts[i], parts[j], most)
                    if joined:
                        parts[i] = joined
                        del parts[j]
                        merged = True
                        break
                if merged:
                    break
        return parts

    def join(self, a, b, most):
        """a y b en uno, si comparten un lado y juntos son convexos y de hasta
        most lados; si no, None."""
        if len(a) + len(b) - 2 > most:
            return None
        for k in range(len(a)):
            x, y = a[k], a[(k + 1) % len(a)]
            for t in range(len(b)):
                if b[t] == y and b[(t + 1) % len(b)] == x:
                    ra = a[k + 1:] + a[:k + 1]              # de y a x
                    rb = b[t + 1:] + b[:t + 1]              # de x a y
                    joined = ra + rb[1:-1]
                    return joined if self.convex(joined) else None
        return None


def place_decals(out_faces, iverts, src):
    """Cada calca, justo detrás de su cara (zxv_3d la dibuja después de la
    cara anterior del modelo): la del mismo lado, en su plano (o un poco por
    debajo de la calca) y con el centro de la calca dentro; si hay varias,
    la más cercana por debajo, que puede ser otra calca. Las que no tienen
    cara se quedan donde estaban, con un aviso."""
    def plane(idx):
        p = [iverts[k] for k in idx]
        n = [0.0, 0.0, 0.0]
        for i, a in enumerate(p):
            b = p[(i + 1) % len(p)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2])
            n[1] += (a[2] - b[2]) * (a[0] + b[0])
            n[2] += (a[0] - b[0]) * (a[1] + b[1])
        ln = math.sqrt(sum(x * x for x in n)) or 1.0
        n = [x / ln for x in n]
        c = [sum(v[k] for v in p) / len(p) for k in range(3)]
        return n, sum(n[k] * c[k] for k in range(3)), c, p

    def inside(pt, poly, n):
        drop = max(range(3), key=lambda k: abs(n[k]))
        i0, i1 = [k for k in range(3) if k != drop]
        x, y, ins = pt[i0], pt[i1], False
        for i, a in enumerate(poly):
            b = poly[(i + 1) % len(poly)]
            if (a[i1] > y) != (b[i1] > y) and a[i0] + (y - a[i1]) * (b[i0] - a[i0]) / (b[i1] - a[i1]) > x:
                ins = not ins
        return ins
    span = max(max(v[k] for v in iverts) - min(v[k] for v in iverts) for k in range(3)) or 1
    tol = span * 0.02                                   # lo que se puede levantar una calca
    info = [plane(f[1]) for f in out_faces]
    host = {}
    for i, (c, idx, decal, lineno) in enumerate(out_faces):
        if not decal:
            continue
        n, d, cen, _ = info[i]
        best = None
        for j, (nj, dj, _, pj) in enumerate(info):
            if j == i or sum(n[k] * nj[k] for k in range(3)) < 0.99:
                continue
            lift = d - dj
            # La más cercana por debajo; en el mismo plano, mejor una cara que otra calca.
            key = (lift if lift > 1 else 0, 1 if out_faces[j][2] else 0)
            if -1 <= lift <= tol and inside(cen, pj, nj) and (best is None or key < best[0]):
                best = (key, j)
        if best is None:
            print(f"obj2c: aviso: {src}:{lineno}: una calca (decal) que no está sobre ninguna cara",
                  file=sys.stderr)
        else:
            host[i] = best[1]
    after = {}
    for i, j in host.items():
        after.setdefault(j, []).append(i)
    out = []

    def emit(i):
        out.append(out_faces[i][:2])
        for k in after.get(i, []):
            emit(k)
    for i, f in enumerate(out_faces):
        if i not in host:
            emit(i)
    if len(out) != len(out_faces):                     # un ciclo (dos calcas una sobre otra, en el mismo plano)
        return [f[:2] for f in out_faces]
    return out


def build_bsp(faces, iverts, corner_first, whole=False):
    """El árbol de las caras (convexas): cada cara parte el espacio por su
    plano; las de delante (hacia donde mira su normal, la de sus vértices en
    orden) y las de detrás, en dos subárboles. Una cara que se cruza con el
    plano se parte en dos (con vértices nuevos en iverts). Devuelve las caras
    en el orden del árbol (la raíz, la 0) y, por cada una, sus hijos de
    delante y de detrás (-1: ninguno).

    Con whole (--bsp-whole, D221), otra forma de elegir los planos: antes,
    una cara con todas las demás delante (el casco de una sala vista desde
    dentro; las que no son calcas antes que las calcas); si no, la que no
    parte ninguna, y si todas parten, la que menos; y si aun así se parte
    alguna, sus vértices nuevos se meten en los lados de las vecinas (sin
    juntas en T). Sin whole, como siempre: los modelos de antes salen igual."""
    index = {tuple(v): i for i, v in enumerate(iverts)}

    def vid(p):
        key = tuple(int(round(c)) for c in p)
        if key not in index:
            index[key] = len(iverts)
            iverts.append(list(key))
        return index[key]

    def plane(idx):
        p = [iverts[k] for k in idx]
        n = [0.0, 0.0, 0.0]
        for i, a in enumerate(p):
            b = p[(i + 1) % len(p)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2])
            n[1] += (a[2] - b[2]) * (a[0] + b[0])
            n[2] += (a[0] - b[0]) * (a[1] + b[1])
        ln = math.sqrt(sum(x * x for x in n)) or 1.0
        n = [x / ln for x in n]
        c = [sum(v[j] for v in p) / len(p) for j in range(3)]
        return n, sum(n[j] * c[j] for j in range(3))

    EPS = 0.75                                          # en unidades del modelo (las de los vértices)

    def classify(face, pl):
        n, d = pl
        ds = [sum(n[j] * iverts[k][j] for j in range(3)) - d for k in face[1]]
        if all(abs(x) <= EPS for x in ds):              # en el plano: del lado al que mira
            n2, _ = plane(face[1])
            return ('front' if sum(a * b for a, b in zip(n, n2)) > 0 else 'back'), ds
        if all(x >= -EPS for x in ds):
            return 'front', ds
        if all(x <= EPS for x in ds):
            return 'back', ds
        return 'split', ds

    def split(face, ds):
        c, idx = face
        fr, bk = [], []
        n = len(idx)
        for i in range(n):
            a, b = idx[i], idx[(i + 1) % n]
            da, db = ds[i], ds[(i + 1) % n]
            if da >= -EPS:
                fr.append(a)
            if da <= EPS:
                bk.append(a)
            if (da > EPS and db < -EPS) or (da < -EPS and db > EPS):
                t = da / (da - db)
                pa, pb = iverts[a], iverts[b]
                k = vid([pa[j] + (pb[j] - pa[j]) * t for j in range(3)])
                fr.append(k)
                bk.append(k)
        out = []
        for part in (fr, bk):
            seq = []
            for k in part:
                if not seq or seq[-1] != k:
                    seq.append(k)
            while len(seq) > 1 and seq[0] == seq[-1]:
                seq.pop()
            if len(seq) >= 3 and Flat([iverts[k] for k in seq]).s:
                out.append((c, corner_first(seq)))
            else:
                out.append(None)
        return out

    order, kids = [], []

    def build(lst):
        if not lst:
            return -1
        if not whole:
            # El que menos caras parte (y, a igualdad, el que mejor reparte),
            # mirando unas 40.
            best, bi = None, 0
            step = max(1, len(lst) // 40)
            for i in range(0, len(lst), step):
                pl = plane(lst[i][1])
                fr = bk = sp = 0
                for j, g in enumerate(lst):
                    if j == i:
                        continue
                    k, _ = classify(g, pl)
                    fr += k == 'front'
                    bk += k == 'back'
                    sp += k == 'split'
                score = sp * 8 + abs(fr - bk)
                if best is None or score < best:
                    best, bi = score, i
        else:
            # --bsp-whole. Antes, una cara con todas las demás delante (el
            # casco de una sala vista desde dentro): las que no son calcas
            # primero y luego las calcas, como pintarían las pasadas de un
            # juego (el casco, sus calcas y lo que hay dentro). Si no, la
            # primera que no parte ninguna; si todas parten alguna, la que
            # menos (a igualdad, la que mejor reparte). Partir es lo último:
            # cada cara partida deja vértices nuevos en medio de los lados de
            # sus vecinas (juntas en T, abajo) y pedazos donde había una cara
            # (una sala grande con calcas y columnas, de 125 caras, no parte
            # ninguna; con --bsp, 31). El reparto no importa al dibujar: el árbol se recorre
            # sin recursión.
            def all_in_front(i):
                pl = plane(lst[i][1])
                return all(classify(g, pl)[0] == 'front' for j, g in enumerate(lst) if j != i)

            def least_splits():
                best, bi = None, 0
                for i in range(len(lst)):
                    pl = plane(lst[i][1])
                    fr = bk = sp = 0
                    for j, g in enumerate(lst):
                        if j == i:
                            continue
                        k, _ = classify(g, pl)
                        if k == 'split':
                            sp += 1
                            if best is not None and sp > best[0]:
                                break                       # ya parte más que el mejor
                        fr += k == 'front'
                        bk += k == 'back'
                    else:
                        score = (sp, abs(fr - bk))
                        if best is None or score < best:
                            best, bi = score, i
                        if sp == 0:
                            break
                return bi

            bi = next((i for decal in (False, True) for i in range(len(lst))
                       if bool(lst[i][0] & 0x400) == decal and all_in_front(i)), None)
            if bi is None:
                bi = least_splits()
        node = lst[bi]
        pl = plane(node[1])
        me = len(order)
        order.append(node)
        kids.append([-1, -1])
        front, back = [], []
        for j, g in enumerate(lst):
            if j == bi:
                continue
            k, ds = classify(g, pl)
            if k == 'front':
                front.append(g)
            elif k == 'back':
                back.append(g)
            else:
                f, b = split(g, ds)
                if f:
                    front.append(f)
                if b:
                    back.append(b)
        kids[me][0] = build(front)
        kids[me][1] = build(back)
        return me

    sys.setrecursionlimit(10000)
    first_new = len(iverts)
    build(list(faces))

    # Las juntas en T: un vértice nuevo (de partir una cara) que cae en medio
    # del lado de otra cara se mete también en ese lado. Si no, al proyectar
    # y redondear, el vértice no cae justo en la recta del lado de la vecina
    # y entre las dos queda una rendija de puntos. Con él, las dos comparten
    # el vértice.
    new = list(range(first_new, len(iverts)))
    if whole and new:
        fixed = []
        for face in order:
            idx = list(face[1])
            out = []
            for i, a in enumerate(idx):
                b = idx[(i + 1) % len(idx)]
                out.append(a)
                pa, pb = iverts[a], iverts[b]
                ab = [pb[j] - pa[j] for j in range(3)]
                l2 = sum(x * x for x in ab)
                if not l2:
                    continue
                on = []
                for v in new:
                    if v in idx:
                        continue
                    pv = iverts[v]
                    t = sum((pv[j] - pa[j]) * ab[j] for j in range(3)) / l2
                    if t <= 0 or t >= 1:
                        continue
                    if sum((pa[j] + ab[j] * t - pv[j]) ** 2 for j in range(3)) <= EPS * EPS:
                        on.append((t, v))
                out += [v for _, v in sorted(on)]
            if len(out) > 32:
                print(f"obj2c: aviso: una cara con {len(out)} vértices al cerrar sus juntas en T (32 como mucho): "
                      "puede verse una rendija", file=sys.stderr)
                out = idx
            fixed.append((face[0], out) + tuple(face[2:]))
        order = fixed
    return order, kids


def write(out, lines):
    try:
        with open(out, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
    except OSError as e:
        die(f"no se puede escribir {out}: {e.strerror}")


def main(argv):
    if argv and argv[0] in ("-h", "--help"):
        print(__doc__.strip())
        return 0
    opts = {"--size": "2", "--default": "1,9", "--chunk": "256"}
    mat_over = {}
    flags = set()
    pos = []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a in ("--size", "--default", "--mat", "--chunk"):
            if i + 1 >= len(argv):
                die(f"{a}: falta el valor")
            if a == "--mat":
                name, eq, spec = argv[i + 1].partition("=")
                if not eq or not name:
                    die(f"--mat {argv[i + 1]}: tiene que ser NOMBRE=OSCURO,CLARO[,two][,flat][,decal]")
                mat_over[name] = spec
            else:
                opts[a] = argv[i + 1]
            i += 2
        elif a in ("--keep-origin", "--two-sided", "--bas", "--bsp", "--bsp-whole"):
            flags.add(a)
            i += 1
        elif a.startswith("--"):
            die(f"opción desconocida: {a}")
        else:
            pos.append(a)
            i += 1
    if len(pos) != 3:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    src, out, name = pos
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name):
        die(f"{name}: el nombre tiene que valer en C (letras, cifras y _, sin empezar por cifra)")
    try:
        size = float(opts["--size"])
    except ValueError:
        die(f"--size {opts['--size']}: no es un número")
    if not 0 < size < float("inf"):
        die(f"--size {opts['--size']}: tiene que ser mayor que 0")
    try:
        chunk = int(opts["--chunk"])
    except ValueError:
        chunk = 0
    if not 32 <= chunk <= 256:
        die(f"--chunk {opts['--chunk']}: de 32 a 256 vértices (los de una cara caben en un trozo)")
    verts, faces, kd = [], [], {}
    mat = None
    try:
        f = open(src, encoding="utf-8", errors="replace")
    except OSError as e:
        die(f"no se puede leer {src}: {e.strerror}")
    with f:
        for lineno, line in enumerate(f, 1):
            line = re.sub(r"(^|\s)#.*", "", line)     # los comentarios, también al final de una línea
            p = line.split()
            if not p:
                continue
            if p[0] == "v":
                try:
                    v = [float(x) for x in p[1:4]]
                except ValueError:
                    v = []
                if len(v) != 3 or not all(math.isfinite(x) for x in v):
                    die(f"{src}:{lineno}: un vértice son tres números (x, y, z): {line.strip()!r}")
                verts.append(v)
            elif p[0] == "f":
                idx = []
                for tok in p[1:]:
                    try:
                        n = int(tok.split("/")[0])
                    except ValueError:
                        die(f"{src}:{lineno}: «{tok}» no es un vértice de una cara")
                    idx.append(n - 1 if n > 0 else len(verts) + n)
                if any(k < 0 or k >= len(verts) for k in idx):
                    die(f"{src}:{lineno}: un vértice que no existe")
                if len(idx) >= 3:
                    faces.append((mat, idx[::-1], lineno))  # del contrario al reloj, al del reloj
            elif p[0] == "usemtl":
                mat = " ".join(p[1:])
            elif p[0] == "mtllib":
                kd.update(read_mtl(os.path.join(os.path.dirname(src), " ".join(p[1:]))))
    if not verts or not faces:
        die(f"{src}: sin vértices o sin caras")

    # Centrar y escalar: el lado más largo, --size; los enteros, hasta ±4096.
    lo = [min(v[k] for v in verts) for k in range(3)]
    hi = [max(v[k] for v in verts) for k in range(3)]
    centre = [0.0] * 3 if "--keep-origin" in flags else [(a + b) / 2 for a, b in zip(lo, hi)]
    reach = max(max(abs(v[k] - centre[k]) for v in verts) for k in range(3)) or 1.0
    unit = reach / 4096.0                               # lo que mide una unidad del modelo, en el .obj
    longest = max(b - a for a, b in zip(lo, hi)) or 1.0
    world_per_obj = size / longest
    iverts = [[round((v[0] - centre[0]) / unit), round((v[1] - centre[1]) / unit), round(-(v[2] - centre[2]) / unit)]
              for v in verts]
    scale = round(unit * world_per_obj * 65536)
    if scale < 1:
        die("--size demasiado pequeño para tanto detalle")

    def colours(m):
        spec = mat_over.get(m)
        extra = []
        if spec is None and m and m.startswith("zxv_"):
            spec = ",".join(m.split("_")[1:])          # zxv_2_10_two_flat...
        if spec is None and m in kd:
            d, l = colours_of_kd(kd[m])
            spec = f"{d},{l}"
        if spec is None:
            spec = opts["--default"]
        parts = spec.split(",")
        try:
            d, l = int(parts[0]), int(parts[1])
        except (ValueError, IndexError):
            die(f"colores no válidos: {spec!r}")
        if not (0 <= d <= 15 and 0 <= l <= 15):
            die(f"colores fuera de 0-15: {spec!r}")
        extra = parts[2:]
        fl, bits = [], 0
        if "two" in extra or "--two-sided" in flags:
            fl.append("ZXV_3D_TWO_SIDED")
            bits |= 0x100
        if "flat" in extra:
            fl.append("ZXV_3D_FLAT")
            bits |= 0x200
        if "decal" in extra:
            fl.append("ZXV_3D_DECAL")
            bits |= 0x400
        return d | l << 4 | bits                        # ZXV_3D_MAT, ya calculado

    def corner_first(idx):
        """zxv_3d saca la normal (y si la cara se ve) de los tres primeros
        vértices: que la cara empiece por la esquina que mejor la da. Con
        tres en línea (un corte en T, normal en Blender) saldría cero."""
        n = len(idx)
        p = [iverts[k] for k in idx]
        newell = [0, 0, 0]                              # la normal de toda la cara
        for i in range(n):
            a, b = p[i], p[(i + 1) % n]
            newell[0] += (a[1] - b[1]) * (a[2] + b[2])
            newell[1] += (a[2] - b[2]) * (a[0] + b[0])
            newell[2] += (a[0] - b[0]) * (a[1] + b[1])
        best, at = None, 0
        for r in range(n):
            a, b, c = p[r], p[(r + 1) % n], p[(r + 2) % n]
            e1 = [b[k] - a[k] for k in range(3)]
            e2 = [c[k] - a[k] for k in range(3)]
            cr = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
            score = sum(cr[k] * newell[k] for k in range(3))
            if best is None or score > best:
                best, at = score, r
        return idx[at:] + idx[:at]

    out_faces, flat_faces = [], 0
    for m, idx, lineno in faces:
        c = colours(m)
        decal = bool(c & 0x400)
        fl = Flat([iverts[k] for k in idx])
        if not fl.s:
            flat_faces += 1                             # sin área: no se vería
            continue
        if len(idx) <= 32 and fl.convex(list(range(len(idx)))):
            out_faces.append((c, corner_first(idx), decal, lineno))
            continue
        if fl.crosses_itself():
            print(f"obj2c: aviso: {src}:{lineno}: la cara se cruza consigo misma: no saldrá como en el .obj",
                  file=sys.stderr)
        for piece in fl.pieces(32):                     # no convexa o de más de 32 lados
            out_faces.append((c, corner_first([idx[k] for k in piece]), decal, lineno))
    out_faces = place_decals(out_faces, iverts, src)
    bsp = None
    if "--bsp" in flags or "--bsp-whole" in flags:
        out_faces, bsp = build_bsp(out_faces, iverts, corner_first, whole="--bsp-whole" in flags)
    if flat_faces:
        print(f"obj2c: aviso: {flat_faces} caras sin área (vértices repetidos, en línea o que se cruzan) se quitan",
              file=sys.stderr)
    if not out_faces:
        die(f"{src}: ninguna cara tiene área")
    # Los trozos (D220): las caras en su orden, cada una en el trozo en el
    # que caben sus vértices; si no, empieza otro. Los vértices de cada trozo,
    # por su primer uso; los que no usa ninguna cara, fuera.
    chunks = []                                         # (vértices de iverts, caras (material, índices))
    cv_, cmap, cf = [], {}, []
    for c, idx in out_faces:
        new = [k for k in dict.fromkeys(idx) if k not in cmap]
        if cf and len(cv_) + len(new) > chunk:
            chunks.append((cv_, cf))
            cv_, cmap, cf = [], {}, []
            new = list(dict.fromkeys(idx))
        for k in new:
            cmap[k] = len(cv_)
            cv_.append(k)
        cf.append((c, [cmap[k] for k in idx]))
    chunks.append((cv_, cf))
    if len(chunks) > 255:
        die(f"{len(chunks)} trozos: un modelo tiene como mucho 255 (sube --chunk o parte el modelo)")
    used = [k for vs, _ in chunks for k in vs]
    # El radio, como lo calculaba la biblioteca antes de D220 (que le suma 1 al
    # usarlo): la raíz entera por abajo del vértice más lejano, de todos los
    # del modelo, también los que no usa ninguna cara.
    radius = max(math.isqrt(sum(x * x for x in v)) for v in iverts)

    # El bloque (zxv_3d.h): la cabecera, los trozos, los vértices, las caras y el árbol.
    def le(v, n):
        return list((v & ((1 << 8 * n) - 1)).to_bytes(n, "little"))
    parts = []                                          # (comentario, bytes)
    table, verts_b, faces_b, fat = [], [], [], 0
    vstart = 0
    for vs, fs in chunks:
        fb = []
        for c, idx in fs:
            fb += [len(idx)] + le(c, 2) + idx
        table += le(vstart, 2) + le(len(vs), 2) + le(len(fs), 2) + le(0, 2) + le(fat, 4)
        for k in vs:
            for x in iverts[k]:
                verts_b += le(x, 2)
        faces_b.append(fb)
        fat += len(fb)
        vstart += len(vs)
    data = table + verts_b
    faces_at = len(data)
    data += [b for fb in faces_b for b in fb]
    bsp_at = 0
    tree_b = []
    if bsp is not None:
        data += [0] * (len(data) & 1)
        bsp_at = len(data)
        for fr, bk in bsp:
            tree_b += le(fr, 2) + le(bk, 2)
        data += tree_b
    data += [0] * (-(HEAD + len(data)) % 4)
    size = HEAD + len(data)
    nverts = len(used)
    nfaces = len(out_faces)
    max_chunk = max(len(vs) for vs, _ in chunks)
    head = (le(MAGIC, 4) + le(size, 4) + le(scale, 4) + le(nverts, 2) + le(nfaces, 2) + le(radius, 2) +
            le(max_chunk, 2) + [len(chunks), 1 if bsp is not None else 0, VERSION, 0] + le(faces_at, 4) +
            le(bsp_at, 4))
    assert len(head) == HEAD
    say = (f"obj2c: {nverts} vértices en {len(chunks)} {'trozo' if len(chunks) == 1 else 'trozos'}, "
           f"{nfaces} caras, {size} bytes")

    if "--bas" in flags:
        if not name.replace("_", "a").isalnum() or name[0].isdigit():
            die(f"{name}: el nombre tiene que valer en BASIC (letras, cifras y _)")
        nums = [str(b) for b in head + data]
        lines = [f"' Generado por sdk/tools/obj2c.py --bas a partir de {os.path.basename(src)}: para",
                 "' zxv3d.bas (el bloque del modelo de zxv_3d.h, D220 y D221).", ""]
        lines.append(f"DIM {name}({len(nums) - 1}) AS UBYTE => {{ _")
        for k in range(0, len(nums), 16):
            last = k + 16 >= len(nums)
            lines.append("    " + ", ".join(nums[k:k + 16]) + ("" if last else ",") + (" }" if last else " _"))
        lines += ["", f"' {name}_model(n): el modelo n de MODEL3D, ADD3D...",
                  f"SUB {name}_model(n AS UBYTE)",
                  f"    MODEL3D n, @{name}(0)",
                  "END SUB"]
        write(out, lines)
        print(say + " (BASIC)")
        return 0

    def rows(b, per=16):
        return ["        " + ", ".join(str(x) for x in b[k:k + per]) + "," for k in range(0, len(b), per)]
    lines = [f"/* Generado por sdk/tools/obj2c.py a partir de {os.path.basename(src)} (D220, D221): {nverts} vértices "
             f"en {len(chunks)} {'trozo' if len(chunks) == 1 else 'trozos'}, {nfaces} caras. */",
             '#include "zxv_3d.h"', "",
             f"const zxv_3d_model {name} = {{",
             f"    ZXV_3D_MAGIC, {size}, {scale}, {nverts}, {nfaces}, {radius}, {max_chunk}, {len(chunks)}, "
             f"{'ZXV_3D_HAS_BSP' if bsp is not None else 0}, ZXV_3D_VERSION, 0, {faces_at}, {bsp_at}, {{",
             "        /* los trozos: el primer vértice, cuántos, cuántas caras, 0, dónde empiezan las caras */"]
    lines += rows(table, 12)
    lines.append("        /* los vértices: x, y, z */")
    lines += rows(verts_b, 18)
    lines.append("        /* las caras: lados, material (2 bytes) y vértices */")
    for fb in faces_b:
        i = 0
        while i < len(fb):
            n = fb[i]
            lines.append("        " + ", ".join(str(x) for x in fb[i:i + 3 + n]) + ",")
            i += 3 + n
    rest = data[faces_at + sum(len(fb) for fb in faces_b):]
    if bsp is not None:
        pad = bsp_at - (faces_at + sum(len(fb) for fb in faces_b))
        if pad:
            lines.append("        " + ", ".join(["0"] * pad) + ",")
        lines.append("        /* el árbol: la cara de delante y la de detrás (int16) */")
        lines += rows(tree_b, 16)
        rest = data[bsp_at + len(tree_b):]
    if rest:
        lines.append("        " + ", ".join(str(x) for x in rest) + ",")
    lines += ["    }", "};"]
    write(out, lines)
    print(say)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
