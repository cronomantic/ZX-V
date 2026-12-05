/*
 * zxm_midi.c - Un fichero MIDI (SMF de tipo 0 o 1) a una canción .zxm
 * (zxm_song.h) para los AY y las pistas de muestras: dev/propuesta-midi.md
 * (D126-D129), con los ajustes de cada canal y su JSON.
 *
 * El MIDI va en ticks de negra, con canales de muchas notas a la vez e
 * instrumentos por número; el .zxm, en filas, con pistas de una nota y sus
 * instrumentos dentro. Lo que hace, por orden:
 *
 *   1. Lee las notas (con el pedal, CC64, alargándolas), los tempos, el
 *      primer compás, los programas, el volumen (CC7) y la expresión (CC11).
 *   2. La rejilla: R filas por negra, la más pequeña de 2, 3, 4, 6, 8, 12 y
 *      16 que recoge casi todos los inicios de nota (o la que se diga). Cada
 *      nota empieza y acaba en la fila más cercana.
 *   3. El tempo: la velocidad (ticks por fila) y el tempo (32-255; el tick
 *      dura 2,5 / tempo s) con el tick cerca de 1/50 s, que es a lo que van
 *      los instrumentos del AY; para un PT3, el tempo 125 justo. Los cambios
 *      de tempo, con la velocidad (el efecto t del PT3).
 *   4. Las voces: la batería (el canal 10) en dos pistas, una con el bombo y
 *      los toms (tono) y otra con la caja, los charles y los platos (ruido);
 *      cada canal de los demás, una pista por lo menos (primero el bajo y la
 *      melodía, luego los que más notas tienen) y las que sobren, a los de
 *      acordes. Las notas de un acorde que no caben no suenan (y se cuenta).
 *   5. Los instrumentos: las plantillas de zxv-tracker por familias de
 *      General MIDI (pulsación los pianos y las guitarras, ataque y caída
 *      las cuerdas y los vientos, vibrato las flautas...).
 *   6. Las muestras, para los canales que las piden: su WAV o lo de su
 *      SoundFont (lo lee quien llama: zxm_midi_waves_t) o una onda (seno,
 *      sierra, triangular), y el kit de la batería; afinadas, y en ADPCM o
 *      a la mitad si no caben en la memoria de sonido.
 *   7. El pitch bend, fila a fila: en el AY, con el deslizamiento del PT3;
 *      en las muestras, con los efectos de tono.
 *
 * Dice con warn lo que ha perdido o aproximado. Licencia MIT, como el resto
 * del SDK.
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smpsynth.h"
#include "zxm_song.h"

extern const uint16_t pt3_notes[7][96];     /* sdk/music/pt3tab.c: las tablas de notas del PT3 */

#define GM_DRUMS    9           /* el canal 10: la batería en General MIDI */
#define DRUMS       16          /* el grupo de la batería: los canales que la llevan, juntos, en el AY */
#define DRUMS_SMP   17          /* ... y lo que suena con el kit (sus WAV) */
#define GROUPS      18
#define TRACKS      6           /* las del AY */
#define ABS(x)      ((x) < 0 ? -(x) : (x))

/* --- Leer el SMF ------------------------------------------------------------------ */

typedef struct {
    uint32_t on, off;
    uint8_t ch, key, vel;
    int next;                   /* mientras está abierta: la siguiente de la misma tecla */
    int row, end;               /* en filas */
    uint8_t v;                  /* el grupo: el canal, o DRUMS */
    int vol, ins, znote;        /* lo que va en la casilla */
} note_t;

/* Los controles que se siguen; el pitch bend, en dos (sus 7 bits altos y
 * bajos), y su rango en semitonos (el RPN 0). */
enum { K_PROGRAM, K_VOLUME, K_EXPR, K_PEDAL, K_PAN, K_BEND_HI, K_BEND_LO, K_RANGE, K_KINDS };

typedef struct {
    uint32_t tick, seq;
    uint8_t ch, kind, val;
} ctl_t;

typedef struct {
    uint32_t tick, uspq;        /* microsegundos por negra */
} tempo_t;

typedef struct {
    note_t *note;
    int nnote, capnote;
    ctl_t *ctl;
    int nctl, capctl;
    tempo_t *tempo;
    int ntempo, captempo;
    int ppq;
    int ts_num, ts_den, ts_changes;
    int rpn[16][2];             /* el RPN elegido en cada canal (CC101 y CC100) */
    uint32_t end;               /* el último tick */
    char title[33], author[33];
    char chname[16][33];
    int first[16][128], last[16][128];  /* las notas abiertas de cada tecla, en orden */
} smf_t;

typedef struct {
    zxms_warn_fn fn;
    void *ctx;
} warn_t;

static void say(warn_t *w, const char *fmt, ...)
{
    if (!w->fn)
        return;
    char msg[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    w->fn(w->ctx, msg);
}

static int grow(void **p, int *cap, int n, size_t size)
{
    if (n < *cap)
        return 0;
    int c = *cap ? *cap * 2 : 256;
    void *q = realloc(*p, (size_t)c * size);
    if (!q)
        return -1;
    *p = q;
    *cap = c;
    return 0;
}

static int add_ctl(smf_t *f, uint32_t tick, int ch, int kind, int val)
{
    if (grow((void **)&f->ctl, &f->capctl, f->nctl, sizeof *f->ctl))
        return -1;
    f->ctl[f->nctl] = (ctl_t){ tick, (uint32_t)f->nctl, (uint8_t)ch, (uint8_t)kind, (uint8_t)val };
    f->nctl++;
    return 0;
}

static int note_on(smf_t *f, uint32_t tick, int ch, int key, int vel)
{
    if (grow((void **)&f->note, &f->capnote, f->nnote, sizeof *f->note))
        return -1;
    note_t *n = &f->note[f->nnote];
    memset(n, 0, sizeof *n);
    n->on = n->off = tick;
    n->ch = (uint8_t)ch;
    n->key = (uint8_t)key;
    n->vel = (uint8_t)vel;
    n->next = -1;
    n->off = UINT32_MAX;        /* abierta */
    if (f->last[ch][key] >= 0)
        f->note[f->last[ch][key]].next = f->nnote;
    else
        f->first[ch][key] = f->nnote;
    f->last[ch][key] = f->nnote;
    f->nnote++;
    return 0;
}

/* Cierra la nota más vieja de esa tecla. */
static void note_off(smf_t *f, uint32_t tick, int ch, int key)
{
    int i = f->first[ch][key];
    if (i < 0)
        return;
    f->note[i].off = tick;
    f->first[ch][key] = f->note[i].next;
    if (f->first[ch][key] < 0)
        f->last[ch][key] = -1;
}

static void close_all(smf_t *f, uint32_t tick)
{
    for (int ch = 0; ch < 16; ch++)
        for (int k = 0; k < 128; k++)
            while (f->first[ch][k] >= 0)
                note_off(f, tick, ch, k);
}

static uint32_t varlen(const uint8_t *m, size_t n, size_t *a, int *bad)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        if (*a >= n) {
            *bad = 1;
            return 0;
        }
        uint8_t b = m[(*a)++];
        v = v << 7 | (b & 127);
        if (!(b & 128))
            return v;
    }
    *bad = 1;
    return v;
}

static void name(char *d, const uint8_t *s, uint32_t len)
{
    int k = 0;
    for (uint32_t i = 0; i < len && k < 32; i++)
        if (s[i] >= 32 && s[i] < 127)
            d[k++] = (char)s[i];
    while (k && d[k - 1] == ' ')
        k--;
    d[k] = 0;
}

/* Una pista (track) del SMF, de m[a] a m[end]. */
static int read_track(smf_t *f, const uint8_t *m, size_t a, size_t end, int index, warn_t *w)
{
    uint32_t tick = 0;
    int status = 0, bad = 0;
    char track_name[33] = "";
    int chan_seen = -1;
    while (a < end && !bad) {
        tick += varlen(m, end, &a, &bad);
        if (a >= end)
            break;
        int b = m[a];
        if (b & 0x80) {
            a++;
            if (b < 0xF0)
                status = b;
        } else if (!status) {
            bad = 1;
            break;
        } else {
            b = status;         /* el de antes (running status) */
        }
        if (b == 0xFF) {
            if (a >= end) {
                bad = 1;
                break;
            }
            int type = m[a++];
            uint32_t len = varlen(m, end, &a, &bad);
            if (bad || a + len > end) {
                bad = 1;
                break;
            }
            const uint8_t *d = m + a;
            if (type == 0x51 && len == 3) {
                if (grow((void **)&f->tempo, &f->captempo, f->ntempo, sizeof *f->tempo))
                    return -1;
                uint32_t us = (uint32_t)d[0] << 16 | (uint32_t)d[1] << 8 | d[2];
                f->tempo[f->ntempo++] = (tempo_t){ tick, us ? us : 500000 };
            } else if (type == 0x58 && len >= 2) {
                if (!f->ts_num) {
                    f->ts_num = d[0];
                    f->ts_den = 1 << (d[1] & 7);
                } else if (f->ts_num != d[0] || f->ts_den != (1 << (d[1] & 7))) {
                    f->ts_changes = 1;
                }
            } else if (type == 0x03 && !track_name[0]) {
                name(track_name, d, len);
                if (index == 0 && !f->title[0])
                    name(f->title, d, len);
            } else if (type == 0x02 && !f->author[0]) {
                name(f->author, d, len);
            } else if (type == 0x2F) {
                a += len;
                break;
            }
            a += len;
        } else if (b == 0xF0 || b == 0xF7) {
            uint32_t len = varlen(m, end, &a, &bad);
            a += len;
            status = 0;
        } else if (b >= 0xF1) {
            /* Los de tiempo real no van en un fichero: se saltan. */
        } else {
            int ch = b & 15, kind = b >> 4, n1 = kind == 0xC || kind == 0xD ? 1 : 2;
            if (a + (size_t)n1 > end) {
                bad = 1;
                break;
            }
            int d1 = m[a] & 127, d2 = n1 == 2 ? m[a + 1] & 127 : 0;
            a += (size_t)n1;
            chan_seen = chan_seen < 0 ? ch : chan_seen;
            switch (kind) {
            case 0x8:
                note_off(f, tick, ch, d1);
                break;
            case 0x9:
                if (d2) {
                    if (note_on(f, tick, ch, d1, d2))
                        return -1;
                } else {
                    note_off(f, tick, ch, d1);
                }
                break;
            case 0xB:
                if (d1 == 101 || d1 == 100)
                    f->rpn[ch][d1 == 100] = d2;
                if (d1 == 6 && f->rpn[ch][0] == 0 && f->rpn[ch][1] == 0 &&
                    add_ctl(f, tick, ch, K_RANGE, d2 > 24 ? 24 : d2))
                    return -1;
                if ((d1 == 7 && add_ctl(f, tick, ch, K_VOLUME, d2)) || (d1 == 11 && add_ctl(f, tick, ch, K_EXPR, d2)) ||
                    (d1 == 64 && add_ctl(f, tick, ch, K_PEDAL, d2 >= 64)) || (d1 == 10 && add_ctl(f, tick, ch, K_PAN, d2)))
                    return -1;
                break;
            case 0xC:
                if (add_ctl(f, tick, ch, K_PROGRAM, d1))
                    return -1;
                break;
            case 0xE:
                if (add_ctl(f, tick, ch, K_BEND_HI, d2) || add_ctl(f, tick, ch, K_BEND_LO, d1))
                    return -1;
                break;
            }
        }
    }
    if (bad)
        say(w, "la pista %d del MIDI está cortada o dañada: se lee hasta ahí", index + 1);
    if (tick > f->end)
        f->end = tick;
    close_all(f, tick);
    if (chan_seen >= 0 && track_name[0] && !f->chname[chan_seen][0])
        strcpy(f->chname[chan_seen], track_name);
    return 0;
}

