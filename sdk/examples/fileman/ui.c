/*
 * ui.c - La pantalla y la entrada del gestor de ficheros: texto del sistema
 * en cualquiera de los dos modos (64 x 48 casillas en el 1, 32 x 24 en el
 * 0), como el Cargador; y el teclado, el mando y el ratón convertidos en lo
 * mismo (event). El ratón no tiene puntero: lo que señala es la línea que
 * queda resaltada.
 */
#include "fileman.h"

#define KEY_ESC     0x1B
#define KEY_ENTER   0x0D
#define KEY_TAB     0x09
#define KEY_BS      0x08
#define KEY_UP      (ZXV_KEY_SPECIAL | 0x52)
#define KEY_DOWN    (ZXV_KEY_SPECIAL | 0x51)
#define KEY_LEFT    (ZXV_KEY_SPECIAL | 0x50)
#define KEY_RIGHT   (ZXV_KEY_SPECIAL | 0x4F)
#define KEY_PGUP    (ZXV_KEY_SPECIAL | 0x4B)
#define KEY_PGDN    (ZXV_KEY_SPECIAL | 0x4E)
#define KEY_HOME    (ZXV_KEY_SPECIAL | 0x4A)
#define KEY_END     (ZXV_KEY_SPECIAL | 0x4D)
#define KEY_DEL     (ZXV_KEY_SPECIAL | 0x4C)
#define KEY_F3      (ZXV_KEY_SPECIAL | 0x3C)

/* Los colores, los de la ROM (fsedit.c): el fondo, blanco; los recuadros, en
 * blanco brillante; la línea elegida, en cian; las barras, en negro. Lo que no
 * se puede elegir, en gris: el 8, que es otro negro, cambiado en la paleta. */
enum { INK = 0, PAPER = 7, BOX = UI_BOX, SEL = 13, BAR = 0, BARINK = 15, OFF = 8 };
#define STRIPE_COLS 5                   /* las franjas ocupan 39 píxeles */

int ui_dev = DEV_KEYS;
int ui_mode = 1, ui_cols = 64, ui_rows = 48;

static zxv_mouse mouse;
static int mouse_col = -1, mouse_row = -1;
static uint8_t mouse_btn;
static uint32_t joy_prev;
static int joy_rep;

/* --- Las cadenas ------------------------------------------------------------ */

int s_len(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

char *s_cat(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

int s_ieq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (lower(*a) != lower(*b))
            return 0;
    return !*a && !*b;
}

int s_iprefix(const char *s, const char *prefix)
{
    for (; *prefix; s++, prefix++)
        if (lower(*s) != lower(*prefix))
            return 0;
    return 1;
}

char *s_num(char *p, uint32_t v)
{
    char t[10];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = t[--n];
    *p = 0;
    return p;
}

/* Lo que ocupa, en cinco letras como mucho: «999», «12K», «3,4M», «120M». */
void s_size(char *p, uint32_t bytes)
{
    if (bytes < 1000) {
        s_num(p, bytes);
    } else if (bytes < 1000u * 1024u) {
        p = s_num(p, (bytes + 512) / 1024 ? (bytes + 512) / 1024 : 1);
        s_cat(p, "K");
    } else {
        uint32_t tenths = (uint32_t)(((uint64_t)bytes * 10 + 524288) / 1048576);
        p = s_num(p, tenths / 10);
        if (tenths < 100) {
            *p++ = es ? ',' : '.';
            *p++ = (char)('0' + tenths % 10);
        }
        s_cat(p, "M");
    }
}

/* --- Las rutas -------------------------------------------------------------- */

int path_join(char *out, const char *dir, const char *name)
{
    int n = s_len(dir), m = s_len(name);
    int slash = n && dir[n - 1] != '/';
    if (n + slash + m >= PATH_LEN)
        return 0;
    char *p = s_cat(out, dir);
    if (slash)
        *p++ = '/';
    s_cat(p, name);
    return 1;
}

void path_up(char *path, char *last)
{
    int n = s_len(path), i = n;
    while (i > 0 && path[i - 1] != '/')
        i--;
    if (last)
        s_cat(last, path + i);
    if (i == n) {                       /* acaba en /: la raíz de una unidad */
        if (last) {                     /* su nombre, sin la barra */
            char *e = s_cat(last, path);
            if (e > last)
                e[-1] = 0;
        }
        path[0] = 0;
        return;
    }
    /* "SD:/a": la raíz se queda con su barra; "SD:/a/b": sin ella. */
    if (i >= 2 && path[i - 2] == ':')
        path[i] = 0;
    else
        path[i - 1] = 0;
}

int path_readonly(const char *path)
{
    return s_iprefix(path, "ROM:");
}

int path_same_drive(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) {
        if (lower(*a) != lower(*b))
            return 0;
        if (*a == ':')
            return 1;
    }
    return 0;
}

