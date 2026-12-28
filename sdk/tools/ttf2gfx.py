#!/usr/bin/env python3
# SPDX-License-Identifier: MIT (como el SDK, sdk/LICENSE).
"""
Dibuja un rótulo o un logotipo con una fuente TrueType u OpenType (.ttf,
.otf) y lo guarda para ZX-V: en C (un zxv_bitmap para zxv_gfx_blit), como
sprite de un .gfx (LOAD "x" GRAPHICS, zxv_gfxfile) o en PNG.

Uso: ttf2gfx.py TEXTO FUENTE [opciones] SALIDAS...

Salidas (al menos una):
  --c FICHERO.c NOMBRE    FICHERO.c y FICHERO.h: el zxv_bitmap NOMBRE (y,
                          con --own, su paleta NOMBRE_pal)
  --gfx FICHERO.gfx N     un .gfx con el logotipo como sprite N (de 0 a 255)
  --png FICHERO.png       el logotipo en PNG, con sus colores exactos y lo
                          transparente transparente

Tamaño:
  --height N              la altura de las mayúsculas (la de la H), en
                          píxeles (24 si no se dice)
  --max-width N           si pasa de N píxeles de ancho, más pequeño
  --max-height N          si pasa de N píxeles de alto, más pequeño
  --spacing N             N píxeles más entre las letras (puede ser negativo)
  --weight N              el grosor de una fuente variable (100 a 900...)

Colores. Sin --own, los 15 de siempre (los números son los del BASIC; el 8
es el transparente y no vale):
  --bands C,C,...         el relleno en bandas iguales de arriba abajo (15)
  --outline C[,AN]        un contorno de AN píxeles (1) del color C
  --shadow C[,DX,DY]      una sombra del color C desplazada DX, DY (1, 1)
  --highlight C           un brillo de 1 píxel del color C en el borde de
                          arriba de cada trazo
  --threshold N           de 1 a 255: lo que tiene que cubrir la letra un
                          píxel para pintarlo (110)
Con --own N, una paleta propia de N colores (de 2 a 15) para una tabla de
color (spec §4.6): degradado suave y bordes suaves contra el fondo; el 0 es
el color del fondo y el 8 queda transparente:
  --own N
  --gradient RRGGBB,RRGGBB,...   el relleno, de arriba abajo
  --outline RRGGBB[,AN]
  --shadow RRGGBB[,DX,DY]
  --background RRGGBB     el color sobre el que va (000000)

Necesita Pillow (pip install pillow), con FreeType.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import png2gfx  # noqa: E402  (tr, la paleta, pack y el .gfx)

tr = png2gfx.tr
TRANSPARENT = 8
SS = 8          # el supermuestreo: la letra se dibuja a 8 x y se reduce

HELP_EN = """
Draws a title or a logo with a TrueType or OpenType font (.ttf, .otf) and
saves it for ZX-V: in C (a zxv_bitmap for zxv_gfx_blit), as a sprite in a
.gfx (LOAD "x" GRAPHICS, zxv_gfxfile) or as a PNG.

Usage: ttf2gfx.py TEXT FONT [options] OUTPUTS...

Outputs (at least one):
  --c FILE.c NAME         FILE.c and FILE.h: the zxv_bitmap NAME (and, with
                          --own, its palette NAME_pal)
  --gfx FILE.gfx N        a .gfx with the logo as sprite N (0 to 255)
  --png FILE.png          the logo as a PNG, with its exact colours and the
                          transparent part transparent

Size:
  --height N              the capital height (that of H), in pixels (24 if
                          not given)
  --max-width N           if wider than N pixels, smaller
  --max-height N          if taller than N pixels, smaller
  --spacing N             N more pixels between letters (may be negative)
  --weight N              the weight of a variable font (100 to 900...)

Colours. Without --own, the 15 standard ones (the BASIC numbers; 8 is the
transparent one and is not allowed):
  --bands C,C,...         the fill in equal bands, top to bottom (15)
  --outline C[,W]         an outline W pixels wide (1) in colour C
  --shadow C[,DX,DY]      a shadow in colour C moved DX, DY (1, 1)
  --highlight C           a 1-pixel highlight in colour C on the top edge of
                          every stroke
  --threshold N           1 to 255: how much of a pixel the letter must cover
                          to paint it (110)