static int cmp_ctl(const void *a, const void *b)
{
    const ctl_t *x = a, *y = b;
    if (x->ch != y->ch)
        return x->ch - y->ch;
    if (x->kind != y->kind)
        return x->kind - y->kind;
    if (x->tick != y->tick)
        return x->tick < y->tick ? -1 : 1;
    return x->seq < y->seq ? -1 : x->seq > y->seq;
}

static int cmp_tempo(const void *a, const void *b)
{
    const tempo_t *x = a, *y = b;
    return x->tick < y->tick ? -1 : x->tick > y->tick;
}

static int read_smf(smf_t *f, const uint8_t *m, size_t n, warn_t *w)
{
    if (n < 14 || memcmp(m, "MThd", 4))
        return -1;
    uint32_t hl = (uint32_t)m[4] << 24 | (uint32_t)m[5] << 16 | (uint32_t)m[6] << 8 | m[7];
    int format = m[8] << 8 | m[9], ntrk = m[10] << 8 | m[11], div = m[12] << 8 | m[13];
    if (format == 2) {
        say(w, "un MIDI de tipo 2 (canciones sueltas en cada pista): no se convierte");
        return -1;
    }
    if (format > 2 || hl < 6) {
        say(w, "no es un MIDI que se pueda leer");
        return -1;
    }
    if (div & 0x8000) {
        /* SMPTE: tantos ticks por segundo; como una negra de medio segundo. */
        int fps = 256 - (div >> 8), tpf = div & 255;
        f->ppq = fps * tpf / 2;
    } else {
        f->ppq = div;
    }
    if (f->ppq <= 0) {
        say(w, "el MIDI no dice cuántos ticks tiene una negra");
        return -1;
    }
    for (int ch = 0; ch < 16; ch++) {
        for (int k = 0; k < 128; k++)
            f->first[ch][k] = f->last[ch][k] = -1;
        f->rpn[ch][0] = f->rpn[ch][1] = 127;
    }
    size_t a = 8 + hl;
    for (int t = 0; t < ntrk && a + 8 <= n; t++) {
        uint32_t len = (uint32_t)m[a + 4] << 24 | (uint32_t)m[a + 5] << 16 | (uint32_t)m[a + 6] << 8 | m[a + 7];
        size_t start = a + 8, end = start + len;
        if (end > n) {
            say(w, "el MIDI está cortado: se lee hasta ahí");
            end = n;
        }
        if (!memcmp(m + a, "MTrk", 4)) {
            if (read_track(f, m, start, end, t, w))
                return -1;
        } else {
            t--;                /* un trozo que no es una pista: se salta */
        }
        a = end;
    }
    if (!f->nnote) {
        say(w, "el MIDI no tiene notas");
        return -1;
    }
    qsort(f->ctl, (size_t)f->nctl, sizeof *f->ctl, cmp_ctl);
    qsort(f->tempo, (size_t)f->ntempo, sizeof *f->tempo, cmp_tempo);
    return 0;
}

/* El valor de un control en un canal en tick (el último hasta ahí, o def). */
static int ctl_at(const smf_t *f, int ch, int kind, uint32_t tick, int def)
{
    int lo = 0, hi = f->nctl, v = def;
    /* El primero de (ch, kind)... */
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        const ctl_t *c = &f->ctl[mid];
        if (c->ch < ch || (c->ch == ch && c->kind < kind))
            lo = mid + 1;
        else
            hi = mid;
    }
    /* ... y hasta tick. */
    for (int i = lo; i < f->nctl && f->ctl[i].ch == ch && f->ctl[i].kind == kind && f->ctl[i].tick <= tick; i++)
        v = f->ctl[i].val;
    return v;
}

/* El pitch bend de un canal en tick, en semitonos (con su rango). */
static double bend_at(const smf_t *f, int ch, uint32_t tick)
{
    int v = ctl_at(f, ch, K_BEND_HI, tick, 64) << 7 | ctl_at(f, ch, K_BEND_LO, tick, 0);
    return (v - 8192) / 8192.0 * ctl_at(f, ch, K_RANGE, tick, 2);
}

/* Si un canal dobla alguna nota. */
static int has_bend(const smf_t *f, int ch)
{
    for (int i = 0; i < f->nctl; i++)
        if (f->ctl[i].ch == ch && f->ctl[i].kind == K_BEND_HI && f->ctl[i].val != 64)
            return 1;
    return 0;
}

/* El pedal: una nota que se suelta con él pisado suena hasta que se levanta. */
static void pedal(smf_t *f)
{
    for (int i = 0; i < f->nnote; i++) {
        note_t *n = &f->note[i];
        if (!ctl_at(f, n->ch, K_PEDAL, n->off, 0))
            continue;
        uint32_t up = f->end;
        for (int k = 0; k < f->nctl; k++) {
            const ctl_t *c = &f->ctl[k];
            if (c->ch == n->ch && c->kind == K_PEDAL && c->tick > n->off && !c->val) {
                up = c->tick;
                break;
            }
        }
        if (up > n->off)
            n->off = up;
    }
}

/* --- Los instrumentos del AY (las plantillas de zxv-tracker, ayresult.cpp) ----- */

enum { I_FLAT = 1, I_FADE, I_PLUCK, I_KICK, I_SNARE, I_HAT, I_VIBRATO, I_CYMBAL, I_COUNT };

typedef struct {
    uint8_t b0, b1;
    int16_t tone;
} line_t;

static line_t mkline(int tone, int noise, int vol, int shift, int acc)
{
    line_t l = { 0x01, 0x90, (int16_t)shift };  /* sin envolvente, sin ruido, sin tono */
    if (tone)
        l.b1 &= (uint8_t)~0x10;
    if (noise)
        l.b1 &= (uint8_t)~0x80;
    l.b1 = (uint8_t)((l.b1 & 0xF0) | (vol & 15));
    if (acc)
        l.b1 |= 0x40;
    return l;
}

static zxms_blob_t mkins(const line_t *l, int n, int loop)
{
    zxms_blob_t b = { malloc((size_t)(2 + 4 * n)), 2 + 4 * n };
    if (b.data) {
        b.data[0] = (uint8_t)loop;
        b.data[1] = (uint8_t)n;
        for (int i = 0; i < n; i++) {
            b.data[2 + 4 * i] = l[i].b0;
            b.data[3 + 4 * i] = l[i].b1;
            b.data[4 + 4 * i] = (uint8_t)l[i].tone;
            b.data[5 + 4 * i] = (uint8_t)((uint16_t)l[i].tone >> 8);
        }
    }
    return b;
}

static int instruments(zxms_t *s)
{
    line_t l[32];
    int n;
    s->ayins[0] = mkins((line_t[]){ mkline(1, 0, 15, 0, 0) }, 1, 0);
    s->ayins[I_FLAT] = mkins((line_t[]){ mkline(1, 0, 15, 0, 0) }, 1, 0);
    n = 0;
    for (int v = 15; v >= 8; v -= v > 11 ? 2 : 1)
        l[n++] = mkline(1, 0, v, 0, 0);
    s->ayins[I_FADE] = mkins(l, n, n - 1);
    n = 0;
    for (int v = 15; v >= 0; v--)
        l[n++] = mkline(1, 0, v, 0, 0);
    s->ayins[I_PLUCK] = mkins(l, n, n - 1);
    n = 0;
    for (int i = 0; i < 8; i++)
        l[n++] = mkline(1, 0, (int[]){ 15, 14, 12, 10, 8, 6, 3, 0 }[i], 0x20, 1);  /* el periodo sube: el tono baja */
    s->ayins[I_KICK] = mkins(l, n, n - 1);
    n = 0;
    l[n++] = mkline(1, 1, 15, 0, 0);
    l[n++] = mkline(1, 1, 13, 0, 0);
    for (int v = 12; v >= 0; v -= 2)
        l[n++] = mkline(0, 1, v, 0, 0);
    s->ayins[I_SNARE] = mkins(l, n, n - 1);
    n = 0;
    for (int v = 12; v >= 0; v -= 4)
        l[n++] = mkline(0, 1, v, 0, 0);
    s->ayins[I_HAT] = mkins(l, n, n - 1);
    n = 0;
    for (int i = 0; i < 8; i++)
        l[n++] = mkline(1, 0, 15, (int[]){ 1, 1, -1, -1, -1, -1, 1, 1 }[i], 1);
    s->ayins[I_VIBRATO] = mkins(l, n, 0);
    n = 0;
    for (int v = 14; v >= 0; v--) {       /* los platos y el charles abierto: el ruido, más largo */
        l[n++] = mkline(0, 1, v, 0, 0);
        l[n++] = mkline(0, 1, v, 0, 0);
    }
    s->ayins[I_CYMBAL] = mkins(l, n, n - 1);
    s->n_ayins = I_COUNT;
    s->orns[0] = (zxms_blob_t){ malloc(3), 3 };
    if (s->orns[0].data)
        memcpy(s->orns[0].data, (uint8_t[]){ 0, 1, 0 }, 3);
    s->n_orns = 1;
    for (int i = 0; i < I_COUNT; i++)
        if (!s->ayins[i].data)
            return -1;
    return s->orns[0].data ? 0 : -1;
}