/* --- La pantalla ------------------------------------------------------------ */

void ui_at(int col, int row, int ink, int paper, const char *s)
{
    zxv_text_colors(ink, paper);
    zxv_text_at(col, row);
    zxv_print_str(s);
}

/* Una letra de UTF-8 empieza en un byte que no es 10xxxxxx. */
static int starts(char c)
{
    return ((unsigned char)c & 0xC0) != 0x80;
}

static int letters(const char *s)
{
    int n = 0;
    for (; *s; s++)
        n += starts(*s);
    return n;
}

void ui_field(int col, int row, int w, int ink, int paper, const char *s)
{
    char buf[MAXCOLS * 4 + 1];
    int i = 0, n = 0;
    while (s[i] && i < (int)sizeof buf - 5) {
        if (starts(s[i])) {
            if (n == w)
                break;
            n++;
        }
        buf[i] = s[i];
        i++;
    }
    for (; n < w; n++)
        buf[i++] = ' ';
    buf[i] = 0;
    ui_at(col, row, ink, paper, buf);
}

/* Las cinco casillas del final de una barra, con las franjas inclinadas. Van
 * píxel a píxel: así no parpadean, y se puede pintar la última casilla de la
 * pantalla, que con texto la subiría en una ROM anterior a la 1.4.0. */
static void stripes(int col, int row)
{
    static const uint8_t colours[4] = { 10, 14, 12, 13 };       /* rojo, amarillo, verde y cian */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < STRIPE_COLS * 8; x++) {
            int s = x - (7 - y);
            zxv_plot(col * 8 + x, row * 8 + y, s >= 0 && s < 32 ? colours[s >> 3] : BAR);
        }
}

void ui_bar(const char *left, const char *right)
{
    int w = COLS - STRIPE_COLS, l = letters(left), r = letters(right);
    ui_field(0, ROWS - 1, w, BARINK, BAR, "");
    if (l + 1 + (r ? r + 2 : 0) <= w)
        ui_at(1, ROWS - 1, BARINK, BAR, left);
    if (r)
        ui_at(w - 1 - r, ROWS - 1, BARINK, BAR, right);
    stripes(w, ROWS - 1);
}

void ui_help(const char *s)
{
    ui_field(1, ROWS - 2, COLS - 2, INK, PAPER, s);
}

/* El 8 vuelve a ser negro para el BASIC: la ROM repone la paleta al lanzar un
 * programa, pero no cuando acaba. */
void ui_end(void)
{
    ((volatile uint16_t *)(uintptr_t)ZXV_PALETTE(0))[OFF] = ZXV_STD_RGB565(OFF);
}

void ui_set_mode(int mode)
{
    ui_mode = mode ? 1 : 0;
    ui_cols = ui_mode ? 64 : 32;
    ui_rows = ui_mode ? 48 : 24;
    zxv_set_mode(ui_mode);
    ((volatile uint16_t *)(uintptr_t)ZXV_PALETTE(0))[OFF] = ZXV_RGB(144, 144, 144);
    zxv_cls(PAPER);
    mouse_col = mouse_row = -1;         /* la casilla del ratón, otra vez */
}

void ui_init(void)
{
    ui_set_mode(1);
    zxv_mouse_init(&mouse, 128, 96);
    joy_prev = 0xFFFF;                  /* lo que ya esté pulsado al entrar no cuenta */
    zxv_input_ctrl_key();               /* lo que ya esté pulsado no cuenta */
    while (zxv_key_get() >= 0)
        ;
}

/* --- La entrada ------------------------------------------------------------- */

