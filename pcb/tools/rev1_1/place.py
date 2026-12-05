"""place.py - El contorno, los taladros, las reglas y el sitio de cada pieza de la placa de ZX-V,
revisión 1.1 (la de la revisión 1 con sus mejoras eléctricas y piezas genéricas, D125), con el
Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev1_1/place.py pcb/ZX-V/ZX-V_v1.1/ZX-V_v1.1.kicad_pcb

Las coordenadas son en mm desde la esquina trasera izquierda de la placa (x a la derecha, y hacia
delante). Placa de 100 x 100 mm, con dos Pico (la CPU, una Pico 2 o una Pico 2 W) donde las tenía
la revisión 1:

- Detrás (y = 0), lo que se enchufa una vez: el USB-C de la alimentación, el HDMI (detrás de la
  ULA), el pulsador del modo, la UART (J5, acodada) y el jack.
- Delante (y = 100), lo que toca el usuario: a la izquierda, el encendido con su LED; en el centro,
  el USB-A; a la derecha, el reinicio y los LED de la tarjeta y del enlace. El pulsador del modo pasa
  detrás porque delante, a la izquierda, no caben el deslizante, el LED de encendido y él.
- En el lateral derecho, la microSD y, detrás de ella, la pila.
- Las Pico, con el micro-USB hacia delante y su zona libre para el cable; entre ellas, el enlace.
- La caja, impresa en 3D (la guía de diseño de JLC3DP: pared de 2,0 mm y 0,5 mm de holgura): su cara
  de fuera queda a SALIDA (2,5 mm) del canto. La boca de cada conector llega ahí (el USB-A, el HDMI y
  el jack); los LED asoman 1 mm más; los pulsadores y el deslizante, por fuera. El USB-C (J1) no
  puede: sus patas de la carcasa llegarían al canto; asoma 1,4 mm y la caja le deja una boca del
  tamaño del enchufe. La microSD, a ras: la tarjeta asoma. J5, con la punta de los pines dentro de
  una ranura de la caja.

No toca el cobre (pistas, vías y zonas de cobre); se puede volver a pasar.
"""
import sys

import pcbnew

X0, Y0 = 100.0, 50.0            # dónde cae la esquina trasera izquierda en la hoja
W, H = 100.0, 100.0

ULA_X, CPU_X, PICO_Y = 34.0, 66.0, 50.0     # como en la revisión 1: entre sus zonas de cable cabe el USB-A
RADIO = 3.0                                 # las esquinas, redondeadas
SALIDA = 2.5                                # la cara de fuera de la caja, desde el canto (pared 2,0 + holgura 0,5)

