/*
 * zxv_page.h - Puntos y líneas escritos directamente en una página de
 * vídeo, sin llamar a la ROM (D184): para lo que se dibuja a miles en cada
 * frame (estrellas, partículas, palitos de un mapa).
 *
 * Cada llamada a la ROM (zxv_plot, zxv_gfx_line) paga lo fijo de entrar y
 * preparar la superficie y el recorte; estas funciones son en línea y solo
 * escriben el píxel. Medido en el emulador, que cuenta como la placa (ciclos
 * por figura, con el bucle que las recorre, a -O2):
 *
 *                              zxv_page   zxv_plot o zxv_gfx_line
 *   un punto                       20         102
 *   una línea de 8 píxeles        235         379
 *   una vertical de 41 píxeles    454         626
 *
 * Desde D195, la ROM dibuja sus líneas con zxv_page_line (sin trama y con
 * las coordenadas de -32.768 a 32.767): lo que va de una columna a la otra
 * es lo fijo de la llamada. Un cambio aquí cambia también zxv_gfx_line.
 *
 * Para las figuras grandes (rectángulos, polígonos, texto), la ROM: su
 * coste fijo se reparte entre muchos píxeles.
 *
 * Lo que no hacen: la trama (zxv_gfx_pattern), el recorte de la ROM
 * (zxv_gfx_clip; el suyo es el de zxv_page_clip) ni dibujar en un bitmap
 * (zxv_gfx_target). La página es la de vídeo que se diga (para dibujar en
 * la que no se ve, la de zxv_gfx_draw_page), del tamaño que tenga con el
 * modo y VSIZE de ahora. Del color, sus 4 bits bajos. El zxv_page, mejor
 * en una variable local: si es global, el compilador tiene que volver a
 * leerlo después de cada byte que escribe.
 *
 *   zxv_page pg;
 *   zxv_page_init(&pg, 1);                   // la página 1, del tamaño de ahora
 *   zxv_page_clip(&pg, 0, 0, 256, 144);      // de 0 a 255 y de 0 a 143
 *   zxv_page_plot(&pg, x, y, 15);
 *   zxv_page_line(&pg, x0, y0, x1, y1, 7);   // los mismos píxeles que zxv_gfx_line
 *
 * Las coordenadas, de -32.768 a 32.767 (como las de la pantalla de la ROM).
 * Solo cabeceras: no hace falta enlazar nada.
 */
#ifndef ZXV_PAGE_H
#define ZXV_PAGE_H

#include <stdint.h>

#include "zxv.h"

typedef struct {
    uint8_t *pix;                       /* el primer byte de la página */
    int stride;                         /* bytes por línea: el ancho de la página / 2 */
    int x0, y0, x1, y1;                 /* el recorte: de x0 a x1 - 1 y de y0 a y1 - 1 */
} zxv_page;

/* La página page (0 o 1; para la de dibujo, la de zxv_gfx_draw_page), del
 * tamaño que tiene ahora, como lo ve la ROM: en el modo 1, 512 x 384; en el
 * 0, el de su VSIZE (256 x 192, 512 x 384, 1024 x 192 o 256 x 768). El
 * recorte, en toda la página. Si cambian el modo o VSIZE, otra vez. */
static inline void zxv_page_init(zxv_page *pg, int page)
{
    static const uint16_t dim[4][2] = { { 256, 192 }, { 512, 384 }, { 1024, 192 }, { 256, 768 } };
    int mode1 = *(volatile uint8_t *)(uintptr_t)ZXV_V_MODE & 1;
    int vs = *(volatile uint8_t *)(uintptr_t)ZXV_V_VSIZE & 3;
    int w = mode1 ? ZXV_MODE1_W : dim[vs][0], h = mode1 ? ZXV_MODE1_H : dim[vs][1];
    pg->pix = (uint8_t *)(uintptr_t)(page ? ZXV_VRAM1_BASE : ZXV_VRAM0_BASE);
    pg->stride = w / 2;
    pg->x0 = 0;
    pg->y0 = 0;
    pg->x1 = w;
    pg->y1 = h;
}

/* El recorte: de x0 a x1 - 1 y de y0 a y1 - 1, dentro de la página y con
 * x0 <= x1 e y0 <= y1 (no se comprueba). */
static inline void zxv_page_clip(zxv_page *pg, int x0, int y0, int x1, int y1)
{
    pg->x0 = x0;
    pg->y0 = y0;
    pg->x1 = x1;
    pg->y1 = y1;
}

/* Un punto de color c (sus 4 bits bajos, como en la ROM), si cae dentro
 * del recorte. */
