"""netlist.py - Lee un netlist de KiCad (kicadsexpr): piezas (valor, huella, campos, DNP) y redes."""
import re
import sys


def parse(t):
    toks = re.findall(r'\(|\)|"(?:[^"\\]|\\.)*"|[^\s()]+', t)
    st = [[]]
    for k in toks:
        if k == '(':
            st.append([])
        elif k == ')':
            x = st.pop()
            st[-1].append(x)
        else:
            st[-1].append(k[1:-1].replace('\\"', '"') if k.startswith('"') else k)
    return st[0][0]


def find(node, key):
    return [c for c in node if isinstance(c, list) and c and c[0] == key]


def one(node, key, default=''):
    f = find(node, key)
    return f[0][1] if f and len(f[0]) > 1 else default


def load(path):
    t = parse(open(path, encoding='utf8').read())
    comps = {}
    for c in find(find(t, 'components')[0], 'comp'):
        ref = one(c, 'ref')
        fields = {}
        for fs in find(c, 'fields'):
            for f in find(fs, 'field'):
                fields[one(f, 'name')] = f[2] if len(f) > 2 else ''
        props = {one(p, 'name'): one(p, 'value') for p in find(c, 'property')}
        comps[ref] = dict(value=one(c, 'value'), footprint=one(c, 'footprint'), fields=fields,
                          dnp='dnp' in props, props=props)
    nets = {}
    for n in find(find(t, 'nets')[0], 'net'):
        nets[one(n, 'name')] = [(one(x, 'ref'), one(x, 'pin')) for x in find(n, 'node')]
    return comps, nets


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    comps, nets = load(sys.argv[1])
    show = set(sys.argv[2].split(',')) if len(sys.argv) > 2 else None
    for r in sorted(comps, key=lambda r: (re.sub(r'\d', '', r), int(re.sub(r'\D', '', r) or 0))):
        c = comps[r]
        if show and not (r in show or re.sub(r'\d', '', r) in show):
            continue
        print(f"{r:5} | {c['value']:24} | {c['footprint'][:60]:60} | {c['fields'].get('LCSC', ''):10} | "
              f"{'DNP' if c['dnp'] else '   '} | {c['fields'].get('Datasheet', '')[:45]}")
    print(len(comps), 'piezas,', len(nets), 'redes')
