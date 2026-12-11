/*
 * art.c - Los gráficos de Street Justice, dibujados con el motor al empezar:
 *
 *   - Los luchadores son un esqueleto (cadera, tronco, brazos y piernas en
 *     dos tramos) en 22 poses dadas por sus ángulos. Cada parte es un trazo
 *     grueso con su contorno negro. Hay dos cuerpos, el normal y el grueso,
 *     en colores «genéricos» que se cambian al dibujar (la tabla de colores
 *     de zxv_spr_draw): así los mismos sprites valen para todos. La cabeza va
 *     aparte, una por personaje, derecha o tumbada.
 *   - Los decorados: un fondo lejano de 256 píxeles que se repite, seis
 *     fachadas de 64 píxeles de ancho por fase y el suelo en perspectiva
 *     (floor.c, de dev/sprites3d/street_floor.py): cada línea se copia con
 *     su desplazamiento, más deprisa cuanto más cerca (rowscroll).
 */
#include "street.h"
#include "floor.h"
#include "zxv_inflate.h"
#include "zxv_bank.h"

/* --- Los colores genéricos de los luchadores ----------------------------------- */

enum {
    G_LINE = 0, G_SKIN = 1, G_HAIR = 2, G_TOP = 3, G_TOP2 = 4, G_LEGS = 5, G_LEGS2 = 6, G_SHOES = 7,
    G_ARM = 9, G_ARM2 = 10, G_BELT = 11, G_EXTRA = 13, G_EXTRA2 = 14, G_WHITE = 15,
};

frame_t frames[BODIES][POSES];
sprite_t heads[HEADS][2];
sprite_t items[ITEMS];

/* --- El esqueleto --------------------------------------------------------------- */

typedef struct {
    int8_t thigh, shin, torso, uarm, farm;      /* largos */
    int8_t wthigh, wshin, wuarm, wfarm, whip, wsh, belly;   /* anchos */
} body_t;

static const body_t body_defs[BODIES] = {
    { 11, 11, 15, 9, 8, 6, 5, 5, 4, 9, 11, 0 },
    { 10, 10, 15, 9, 8, 7, 6, 6, 5, 13, 15, 7 },
};

/* Ángulos en 64 pasos por vuelta: 0 abajo, 16 adelante, 32 arriba, 48 atrás.
 * hip: 0, los pies en el suelo; si no, la altura de la cadera. */
typedef struct {
    int8_t hip, tor, bu, bf, fu, ff, bt, bs, ft, fs;
} pose_t;

static const pose_t pose_defs[POSES] = {
    [P_IDLE] = { 0, 30, 8, 26, 12, 28, 60, 62, 5, 1 },
    [P_WALK1] = { 0, 30, 4, 22, 14, 28, 56, 60, 9, 3 },
    [P_WALK2] = { 0, 30, 8, 26, 12, 28, 4, 56, 63, 0 },
    [P_WALK3] = { 0, 30, 12, 28, 8, 24, 9, 3, 56, 60 },
    [P_WALK4] = { 0, 30, 8, 26, 12, 28, 63, 0, 4, 56 },
    [P_JAB] = { 0, 29, 8, 26, 16, 16, 58, 62, 6, 2 },
    [P_CROSS] = { 0, 27, 16, 16, 6, 30, 57, 61, 7, 3 },
    [P_UPPER] = { 0, 28, 4, 20, 20, 30, 58, 62, 8, 4 },
    [P_KICK] = { 0, 36, 48, 44, 20, 30, 62, 0, 18, 16 },
    [P_WINDUP] = { 0, 34, 10, 28, 44, 30, 58, 62, 6, 2 },
    [P_JUMP] = { 26, 31, 24, 34, 20, 30, 14, 56, 24, 62 },
    [P_JKICK] = { 26, 38, 44, 40, 12, 24, 6, 52, 17, 17 },
    [P_HURT] = { 0, 37, 2, 10, 6, 12, 60, 62, 4, 0 },
    [P_FALL] = { 14, 46, 40, 44, 36, 40, 16, 20, 12, 14 },
    [P_DOWN] = { 4, 48, 50, 50, 46, 46, 15, 17, 17, 15 },
    [P_GETUP] = { 5, 38, 54, 60, 12, 20, 16, 16, 22, 0 },
    [P_GRAB] = { 0, 29, 14, 20, 16, 22, 58, 62, 6, 2 },
    [P_KNEE] = { 0, 26, 16, 8, 15, 6, 62, 0, 28, 4 },
    [P_THROW] = { 0, 40, 36, 40, 38, 44, 56, 60, 8, 2 },
    [P_HELD] = { 0, 22, 2, 0, 4, 2, 62, 2, 4, 4 },
    [P_WIN] = { 0, 32, 4, 8, 32, 32, 60, 62, 4, 0 },
    [P_SPIN] = { 0, 26, 44, 48, 20, 16, 48, 48, 2, 0 },
};

#define CW          64                  /* el lienzo de un cuerpo */
#define CH          60
#define AX          32                  /* los pies */
#define AY          56

static int off_x, off_y;                /* el desplazamiento del contorno */

static void seg(int x0, int y0, int x1, int y1, int w, int c)
{
    stroke(x0 + off_x, y0 + off_y, x1 + off_x, y1 + off_y, w, c);
}