static inline __attribute__((always_inline)) void zxv_page_plot(const zxv_page *pg, int x, int y, int c)
{
    if ((unsigned)(x - pg->x0) >= (unsigned)(pg->x1 - pg->x0) || (unsigned)(y - pg->y0) >= (unsigned)(pg->y1 - pg->y0))
        return;
    uint8_t *b = pg->pix + y * pg->stride + (x >> 1);
    c &= 15;
    *b = (uint8_t)(x & 1 ? (*b & 0x0F) | c << 4 : (*b & 0xF0) | c);
}

/* Una línea de (x0, y0) a (x1, y1), con sus dos puntos, de color c: los
 * mismos píxeles que zxv_gfx_line (el más cercano a la recta, con los
 * empates hacia el final). Del eje mayor, solo los pasos dentro del recorte;
 * del menor, cada píxel se comprueba. */
static inline void zxv_page_line(const zxv_page *pg, int x0, int y0, int x1, int y1, int c)
{
    uint8_t *pix = pg->pix;                             /* en variables: las escrituras de bytes */
    int stride = pg->stride, cx0 = pg->x0, cy0 = pg->y0, cx1 = pg->x1, cy1 = pg->y1;   /* no las tocan */
    int dx = x1 - x0, dy = y1 - y0;
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    int xmajor = adx >= ady;
    int dM = xmajor ? adx : ady, dm = xmajor ? ady : adx;
    int M0 = xmajor ? x0 : y0, m0 = xmajor ? y0 : x0, sM = xmajor ? sx : sy, sm = xmajor ? sy : sx;
    int lo = xmajor ? cx0 : cy0, hi = xmajor ? cx1 : cy1;
    int ka = sM > 0 ? lo - M0 : M0 - (hi - 1), kb = sM > 0 ? hi - 1 - M0 : M0 - lo;
    if (ka < 0)
        ka = 0;
    if (kb > dM)
        kb = dM;
    if (ka > kb)
        return;
    /* El eje menor en el paso k: m0 + sm * floor((2 k dm + dM) / (2 dM)),
     * con el resto r de esa división (sin dividir en cada paso). */
    int q = 0, r = dM;
    if (ka) {                                           /* empieza recortada: la cuenta, una vez */
        int64_t num = 2 * (int64_t)ka * dm + dM, den = 2 * (int64_t)dM;
        q = (int)(num / den);
        r = (int)(num - (int64_t)q * den);
    }
    int M = M0 + sM * ka, m = m0 + sm * q, n = kb - ka + 1, dm2 = 2 * dm, dM2 = 2 * dM;
    uint8_t hi_c = (uint8_t)((c & 15) << 4), lo_c = (uint8_t)(c & 15);
    /* Por tramos: mientras el eje menor no cambia (r < dM2), la fila o la
     * columna es la misma, y su recorte se mira una vez. */
    if (xmajor) {                                       /* por columnas: x es M, y es m */
        unsigned yw = (unsigned)(cy1 - cy0);
        uint8_t *row = pix + m * stride;
        int rstep = sm * stride;
        for (;;) {
            if ((unsigned)(m - cy0) < yw) {
                do {
                    uint8_t *b = row + (M >> 1);
                    *b = M & 1 ? (uint8_t)((*b & 0x0F) | hi_c) : (uint8_t)((*b & 0xF0) | lo_c);
                    M += sM;
                    r += dm2;
                } while (--n && r < dM2);
            } else {
                do {
                    M += sM;
                    r += dm2;
                } while (--n && r < dM2);
            }
            if (!n)
                return;
            r -= dM2;
            m += sm;
            row += rstep;
        }
    } else {                                            /* por filas: y es M, x es m */
        unsigned xw = (unsigned)(cx1 - cx0);
        uint8_t *row = pix + M * stride;
        int rstep = sM * stride;
        for (;;) {
            if ((unsigned)(m - cx0) < xw) {
                uint8_t *b = row + (m >> 1);
                uint8_t keep = m & 1 ? 0x0F : 0xF0, ink = m & 1 ? hi_c : lo_c;
                do {
                    *b = (uint8_t)((*b & keep) | ink);
                    b += rstep;
                    r += dm2;
                } while (--n && r < dM2);
                row = b - (m >> 1);
            } else {
                do {
                    row += rstep;
                    r += dm2;
                } while (--n && r < dM2);
            }
            if (!n)
                return;
            r -= dM2;
            m += sm;
        }
    }
}

#endif /* ZXV_PAGE_H */