static uint32_t pads(void)
{
    uint32_t all = 0;
    for (int n = 0; n < 4; n++) {
        uint32_t j = zxv_joy_read(n);
        if (j & ZXV_JOY_CONNECTED)
            all |= j & 0x0FFFu;
    }
    return all;
}

static int key_event(int k, event *e)
{
    switch (k) {
    case KEY_UP: e->type = EV_UP; return 1;
    case KEY_DOWN: e->type = EV_DOWN; return 1;
    case KEY_LEFT: e->type = EV_LEFT; return 1;
    case KEY_RIGHT: e->type = EV_RIGHT; return 1;
    case KEY_PGUP: e->type = EV_PGUP; return 1;
    case KEY_PGDN: e->type = EV_PGDN; return 1;
    case KEY_HOME: e->type = EV_HOME; return 1;
    case KEY_END: e->type = EV_END; return 1;
    case KEY_ENTER: e->type = EV_OK; return 1;
    case KEY_ESC: e->type = EV_BACK; return 1;
    case KEY_TAB: e->type = EV_MENU; return 1;
    case KEY_BS: e->type = EV_BS; return 1;
    case KEY_DEL: e->type = EV_DEL; return 1;
    case KEY_F3: e->type = EV_CTRL; e->ch = 'n'; return 1;
    }
    if (k >= 32 && k < 127) {
        e->type = EV_CHAR;
        e->ch = k;
        return 1;
    }
    if (k >= 0xA0 && k < (int)ZXV_KEY_SPECIAL) {     /* á, ñ, ¿, €: para el editor */
        e->type = EV_WIDE;
        e->ch = k;
        return 1;
    }
    return 0;
}

void ui_event(event *e)
{
    e->type = EV_NONE;
    e->ch = 0;
    e->col = e->row = -1;
    zxv_wait_vblank();
    uint32_t j = pads();
    int k = zxv_key_get();
    /* Ctrl con una letra no llega por la cola de teclas (con Ctrl, la tecla
     * no da texto): la da zxv_input_ctrl_key, una vez por frame (D287). */
    int letter = zxv_input_ctrl_key(), mods = zxv_input_mods();
    /* Las Mayúsculas y Ctrl se leen después de esperar a la imagen, con la
     * tecla: antes, serían los de la tecla anterior. */
    e->shift = (mods & ZXV_MOD_SHIFT) != 0;
    e->ctrl = (mods & ZXV_MOD_CTRL) != 0;
    if (letter) {
        ui_dev = DEV_KEYS;
        e->type = EV_CTRL;
        e->ch = letter;
        return;
    }
    /* Con el mando hecho teclas (JOY, en el BASIC), las cifras que escribe
     * la cruceta no cuentan. */
    if (k >= '0' && k <= '9' && (j & 0x1Fu))
        k = -1;
    if (k >= 0 && key_event(k, e)) {
        ui_dev = DEV_KEYS;
        return;
    }
    /* El mando: lo que se acaba de pulsar; la cruceta, repetida si se mantiene. */
    uint32_t press = j & ~joy_prev, dirs = j & 0x0Fu;
    joy_prev = j;
    if (dirs) {
        joy_rep++;
        if (joy_rep > 18 && joy_rep % 3 == 0)
            press |= dirs;
    } else {
        joy_rep = 0;
    }
    if (press) {
        ui_dev = DEV_PAD;
        e->type = press & ZXV_JOY_UP ? EV_UP : press & ZXV_JOY_DOWN ? EV_DOWN
                : press & ZXV_JOY_LEFT ? EV_LEFT : press & ZXV_JOY_RIGHT ? EV_RIGHT
                : press & ZXV_JOY_FIRE1 ? EV_OK
                : press & (ZXV_JOY_FIRE2 | ZXV_JOY_SELECT) ? EV_BACK
                : press & (ZXV_JOY_FIRE3 | ZXV_JOY_START) ? EV_MENU : EV_NONE;
        if (e->type != EV_NONE)
            return;
    }
    /* El ratón: la rueda, los botones y la casilla que señala. */
    uint8_t before = mouse_btn;
    zxv_mouse_update(&mouse, COLS * 8, ROWS * 8);
    mouse_btn = mouse.buttons;
    int col = mouse.x / 8, row = mouse.y / 8;
    e->col = col;
    e->row = row;
    if (mouse.wheel) {
        ui_dev = DEV_MOUSE;
        e->type = mouse.wheel > 0 ? EV_UP : EV_DOWN;
        mouse.wheel += mouse.wheel > 0 ? -1 : 1;
        e->col = e->row = -1;
        return;
    }
    if ((mouse_btn & 1) && !(before & 1)) {
        ui_dev = DEV_MOUSE;
        e->type = EV_CLICK;
        return;
    }
    if ((mouse_btn & 2) && !(before & 2)) {
        ui_dev = DEV_MOUSE;
        e->type = EV_MENU;
        return;
    }
    if (col != mouse_col || row != mouse_row) {
        int first = mouse_col < 0;
        mouse_col = col;
        mouse_row = row;
        if (!first) {
            ui_dev = DEV_MOUSE;
            e->type = EV_HOVER;
        }
    }
}