static void quad(int x0, int y0, int w0, int x1, int y1, int w1, int c)
{
    int dx = x1 - x0, dy = y1 - y0, len = isqrt(dx * dx + dy * dy);
    if (!len)
        return;
    int n0x = -dy * w0 * 8 / len, n0y = dx * w0 * 8 / len, n1x = -dy * w1 * 8 / len, n1y = dx * w1 * 8 / len;
    int16_t p[8] = {
        (int16_t)(x0 + off_x + ((n0x + 8) >> 4)), (int16_t)(y0 + off_y + ((n0y + 8) >> 4)),
        (int16_t)(x1 + off_x + ((n1x + 8) >> 4)), (int16_t)(y1 + off_y + ((n1y + 8) >> 4)),
        (int16_t)(x1 + off_x + ((8 - n1x) >> 4)), (int16_t)(y1 + off_y + ((8 - n1y) >> 4)),
        (int16_t)(x0 + off_x + ((8 - n0x) >> 4)), (int16_t)(y0 + off_y + ((8 - n0y) >> 4)),
    };
    zxv_gfx_poly(p, 4, c);
}

static void disc(int x, int y, int r, int c) { zxv_gfx_circle(x + off_x, y + off_y, r, c, 1); }

/* Un punto a len píxeles de (x, y) en el ángulo a. */
static void step(int *x, int *y, int a, int len)
{
    *x += (isin(a) * len + (isin(a) >= 0 ? 32 : -32)) / 64;
    *y += (icos(a) * len + (icos(a) >= 0 ? 32 : -32)) / 64;
}

/* Una parte, con su contorno: c < 0 es el contorno (cuatro veces, movido). */
typedef void (*part_fn)(const body_t *b, const int *j, int c);

enum { J_HX, J_HY, J_NX, J_NY, J_SX, J_SY, J_BEX, J_BEY, J_BHX, J_BHY, J_FEX, J_FEY, J_FHX, J_FHY,
       J_BKX, J_BKY, J_BAX, J_BAY, J_FKX, J_FKY, J_FAX, J_FAY, J_BA, J_FA, J_TOR, JOINTS };

/* La luz viene de delante y de arriba (en el lienzo, x hacia delante e y hacia
 * abajo): lo que mira hacia ella va en el tono de luz de su prenda y lo demás,
 * en el de sombra. Lo de detrás (el brazo y la pierna del otro lado), todo en
 * sombra. */
#define LX          3
#define LY          (-4)

/* Un desplazamiento de d/16 píxeles a lo largo de (nx, ny), de largo len. */
static int frac(int n, int d, int len) { int v = n * d / len; return (v + (v >= 0 ? 8 : -8)) / 16; }

/* Un tramo con volumen, de (x0, y0) a (x1, y1), de ancho w0 a w1: el relleno
 * en sombra y, encima, la mitad que mira a la luz en el tono de luz. Con
 * c < 0, la silueta en negro, dos píxeles más ancha (el contorno). */
static void limb(int x0, int y0, int w0, int x1, int y1, int w1, int lit, int dark, int c)
{
    if (c < 0) {
        quad(x0, y0, w0 + 2, x1, y1, w1 + 2, 0);
        disc(x0, y0, (w0 + 2) / 2, 0);
        disc(x1, y1, (w1 + 2) / 2, 0);
        return;
    }
    quad(x0, y0, w0, x1, y1, w1, dark);
    disc(x0, y0, w0 / 2, dark);
    disc(x1, y1, w1 / 2, dark);
    if (lit == dark)
        return;
    int dx = x1 - x0, dy = y1 - y0, len = isqrt(dx * dx + dy * dy);
    if (!len)
        return;
    int nx = -dy, ny = dx;
    if (nx * LX + ny * LY < 0)
        nx = -nx, ny = -ny;
    /* La franja de luz: la mitad del ancho, corrida un cuarto hacia la luz. */
    int ax = frac(nx, w0 * 4, len), ay = frac(ny, w0 * 4, len);
    int bx = frac(nx, w1 * 4, len), by = frac(ny, w1 * 4, len);
    quad(x0 + ax, y0 + ay, (w0 + 1) / 2, x1 + bx, y1 + by, (w1 + 1) / 2, lit);
}

/* Un músculo: un bulto en el tramo (x0, y0)-(x1, y1), a t/16 de su largo,
 * hacia el lado side (1: el de la luz, -1: el otro), de radio r. */
static void bulge(int x0, int y0, int x1, int y1, int t, int side, int r, int col)
{
    int dx = x1 - x0, dy = y1 - y0, len = isqrt(dx * dx + dy * dy);
    if (!len)
        return;
    int nx = -dy, ny = dx;
    if ((nx * LX + ny * LY < 0) != (side < 0))
        nx = -nx, ny = -ny;
    int cx = x0 + dx * t / 16 + frac(nx, (r - 1) * 16, len);
    int cy = y0 + dy * t / 16 + frac(ny, (r - 1) * 16, len);
    disc(cx, cy, r, col);
}

