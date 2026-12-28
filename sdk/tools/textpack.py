#!/usr/bin/env python3
# SPDX-License-Identifier: MIT (como el SDK, sdk/LICENSE).
"""Comprime los textos de un juego para zxv_texts.h (sdk/lib/texts.c): de un
fichero por idioma, un banco por idioma y una cabecera con sus nombres.

    textpack.py -o SALIDA TEXTOS.es.txt TEXTOS.en.txt ... [opciones]

Deja SALIDA.h, con TXT_NOMBRE para cada texto, y SALIDA-es.bin,
SALIDA-en.bin..., que se ponen en el .zxv como bancos (elf2zxv.py --bank).
El idioma es lo que va entre los dos últimos puntos del nombre. El primer
fichero manda: los demás tienen que llevar los mismos textos, con los mismos
huecos y estilos; si a uno le falta algo, lo dice y no escribe nada.

El fichero, en UTF-8:

    # Un comentario (hasta el primer texto o en una línea suelta)
    [LLAVE_OK]
    La {objeto:llave de plata} gira con un chasquido.

    [GOLPE]
    {0} pierde {1} puntos.

  [NOMBRE]       empieza un texto (letras, cifras y _); se numeran en el
                 orden del primer fichero, así que los seguidos (LOG_0,
                 LOG_1...) se pueden pedir con TXT_LOG_0 + n
  {0} a {7}      un hueco, que se rellena al sacar el texto
  {objeto:...}   un estilo con nombre (hasta 15): TXT_STYLE_OBJETO. El
                 color lo pone el juego. No se meten uno dentro de otro
  un salto       dentro de un párrafo, es un espacio: las líneas las parte
                 el juego según el ancho
  una línea vacía  separa párrafos
  \\n             un salto de línea justo ahí
  \\{ \\} \\[ \\# \\\\  esos caracteres, sin su significado

Opciones:
  --prefix P     los nombres empiezan por P en vez de por TXT_
  --bas          escribe también SALIDA.bas, para ZX Basic
  --chars        dice qué caracteres usa cada idioma, para saber cuáles
                 tiene que llevar una fuente propia
"""
import argparse
import heapq
import os
import re
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from elf2zxv import tr  # noqa: E402

MAGIC = b"ZXVT"
VERSION = 1
HEAD = 32
HOLES = 8                       # los huecos: los códigos 1 a 8
STYLE_END = 0x0F                # el final de un estilo
STYLE_FIRST = 0x10              # el estilo 1; hasta el 15, 0x1E
STYLES = 15
STACK = 24                      # lo que se apila al sacar un símbolo, como mucho (TEXTS_STACK en lib/texts.c)
MAX_TEXTS = 65535
MAX_ERRORS = 20                 # los que se enseñan de una vez
NAME = re.compile(r"\[([A-Za-z_][A-Za-z0-9_]*)\]\s*$")


class Error(Exception):
    pass


# --- Los ficheros -------------------------------------------------------------------

def read_texts(path):
    """[(nombre, línea, texto tal como está)] de un fichero."""
    try:
        with open(path, encoding="utf-8-sig") as f:
            lines = f.read().split("\n")
    except OSError as e:
        raise Error("{}: {}".format(path, e.strerror))
    except UnicodeDecodeError:
        raise Error(tr("{}: not UTF-8", "{}: no está en UTF-8").format(path))
    out, seen = [], {}
    for n, line in enumerate(lines, 1):
        line = line.rstrip()
        if line.startswith("#"):
            continue
        m = NAME.match(line)
        if m:
            name = m.group(1)
            if name in seen:
                raise Error(tr("{}:{}: {} was already in line {}", "{}:{}: {} ya estaba en la línea {}")
                            .format(path, n, name, seen[name]))
            seen[name] = n
            out.append((name, n, []))
        elif line.startswith("["):
            raise Error(tr("{}:{}: not a name: {} (\\[ to start a line with it)",
                           "{}:{}: no es un nombre: {} (\\[ para empezar una línea con él)").format(path, n, line))
        elif out:
            out[-1][2].append(line.strip())
        elif line:
            raise Error(tr("{}:{}: text before the first [NAME]", "{}:{}: hay texto antes del primer [NOMBRE]")
                        .format(path, n))
    if not out:
        raise Error(tr("{}: no texts", "{}: no tiene textos").format(path))
    return out


