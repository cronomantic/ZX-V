"""El camino más corto por cobre entre pads de una red (pistas, arcos y vías; sin zonas), con uniones en T:
cada pista se parte donde la toca el extremo de otra de su cara, una vía o el centro de un pad. Los pads de un
mismo pin (el pasante y el almenado de las Pico) cuentan como uno. Python de KiCad; no cambia nada.

    camino.py placa.kicad_pcb RED REF.PAD REF.PAD [REF.PAD ...]

Para cada par seguido da el largo, el ancho mínimo, la resistencia (cobre de 35 µm, 1 oz) y el largo por
ancho. Ejemplo: camino.py placa +5V Q1.3 F1.1 Q1.3 D2.2 (en Git Bash, con MSYS_NO_PATHCONV=1 si la red empieza
por /). Un arco cuenta por su cuerda (las ondas de los pares; las líneas de tensión no llevan arcos).
"""
import sys, heapq, math, pcbnew
sys.stdout.reconfigure(encoding='utf-8')
if len(sys.argv) < 5:
    raise SystemExit(__doc__)
b = pcbnew.LoadBoard(sys.argv[1]); net = sys.argv[2]; mm = pcbnew.ToMM
RHO, T = 0.0172e-3, 0.035
trk, via, pad, padl = [], [], {}, []
for t in b.GetTracks():
    if t.GetNetname() != net: continue
    if t.GetClass() == 'PCB_VIA':
        p = t.GetPosition(); via.append(((mm(p.x), mm(p.y)), mm(t.GetWidth(pcbnew.F_Cu))))
    else:
        trk.append(((mm(t.GetStart().x), mm(t.GetStart().y)), (mm(t.GetEnd().x), mm(t.GetEnd().y)), mm(t.GetWidth()), t.GetLayer()))
for fp in b.GetFootprints():
    for pd in fp.Pads():
        if pd.GetNetname() == net:
            p = pd.GetPosition(); n_ = f'{fp.GetReference()}.{pd.GetNumber()}'; pad[n_] = (pd, (mm(p.x), mm(p.y))); padl.append((n_, pd, (mm(p.x), mm(p.y))))
def proj(p, a, c):
    dx, dy = c[0]-a[0], c[1]-a[1]; L2 = dx*dx+dy*dy or 1e-12
    t = ((p[0]-a[0])*dx+(p[1]-a[1])*dy)/L2; t = max(0, min(1, t))
    q = (a[0]+t*dx, a[1]+t*dy); return t, q, math.dist(p, q)
nodes = {}; adj = {}
def node(p, lay):
    k = (round(p[0], 3), round(p[1], 3), lay)
    if k not in nodes: nodes[k] = len(nodes); adj[nodes[k]] = []
    return nodes[k]
def edge(i, j, L, w):
    adj[i].append((j, L, w)); adj[j].append((i, L, w))
# puntos que pueden partir una pista
for (a, c, w, lay) in trk:
    cuts = [(0.0, a), (1.0, c)]
    for (a2, c2, w2, l2) in trk:
        if l2 != lay: continue
        for e in (a2, c2):
            t, q, d = proj(e, a, c)
            if 0 < t < 1 and d <= w/2: cuts.append((t, q))
    for (p, wv) in via:
        t, q, d = proj(p, a, c)
        if 0 < t < 1 and d <= w/2: cuts.append((t, q))
    for n, pd, p in padl:
        t, q, d = proj(p, a, c)
        if 0 < t < 1 and d <= w/2 and pd.IsOnLayer(lay): cuts.append((t, q))
    cuts.sort()
    for (t1, q1), (t2, q2) in zip(cuts, cuts[1:]):
        L = math.dist(q1, q2)
        if L > 1e-6: edge(node(q1, lay), node(q2, lay), L, w)
# extremos que se tocan en la misma cara
keys = list(nodes.keys())
for i, k in enumerate(keys):
    for k2 in keys[i+1:]:
        if k[2] == k2[2] and math.dist(k[:2], k2[:2]) < 0.02: edge(nodes[k], nodes[k2], 0, 99)
# vías: unen todo lo que tocan en las dos caras
for (p, wv) in via:
    v = node(p, 'via')
    for k in keys:
        if k[2] in (pcbnew.F_Cu, pcbnew.B_Cu) and math.dist(k[:2], p) <= wv/2 + 0.01: edge(v, nodes[k], 0, 99)
# pads
for n, pd, p in padl:
    v = node((0, 0), 'pad:' + n)
    for k in keys:
        if k[2] in (pcbnew.F_Cu, pcbnew.B_Cu) and pd.IsOnLayer(k[2]) and pd.HitTest(pcbnew.VECTOR2I(pcbnew.FromMM(k[0]), pcbnew.FromMM(k[1])), int(pcbnew.FromMM(0.02))):
            edge(v, nodes[k], 0, 99)
def path(s, d):
    dist = {s: 0}; prev = {}; h = [(0, s)]
    while h:
        x, u = heapq.heappop(h)
        if u == d: break
        if x > dist[u]: continue
        for v, L, w in adj[u]:
            if x + L < dist.get(v, 1e9): dist[v] = x + L; prev[v] = (u, L, w); heapq.heappush(h, (x+L, v))
    if d not in dist: return None
    R = 0; wmin = 99; u = d; byw = {}
    while u != s:
        p, L, w = prev[u]
        if w < 99: R += RHO*L/(w*T); wmin = min(wmin, w); byw[w] = byw.get(w, 0) + L
        u = p
    return dist[d], wmin, R, byw
r = sys.argv[3:]
for a, c in zip(r, r[1:]):
    x = path(node((0, 0), 'pad:' + a), node((0, 0), 'pad:' + c))
    if x is None: print(f'{net}: {a} -> {c}: SIN CAMINO por pistas'); continue
    L, wm, R, bw = x
    print(f'{net}: {a} -> {c}: {L:.1f} mm, ancho mín {wm} mm, {R*1000:.0f} mΩ; por ancho {dict((k, round(v,1)) for k,v in sorted(bw.items()))}')