static void part_arm(const body_t *b, const int *j, int front, int c)
{
    int e = front ? J_FEX : J_BEX, h = front ? J_FHX : J_BHX;
    int top = front ? G_TOP : G_TOP2, arm = front ? G_ARM : G_ARM2, armd = G_ARM2;
    int sx = j[J_SX], sy = j[J_SY], ex = j[e], ey = j[e + 1], hx = j[h], hy = j[h + 1];
    /* El brazo (la manga): del hombro, ancho, al codo; el antebrazo, más ancho
     * en el codo que en la muñeca; el puño, grande, con los nudillos. */
    limb(sx, sy, b->wuarm + 1, ex, ey, b->wuarm - 1, top, G_TOP2, c);
    limb(ex, ey, b->wfarm + 1, hx, hy, b->wfarm - 1, arm, armd, c);
    int r = b->wfarm / 2 + 1;
    if (c < 0) {
        disc(hx, hy, r + 1, 0);
        return;
    }
    disc(sx, sy, b->wuarm / 2 + 1, top);                 /* el hombro */
    if (front)
        bulge(sx, sy, ex, ey, 7, 1, b->wuarm / 2, top);  /* el bíceps */
    disc(hx, hy, r, G_SKIN);
    int fx = hx - ex, fy = hy - ey, fl = isqrt(fx * fx + fy * fy);
    if (fl) {                                           /* los nudillos, en la punta */
        int kx = hx + frac(fx, (r - 1) * 16, fl), ky = hy + frac(fy, (r - 1) * 16, fl);
        disc(kx, ky, 1, 0);
        canvas_set(kx + off_x, ky + off_y, G_SKIN);
    }
}

static void part_leg(const body_t *b, const int *j, int front, int c)
{
    int k = front ? J_FKX : J_BKX, a = front ? J_FAX : J_BAX;
    int lit = front ? G_LEGS : G_LEGS2;
    int hx = j[J_HX] + (front ? 1 : -1), hy = j[J_HY];
    int kx = j[k], ky = j[k + 1], ax = j[a], ay = j[a + 1];
    /* El muslo, ancho arriba; la pierna, con el gemelo detrás. */
    limb(hx, hy, b->wthigh + 1, kx, ky, b->wshin + 1, lit, G_LEGS2, c);
    limb(kx, ky, b->wshin + 1, ax, ay, b->wshin - 2, lit, G_LEGS2, c);
    if (c >= 0)
        bulge(kx, ky, ax, ay, 5, -1, b->wshin / 2, G_LEGS2);
    /* El zapato: el talón en el tobillo, la puntera hacia delante y la suela. */
    int ang = j[front ? J_FA : J_BA];
    int tx = ax, ty = ay, px = ax, py = ay;
    step(&tx, &ty, ang + 16, 5);                       /* la puntera */
    step(&px, &py, ang, 2);                            /* la suela, bajo el tobillo */
    int qx = tx, qy = ty;
    step(&qx, &qy, ang, 2);
    int hlx = ax, hly = ay;
    step(&hlx, &hly, ang - 16, 2);                     /* el talón */
    int hpx = hlx, hpy = hly;
    step(&hpx, &hpy, ang, 2);
    int16_t p[10] = {
        (int16_t)(hlx + off_x), (int16_t)(hly + off_y), (int16_t)(ax + off_x), (int16_t)(ay - 1 + off_y),
        (int16_t)(tx + off_x), (int16_t)(ty + off_y), (int16_t)(qx + off_x), (int16_t)(qy + off_y),
        (int16_t)(hpx + off_x), (int16_t)(hpy + off_y),
    };
    if (c < 0) {
        for (int i = 0; i < 10; i += 2) {
            disc(p[i] - off_x, p[i + 1] - off_y, 1, 0);
        }
        zxv_gfx_poly(p, 5, 0);
        return;
    }
    zxv_gfx_poly(p, 5, G_SHOES);
    seg(hpx, hpy, qx, qy, 1, 0);                       /* la suela */
}

/* El tronco: en su eje (de la cadera al cuello) y su normal (hacia delante),
 * la cadera, la cintura, el pecho y los hombros por delante, y los riñones y
 * la espalda por detrás. g: lo que crece la silueta (el contorno). */
static void torso_shape(const body_t *b, const int *j, int g, int col, int front_only)
{
    int hx = j[J_HX], hy = j[J_HY];
    int ux = j[J_NX] - hx, uy = j[J_NY] - hy, len = isqrt(ux * ux + uy * uy);
    if (!len)
        return;
    int nx = uy, ny = -ux;                              /* hacia delante (la cara) */
    if (nx * isin(j[J_TOR] + 16) + ny * icos(j[J_TOR] + 16) < 0)
        nx = -nx, ny = -ny;
    /* Puntos: (t/16 del eje, d/16 de px hacia delante). */
    static const int8_t fr[5][2] = { { 0, 0 }, { 6, -1 }, { 11, 2 }, { 15, 0 }, { 16, -4 } };
    static const int8_t bk[4][2] = { { 16, -3 }, { 13, 1 }, { 5, -2 }, { 0, 0 } };
    int16_t p[18];
    int n = 0;
    int whf = b->whip / 2, wsf = b->wsh / 2;
    for (int i = 0; i < 5; i++) {
        int t = fr[i][0];
        int half = whf + (wsf - whf) * t / 16 + fr[i][1] / 2 + g;
        if (b->belly && t >= 3 && t <= 8)
            half += b->belly / 2;
        p[n++] = (int16_t)(hx + ux * t / 16 + frac(nx, half * 16, len) + off_x);
        p[n++] = (int16_t)(hy + uy * t / 16 + frac(ny, half * 16, len) + off_y);
    }
    for (int i = 0; i < 4; i++) {
        int t = bk[i][0];
        int half = whf + (wsf - whf) * t / 16 + bk[i][1] / 2 + g;
        if (front_only)
            half = -1;
        p[n++] = (int16_t)(hx + ux * t / 16 - frac(nx, half * 16, len) + off_x);
        p[n++] = (int16_t)(hy + uy * t / 16 - frac(ny, half * 16, len) + off_y);
    }
    zxv_gfx_poly(p, n / 2, col);
}

