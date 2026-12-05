"""piezas.py - Las piezas de la revisión 1.1 de la placa de ZX-V: qué es cada una y dónde se
compra, con al menos dos fuentes (D125: la placa no depende de un fabricante de placas ni de
componentes).

    python pcb/tools/rev1_1/piezas.py netlist.net [salida.csv]

Lee el netlist del esquema (kicad-cli sch export netlist) y escribe la lista de material
genérica: una fila por pieza distinta, con sus referencias, la descripción que vale para
comprarla a cualquiera, la huella y, por cada fuente, fabricante, número del fabricante (MPN),
distribuidor y número del distribuidor (el de Mouser, solo si se ha leído en su página: si no,
se pide por el MPN). Las piezas se reconocen por su número LCSC (el campo
LCSC del esquema, que es también el del paquete de JLCPCB); las que no lo tienen, por la
referencia (U1, U2, J6).

`COMPROBADO` dice cuándo y dónde se miró cada fuente en su página: existencias, que no esté
descatalogada (EOL) y, en LCSC, que JLCPCB la monte en Economic. Antes de dar la placa por
terminada (o de pedirla) se vuelven a mirar todas.
"""
import csv
import os
import re
import sys

COMPROBADO = '27-11-2026: LCSC en jlcpcb.com/partdetail (existencias, mínimo 1, «Economic and Standard», sin EOL); Mouser en mouser.es'

