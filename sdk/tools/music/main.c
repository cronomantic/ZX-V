/*
 * zxv-music - Convierte música al formato propio de ZX-V (.zxm, D98):
 *
 *   zxv-music [--free KB] [--channels LISTA] [--grid N] [--map F.json] ENTRADA SALIDA.zxm|.pt3
 *
 * De PT3 y TurboSound (Pro Tracker 3 y Vortex Tracker II), MOD, S3M, XM y
 * MIDI (D126). Con una salida .pt3, un PT3 (o un TurboSound, con los dos AY):
 * de un MIDI, de un PT3 o de un .zxm que solo use los AY. Dice lo que no ha
 * podido pasar y lo que ocupan las muestras en la memoria de sonido (96 KB).
 * De un MIDI, --grid da las filas por negra (si no, las elige) y --map, los
 * ajustes de cada canal (lo que guarda zxv-tracker, cancion.mid.json); sin
 * --map, si está, el cancion.mid.json junto al MIDI. Con --free, deja esos KB libres para los sonidos de SAMPLE: las
 * muestras que no caben van en ADPCM, a la mitad o, si ni así, fuera. De un
 * módulo de más de 12 canales van los 12 que más notas tocan; con --channels
 * (1,2,5-9: los números del tracker, desde 1), los que se digan. Licencia
 * MIT, como el resto del SDK.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zxm_format.h"
#include "zxm_song.h"

#define SOUND_MEM 0x18000u                  /* la memoria de sonido: 96 KB */

static void say(void *ctx, const char *msg)
{
    fprintf(stderr, "%s: %s\n", (const char *)ctx, msg);
}

static int usage(void)
{
    fprintf(stderr, "uso: zxv-music [--free KB] [--channels LISTA] [--grid N] [--map F.json] ENTRADA SALIDA.zxm|.pt3\n"
                    "  ENTRADA            PT3, TurboSound, MOD, S3M, XM, MIDI (.mid) o .zxm\n"
                    "  SALIDA             .zxm, o .pt3 si solo usa los AY (de un PT3, un MIDI o un .zxm)\n"
                    "  --free KB          deja KB de la memoria de sonido (96) libres para SAMPLE\n"
                    "  --channels LISTA   los canales que van, hasta 12 (1,2,5-9; desde 1), de un\n"
                    "                     MOD, S3M o XM; si no, de más de 12, los que más notas tocan\n"
                    "  --grid N           de un MIDI, las filas por negra (1-48); si no, las elige\n"
                    "  --map F.json       de un MIDI, los ajustes de cada canal (los de zxv-tracker); si\n"
                    "                     no, los de ENTRADA.json si está\n");
    return 2;
}

/* "1,2,5-9" (desde 1, hasta 64): el bit de cada canal (desde 0), o 0 si no
 * vale o son más de 12. */
static uint64_t channel_list(const char *s)
{
    uint64_t set = 0;
    int n = 0;
    while (*s) {
        char *end;
        long a = strtol(s, &end, 10), b = a;
        if (end == s)
            return 0;
        if (*end == '-') {
            s = end + 1;
            b = strtol(s, &end, 10);
            if (end == s)
                return 0;
        }
        if (a < 1 || b < a || b > 64)
            return 0;
        for (long c = a; c <= b; c++)
            if (!(set >> (c - 1) & 1)) {
                set |= (uint64_t)1 << (c - 1);
                n++;
            }
        if (*end == ',')
            end++;
        else if (*end)
            return 0;
        s = end;
    }
    return n <= 12 ? set : 0;
}

