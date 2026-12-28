#!/usr/bin/env python3
"""
El tema de zxv-link-gui (D272), sin pantalla: de salida, el oscuro; con
theme=light en los ajustes, el claro. Se mira en la captura de la ventana el
fondo de la barra de menús. Los ajustes van a una carpeta de la prueba
(ZXV_HOME), no a los del sistema.

    theme_test.py ZXV_LINK_GUI CARPETA_TEMPORAL
"""
import os
import shutil
import struct
import subprocess
import sys
import zlib

prog, tmp = sys.argv[1], sys.argv[2]
shutil.rmtree(tmp, ignore_errors=True)
os.makedirs(os.path.join(tmp, "ZX-V"))
env = dict(os.environ, QT_QPA_PLATFORM="offscreen", ZXV_HOME=tmp)
ini = os.path.join(tmp, "ZX-V", "zxv-link-gui.ini")


def first_row(path):
    """La primera fila de un PNG de 8 bits sin entrelazar, como (r, g, b) de cada punto."""
    data = open(path, "rb").read()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, idat, width, bpp = 8, b"", 0, 0
    while pos < len(data):
        n, kind = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            width, _, depth, color, _, _, lace = struct.unpack(">IIBBBBB", body)
            assert depth == 8 and lace == 0 and color in (2, 6)
            bpp = 3 if color == 2 else 4
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    assert raw[0] in (0, 1)             # la primera fila: sin filtro, o con el de la izquierda
    row = bytearray(raw[1:1 + width * bpp])
    if raw[0] == 1:
        for i in range(bpp, len(row)):
            row[i] = (row[i] + row[i - bpp]) & 255
    return [tuple(row[i:i + 3]) for i in range(0, len(row), bpp)]


def menu_light(name):
    shot = os.path.join(tmp, name)
    r = subprocess.run([prog, "--lang", "es", "--screenshot", shot], env=env, timeout=60)
    if r.returncode or not os.path.exists(shot):
        return None
    r, g, b = first_row(shot)[-8]       # a la derecha de la barra de menús, donde no hay letras
    return (r + g + b) / 3


dark = menu_light("oscuro.png")
open(ini, "w").write("[General]\ntheme=light\n")
light = menu_light("claro.png")
os.remove(ini)
ok = dark is not None and light is not None and dark < 90 and light > 180
print("el tema de zxv-link-gui: la barra de menús sale a %s de salida y a %s con el claro: %s"
      % (dark, light, "bien" if ok else "MAL"))
sys.exit(0 if ok else 1)