# ref: (x, y, ángulo). El ángulo es el de KiCad (antihorario). Lo que no dice otra cosa, donde en la revisión 1.
SITIO = {
    # Las Pico, con el USB hacia delante y su zona libre para el cable (20 mm)
    'U2': (ULA_X, PICO_Y, 180), 'U1': (CPU_X, PICO_Y, 180),
    # ---- Detrás. Cada boca, en la cara de fuera de la caja (medido en la huella: su F.Fab)
    'J1': (17.5, 2.05, 180),            # USB-C (GCT USB4125): la boca asoma 1,4 mm; sus patas, a 0,3 del canto
    'J7': (ULA_X, 5.57, 90),            # HDMI (Molex 208658): su boca (x = 8,07 en la huella), a -SALIDA
    'SW2': (45.73, 2.2, 0),             # el modo: el botón asoma por detrás
    'J5': (54.99, 8.0, 90),             # UART acodada: la punta de los pines, a 0,4 mm de la cara de fuera
    'J8': (68.5, 3.85, 180),            # jack (SJ1-3523N): su morro de 3 mm sale por la pared
    # HDMI: las 240 Ω y el 5 V del pin 18, como en la revisión 1
    'R27': (25.11, 19.5, 90), 'R28': (27.1, 19.5, 90), 'R29': (29.1, 19.5, 90), 'R30': (31.1, 19.5, 90),
    'R23': (33.3, 19.5, 90), 'R24': (35.3, 19.5, 90), 'R25': (37.3, 19.5, 90), 'R26': (39.3, 19.5, 90),
    'D3': (44.4, 10.0, 90), 'F2': (41.0, 14.35, 180),
    # Audio: el filtro entre el HDMI y el jack, en tres filas a 4 mm (la referencia de cada pieza, encima de ella)
    'R33': (47.9, 12.6, 0), 'R34': (51.7, 12.6, 0), 'C11': (55.5, 12.6, 0), 'R35': (59.3, 12.6, 0),
    'C9': (47.9, 16.6, 0), 'C10': (51.7, 16.6, 0), 'R36': (55.5, 16.6, 0), 'R37': (59.3, 16.6, 0),
    'C12': (47.9, 20.6, 0), 'C13': (51.7, 20.6, 0), 'C14': (55.5, 20.6, 0), 'R38': (59.3, 20.6, 0),
    # Reloj, detrás a la derecha, y la tira del I2C (sin montar)
    'U3': (83.0, 9.0, 0), 'Y1': (77.0, 9.0, 90), 'D4': (89.5, 10.0, 0), 'C8': (82.0, 14.5, 0),
    'R20': (75.0, 14.5, 90), 'R21': (77.5, 14.5, 90),
    'J6': (86.5, 20.8, 90),
    # Alimentación: CC junto al USB-C; el interruptor de 5 V (Q1) y sus condensadores, en el lateral izquierdo
    'R1': (16.5, 12.5, 90), 'R2': (13.5, 12.5, 90), 'C1': (19.5, 12.5, 90),
    'Q1': (7.0, 18.0, 0), 'R40': (11.0, 18.0, 90), 'C16': (14.0, 18.0, 90),
    'C2': (7.0, 26.0, 90), 'C15': (11.0, 26.0, 90),
    'D1': (50.0, 69.0, 0),              # VSYS de la CPU (pin 39), en el hueco
    'D2': (19.5, 72.0, 90),             # VSYS de la ULA
    # ULA, a su izquierda: VBLANK, canal de vuelta, el HPD y el RUN (C26, 100 nF, a 4 mm de su pin 30)
    'R31': (19.5, 56.3, 90), 'R32': (19.5, 39.3, 90),
    'R42': (19.5, 44.3, 90), 'R43': (19.5, 48.3, 270), 'C26': (19.5, 52.3, 270),
    # El enlace: en el hueco entre las Pico, en dos columnas, cada una en su carril entre pines
    'R8': (48.0, 60.1, 0), 'R10': (48.0, 52.5, 0), 'R12': (48.0, 47.4, 0), 'R14': (48.0, 39.8, 0), 'R16': (48.0, 55.1, 0),
    'R9': (52.0, 57.6, 0), 'R11': (52.0, 50.0, 0), 'R13': (52.0, 44.9, 0), 'R15': (52.0, 37.3, 0), 'R17': (52.0, 42.4, 0),
    # El rescate por SWD: R51 junto a GP28 de la CPU (pin 34); R52, junto a GP1 de la ULA (pin 2, el LED del enlace)
    'R51': (52.0, 62.6, 0), 'R52': (48.8, 72.6, 0),
    # ---- Delante. A la izquierda, el encendido con su LED; a la derecha, el reinicio y los LED de actividad
    'SW3': (11.2, 97.8, 0), 'R41': (11.5, 89.0, 0),         # deslizante: el cuerpo, hasta el canto; la palanca sale
    'LED3': (20.5, 94.38 + SALIDA, 0), 'R44': (23.04, 89.0, 90),   # los LED: la punta, 1 mm por fuera de la caja
    'SW1': (79.05, 97.8, 180), 'C25': (77.5, 90.5, 180),    # el RUN, con su 100 nF junto al pulsador
    'LED1': (83.1, 94.38 + SALIDA, 0), 'R22': (84.4, 89.0, 0),
    'LED2': (88.2, 94.38 + SALIDA, 0), 'R39': (89.5, 89.0, 0),
    # USB-A THT (huella de la Molex 67643, pin 1 en el origen): centrado en x = 50; su boca, a la cara de fuera
    'J4': (46.5, 100.0 + SALIDA - 13.04, 0),
    # Su protección, entre el conector y la CPU, con las dos líneas cruzándola rectas; las 22 Ω, junto a la CPU
    'D5': (50.0, 84.0, 270),            # sus I/O en dos columnas: D+ por 1 y 6, D- por 3 y 4
    'R19': (57.0, 78.6, 180), 'R18': (57.0, 80.6, 180),     # el pin 1 (el de la CPU) a la derecha
    # El VBUS del puerto: el 22 µF y el 100 nF junto al conector; F1 y el de 220 µF, delante a la izquierda (entre
    # las Pico y el conector no caben): el tronco del +5V baja recto por el borde izquierdo, de Q1 a F1 (pairs.py)
    'F1': (6.5, 81.0, 270), 'C5': (43.2, 80.8, 0), 'C7': (46.8, 78.0, 90),
    'C22': (14.5, 81.0, 180),
    # El lateral derecho: la microSD (entra por la derecha) y, detrás, la pila; las pull-up, entre la CPU y el zócalo
    'J3': (91.07, 66.0, 90),
    'BT1': (88.0, 39.0, 90),
    # (a 3,4 mm: la referencia de cada una, debajo de ella, sin pisar la de al lado)
    'R3': (80.0, 56.5, 0), 'R4': (80.0, 59.9, 0), 'R5': (80.0, 63.3, 0), 'R6': (80.0, 66.7, 0), 'R7': (80.0, 70.1, 0),
    'C3': (80.0, 73.5, 0), 'C4': (80.0, 76.9, 0),
}
PEGADO = {}
TALADROS = [(4.0, 4.0), (W - 4.0, 4.0), (4.0, H - 4.0), (W - 4.0, H - 4.0)]   # M3