# clave (LCSC o referencia): (descripción genérica, en inglés: es para el fabricante; [(fabricante, MPN, distribuidor,
# número, nota), ...])
# La primera fuente es la del número LCSC del esquema. «Mouser: en catálogo» = la página existe y la pieza
# está activa, pero las existencias no se pudieron leer (Mouser bloqueó la consulta): mirarlas antes de pedir.
PIEZAS = {
    # ---- placas
    'U1': ('Raspberry Pi Pico 2 or Pico 2 W (CPU); a Pico 2 W is best in sockets (two 1x20 female headers)',
           [('Raspberry Pi', 'SC1631 (Pico 2)', 'Raspberry Pi resellers', '', ''),
            ('Raspberry Pi', 'SC1633 (Pico 2 W)', 'Raspberry Pi resellers', '', '')]),
    'U2': ('Raspberry Pi Pico 2 (ULA)',
           [('Raspberry Pi', 'SC1631', 'Raspberry Pi resellers', '', '')]),
    # ---- conectores y mandos
    'C3151650': ('USB-C receptacle, 6 pins, power only, horizontal (GCT USB4125 footprint)',
                 [('GCT', 'USB4125-GF-A', 'LCSC', 'C3151650', '998 en JLCPCB'),
                  ('GCT', 'USB4125-GF-A', 'Mouser', '', '170 138'),
                  ('HCTL', 'HC-TYPE-C-6P-01A', 'LCSC', 'C2894893', 'misma huella (plano)'),
                  ('Same Sky', 'UJC-HP-3-SMT-TR', 'LCSC', 'C3198015', 'misma huella (plano)')]),
    'C599115': ('USB-A receptacle, THT, right angle, standard footprint (pins 0/2.5/4.5/7 mm, shell 13.14 mm)',
                [('Amphenol', '87520-0010BLF', 'LCSC', 'C599115', '16 170'),
                 ('Amphenol', '87520-0010BLF', 'Mouser', '', '23 239'),
                 ('Molex', '67643-0910', 'Mouser', '', 'misma huella (KiCad); sin mirar'),
                 ('Bel', 'SS-52100-001', 'Mouser', '', 'misma huella (plano); sin mirar')]),
    'C7501809': ('HDMI type A receptacle, right angle, SMD (Molex 208658-1001 footprint)',
                 [('Hong Cheng', 'HC-HDMI0019T-1', 'LCSC', 'C7501809', 'entra en la huella (plano)'),
                  ('Molex', '208658-1001', 'Mouser', '', '7 167')]),
    'C20182914': ('3.5 mm stereo jack, THT, right angle (TRS)',
                  [('Same Sky', 'SJ1-3523N', 'LCSC', 'C20182914', '244'),
                   ('Same Sky', 'SJ1-3523N', 'Mouser', '', '25 859')]),
    'C114218': ('microSD socket, push-push, card detect',
                [('Hirose', 'DM3AT-SF-PEJM5', 'LCSC', 'C114218', '11 420'),
                 ('Hirose', 'DM3AT-SF-PEJM5', 'Mouser', '', '83 813')]),
    'C226259': ('Slide switch SPDT, THT, right angle, 2 mm pitch (power)',
                [('C&K', 'OS102011MA1QN1', 'LCSC', 'C226259', '5 013'),
                 ('C&K', 'OS102011MA1QN1', 'Mouser', '', '24 887'),
                 ('Shou Han', 'SK12D07VG4', 'LCSC', 'C393937', 'misma huella (plano)')]),
    'C231320': ('Tactile switch 6x6 mm, THT, right angle (Omron B3F-315x footprint)',
                [('Omron', 'B3F-3152', 'LCSC', 'C231320', ''),
                 ('Omron', 'B3F-3152', 'Mouser', '', '2 576'),
                 ('C&K', 'PTS645VL31-2 LFS', 'Mouser', '', '12 222; misma huella (plano)')]),
    'C22363833': ('CR2032 coin cell holder, SMD, end tabs (BS-6 type)',
                  [('Lian Xin', 'CR2032-BS-6', 'LCSC', 'C22363833', '9 291'),
                   ('Keystone', '1060TR', 'Mouser', '', '18 975; la huella, por comprobar con su plano')]),
    'C32713262': ('Pin header 1x3, 2.54 mm, right angle (UART0)',
                  [('Generic', '', 'LCSC', 'C32713262', ''), ('Generic', '', 'Any', '', '')]),
    'J6': ('Pin header 1x4, 2.54 mm (I2C, not fitted)', [('Generic', '', 'Any', '', '')]),
    # ---- LED THT de 3 mm, tumbados
    'C125082': ('LED 3 mm THT, green, diffused',
                [('Lite-On', 'LTL-4231N', 'LCSC', 'C125082', '3 459'),
                 ('Lite-On', 'LTL-4231N', 'Mouser', '859-LTL-4231N', '34 067')]),
    'C779435': ('LED 3 mm THT, blue',
                [('Tuozhan', 'TZ-L2-03YYBB2BCJ30-001', 'LCSC', 'C779435', '100 611'),
                 ('Kingbright', 'WP710A10QBD/D', 'Mouser', '', '14 137')]),
    'C125081': ('LED 3 mm THT, red, diffused',
                [('Lite-On', 'LTL-4221N', 'Mouser', '859-LTL-4221N', '47 473'),
                 ('Everlight', '204-10SURD/S530-A3-L', 'LCSC', 'C99771', '123 954 (en LCSC el LTL-4221N tiene 156)')]),
    # ---- semiconductores
    'C7519': ('USB ESD protection, 2 lines, SOT-23-6',
              [('ST', 'USBLC6-2SC6', 'LCSC', 'C7519', '28 698'),
               ('ST', 'USBLC6-2SC6', 'Mouser', '511-USBLC6-2SC6', '83 858')]),
    'C7440': ('Real-time clock PCF8563, I2C, SO-8',
              [('NXP', 'PCF8563T/5,518', 'LCSC', 'C7440', '81 768'),
               ('NXP', 'PCF8563T/5,518', 'Mouser', '771-PCF8563T/5518', '44 316'),
               ('Gatemode', 'BM8563ESA', 'LCSC', 'C269877', 'compatible pin a pin')]),
    'C37704': ('Dual Schottky diode, common cathode, BAT54C, SOT-23',
               [('Nexperia', 'BAT54C,215', 'LCSC', 'C37704', '416 379'),
                ('onsemi', 'SBAT54CLT1G', 'Mouser', '863-SBAT54CLT1G', '426 154')]),
    'C8598': ('Schottky diode 1 A 40 V, SOD-123 (or SOD-123F/FL)',
              [('Changjing', 'B5819W', 'LCSC', 'C8598', '1 054 232'),
               ('onsemi', 'MBR140SFT1G', 'Mouser', '863-MBR140SFT1G', '79 532'),
               ('onsemi', 'MBR140SFT1G', 'LCSC', 'C43381', '14 709')]),
    'C15127': ('P-channel MOSFET, -30 V, ~60 mOhm at -4.5 V, SOT-23 (pin 1 G, 2 S, 3 D)',
               [('AOS', 'AO3401A', 'LCSC', 'C15127', '835 715'),
                ('Diodes', 'DMG3401LSN-7', 'Mouser', '621-DMG3401LSN-7', '44 322'),
                ('Diodes', 'DMG3401LSN-7', 'LCSC', 'C150722', '6 734')]),
    'C32346': ('Crystal 32.768 kHz, 12.5 pF load, 3215 (2 pads)',
               [('Epson', 'Q13FC13500004 (FC-135, 12,5 pF)', 'LCSC', 'C32346', '224 209'),
                ('Epson', 'FC-135 32.7680KA-A', 'Mouser', '', '11 221; la carga de 12,5 pF, por comprobar en su hoja')]),
    # ---- protección y condensadores grandes
    'C89656': ('PTC resettable fuse, 2 A hold, 6 V, 1206',
               [('Bourns', 'MF-NSMF200-2', 'LCSC', 'C89656', '18 929'),
                ('Bourns', 'MF-NSMF200-2', 'Mouser', '', '14 005'),
                ('JDT', 'ASMD1206-200', 'LCSC', 'C135342', '34 631')]),
    'C126816': ('PTC resettable fuse, 200 mA hold, 0805',
                [('Littelfuse', '0805L020YR', 'LCSC', 'C126816', '3 535'),
                 ('Littelfuse', '0805L020YR', 'Mouser', '', '2 020')]),
    'C125979': ('Aluminium electrolytic capacitor 220 uF 16 V, SMD 6.3x7.7 mm',
                [('Nichicon', 'UWT1C221MCL1GS', 'LCSC', 'C125979', '35 087'),
                 ('Nichicon', 'UWT1C221MCL1GS', 'Mouser', '', '20 449')]),
    # ---- pasivos: cualquier 0805 (1206 el de 22 µF) de esas características
    'C12891': ('Ceramic capacitor 22 uF 25 V X5R, 1206',
               [('Samsung', 'CL31A226KAHNNNE', 'LCSC', 'C12891', '3 641 978'),
                ('Samsung', 'CL31A226KAHNNNE', 'Mouser', '', 'Mouser: en catálogo')]),
    'C15850': ('Ceramic capacitor 10 uF 25 V X5R, 0805',
               [('Samsung', 'CL21A106KAYNNNE', 'LCSC', 'C15850', '8 893 938'),
                ('Samsung', 'CL21A106KAYNNNE', 'Mouser', '', 'Mouser: en catálogo')]),
    'C49678': ('Ceramic capacitor 100 nF 50 V X7R, 0805',
               [('Yageo', 'CC0805KRX7R9BB104', 'LCSC', 'C49678', '19 573 276'),
                ('Yageo', 'CC0805KRX7R9BB104', 'Mouser', '', '2 179 278')]),
    'C1710': ('Ceramic capacitor 10 nF 50 V X7R, 0805',
              [('Samsung', 'CL21B103KBANNNC', 'LCSC', 'C1710', '3 185 110'),
               ('Samsung', 'CL21B103KBANNNC', 'Mouser', '', 'Mouser: en catálogo')]),
    'C46653': ('Ceramic capacitor 1 nF 50 V X7R, 0805',
               [('Samsung', 'CL21B102KBCNNNC', 'LCSC', 'C46653', '1 067 940'),
                ('Samsung', 'CL21B102KBCNNNC', 'Mouser', '', 'Mouser: en catálogo')]),
}
# Resistencias de 0805, 1 %, 1/8 W: LCSC (UNI-ROYAL, Basic en JLCPCB) y Yageo RC0805FR-07 en Mouser
RES = {  # LCSC: (valor, Yageo, existencias en JLCPCB, existencias en Mouser)
    'C17561': ('22 Ohm', 'RC0805FR-0722RL', '994 059', 'en catálogo'),
    'C17634': ('33 Ohm', 'RC0805FR-0733RL', '985 275', 'en catálogo'),
    'C17408': ('100 Ohm', 'RC0805FR-07100RL', '5 913 847', '1 215 951'),
    'C17572': ('240 Ohm', 'RC0805FR-07240RL', '239 013', '66 056'),
    'C17630': ('330 Ohm', 'RC0805FR-07330RL', '1 072 815', 'en catálogo'),
    'C17513': ('1 kOhm', 'RC0805FR-071KL', '37 661 045', '1 924 017'),
    'C17673': ('4.7 kOhm', 'RC0805FR-074K7L', '4 958 317', '180 725'),
    'C27834': ('5.1 kOhm', 'RC0805FR-075K1L', '2 327 913', 'en catálogo'),
    'C17414': ('10 kOhm', 'RC0805FR-0710KL', '43 195 168', 'en catálogo'),
    'C149504': ('100 kOhm', 'RC0805FR-07100KL', '2 605 475', 'en catálogo'),
}
UNIROYAL = {'C17561': '0805W8F220JT5E', 'C17634': '0805W8F330JT5E', 'C17408': '0805W8F1000T5E',
            'C17572': '0805W8F2400T5E', 'C17630': '0805W8F3300T5E', 'C17513': '0805W8F1001T5E',
            'C17673': '0805W8F4701T5E', 'C27834': '0805W8F5101T5E', 'C17414': '0805W8F1002T5E',
            'C149504': '0805W8F1003T5E'}