int ui_cancel(void)
{
    uint32_t j = pads();
    int hit = (j & ~joy_prev & (ZXV_JOY_FIRE2 | ZXV_JOY_SELECT)) != 0;
    joy_prev = j;
    for (int k; (k = zxv_key_get()) >= 0;)
        if (k == KEY_ESC)
            hit = 1;
    return hit;
}

/* --- Los recuadros ---------------------------------------------------------- */

void (*ui_under)(void);
int ui_can_cancel = 1;

/* Lo mide y lo pinta como box_title y box_frame (fsedit.c). */
void ui_box(int x, int y, int w, int body, const char *title)
{
    char t[PATH_LEN + 2];
    int room = w - STRIPE_COLS - 1, l = letters(title);
    *t = ' ';
    s_cat(t + 1, title);
    if (l > room) {                     /* una ruta larga: lo último, con «<» */
        const char *p = title;
        for (int skip = l - room + 1; skip > 0 || !starts(*p); p++)
            if (starts(p[1]))
                skip--;
        t[1] = '<';
        s_cat(t + 2, p);
    }
    ui_field(x, y, w - STRIPE_COLS, BARINK, BAR, t);
    stripes(x + w - STRIPE_COLS, y);
    int x0 = x * 8 - 1, x1 = (x + w) * 8, y1 = (y + 1 + body) * 8 + 1;
    for (int py = y * 8; py <= y1; py++) {
        zxv_plot(x0, py, BAR);
        zxv_plot(x1, py, BAR);
    }
    for (int px = x0 + 1; px < x1; px++) {
        zxv_plot(px, y1 - 1, BOX);      /* un píxel de margen debajo de la última fila */
        zxv_plot(px, y1, BAR);
    }
}

/* Uno en el centro, con su fondo. Da su esquina. */
static void box(const char *title, int w, int body, int *x, int *y)
{
    *x = (COLS - w) / 2;
    *y = (ROWS - body - 1) / 2;
    for (int r = 1; r <= body; r++)
        ui_field(*x, *y + r, w, INK, BOX, "");
    ui_box(*x, *y, w, body, title);
}

/* Una opción: la fila entera, con el texto una casilla hacia dentro. */
static void option(int x, int row, int w, int ink, int paper, const char *s)
{
    ui_field(x, row, 1, ink, paper, "");
    ui_field(x + 1, row, w - 1, ink, paper, s);
}

int ui_menu(const char *title, const char *const *items, int n, int sel, uint32_t disabled)
{
    int w = 24, x, y;                   /* como el menú EDIT, si caben las opciones */
    for (int i = 0; i < n; i++)
        if (letters(items[i]) + 2 > w)
            w = letters(items[i]) + 2;
    box(title, w, n, &x, &y);
    while (sel < n && (disabled >> sel & 1))
        sel++;
    if (sel >= n)
        sel = 0;
    for (;;) {
        for (int i = 0; i < n; i++) {
            int off = disabled >> i & 1;
            option(x, y + 1 + i, w, off ? OFF : INK, i == sel && !off ? SEL : BOX, items[i]);
        }
        event e;
        do
            ui_event(&e);
        while (e.type == EV_NONE);
        int step = 0;
        switch (e.type) {
        case EV_UP: step = -1; break;
        case EV_DOWN: step = 1; break;
        case EV_OK: return sel;
        case EV_BACK: case EV_MENU: return -1;
        case EV_HOVER: case EV_CLICK:
            if (e.col >= x && e.col < x + w && e.row > y && e.row <= y + n && !(disabled >> (e.row - y - 1) & 1)) {
                sel = e.row - y - 1;
                if (e.type == EV_CLICK)
                    return sel;
            } else if (e.type == EV_CLICK) {
                return -1;              /* un clic fuera: lo cierra */
            }
            break;
        default: break;
        }
        for (int tries = 0; step && tries < n; tries++) {
            sel = (sel + step + n) % n;
            if (!(disabled >> sel & 1))
                break;
        }
    }
}