# (clase, ancho, separación, vía, taladro, patrones de nombre de red)
CLASES = [
    ('Potencia', 0.8, 0.2, 0.8, 0.4, ['GND', '*VBUS*', '*VSYS*']),
    # los 5 V: de 0,5 en el DSN (así caben entre las piezas hasta todos sus pines); el tronco, más ancho y fijo
    ('5V', 0.5, 0.2, 0.6, 0.3, ['+5V']),
    ('3V3', 0.5, 0.2, 0.6, 0.3, ['+3V3', '*RTC_VDD', '*VBAT', '*HDMI_5V']),
    ('HDMI', 0.2, 0.15, 0.6, 0.3, ['*ULA_D?P', '*ULA_D?N', '*ULA_CK?', '*HDMI_D?P', '*HDMI_D?N', '*HDMI_CK?']),
    ('USB', 0.2, 0.15, 0.6, 0.3, ['*USB_DP', '*USB_DN', '*USB_PICO_D?']),
]
# Los pares (KiCad los ve por la P y la N del final del nombre): (ancho, separación entre las dos)
PARES = {'HDMI': (0.2, 0.15), 'USB': (0.2, 0.15)}      # el USB, de 0,2: cabe entre dos pines de la Pico


def pt(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(X0 + x), pcbnew.FromMM(Y0 + y))


def contorno(b):
    """El borde, con las esquinas redondeadas."""
    def seg(a, c):
        e = pcbnew.PCB_SHAPE(b, pcbnew.SHAPE_T_SEGMENT)
        e.SetLayer(pcbnew.Edge_Cuts)
        e.SetWidth(pcbnew.FromMM(0.1))
        e.SetStart(pt(*a))
        e.SetEnd(pt(*c))
        b.Add(e)

    def arc(a, m, c):
        e = pcbnew.PCB_SHAPE(b, pcbnew.SHAPE_T_ARC)
        e.SetLayer(pcbnew.Edge_Cuts)
        e.SetWidth(pcbnew.FromMM(0.1))
        e.SetArcGeometry(pt(*a), pt(*m), pt(*c))
        b.Add(e)
    r, k = RADIO, RADIO * (1 - 0.5 ** 0.5)
    seg((r, 0), (W - r, 0))
    seg((W, r), (W, H - r))
    seg((W - r, H), (r, H))
    seg((0, H - r), (0, r))
    arc((W - r, 0), (W - k, k), (W, r))
    arc((W, H - r), (W - k, H - k), (W - r, H))
    arc((r, H), (k, H - k), (0, H - r))
    arc((0, r), (k, k), (r, 0))


def pegado(fp, lado):
    """El USB-A de un lateral, con su boca SALIDA por fuera del borde (como los del frente)."""
    cy = fp.GetCourtyard(pcbnew.F_CrtYd).BBox()
    if lado == 'L':
        dx = pcbnew.FromMM(X0 - SALIDA) - cy.GetLeft()
    else:
        dx = pcbnew.FromMM(X0 + W + SALIDA) - cy.GetRight()
    fp.Move(pcbnew.VECTOR2I(int(dx), 0))


PADS_SEP = 0.2      # lo mínimo entre pads de piezas distintas, aunque sean de la misma red