/* El instrumento de un programa de General MIDI. */
static int program_ins(int p)
{
    if (p < 8 || (p >= 8 && p < 16) || (p >= 24 && p < 32) || p == 45 || p == 46 || p >= 104)
        return I_PLUCK;         /* pianos, percusión afinada, guitarras, pizzicato, arpa, étnicos... */
    if (p >= 16 && p < 24)
        return I_FLAT;          /* órganos */
    if (p >= 72 && p < 80)
        return I_VIBRATO;       /* flautas */
    if (p >= 80 && p < 88)
        return I_FLAT;          /* solistas de sintetizador */
    return I_FADE;              /* bajos, cuerdas, metales, cañas, fondos */
}

/* La batería: el instrumento, la nota (del .zxm) y el ruido; o 0 si va en la
 * pista del tono (bombo y toms) y 1 si en la del ruido. */
static int drum(int key, int *ins, int *note, int *noise)
{
    static const uint8_t tom[] = { 41, 43, 45, 47, 48, 50 };
    *noise = 0;
    if (key == 35 || key == 36) {
        *ins = I_KICK;
        *note = 25;             /* C-3, y baja */
        return 0;
    }
    for (int i = 0; i < 6; i++)
        if (key == tom[i]) {
            *ins = I_KICK;
            *note = 29 + i * 2;
            return 0;
        }
    if (key >= 60 && key <= 68) {   /* bongos, congas, timbales: toms agudos */
        *ins = I_KICK;
        *note = 41 + (key - 60);
        return 0;
    }
    if (key >= 37 && key <= 40) {   /* caja, palmas, aro */
        *ins = I_SNARE;
        *note = 39;
        *noise = 8;
        return 1;
    }
    if (key == 46 || key == 49 || key == 51 || key == 52 || key == 53 || key == 55 || key == 57 || key == 59) {
        *ins = I_CYMBAL;        /* charles abierto y platos */
        *note = 37;
        *noise = 2;
        return 1;
    }
    *ins = I_HAT;               /* charles cerrado y lo demás, corto */
    *note = 37;
    *noise = 1;
    return 1;
}

/* --- La conversión ------------------------------------------------------------- */

typedef struct {
    int notes, poly, keysum;
    int tracks, first;          /* las pistas que le tocan y la primera */
    int prio;
} chan_t;

static int cmp_note(const void *a, const void *b)
{
    const note_t *x = a, *y = b;
    if (x->v != y->v)
        return x->v - y->v;
    if (x->row != y->row)
        return x->row - y->row;
    /* En un acorde, de la más aguda a la más grave; en la batería, al revés
     * (en la misma fila mandan el bombo, luego la caja, luego lo demás). */
    return x->v >= DRUMS ? x->key - y->key : y->key - x->key;
}

/* La fila de un tick con R filas por negra. */
static int row_of(uint32_t tick, int ppq, int r)
{
    return (int)(((uint64_t)tick * (uint64_t)r + (uint64_t)ppq / 2) / (uint64_t)ppq);
}

static int choose_grid(const smf_t *f, int *off)
{
    static const int cand[] = { 2, 3, 4, 6, 8, 12, 16 };
    uint32_t tol = (uint32_t)(f->ppq / 48 > 1 ? f->ppq / 48 : 1);
    for (int c = 0; c < 7; c++) {
        int r = cand[c], miss = 0;
        for (int i = 0; i < f->nnote; i++) {
            uint64_t row = (uint64_t)row_of(f->note[i].on, f->ppq, r);
            uint64_t at = (row * (uint64_t)f->ppq + (uint64_t)r / 2) / (uint64_t)r;
            uint64_t d = at > f->note[i].on ? at - f->note[i].on : f->note[i].on - at;
            if (d > tol)
                miss++;
        }
        if (miss * 20 <= f->nnote) {    /* el 95 % o más */
            *off = miss;
            return r;
        }
    }
    *off = -1;
    return 4;
}

/* La velocidad para una negra de uspq microsegundos con el tempo t. */
static int speed_for(uint32_t uspq, int r, int t)
{
    double s = t * (double)uspq / (2.5e6 * r);
    int v = (int)(s + 0.5);
    return v < 1 ? 1 : v > 255 ? 255 : v;
}

/* --- Las muestras (fase 3): los WAV, las ondas y la memoria de sonido ------------- */

