"""fijar.py - Copia las pistas y vías de unas redes de una placa ya rutada a un JSON que pairs.py pone fijas.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev2/fijar.py PLACA.kicad_pcb pcb/tools/rev2/bus_fijo.json PATRÓN...

PATRÓN es una expresión regular sobre el nombre de la red (por ejemplo '^/Pico CPU/CPU_D[0-7]$'). Se copian
las pistas (y arcos como pistas rectas no: se dejan fuera y se avisa) y las vías de cada red, en mm desde la
esquina trasera izquierda de la placa (las de place.py). Para rehacerlo: rutar, mirar la placa, copiar.
"""
import json
import re
import sys

import pcbnew

X0, Y0 = 100.0, 50.0


def xy(v):
    return [round(pcbnew.ToMM(v.x) - X0, 4), round(pcbnew.ToMM(v.y) - Y0, 4)]


def main(pcbfile, salida, patrones):
    b = pcbnew.LoadBoard(pcbfile)
    pat = [re.compile(p) for p in patrones]
    pistas, vias, arcos = [], [], 0
    redes = set()
    for t in b.GetTracks():
        red = t.GetNetname()
        if not any(p.search(red) for p in pat):
            continue
        redes.add(red)
        if isinstance(t, pcbnew.PCB_VIA):
            vias.append({'red': red, 'xy': xy(t.GetPosition()), 'ancho': round(pcbnew.ToMM(t.GetWidth(pcbnew.F_Cu)), 3),
                         'taladro': round(pcbnew.ToMM(t.GetDrillValue()), 3)})
        elif isinstance(t, pcbnew.PCB_ARC):
            arcos += 1
        else:
            pistas.append({'red': red, 'de': xy(t.GetStart()), 'a': xy(t.GetEnd()),
                           'ancho': round(pcbnew.ToMM(t.GetWidth()), 3), 'cara': b.GetLayerName(t.GetLayer())})
    json.dump({'origen': pcbfile.replace('\\', '/').split('/')[-1], 'redes': sorted(redes),
               'pistas': pistas, 'vias': vias}, open(salida, 'w', encoding='utf-8'), indent=0, ensure_ascii=False)
    print(f'{salida}: {len(redes)} redes, {len(pistas)} pistas, {len(vias)} vías' +
          (f'; {arcos} arcos fuera (aviso)' if arcos else ''))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3:])
