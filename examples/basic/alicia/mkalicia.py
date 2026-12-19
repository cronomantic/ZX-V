#!/usr/bin/env python3
"""
Saca del TAP original de «Alicia a través del espejo» (José Luis Cebrián,
2025, licencia MIT; original/alicia.tap) lo que usa el port al BASIC de
ZX-V (dev/propuesta-alicia.md).

Uso: mkalicia.py [--tap original/alicia.tap] [--gfx CARPETA]
                 [--listado F.bas] [--fuente F.bas] [--png CARPETA]

  --gfx DIR     los dibujos: para LOAD "x" GRAPHICS, alicia01.gfx a
                alicia19.gfx con los dibujos de las localidades (256 x 64,
                cada uno como el juego de tiles de 8 y el mapa 0, que dibuja
                MAP 0,0,0,0,0,256,64: el juego carga el de la localidad al
                entrar, como el original de su disco RAM. Los tiles repetidos
                o espejados se aprovechan; como sprites ocuparían el doble,
                con su máscara, y los 19 a la vez no caben). Con sus colores
                tal cual (el tercio de arriba de la pantalla del Spectrum con
                sus atributos); el negro con BRIGHT (el 8, que en un sprite
                es transparente) pasa a negro, el 0. La pantalla de carga,
                alicia.gfx, ya no sale de aquí: es la de la versión inglesa
                del autor (Alicia ante el espejo, D235), que se sacó una vez
                de original/alicia-en.tap simulando su carga (SkoolKit)
  --listado F   el programa del juego (y el cargador, en REM) como listado
                en texto, para trabajar sobre él: los números con su valor de
                verdad (el original enseña «0» y guarda otro valor en sus
                cinco bytes ocultos), VAL "n" y CODE "c" como el número, y
                los códigos de control y los UDG de las cadenas como CHR$.
                No es el port: es su punto de partida
  --fuente F    la fuente (96 caracteres) y los 21 UDG como líneas DATA, una
                por carácter con sus 8 bytes en hexadecimal
  --png DIR     los dibujos como PNG, para mirarlos

Se lanza una vez, a mano (no al compilar): los .gfx están en git. Solo hace
falta Python 3; usa sdk/tools/png2gfx.py para escribir el .gfx.
"""
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', '..', 'sdk', 'tools'))
import png2gfx  # noqa: E402

TOKENS = ['RND', 'INKEY$', 'PI', 'FN', 'POINT', 'SCREEN$', 'ATTR', 'AT', 'TAB', 'VAL$', 'CODE',
          'VAL', 'LEN', 'SIN', 'COS', 'TAN', 'ASN', 'ACS', 'ATN', 'LN', 'EXP', 'INT', 'SQR', 'SGN',
          'ABS', 'PEEK', 'IN', 'USR', 'STR$', 'CHR$', 'NOT', 'BIN', 'OR', 'AND', '<=', '>=', '<>',
          'LINE', 'THEN', 'TO', 'STEP', 'DEF FN', 'CAT', 'FORMAT', 'MOVE', 'ERASE', 'OPEN #',
          'CLOSE #', 'MERGE', 'VERIFY', 'BEEP', 'CIRCLE', 'INK', 'PAPER', 'FLASH', 'BRIGHT',
          'INVERSE', 'OVER', 'OUT', 'LPRINT', 'LLIST', 'STOP', 'READ', 'DATA', 'RESTORE', 'NEW',
          'BORDER', 'CONTINUE', 'DIM', 'REM', 'FOR', 'GO TO', 'GO SUB', 'INPUT', 'LOAD', 'LIST',
          'LET', 'PAUSE', 'NEXT', 'POKE', 'PRINT', 'PLOT', 'RUN', 'SAVE', 'RANDOMIZE', 'IF', 'CLS',
          'DRAW', 'CLEAR', 'RETURN', 'COPY']          # 0xA5 a 0xFF
assert len(TOKENS) == 0x100 - 0xA5


def read_tap(path):
    """Los bloques del TAP: [(cabecera o None, datos)]; la cabecera es
    (tipo, nombre, longitud, parámetro 1, parámetro 2)."""
    d = open(path, 'rb').read()
    i, out, hdr = 0, [], None
    while i < len(d):
        n = d[i] | d[i + 1] << 8
        blk = d[i + 2:i + 2 + n]
        i += 2 + n
        if blk[0] == 0 and n == 19:
            t, name, ln, p1, p2 = struct.unpack('<B10sHHH', blk[1:18])
            hdr = (t, name.decode('latin-1').rstrip(), ln, p1, p2)
        else:
            out.append((hdr, blk[1:-1]))
            hdr = None
    return out


