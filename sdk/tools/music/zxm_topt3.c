/*
 * zxm_topt3.c - Una canción .zxm (zxm_song.h) a PT3, o a TurboSound con los
 * dos AY: lo contrario de zxm_pt3.c, para lo que solo usa los AY (zxv-music
 * con una salida .pt3).
 *
 * Cada posición da un patrón del PT3 por AY (sus tres pistas, con las filas
 * de la posición); los que salen iguales se escriben una vez. Las casillas
 * se escriben como las lee zxm_pt3.c, así que leer el PT3 que sale da la
 * misma canción (lo comprueba emulator/tests/music/zxm_test.c, con el
 * reproductor del PT3 en los dos).
 *
 * No se puede, y lo dice: con pistas de muestras, con un tempo que no sea
 * 125 (el PT3 da 50 pasos por segundo), con más de 32 instrumentos del AY o
 * 16 ornamentos en un AY (se numeran otra vez en cada uno: el TurboSound
 * lleva los suyos en cada PT3), 255 posiciones u 85 patrones del PT3 por AY, con efectos que
 * no son del PT3 o con una envolvente de forma 15 sin instrumento en la
 * misma casilla.
 *
 * Licencia MIT, como el resto del SDK.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zxm_song.h"

#define PT3_PATTERNS 85         /* en las posiciones va el patrón × 3, hasta 0xFE */

typedef struct {
    uint8_t *d;
    size_t n, cap;
    int bad;                    /* sin memoria */
} buf_t;

static void put(buf_t *b, int v)
{
    if (b->n == b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 4096;
        uint8_t *d = realloc(b->d, cap);
        if (!d) {
            b->bad = 1;
            return;
        }
        b->d = d;
        b->cap = cap;
    }
    b->d[b->n++] = (uint8_t)v;
}

static void put_bytes(buf_t *b, const uint8_t *d, size_t n)
{
    for (size_t i = 0; i < n; i++)
        put(b, d[i]);
}

static void set16(buf_t *b, size_t at, size_t v)
{
    if (at + 1 < b->n) {
        b->d[at] = (uint8_t)v;
        b->d[at + 1] = (uint8_t)(v >> 8);
    }
}

typedef struct {
    zxms_warn_fn fn;
    void *ctx;
    int failed;
    int ins[64], orn[64];       /* el número en el PT3 de cada instrumento y ornamento de la canción, o -1 */
} out_t;

static void fail(out_t *o, const char *msg)
{
    if (!o->failed && o->fn)
        o->fn(o->ctx, msg);
    o->failed = 1;
}

/* El número del efecto en el PT3 (las órdenes 1-9), o 0. */
static int fx_number(int code)
{
    switch (code) {
    case 'g': return 1;
    case 'p': return 2;
    case '9': return 3;
    case 'o': return 4;
    case 'i': return 5;
    case 'e': return 8;
    case 't': return 9;
    }
    return 0;
}

/* Una casilla: las órdenes, la nota (o 0xD0, o 0xC0) y los parámetros de
 * los efectos. zxm_pt3.c pone en la casilla el ruido primero y luego los
 * efectos del último al primero; aquí, al revés. */