static void part_torso(const body_t *b, const int *j, int c)
{
    if (c < 0) {
        torso_shape(b, j, 1, 0, 0);
        return;
    }
    torso_shape(b, j, 0, G_TOP2, 0);                    /* en sombra... */
    torso_shape(b, j, 0, G_TOP, 1);                     /* ... y la mitad de delante, a la luz */
    /* El pantalón hasta la cintura y el cinturón. */
    int bx = j[J_HX], by = j[J_HY];
    step(&bx, &by, j[J_TOR], 2);
    quad(j[J_HX], j[J_HY], b->whip, bx, by, b->whip, G_LEGS);
    int x0 = bx, y0 = by;
    step(&x0, &y0, j[J_TOR], 1);
    quad(bx, by, b->whip, x0, y0, b->whip, G_BELT);
    /* El cuello. */
    int nx = j[J_NX], ny = j[J_NY];
    step(&nx, &ny, j[J_TOR], 3);
    seg(j[J_NX], j[J_NY], nx, ny, 4, G_SKIN);
}

/* Las articulaciones de una pose. */
static void joints(const body_t *b, const pose_t *p, int *j)
{
    int hx = AX, hy;
    if (p->hip) {
        hy = AY - p->hip;
    } else {                            /* el pie más bajo, en el suelo */
        int low = 0;
        for (int k = 0; k < 2; k++) {
            int x = 0, y = 0;
            step(&x, &y, k ? p->ft : p->bt, b->thigh);
            step(&x, &y, k ? p->fs : p->bs, b->shin);
            if (y > low)
                low = y;
        }
        hy = AY - low - 1;
    }
    j[J_HX] = hx;
    j[J_HY] = hy;
    j[J_TOR] = p->tor;
    j[J_NX] = hx, j[J_NY] = hy;
    step(&j[J_NX], &j[J_NY], p->tor, b->torso);
    j[J_SX] = hx, j[J_SY] = hy;
    step(&j[J_SX], &j[J_SY], p->tor, b->torso - 2);
    j[J_BEX] = j[J_SX], j[J_BEY] = j[J_SY];
    step(&j[J_BEX], &j[J_BEY], p->bu, b->uarm);
    j[J_BHX] = j[J_BEX], j[J_BHY] = j[J_BEY];
    step(&j[J_BHX], &j[J_BHY], p->bf, b->farm);
    j[J_FEX] = j[J_SX], j[J_FEY] = j[J_SY];
    step(&j[J_FEX], &j[J_FEY], p->fu, b->uarm);
    j[J_FHX] = j[J_FEX], j[J_FHY] = j[J_FEY];
    step(&j[J_FHX], &j[J_FHY], p->ff, b->farm);
    j[J_BKX] = hx - 1, j[J_BKY] = hy;
    step(&j[J_BKX], &j[J_BKY], p->bt, b->thigh);
    j[J_BAX] = j[J_BKX], j[J_BAY] = j[J_BKY];
    step(&j[J_BAX], &j[J_BAY], p->bs, b->shin);
    j[J_FKX] = hx + 1, j[J_FKY] = hy;
    step(&j[J_FKX], &j[J_FKY], p->ft, b->thigh);
    j[J_FAX] = j[J_FKX], j[J_FAY] = j[J_FKY];
    step(&j[J_FAX], &j[J_FAY], p->fs, b->shin);
    j[J_BA] = p->bs;
    j[J_FA] = p->fs;
}

static const int8_t around[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };

static void make_body(int bi, int pi)
{
    const body_t *b = &body_defs[bi];
    const pose_t *p = &pose_defs[pi];
    int j[JOINTS];
    joints(b, p, j);
    canvas(CW, CH);
    /* De atrás adelante: brazo de atrás, piernas, tronco, brazo de delante;
     * cada parte con su contorno (dibujada en negro cuatro veces, movida). */
    for (int part = 0; part < 5; part++)
        for (int pass = 0; pass < 5; pass++) {
            int c = pass < 4 ? -1 : 1;
            off_x = pass < 4 ? around[pass][0] : 0;
            off_y = pass < 4 ? around[pass][1] : 0;
            switch (part) {
            case 0: part_arm(b, j, 0, c); break;
            case 1: part_leg(b, j, 0, c); break;
            case 2: part_leg(b, j, 1, c); break;
            case 3: part_torso(b, j, c); break;
            default: part_arm(b, j, 1, c); break;
            }
        }
    off_x = off_y = 0;
    frame_t *f = &frames[bi][pi];
    int x0, y0, w, h;
    canvas_bounds(&x0, &y0, &w, &h);
    f->ox = (int8_t)(x0 - AX);
    f->oy = (int8_t)(y0 - AY);
    int hx = j[J_HX], hy = j[J_HY];     /* la cabeza, encima del cuello */
    step(&hx, &hy, p->tor, b->torso + 5 + bi);
    f->hx = (int8_t)(hx - AX);
    f->hy = (int8_t)(hy - AY);
    f->kx = (int8_t)(j[J_FHX] - AX);
    f->ky = (int8_t)(j[J_FHY] - AY);
    f->ka = (uint8_t)(p->ff & 63);
    f->lying = p->tor >= 42;
    f->s = canvas_sprite(x0, y0, w, h);
}