#define SOUND_MEM   0x18000u    /* la memoria de sonido: 96 KB */
#define ADPCM_MAX   96000.0     /* lo más alto a lo que suena una muestra en ADPCM */
#define LINEAR_BASE 8363.0      /* con ZXM_F_LINEAR, el C-4 de una muestra con nota relativa 0 */

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int zxm_wav_read(const uint8_t *d, size_t n, zxm_wave_t *w, const char **why)
{
    const char *dummy;
    if (!why)
        why = &dummy;
    memset(w, 0, sizeof *w);
    if (n < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) {
        *why = "no es un WAV";
        return -1;
    }
    int fmt = 0, chans = 0, bits = 0, root = 0, loop = 0;
    uint32_t rate = 0, data = 0, data_len = 0, ls = 0, le = 0;
    for (size_t pos = 12; pos + 8 <= n;) {
        uint32_t len = le32(d + pos + 4);
        const uint8_t *c = d + pos + 8;
        size_t avail = n - pos - 8;
        if (!memcmp(d + pos, "fmt ", 4) && len >= 16 && avail >= 16) {
            fmt = c[0] | c[1] << 8;
            if (fmt == 0xFFFE && len >= 26 && avail >= 26)    /* WAVE_FORMAT_EXTENSIBLE: su subformato */
                fmt = c[24] | c[25] << 8;
            chans = c[2] | c[3] << 8;
            rate = le32(c + 4);
            bits = c[14] | c[15] << 8;
        } else if (!memcmp(d + pos, "data", 4)) {
            data = (uint32_t)(pos + 8);
            data_len = (uint32_t)(len < avail ? len : avail);
        } else if (!memcmp(d + pos, "smpl", 4) && len >= 36 && avail >= 36) {
            root = (int)le32(c + 12);           /* MIDIUnityNote */
            if (le32(c + 28) && len >= 60 && avail >= 60) {
                ls = le32(c + 36 + 8);          /* el primer bucle: desde y hasta (incluida) */
                le = le32(c + 36 + 12);
                loop = 1;
            }
        }
        if (len > n)
            break;
        pos += 8 + len + (len & 1);
    }
    if (fmt != 1 || chans < 1 || chans > 2 || (bits != 8 && bits != 16) || !rate || !data) {
        *why = "solo WAV sin comprimir, de 8 o 16 bits, mono o estéreo";
        return -1;
    }
    uint32_t fsz = (uint32_t)(chans * bits / 8), frames = data_len / fsz;
    if (!frames) {
        *why = "el WAV no tiene sonido";
        return -1;
    }
    if (frames > SOUND_MEM * 2)
        frames = SOUND_MEM * 2;         /* ni a la mitad cabría más */
    if (loop && ls < frames && le >= ls && le + 1 < frames)
        frames = le + 1;
    w->pcm = malloc(sizeof(int16_t) * frames);
    if (!w->pcm) {
        *why = "sin memoria";
        return -1;
    }
    for (uint32_t i = 0; i < frames; i++) {
        const uint8_t *q = d + data + (size_t)i * fsz;
        int v = bits == 8 ? (chans == 2 ? ((q[0] + q[1]) - 256) * 128 : (q[0] - 128) * 256)
                          : (chans == 2 ? ((int16_t)(q[0] | q[1] << 8) + (int16_t)(q[2] | q[3] << 8)) / 2
                                        : (int16_t)(q[0] | q[1] << 8));
        w->pcm[i] = (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
    }
    w->len = frames;
    w->loop = loop && ls < frames ? ls : frames;
    w->rate = rate;
    w->root = root > 0 && root < 128 ? root : 0;
    return 0;
}

void zxm_wave_free(zxm_wave_t *w)
{
    free(w->pcm);
    memset(w, 0, sizeof *w);
}

void zxm_midi_waves_free(zxm_midi_waves_t *ws)
{
    for (int c = 0; c < 16; c++)
        zxm_wave_free(&ws->ch[c]);
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        zxm_wave_free(&ws->kit[k]);
}

/* Una onda de un ciclo (64 muestras) que da un C-4 (la tecla 60) a su ritmo. */
static int make_wave(int kind, zxm_wave_t *w)
{
    memset(w, 0, sizeof *w);
    w->pcm = malloc(sizeof(int16_t) * 64);
    if (!w->pcm)
        return -1;
    for (int i = 0; i < 64; i++) {
        double v;
        if (kind == ZXM_MIDI_SINE)
            v = sin(i * 6.283185307179586 / 64);
        else if (kind == ZXM_MIDI_SAW)
            v = (i - 32) / 32.0;
        else
            v = i < 32 ? (i - 16) / 16.0 : (48 - i) / 16.0;
        w->pcm[i] = (int16_t)(v * 30000);
    }
    w->len = 64;
    w->loop = 0;
    w->rate = 16744;            /* 64 × 261,63 Hz */
    w->root = 60;
    return 0;
}

/* Una muestra de la canción, mientras se decide cómo va. */
typedef struct {
    int16_t *pcm;               /* propia */
    uint32_t len, loop;
    double rate;
    int root;
    int top;                    /* la tecla más alta que toca */
    int adpcm, halved;
    int ins;                    /* su instrumento en la canción */
} smp_plan_t;

static uint32_t plan_bytes(const smp_plan_t *p)
{
    return p->adpcm ? (p->len + 63) / 64 * 36 : (p->len + 3) & ~3u;
}

/* A la mitad: la media de cada dos (con menos agudos). */
static void halve(smp_plan_t *p)
{
    uint32_t n = p->len / 2;
    for (uint32_t i = 0; i < n; i++)
        p->pcm[i] = (int16_t)((p->pcm[2 * i] + p->pcm[2 * i + 1]) / 2);
    p->len = n;
    p->loop = p->loop >= p->len * 2 ? n : p->loop / 2;
    p->rate /= 2;
    p->halved++;
}

/* Que quepan en budget bytes: las más grandes a ADPCM (si no suenan por
 * encima de lo que da), luego a la mitad; si ni así, fuera (len 0). */
static void fit(smp_plan_t *p, int n, uint32_t budget, warn_t *w)
{
    int adpcm = 0, halved = 0, dropped = 0;
    for (;;) {
        uint32_t total = 0;
        for (int i = 0; i < n; i++)
            total += p[i].len ? plan_bytes(&p[i]) : 0;
        if (total <= budget)
            break;
        int best = -1;
        for (int i = 0; i < n; i++) {
            double fastest = p[i].rate * pow(2.0, (p[i].top - p[i].root) / 12.0);
            if (p[i].len && !p[i].adpcm && fastest <= ADPCM_MAX && (best < 0 || p[i].len > p[best].len))
                best = i;
        }
        if (best >= 0) {
            p[best].adpcm = 1;
            adpcm++;
            continue;
        }
        for (int i = 0; i < n; i++)
            if (p[i].len && (best < 0 || plan_bytes(&p[i]) > plan_bytes(&p[best])))
                best = i;
        if (best < 0)
            break;
        if (p[best].len >= 256) {
            halve(&p[best]);
            halved++;
        } else {
            p[best].len = 0;
            dropped++;
        }
    }
    if (adpcm || halved)
        say(w, "las muestras no caben en %u KB: %d van en ADPCM y %d a la mitad (con menos agudos)", budget / 1024,
            adpcm, halved);
    if (dropped)
        say(w, "%d muestras no caben ni así: no suenan", dropped);
}

/* La muestra de la canción: la tecla root suena a rate (ZXM_F_LINEAR). */
static int add_plan(zxms_t *s, const smp_plan_t *p)
{
    zxms_sample_t z;
    memset(&z, 0, sizeof z);
    z.len = p->len;
    z.loop = p->loop < p->len ? p->loop : p->len;
    z.format = (uint8_t)p->adpcm;
    double t = 12.0 * log2(p->rate / LINEAR_BASE) - (p->root - 60);
    int rel = (int)lround(t), fine = (int)lround((t - rel) * 128.0);
    z.relnote = (int8_t)(rel < -96 ? -96 : rel > 95 ? 95 : rel);
    z.fine = (int8_t)(fine < -128 ? -128 : fine > 127 ? 127 : fine);
    z.vol = 64;
    z.pan = 128;
    uint32_t bytes = plan_bytes(p);
    z.data = calloc(1, bytes ? bytes : 4);
    if (!z.data)
        return -1;
    z.size = bytes;
    if (p->adpcm)
        smp_adpcm_encode(p->pcm, p->len, z.data);
    else
        for (uint32_t i = 0; i < p->len; i++)
            z.data[i] = (uint8_t)(int8_t)((p->pcm[i] + 128) >> 8 < -128 ? -128 : (p->pcm[i] + 128) >> 8 > 127 ? 127 : (p->pcm[i] + 128) >> 8);
    int smp = zxms_add_sample(s, &z);
    free(z.data);
    return smp < 0 ? -1 : zxms_add_smp_instrument(s, smp);
}

int zxm_midi_kit_key(int piece)
{
    static const uint8_t key[ZXM_KIT_COUNT] = { 36, 45, 38, 42, 49 };
    return piece >= 0 && piece < ZXM_KIT_COUNT ? key[piece] : 36;
}

/* La categoría del kit de una tecla de la batería (como drum()). */
static int drum_cat(int key, int *offset)
{
    static const uint8_t tom[] = { 41, 43, 45, 47, 48, 50 };
    *offset = 0;
    if (key == 35 || key == 36)
        return ZXM_KIT_KICK;
    for (int i = 0; i < 6; i++)
        if (key == tom[i]) {
            *offset = key - 45;
            return ZXM_KIT_TOMS;
        }
    if (key >= 60 && key <= 68) {
        *offset = key - 60 + 7;
        return ZXM_KIT_TOMS;
    }
    if (key >= 37 && key <= 40)
        return ZXM_KIT_SNARE;
    if (key == 49 || key == 51 || key == 52 || key == 53 || key == 55 || key == 57 || key == 59)
        return ZXM_KIT_CYMBALS;
    return ZXM_KIT_HIHAT;
}

/* Una casilla de las pistas (rows filas por pista; las 6 del AY y luego
 * las 12 de muestras). */
#define ALL         18
#define CELL(t, r)  (cells[(size_t)(t) * (size_t)rows + (size_t)(r)])

/* Cuántas notas suenan a la vez como mucho entre las de f con ese canal (o,
 * con byv, ese grupo): las notas van ordenadas por grupo y fila. */
static int polyphony(const smf_t *f, int which, int byv)
{
    int *ends = malloc(sizeof(int) * (size_t)f->nnote), ne = 0, poly = 0;
    if (!ends)
        return 1;
    for (int i = 0; i < f->nnote; i++) {
        const note_t *x = &f->note[i];
        if ((byv ? x->v : x->ch) != which)
            continue;
        int k = 0;
        for (int j = 0; j < ne; j++)
            if (ends[j] > x->row)
                ends[k++] = ends[j];
        ne = k;
        ends[ne++] = x->end;
        if (ne > poly)
            poly = ne;
    }
    free(ends);
    return poly;
}

/* El instrumento de una plantilla de zxm_midi_opts_t (ZXM_MIDI_*). */
static int template_ins(int t)
{
    switch (t) {
    case ZXM_MIDI_FLAT: return I_FLAT;
    case ZXM_MIDI_FADE: return I_FADE;
    case ZXM_MIDI_PLUCK: return I_PLUCK;
    case ZXM_MIDI_VIBRATO: return I_VIBRATO;
    }
    return 0;
}

/* Y al revés, para decir cuál toca. */
static int ins_template(int i)
{
    switch (i) {
    case I_FLAT: return ZXM_MIDI_FLAT;
    case I_FADE: return ZXM_MIDI_FADE;
    case I_PLUCK: return ZXM_MIDI_PLUCK;
    case I_VIBRATO: return ZXM_MIDI_VIBRATO;
    }
    return 0;
}

/* Reparte left pistas entre los grupos de order (no): primero los que dicen
 * cuántas (want > 0), luego una a cada uno de los automáticos (want 0) y
 * las que sobran a los de acordes. Da las que quedan. */
static int share_tracks(chan_t *ch, const int *order, int no, const int *want, int left, int *short_fixed)
{
    for (int i = 0; i < no; i++) {
        int g = order[i], v = want[i];
        if (v <= 0)
            continue;
        if (v > ch[g].poly)
            v = ch[g].poly;
        if (v > left) {
            v = left;
            *short_fixed = 1;
        }
        ch[g].tracks = v;
        left -= v;
    }
    for (int i = 0; i < no && left > 0; i++)
        if (want[i] == 0) {
            ch[order[i]].tracks = 1;
            left--;
        }
    while (left > 0) {
        int best = -1;
        for (int i = 0; i < no; i++) {
            chan_t *c = &ch[order[i]];
            if (want[i] == 0 && c->tracks && c->poly > c->tracks && (best < 0 || c->notes > ch[best].notes))
                best = order[i];
        }
        if (best < 0)
            break;
        ch[best].tracks++;
        left--;
    }
    return left;
}

static int midi_convert(zxms_t *s, const uint8_t *m, size_t n, const zxm_midi_opts_t *opts,
                        const zxm_midi_waves_t *waves, zxm_midi_info_t *info, zxms_warn_fn fn, void *ctx)
{
    static const zxm_midi_opts_t automatic;
    const zxm_midi_opts_t *o = opts ? opts : &automatic;
    warn_t w = { fn, ctx };
    zxms_init(s);
    if (info)
        memset(info, 0, sizeof *info);
    smf_t *f = calloc(1, sizeof *f);
    zxms_cell_t *cells = NULL;
    smp_plan_t plan[16 + ZXM_KIT_COUNT];
    int nplan = 0;
    void *placed_mem = NULL;
    memset(plan, 0, sizeof plan);
    int ret = -1;
    if (!f || read_smf(f, m, n, &w))
        goto out;
    pedal(f);

    /* Con qué suena cada canal: el AY, o una muestra (su WAV, si lo hay, o
     * una onda); y la batería: el kit, lo que tenga WAV, y el AY lo demás. */
    int is_drum[16], sound[16], kit_ok[ZXM_KIT_COUNT];
    for (int c = 0; c < 16; c++) {
        is_drum[c] = o->ch[c].drums > 0 || (o->ch[c].drums == 0 && c == GM_DRUMS);
        sound[c] = is_drum[c] ? ZXM_MIDI_AY : o->ch[c].sound;
        if (sound[c] < ZXM_MIDI_AY || sound[c] > ZXM_MIDI_SF2)
            sound[c] = ZXM_MIDI_AY;
    }
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        kit_ok[k] = waves && waves->kit[k].pcm && waves->kit[k].len;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        int off;
        x->v = (uint8_t)(is_drum[x->ch] ? (kit_ok[drum_cat(x->key, &off)] ? DRUMS_SMP : DRUMS) : x->ch);
    }
    int missing_wav[16] = { 0 };
    for (int c = 0; c < 16; c++)
        if ((sound[c] == ZXM_MIDI_WAV || sound[c] == ZXM_MIDI_SF2) &&
            !(waves && waves->ch[c].pcm && waves->ch[c].len)) {
            missing_wav[c] = sound[c];  /* sin su sonido: en el AY */
            sound[c] = ZXM_MIDI_AY;
        }

    /* La rejilla. */
    int R = o->grid > 0 ? o->grid : 0, missed = 0;
    if (!R) {
        R = choose_grid(f, &missed);
        if (info)
            info->auto_grid = R;
    }
    uint32_t tol = (uint32_t)(f->ppq / 48 > 1 ? f->ppq / 48 : 1);
    missed = 0;
    for (int i = 0; i < f->nnote; i++) {
        uint64_t row = (uint64_t)row_of(f->note[i].on, f->ppq, R);
        uint64_t at = (row * (uint64_t)f->ppq + (uint64_t)R / 2) / (uint64_t)R;
        if ((at > f->note[i].on ? at - f->note[i].on : f->note[i].on - at) > tol)
            missed++;
    }
    if (info && !info->auto_grid)
        info->auto_grid = choose_grid(f, &(int){ 0 });
    if (missed)
        say(&w, "%d de %d notas fuera de la rejilla de %d filas por negra: van a la fila más cercana", missed,
            f->nnote, R);
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        x->row = row_of(x->on, f->ppq, R);
        x->end = row_of(x->off, f->ppq, R);
        if (x->end <= x->row)
            x->end = x->row + 1;
    }
    for (int c = 0; c < 16; c++)
        if (missing_wav[c])
            for (int i = 0; i < f->nnote; i++)
                if (f->note[i].ch == c) {
                    say(&w, missing_wav[c] == ZXM_MIDI_SF2 ? "el canal %d no tiene su sonido de la SoundFont: va en el AY"
                                                           : "el canal %d no tiene su WAV: va en el AY",
                        c + 1);
                    break;
                }

    /* El tempo y la velocidad. */
    uint32_t uspq0 = f->ntempo && f->tempo[0].tick == 0 ? f->tempo[0].uspq : 500000;
    int T = 125, S = speed_for(uspq0, R, T);
    if (!o->pt3) {
        double t = 2.5e6 * S * R / uspq0;
        T = t < 32 ? 32 : t > 255 ? 255 : (int)(t + 0.5);
        if (t < 31.5 || t > 255.5)
            say(&w, "el tempo del MIDI no cabe en el de ZX-V (32-255): va aproximado");
    } else {
        double real = S * 2.5e6 * R / (125.0 * uspq0);  /* lo que dura la fila, frente a lo que debería */
        if (real < 0.98 || real > 1.02)
            say(&w, "en un PT3 el tick dura 1/50 s: el tempo va un %d %% %s", (int)(ABS(real - 1) * 100 + 0.5),
                real < 1 ? "más rápido" : "más lento");
    }
    s->speed = S;
    s->tempo = T;

    /* Las notas, por grupo y fila. */
    qsort(f->note, (size_t)f->nnote, sizeof *f->note, cmp_note);
    /* La misma tecla en la misma fila del mismo grupo: una, la más larga. */
    int kept = 0;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i], *p = kept ? &f->note[kept - 1] : NULL;
        if (p && p->v == x->v && p->row == x->row && p->key == x->key) {
            if (x->end > p->end)
                p->end = x->end;
        } else {
            f->note[kept++] = *x;
        }
    }
    f->nnote = kept;
    /* En un acorde, la más aguda y la más grave primero: si no caben todas,
     * se pierden las de en medio. */
    for (int i = 0; i < f->nnote;) {
        int j = i + 1;
        while (j < f->nnote && f->note[j].v == f->note[i].v && f->note[j].row == f->note[i].row)
            j++;
        if (j - i >= 3 && f->note[i].v < 16) {
            note_t low = f->note[j - 1];
            memmove(&f->note[i + 2], &f->note[i + 1], sizeof(note_t) * (size_t)(j - i - 2));
            f->note[i + 1] = low;
        }
        i = j;
    }
    chan_t ch[GROUPS];
    memset(ch, 0, sizeof ch);
    int rows_total = 0;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        ch[x->v].notes++;
        ch[x->v].keysum += x->key;
        if (x->end > rows_total)
            rows_total = x->end;
    }
    for (int g = 0; g < GROUPS; g++)
        if (ch[g].notes)
            ch[g].poly = polyphony(f, g, 1);

    /* Las pistas del AY. La batería: dos (el tono y el ruido) si tiene de
     * los dos, o las que digan sus canales (1 o 2; ninguna si todos dicen
     * ninguna). */
    int left = TRACKS, drum_tone = -1, drum_noise = -1, has_kind[2] = { 0, 0 }, short_fixed = 0;
    if (ch[DRUMS].notes) {
        for (int i = 0; i < f->nnote; i++)
            if (f->note[i].v == DRUMS) {
                int ins, note, noise;
                has_kind[drum(f->note[i].key, &ins, &note, &noise)] = 1;
            }
        int want = 0, off = 1;
        for (int c = 0; c < 16; c++)
            if (is_drum[c]) {
                if (o->ch[c].voices > want)
                    want = o->ch[c].voices;
                if (o->ch[c].voices >= 0)
                    off = 0;
            }
        int kinds = has_kind[0] + has_kind[1];
        ch[DRUMS].tracks = off ? 0 : want ? (want < kinds ? want : kinds) : kinds;
        left -= ch[DRUMS].tracks;
    }
    /* Los demás, por orden: primero el bajo y la melodía, luego por notas. */
    int order[16], want[16], no = 0, bass = -1, lead = -1;
    for (int c = 0; c < 16; c++)
        if (ch[c].notes && sound[c] == ZXM_MIDI_AY) {
            double avg = (double)ch[c].keysum / ch[c].notes;
            if (bass < 0 || avg < (double)ch[bass].keysum / ch[bass].notes)
                bass = c;
            if (lead < 0 || avg > (double)ch[lead].keysum / ch[lead].notes)
                lead = c;
            order[no++] = c;
        }
    for (int i = 0; i < no; i++)
        ch[order[i]].prio = order[i] == bass ? 2000000 : order[i] == lead ? 1000000 : ch[order[i]].notes;
    for (int i = 1; i < no; i++)
        for (int j = i; j > 0 && ch[order[j]].prio > ch[order[j - 1]].prio; j--) {
            int t = order[j];
            order[j] = order[j - 1];
            order[j - 1] = t;
        }
    for (int i = 0; i < no; i++)
        want[i] = o->ch[order[i]].voices > 6 ? 6 : o->ch[order[i]].voices;
    share_tracks(ch, order, no, want, left, &short_fixed);
    for (int i = 0; i < no; i++)
        if (!ch[order[i]].tracks && want[i] == 0) {
            if (f->chname[order[i]][0])
                say(&w, "el canal %d (%s) no cabe en las 6 voces de los AY: no suena", order[i] + 1,
                    f->chname[order[i]]);
            else
                say(&w, "el canal %d no cabe en las 6 voces de los AY: no suena", order[i] + 1);
        }
    /* Los números de pista: los de los canales en orden y la batería al
     * final (su ruido, el del segundo AY si hay dos). */
    int used = 0;
    for (int i = 0; i < no; i++) {
        ch[order[i]].first = used;
        used += ch[order[i]].tracks;
    }
    if (ch[DRUMS].tracks) {
        ch[DRUMS].first = used;
        used += ch[DRUMS].tracks;
        drum_tone = has_kind[0] ? ch[DRUMS].first : -1;
        drum_noise = ch[DRUMS].tracks == 2 || !has_kind[0] ? used - 1 : -1;
    }
    s->ay_tracks = used == 0 ? 0 : used <= 3 ? 3 : 6;

    /* Las pistas de muestras: la batería del kit, las que toquen a la vez
     * (hasta 3); los canales, como en el AY. */
    int sorder[16], swant[16], sno = 0, sleft = 12;
    if (ch[DRUMS_SMP].notes) {
        ch[DRUMS_SMP].tracks = ch[DRUMS_SMP].poly < 3 ? ch[DRUMS_SMP].poly : 3;
        sleft -= ch[DRUMS_SMP].tracks;
    }
    for (int c = 0; c < 16; c++)
        if (ch[c].notes && sound[c] != ZXM_MIDI_AY) {
            sorder[sno] = c;
            swant[sno++] = o->ch[c].voices > 12 ? 12 : o->ch[c].voices;
        }
    for (int i = 1; i < sno; i++)
        for (int j = i; j > 0 && ch[sorder[j]].notes > ch[sorder[j - 1]].notes; j--) {
            int t = sorder[j];
            sorder[j] = sorder[j - 1];
            sorder[j - 1] = t;
            t = swant[j];
            swant[j] = swant[j - 1];
            swant[j - 1] = t;
        }
    share_tracks(ch, sorder, sno, swant, sleft, &short_fixed);
    for (int i = 0; i < sno; i++)
        if (!ch[sorder[i]].tracks && swant[i] == 0)
            say(&w, "el canal %d no cabe en las 12 pistas de muestras: no suena", sorder[i] + 1);
    if (short_fixed)
        say(&w, "los canales piden más voces de las que hay: los últimos tienen menos");
    int sused = 0;
    for (int i = 0; i < sno; i++) {
        ch[sorder[i]].first = TRACKS + sused;
        sused += ch[sorder[i]].tracks;
    }
    if (ch[DRUMS_SMP].tracks) {
        ch[DRUMS_SMP].first = TRACKS + sused;
        sused += ch[DRUMS_SMP].tracks;
    }
    s->smp_tracks = sused;

    /* Las muestras: la de cada canal que suena con una y la de cada pieza
     * del kit que suena; la tecla más alta que tocan, para el ADPCM. */
    int ch_plan[16], kit_plan[ZXM_KIT_COUNT];
    for (int c = 0; c < 16; c++)
        ch_plan[c] = -1;
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        kit_plan[k] = -1;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        int off = 0, *slot = NULL;
        const zxm_wave_t *src = NULL;
        zxm_wave_t made;
        int key = x->key;
        if (x->v == DRUMS_SMP) {
            int k = drum_cat(x->key, &off);
            slot = &kit_plan[k];
            src = &waves->kit[k];
        } else if (x->v < 16 && sound[x->v] != ZXM_MIDI_AY && ch[x->v].tracks) {
            slot = &ch_plan[x->v];
            if (sound[x->v] == ZXM_MIDI_WAV || sound[x->v] == ZXM_MIDI_SF2)
                src = &waves->ch[x->v];
            int oct = o->ch[x->v].octave;
            key += 12 * (oct < -8 ? -8 : oct > 8 ? 8 : oct);
        }
        if (!slot || (x->v == DRUMS_SMP && !ch[DRUMS_SMP].tracks))
            continue;
        if (*slot < 0) {
            smp_plan_t *p = &plan[nplan];
            if (!src) {
                if (make_wave(sound[x->v], &made))
                    goto out;
                src = &made;
            }
            p->pcm = malloc(sizeof(int16_t) * (src->len ? src->len : 1));
            if (!p->pcm) {
                if (src == &made)
                    zxm_wave_free(&made);
                goto out;
            }
            memcpy(p->pcm, src->pcm, sizeof(int16_t) * src->len);
            p->len = src->len;
            p->loop = src->loop < src->len ? src->loop : src->len;
            p->rate = src->rate;
            int r = x->v < 16 && o->ch[x->v].root > 0 ? o->ch[x->v].root : src->root;
            p->root = r > 0 ? r : 60;
            p->top = p->root;
            if (src == &made)
                zxm_wave_free(&made);
            *slot = nplan++;
        }
        smp_plan_t *p = &plan[*slot];
        int play = x->v == DRUMS_SMP ? p->root + off : key;
        if (play > p->top)
            p->top = play;
    }
    uint32_t budget = SOUND_MEM - (uint32_t)(o->free_kb < 0 ? 0 : o->free_kb > 96 ? 96 : o->free_kb) * 1024u;
    fit(plan, nplan, budget, &w);

    /* Lo que va a decir el diálogo de cada canal. */
    if (info) {
        info->ppq = f->ppq;
        info->grid = R;
        info->missed = missed;
        info->notes = f->nnote;
        info->speed = S;
        info->tempo = T;
        info->bpm = (int)(60000000.0 / uspq0 + 0.5);
        info->voices = used;
        info->smp_tracks = sused;
        for (int i = 0; i < nplan; i++)
            info->smp_bytes += plan[i].len ? (int)plan_bytes(&plan[i]) : 0;
        info->smp_budget = (int)budget;
        strcpy(info->title, f->title);
        for (int c = 0; c < 16; c++) {
            zxm_midi_chan_info_t *ci = &info->ch[c];
            strcpy(ci->name, f->chname[c]);
            ci->program = -1;
            for (int k = 0; k < f->nctl; k++)
                if (f->ctl[k].ch == c && f->ctl[k].kind == K_PROGRAM) {
                    ci->program = f->ctl[k].val;
                    break;
                }
            for (int i = 0; i < f->nnote; i++)
                ci->notes += f->note[i].ch == c;
            ci->poly = ci->notes ? polyphony(f, c, 0) : 0;
            ci->drums = is_drum[c];
            ci->sound = sound[c];
            /* La tecla de en medio de sus notas, con su octava. */
            int keys[128] = { 0 }, cnt = 0, oct = o->ch[c].octave;
            for (int i = 0; i < f->nnote; i++)
                if (f->note[i].ch == c) {
                    keys[f->note[i].key]++;
                    cnt++;
                }
            for (int k = 0, acc = 0; k < 128 && cnt; k++)
                if ((acc += keys[k]) * 2 >= cnt) {
                    int kk = k + 12 * (oct < -8 ? -8 : oct > 8 ? 8 : oct);
                    ci->key = kk < 0 ? 0 : kk > 127 ? 127 : kk;
                    break;
                }
            ci->voices = is_drum[c] ? ch[DRUMS].tracks + ch[DRUMS_SMP].tracks : ch[c].tracks;
            ci->family = ins_template(program_ins(ci->program < 0 ? 0 : ci->program));
        }
    }

    /* Las filas: patrones de compases enteros, unas 64 filas. */
    int bar = 0;
    if (f->ts_num > 0 && f->ts_den > 0 && (f->ts_num * R * 4) % f->ts_den == 0)
        bar = f->ts_num * R * 4 / f->ts_den;
    if (bar <= 0 || bar > 256)
        bar = R * 4 <= 256 ? R * 4 : 64;
    if (f->ts_changes)
        say(&w, "los cambios de compás no se siguen: los patrones van con el primero");
    int prow = bar * (64 / bar > 0 ? 64 / bar : 1);
    if (prow > 256)
        prow = 256;
    /* Lo que dura: hasta el final de la última nota o el de las pistas del
     * MIDI (un MIDI hecho para repetirse acaba en su compás), en compases
     * enteros; la última posición, con solo esos. */
    int song_rows = row_of(f->end, f->ppq, R);
    if (song_rows < rows_total)
        song_rows = rows_total;
    song_rows = (song_rows + bar - 1) / bar * bar;
    if (song_rows < bar)
        song_rows = bar;
    int npos = (song_rows + prow - 1) / prow;
    while (npos > ZXMS_POSITIONS && prow + bar <= 256) {
        prow += bar;
        npos = (song_rows + prow - 1) / prow;
    }
    if (npos > ZXMS_POSITIONS) {
        say(&w, "la canción es demasiado larga para un .zxm: se corta");
        npos = ZXMS_POSITIONS;
        song_rows = npos * prow;
    }
    int rows = npos * prow;
    cells = calloc((size_t)ALL * (size_t)rows, sizeof *cells);
    if (!cells || instruments(s))
        goto out;
    /* Las muestras, a la canción (sus instrumentos, desde el 1). */
    for (int i = 0; i < nplan; i++)
        if (plan[i].len && (plan[i].ins = add_plan(s, &plan[i])) < 0)
            goto out;
    if (nplan)
        s->flags |= ZXM_F_LINEAR;

    /* El volumen de cada nota, con el más fuerte al máximo. */
    double vmax = 0;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        double v = x->vel / 127.0 * ctl_at(f, x->ch, K_VOLUME, x->on, 100) / 127.0 *
                   ctl_at(f, x->ch, K_EXPR, x->on, 127) / 127.0;
        x->vol = (int)(v * 100000);
        if (v > vmax)
            vmax = v;
    }
    int range = 0, dropped = 0, cut = 0;
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        int smp = x->v == DRUMS_SMP || (x->v < 16 && sound[x->v] != ZXM_MIDI_AY);
        int top = smp ? 64 : 15;
        int v = vmax > 0 ? (int)(top * (double)x->vol / 100000 / vmax + 0.5) : top;
        x->vol = v < 1 ? 1 : v > top ? top : v;
        if (x->v == DRUMS || x->v == DRUMS_SMP)
            continue;
        int t = template_ins(o->ch[x->ch].ins);
        x->ins = t ? t : program_ins(ctl_at(f, x->ch, K_PROGRAM, x->on, 0));
        int oct = o->ch[x->ch].octave;
        /* El C central (60): el C-4 del PT3 (37) en el AY, el del XM (49) en las muestras. */
        int z = x->key + 12 * (oct < -8 ? -8 : oct > 8 ? 8 : oct) - (smp ? 11 : 23);
        while (z < 1)
            z += 12, range = 1;
        while (z > 96)
            z -= 12, range = 1;
        x->znote = z;
    }
    if (range)
        say(&w, "notas fuera del registro: van una octava (o más) arriba o abajo");

    /* Las notas, a sus pistas (y dónde ha ido cada una, para el pitch bend). */
    typedef struct {
        int t, row, end, ch, znote;
    } placed_t;
    placed_t *placed = malloc(sizeof(placed_t) * (size_t)(f->nnote ? f->nnote : 1));
    int nplaced = 0;
    placed_mem = placed;
    if (!placed)
        goto out;
    int busy[ALL], since[ALL], last_key[ALL], last_ins[ALL], last_vol[ALL], last_pan[ALL], pending[ALL];
    for (int t = 0; t < ALL; t++) {
        busy[t] = since[t] = 0;
        pending[t] = -1;
        last_key[t] = -1;
        last_ins[t] = t < TRACKS ? 1 : 0;
        last_vol[t] = t < TRACKS ? 15 : -1;
        last_pan[t] = 128;
    }
    for (int i = 0; i < f->nnote; i++) {
        note_t *x = &f->note[i];
        if (!ch[x->v].tracks || x->row >= rows)
            continue;
        int t = -1, ins = x->ins, znote = x->znote, noise = 0;
        if (x->v == DRUMS) {
            int kind = drum(x->key, &ins, &znote, &noise);
            t = kind ? drum_noise : drum_tone;
            if (t < 0)              /* una sola pista para la batería */
                t = drum_tone >= 0 ? drum_tone : drum_noise;
            if (CELL(t, x->row).has & ZXM_C_NOTE && CELL(t, x->row).note != ZXM_NOTE_CUT) {
                dropped++;          /* ya hay un golpe en esa fila, que manda */
                continue;
            }
        } else if (x->v == DRUMS_SMP) {
            /* El kit: su muestra, a su altura (los toms, por tecla). */
            int off, k = drum_cat(x->key, &off);
            const smp_plan_t *p = kit_plan[k] >= 0 ? &plan[kit_plan[k]] : NULL;
            if (!p || !p->len)
                continue;
            ins = p->ins;
            znote = p->root + off - 11;
            while (znote < 1)
                znote += 12;
            while (znote > 96)
                znote -= 12;
            const chan_t *c = &ch[DRUMS_SMP];
            for (int k2 = c->first; k2 < c->first + c->tracks; k2++)
                if (!(CELL(k2, x->row).has & ZXM_C_NOTE) && (t < 0 || since[k2] < since[t]))
                    t = k2;
            if (t < 0) {
                dropped++;
                continue;
            }
        } else {
            const chan_t *c = &ch[x->v];
            if (sound[x->v] != ZXM_MIDI_AY) {
                const smp_plan_t *p = ch_plan[x->v] >= 0 ? &plan[ch_plan[x->v]] : NULL;
                if (!p || !p->len)
                    continue;
                ins = p->ins;
            }
            /* Una libre; si hay varias, la que tocó la nota más cercana. */
            for (int k = c->first; k < c->first + c->tracks; k++)
                if (busy[k] <= x->row &&
                    (t < 0 || (last_key[k] >= 0 && (last_key[t] < 0 || abs(last_key[k] - x->key) < abs(last_key[t] - x->key)))))
                    t = k;
            if (t < 0) {
                /* Ninguna: si todas empezaron en esta fila, es un acorde de más; si no, se corta la más vieja. */
                for (int k = c->first; k < c->first + c->tracks; k++)
                    if (since[k] < x->row && (t < 0 || since[k] < since[t]))
                        t = k;
                if (t < 0) {
                    dropped++;
                    continue;
                }
                cut++;
            }
        }
        /* El corte de la nota de antes, si iba a caer después de esta. */
        if (pending[t] > x->row) {
            zxms_cell_t *e = &CELL(t, pending[t]);
            if ((e->has & ZXM_C_NOTE) && (e->note == ZXM_NOTE_CUT || e->note == ZXM_NOTE_OFF))
                e->has &= (uint8_t)~ZXM_C_NOTE;
        }
        pending[t] = -1;
        zxms_cell_t *cl = &CELL(t, x->row);
        cl->has |= ZXM_C_NOTE;
        cl->note = (uint8_t)znote;
        if (ins != last_ins[t]) {
            cl->has |= ZXM_C_INS;
            cl->ins = (uint8_t)ins;
            last_ins[t] = ins;
        }
        if (x->vol != last_vol[t]) {
            cl->has |= ZXM_C_VOL;
            cl->vol = (uint8_t)x->vol;
            last_vol[t] = x->vol;
        }
        int k = 0;
        if (noise) {
            /* El ruido, en cada golpe: el PT3 lo vuelve a 0 en cada posición. */
            cl->has |= ZXM_C_FX1;
            cl->fx[0] = 'n';
            cl->fxp[0][0] = (uint8_t)noise;
            k = 1;
        }
        if (t >= TRACKS) {
            /* En las muestras, el panorama (CC10) y la nota que llega tarde (EDx). */
            int pan = ctl_at(f, x->ch, K_PAN, x->on, 64) * 2;
            if (pan > 255)
                pan = 255;
            if (pan != last_pan[t] && k < 2) {
                cl->has |= (uint8_t)(ZXM_C_FX1 << k);
                cl->fx[k] = '8';
                cl->fxp[k][0] = (uint8_t)pan;
                last_pan[t] = pan;
                k++;
            }
            uint32_t at = (uint32_t)(((uint64_t)x->row * (uint64_t)f->ppq + (uint64_t)R / 2) / (uint64_t)R);
            if (x->on > at && k < 2) {
                int d = (int)(((uint64_t)(x->on - at) * (uint64_t)S * (uint64_t)R + (uint64_t)f->ppq / 2) /
                              (uint64_t)f->ppq);
                if (d >= 1 && d < S && d <= 15) {
                    cl->has |= (uint8_t)(ZXM_C_FX1 << k);
                    cl->fx[k] = 'E';
                    cl->fxp[k][0] = (uint8_t)(0xD0 | d);
                    k++;
                }
            }
        }
        busy[t] = x->end < rows ? x->end : rows;
        since[t] = x->row;
        last_key[t] = x->key;
        if (x->v < 16)
            placed[nplaced++] = (placed_t){ t, x->row, busy[t], x->ch, znote };
        /* La nota se corta (o se suelta, en las muestras) al acabar, si nada
         * empieza ahí; la batería, no: sus golpes acaban solos. */
        if (x->end < rows && x->v != DRUMS && x->v != DRUMS_SMP) {
            zxms_cell_t *e = &CELL(t, x->end);
            if (!(e->has & ZXM_C_NOTE)) {
                e->has |= ZXM_C_NOTE;
                e->note = t >= TRACKS ? ZXM_NOTE_OFF : ZXM_NOTE_CUT;
                pending[t] = x->end;
            }
        }
    }
    if (info)
        info->dropped = dropped;
    if (dropped)
        say(&w, "%d notas no caben (acordes de más notas que pistas): no suenan", dropped);
    if (cut)
        say(&w, "%d notas se acortan para dejar sitio a otras", cut);

    /* El pitch bend: en cada fila de una nota, el tono va hacia el del final
     * de la fila. En el AY, con el deslizamiento del PT3 (g: un paso del
     * periodo cada tick, hasta otra nota; con 0 se para); en las muestras
     * (tono lineal: 64 por semitono), con 1xx o 2xx (4 × xx cada tick menos
     * el primero) y lo que falte con E1x o E2x (4 × x) o X1x o X2x (x), al
     * empezar la fila. Lo hecho se cuenta, para que no se acumule el error. */
    int bent = 0, no_room = 0;
    for (int i = 0; i < nplaced; i++) {
        placed_t *pl = &placed[i];
        if (!has_bend(f, pl->ch))
            continue;
        /* Hasta la siguiente nota de su pista. */
        int end = pl->end;
        for (int j = 0; j < nplaced; j++)
            if (j != i && placed[j].t == pl->t && placed[j].row > pl->row && placed[j].row < end)
                end = placed[j].row;
        double done = 0;                /* lo deslizado: periodo del AY, o 1/64 de semitono */
        int moving = 0;                 /* en el AY: el paso que lleva (g sigue hasta que se para) */
        for (int r = pl->row; r < end && r < rows; r++) {
            uint32_t tick = (uint32_t)(((uint64_t)(r + 1) * (uint64_t)f->ppq + (uint64_t)R / 2) / (uint64_t)R);
            double semis = bend_at(f, pl->ch, tick);
            zxms_cell_t *cl = &CELL(pl->t, r);
            int fx[2][2], nfx = 0;      /* los efectos de esta fila: código y parámetro */
            if (pl->t < TRACKS) {
                int note = pl->znote - 1 < 0 ? 0 : pl->znote - 1 > 95 ? 95 : pl->znote - 1;
                double period = pt3_notes[4][note];
                double want = period * pow(2.0, -semis / 12.0) - period;
                int step = (int)lround((want - done) / S);
                if (step != moving) {
                    fx[nfx][0] = 'g';
                    fx[nfx++][1] = step;
                }
            } else {
                double want = semis * 64.0, d = want - done;
                int units = (int)lround(d);
                if (!units)
                    continue;
                if (S > 1 && (units > 15 * 4 + 15 || units < -(15 * 4 + 15))) {
                    int p = (int)lround(ABS(units) / (4.0 * (S - 1)));
                    p = p < 1 ? 1 : p > 255 ? 255 : p;
                    fx[nfx][0] = units > 0 ? '1' : '2';
                    fx[nfx++][1] = p;
                    units -= (units > 0 ? 1 : -1) * 4 * p * (S - 1);
                }
                int a = ABS(units);
                if (a >= 4 && nfx < 2) {
                    int y = a / 4 > 15 ? 15 : a / 4;
                    fx[nfx][0] = 'E';
                    fx[nfx++][1] = (units > 0 ? 0x10 : 0x20) | y;
                    units -= (units > 0 ? 4 : -4) * y;
                    a = ABS(units);
                }
                if (a && nfx < 2) {
                    fx[nfx][0] = 'X';
                    fx[nfx++][1] = (units > 0 ? 0x10 : 0x20) | (a > 15 ? 15 : a);
                }
            }
            /* En los huecos de la casilla (si no caben, lo que falte va en la siguiente). */
            for (int k = 0, e = 0; k < 2 && e < nfx; k++) {
                if (cl->has & (ZXM_C_FX1 << k))
                    continue;
                cl->has |= (uint8_t)(ZXM_C_FX1 << k);
                cl->fx[k] = (uint8_t)fx[e][0];
                memset(cl->fxp[k], 0, 3);
                if (fx[e][0] == 'g') {
                    cl->fxp[k][0] = 1;  /* cada tick */
                    cl->fxp[k][1] = (uint8_t)(fx[e][1] & 255);
                    cl->fxp[k][2] = (uint8_t)((fx[e][1] >> 8) & 255);
                } else {
                    cl->fxp[k][0] = (uint8_t)fx[e][1];
                    int p = fx[e][1];
                    done += fx[e][0] == '1' ? 4.0 * p * (S - 1) : fx[e][0] == '2' ? -4.0 * p * (S - 1)
                          : fx[e][0] == 'E' ? (p >> 4 == 1 ? 4 : -4) * (p & 15)
                                            : (p >> 4 == 1 ? 1 : -1) * (p & 15);
                }
                e++;
                bent = 1;
                if (e < nfx && k == 1)
                    no_room = 1;
            }
            if (pl->t < TRACKS) {
                /* En el AY, el paso nuevo si cupo; si no, sigue el de antes. */
                if (nfx && ((cl->has & ZXM_C_FX1 && cl->fx[0] == 'g') || (cl->has & ZXM_C_FX2 && cl->fx[1] == 'g')))
                    moving = fx[0][1];
                else if (nfx)
                    no_room = 1;
                done += (double)moving * S;
            }
        }
    }
    if (no_room)
        say(&w, "en algunas filas el pitch bend no cabe con los otros efectos: va aproximado");
    (void)bent;

    /* Los cambios de tempo: la velocidad (t) en la primera pista con sitio. */
    int approx = 0, cur = S;
    for (int i = 0; i < f->ntempo; i++) {
        int r = row_of(f->tempo[i].tick, f->ppq, R);
        if (r >= rows || (r == 0 && f->tempo[i].tick == 0))
            continue;
        int sp = speed_for(f->tempo[i].uspq, R, T);
        double exact = T * (double)f->tempo[i].uspq / (2.5e6 * R);
        if (ABS(sp - exact) > exact * 0.03)
            approx = 1;
        if (sp == cur)
            continue;
        cur = sp;
        for (int t = 0; t < ALL; t++) {
            if ((t < TRACKS && t >= s->ay_tracks) || (t >= TRACKS && t >= TRACKS + s->smp_tracks))
                continue;
            zxms_cell_t *cl = &CELL(t, r);
            int k = !(cl->has & ZXM_C_FX1) ? 0 : !(cl->has & ZXM_C_FX2) ? 1 : -1;
            if (k < 0)
                continue;
            cl->has |= (uint8_t)(ZXM_C_FX1 << k);
            cl->fx[k] = 't';
            cl->fxp[k][0] = (uint8_t)sp;
            break;
        }
    }
    if (approx)
        say(&w, "los cambios de tempo van aproximados (la velocidad, en ticks por fila)");

    /* La canción. */
    strcpy(s->title, f->title);
    strcpy(s->author, f->author);
    s->flags |= 6 << 4;         /* como Pro Tracker 3.6, lo de Vortex Tracker */
    s->ay_table = 2;
    s->npos = npos;
    s->loop = 0;
    for (int p = 0; p < npos; p++) {
        int len = p < npos - 1 ? prow : song_rows - p * prow;
        s->pos[p].rows = len;
        for (int t = 0; t < ZXMS_TRACKS; t++)
            s->pos[p].pat[t] = -1;
        for (int t = 0; t < s->ay_tracks + s->smp_tracks; t++) {
            int src = t < s->ay_tracks ? t : TRACKS + t - s->ay_tracks;
            int pat = zxms_add_pattern(s, t < s->ay_tracks ? 0 : 1, len);
            if (pat < 0)
                goto out;
            s->pos[p].pat[t] = pat;
            memcpy(s->pat[pat].cells, &CELL(src, p * prow), sizeof(zxms_cell_t) * (size_t)len);
        }
    }
    zxms_dedup(s);
    ret = 0;