MOUSER_VISTO = {'C17561', 'C17634', 'C17630', 'C27834'}   # su número de Mouser, leído en su página
for k, (val, yageo, jlc, mou) in RES.items():
    PIEZAS[k] = (f'Resistor {val}, 1 %, 1/8 W, 0805',
                 [('UNI-ROYAL', UNIROYAL[k], 'LCSC', k, jlc),
                  ('Yageo', yageo, 'Mouser', ('603-' + yageo) if k in MOUSER_VISTO else '', 'Mouser: ' + mou)])


def clave(ref, c):
    return c['fields'].get('LCSC') or ref


def bom(net):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from netlist import load
    comps, _ = load(net)
    grupos = {}
    for ref, c in comps.items():
        grupos.setdefault(clave(ref, c), []).append(ref)
    filas, faltan = [], []
    orden = lambda r: (re.sub(r'\d', '', r), int(re.sub(r'\D', '', r) or 0))
    for k, refs in sorted(grupos.items(), key=lambda kv: orden(sorted(kv[1], key=orden)[0])):
        refs.sort(key=orden)
        c = comps[refs[0]]
        if k not in PIEZAS:
            faltan.append((k, refs))
            continue
        desc, fuentes = PIEZAS[k]
        filas.append(dict(refs=refs, n=len(refs), valor=c['value'], huella=c['footprint'], desc=desc,
                          montaje='a mano' if c['dnp'] else '', fuentes=fuentes))
    return filas, faltan