/* --- Las cabezas ------------------------------------------------------------------- */

/* Un contorno negro alrededor de lo dibujado en el lienzo. */
static void outline(int w, int h)
{
    static uint8_t mark[16 * 16];
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            mark[y * w + x] = 0;
            if (canvas_get(x, y) != ZXV_TRANSPARENT)
                continue;
            for (int k = 0; k < 4; k++) {
                int c = canvas_get(x + around[k][0], y + around[k][1]);
                if (c != ZXV_TRANSPARENT && c != 0)
                    mark[y * w + x] = 1;
            }
        }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (mark[y * w + x])
                canvas_set(x, y, 0);
}

/* Las cabezas, dibujadas píxel a píxel (16 x 16, mirando a la derecha, el
 * centro en (8, 8)): la cara de perfil con su oreja, el ojo, la ceja, la nariz,
 * la boca y la barbilla, y encima lo de cada personaje. s piel, h pelo, e y x
 * lo de la cabeza (sus dos colores), w blanco, k negro; . nada. */
static const char face[16][17] = {
    "................",
    "................",
    "......ssss......",
    "....ssssssss....",
    "...ssssssssss...",
    "...ssssssssss...",
    "...sssssskkks...",
    "...sksssswkss...",
    "...skssssssssss.",
    "...sssssssssss..",
    "....ssssssskss..",
    ".....sssssssss..",
    "......sssssss...",
    ".......ssss.....",
    "................",
    "................",
};

static const char *const head_art[HEADS][16] = {
    [HEAD_HERO] = {                                     /* pelo corto y la cinta */
        "................", "................", "......hhhh......", "....hhhhhhhh....",
        "...hhhhhhhhhh...", ".ee.eeeeeeeeee..", "xxxhh...........", "ee.hh...........",
        "...h............", "...h............", 0, 0, 0, 0, 0, 0 },
    [HEAD_PUNK] = {                                     /* la cresta y el pendiente */
        "......h.h.......", ".....hhhhh......", "......hhhh......", ".....hhhhh......",
        "................", "................", "................", "................",
        "................", "....x...........", 0, 0, 0, 0, 0, 0 },
    [HEAD_CAP] = {                                      /* la gorra, con la visera */
        "................", "................", ".....eeeee......", "....eeeeeeee....",
        "...eeeeeeeeee...", "...eeeeeeexxxxx.", "...hh...........", "...hh...........",
        "...h............", 0, 0, 0, 0, 0, 0, 0 },
    [HEAD_BALD] = {                                     /* calvo, gafas de sol y barba */
        "................", "................", "................", ".....ww.........",
        "................", "................", "................", "........kkkkk...",
        "........kwk.....", "...........hhh..", "....hhhhhhh.hh..", ".....hhhhhhhh...",
        "......hhhhhh....", ".......hhh......", 0, 0 },
    [HEAD_BANDANA] = {                                  /* el pañuelo con el nudo, y barba */
        "................", "................", "......eeee......", "....eeeeeeee....",
        "...eeeeeeeeee...", "..exeeeeeeeee...", ".ee.............", "ee..............",
        "................", "..........hhh...", "....hhhhhhhkhh..", ".....hhhhhhhh...",
        "......hhhhhh....", ".......hhh......", 0, 0 },
    [HEAD_LONG] = {                                     /* la melena y las gafas */
        "................", "................", "......hhhh......", "....hhhhhhhh....",
        "...hhhhhhhhhh...", "..hhhhhhh.......", "..hhh...........", "..hhh...kkkkk...",
        "..hhh...kwk.....", "..hhh...........", "..hhh...........", "..hhhh..........",
        "...hh...........", "...h............", 0, 0 },
    [HEAD_BOSS] = {                                     /* engominado, con canas, y bigote */
        "................", "................", "......hhhh......", "....heeehhhh....",
        "...hhhhhhhhhh...", "...hhhhh........", "...hh...........", "...hh...........",
        "...h............", "..........hhh...", 0, 0, 0, 0, 0, 0 },
};

static int head_colour(char ch)
{
    switch (ch) {
    case 's': return G_SKIN;
    case 'h': return G_HAIR;
    case 'e': return G_EXTRA;
    case 'x': return G_EXTRA2;
    case 'w': return G_WHITE;
    case 'k': return G_LINE;
    default: return ZXV_TRANSPARENT;
    }
}