out:
    free(placed_mem);
    for (int i = 0; i < nplan; i++)
        free(plan[i].pcm);
    if (f) {
        free(f->note);
        free(f->ctl);
        free(f->tempo);
    }
    free(f);
    free(cells);
    return ret;
}

int zxms_from_midi(zxms_t *s, const uint8_t *m, size_t n, const zxm_midi_opts_t *opts, const zxm_midi_waves_t *waves,
                   zxms_warn_fn fn, void *ctx)
{
    return midi_convert(s, m, n, opts, waves, NULL, fn, ctx);
}

int zxm_midi_info(const uint8_t *m, size_t n, const zxm_midi_opts_t *opts, const zxm_midi_waves_t *waves,
                  zxm_midi_info_t *info)
{
    zxms_t *s = malloc(sizeof *s);
    if (!s)
        return -1;
    int r = midi_convert(s, m, n, opts, waves, info, NULL, NULL);
    zxms_free(s);
    free(s);
    return r;
}

/* --- Lo decidido, en un .json (cancion.mid.json) --------------------------------- */

static const char *const template_name[] = { "auto", "flat", "fade", "pluck", "vibrato" };

void zxm_midi_opts_init(zxm_midi_opts_t *o)
{
    memset(o, 0, sizeof *o);
}

static const char *const sound_name[] = { "ay", "wav", "sine", "saw", "triangle", "sf2" };
static const char *const kit_name[ZXM_KIT_COUNT] = { "kick", "toms", "snare", "hihat", "cymbals" };

