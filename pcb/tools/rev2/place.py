"""place.py - El contorno, los taladros, las reglas y el sitio de cada pieza
de la placa de ZX-V, revisión 2, con el Python de KiCad.

    C:/KiCad/10.0/bin/python.exe pcb/tools/rev2/place.py pcb/ZX-V/ZX-V_v2/ZX-V_v2.kicad_pcb

Las coordenadas son en mm desde la esquina trasera izquierda de la placa (x a
la derecha, y hacia delante). Placa de 120 x 100 mm, para una Pico 2 W (la
CPU) y una Pico 2 (la ULA), soldadas a ras (la disposición aprobada el
24-11-2026, pensada para la caja):

- Detrás (y = 0), repartidos por igual: el modo, el HDMI (centrado con la
  ULA), el jack y el USB-C de la alimentación.
- Delante (y = 100): el encendido con los tres LED juntos (encendido,
  tarjeta, enlace); los dos USB-A del hub, centrados en la placa; el
  reinicio, solo, a la derecha.
- En los laterales, un USB-A del hub en cada uno; en el derecho, además, la
  microSD. A la izquierda, la pila y el reloj.
- Las Pico, con el micro-USB hacia delante, 43 mm entre sus centros; entre
  ellas, las resistencias del enlace y del rescate por SWD y, debajo, el hub
  con su cristal.
- La antena de la Pico 2 W: el recorte y las zonas sin cobre van en su
  huella (zxv:RaspberryPi_Pico2W_SWD), no aquí.
- Lo que no asoma por un panel, a 5 mm o más del borde (las paredes y los
  nervios de la caja); las pistas sí pueden ir por ahí.
- La caja, impresa en 3D (27-11-2026, con la guía de diseño de JLC3DP: pared
  de 2,0 mm para una pieza de unos 100 mm en MJF, SLS o FDM, y 0,5 mm de
  holgura entre piezas que encajan en FDM): su cara de fuera queda a SALIDA
  (2,5 mm) del canto de la placa. La boca de cada conector llega ahí (los
  USB-A, el HDMI y el jack); los LED asoman 1 mm más; los pulsadores y el
  deslizante ya asomaban (1,5 y 1,0 mm por fuera). El USB-C (J1) no puede:
  sus pads llegarían al canto; se queda donde estaba y la caja le deja una
  boca del tamaño del cuerpo del enchufe. La microSD, a ras: la tarjeta asoma.
- Cada pieza, donde la pide el flujo de su señal (para que se trace bien):
  las resistencias en serie junto al pin que las usa y alineadas con él; los
  desacoplos junto a sus pines; los pares del USB (pairs.py) sin cruces, con
  cada protección en línea con su par.

No toca el cobre (pistas, vías y zonas de cobre); se puede volver a pasar.
"""
import sys

import pcbnew

X0, Y0 = 100.0, 50.0            # dónde cae la esquina trasera izquierda en la hoja
W, H = 120.0, 100.0

ULA_X, CPU_X, PICO_Y = 46.4, 89.4, 50.0
CPU_Y = PICO_Y + 0.5                        # medio mm hacia delante: el jack queda fuera de la zona RF de la antena
RADIO = 3.0                                 # las esquinas, redondeadas
DX = ULA_X - 34.0                           # lo que se mueve el bloque del HDMI respecto a la rev 1
FRENTE = W / 2                              # los dos USB-A del frente, centrados en la placa
SALIDA = 2.5                                # la cara de fuera de la caja, desde el canto (pared 2,0 + holgura 0,5)