def block(blocks, name):
    for hdr, data in blocks:
        if hdr and hdr[1] == name:
            return hdr, data
    raise SystemExit('mkalicia: no está el bloque %r' % name)


# --- Los dibujos --------------------------------------------------------------------


def spectrum_pixels(data, rows):
    """Las primeras rows filas de caracteres de una pantalla del Spectrum
    (píxeles en el orden de su memoria, luego los atributos), en índices de
    ZX-V (0-15: BRIGHT-G-R-B, como los colores del Spectrum)."""
    attrs = data[6144:] if len(data) >= 6912 else data[2048 * ((rows + 7) // 8):]
    out = []
    for y in range(rows * 8):
        third, line, row = y // 64, y % 8, (y // 8) % 8
        addr = third * 2048 + line * 256 + row * 32
        r = []
        for x in range(256):
            a = attrs[(y // 8) * 32 + x // 8]
            ink, paper, bright = a & 7, (a >> 3) & 7, (a >> 6) & 1
            c = ink if data[addr + x // 8] & (0x80 >> (x % 8)) else paper
            c |= bright << 3
            r.append(0 if c == png2gfx.TRANSPARENT else c)
        out.append(r)
    return out


def write_png(path, rows):
    raw = b''.join(b'\0' + bytes(v for c in r for v in png2gfx.PALETTE[c]) for r in rows)

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', len(rows[0]), len(rows), 8, 2, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


class Picture:
    """Unas filas de índices como la imagen que espera png2gfx.screen_data."""

    def __init__(self, rows):
        self.path, self.key = 'SCREEN', None
        self.w, self.h = len(rows[0]), len(rows)
        self.rgba = [[png2gfx.PALETTE[c] + (255,) for c in r] for r in rows]
        self.pix = rows

    def region(self, x, y, w, h):
        return [r[x:x + w] for r in self.pix[y:y + h]]


def pictures(blocks):
    """[(número de sprite, filas)]: la pantalla de carga y los 19 dibujos."""
    _, scr = block(blocks, 'SCREEN')
    out = [(0, spectrum_pixels(scr, 24))]
    for n in range(1, 20):
        hdr, data = block(blocks, str(n))
        assert len(data) == 2304, hdr
        out.append((n, spectrum_pixels(data, 8)))
    return out


# --- El listado ---------------------------------------------------------------------


def number(b):
    """El valor de los cinco bytes de un número del Spectrum."""
    if b[0] == 0:
        v = b[2] | b[3] << 8
        return v - 65536 if b[1] == 0xFF else v
    m = (b[1] | 0x80) << 24 | b[2] << 16 | b[3] << 8 | b[4]
    return (-1 if b[1] & 0x80 else 1) * m * 2.0 ** (b[0] - 160)


def fmt(v):
    if v == int(v) and abs(v) < 1e9:
        return str(int(v))
    return format(v, '.8g')


def string(chars):
    """Una cadena del original como expresión del port: los caracteres
    que se ven, entre comillas; los códigos de control y los UDG, CHR$."""
    parts, lit = [], ''
    for c in chars:
        if 32 <= c < 127 and c != 0x60:
            lit += '""' if c == 34 else chr(c)
        elif c == 0x60:
            lit += '`'
        elif c == 0x7F:
            lit += '©'
        else:
            if lit:
                parts.append('"%s"' % lit)
                lit = ''
            parts.append('CHR$ %d' % c)
    if lit or not parts:
        parts.append('"%s"' % lit)
    return '+'.join(parts)


def detokenize(b):
    """Una línea del original como texto del port (ver --listado)."""
    out, i = [], 0

    def emit(s):
        out.append(s)
    while i < len(b):
        c = b[i]
        if c == 0x0D:
            break
        if c == 0x22:                                   # una cadena
            j = i + 1
            chars = []
            while j < len(b):
                if b[j] == 0x22:
                    if j + 1 < len(b) and b[j + 1] == 0x22:
                        chars.append(0x22)
                        j += 2
                        continue
                    break
                chars.append(b[j])
                j += 1
            emit(string(chars))
            i = j + 1
            continue
        prev = out[-1][-1] if out and out[-1] else ' '
        if (chr(c).isdigit() or c == ord('.')) and not (prev.isalnum() or prev == '$'):
            j = i                                       # un número: su texto y su valor
            while b[j] != 0x0E:
                j += 1
            text = bytes(b[i:j]).decode('latin-1')
            v = number(b[j + 1:j + 6])
            try:
                same = float(text) == v
            except ValueError:
                same = False
            emit(text if same else fmt(v))
            i = j + 6
            continue
        if c >= 0xA5:
            emit(' %s ' % TOKENS[c - 0xA5])
        elif c == 0xA4:
            emit(' PLAY ')
        elif 0x80 <= c < 0xA4:
            emit('CHR$ %d' % c)
        elif c < 32:
            emit('{%d}' % c)
        else:
            emit(chr(c))
        i += 1
    s = ''.join(out)
    # VAL "n" y CODE "c" (trucos para ahorrar memoria), como el número
    import re
    s = re.sub(r'\bVAL "(-?[0-9.]+)"', lambda m: fmt(float(m.group(1))), s)
    s = re.sub(r'\bCODE "(.)"', lambda m: str(ord(m.group(1)) if m.group(1) != '`' else 0x60), s)
    s = re.sub(r'\bCODE """"', '34', s)
    # Los espacios dobles que dejan las palabras clave, fuera de las cadenas
    parts = re.split(r'("(?:[^"]|"")*")', s)
    s = ''.join(p if k % 2 else re.sub(r'  +', ' ', p) for k, p in enumerate(parts)).strip()
    return s


def program(data):
    """[(número de línea, texto)] de un programa BASIC del TAP."""
    i, out = 0, []
    while i + 4 <= len(data):
        n = data[i] << 8 | data[i + 1]
        ln = data[i + 2] | data[i + 3] << 8
        if n >= 16384:
            break                                       # las variables
        out.append((n, detokenize(data[i + 4:i + 4 + ln])))
        i += 4 + ln
    return out


def main(argv):
    args = {'--tap': os.path.join(HERE, 'original', 'alicia.tap')}
    i = 0
    while i < len(argv):
        if argv[i] not in ('--tap', '--gfx', '--listado', '--fuente', '--png') or i + 1 >= len(argv):
            print(__doc__.strip())
            return 2
        args[argv[i]] = argv[i + 1]
        i += 2
    blocks = read_tap(args['--tap'])

    if '--gfx' in args or '--png' in args:
        pics = pictures(blocks)
        if '--gfx' in args:
            for n, rows in pics:
                if n == 0:
                    continue            # la pantalla de carga: la del TAP inglés (D235)
                st = png2gfx.Store()
                if n == 0:
                    st.screens[0] = png2gfx.screen_data(Picture(rows))
                else:
                    png2gfx.level(st, 0, 8, Picture(rows), True)
                name = 'alicia.gfx' if n == 0 else 'alicia%02d.gfx' % n
                with open(os.path.join(args['--gfx'], name), 'wb') as f:
                    f.write(st.serialize())
        if '--png' in args:
            os.makedirs(args['--png'], exist_ok=True)
            for n, rows in pics:
                write_png(os.path.join(args['--png'], 'alicia-%02d.png' % n), rows)

    if '--listado' in args:
        with open(args['--listado'], 'w', encoding='utf-8', newline='\n') as f:
            for name in ('CHECK', 'ALICIA'):
                hdr, data = block(blocks, name)
                f.write('REM ==== %s (arranca en la %d)\n' % (name, hdr[3]))
                for n, t in program(data):
                    f.write('REM %d %s\n' % (n, t))
            hdr, data = block(blocks, 'JUEGO')
            f.write('REM ==== JUEGO (arranca en la %d)\n' % hdr[3])
            for n, t in program(data):
                f.write('%d %s\n' % (n, t))

    if '--fuente' in args:
        _, font = block(blocks, 'FONT')
        _, udg = block(blocks, 'UDG')
        with open(args['--fuente'], 'w', encoding='utf-8', newline='\n') as f:
            for k in range(96):
                f.write('DATA "%s": REM %s\n' % (font[8 * k:8 * k + 8].hex(), chr(32 + k)))
            for k in range(21):
                f.write('DATA "%s": REM UDG %s\n' % (udg[8 * k:8 * k + 8].hex(), chr(65 + k)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
