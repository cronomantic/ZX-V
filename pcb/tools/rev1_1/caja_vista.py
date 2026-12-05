"""caja_vista.py - Imágenes de la caja con la placa dentro, en WSL (numpy y Pillow vienen con build123d).

    ~/caja-venv/bin/python pcb/tools/rev1_1/caja_vista.py SALIDA/ AUX/

Lee lo que deja caja.py (SALIDA/zxv-caja-base.stl y zxv-caja-tapa.stl; AUX/zxv-placa.stl y zxv-piezas.stl) y
escribe SALIDA/vista-*.png: la caja cerrada desde delante y desde detrás, la tapa desde arriba (con el logotipo), abierta (la tapa levantada) y la base con la
placa, vista desde arriba. Sombreado plano con z-buffer, en proyección paralela: para mirar, no para medir.
"""
import os
import struct
import sys

import numpy as np
from PIL import Image

COLORES = {'base': (62, 62, 68), 'tapa': (78, 78, 86), 'placa': (40, 120, 60), 'piezas': (180, 180, 175)}


def leer_stl(f):
    data = open(f, 'rb').read()
    if data[:5] == b'solid' and b'facet' in data[:300]:
        tri = []
        for linea in data.decode('ascii', 'replace').splitlines():
            linea = linea.strip()
            if linea.startswith('vertex'):
                tri.append([float(v) for v in linea.split()[1:4]])
        return np.array(tri, dtype=float).reshape(-1, 3, 3)
    n = struct.unpack('<I', data[80:84])[0]
    a = np.frombuffer(data[84:84 + n * 50], dtype=np.dtype([('n', '<f4', 3), ('v', '<f4', (3, 3)), ('a', '<u2')]))
    return a['v'].astype(float)


def vista(mallas, direccion, arriba=(0, 0, 1), ancho=1600, alto=1000, luz=(-0.4, -0.6, 1.0)):
    d = np.array(direccion, float)
    d /= np.linalg.norm(d)
    u = np.cross(arriba, d)
    u /= np.linalg.norm(u)
    v = np.cross(d, u)
    todos = np.concatenate([m for m, _ in mallas])
    p = todos.reshape(-1, 3)
    pu, pv = p @ u, p @ v
    esc = 0.92 * min(ancho / (pu.max() - pu.min()), alto / (pv.max() - pv.min()))
    cu, cv = (pu.max() + pu.min()) / 2, (pv.max() + pv.min()) / 2
    L = np.array(luz, float)
    L /= np.linalg.norm(L)
    zbuf = np.full((alto, ancho), -np.inf)
    img = np.full((alto, ancho, 3), 245, dtype=np.uint8)
    for tri, color in mallas:
        n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        ln = np.linalg.norm(n, axis=1)
        ok = ln > 1e-12
        tri, n = tri[ok], n[ok] / ln[ok][:, None]
        k = 0.35 + 0.65 * np.abs(n @ L)
        # lo grabado en la cara de arriba, más oscuro: con sombreado plano, el fondo del grabado saldría igual que
        # la cara. La cara de arriba (que puede ir inclinada: la tapa en cuña) es la de la normal hacia arriba con
        # más área; un grabado, lo paralelo a ella entre 0,3 y 3 mm por debajo
        area = 0.5 * ln[ok]
        arriba = n[:, 2] > 0.9
        if arriba.any():
            claves = np.round(n[arriba], 3)
            uniq, inv = np.unique(claves, axis=0, return_inverse=True)
            nt = uniq[np.argmax(np.bincount(inv.ravel(), weights=area[arriba]))]
            nt = nt / np.linalg.norm(nt)
            alto_cara = (tri.reshape(-1, 3) @ nt).max()
            hondo = alto_cara - tri.mean(axis=1) @ nt
            paralela = np.abs(n @ nt) > 0.999
            k = np.where(paralela & (hondo > 0.3) & (hondo < 3), k * 0.55, k)
        X = ancho / 2 + (tri @ u - cu) * esc
        Y = alto / 2 - (tri @ v - cv) * esc
        Z = tri @ d
        for i in range(len(tri)):
            x, y, z = X[i], Y[i], Z[i]
            x0, x1 = max(int(np.floor(x.min())), 0), min(int(np.ceil(x.max())), ancho - 1)
            y0, y1 = max(int(np.floor(y.min())), 0), min(int(np.ceil(y.max())), alto - 1)
            if x0 > x1 or y0 > y1:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
            den = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(den) < 1e-12:
                continue
            a = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / den
            b = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / den
            c = 1 - a - b
            dentro = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6)
            if not dentro.any():
                continue
            zz = a * z[0] + b * z[1] + c * z[2]
            zona = zbuf[y0:y1 + 1, x0:x1 + 1]
            gana = dentro & (zz > zona)
            zona[gana] = zz[gana]
            img[y0:y1 + 1, x0:x1 + 1][gana] = [int(cc * k[i]) for cc in color]
    img = Image.fromarray(img)
    return img


def main(salida, aux):
    base = leer_stl(os.path.join(salida, 'zxv-caja-base.stl'))
    tapa = leer_stl(os.path.join(salida, 'zxv-caja-tapa.stl'))
    placa = leer_stl(os.path.join(aux, 'zxv-placa.stl'))
    piezas = leer_stl(os.path.join(aux, 'zxv-piezas.stl'))
    sube = np.array([0, 0, 30.0])
    vistas = {
        'cerrada-delante': ([(base, COLORES['base']), (tapa, COLORES['tapa']), (piezas, COLORES['piezas'])],
                            (-0.55, -1.0, 0.75)),
        'cerrada-detras': ([(base, COLORES['base']), (tapa, COLORES['tapa']), (piezas, COLORES['piezas'])],
                           (0.55, 1.0, 0.75)),
        'lado': ([(base, COLORES['base']), (tapa, COLORES['tapa']), (piezas, COLORES['piezas'])],
                 (-1.0, -0.12, 0.12)),
        'tapa-arriba': ([(tapa, COLORES['tapa'])], (0.0, -0.25, 1.0)),
        'abierta': ([(base, COLORES['base']), (tapa + sube, COLORES['tapa']), (placa, COLORES['placa']),
                     (piezas, COLORES['piezas'])], (-0.5, -1.0, 0.9)),
        'base-y-placa': ([(base, COLORES['base']), (placa, COLORES['placa']), (piezas, COLORES['piezas'])],
                         (0.0, -0.35, 1.0)),
    }
    for nombre, (mallas, d) in vistas.items():
        vista(mallas, d).save(os.path.join(salida, f'vista-{nombre}.png'))
        print(os.path.join(salida, f'vista-{nombre}.png'))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