static void make_head(int style)
{
    static uint8_t keep[16 * 16];
    canvas(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int c = head_colour(face[y][x]);
            const char *row = head_art[style][y];
            if (row && head_colour(row[x]) != ZXV_TRANSPARENT)
                c = head_colour(row[x]);
            if (c != ZXV_TRANSPARENT)
                canvas_set(x, y, c);
        }
    outline(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            keep[y * 16 + x] = (uint8_t)canvas_get(x, y);
    heads[style][0] = canvas_sprite(0, 0, 16, 16);
    /* Tumbada: boca arriba, la coronilla hacia atrás. */
    canvas(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int u = 8 - (y - 8), v = x;         /* (x', y') = (v, -u) desde el centro */
            if (u >= 0 && u < 16 && v >= 0 && v < 16)
                canvas_set(x, y, keep[v * 16 + u]);
        }
    heads[style][1] = canvas_sprite(0, 0, 16, 16);
}

/* --- Lo que se rompe y lo que se come ------------------------------------------------- */

static void make_items(void)
{
    /* A la escala de los luchadores (1,75 m, 50 px: unos 28,6 px por metro). */
    canvas(16, 26);                                     /* el cubo de basura: 0,55 x 0,9 m */
    zxv_gfx_rect(2, 6, 12, 20, 0);                      /* el cuerpo, algo más ancho arriba */
    zxv_gfx_rect(1, 6, 14, 8, 0);
    zxv_gfx_rect(3, 7, 10, 18, 7);
    zxv_gfx_rect(2, 7, 12, 6, 7);
    for (int x = 4; x < 13; x += 2)                     /* las estrías: luz a la izquierda */
        zxv_gfx_rect(x, 8, 1, 16, x < 8 ? 15 : 1);
    zxv_gfx_rect(3, 7, 1, 18, 15);
    zxv_gfx_rect(0, 3, 16, 4, 0);                       /* la tapa y el asa */
    zxv_gfx_rect(1, 4, 14, 2, 7);
    zxv_gfx_rect(1, 4, 6, 1, 15);
    zxv_gfx_rect(5, 0, 6, 3, 0);
    zxv_gfx_rect(6, 1, 4, 1, 7);
    items[PROP_BIN] = canvas_sprite(0, 0, 16, 26);

    canvas(15, 11);                                     /* la caja de fruta: 0,5 x 0,3 m */
    zxv_gfx_rect(0, 3, 15, 8, 0);
    zxv_gfx_rect(1, 4, 13, 6, 6);
    zxv_gfx_rect(1, 4, 13, 1, 14);
    zxv_gfx_rect(1, 7, 13, 1, 0);                       /* las tablas */
    zxv_gfx_rect(7, 4, 1, 6, 0);
    for (int k = 0; k < 4; k++) {                       /* la fruta, asomando */
        zxv_gfx_circle(2 + k * 3 + 1, 2, 2, k & 1 ? 12 : 10, 1);
        canvas_set(2 + k * 3, 1, 15);
    }
    items[PROP_CRATE] = canvas_sprite(0, 0, 15, 11);

    canvas(18, 26);                                     /* el bidón: 0,58 x 0,88 m */
    zxv_gfx_rect(1, 2, 16, 24, 0);
    zxv_gfx_rect(2, 3, 14, 22, 2);
    zxv_gfx_rect(3, 3, 3, 22, 10);                      /* la luz, a la izquierda */
    zxv_gfx_rect(13, 3, 2, 22, 0);                      /* y la sombra, a la derecha */
    for (int y = 9; y <= 17; y += 8) {                  /* los aros */
        zxv_gfx_rect(1, y, 16, 1, 0);
        zxv_gfx_rect(2, y - 1, 14, 1, 10);
    }
    zxv_gfx_rect(2, 0, 14, 4, 0);                       /* la tapa, vista un poco desde arriba */
    zxv_gfx_rect(3, 1, 12, 2, 2);
    zxv_gfx_rect(3, 1, 12, 1, 10);
    zxv_gfx_rect(11, 1, 2, 1, 0);                       /* el tapón */
    items[PROP_BARREL] = canvas_sprite(0, 0, 18, 26);

    canvas(8, 8);                                       /* la manzana */
    zxv_gfx_circle(4, 4, 3, 10, 1);
    zxv_gfx_rect(4, 0, 1, 2, 4);
    zxv_gfx_rect(5, 0, 2, 1, 12);
    zxv_gfx_rect(2, 3, 1, 1, 15);
    outline(8, 8);
    items[FOOD_APPLE] = canvas_sprite(0, 0, 8, 8);

    canvas(16, 8);                                      /* el bocadillo */
    zxv_gfx_circle(4, 4, 3, 6, 1);
    zxv_gfx_circle(11, 4, 3, 6, 1);
    zxv_gfx_rect(4, 1, 8, 7, 6);
    zxv_gfx_rect(2, 4, 12, 1, 12);
    zxv_gfx_rect(3, 5, 10, 1, 10);
    zxv_gfx_rect(5, 2, 6, 1, 14);
    outline(16, 8);
    items[FOOD_BREAD] = canvas_sprite(0, 0, 16, 8);

    canvas(16, 10);                                     /* el pollo asado */
    zxv_gfx_circle(7, 5, 4, 6, 1);
    zxv_gfx_circle(5, 6, 3, 6, 1);
    zxv_gfx_rect(9, 2, 5, 2, 15);
    zxv_gfx_rect(13, 1, 2, 2, 15);
    zxv_gfx_rect(5, 3, 3, 1, 14);
    outline(16, 10);
    items[FOOD_CHICKEN] = canvas_sprite(0, 0, 16, 10);
}

void art_init(void)
{
    for (int b = 0; b < BODIES; b++)
        for (int p = 0; p < POSES; p++)
            make_body(b, p);
    for (int h = 0; h < HEADS; h++)
        make_head(h);
    make_items();
}

/* --- Los decorados ------------------------------------------------------------------- */


static uint32_t far_mem[256 * SKY_H / 8];
static uint32_t floor_mem[FLOOR_BYTES / 4];
static uint32_t floor_k[FLOOR_H];      /* la escala de cada línea del suelo, 16.16 */
static const floor_joint *fjoints;      /* las juntas hacia el fondo de la fase */
static int nfjoints;
/* Las fachadas de la fase: sus tiles de 8 x 8 y su mapa, del banco
 * fachadasN (dev/sprites3d/street_facades.py; el mayor, el de la calle, unos
 * 42 KB). */
#define FAC_STORE   43008
static uint32_t fac_store[FAC_STORE / 4];
static zxv_tilemap fac_map;
static zxv_bitmap far_bmp, floor_bmp;
static int mid_colour;


static void bmp_init(zxv_bitmap *b, uint32_t *mem, int w, int h)
{
    b->pix = (uint8_t *)mem;
    b->stride = (uint16_t)(w / 2);
    b->w = (uint16_t)w;
    b->h = (uint16_t)h;
    for (int i = 0; i < w * h / 8; i++)
        mem[i] = 0x88888888u;
}

static zxv_bitmap *cur;

static void use(zxv_bitmap *b)
{
    cur = b;
    zxv_gfx_target(b);
    zxv_gfx_clip(0, 0, b->w, b->h);
}

static void px(int x, int y, int c)
{
    if ((unsigned)x >= cur->w || (unsigned)y >= cur->h)
        return;
    uint8_t *p = cur->pix + y * cur->stride + (x >> 1);
    *p = x & 1 ? (uint8_t)((*p & 0x0F) | c << 4) : (uint8_t)((*p & 0xF0) | c);
}

/* Un rectángulo a cuadros de dos colores (los tonos intermedios). */
static void dither(int x, int y, int w, int h, int a, int b)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            px(x + i, y + j, ((x + i + y + j) & 1) ? a : b);
}