/* Un texto partido por los espacios en líneas de w letras como mucho (una
 * palabra más larga, cortada): las pinta desde (x, y), si draw, y da
 * cuántas son. */
static int wrapped(int x, int y, int w, const char *s, int draw)
{
    int lines = 0;
    while (s && *s) {
        /* Hasta dónde llega esta línea: el último espacio que cabe. */
        int letters = 0, i = 0, cut = -1;
        for (; s[i]; i++) {
            if (starts(s[i])) {
                if (letters == w)
                    break;
                letters++;
            }
            if (s[i] == ' ')
                cut = i;
        }
        int end = !s[i] ? i : cut > 0 ? cut : i;
        if (draw) {
            char line[MAXCOLS * 4 + 1];
            int k = 0;
            for (; k < end && k < (int)sizeof line - 1; k++)
                line[k] = s[k];
            line[k] = 0;
            ui_field(x, y + lines, w, INK, BOX, line);
        }
        lines++;
        s += end;
        while (*s == ' ')
            s++;
    }
    return lines;
}

/* Lo que miden de ancho las preguntas y el avance: en el modo 0, la lista. */
#define ASK_W   (COLS - 2 < 36 ? COLS - 2 : 36)

int ui_ask(const char *title, const char *l1, const char *l2, const char *const *options, int n)
{
    int w = ASK_W, x, y, sel = 0;
    int n1 = wrapped(0, 0, w - 2, l1, 0), n2 = wrapped(0, 0, w - 2, l2, 0);
    if (ui_under)
        ui_under();
    box(title, w, n1 + n2 + 1 + n, &x, &y);
    wrapped(x + 1, y + 1, w - 2, l1, 1);
    wrapped(x + 1, y + 1 + n1, w - 2, l2, 1);
    int first = y + 2 + n1 + n2;
    for (;;) {
        for (int i = 0; i < n; i++)
            option(x, first + i, w, INK, i == sel ? SEL : BOX, options[i]);
        event e;
        do
            ui_event(&e);
        while (e.type == EV_NONE);
        switch (e.type) {
        case EV_UP: sel = (sel + n - 1) % n; break;
        case EV_DOWN: sel = (sel + 1) % n; break;
        case EV_OK: return sel;
        case EV_BACK: return -1;
        case EV_HOVER: case EV_CLICK:
            if (e.col >= x && e.col < x + w && e.row >= first && e.row < first + n) {
                sel = e.row - first;
                if (e.type == EV_CLICK)
                    return sel;
            }
            break;
        default: break;
        }
    }
}

void ui_message(const char *l1, const char *l2)
{
    const char *ok[1] = { TR("Continue", "Seguir") };
    ui_ask(TR("Notice", "Aviso"), l1, l2, ok, 1);
}

/* El teclado de la pantalla: cuatro filas de trece. La última letra de la
 * tercera fila borra; en la cuarta, aceptar y cancelar. */
static const char *const KEYS[3] = { "abcdefghijklm", "nopqrstuvwxyz", "0123456789-_." };
#define KB_COLS 13

