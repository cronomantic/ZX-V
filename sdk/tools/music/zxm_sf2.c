/*
 * zxm_sf2.c - Una muestra de una SoundFont 2 (.sf2): la que suena con un
 * programa (preset) y una tecla, para el conversor de MIDI (D129).
 *
 * Una SoundFont tiene presets (banco y programa: el 0 de General MIDI, el
 * 128 de la batería), cada uno con zonas por teclas que apuntan a
 * instrumentos, y estos, con sus zonas, a muestras de 16 bits con su tecla,
 * su afinación y su bucle. De todo eso sale aquí una sola muestra: la de la
 * zona del preset y del instrumento que cubre la tecla. Se pierde lo demás
 * (las capas, las capas por velocidad, las envolventes, los filtros, los
 * moduladores, el estéreo): el conversor tiene una muestra por canal.
 *
 * Licencia MIT, como el resto del SDK.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "zxm_song.h"

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

typedef struct {
    const uint8_t *smpl;
    uint32_t smpl_len;          /* en bytes */
    const uint8_t *rec[7];      /* phdr, pbag, pgen, inst, ibag, igen, shdr */
    uint32_t count[7];
} sf2_t;

enum { PHDR, PBAG, PGEN, INST, IBAG, IGEN, SHDR };
static const char *const rec_id[7] = { "phdr", "pbag", "pgen", "inst", "ibag", "igen", "shdr" };
static const uint32_t rec_size[7] = { 38, 4, 4, 22, 4, 4, 46 };

/* Los generadores que se miran. */
enum { G_INSTRUMENT = 41, G_KEYRANGE = 43, G_COARSE = 51, G_FINE = 52, G_SAMPLE = 53, G_MODES = 54, G_ROOT = 58 };

static int parse(sf2_t *f, const uint8_t *m, size_t n)
{
    memset(f, 0, sizeof *f);
    if (n < 12 || memcmp(m, "RIFF", 4) || memcmp(m + 8, "sfbk", 4))
        return -1;
    size_t end = 8 + (size_t)le32(m + 4);
    if (end > n)
        end = n;
    for (size_t a = 12; a + 8 <= end;) {
        uint32_t len = le32(m + a + 4);
        if (a + 8 + len > end)
            break;
        if (!memcmp(m + a, "LIST", 4) && len >= 4) {
            const uint8_t *type = m + a + 8;
            for (size_t b = a + 12; b + 8 <= a + 8 + len;) {
                uint32_t sl = le32(m + b + 4);
                if (b + 8 + sl > a + 8 + len)
                    break;
                if (!memcmp(type, "sdta", 4) && !memcmp(m + b, "smpl", 4)) {
                    f->smpl = m + b + 8;
                    f->smpl_len = sl;
                } else if (!memcmp(type, "pdta", 4)) {
                    for (int k = 0; k < 7; k++)
                        if (!memcmp(m + b, rec_id[k], 4)) {
                            f->rec[k] = m + b + 8;
                            f->count[k] = sl / rec_size[k];
                        }
                }
                b += 8 + sl + (sl & 1);
            }
        }
        a += 8 + len + (len & 1);
    }
    for (int k = 0; k < 7; k++)
        if (!f->rec[k] || f->count[k] < 2)     /* cada lista acaba con un registro de más */
            return -1;
    return f->smpl ? 0 : -1;
}

/* Lo que dice una zona (de un preset o de un instrumento). */
typedef struct {
    int lo, hi;                 /* las teclas */
    int link;                   /* el instrumento o la muestra, o -1 (la zona global) */
    int coarse, fine, modes, root;
} zone_t;

/* La zona z de la lista bag/gen (PBAG y PGEN, o IBAG e IGEN), sobre lo que
 * diga la global (base). */
static zone_t read_zone(const sf2_t *f, int bag, int gen, uint32_t z, int link_op, const zone_t *base)
{
    zone_t r = base ? *base : (zone_t){ 0, 127, -1, 0, 0, 0, -1 };
    r.link = -1;
    if (z + 1 >= f->count[bag])
        return r;
    uint32_t g0 = le16(f->rec[bag] + 4 * z), g1 = le16(f->rec[bag] + 4 * (z + 1));
    for (uint32_t g = g0; g < g1 && g + 1 < f->count[gen]; g++) {
        const uint8_t *p = f->rec[gen] + 4 * g;
        int op = le16(p), amount = (int16_t)le16(p + 2);
        if (op == G_KEYRANGE) {
            r.lo = p[2];
            r.hi = p[3];
        } else if (op == link_op) {
            r.link = le16(p + 2);
        } else if (op == G_COARSE) {
            r.coarse = amount;
        } else if (op == G_FINE) {
            r.fine = amount;
        } else if (op == G_MODES) {
            r.modes = amount & 3;
        } else if (op == G_ROOT) {
            r.root = amount;
        }
    }
    return r;
}

/* De las zonas [z0, z1) de un preset o un instrumento, la que cubre la tecla
 * (o, si ninguna, la más cercana); la global, en *global. -1 si no hay. */