/* Una cadena de JSON: con \ y " escapados (las rutas de Windows). */
static size_t put_str(char *out, size_t n, size_t cap, const char *s)
{
    size_t k = 0;
#define PUTC(c)                                                                                                        \
    do {                                                                                                               \
        if (out && n + k + 1 < cap)                                                                                    \
            out[n + k] = (c);                                                                                          \
        k++;                                                                                                           \
    } while (0)
    PUTC('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\')
            PUTC('\\');
        PUTC(*s);
    }
    PUTC('"');
#undef PUTC
    if (out && cap)
        out[n + k < cap ? n + k : cap - 1] = 0;
    return k;
}

size_t zxm_midi_map_write(const zxm_midi_opts_t *o, uint32_t channels, char *out, size_t cap)
{
    size_t n = 0;
#define PUT(...) n += (size_t)snprintf(out && n < cap ? out + n : NULL, out && n < cap ? cap - n : 0, __VA_ARGS__)
    PUT("{\n  \"grid\": ");
    if (o->grid > 0)
        PUT("%d", o->grid);
    else
        PUT("\"auto\"");
    PUT(",\n  \"pt3\": %s,\n  \"free\": %d,\n  \"sf2\": ", o->pt3 ? "true" : "false", o->free_kb);
    n += put_str(out, n, cap, o->sf2);
    PUT(",\n  \"kit_sf2\": %s,\n  \"kit\": {", o->kit_sf2 ? "true" : "false");
    int first = 1;
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        if (o->kit[k][0]) {
            PUT("%s \"%s\": ", first ? "" : ",", kit_name[k]);
            n += put_str(out, n, cap, o->kit[k]);
            first = 0;
        }
    PUT(" },\n  \"channels\": [");
    first = 1;
    for (int c = 0; c < 16; c++) {
        if (!(channels >> c & 1))
            continue;
        const zxm_midi_chan_t *x = &o->ch[c];
        PUT("%s\n    { \"channel\": %d, \"voices\": ", first ? "" : ",", c + 1);
        if (x->voices > 0)
            PUT("%d", x->voices);
        else
            PUT("\"%s\"", x->voices < 0 ? "none" : "auto");
        PUT(", \"instrument\": \"%s\", \"octave\": %d, \"drums\": %s, \"sound\": \"%s\"",
            template_name[x->ins >= 0 && x->ins <= ZXM_MIDI_VIBRATO ? x->ins : 0], x->octave,
            x->drums > 0 ? "true" : x->drums < 0 ? "false" : "\"auto\"",
            sound_name[x->sound >= 0 && x->sound <= ZXM_MIDI_SF2 ? x->sound : 0]);
        if (x->wav[0]) {
            PUT(", \"wav\": ");
            n += put_str(out, n, cap, x->wav);
        }
        if (x->root > 0)
            PUT(", \"root\": %d", x->root);
        PUT(" }");
        first = 0;
    }
    PUT("\n  ]\n}\n");
#undef PUT
    return n;
}