def join(lines):
    """Las líneas en párrafos: un salto es un espacio; una o más vacías, un párrafo."""
    paras, cur = [], []
    for line in lines + [""]:
        if line:
            cur.append(line)
        elif cur:
            paras.append(" ".join(cur))
            cur = []
    return "\n\n".join(paras)


def parse(path, name, line, lines, styles, can_add):
    """El texto con sus códigos, y qué huecos y estilos lleva."""
    src, out, used, i, inside = join(lines), [], set(), 0, None

    def bad(en, es):
        raise Error("{}:{}: {}: {}".format(path, line, name, tr(en, es)))

    if not src:
        bad("it is empty", "está vacío")
    while i < len(src):
        c = src[i]
        i += 1
        if c == "\\":
            if i == len(src) or src[i] not in "n{}[]#\\":
                bad("a \\ that means nothing (\\\\ for one)", "una \\ que no significa nada (\\\\ para ponerla)")
            if src[i] == "n":
                while out and out[-1] == " ":
                    out.pop()
                out.append("\n")
                i += 1
                while i < len(src) and src[i] == " ":
                    i += 1
                continue
            out.append(src[i])
            i += 1
        elif c == "{":
            m = re.compile(r"(\d+)\}|([A-Za-z_][A-Za-z0-9_]*):").match(src, i)
            if not m:
                bad("a { that is neither {0} nor {style:...} (\\{ for one)",
                    "una { que no es ni {0} ni {estilo:...} (\\{ para ponerla)")
            i = m.end()
            if m.group(1) is not None:
                k = int(m.group(1))
                if k >= HOLES:
                    bad("{{{}}}: the holes go from {{0}} to {{7}}".format(k), "{{{}}}: los huecos van de {{0}} a {{7}}".format(k))
                out.append(chr(1 + k))
                used.add(m.group(0)[:-1])
                continue
            style = m.group(2).upper()
            if inside:
                bad("a style inside another", "un estilo dentro de otro")
            if style not in styles:
                if not can_add:
                    bad("the style {} is not in the first file".format(m.group(2)),
                        "el estilo {} no está en el primer fichero".format(m.group(2)))
                if len(styles) >= STYLES:
                    bad("more than 15 styles", "hay más de 15 estilos")
                styles.append(style)
            inside = style
            used.add(style)
            out.append(chr(STYLE_FIRST + styles.index(style)))
        elif c == "}":
            if not inside:
                bad("a } without its { (\\} for one)", "una } sin su { (\\} para ponerla)")
            inside = None
            out.append(chr(STYLE_END))
        else:
            if ord(c) < 32 and c != "\n":
                bad("a control character", "un carácter de control")
            if ord(c) > 0xFFFF:
                bad("{} cannot be used".format(c), "{} no se puede usar".format(c))
            out.append(c)
    if inside:
        bad("a style without its }", "a un estilo le falta su }")
    return "".join(out), used


def language(path):
    parts = os.path.basename(path).split(".")
    if len(parts) < 3 or not re.match(r"[a-z]{2}$", parts[-2]):
        raise Error(tr("{}: its name must say the language: texts.en.txt", "{}: el nombre tiene que decir el idioma: textos.es.txt")
                    .format(path))
    return parts[-2]


# --- La compresión: pares de símbolos que se repiten ----------------------------------