With --own N, an own palette of N colours (2 to 15) for a colour table
(spec §4.6): smooth gradient and smooth edges against the background; 0 is
the background colour and 8 stays transparent:
  --own N
  --gradient RRGGBB,RRGGBB,...   the fill, top to bottom
  --outline RRGGBB[,W]
  --shadow RRGGBB[,DX,DY]
  --background RRGGBB     the colour it goes on (000000)

Needs Pillow (pip install pillow), with FreeType.
"""


def die(msg):
    raise SystemExit("ttf2gfx: " + msg)


try:
    from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont, features
except ImportError:
    Image = None


# --- La letra ----------------------------------------------------------------------


def load_font(path, size, weight):
    try:
        f = ImageFont.truetype(path, size)
    except OSError as e:
        die("%s: %s" % (path, e))
    if weight is not None:
        try:
            axes = f.get_variation_axes()
        except OSError:
            die(tr("--weight: %s is not a variable font", "--weight: %s no es una fuente variable") % path)
        f.set_variation_by_axes([weight] + [a["default"] for a in axes[1:]])
    return f


def text_mask(text, path, cap, weight=None, spacing=0, max_w=None, max_h=None):
    """La cobertura del texto (L, 0 a 255) a tamaño de pantalla, con la
    altura de la H de cap píxeles, más pequeña si no cabe."""
    while True:
        if cap < 4:
            die(tr("the text does not fit in --max-width/--max-height",
                   "el texto no cabe en --max-width/--max-height"))
        size = cap * SS
        for _ in range(8):      # el tamaño de la fuente que da esa H
            b = load_font(path, size, weight).getbbox("H")
            size = max(4, int(round(size * cap * SS / max(1, b[3] - b[1]))))
        f = load_font(path, size, weight)
        x, pos = 0, []
        for ch in text:
            pos.append(x)
            x += f.getlength(ch) + spacing * SS
        asc, desc = f.getmetrics()
        m = Image.new("L", (int(x) + 2 * size, asc + desc + 8 * SS), 0)
        d = ImageDraw.Draw(m)
        for ch, px in zip(text, pos):
            d.text((px + 4 * SS, 4 * SS), ch, font=f, fill=255)
        box = m.getbbox()
        if box is None:
            die(tr("the font draws nothing for %r", "la fuente no dibuja nada para %r") % text)
        m = m.crop(box)
        w, h = (m.width + SS - 1) // SS, (m.height + SS - 1) // SS
        if (max_w and w > max_w) or (max_h and h > max_h):
            cap -= 1
            continue
        big = Image.new("L", (w * SS, h * SS), 0)
        big.paste(m, (0, 0))
        return big.resize((w, h), Image.BOX)


def grow(m, r):
    return m.filter(ImageFilter.MaxFilter(2 * r + 1)) if r else m


def padded(m, p):
    out = Image.new("L", (m.width + 2 * p, m.height + 2 * p), 0)
    out.paste(m, (p, p))
    return out


# --- Los dos estilos -----------------------------------------------------------------


def draw_standard(m, o):
    """Con los 15 de siempre: índices de la paleta (TRANSPARENT fuera)."""
    m = m.point(lambda v: 255 if v >= o["threshold"] else 0)
    ow = o["outline"][1] if o["outline"] else 0
    sd = o["shadow"][1:] if o["shadow"] else (0, 0)
    m = padded(m, ow + max(abs(sd[0]), abs(sd[1])) + 1)
    W, H = m.size
    idx = Image.new("L", (W, H), TRANSPARENT)
    ol = grow(m, ow) if o["outline"] else m
    if o["shadow"]:
        idx.paste(o["shadow"][0], (0, 0, W, H), ImageChops.offset(ol, sd[0], sd[1]))
    if o["outline"]:
        idx.paste(o["outline"][0], (0, 0, W, H), ol)
    box = m.getbbox()
    top, bot = box[1], box[3]
    bands = o["bands"]
    fill = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(fill)
    for y in range(top, bot):
        d.line([(0, y), (W, y)], fill=bands[min(len(bands) - 1, (y - top) * len(bands) // (bot - top))])
    idx.paste(fill, (0, 0), m)
    if o["highlight"] is not None:
        idx.paste(o["highlight"], (0, 0, W, H), ImageChops.subtract(m, ImageChops.offset(m, 0, 1)))
    rows = crop_rows(idx)
    pal = [png2gfx.PALETTE[i] for i in range(16)]
    return rows, pal


def draw_own(m, o):
    """Con paleta propia: el 0 es el fondo, el 8 lo transparente."""
    ow = o["outline"][1] if o["outline"] else 0
    sd = o["shadow"][1:] if o["shadow"] else (0, 0)
    m = padded(m, ow + max(abs(sd[0]), abs(sd[1])) + 2)
    W, H = m.size
    bg = o["background"]
    img = Image.new("RGB", (W, H), bg)
    ol = grow(m, ow) if o["outline"] else m
    if o["shadow"]:
        img.paste(o["shadow"][0], (0, 0, W, H), ImageChops.offset(ol, sd[0], sd[1]))
    if o["outline"]:
        img.paste(o["outline"][0], (0, 0, W, H), ol)
    box = m.getbbox()
    top, bot = box[1], box[3]
    stops = o["gradient"]
    g = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(g)
    for y in range(top, bot):
        t = (y - top) / max(1, bot - top - 1) * (len(stops) - 1)
        i = min(int(t), len(stops) - 2) if len(stops) > 1 else 0
        k = t - i if len(stops) > 1 else 0
        c0, c1 = stops[i], stops[min(i + 1, len(stops) - 1)]
        d.line([(0, y), (W, y)], fill=tuple(int(round(c0[j] + (c1[j] - c0[j]) * k)) for j in range(3)))
    img.paste(g, (0, 0), m)
    # Lo que se ve: la letra, el contorno (y un píxel más de borde suave) y la sombra.
    seen = grow(m, ow + 1) if o["outline"] else m
    if o["shadow"]:
        seen = ImageChops.lighter(seen, ImageChops.offset(ol, sd[0], sd[1]))
    # La paleta: el fondo (el 0), el contorno, la sombra y, con lo que queda,
    # el degradado en pasos iguales (así no se pierden sus extremos); cada
    # píxel, el más parecido (los bordes suaves, mezcla con el fondo, también).
    base = [bg]
    for e in (o["outline"], o["shadow"]):
        if e and e[0] not in base:
            base.append(e[0])
    steps = o["own"] - len(base)
    if steps < 1:
        die(tr("--own %d: no colours left for the gradient", "--own %d: no quedan colores para el degradado") % o["own"])
    ramp = []
    for s in range(steps):
        t = s / max(1, steps - 1) * (len(stops) - 1)
        i = min(int(t), len(stops) - 2) if len(stops) > 1 else 0
        k = t - i if len(stops) > 1 else 0
        c0, c1 = stops[i], stops[min(i + 1, len(stops) - 1)]
        ramp.append(tuple(int(round(c0[j] + (c1[j] - c0[j]) * k)) for j in range(3)))
    colours = base + [c for c in ramp if c not in base]
    ip_, sp = img.load(), seen.load()
    near = {}
    free = [i for i in range(1, 16) if i != TRANSPARENT]
    slot, pal = {0: 0}, [bg] * 16
    idx = Image.new("L", (W, H), TRANSPARENT)
    ip = idx.load()
    for y in range(H):
        for x in range(W):
            if not sp[x, y]:
                continue
            r, g, b = ip_[x, y]
            if (r, g, b) not in near:
                near[r, g, b] = min(range(len(colours)), key=lambda n: 3 * (colours[n][0] - r) ** 2
                                    + 4 * (colours[n][1] - g) ** 2 + 2 * (colours[n][2] - b) ** 2)
            n = near[r, g, b]
            if n not in slot:
                slot[n] = free.pop(0)
                pal[slot[n]] = colours[n]
            ip[x, y] = slot[n]
    return crop_rows(idx), pal


def crop_rows(idx):
    """Las filas de índices, recortadas a lo que no es transparente."""
    mask = idx.point(lambda v: 0 if v == TRANSPARENT else 255)
    idx = idx.crop(mask.getbbox())
    px = idx.load()
    return [[px[x, y] for x in range(idx.width)] for y in range(idx.height)]


# --- Las salidas ---------------------------------------------------------------------


def write_c(path, name, rows, pal, own, cmd):
    w, h = len(rows[0]), len(rows)
    data = png2gfx.pack(rows)
    row_bytes = (w + 1) // 2
    stride = (row_bytes + 3) & ~3
    padded_data = b"".join(data[y * row_bytes:(y + 1) * row_bytes] + b"\x88" * (stride - row_bytes)
                           for y in range(h))
    base = os.path.splitext(path)[0]
    hname = os.path.basename(base) + ".h"
    # La guarda acaba en _INCLUDED: así no puede ser ninguna de las macros
    # del dibujo (NOMBRE_W y NOMBRE_H), aunque el fichero y el dibujo se
    # llamen igual. Solo el propio nombre del dibujo podría coincidir.
    guard = "".join(c if c.isalnum() else "_" for c in os.path.basename(base).upper()) + "_H_INCLUDED"
    if name == guard:
        die(tr("--c: %r is the name of the include guard of %s; choose another one",
               "--c: %r es el nombre de la guarda de %s; elige otro") % (name, hname))
    head = "/* Generado por ttf2gfx.py; no lo edites a mano. Para rehacerlo:\n *   %s */\n" % cmd.replace("*/", "* /")
    h_text = (head + "#ifndef %s\n#define %s\n#include \"zxv_gfx.h\"\n\n" % (guard, guard)
              + "#define %s_W %d\n#define %s_H %d\n\n" % (name.upper(), w, name.upper(), h)
              + "extern const zxv_bitmap %s;\n" % name
              + ("extern const uint16_t %s_pal[16];   /* RGB565 */\n" % name if own else "")
              + "\n#endif\n")
    lines = []
    for y in range(h):
        row = padded_data[y * stride:(y + 1) * stride]
        lines.append("    " + ", ".join("0x%02x" % b for b in row) + ",")
    c_text = (head + "#include \"%s\"\n\n" % hname
              + "static const uint8_t %s_pix[%d] __attribute__((aligned(4))) = {\n" % (name, stride * h)
              + "\n".join(lines) + "\n};\n\n"
              + "const zxv_bitmap %s = { (uint8_t *)%s_pix, %d, %d, %d, 0 };\n" % (name, name, stride, w, h))
    if own:
        c_text += ("\nconst uint16_t %s_pal[16] = {\n    " % name
                   + ", ".join("0x%04x" % png2gfx.rgb565(*c) for c in pal) + "\n};\n")
    for p, t in ((path, c_text), (base + ".h", h_text)):
        try:
            with open(p, "w", encoding="utf-8", newline="\n") as f:
                f.write(t)
        except OSError as e:
            die("%s: %s" % (p, e.strerror))


def write_gfx(path, n, rows):
    st = png2gfx.Store()
    png2gfx.put_sprite(st, n, rows, len(rows[0]), len(rows))
    try:
        open(path, "wb").write(st.serialize())
    except OSError as e:
        die("%s: %s" % (path, e.strerror))


def write_png(path, rows, pal):
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGBA", (w, h))
    img.putdata([(0, 0, 0, 0) if v == TRANSPARENT else pal[v] + (255,) for row in rows for v in row])
    try:
        img.save(path)
    except OSError as e:
        die("%s: %s" % (path, e.strerror))


# --- Las opciones --------------------------------------------------------------------


def number(text, lo, hi, what):
    return png2gfx.number(text, lo, hi, what)


def colour_index(text, what):
    v = number(text, 0, 15, what)
    if v == TRANSPARENT:
        die(tr("%s: 8 is the transparent colour", "%s: el 8 es el transparente") % what)
    return v


def rgb(text, what):
    if len(text) != 6:
        die(tr("%s: RRGGBB expected, not %r", "%s: se esperaba RRGGBB, no %r") % (what, text))
    try:
        v = int(text, 16)
    except ValueError:
        die(tr("%s: RRGGBB expected, not %r", "%s: se esperaba RRGGBB, no %r") % (what, text))
    return (v >> 16, (v >> 8) & 255, v & 255)


def effect(text, what, own, width_form):
    """--outline C[,AN] o --shadow C[,DX,DY], con C índice o RRGGBB."""
    p = text.split(",")
    c = rgb(p[0], what) if own else colour_index(p[0], what)
    if width_form:
        if len(p) > 2:
            die("%s C[,%s]" % (what, tr("W", "AN")))
        return (c, number(p[1], 1, 8, what) if len(p) > 1 else 1)
    if len(p) not in (1, 3):
        die("%s C[,DX,DY]" % what)
    return (c, number(p[1], -8, 8, what), number(p[2], -8, 8, what)) if len(p) == 3 else (c, 1, 1)


ONE = {"--height", "--max-width", "--max-height", "--spacing", "--weight", "--bands", "--outline",
       "--shadow", "--highlight", "--threshold", "--own", "--gradient", "--background", "--png"}
TWO = {"--c", "--gfx"}


def main(argv):
    if argv and argv[0] in ("-h", "--help"):
        print(tr(HELP_EN, __doc__).strip())
        return 0
    if len(argv) < 2 or argv[0].startswith("--") or argv[1].startswith("--"):
        print(tr(HELP_EN, __doc__).strip())
        return 2
    if Image is None or not features.check("freetype2"):
        die(tr("needs Pillow with FreeType (pip install pillow)", "necesita Pillow con FreeType (pip install pillow)"))
    text, font, rest = argv[0], argv[1], argv[2:]
    if not text.strip():
        die(tr("the text is empty", "el texto está vacío"))
    raw = {}
    i = 0
    while i < len(rest):
        a = rest[i]
        n = 1 if a in ONE else 2 if a in TWO else None
        if n is None:
            die(tr("unknown option: %s", "opción desconocida: %s") % a)
        args = rest[i + 1:i + 1 + n]
        if len(args) < n or any(x.startswith("--") for x in args):
            die(tr("%s: missing arguments", "%s: faltan argumentos") % a)
        raw[a] = rest[i + 1:i + 1 + n]
        i += 1 + n
    if not any(k in raw for k in ("--c", "--gfx", "--png")):
        die(tr("no output: --c, --gfx or --png", "no hay salida: --c, --gfx o --png"))
    own = "--own" in raw
    one = {k: v[0] for k, v in raw.items() if len(v) == 1}
    for k in (("--bands", "--highlight", "--threshold") if own else ("--gradient", "--background")):
        if k in raw:
            die(tr("%s goes %s --own", "%s va %s --own") % (k, tr("without", "sin") if own else tr("with", "con")))
    o = {
        "own": number(one["--own"], 2, 15, "--own") if own else None,
        "threshold": number(one.get("--threshold", "110"), 1, 255, "--threshold"),
        "outline": effect(one["--outline"], "--outline", own, True) if "--outline" in one else None,
        "shadow": effect(one["--shadow"], "--shadow", own, False) if "--shadow" in one else None,
        "highlight": colour_index(one["--highlight"], "--highlight") if "--highlight" in one else None,
    }
    if own:
        if "--gradient" not in one:
            die(tr("--own needs --gradient", "--own necesita --gradient"))
        o["gradient"] = [rgb(c, "--gradient") for c in one["--gradient"].split(",")]
        o["background"] = rgb(one.get("--background", "000000"), "--background")
    else:
        o["bands"] = [colour_index(c, "--bands") for c in one.get("--bands", "15").split(",")]
    m = text_mask(text, font, number(one.get("--height", "24"), 4, 192, "--height"),
                  weight=number(one["--weight"], 1, 1000, "--weight") if "--weight" in one else None,
                  spacing=number(one.get("--spacing", "0"), -16, 64, "--spacing"),
                  max_w=number(one["--max-width"], 8, 1024, "--max-width") if "--max-width" in one else None,
                  max_h=number(one["--max-height"], 8, 1024, "--max-height") if "--max-height" in one else None)
    rows, pal = (draw_own if own else draw_standard)(m, o)
    w, h = len(rows[0]), len(rows)
    if w > 1024 or h > 1024:
        die(tr("%d x %d: at most 1024 x 1024", "%d x %d: como mucho 1024 x 1024") % (w, h))
    used = sorted({v for row in rows for v in row} - {TRANSPARENT})
    cmd = "ttf2gfx.py " + " ".join(a if a and all(c.isalnum() or c in "-_.,/:=+" for c in a) else "'%s'" % a
                                   for a in argv)
    if "--c" in raw:
        name = raw["--c"][1]
        if not (name[:1].isalpha() or name[:1] == "_") or not all(c.isalnum() or c == "_" for c in name):
            die(tr("--c: %r is not a C name", "--c: %r no es un nombre de C") % name)
        write_c(raw["--c"][0], name, rows, pal, own, cmd)
    if "--gfx" in raw:
        write_gfx(raw["--gfx"][0], number(raw["--gfx"][1], 0, 255, "sprite"), rows)
    if "--png" in raw:
        write_png(raw["--png"][0], rows, pal)
    print(tr("%d x %d pixels, colours %s", "%d x %d píxeles, colores %s") % (w, h, ",".join(map(str, used))))
    if own:
        print(tr("palette (RRGGBB): ", "paleta (RRGGBB): ")
              + " ".join("%d=%02X%02X%02X" % ((i,) + pal[i]) for i in [0] + used if i))
    return 0


if __name__ == "__main__":
    for stream in (sys.stdout, sys.stderr):
        if not stream.isatty():
            stream.reconfigure(encoding="utf-8")
    sys.exit(main(sys.argv[1:]))