static void cell(buf_t *b, const zxms_cell_t *c, out_t *o)
{
    int fx[2], nfx = 0;
    for (int k = 0; k < 2; k++) {
        if (!(c->has & (ZXM_C_FX1 << k)))
            continue;
        if (c->fx[k] == 'n')
            continue;
        if (!fx_number(c->fx[k])) {
            fail(o, "un efecto que no es del PT3: no se puede pasar a PT3");
            return;
        }
        fx[nfx++] = k;
    }
    for (int i = nfx - 1; i >= 0; i--)
        put(b, fx_number(c->fx[fx[i]]));
    for (int k = 0; k < 2; k++)
        if ((c->has & (ZXM_C_FX1 << k)) && c->fx[k] == 'n')
            put(b, 0x20 + (c->fxp[k][0] & 31));

    int ins = (c->has & ZXM_C_INS) ? o->ins[c->ins & 63] : -1, orn = (c->has & ZXM_C_ORN) ? o->orn[c->orn & 63] : -1;
    if (((c->has & ZXM_C_INS) && ins < 0) || ((c->has & ZXM_C_ORN) && orn < 0)) {
        fail(o, "un instrumento o un ornamento que no tiene la canción");
        return;
    }
    if (c->has & ZXM_C_ENV) {
        int shape = c->env & 15;
        if (shape) {
            if (ins >= 0) {
                put(b, 0x10 + shape);
                put(b, c->env_period >> 8);
                put(b, c->env_period & 255);
                put(b, ins * 2);
                ins = -1;
            } else if (shape <= 14) {
                put(b, 0xB1 + shape);
                put(b, c->env_period >> 8);
                put(b, c->env_period & 255);
            } else {
                fail(o, "la envolvente de forma 15 sin instrumento en la casilla: no cabe en un PT3");
                return;
            }
            if (c->env & ZXM_ENV_SET_ONLY)
                put(b, 0xB0);
        } else if (ins >= 0 && orn >= 0) {
            put(b, 0xF0 + orn);
            put(b, ins * 2);
            ins = orn = -1;
        } else if (ins >= 0) {
            put(b, 0x10);
            put(b, ins * 2);
            ins = -1;
        } else {
            put(b, 0xB0);
        }
    }
    if (orn >= 0)
        put(b, 0x40 + orn);
    if (ins > 0)
        put(b, 0xD0 + ins);
    if ((c->has & ZXM_C_VOL) && c->vol >= 1 && c->vol <= 15)
        put(b, 0xC0 + c->vol);
    if (!(c->has & ZXM_C_NOTE))
        put(b, 0xD0);
    else if (c->note >= 1 && c->note <= 96)
        put(b, 0x50 + c->note - 1);
    else
        put(b, 0xC0);                   /* soltar o cortar: en el AY, lo mismo */
    for (int i = 0; i < nfx; i++) {
        const uint8_t *p = c->fxp[fx[i]];
        switch (c->fx[fx[i]]) {
        case 'p':                       /* el retardo, la distancia (la calcula el reproductor) y el paso */
            put(b, p[0]);
            put(b, 0);
            put(b, 0);
            put(b, p[1]);
            put(b, p[2]);
            break;
        case 'g':
        case 'e':
            put(b, p[0]);
            put(b, p[1]);
            put(b, p[2]);
            break;
        case 'i':
            put(b, p[0]);
            put(b, p[1]);
            break;
        default:
            put(b, p[0]);
            break;
        }
    }
}

/* Una pista de rows filas (pat, o vacía con -1): una entrada por casilla con
 * algo (y en la fila 0, y cada 255), con las filas que dura cada una. */
static void channel(buf_t *b, const zxms_t *s, int pat, int rows, out_t *o)
{
    static const zxms_cell_t empty;
    int skip = -1, r = 0;
    while (r < rows) {
        int next = r + 1;
        while (next < rows && next - r < 255 && !(pat >= 0 && next < s->pat[pat].rows && s->pat[pat].cells[next].has))
            next++;
        if (next - r != skip) {
            skip = next - r;
            put(b, 0xB1);
            put(b, skip);
        }
        cell(b, pat >= 0 && r < s->pat[pat].rows ? &s->pat[pat].cells[r] : &empty, o);
        r = next;
    }
    put(b, 0);
}

/* Lo ya escrito, para escribir una vez lo que se repite. */
typedef struct {
    size_t at, n;
} piece_t;

typedef struct {
    piece_t *p;
    int n, cap;
} pieces_t;

/* Pone d (n bytes) en b, o donde ya estaba: dónde. */
static size_t share(buf_t *b, pieces_t *w, const uint8_t *d, size_t n)
{
    for (int i = 0; i < w->n; i++)
        if (w->p[i].n == n && !memcmp(b->d + w->p[i].at, d, n))
            return w->p[i].at;
    if (w->n == w->cap) {
        int cap = w->cap ? w->cap * 2 : 64;
        piece_t *p = realloc(w->p, (size_t)cap * sizeof *p);
        if (!p) {
            b->bad = 1;
            return 0;
        }
        w->p = p;
        w->cap = cap;
    }
    size_t at = b->n;
    put_bytes(b, d, n);
    w->p[w->n++] = (piece_t){ at, n };
    return at;
}