/* Si el nombre acaba en ext (sin mirar mayúsculas). */
static int ends_with(const char *name, const char *ext)
{
    size_t n = strlen(name), e = strlen(ext);
    if (n < e)
        return 0;
    for (size_t i = 0; i < e; i++) {
        char c = name[n - e + i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        if (c != ext[i])
            return 0;
    }
    return 1;
}

/* Un fichero entero (malloc, con un 0 detrás), o NULL. */
static uint8_t *read_file(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    uint8_t *d = NULL;
    size_t cap = 0;
    *n = 0;
    for (;;) {
        if (*n + 65536 + 1 > cap) {
            uint8_t *q = realloc(d, cap = cap ? cap * 2 : 1 << 20);
            if (!q) {
                free(d);
                fclose(f);
                return NULL;
            }
            d = q;
        }
        size_t got = fread(d + *n, 1, 65536, f);
        *n += got;
        if (got < 65536)
            break;
    }
    fclose(f);
    d[*n] = 0;
    return d;
}

/* Una ruta de los ajustes, desde la carpeta base si no es absoluta. */
static void full_path(const char *base, const char *path, char *full, size_t cap)
{
    int absolute = path[0] == '/' || path[0] == '\\' || (path[0] && path[1] == ':');
    snprintf(full, cap, "%s%s", absolute ? "" : base, path);
}

/* Un WAV de los ajustes. */
static void load_wave(const char *base, const char *path, zxm_wave_t *w)
{
    char full[4096 + ZXM_MIDI_PATH];
    full_path(base, path, full, sizeof full);
    size_t n = 0;
    uint8_t *d = read_file(full, &n);
    const char *why = "no se puede leer";
    if (!d || zxm_wav_read(d, n, w, &why))
        fprintf(stderr, "%s: %s\n", full, why);
    free(d);
}

/* La carpeta de una ruta, con su barra al final ("" si no tiene). */
static void folder(const char *path, char *out, size_t cap)
{
    const char *a = strrchr(path, '/'), *b = strrchr(path, '\\');
    const char *end = a > b ? a : b;
    size_t len = end ? (size_t)(end - path) + 1 : 0;
    if (len >= cap)
        len = cap - 1;
    memcpy(out, path, len);
    out[len] = 0;
}

/* Un fichero de texto entero (malloc, con un 0 detrás), o NULL. */
static char *read_text(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    char *t = malloc(65537);
    *n = t ? fread(t, 1, 65536, f) : 0;
    fclose(f);
    if (t)
        t[*n] = 0;
    return t;
}

int main(int argc, char **argv)
{
    uint32_t mem = SOUND_MEM;
    uint64_t channels = 0;
    int grid = 0, a = 1, free_kb = -1;
    const char *map = NULL;
    while (argc - a > 2) {
        if (!strcmp(argv[a], "--free")) {
            char *end;
            long kb = strtol(argv[a + 1], &end, 10);
            if (kb < 0 || kb > 96 || *end || end == argv[a + 1])
                return usage();
            mem = SOUND_MEM - (uint32_t)kb * 1024u;
            free_kb = (int)kb;
        } else if (!strcmp(argv[a], "--channels")) {
            if (!(channels = channel_list(argv[a + 1])))
                return usage();
        } else if (!strcmp(argv[a], "--grid")) {
            char *end;
            long g = strtol(argv[a + 1], &end, 10);
            if (g < 1 || g > 48 || *end || end == argv[a + 1])
                return usage();
            grid = (int)g;
        } else if (!strcmp(argv[a], "--map")) {
            map = argv[a + 1];
        } else
            return usage();
        a += 2;
    }
    if (argc - a != 2)
        return usage();
    const char *src = argv[a], *dst = argv[a + 1];
    FILE *f = fopen(src, "rb");
    if (!f) {
        perror(src);
        return 1;
    }
    static uint8_t in[4 << 20];
    size_t n = fread(in, 1, sizeof in, f);
    fclose(f);
    size_t size = 0;
    uint8_t *out = NULL;
    int pt3 = ends_with(dst, ".pt3"), midi = n >= 4 && !memcmp(in, "MThd", 4);
    if ((grid || map) && !midi) {
        fprintf(stderr, "%s: --grid y --map solo valen para un MIDI\n", src);
        return 2;
    }
    if (zxm_conv_kind(in, (uint32_t)n, (uint32_t)n)) {
        /* Un MOD, un S3M o un XM. */
        if (pt3) {
            fprintf(stderr, "%s: un MOD, un S3M o un XM no pasa a PT3 (sus muestras no van en el AY)\n", src);
            return 1;
        }
        out = zxm_from_module_ch(in, (uint32_t)n, mem, channels, &size, say, (void *)src);
        if (!out) {
            fprintf(stderr, "%s: no se puede convertir\n", src);
            return 1;
        }
    } else {
        if (channels) {
            fprintf(stderr, "%s: --channels solo vale para un MOD, un S3M o un XM\n", src);
            return 2;
        }
        zxms_t *s = malloc(sizeof *s);
        int bad = !s;
        if (!bad && midi) {
            zxm_midi_opts_t o;
            zxm_midi_opts_init(&o);
            /* Los ajustes: los de --map, o los que guardó zxv-tracker junto al MIDI. */
            char beside[4096];
            snprintf(beside, sizeof beside, "%s.json", src);
            const char *mp = map ? map : beside;
            size_t tn = 0;
            char *text = read_text(mp, &tn);
            if (text) {
                if (zxm_midi_map_read(text, tn, &o)) {
                    fprintf(stderr, "%s: no se entiende%s\n", mp, map ? "" : " (se convierte sin él)");
                    if (map) {
                        free(text);
                        free(s);
                        return 2;
                    }
                    zxm_midi_opts_init(&o);
                } else if (!map) {
                    printf("%s: con los ajustes de %s\n", src, mp);
                }
                free(text);
            } else if (map) {
                perror(map);
                free(s);
                return 1;
            }
            if (grid)
                o.grid = grid;
            if (free_kb >= 0)
                o.free_kb = free_kb;
            o.pt3 = pt3;
            /* Los WAV, desde la carpeta de los ajustes. */
            zxm_midi_waves_t waves;
            memset(&waves, 0, sizeof waves);
            char base[4096];
            folder(mp, base, sizeof base);      /* la del .json (o la del MIDI: el .json va a su lado) */
            for (int c = 0; c < 16; c++)
                if (o.ch[c].sound == ZXM_MIDI_WAV && o.ch[c].wav[0])
                    load_wave(base, o.ch[c].wav, &waves.ch[c]);
            for (int k = 0; k < ZXM_KIT_COUNT; k++)
                if (o.kit[k][0])
                    load_wave(base, o.kit[k], &waves.kit[k]);
            /* La SoundFont: el sonido del programa de cada canal que la pide,
             * en la tecla de en medio de sus notas, y las piezas del kit sin
             * WAV, de su batería (el banco 128). */
            if (o.sf2[0]) {
                char sfp[4096 + ZXM_MIDI_PATH];
                full_path(base, o.sf2, sfp, sizeof sfp);
                size_t sn = 0;
                uint8_t *sf = read_file(sfp, &sn);
                zxm_midi_info_t info;
                if (!sf) {
                    fprintf(stderr, "%s: no se puede leer\n", sfp);
                } else if (!zxm_midi_info(in, n, &o, NULL, &info)) {
                    for (int c = 0; c < 16; c++) {
                        const char *why = NULL;
                        if (o.ch[c].sound == ZXM_MIDI_SF2 && info.ch[c].notes &&
                            zxm_sf2_wave(sf, sn, 0, info.ch[c].program < 0 ? 0 : info.ch[c].program, info.ch[c].key,
                                         &waves.ch[c], NULL, &why))
                            fprintf(stderr, "%s: canal %d: %s\n", sfp, c + 1, why);
                    }
                    for (int k = 0; k < ZXM_KIT_COUNT && o.kit_sf2; k++) {
                        const char *why = NULL;
                        if (!o.kit[k][0] &&
                            zxm_sf2_wave(sf, sn, 128, 0, zxm_midi_kit_key(k), &waves.kit[k], NULL, &why))
                            fprintf(stderr, "%s: la batería: %s\n", sfp, why);
                    }
                }
                free(sf);
            }
            bad = zxms_from_midi(s, in, n, &o, &waves, say, (void *)src);
            zxm_midi_waves_free(&waves);
        } else if (!bad && n >= 8 && (!memcmp(in, ZXM_MAGIC, 8) || !memcmp(in, ZXM_MAGIC_01, 8))) {   /* 01: la 0.13.0 */
            bad = zxms_load(s, in, n);
        } else if (!bad) {
            bad = zxms_from_pt3(s, in, n, say, (void *)src);
        }
        if (bad) {
            fprintf(stderr, "%s: no es un PT3, un MOD, un S3M, un XM ni un MIDI que se pueda convertir\n", src);
            if (s)
                zxms_free(s);
            free(s);
            return 1;
        }
        out = pt3 ? zxms_to_pt3(s, &size, say, (void *)dst) : zxms_save(s, &size);
        zxms_free(s);
        free(s);
        if (!out) {
            fprintf(stderr, "%s: no se puede escribir\n", dst);
            return 1;
        }
    }
    if (!out || !(f = fopen(dst, "wb")) || fwrite(out, 1, size, f) != size || fclose(f)) {
        perror(dst);
        return 1;
    }
    if (pt3) {
        printf("%s: %zu bytes\n", dst, size);
        free(out);
        return 0;
    }
    const uint8_t *d = out + ZXM_H_OFFSETS + 4 * ZXM_O_DATA_SIZE;
    uint32_t smp = (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24;
    printf("%s: %zu bytes; las muestras, %u de la memoria de sonido (quedan %u KB libres para SAMPLE)\n", dst,
           size, (unsigned)smp, (unsigned)((SOUND_MEM - (smp < SOUND_MEM ? smp : SOUND_MEM)) / 1024u));
    free(out);
    return 0;
}