# ref: (x, y, ángulo). El ángulo es el de KiCad (antihorario).
SITIO = {
    # Las Pico, con el USB hacia delante
    'U2': (ULA_X, PICO_Y, 180), 'U1': (CPU_X, CPU_Y, 180),
    # Detrás, repartidos por igual: modo, HDMI, jack y USB-C
    'SW2': (17.1, 2.2, 0),              # pulsador THT en ángulo recto: el botón asoma por detrás
    'J7': (ULA_X, 8.01 - SALIDA, 180),  # HDMI, centrado con la ULA; su boca, en la cara de fuera de la caja
    'J8': (75.6, 8.9 - SALIDA - 0.5, 270),  # jack: su morro empezaba 0,5 mm dentro del canto
    'J1': (102.6, 4.2, 180),            # USB-C de la alimentación
    # HDMI: las 240 Ω y el 5 V del pin 18, el mismo bloque que en la rev 1, movido entero
    'R27': (25.11 + DX, 19.5, 90), 'R28': (27.1 + DX, 19.5, 90), 'R29': (29.1 + DX, 19.5, 90),
    'R30': (31.1 + DX, 19.5, 90), 'R23': (33.3 + DX, 19.5, 90), 'R24': (35.3 + DX, 19.5, 90),
    'R25': (37.3 + DX, 19.5, 90), 'R26': (39.3 + DX, 19.5, 90),
    'D3': (43.5 + DX, 10.0, 90), 'F2': (41.0 + DX, 14.35, 180),
    # Audio: dos cadenas hacia el jack (la derecha a la altura de su pin R, la izquierda a la de su pin T),
    # cada una con sus derivaciones a masa debajo; a 5 mm del borde y fuera de la zona sin cobre de la antena
    'R36': (59.0, 6.6, 0), 'R37': (63.4, 6.6, 0), 'C14': (67.8, 6.6, 0),
    'C12': (61.2, 10.4, 90), 'C13': (65.6, 10.4, 90), 'R38': (69.6, 10.4, 90),
    'R33': (59.0, 14.4, 0), 'R34': (63.4, 14.4, 0), 'C11': (67.6, 14.4, 0),
    'C9': (61.2, 18.3, 90), 'C10': (65.4, 18.3, 90), 'R35': (67.4, 18.3, 90),
    # Alimentación, junto al USB-C: CC, el interruptor Q1 y sus condensadores, a 5 mm del borde derecho
    'R2': (100.6, 12.5, 90), 'R1': (103.6, 12.5, 90), 'C1': (106.6, 12.5, 90),
    'Q1': (112.75, 11.5, 0), 'R40': (111.5, 16.8, 90), 'C16': (113.95, 16.8, 90),
    'C2': (111.5, 21.8, 90), 'C15': (113.95, 21.8, 90),
    # ULA: VBLANK, canal de vuelta y HPD a su izquierda (como en la rev 1); su VSYS
    'R31': (19.5 + DX, 56.3, 90), 'R32': (19.5 + DX, 39.3, 90),
    'C26': (19.5 + DX, 52.3, 270),      # el RUN de la ULA (100 nF a masa), a 5 mm de su pin 30
    'R42': (19.5 + DX, 44.3, 90), 'R43': (19.5 + DX, 48.3, 270),
    'D2': (19.5 + DX, 72.0, 90),
    # El enlace: junto a los pines de la ULA y alineado con ellos, en dos columnas (un pin sí y otro no);
    # de ahí, por debajo de la CPU, a sus pines del otro lado
    'R8': (60.2, 61.4, 0), 'R10': (60.2, 53.8, 0), 'R12': (60.2, 48.7, 0), 'R14': (60.2, 41.1, 0),
    'R9': (64.6, 58.9, 0), 'R11': (64.6, 51.3, 0), 'R13': (64.6, 46.2, 0), 'R15': (64.6, 38.6, 0),
    # Junto a los pines de la CPU: el reloj y el sonido del enlace (cruzan por debajo de la ULA a su lado
    # izquierdo) y el rescate por SWD (R51, del GP28 de la CPU; R52, del nudo del LED del enlace a los pads
    # SWD de la CPU); R51 no cabe junto a su pin, por donde pasa el par USB de subida
    'R17': (75.0, 39.1, 0), 'R52': (75.0, 42.8, 0), 'R16': (75.0, 46.5, 0), 'R51': (75.4, 51.2, 0),
    # El hub, girado: sus bajadas (fila de delante) miran a los conectores, en su orden (J10, J4, J9, J11);
    # la subida (15/16, detrás a la derecha) llega de la CPU por el pasillo entre el hub y la CPU. El cristal
    # a su izquierda (XIN/XOUT), los desacoplos detrás de VDD5/VD33F, la configuración más atrás
    'U4': (69.03, 70.0, 90), 'Y2': (61.4, 70.8, 0),
    'C19': (66.5, 63.0, 90), 'C20': (68.6, 63.0, 90), 'C18': (70.7, 63.0, 90), 'C17': (72.8, 63.0, 90),
    'R49': (67.5, 55.5, 90), 'R50': (69.9, 55.5, 90), 'R46': (72.3, 55.5, 90), 'R47': (74.7, 55.5, 90),
    'R48': (70.5, 49.5, 90), 'R45': (75.6, 70.5, 90),
    # VSYS de la CPU (pin 39), delante de ella, fuera del camino de los pares del USB
    'D1': (82.0, 81.5, 90),
    # Delante: los dos USB-A del hub, centrados. Cada protección (USBLC6), en línea con su par, girada para que
    # las dos líneas la crucen rectas; el fusible del VBUS en el centro; los condensadores, junto al VBUS
    'J4': (FRENTE - 9.5, 87.38 + SALIDA, 0), 'J9': (FRENTE + 9.5, 87.38 + SALIDA, 0),
    'D5': (55.5, 80.1, 180), 'D6': (69.5, 80.6, 270),
    'C5': (44.8, 81.6, 90),                                                 # sin pisar los pads de J4/J9
    # F1, delante a la derecha (plano de la alimentación del 26-11-2026): le llega el tronco del +5V por el lado
    # derecho y reparte el VBUS por detrás de los conectores; en el centro, entre los pares de J4 y J9, el +5V y el
    # VBUS se cruzaban. Girado: el +5V (pad 1) a la derecha, hacia el tronco; el VBUS a la izquierda
    'F1': (98.0, 79.6, 180),
    'C7': (64.6, 82.0, 90),                              # 22 µF del VBUS, junto a J9
    # Delante a la izquierda, el encendido con su LED; a la derecha, el reinicio con los LED de actividad
    # (tarjeta y enlace), como en espejo. Cada resistencia, en línea con el ánodo de su LED
    'SW3': (17.1, 98.6, 0), 'R41': (15.8, 89.0, 0),
    # los LED, SALIDA más afuera: la punta asoma 1 mm por fuera de la caja
    'LED3': (24.3, 94.38 + SALIDA, 0), 'R44': (26.8, 89.0, 90),
    'LED1': (86.5, 94.38 + SALIDA, 0), 'R22': (89.04, 89.0, 90),
    'LED2': (91.6, 94.38 + SALIDA, 0), 'R39': (94.14, 89.0, 90),
    'SW1': (102.9, 97.8, 180),
    # El RUN (100 nF a masa) junto a SW1: en el pasillo entre las Pico, junto al pin 30 de la CPU, no cabe sin
    # dejar su masa aislada o cerrarle el paso al +5V (probado el 26-11-2026); C26, junto a la ULA, en el otro
    # extremo de la pista
    'C25': (101.0, 90.0, 180),
    # Los USB-A de los laterales (el sitio en x lo ajusta pegado()), con su protección y su condensador
    # (3 mm más atrás que el frente de las Pico: lejos de los taladros de las esquinas)
    'J10': (0.0, 77.0, 270), 'J11': (0.0, 77.0, 90),
    'D7': (18.5, 77.0, 180), 'C6': (18.5, 73.0, 0),
    'C22': (24.0, 83.0, 180),           # 220 µF del VBUS de los puertos (el + a la derecha)
    # (la del derecho, en el hueco entre el hub y la CPU, en línea con su par: de ahí, el par va recto y
    # acoplado por delante de la CPU, a la altura del conector)
    'D8': (75.4, 77.0, 0), 'C21': (103.0, 82.5, 90), 'C24': (99.5, 84.0, 90),
    # A la izquierda: la pila, el reloj y las dos tiras sin montar
    'BT1': (14.0, 39.3, 90),
    'U3': (11.5, 59.0, 0), 'Y1': (17.5, 59.0, 90), 'D4': (21.5, 57.0, 0),
    'C8': (8.0, 64.5, 90), 'R21': (11.0, 64.5, 90), 'R20': (14.0, 64.5, 90),
    # J5 (UART, acodada): en el borde de atrás, entre SW2 y el HDMI; la punta de sus pines, a 0,5 mm de la cara
    # de fuera de la caja (los taladros, 10,04 mm por detrás: la huella de KiCad y la C32713262)
    'J5': (27.46, 8.0, 90), 'J6': (13.5, 19.3, 90),
    # El lateral derecho: la microSD; sus pull-up en filas debajo, en el camino de sus pistas (con un canal
    # de 3 mm libre junto a la CPU)
    'J3': (111.07, 41.9, 90),
    'R3': (105.0, 53.5, 90), 'R4': (108.0, 53.5, 90), 'R5': (111.0, 53.5, 90), 'R6': (114.0, 53.5, 90),
    'R7': (105.0, 59.0, 90), 'C3': (108.0, 59.0, 90), 'C4': (111.0, 59.0, 90),
    # USB: las 22 Ω, junto a GP14 y GP15 de la CPU (sus pines 19 y 20), en el camino del par de subida
    'R18': (102.2, 31.0, 270), 'R19': (104.4, 31.0, 270),
}
# Los USB-A de los laterales: su boca, SALIDA por fuera del borde (en la cara de fuera de la caja)
PEGADO = {'J10': 'L', 'J11': 'R'}
TALADROS = [(4.0, 4.0), (W - 4.0, 4.0), (4.0, H - 4.0), (W - 4.0, H - 4.0)]   # M3


