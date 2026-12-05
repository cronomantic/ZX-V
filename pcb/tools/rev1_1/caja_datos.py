"""caja_datos.py - Los datos de la placa que necesita la caja (caja.py), con el Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/caja_datos.py pcb/ZX-V/ZX-V_v1.1/ZX-V_v1.1.kicad_pcb SALIDA.json

Escribe un JSON con:
- `placa`: el contorno (ancho, alto, radio de las esquinas) y el grueso.
- `taladros`: los de sujeción (H1-H4), su centro y su diámetro.
- `piezas`: cada pieza, con su referencia, su huella, su sitio y giro, y la caja de su cuerpo (la capa Fab, o
  su patio si no la dibuja): con eso caja.py casa cada modelo del STEP de la placa (que lleva el nombre de la
  huella, no la referencia) con su pieza.

Coordenadas en mm desde la esquina trasera izquierda de la placa (las de place.py: x a la derecha, y hacia
delante).
"""
import json
import sys

import pcbnew

X0, Y0 = 100.0, 50.0


def mm(v):
    return pcbnew.ToMM(v)


def caja_cuerpo(b, fp):
    """La caja de su capa Fab (sin textos) o, si no la dibuja, la de su patio."""
    for capa in (pcbnew.F_Fab, pcbnew.F_CrtYd):
        cajas = [g.GetBoundingBox() for g in fp.GraphicalItems()
                 if g.GetLayer() == capa and not isinstance(g, pcbnew.PCB_TEXT)]
        if cajas:
            return [min(mm(c.GetLeft()) for c in cajas) - X0, min(mm(c.GetTop()) for c in cajas) - Y0,
                    max(mm(c.GetRight()) for c in cajas) - X0, max(mm(c.GetBottom()) for c in cajas) - Y0]
    return None


def main(pcbfile, salida):
    b = pcbnew.LoadBoard(pcbfile)
    e = b.GetBoardEdgesBoundingBox()
    # la caja del contorno lleva medio grueso de su línea por cada lado
    ancho = max(g.GetWidth() for g in b.GetDrawings() if g.GetLayer() == pcbnew.Edge_Cuts) / 2
    placa = {'ancho': round(mm(e.GetWidth() - 2 * ancho), 3), 'alto': round(mm(e.GetHeight() - 2 * ancho), 3),
             'grueso': round(mm(b.GetDesignSettings().GetBoardThickness()), 3), 'radio': 3.0}
    taladros, piezas = [], []
    for fp in b.GetFootprints():
        ref = fp.GetReference()
        p = fp.GetPosition()
        if ref.startswith('H'):
            pad = next(iter(fp.Pads()), None)
            taladros.append({'ref': ref, 'x': round(mm(p.x) - X0, 3), 'y': round(mm(p.y) - Y0, 3),
                             'diametro': round(mm(pad.GetDrillSize().x), 3) if pad else 3.2})
            continue
        piezas.append({'ref': ref, 'huella': fp.GetFPID().GetLibItemName().wx_str(),
                       'x': round(mm(p.x) - X0, 3), 'y': round(mm(p.y) - Y0, 3),
                       'giro': round(fp.GetOrientationDegrees(), 1), 'cuerpo': caja_cuerpo(b, fp)})
    json.dump({'placa': placa, 'taladros': sorted(taladros, key=lambda t: t['ref']),
               'piezas': sorted(piezas, key=lambda q: q['ref'])},
              open(salida, 'w', encoding='utf-8'), indent=1, ensure_ascii=False)
    print(f'{salida}: placa {placa["ancho"]} x {placa["alto"]} x {placa["grueso"]}, {len(taladros)} taladros, '
          f'{len(piezas)} piezas')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