static void rect(int x, int y, int w, int h, int c) { zxv_gfx_rect(x, y, w, h, c); }

/* El cielo: franjas de color, con un paso a cuadros entre una y otra. */
static void sky_bands(const uint8_t *c, int n, int h)
{
    int bh = h / n;
    for (int i = 0; i < n; i++) {
        rect(0, i * bh, 256, bh, c[i]);
        if (i)
            dither(0, i * bh - 1, 256, 2, c[i], c[i - 1]);
    }
    if (n * bh < h)
        rect(0, n * bh, 256, h - n * bh, c[n - 1]);
}

/* Siluetas de edificios lejanos con ventanas encendidas. */
static void skyline(int base, int lo, int hi, int col, int lit, int density)
{
    int x = 0;
    while (x < 256) {
        int w = 14 + (int)(rnd() % 20), h = lo + (int)(rnd() % (hi - lo));
        if (x + w > 256)
            w = 256 - x;
        rect(x, base - h, w, h + 40, col);
        if (rnd() % 3 == 0)
            rect(x + w / 2 - 1, base - h - 6, 1, 6, col);   /* una antena */
        for (int wy = base - h + 3; wy < SKY_H - 1; wy += 4)
            for (int wx = x + 2; wx < x + w - 2; wx += 3)
                if ((int)(rnd() % 100) < density)
                    px(wx, wy, lit);
        x += w;
    }
}

/* Unas pintadas: trazos de colores vivos. */
/* Fase 1, la calle de noche. */
static void scene_street(void)
{
    static const uint8_t sky[] = { 0, 1, 1 };
    video_border(sky[0]);               /* el borde, el de arriba del cielo */
    use(&far_bmp);
    sky_bands(sky, 3, SKY_H);
    for (int k = 0; k < 40; k++)
        px((int)(rnd() % 256), (int)(rnd() % 30), k & 3 ? 7 : 15);
    zxv_gfx_circle(200, 12, 7, 15, 1);
    zxv_gfx_circle(203, 10, 6, 1, 1);
    skyline(SKY_H - 2, 18, 44, 0, 6, 25);
    mid_colour = 0;

    /* Las fachadas: la calle entera, renderizada en el PC (el banco
     * fachadas1, de dev/sprites3d/street_facades.py); la carga scenery_make. */

}

/* Fase 2, el mercado de día. */
static void scene_market(void)
{
    static const uint8_t sky[] = { 5, 13, 13 };
    video_border(sky[0]);               /* el borde, el de arriba del cielo */
    use(&far_bmp);
    sky_bands(sky, 3, SKY_H);
    for (int k = 0; k < 4; k++) {                       /* las nubes */
        int x = 20 + k * 64 + (int)(rnd() % 20), y = 6 + (int)(rnd() % 12);
        zxv_gfx_circle(x, y, 5, 15, 1);
        zxv_gfx_circle(x + 7, y - 2, 6, 15, 1);
        zxv_gfx_circle(x + 15, y, 5, 15, 1);
        rect(x, y, 16, 5, 15);
    }
    int x = 0;                                          /* los tejados de lejos */
    while (x < 256) {
        int w = 20 + (int)(rnd() % 24), h = 14 + (int)(rnd() % 18);
        rect(x, SKY_H - h, w, h, 6);
        int16_t roof[6] = { (int16_t)(x - 2), (int16_t)(SKY_H - h), (int16_t)(x + w / 2), (int16_t)(SKY_H - h - 8),
                            (int16_t)(x + w + 2), (int16_t)(SKY_H - h) };
        zxv_gfx_tri(roof, 2);
        for (int wx = x + 4; wx < x + w - 4; wx += 7)
            rect(wx, SKY_H - h + 4, 3, 4, 1);
        x += w + 2;
    }
    rect(150, 6, 14, SKY_H, 7);                         /* el campanario */
    int16_t spire[6] = { 148, 6, 157, -6, 166, 6 };
    zxv_gfx_tri(spire, 2);
    zxv_gfx_circle(157, 16, 4, 15, 1);
    zxv_gfx_line(157, 16, 157, 13, 0);
    zxv_gfx_line(157, 16, 159, 16, 0);
    rect(154, 26, 6, 10, 0);
    mid_colour = 6;


}