# (clase, ancho, separación, vía, taladro, patrones de nombre de red)
CLASES = [
    ('Potencia', 0.8, 0.2, 0.8, 0.4, ['GND', '*VBUS*', '*VSYS*']),
    # los 5 V: Freerouting los rutea de 0,5 (así caben entre las piezas hasta todos sus pines; con 0,8 en el DSN
    # la placa no salía entera o dejaba masas aisladas) y route.py los ensancha después a 0,8 donde quepa
    # (ENSANCHAR): llevan la corriente de las dos Pico y de los cuatro USB-A, y con 0,5 el camino de Q1 a F1 se
    # llevaba 0,16 Ω (repaso del 26-11-2026, dev/revision-placa-v2.md)
    ('5V', 0.5, 0.2, 0.6, 0.3, ['+5V']),
    ('3V3', 0.5, 0.2, 0.6, 0.3, ['+3V3', '*RTC_VDD', '*VBAT', '*HDMI_5V', '*HUB_3V3']),
    ('HDMI', 0.2, 0.15, 0.6, 0.3, ['*ULA_D?P', '*ULA_D?N', '*ULA_CK?', '*HDMI_D?P', '*HDMI_D?N', '*HDMI_CK?']),
    ('USB', 0.2, 0.15, 0.6, 0.3, ['*USB_DP', '*USB_DN', '*USB_PICO_D?', '*USB?_DP', '*USB?_DN']),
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
    for z in list(b.Zones()):               # la franja de la antena de una versión anterior (ahora va en la huella)
        if z.GetIsRuleArea() and z.GetZoneName() == 'Antena RF':
            b.Delete(z)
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