def pairs(texts, limit):
    """Los textos, en símbolos: (alfabeto, reglas, veces de cada regla,
    símbolos). Cada regla junta los dos símbolos seguidos que más salen en
    ese momento, así que las primeras n reglas valen solas."""
    alpha = sorted({c for t in texts for c in t})
    ids = {c: i for i, c in enumerate(alpha)}
    sym, nxt, prv, starts = [], [], [], []
    for t in texts:
        starts.append(len(sym))
        for k, c in enumerate(t):
            i = len(sym)
            sym.append(ids[c])
            prv.append(i - 1 if k else -1)
            nxt.append(i + 1 if k + 1 < len(t) else -1)
    where = {}
    for i, n in enumerate(nxt):
        if n >= 0:
            where.setdefault((sym[i], sym[n]), set()).add(i)
    heap = [(-len(w), p) for p, w in where.items()]
    heapq.heapify(heap)
    need = [0] * len(alpha)                     # lo que apila cada símbolo al sacarlo
    rules, counts = [], []

    def add(a, b, i):
        w = where.setdefault((a, b), set())
        w.add(i)
        heapq.heappush(heap, (-len(w), (a, b)))

    while len(alpha) + len(rules) < limit and heap:
        c, p = heapq.heappop(heap)
        w = where.get(p)
        if not w or -c != len(w):
            if w and -c > len(w):
                heapq.heappush(heap, (-len(w), p))
            continue
        if len(w) < 3:
            break
        d = max(1 + need[p[0]], need[p[1]])
        if d > STACK:
            del where[p]
            continue
        new, done = len(alpha) + len(rules), 0
        del where[p]
        for i in sorted(w):
            j = nxt[i] if sym[i] == p[0] else -1
            if j < 0 or sym[j] != p[1]:
                continue                        # «aaa»: el de en medio ya se ha juntado
            before, after = prv[i], nxt[j]
            if before >= 0:
                where.get((sym[before], p[0]), set()).discard(before)
            if after >= 0:
                where.get((p[1], sym[after]), set()).discard(j)
            sym[i], sym[j] = new, -1
            nxt[i] = after
            if after >= 0:
                prv[after] = i
                add(new, sym[after], i)
            if before >= 0:
                add(sym[before], new, before)
            done += 1
        if not done:
            continue
        rules.append(p)
        counts.append(done)
        need.append(d)
    out = []
    for s, t in zip(starts, texts):
        one, i = [], s if t else -1
        while i >= 0:
            one.append(sym[i])
            i = nxt[i]
        out.append(one)
    return alpha, rules, counts, out


def cut(texts, n, rules, base):
    """Los mismos textos con solo las n primeras reglas."""
    flat = {}

    def expand(s):
        if s < base + n:
            return [s]
        if s not in flat:
            a, b = rules[s - base]
            flat[s] = expand(a) + expand(b)
        return flat[s]

    return [[x for s in t for x in expand(s)] for t in texts]