/* Fase 3, las azoteas al atardecer. */
static void scene_roofs(void)
{
    static const uint8_t sky[] = { 1, 3, 11, 10, 14 };
    video_border(sky[0]);               /* el borde, el de arriba del cielo */
    use(&far_bmp);
    sky_bands(sky, 5, SKY_H);
    zxv_gfx_circle(64, SKY_H - 6, 14, 14, 1);
    zxv_gfx_circle(64, SKY_H - 6, 11, 15, 1);
    skyline(SKY_H, 8, 40, 1, 14, 18);
    mid_colour = 1;


}

void scenery_make(int stage)
{
    uint32_t seed = rng_state;
    rng_state = 1234u + (uint32_t)stage * 77u;          /* el mismo barrio cada vez */
    bmp_init(&far_bmp, far_mem, 256, SKY_H);
    floor_bmp.pix = (uint8_t *)floor_mem;  /* el suelo de la fase, ya en perspectiva */
    floor_bmp.stride = FLOOR_WB / 2;
    floor_bmp.w = FLOOR_WB;
    floor_bmp.h = FLOOR_H;
    int fs = stage < FLOOR_STAGES ? stage : FLOOR_STAGES - 1;
    zxv_inflate(floor_data[fs], floor_size[fs], floor_mem, FLOOR_BYTES);
    fjoints = floor_joints[fs];
    nfjoints = floor_njoints[fs];
    for (int r = 0; r < FLOOR_H; r++)
        floor_k[r] = ((uint32_t)(FLOOR_Y + r - FLOOR_YH) << 16) / (uint32_t)(FLOOR_Y - FLOOR_YH);
    switch (stage) {
    case 0:
        scene_street();
        break;
    case 1:
        scene_market();
        break;
    default:
        scene_roofs();
        break;
    }
    /* Las fachadas: tiles de 8 x 8 y su mapa (ver street_facades.py). */
    char bank[] = "fachadas1";
    bank[8] = (char)('1' + (stage < 2 ? stage : 2));
    int n = zxv_bank_load(bank, fac_store, sizeof fac_store);
    const uint16_t *hd = (const uint16_t *)fac_store;
    if (n < 8 || 8 + (int)hd[0] * 32 + (int)hd[1] * hd[2] * 2 > n)
        zxv_report_error(n < 0 ? n : ZXV_E_FORMAT, lang ? "Cannot load the stage's facades"
                                                       : "No se pueden cargar las fachadas de la fase");
    fac_map.tiles = (const uint8_t *)fac_store + 8;
    fac_map.cells = (const uint16_t *)(fac_map.tiles + (uint32_t)hd[0] * 32u);
    fac_map.w = hd[1];
    fac_map.h = hd[2];
    fac_map.size = 8;
    fac_map.flags = 0;
    zxv_gfx_target(0);
    zxv_gfx_clip(0, 0, W, H);
    rng_state = seed;
}

void scenery_draw(int cam)
{
    int off = (cam / 4) & 255;
    zxv_gfx_blit(&far_bmp, off, 0, 256 - off, SKY_H, 0, SKY_Y, 0);
    if (off)
        zxv_gfx_blit(&far_bmp, 0, 0, off, SKY_H, 256 - off, SKY_Y, 0);
    zxv_gfx_rect(0, SKY_Y + SKY_H, W, FLOOR_Y - SKY_Y - SKY_H, mid_colour);
    zxv_gfx_clip(0, HUD_H, W, FLOOR_Y);
    zxv_map_draw(&fac_map, cam, 0, 0, HUD_H, W, FLOOR_Y - HUD_H, ZXV_MAP_ALL);
    zxv_gfx_clip(0, 0, W, H);
    /* El suelo: cada línea, desde la columna (cam · k) mod (periodo · k). */
    for (int r = 0; r < FLOOR_H; r++) {
        uint32_t k = floor_k[r], p = FLOOR_PERIOD * k;
        uint32_t o = (uint32_t)cam * k % p;
        zxv_gfx_blit(&floor_bmp, (int)((o + 0x8000u) >> 16), r, W, 1, 0, FLOOR_Y + r, 0);
    }
    /* Las juntas hacia el fondo, proyectadas: rectas, sin el redondeo de cada
     * línea del rowscroll. */
    for (int i = 0; i < nfjoints; i++) {
        const floor_joint *j = &fjoints[i];
        int step = j->step, lo = cam + W / 2 - world_half(j->y0) - step;
        int hi = cam + W / 2 + world_half(j->y0) + step;
        int m = (lo - j->off) % step;
        for (int wx = lo - (m < 0 ? m + step : m); wx <= hi; wx += step)
            zxv_gfx_line(screen_x(wx, j->y0), j->y0, screen_x(wx, j->y1), j->y1, j->c);
    }
}

static uint32_t k_at(int y)
{
    int r = y - FLOOR_Y;
    return floor_k[r < 0 ? 0 : r >= FLOOR_H ? FLOOR_H - 1 : r];
}

int screen_x(int wx, int y)
{
    int32_t d = wx - cam - W / 2;
    return W / 2 + (int)((d * (int32_t)k_at(y) + 0x8000) >> 16);
}

int world_half(int y)
{
    return (int)(((uint32_t)(W / 2) << 16) / k_at(y));
}