int ui_input(const char *title, char *buf, int max)
{
    int w = 30, x, y;
    int kr = 0, kc = 0;                 /* la tecla elegida: filas 0-2, las letras; la 3, los botones */
    int n = s_len(buf);
    box(title, w, 8, &x, &y);
    int kx = x + 2, ky = y + 4;
    const char *bs = TR("Delete", "Borrar"), *ok = TR("Accept", "Aceptar"), *no = TR("Cancel", "Cancelar");
    for (;;) {
        /* Lo escrito, con el final a la vista y un cursor. */
        char line[MAXCOLS + 1];
        int vis = w - 5, from = n > vis ? n - vis : 0;
        char *p = s_cat(line, buf + from);
        *p++ = '_';
        *p = 0;
        ui_field(x + 2, y + 2, w - 4, INK, PAPER, line);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < KB_COLS; c++) {
                char k[2] = { KEYS[r][c], 0 };
                ui_at(kx + c * 2, ky + r, INK, r == kr && c == kc ? SEL : BOX, k);
            }
        ui_field(kx, ky + 3, 8, INK, kr == 3 && kc == 0 ? SEL : BOX, bs);
        ui_field(kx + 9, ky + 3, 8, INK, kr == 3 && kc == 1 ? SEL : BOX, ok);
        ui_field(kx + 18, ky + 3, 8, INK, kr == 3 && kc == 2 ? SEL : BOX, no);
        event e;
        do
            ui_event(&e);
        while (e.type == EV_NONE);
        int press = 0;
        switch (e.type) {
        case EV_CHAR:
            /* Lo que no puede ir en un nombre, no entra. */
            if (n < max && !(e.ch == '\\' || e.ch == ':' || e.ch == '*' || e.ch == '?' || e.ch == '"' || e.ch == '<' ||
                             e.ch == '>' || e.ch == '|' || e.ch == '/')) {
                buf[n++] = (char)e.ch;
                buf[n] = 0;
            }
            break;
        case EV_BS:
            if (n)
                buf[--n] = 0;
            break;
        case EV_UP: kr = (kr + 3) % 4; break;
        case EV_DOWN: kr = (kr + 1) % 4; break;
        case EV_LEFT: kc--; break;
        case EV_RIGHT: kc++; break;
        case EV_BACK: return 0;
        case EV_OK:
            /* Con el teclado, Enter acepta; con el mando, pulsa la tecla elegida. */
            if (ui_dev == DEV_KEYS)
                return n > 0;
            press = 1;
            break;
        case EV_HOVER: case EV_CLICK:
            if (e.row >= ky && e.row < ky + 3 && e.col >= kx && e.col < kx + KB_COLS * 2) {
                kr = e.row - ky;
                kc = (e.col - kx) / 2;
                press = e.type == EV_CLICK;
            } else if (e.row == ky + 3 && e.col >= kx && e.col < kx + 26) {
                kr = 3;
                kc = (e.col - kx) / 9;
                press = e.type == EV_CLICK;
            }
            break;
        default: break;
        }
        int cols = kr == 3 ? 3 : KB_COLS;
        if (kc < 0)
            kc = cols - 1;
        if (kc >= cols)
            kc = kr == 3 && e.type != EV_RIGHT ? cols - 1 : 0;
        if (press) {
            if (kr < 3) {
                if (n < max) {
                    buf[n++] = KEYS[kr][kc];
                    buf[n] = 0;
                }
            } else if (kc == 0) {
                if (n)
                    buf[--n] = 0;
            } else {
                return kc == 1 && n > 0;
            }
        }
    }
}

void ui_progress(const char *what, const char *name, uint32_t done, uint32_t total)
{
    int w = ASK_W, x = (COLS - w) / 2, y = (ROWS - 6) / 2;
    static const char *last;
    if (last != what || !done) {        /* el recuadro, una vez */
        int bx, by;
        if (ui_under)
            ui_under();
        box(what, w, 5, &bx, &by);
        last = what;
    }
    ui_field(x + 1, y + 1, w - 2, INK, BOX, name);
    int cells = w - 2, fill = total ? (int)((uint64_t)done * (uint32_t)cells / total) : cells;
    if (fill > cells)
        fill = cells;
    ui_field(x + 1, y + 3, fill, INK, 12, "");
    ui_field(x + 1 + fill, y + 3, cells - fill, INK, PAPER, "");
    ui_field(x + 1, y + 5, w - 2, INK, BOX,
             !ui_can_cancel ? "" : ui_dev == DEV_PAD ? TR("Button 2: cancel", "Botón 2: cancelar") : TR("Esc: cancel", "Esc: cancelar"));
}