def escribir_csv(filas, path):
    with open(path, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['Referencias', 'Cantidad', 'Valor', 'Descripción', 'Huella', 'Notas',
                    'Fabricante 1', 'MPN 1', 'Distribuidor 1', 'Número 1',
                    'Fabricante 2', 'MPN 2', 'Distribuidor 2', 'Número 2', 'Otras fuentes'])
        for r in filas:
            fu = r['fuentes']
            a = fu[0] if fu else ('', '', '', '', '')
            b = fu[1] if len(fu) > 1 else ('', '', '', '', '')
            otras = '; '.join(f'{x[0]} {x[1]} ({x[2]} {x[3]})'.strip() for x in fu[2:])
            w.writerow([' '.join(r['refs']), r['n'], r['valor'], r['desc'], r['huella'], r['montaje'],
                        a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], otras])


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    filas, faltan = bom(sys.argv[1])
    for r in filas:
        fu = ' | '.join(f'{x[0]} {x[1]} ({x[2]} {x[3]}{": " + x[4] if x[4] else ""})' for x in r['fuentes'])
        print(f"{','.join(r['refs'])} ×{r['n']}: {r['desc']} — {fu}")
    print(len(filas), 'piezas distintas,', sum(r['n'] for r in filas), 'en total; sin datos:', faltan or '-')
    if len(sys.argv) > 2:
        escribir_csv(filas, sys.argv[2])