/* Un lector de JSON pequeño, para lo que escribe zxm_midi_map_write (y lo que
 * se parezca: el orden de las claves y las que sobran dan igual). */
typedef struct {
    const char *p, *end;
    int bad;
} js_t;

static void js_space(js_t *j)
{
    while (j->p < j->end && (*j->p == ' ' || *j->p == '\t' || *j->p == '\r' || *j->p == '\n'))
        j->p++;
}

static int js_peek(js_t *j)
{
    js_space(j);
    return j->p < j->end ? (unsigned char)*j->p : -1;
}

static int js_eat(js_t *j, int c)
{
    if (js_peek(j) != c) {
        j->bad = 1;
        return 0;
    }
    j->p++;
    return 1;
}

/* Una cadena, a d (cap bytes, cortada si no cabe). */
static void js_string(js_t *j, char *d, size_t cap)
{
    size_t k = 0;
    if (!js_eat(j, '"'))
        return;
    while (j->p < j->end && *j->p != '"') {
        char c = *j->p++;
        if (c == '\\' && j->p < j->end)
            c = *j->p++;
        if (k + 1 < cap)
            d[k++] = c;
    }
    if (cap)
        d[k] = 0;
    js_eat(j, '"');
}

static void js_skip(js_t *j);

/* Un valor: un número (en *num, y da 1), una cadena (en str, y da 2), true
 * (3), false (4), null (5), o lo salta (0). */