def pack(texts, names_crc, lang):
    """El banco de un idioma (el formato, en lib/texts.c)."""
    alpha, rules, counts, syms = pairs(texts, 1 << 12)
    best = None
    for bits in range(8, 13):
        if len(alpha) > 1 << bits:
            continue
        n = min(len(rules), (1 << bits) - len(alpha))
        while n and counts[n - 1] * bits <= 3 * 8:      # una regla que no ahorra los 3 bytes que ocupa
            n -= 1
        part = cut(syms, n, rules, len(alpha))
        size = sum((len(t) * bits + 7) // 8 for t in part) + 3 * n
        if best is None or size < best[0]:
            best = (size, bits, n, part)
    if best is None:
        raise Error(tr("{}: too many different characters", "{}: demasiados caracteres distintos").format(lang))
    _, bits, n, part = best
    data, lens = bytearray(), []
    for t in part:
        start, acc, have = len(data), 0, 0
        for s in t:
            acc |= s << have
            have += bits
            while have >= 8:
                data.append(acc & 255)
                acc >>= 8
                have -= 8
        if have:
            data.append(acc)
        if len(data) - start > 0xFFFF:
            raise Error(tr("{}: a text is too long", "{}: un texto es demasiado largo").format(lang))
        lens.append(len(data) - start)
    head = bytearray()
    for c in alpha:
        head += struct.pack("<H", ord(c))
    for a, b in rules[:n]:
        head += struct.pack("<I", a | b << 12)[:3]
    while len(head) % 4:
        head.append(0)
    blocks, at = [], 0                          # dónde empieza uno de cada 16; y lo que ocupa cada uno
    for i, k in enumerate(lens):
        if i % 16 == 0:
            blocks.append(at)
        at += k
    head += struct.pack("<{}I".format(len(blocks)), *blocks)
    head += struct.pack("<{}H".format(len(lens)), *lens)
    while len(head) % 4:
        head.append(0)
    longest = max(len(t.encode("utf-8")) for t in texts) + 1
    total = HEAD + len(head)
    fixed = struct.pack("<4sBBHHHIIII", MAGIC, VERSION, bits, len(alpha), n, len(texts), names_crc, total, len(data), longest)
    fixed += struct.pack("<I", zlib.crc32(fixed + bytes(head)))
    assert len(fixed) == HEAD
    return bytes(fixed + head + data), total, longest


# --- Salida -------------------------------------------------------------------------

def write(path, data):
    """Escribe si ha cambiado (make no recompila por nada)."""
    data = data.encode("utf-8") if isinstance(data, str) else data
    try:
        with open(path, "rb") as f:
            if f.read() == data:
                os.utime(path)
                return
    except OSError:
        pass
    with open(path, "wb") as f:
        f.write(data)


def header(out, prefix, names, styles, sizes, crc):
    guard = re.sub(r"\W", "_", os.path.basename(out)).upper() + "_H"
    lines = [tr("/* Made by textpack.py: do not edit it. */", "/* Lo hace textpack.py: no lo edites. */"),
             "#ifndef " + guard, "#define " + guard, "", "enum {"]
    lines += ["    {}{},".format(prefix, n) for n in names]
    lines += ["    {}COUNT".format(prefix), "};", ""]
    if styles:
        lines += ["enum {"] + ["    {}STYLE_{} = {},".format(prefix, s, i) for i, s in enumerate(styles, 1)] + ["};"]
    lines += ["#define {}STYLES      {}".format(prefix, len(styles) + 1),
              "#define {}SIGNATURE   0x{:08X}u".format(prefix, crc),
              "#define {}SIZE        {}u".format(prefix, max(s[0] for s in sizes)),
              "#define {}HEAD        {}u".format(prefix, max(s[1] for s in sizes)),
              "#define {}LONGEST     {}u".format(prefix, max(s[2] for s in sizes)),
              "#define {}RAW         {}u".format(prefix, max(s[3] for s in sizes)), "", "#endif", ""]
    return "\n".join(lines)


def basic(out, prefix, names, styles, sizes, crc):
    guard = "__" + re.sub(r"\W", "_", os.path.basename(out)).upper() + "__"
    p = prefix.lower()
    lines = [tr("' Made by textpack.py: do not edit it.", "' Lo hace textpack.py: no lo edites."),
             "#ifndef " + guard, "#define " + guard]
    lines += ["CONST {}{} AS UInteger = {}".format(p, n.lower(), i) for i, n in enumerate(names)]
    lines += ["CONST {}style_{} AS UByte = {}".format(p, s.lower(), i) for i, s in enumerate(styles, 1)]
    lines += ["CONST {}count AS UInteger = {}".format(p, len(names)),
              "CONST {}signature AS ULong = {}".format(p, crc),
              "CONST {}size AS ULong = {}".format(p, max(s[0] for s in sizes)),
              "CONST {}head AS ULong = {}".format(p, max(s[1] for s in sizes)),
              "CONST {}longest AS UInteger = {}".format(p, max(s[2] for s in sizes)),
              "CONST {}raw AS ULong = {}".format(p, max(s[3] for s in sizes)), "#endif", ""]
    return "\n".join(lines)


def run(args):
    files = [(language(p), p, read_texts(p)) for p in args.texts]
    langs = [f[0] for f in files]
    for lang in langs:
        if langs.count(lang) > 1:
            raise Error(tr("two files in the same language: {}", "dos ficheros del mismo idioma: {}").format(lang))
    names = [t[0] for t in files[0][2]]
    if len(names) > MAX_TEXTS:
        raise Error(tr("too many texts", "demasiados textos"))
    taken = {n.upper() for n in names}
    for n in ("COUNT", "STYLES", "SIGNATURE", "SIZE", "HEAD", "LONGEST", "RAW"):
        if n in taken:
            raise Error(tr("{}: that name is taken by the header", "{}: ese nombre lo usa la cabecera").format(n))
    styles, errors, packed, first = [], [], [], {}
    for lang, path, texts in files:
        byname = {n: (line, body) for n, line, body in texts}
        for n in names:
            if n not in byname:
                errors.append(tr("{}: {} is missing", "{}: falta {}").format(path, n))
        for n, line, _ in texts:
            if n not in names:
                errors.append(tr("{}:{}: {} is not in {}", "{}:{}: {} no está en {}").format(path, line, n, files[0][1]))
        done = []
        for n in names:
            if n not in byname:
                continue
            try:
                text, used = parse(path, n, byname[n][0], byname[n][1], styles, path == files[0][1])
            except Error as e:
                errors.append(str(e))
                continue
            if path == files[0][1]:
                first[n] = used
            elif n in first and used != first[n]:
                diff = ", ".join("{" + x + "}" for x in sorted(used ^ first[n]))
                errors.append(tr("{}:{}: {}: the holes and styles are not those of {}: {}",
                                 "{}:{}: {}: los huecos y los estilos no son los de {}: {}")
                              .format(path, byname[n][0], n, files[0][1], diff))
            done.append(text)
        packed.append((lang, done))
    if errors:
        more = len(errors) - MAX_ERRORS
        if more > 0:
            errors[MAX_ERRORS:] = [tr("... and {} more", "... y {} más").format(more)]
        raise Error("\n".join(errors))
    crc = zlib.crc32("\n".join(names + ["{"] + styles).encode("ascii"))
    sizes, outputs = [], []
    for lang, texts in packed:
        data, head, longest = pack(texts, crc, lang)
        raw = sum(len(t.encode("utf-8")) + 1 for t in texts)     # sin comprimir, cada uno con su 0 (TXT_RAW)
        sizes.append((len(data), head, longest, raw))
        outputs.append(("{}-{}.bin".format(args.out, lang), data))
        print(tr("{}: {} texts, {} bytes in {} ({} %)", "{}: {} textos, {} bytes en {} ({} %)")
              .format(lang, len(texts), raw, len(data), (100 * len(data) + raw // 2) // raw))
        if args.chars:
            print("  " + "".join(sorted({c for t in texts for c in t if c > " "})))
    folder = os.path.dirname(args.out)
    if folder:
        os.makedirs(folder, exist_ok=True)
    for path, data in outputs:
        write(path, data)
    write(args.out + ".h", header(args.out, args.prefix, names, styles, sizes, crc))
    if args.bas:
        write(args.out + ".bas", basic(args.out, args.prefix, names, styles, sizes, crc))


def main():
    for s in (sys.stdout, sys.stderr):
        if hasattr(s, "reconfigure"):
            s.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(
        description=tr("Compresses the texts of a game, one file per language, for zxv_texts.h.",
                       "Comprime los textos de un juego, un fichero por idioma, para zxv_texts.h."))
    ap.add_argument("texts", nargs="+", metavar=tr("TEXTS.en.txt", "TEXTOS.es.txt"),
                    help=tr("one file per language; the first one rules", "un fichero por idioma; el primero manda"))
    ap.add_argument("-o", dest="out", required=True, metavar=tr("OUTPUT", "SALIDA"),
                    help=tr("writes OUTPUT.h and OUTPUT-en.bin...", "escribe SALIDA.h y SALIDA-es.bin..."))
    ap.add_argument("--prefix", default="TXT_", help=tr("what the names start with (TXT_)", "por lo que empiezan los nombres (TXT_)"))
    ap.add_argument("--bas", action="store_true", help=tr("also OUTPUT.bas, for ZX Basic", "también SALIDA.bas, para ZX Basic"))
    ap.add_argument("--chars", action="store_true",
                    help=tr("say which characters each language uses", "dice qué caracteres usa cada idioma"))
    args = ap.parse_args()
    if not re.match(r"[A-Za-z_][A-Za-z0-9_]*$", args.prefix):
        raise SystemExit("textpack: " + tr("that prefix is not valid", "ese prefijo no vale"))
    try:
        run(args)
    except Error as e:
        raise SystemExit("\n".join("textpack: " + line for line in str(e).split("\n")))


if __name__ == "__main__":
    main()