def pads_juntos(b):
    """Pads de piezas distintas que se tocan o quedan a menos de PADS_SEP mm. El DRC no los ve si son de la
    misma red, y el patio de algunas huellas (los USB-A) no cubre la punta de sus pads."""
    sep = pcbnew.FromMM(PADS_SEP)
    pads = [(fp.GetReference(), p) for fp in b.GetFootprints() for p in fp.Pads()
            if p.GetAttribute() != pcbnew.PAD_ATTRIB_NPTH]
    out = []
    for i, (ra, pa) in enumerate(pads):
        ba = pa.GetBoundingBox()
        for rb, pb in pads[i + 1:]:
            if ra == rb:
                continue
            bb = pb.GetBoundingBox()
            if (ba.GetRight() + sep < bb.GetLeft() or bb.GetRight() + sep < ba.GetLeft()
                    or ba.GetBottom() + sep < bb.GetTop() or bb.GetBottom() + sep < ba.GetTop()):
                continue
            for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
                if (pa.IsOnLayer(layer) and pb.IsOnLayer(layer)
                        and pa.GetEffectiveShape(layer).Collide(pb.GetEffectiveShape(layer), sep)):
                    out.append(f'{ra}.{pa.GetNumber()}-{rb}.{pb.GetNumber()}')
                    break
    return out


def main(pcbfile):
    b = pcbnew.LoadBoard(pcbfile)
    for d in list(b.GetDrawings()):
        if d.GetLayer() == pcbnew.Edge_Cuts:
            b.Delete(d)                     # Delete y no Remove: con Remove, el SWIG deja la placa rota
    contorno(b)
    holes = {fp.GetReference(): fp for fp in b.GetFootprints() if fp.GetReference().startswith('H') and fp.IsBoardOnly()}
    for i, (x, y) in enumerate(TALADROS, 1):
        h = holes.get(f'H{i}')
        if h is None:       # (cargar huellas después de tocar la placa falla a veces en el SWIG: solo si falta)
            h = pcbnew.FootprintLoad('C:/KiCad/10.0/share/kicad/footprints/MountingHole.pretty', 'MountingHole_3.2mm_M3')
            h.SetReference(f'H{i}')
            h.SetBoardOnly(True)
            h.SetExcludedFromBOM(True)
            h.SetExcludedFromPosFiles(True)
            b.Add(h)
        h.SetPosition(pt(x, y))

    # Reglas (JLCPCB, dos capas): pistas de 0,2, separación de 0,15 (el HDMI va a 0,5 mm de paso)
    ds = b.GetDesignSettings()
    ds.m_TrackMinWidth = pcbnew.FromMM(0.15)
    ds.m_MinClearance = pcbnew.FromMM(0.15)
    ds.m_ViasMinSize = pcbnew.FromMM(0.5)
    ds.m_MinThroughDrill = pcbnew.FromMM(0.3)
    ds.m_CopperEdgeClearance = pcbnew.FromMM(0.3)
    nc = ds.m_NetSettings.GetDefaultNetclass()
    nc.SetClearance(pcbnew.FromMM(0.15))
    nc.SetTrackWidth(pcbnew.FromMM(0.2))
    nc.SetViaDiameter(pcbnew.FromMM(0.6))
    nc.SetViaDrill(pcbnew.FromMM(0.3))
    # Las clases de red (el .kicad_pro las pierde cada vez que pcbnew guarda: se ponen aquí, siempre)
    ns = ds.m_NetSettings
    ns.ClearNetclassPatternAssignments()
    for name, width, clear, via, drill, patterns in CLASES:
        c = pcbnew.NETCLASS(name)
        c.SetTrackWidth(pcbnew.FromMM(width))
        c.SetClearance(pcbnew.FromMM(clear))
        c.SetViaDiameter(pcbnew.FromMM(via))
        c.SetViaDrill(pcbnew.FromMM(drill))
        if name in PARES:
            c.SetDiffPairWidth(pcbnew.FromMM(PARES[name][0]))
            c.SetDiffPairGap(pcbnew.FromMM(PARES[name][1]))
        ns.SetNetclass(name, c)
        for pat in patterns:
            ns.SetNetclassPatternAssignment(pat, name)
    ns.RecomputeEffectiveNetclasses()

    falta = []
    for fp in b.GetFootprints():
        ref = fp.GetReference()
        if ref in SITIO:
            x, y, a = SITIO[ref]
            fp.SetPosition(pt(x, y))
            fp.SetOrientationDegrees(a)
            if ref in PEGADO:
                pegado(fp, PEGADO[ref])
        elif not fp.IsBoardOnly():
            falta.append(ref)
    ds.SetAuxOrigin(pt(0, H))
    ds.SetGridOrigin(pt(0, 0))
    pcbnew.SaveBoard(pcbfile, b)
    print('sin sitio:', falta or '-')
    juntos = pads_juntos(b)
    print(f'pads de piezas distintas a menos de {PADS_SEP} mm:', juntos or '-')


if __name__ == '__main__':
    main(sys.argv[1])