static int js_value(js_t *j, long *num, char *str, size_t cap)
{
    int c = js_peek(j);
    if (c == '"') {
        js_string(j, str, cap);
        return 2;
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
        char *e;
        *num = strtol(j->p, &e, 10);
        if (e == j->p)
            j->bad = 1;
        j->p = e;
        while (j->p < j->end && (*j->p == '.' || *j->p == 'e' || *j->p == 'E' || *j->p == '+' || *j->p == '-' ||
                                 (*j->p >= '0' && *j->p <= '9')))
            j->p++;
        return 1;
    }
    static const char *const words[] = { "true", "false", "null" };
    for (int i = 0; i < 3; i++) {
        size_t len = strlen(words[i]);
        if ((size_t)(j->end - j->p) >= len && !memcmp(j->p, words[i], len)) {
            j->p += len;
            return 3 + i;
        }
    }
    js_skip(j);
    return 0;
}

static void js_skip(js_t *j)
{
    int c = js_peek(j);
    if (c == '{' || c == '[') {
        int close = c == '{' ? '}' : ']';
        j->p++;
        if (js_peek(j) == close) {
            j->p++;
            return;
        }
        while (!j->bad) {
            if (c == '{') {
                char key[2];
                js_string(j, key, sizeof key);
                js_eat(j, ':');
            }
            js_skip(j);
            if (js_peek(j) == ',') {
                j->p++;
                continue;
            }
            js_eat(j, close);
            return;
        }
    } else if (c == '"') {
        char tmp[2];
        js_string(j, tmp, sizeof tmp);
    } else if (c >= 0) {
        long num;
        char str[2];
        if (c == '-' || (c >= '0' && c <= '9') || c == 't' || c == 'f' || c == 'n')
            js_value(j, &num, str, sizeof str);
        else
            j->bad = 1;
    } else {
        j->bad = 1;
    }
}

/* Un canal: { "channel": N, ... }. */
static void js_channel(js_t *j, zxm_midi_opts_t *o)
{
    zxm_midi_chan_t x;
    memset(&x, 0, sizeof x);
    int c = -1;
    if (!js_eat(j, '{'))
        return;
    if (js_peek(j) == '}') {
        j->p++;
        return;
    }
    while (!j->bad) {
        char key[32], str[ZXM_MIDI_PATH] = "";
        long num = 0;
        js_string(j, key, sizeof key);
        js_eat(j, ':');
        int t = js_value(j, &num, str, sizeof str);
        if (!strcmp(key, "channel") && t == 1)
            c = (int)num - 1;
        else if (!strcmp(key, "voices"))
            x.voices = t == 1 ? (num <= 0 ? -1 : num > 12 ? 12 : (int)num) : t == 2 && !strcmp(str, "none") ? -1 : 0;
        else if (!strcmp(key, "instrument") && t == 2) {
            for (int i = 0; i <= ZXM_MIDI_VIBRATO; i++)
                if (!strcmp(str, template_name[i]))
                    x.ins = i;
        } else if (!strcmp(key, "octave") && t == 1)
            x.octave = num < -8 ? -8 : num > 8 ? 8 : (int)num;
        else if (!strcmp(key, "drums"))
            x.drums = t == 3 ? 1 : t == 4 ? -1 : 0;
        else if (!strcmp(key, "sound") && t == 2) {
            for (int i = 0; i <= ZXM_MIDI_SF2; i++)
                if (!strcmp(str, sound_name[i]))
                    x.sound = i;
        } else if (!strcmp(key, "wav") && t == 2)
            strcpy(x.wav, str);
        else if (!strcmp(key, "root") && t == 1)
            x.root = num < 0 ? 0 : num > 127 ? 127 : (int)num;
        if (js_peek(j) == ',') {
            j->p++;
            continue;
        }
        js_eat(j, '}');
        break;
    }
    if (c >= 0 && c < 16)
        o->ch[c] = x;
}

/* El kit: { "kick": "bombo.wav", ... }. */
static void js_kit(js_t *j, zxm_midi_opts_t *o)
{
    if (!js_eat(j, '{'))
        return;
    if (js_peek(j) == '}') {
        j->p++;
        return;
    }
    while (!j->bad) {
        char key[32], str[ZXM_MIDI_PATH] = "";
        long num = 0;
        js_string(j, key, sizeof key);
        js_eat(j, ':');
        int t = js_value(j, &num, str, sizeof str);
        for (int k = 0; k < ZXM_KIT_COUNT; k++)
            if (!strcmp(key, kit_name[k]) && t == 2)
                strcpy(o->kit[k], str);
        if (js_peek(j) == ',') {
            j->p++;
            continue;
        }
        js_eat(j, '}');
        break;
    }
}

int zxm_midi_map_read(const char *text, size_t n, zxm_midi_opts_t *o)
{
    js_t j = { text, text + n, 0 };
    zxm_midi_opts_init(o);
    if (!js_eat(&j, '{'))
        return -1;
    if (js_peek(&j) == '}')
        return 0;
    while (!j.bad) {
        char key[32], str[32] = "";
        long num = 0;
        js_string(&j, key, sizeof key);
        js_eat(&j, ':');
        if (!strcmp(key, "channels") && js_peek(&j) == '[') {
            j.p++;
            if (js_peek(&j) == ']')
                j.p++;
            else
                while (!j.bad) {
                    js_channel(&j, o);
                    if (js_peek(&j) == ',') {
                        j.p++;
                        continue;
                    }
                    js_eat(&j, ']');
                    break;
                }
        } else if (!strcmp(key, "kit") && js_peek(&j) == '{') {
            js_kit(&j, o);
        } else if (!strcmp(key, "sf2") && js_peek(&j) == '"') {
            js_string(&j, o->sf2, sizeof o->sf2);
        } else {
            int t = js_value(&j, &num, str, sizeof str);
            if (!strcmp(key, "kit_sf2"))
                o->kit_sf2 = t == 3;
            else if (!strcmp(key, "grid"))
                o->grid = t == 1 && num >= 1 && num <= 48 ? (int)num : 0;
            else if (!strcmp(key, "pt3"))
                o->pt3 = t == 3;
            else if (!strcmp(key, "free") && t == 1)
                o->free_kb = num < 0 ? 0 : num > 96 ? 96 : (int)num;
        }
        if (js_peek(&j) == ',') {
            j.p++;
            continue;
        }
        js_eat(&j, '}');
        break;
    }
    return j.bad ? -1 : 0;
}