static void text(buf_t *b, const char *s, int len)
{
    int end = 0;
    for (int i = 0; i < len; i++) {
        char c = end ? 0 : s[i];
        if (!c)
            end = 1;
        put(b, c >= 32 && c < 127 ? c : ' ');
    }
}

/* Los números en el PT3 (max) de los instrumentos o los ornamentos (n en la
 * canción) que usa el AY chip: el mismo si cabe, y los demás en los huecos;
 * first, el que tiene cada pista al empezar, siempre el mismo. Con low, el
 * hueco 0 solo para uno que va siempre con la envolvente en la casilla: el
 * instrumento 0 del PT3 solo se pone así. 0, o -1 si no caben. */
static int renumber(const zxms_t *s, int chip, int field, int n, int max, int low, int first, int map[64])
{
    int used[64] = { 0 }, taken[32] = { 0 }, plain[64] = { 0 };
    used[first] = plain[first] = 1;
    for (int p = 0; p < s->npos; p++)
        for (int t = chip * 3; t < chip * 3 + 3; t++) {
            int pat = s->pos[p].pat[t];
            if (pat < 0)
                continue;
            for (int r = 0; r < s->pat[pat].rows && r < s->pos[p].rows; r++) {
                const zxms_cell_t *c = &s->pat[pat].cells[r];
                if (c->has & field) {
                    int i = (field == ZXM_C_INS ? c->ins : c->orn) & 63;
                    used[i] = 1;
                    if (!(c->has & ZXM_C_ENV))
                        plain[i] = 1;   /* sin envolvente en la casilla */
                }
            }
        }
    for (int i = 0; i < 64; i++) {
        map[i] = -1;
        if (used[i] && i < max && i < n && (i >= low || !plain[i])) {
            map[i] = i;
            taken[i] = 1;
        }
    }
    /* Primero los que necesitan un hueco normal; luego los que van con la
     * envolvente, que también caben en el 0. */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0, slot = max - 1; i < 64; i++) {
            if (!used[i] || map[i] >= 0 || i >= n || plain[i] != !pass)
                continue;
            while (slot >= low && taken[slot])
                slot--;
            if (slot >= low) {
                map[i] = slot;
                taken[slot] = 1;
            } else if (!taken[0] && !plain[i]) {
                map[i] = 0;
                taken[0] = 1;
            } else {
                return -1;
            }
        }
    return 0;
}

/* El PT3 del AY chip (0 o 1): sus tres pistas. */
static void module(buf_t *b, const zxms_t *s, int chip, out_t *o)
{
    if (renumber(s, chip, ZXM_C_INS, s->n_ayins, 32, 1, 1, o->ins) ||
        renumber(s, chip, ZXM_C_ORN, s->n_orns, 16, 0, 0, o->orn)) {
        fail(o, "más de 32 instrumentos del AY (31 si no van con la envolvente) o 16 ornamentos en un AY: no caben en un PT3");
        return;
    }
    int conf = chip ? s->ay2 : -1;
    int version = (conf >= 0 ? conf >> 4 : s->flags >> 4) & 7;
    int table = (conf >= 0 ? conf : s->ay_table) & 3;
    text(b, "ProTracker 3.", 13);
    put(b, '0' + version);
    text(b, " compilation of ", 16);
    text(b, s->title, 32);
    text(b, " by ", 4);
    text(b, s->author, 32);
    put(b, ' ');
    put(b, table);
    put(b, s->speed & 255);
    put(b, s->npos);
    put(b, s->loop < s->npos ? s->loop : 0);
    while (b->n < 0xC9)
        put(b, 0);

    /* Los patrones del PT3: uno por cada trío de pistas y filas distinto. */
    int (*key)[4] = malloc(sizeof(int[4]) * (size_t)s->npos), npat = 0;
    if (!key) {
        b->bad = 1;
        return;
    }
    for (int p = 0; p < s->npos; p++) {
        int k[4] = { s->pos[p].pat[chip * 3], s->pos[p].pat[chip * 3 + 1], s->pos[p].pat[chip * 3 + 2],
                     s->pos[p].rows };
        int i = 0;
        while (i < npat && memcmp(key[i], k, sizeof k))
            i++;
        if (i == npat) {
            if (npat == PT3_PATTERNS) {
                fail(o, "más de 85 patrones distintos por AY: no caben en un PT3");
                break;
            }
            memcpy(key[npat++], k, sizeof k);
        }
        put(b, i * 3);
    }
    put(b, 0xFF);

    pieces_t w = { NULL, 0, 0 };
    /* El instrumento y el ornamento que no suenan, para los huecos. */
    static const uint8_t silent[] = { 0, 1, 0x01, 0x90, 0, 0 }, still[] = { 0, 1, 0 };
    size_t at_silent = share(b, &w, silent, sizeof silent), at_still = share(b, &w, still, sizeof still);
    for (int k = 0; k < 32; k++)
        set16(b, 0x69 + 2 * (size_t)k, at_silent);
    for (int k = 0; k < 16; k++)
        set16(b, 0xA9 + 2 * (size_t)k, at_still);
    for (int i = 0; i < 64; i++) {
        const zxms_blob_t *x = i < s->n_ayins && o->ins[i] >= 0 ? &s->ayins[i] : NULL;
        if (x && x->data && x->size >= 2)
            set16(b, 0x69 + 2 * (size_t)o->ins[i], share(b, &w, x->data, (size_t)x->size));
        x = i < s->n_orns && o->orn[i] >= 0 ? &s->orns[i] : NULL;
        if (x && x->data && x->size >= 2)
            set16(b, 0xA9 + 2 * (size_t)o->orn[i], share(b, &w, x->data, (size_t)x->size));
    }
    size_t table_at = b->n;
    set16(b, 0x67, table_at);
    for (int i = 0; i < npat * 6; i++)
        put(b, 0);
    for (int i = 0; i < npat && !b->bad; i++)
        for (int c = 0; c < 3; c++) {
            buf_t ch = { NULL, 0, 0, 0 };
            channel(&ch, s, key[i][c], key[i][3], o);
            if (ch.bad)
                b->bad = 1;
            else
                set16(b, table_at + (size_t)i * 6 + (size_t)c * 2, share(b, &w, ch.d, ch.n));
            free(ch.d);
        }
    free(w.p);
    free(key);
}