static int pick_zone(const sf2_t *f, int bag, int gen, uint32_t z0, uint32_t z1, int link_op, int key,
                     const zone_t *base, zone_t *out)
{
    zone_t global = base ? *base : (zone_t){ 0, 127, -1, 0, 0, 0, -1 };
    int best = -1, best_d = 1 << 30;
    for (uint32_t z = z0; z < z1; z++) {
        zone_t r = read_zone(f, bag, gen, z, link_op, &global);
        if (r.link < 0) {
            if (z == z0)
                global = r, global.link = -1;   /* la primera sin enlace: la global */
            continue;
        }
        int d = key < r.lo ? r.lo - key : key > r.hi ? key - r.hi : 0;
        if (d < best_d) {
            best_d = d;
            best = (int)z;
            *out = r;
        }
    }
    return best;
}

/* El preset del banco y el programa; si no está, el del programa en otro
 * banco (o, en el 128, el primero de ese banco), y si no, el primero. */
static int pick_preset(const sf2_t *f, int bank, int program)
{
    int any_bank = -1, same_bank = -1;
    for (uint32_t i = 0; i + 1 < f->count[PHDR]; i++) {
        const uint8_t *p = f->rec[PHDR] + 38 * i;
        int pr = le16(p + 20), bk = le16(p + 22);
        if (pr == program && bk == bank)
            return (int)i;
        if (bk == bank && same_bank < 0)
            same_bank = (int)i;
        if (pr == program && any_bank < 0 && bank != 128 && bk != 128)
            any_bank = (int)i;
    }
    if (bank == 128 && same_bank >= 0)
        return same_bank;
    if (any_bank >= 0)
        return any_bank;
    return f->count[PHDR] > 1 ? 0 : -1;
}

int zxm_sf2_wave(const uint8_t *m, size_t n, int bank, int program, int key, zxm_wave_t *w, char name[21],
                 const char **why)
{
    const char *dummy;
    if (!why)
        why = &dummy;
    memset(w, 0, sizeof *w);
    if (name)
        name[0] = 0;
    sf2_t f;
    if (parse(&f, m, n)) {
        *why = "no es una SoundFont 2";
        return -1;
    }
    int pi = pick_preset(&f, bank, program);
    if (pi < 0) {
        *why = "la SoundFont no tiene presets";
        return -1;
    }
    const uint8_t *ph = f.rec[PHDR] + 38 * (uint32_t)pi;
    uint32_t pz0 = le16(ph + 24), pz1 = le16(ph + 38 + 24);
    zone_t pz, iz;
    if (pick_zone(&f, PBAG, PGEN, pz0, pz1, G_INSTRUMENT, key, NULL, &pz) < 0 ||
        (uint32_t)pz.link + 1 >= f.count[INST]) {
        *why = "el preset no tiene instrumentos";
        return -1;
    }
    const uint8_t *in = f.rec[INST] + 22 * (uint32_t)pz.link;
    uint32_t iz0 = le16(in + 20), iz1 = le16(in + 22 + 20);
    if (pick_zone(&f, IBAG, IGEN, iz0, iz1, G_SAMPLE, key, NULL, &iz) < 0 ||
        (uint32_t)iz.link + 1 >= f.count[SHDR]) {
        *why = "el instrumento no tiene muestras";
        return -1;
    }
    const uint8_t *sh = f.rec[SHDR] + 46 * (uint32_t)iz.link;
    uint32_t start = le32(sh + 20), end = le32(sh + 24), ls = le32(sh + 28), le = le32(sh + 32),
             rate = le32(sh + 36);
    int pitch = sh[40], correction = (int8_t)sh[41];
    if (end <= start || (size_t)end * 2 > f.smpl_len || !rate) {
        *why = "la muestra de la SoundFont está dañada";
        return -1;
    }
    uint32_t len = end - start, loop = len;
    if ((iz.modes & 1) && ls >= start && le > ls && le <= end) {
        loop = ls - start;
        len = le - start;
    }
    w->pcm = malloc(sizeof(int16_t) * len);
    if (!w->pcm) {
        *why = "sin memoria";
        return -1;
    }
    for (uint32_t i = 0; i < len; i++)
        w->pcm[i] = (int16_t)le16(f.smpl + 2 * ((size_t)start + i));
    w->len = len;
    w->loop = loop;
    /* La tecla de la muestra y su afinación (en centésimas): la muestra
     * suena a rate en root; se devuelve afinada para que key suene como en
     * la SoundFont. */
    int root = iz.root >= 0 && iz.root < 128 ? iz.root : pitch < 128 ? pitch : 60;
    double cents = correction + iz.fine + pz.fine + 100.0 * (iz.coarse + pz.coarse);
    double r = rate * pow(2.0, (key - root + cents / 100.0) / 12.0);
    w->rate = (uint32_t)(r < 1 ? 1 : r > 1e7 ? 1e7 : r + 0.5);
    w->root = key;
    if (name) {
        memcpy(name, sh, 20);
        name[20] = 0;
    }
    return 0;
}