uint8_t *zxms_to_pt3(const zxms_t *s, size_t *size, zxms_warn_fn warn, void *ctx)
{
    out_t o = { warn, ctx, 0, { 0 }, { 0 } };
    if (s->smp_tracks)
        fail(&o, "la canción usa pistas de muestras: un PT3 solo lleva los AY");
    else if (s->ay_tracks != 3 && s->ay_tracks != 6)
        fail(&o, "la canción no tiene pistas del AY");
    else if (s->tempo != 125)
        fail(&o, "el tempo no es 125: un PT3 va siempre a 50 pasos por segundo");
    else if (s->npos < 1 || s->npos > 255)
        fail(&o, "más de 255 posiciones: no caben en un PT3");
    if (o.failed)
        return NULL;
    /* Cada PT3 aparte: sus punteros cuentan desde su principio. */
    buf_t b = { NULL, 0, 0, 0 };
    module(&b, s, 0, &o);
    size_t n1 = b.n;
    if (s->ay_tracks == 6) {
        buf_t b2 = { NULL, 0, 0, 0 };
        module(&b2, s, 1, &o);
        put_bytes(&b, b2.d, b2.n);
        if (b2.bad)
            b.bad = 1;
        free(b2.d);
        size_t n2 = b.n - n1;
        /* El final de un TurboSound: "PT3!", el tamaño de cada uno y "02TS". */
        const char *tail = "PT3!";
        put_bytes(&b, (const uint8_t *)tail, 4);
        put(&b, (int)(n1 & 255));
        put(&b, (int)(n1 >> 8));
        put_bytes(&b, (const uint8_t *)tail, 4);
        put(&b, (int)(n2 & 255));
        put(&b, (int)(n2 >> 8));
        put_bytes(&b, (const uint8_t *)"02TS", 4);
        if (n1 > 0xFFFF || n2 > 0xFFFF)
            fail(&o, "un PT3 de más de 64 KB: no cabe");
    } else if (n1 > 0xFFFF) {
        fail(&o, "un PT3 de más de 64 KB: no cabe");
    }
    if (o.failed || b.bad) {
        if (b.bad && !o.failed && warn)
            warn(ctx, "sin memoria");
        free(b.d);
        return NULL;
    }
    *size = b.n;
    return b.d;
}
