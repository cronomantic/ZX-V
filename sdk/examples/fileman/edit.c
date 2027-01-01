/*
 * edit.c - El editor de texto y el visor del gestor de ficheros (D285).
 *
 * El texto va en la página 1 de la memoria de vídeo, entera (96 KB que no
 * gastan RAM de usuario): el gestor solo dibuja y enseña la página 0, en los
 * dos modos, y la ROM, al cambiar de modo o borrar la pantalla, solo toca la
 * página en la que se dibuja (video_set_mode, video_cls). No va en la
 * sección de la VRAM oculta del SDK (ZXV_VRAM1_DATA), que son los 72 KB de
 * detrás de lo que se ve en el modo 0. Lleva un hueco donde está el cursor:
 * escribir y borrar ahí no mueve nada. Las líneas largas siguen en la fila de abajo, como en el
 * editor del BASIC: cada fila de la pantalla tiene COLS posiciones de su
 * línea, y la del final de la línea cuenta (una línea de COLS letras ocupa
 * dos filas).
 *
 * En el texto solo hay \n: los \r\n de un fichero de Windows se quitan al
 * leerlo y se vuelven a poner al guardarlo.
 */
#include "fileman.h"

#define CAP         ZXV_VRAM_PAGE_SIZE
#define TEXT_ROW    0
#define TEXT_ROWS   (ROWS - 2)          /* debajo del texto, la ayuda y la barra, como en el editor del BASIC */
#define MAXROWS     48
#define NONE        0xFFFFFFFFu

/* Los del editor del BASIC (fsedit.c): el cursor parpadea en cian y azul, y lo
 * seleccionado va en amarillo. La casilla del ratón, en verde. */
enum { INK = 0, PAPER = 7, SELP = 6, PTRP = 12, CURP = 13, CURP2 = 9, CURINK2 = 15 };
#define BLINK       19                  /* frames: 16/50 s, como el del Spectrum */

#define text        ((uint8_t *)(uintptr_t)ZXV_VRAM1_BASE)
static uint32_t gs, ge;                 /* el hueco: el cursor está en gs */
static uint32_t mark = NONE;            /* el otro extremo de lo seleccionado */
static uint32_t top;                    /* dónde empieza la primera fila que se ve */
static int want = -1;                   /* la columna que se busca al subir y bajar */
static int modified, crlf, marking;
static int blink = 1, blink_n;          /* el cursor: cian o azul, y los frames que lleva */
static int ptr_col = -1, ptr_row = -1;  /* la casilla del ratón, que no tiene puntero */
static char path[PATH_LEN];

static uint8_t undo[16 * 1024];         /* lo hecho, para deshacerlo: ver push_undo */
static uint32_t undo_n;
static uint8_t clip[16 * 1024];
static uint32_t clip_n;
static char find_text[40];

/* Lo que hay pintado en cada fila, para no volver a pintar lo que no cambia. */
static char shown[MAXROWS][MAXCOLS * 4 + 2];
static int16_t shown_a[MAXROWS][4];
static uint32_t row_at[MAXROWS];        /* dónde empieza cada fila pintada (NONE: no hay) */

/* --- El texto ---------------------------------------------------------------- */

static uint32_t len(void)
{
    return CAP - (ge - gs);
}

static uint8_t at(uint32_t i)
{
    return i < gs ? text[i] : text[i + (ge - gs)];
}

/* Lleva el cursor (el hueco) a pos. */
static void go(uint32_t pos)
{
    while (gs > pos)
        text[--ge] = text[--gs];
    while (gs < pos)
        text[gs++] = text[ge++];
}

static int cont(uint8_t b)
{
    return (b & 0xC0) == 0x80;
}

/* Dónde acaba la letra que empieza en i. Una letra es lo que la ROM pinta
 * en una casilla (utf8_next): un byte de ASCII, o uno de 0x80 para arriba
 * con los bytes de continuación que le tocan (uno, dos o tres), los tenga o
 * no. Así un byte suelto que no es UTF-8 (un UDG de un .bas) es una letra, y
 * las columnas de aquí son las de la pantalla. */
static uint32_t next_cp(uint32_t i)
{
    uint32_t n = len();
    if (i >= n)
        return n;
    uint8_t c = at(i++);
    if (c < 0x80)
        return i;
    int k = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : 3;
    while (k-- > 0 && i < n && cont(at(i)))
        i++;
    return i;
}

/* Dónde empieza la letra que acaba en i: hacia atrás no se sabe, así que
 * se vuelve al último byte de ASCII (que siempre es una letra entera) y se
 * cuenta desde ahí. */
static uint32_t prev_cp(uint32_t i)
{
    if (!i)
        return 0;
    if (at(i - 1) < 0x80)
        return i - 1;
    uint32_t j = i - 1;
    while (j > 0 && at(j - 1) >= 0x80)
        j--;
    for (;;) {
        uint32_t e = next_cp(j);
        if (e >= i)
            return j;
        j = e;
    }
}

/* --- Deshacer ----------------------------------------------------------------
 * Una pila de apuntes: lo borrado (sus bytes) o lo escrito (cuánto), y al
 * final de cada uno su clase, dónde y cuánto (9 bytes). Si no cabe uno más,
 * se olvida todo lo anterior. Lo tecleado seguido es un solo apunte. */

enum { U_INS = 1, U_DEL = 2 };

static void put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (uint8_t)(v >> (i * 8));
}

static uint32_t get32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void push_undo(int kind, uint32_t pos, uint32_t n, const uint8_t *data)
{
    if (kind == U_INS && undo_n >= 9 && undo[undo_n - 9] == U_INS) {
        uint32_t p = get32(&undo[undo_n - 8]), l = get32(&undo[undo_n - 4]);
        if (p + l == pos) {             /* lo tecleado detrás de lo anterior */
            put32(&undo[undo_n - 4], l + n);
            return;
        }
    }
    uint32_t need = 9 + (kind == U_DEL ? n : 0);
    if (undo_n + need > sizeof undo)
        undo_n = 0;                     /* no cabe: se olvida lo anterior */
    if (need > sizeof undo)
        return;                         /* ni solo: esto no se podrá deshacer */
    if (kind == U_DEL)
        for (uint32_t i = 0; i < n; i++)
            undo[undo_n++] = data[i];
    undo[undo_n++] = (uint8_t)kind;
    put32(&undo[undo_n], pos);
    put32(&undo[undo_n + 4], n);
    undo_n += 8;
}

/* --- Escribir y borrar -------------------------------------------------------- */

/* Mete n bytes en el cursor. 0 si no caben. */
static int insert(const uint8_t *s, uint32_t n, int log)
{
    if (ge - gs < n)
        return 0;
    if (log)
        push_undo(U_INS, gs, n, 0);
    for (uint32_t i = 0; i < n; i++)
        text[gs++] = s[i];
    modified = 1;
    return 1;
}

/* Quita los n bytes que empiezan en pos, y deja ahí el cursor. */
static void remove_at(uint32_t pos, uint32_t n, int log)
{
    go(pos);
    if (log)
        push_undo(U_DEL, pos, n, &text[ge]);
    ge += n;
    modified = 1;
}

static int has_sel(void)
{
    return mark != NONE && mark != gs;
}

static void sel_range(uint32_t *a, uint32_t *b)
{
    *a = mark < gs ? mark : gs;
    *b = mark < gs ? gs : mark;
}

static void delete_sel(void)
{
    uint32_t a, b;
    sel_range(&a, &b);
    remove_at(a, b - a, 1);
    mark = NONE;
    marking = 0;
}

static void do_undo(void)
{
    if (undo_n < 9)
        return;
    int kind = undo[undo_n - 9];
    uint32_t pos = get32(&undo[undo_n - 8]), n = get32(&undo[undo_n - 4]);
    undo_n -= 9;
    go(pos);
    if (kind == U_INS) {
        ge += n;
    } else {
        undo_n -= n;
        insert(&undo[undo_n], n, 0);
    }
    mark = NONE;
    marking = 0;
    modified = 1;
}

/* --- Las filas de la pantalla ------------------------------------------------- */

static uint32_t line_start(uint32_t p)
{
    while (p > 0 && at(p - 1) != '\n')
        p--;
    return p;
}

/* Dónde empieza la fila de la pantalla en la que cae p. */
static uint32_t row_start(uint32_t p)
{
    uint32_t i = line_start(p), row = i;
    int n = 0;
    while (i < p) {
        i = next_cp(i);
        if (++n == COLS) {
            n = 0;
            row = i;
        }
    }
    return row;
}

/* La fila que sigue a la que empieza en s, o NONE. */
static uint32_t next_row(uint32_t s)
{
    uint32_t i = s, n = len();
    int k = 0;
    for (;;) {
        if (k == COLS)
            return i;
        if (i >= n)
            return NONE;
        if (at(i) == '\n')
            return i + 1;
        i = next_cp(i);
        k++;
    }
}

static uint32_t prev_row(uint32_t s)
{
    return s ? row_start(prev_cp(s)) : NONE;
}

/* La columna de p en su fila. */
static int col_of(uint32_t p)
{
    int n = 0;
    for (uint32_t i = row_start(p); i < p; i = next_cp(i))
        n++;
    return n;
}

/* La posición de la columna c (o la última que haya) en la fila que empieza en s. */
static uint32_t at_col(uint32_t s, int c)
{
    uint32_t i = s, n = len();
    for (int k = 0; k < c && k < COLS - 1 && i < n && at(i) != '\n'; k++)
        i = next_cp(i);
    return i;
}

/* Deja el cursor a la vista. */
static void keep_visible(void)
{
    uint32_t row = row_start(gs);
    if (row < top) {
        top = row;
        return;
    }
    uint32_t r = top;
    for (int i = 0; i < TEXT_ROWS; i++) {
        if (r == row)
            return;
        r = next_row(r);
        if (r == NONE)
            break;
    }
    /* Más abajo: que quede en la última fila. */
    top = row;
    for (int i = 1; i < TEXT_ROWS; i++) {
        uint32_t p = prev_row(top);
        if (p == NONE)
            break;
        top = p;
    }
}

/* Después de un salto (buscar, ir a una línea, deshacer): la vista, otra vez. */
static void recenter(void)
{
    top = row_start(gs);
    for (int i = 0; i < TEXT_ROWS / 3; i++) {
        uint32_t p = prev_row(top);
        if (p == NONE)
            break;
        top = p;
    }
}

/* --- La pantalla -------------------------------------------------------------- */

static void forget_screen(void)
{
    for (int r = 0; r < MAXROWS; r++) {
        shown[r][0] = 1;                /* nada es igual a esto: se pinta todo */
        shown[r][1] = 0;
    }
}

/* La barra de abajo: el nombre del fichero (con un asterisco si ha cambiado)
 * y state. De un nombre que no quepa, el final, con «<». */
static void bar(const char *file, int changed, const char *state)
{
    char t[PATH_LEN + 4], *p = s_cat(t, changed ? "* " : "");
    for (const char *q = file; *q; q++)
        if (*q == '/')
            file = q + 1;
    int l = s_len(file), room = COLS - 5 - 1 - (int)(p - t) - s_len(state) - 2;
    if (l > room) {
        p = s_cat(p, "<");
        file += l - room + 1;
        while (((unsigned char)*file & 0xC0) == 0x80)   /* una letra entera */
            file++;
    }
    s_cat(p, file);
    ui_bar(t, state);
}

static void draw_bars(void)
{
    uint32_t line = 1;
    for (uint32_t i = 0; i < gs; i++)
        if (at(i) == '\n')
            line++;
    char s[64], *p = s_cat(s, TR("Ln ", "Lín "));
    p = s_num(p, line);
    p = s_cat(p, ", col ");
    uint32_t col = 1;
    for (uint32_t i = line_start(gs); i < gs; i = next_cp(i))
        col++;
    p = s_num(p, col);
    if (ui_mode) {                      /* en el modo 0 no cabe lo que ocupa */
        p = s_cat(p, "   ");
        p = s_num(p, len());
        s_cat(p, " B");
    }
    bar(path, modified, s);
    /* La ayuda; en el modo 0 caben 30 letras. */
    ui_help(marking ? TR("SELECTING: move the cursor", "SELECCIONANDO: mueve el cursor")
            : ui_dev == DEV_PAD ? TR("1 write   2 exit   3 menu", "1 escribir   2 salir   3 menú")
            : ui_dev == DEV_MOUSE ? TR("Click: cursor  Right: menu", "Clic: cursor  Derecho: menú")
            : ui_mode ? TR("Tab: menu   Esc: exit   Ctrl+S: save", "Tab: menú   Esc: salir   Ctrl+S: guardar")
                      : TR("Tab menu  Esc exit  ^S save", "Tab menú Esc salir ^S guardar"));
}

/* Iguales, letra por letra (con las mayúsculas). */
static int same(const char *x, const char *y)
{
    for (; *x && *y; x++, y++)
        if (*x != *y)
            return 0;
    return !*x && !*y;
}

static void draw_text(void)
{
    uint32_t s = top, n = len(), a = 0, b = 0;
    if (has_sel())
        sel_range(&a, &b);
    for (int r = 0; r < TEXT_ROWS; r++) {
        char buf[MAXCOLS * 4 + 2];
        uint16_t off[MAXCOLS + 2];      /* dónde empieza cada columna en buf */
        int cols = 0, bytes = 0, cur = -1, s0 = -1, s1 = -1;
        row_at[r] = s;
        if (s != NONE) {
            uint32_t i = s;
            for (;;) {
                if (i == gs)
                    cur = cols;
                if (cols == COLS || i >= n || at(i) == '\n')
                    break;
                off[cols] = (uint16_t)bytes;
                if (i >= a && i < b) {
                    if (s0 < 0)
                        s0 = cols;
                    s1 = cols + 1;
                }
                uint32_t e = next_cp(i);
                uint8_t c = at(i);
                if (c < 32) {           /* un tabulador u otro código: un hueco */
                    buf[bytes++] = c == '\t' ? ' ' : '.';
                } else {
                    for (uint32_t k = i; k < e; k++)
                        buf[bytes++] = (char)at(k);
                }
                cols++;
                i = e;
            }
            if (cur == COLS)            /* el cursor, al principio de la fila siguiente */
                cur = -1;
            s = next_row(s);
        }
        off[cols] = (uint16_t)bytes;
        buf[bytes] = 0;
        int row = TEXT_ROW + r, ptr = ptr_row == row ? ptr_col : -1;
        if (!same(buf, shown[r]) || shown_a[r][0] != s0 || shown_a[r][1] != s1 || shown_a[r][2] != (cur < 0 ? cur : cur * 2 + blink) ||
            shown_a[r][3] != ptr) {
            /* Entera, y encima lo seleccionado y el cursor. */
            ui_field(0, row, COLS, INK, PAPER, buf);
            if (s0 >= 0) {
                char part[MAXCOLS * 4 + 2];
                int k = 0;
                for (int j = off[s0]; j < off[s1]; j++)
                    part[k++] = buf[j];
                part[k] = 0;
                ui_at(s0, row, INK, SELP, part);
            }
            if (ptr >= 0 && ptr < COLS) {
                char one[8];
                int k = 0;
                if (ptr < cols)
                    for (int j = off[ptr]; j < off[ptr + 1]; j++)
                        one[k++] = buf[j];
                else
                    one[k++] = ' ';
                one[k] = 0;
                ui_at(ptr, row, INK, PTRP, one);
            }
            if (cur >= 0) {
                char one[8];
                int k = 0;
                if (cur < cols)
                    for (int j = off[cur]; j < off[cur + 1]; j++)
                        one[k++] = buf[j];
                else
                    one[k++] = ' ';
                one[k] = 0;
                ui_at(cur, row, blink ? INK : CURINK2, blink ? CURP : CURP2, one);
            }
            int k = 0;
            for (; buf[k]; k++)
                shown[r][k] = buf[k];
            shown[r][k] = 0;
            shown_a[r][0] = (int16_t)s0;
            shown_a[r][1] = (int16_t)s1;
            shown_a[r][2] = (int16_t)(cur < 0 ? cur : cur * 2 + blink);
            shown_a[r][3] = (int16_t)ptr;
        }
    }
}

static void draw(void)
{
    keep_visible();
    draw_text();
    draw_bars();
}

static void redraw_all(void)
{
    zxv_cls(PAPER);
    forget_screen();
    draw();
}

/* --- Leer y guardar ----------------------------------------------------------- */

/* Lee el fichero al texto. 0 si va bien; si no, por qué (un texto). */
static const char *load(void)
{
    zxv_dirent e;
    int r = zxv_file_stat(path, &e);
    if (r < 0)
        return err_text(r);
    if (e.size > CAP)
        return TR("it is too large to edit (96 KB): use View", "es muy grande para editarlo (96 KB): usa Ver");
    int f = zxv_file_open(path, ZXV_O_READ);
    if (f < 0)
        return err_text(f);
    uint32_t n = 0;
    while (n < e.size) {
        r = zxv_file_read(f, text + n, e.size - n);
        if (r <= 0)
            break;
        n += (uint32_t)r;
    }
    zxv_file_close(f);
    if (r < 0)
        return err_text(r);
    /* Fuera los \r de los finales de línea; un cero dice que no es texto. */
    uint32_t w = 0;
    crlf = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (!text[i])
            return TR("it is not text: use View", "no es texto: usa Ver");
        if (text[i] == '\r' && i + 1 < n && text[i + 1] == '\n') {
            crlf = 1;
            continue;
        }
        text[w++] = text[i];
    }
    gs = w;
    ge = CAP;
    go(0);
    return 0;
}

/* Guarda el texto: a un fichero aparte en la misma carpeta (path_tmp: uno
 * nuevo, sin tocar los que haya) y, si ha ido bien, en el sitio del de
 * verdad: si falla a medias, el de antes sigue. */
static int save(void)
{
    if (path_readonly(path)) {
        ui_message(TR("ROM: is read-only.", "ROM: es de solo lectura."), 0);
        return 0;
    }
    char tmp[PATH_LEN];
    int r = path_tmp(tmp, path), f = -1;
    if (r >= 0) {
        f = zxv_file_open(tmp, ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC);
        r = f < 0 ? f : 0;
    }
    if (f >= 0) {
        uint8_t out[512];
        uint32_t n = len(), k = 0;
        for (uint32_t i = 0; i <= n && r >= 0; i++) {
            if (i < n) {
                uint8_t c = at(i);
                if (c == '\n' && crlf)
                    out[k++] = '\r';
                out[k++] = c;
            }
            if (k >= sizeof out - 2 || (i == n && k)) {
                int w = zxv_file_write(f, out, k);
                r = w == (int)k ? 0 : w < 0 ? w : ZXV_E_NOSPC;
                k = 0;
            }
        }
        int c = zxv_file_close(f);
        if (r >= 0 && c < 0)
            r = c;
        if (r >= 0) {
            r = zxv_file_remove(path);
            if (r == ZXV_E_NOENT)
                r = 0;
            if (r >= 0 && (r = zxv_file_rename(tmp, path)) < 0) {
                /* El de antes ya no está y el nuevo no ha cogido su nombre:
                 * el texto está entero en el de paso, y no se borra. */
                char l1[96], dir[PATH_LEN], name[64];
                s_cat(dir, tmp);
                path_up(dir, name);
                s_cat(s_cat(s_cat(l1, TR("Saved, but as ", "Guardado, pero como ")), name), ":");
                ui_message(l1, err_text(r));
                return 0;
            }
        }
        if (r < 0)
            zxv_file_remove(tmp);       /* a medias: el de antes sigue como estaba */
    }
    if (r < 0) {
        ui_message(TR("Cannot save:", "No se puede guardar:"), err_text(r));
        return 0;
    }
    modified = 0;
    return 1;
}

/* --- Las órdenes -------------------------------------------------------------- */

static void type(const uint8_t *s, uint32_t n)
{
    if (has_sel())
        delete_sel();
    if (!insert(s, n, 1))
        ui_message(TR("The file is full (96 KB).", "El fichero está lleno (96 KB)."), 0);
}

static void copy_sel(int cut)
{
    if (!has_sel())
        return;
    uint32_t a, b;
    sel_range(&a, &b);
    if (b - a > sizeof clip) {
        ui_message(TR("Too much to copy (16 KB at most).", "Es demasiado para copiarlo (16 KB como mucho)."), 0);
        return;
    }
    clip_n = b - a;
    for (uint32_t i = 0; i < clip_n; i++)
        clip[i] = at(a + i);
    if (cut)
        delete_sel();
    else {
        mark = NONE;
        marking = 0;
    }
}

/* Busca find_text desde detrás del cursor, sin mirar mayúsculas, y sigue
 * por el principio. */
static void find_next(void)
{
    int m = s_len(find_text);
    uint32_t n = len();
    if (!m || n < (uint32_t)m)
        return;
    for (uint32_t k = 1; k <= n; k++) {
        uint32_t i = (gs + k) % n;
        if (i + (uint32_t)m > n)
            continue;
        int j = 0;
        for (; j < m; j++) {
            int x = at(i + (uint32_t)j), y = (uint8_t)find_text[j];
            if (x >= 'A' && x <= 'Z')
                x += 32;
            if (y >= 'A' && y <= 'Z')
                y += 32;
            if (x != y)
                break;
        }
        if (j == m) {
            go(i);
            mark = i + (uint32_t)m;     /* lo encontrado, seleccionado */
            marking = 0;
            recenter();
            return;
        }
    }
    ui_message(TR("Not found:", "No está:"), find_text);
}

static void find(void)
{
    if (ui_input(TR("Find", "Buscar"), find_text, (int)sizeof find_text - 1))
        find_next();
}

static void goto_line(void)
{
    char num[12];
    num[0] = 0;
    if (!ui_input(TR("Go to line", "Ir a la línea"), num, 6))
        return;
    uint32_t want_line = 0, n = len(), i = 0, line = 1;
    for (const char *p = num; *p >= '0' && *p <= '9'; p++)
        want_line = want_line * 10 + (uint32_t)(*p - '0');
    if (!want_line)
        return;
    for (; i < n && line < want_line; i++)
        if (at(i) == '\n')
            line++;
    go(i);
    mark = NONE;
    marking = 0;
    recenter();
}

/* Con el mando: una línea escrita con el teclado de la pantalla. */
static void write_dialog(void)
{
    char s[64];
    s[0] = 0;
    if (ui_input(TR("Write", "Escribir"), s, 60))
        type((const uint8_t *)s, (uint32_t)s_len(s));
}

/* Antes de salir: 1 si se puede (guardado, o no se quiere guardar). */
static int may_leave(void)
{
    if (!modified)
        return 1;
    const char *opts[3] = { TR("Save", "Guardar"), TR("Do not save", "No guardar"), TR("Keep editing", "Seguir editando") };
    int a = ui_ask(TR("Exit", "Salir"), TR("The text has changed.", "El texto ha cambiado."), 0, opts, 3);
    return a == 0 ? save() : a == 1;
}

/* El menú: 1 si hay que salir. */
static int menu(void)
{
    enum { M_SAVE, M_FIND, M_NEXT, M_LINE, M_MARK, M_COPY, M_CUT, M_PASTE, M_UNDO, M_WRITE, M_NEWLINE, M_ERASE, M_MODE,
           M_EXIT, M_COUNT };
    const char *items[M_COUNT] = {
        TR("Save", "Guardar"), TR("Find...", "Buscar..."), TR("Find again", "Buscar otra vez"),
        TR("Go to line...", "Ir a la línea..."),
        marking || has_sel() ? TR("Stop selecting", "Dejar de seleccionar") : TR("Select from here", "Seleccionar desde aquí"),
        TR("Copy", "Copiar"), TR("Cut", "Cortar"), TR("Paste", "Pegar"), TR("Undo", "Deshacer"),
        TR("Write...", "Escribir..."), TR("New line", "Línea nueva"), TR("Delete back", "Borrar atrás"),
        ui_mode ? TR("Mode 0", "Modo 0") : TR("Mode 1", "Modo 1"),
        TR("Exit", "Salir"),
    };
    uint32_t off = 0;
    if (!find_text[0])
        off |= 1u << M_NEXT;
    if (!has_sel())
        off |= 1u << M_COPY | 1u << M_CUT;
    if (!clip_n)
        off |= 1u << M_PASTE;
    if (undo_n < 9)
        off |= 1u << M_UNDO;
    int a = ui_menu(TR("Options", "Opciones"), items, M_COUNT, 0, off);
    redraw_all();
    switch (a) {
    case M_SAVE: save(); break;
    case M_FIND: find(); break;
    case M_NEXT: find_next(); break;
    case M_LINE: goto_line(); break;
    case M_MARK:
        if (marking || has_sel()) {
            mark = NONE;
            marking = 0;
        } else {
            mark = gs;
            marking = 1;
        }
        break;
    case M_COPY: copy_sel(0); break;
    case M_CUT: copy_sel(1); break;
    case M_PASTE: type(clip, clip_n); break;
    case M_UNDO: do_undo(); recenter(); break;
    case M_WRITE: write_dialog(); break;
    case M_NEWLINE: type((const uint8_t *)"\n", 1); break;
    case M_ERASE:
        if (has_sel())
            delete_sel();
        else if (gs) {
            uint32_t p = prev_cp(gs);
            remove_at(p, gs - p, 1);
        }
        break;
    case M_MODE:
        ui_set_mode(!ui_mode);
        top = row_start(gs);            /* las filas son otras */
        break;
    case M_EXIT: return may_leave();
    default: break;
    }
    return 0;
}

/* Antes de mover el cursor: seleccionar (con Mayúsculas, o si se ha pedido
 * en el menú) o dejar de hacerlo. */
static void moving(const event *e)
{
    if (e->shift || marking) {
        if (mark == NONE)
            mark = gs;
    } else {
        mark = NONE;
    }
}

static void edit(void);

void edit_file(const char *name, int fresh)
{
    s_cat(path, name);
    gs = 0;
    ge = CAP;
    crlf = 0;
    if (!fresh) {
        const char *why = load();
        if (why) {
            ui_message(TR("Cannot edit it:", "No se puede editar:"), why);
            return;
        }
    }
    mark = NONE;
    top = 0;
    want = -1;
    ptr_row = -1;
    modified = marking = 0;
    undo_n = 0;
    void (*list)(void) = ui_under;      /* debajo de los recuadros, el texto */
    ui_under = redraw_all;
    edit();
    ui_under = list;
}

/* El editor, hasta que se sale. */
static void edit(void)
{
    redraw_all();
    for (;;) {
        event e;
        ui_event(&e);
        if (e.type == EV_NONE) {
            if (++blink_n >= BLINK) {
                blink_n = 0;
                blink ^= 1;
                draw_text();
            }
            continue;
        }
        blink = 1;
        blink_n = 0;
        if (e.type == EV_HOVER) {       /* el ratón: su casilla, de otro color */
            ptr_col = e.col;
            ptr_row = e.row;
            draw_text();
            continue;
        }
        if (ui_dev != DEV_MOUSE)
            ptr_row = -1;               /* al teclear, fuera */
        int keep_want = 0, all = 0;
        uint32_t row = row_start(gs);
        switch (e.type) {
        case EV_CHAR: {
            uint8_t c = (uint8_t)e.ch;
            type(&c, 1);
            break;
        }
        case EV_WIDE: {                 /* una letra con tilde: en UTF-8 */
            uint8_t c[3];
            uint32_t u = (uint32_t)e.ch, n = 0;
            if (u < 0x800) {
                c[n++] = (uint8_t)(0xC0 | u >> 6);
            } else {
                c[n++] = (uint8_t)(0xE0 | u >> 12);
                c[n++] = (uint8_t)(0x80 | (u >> 6 & 0x3F));
            }
            c[n++] = (uint8_t)(0x80 | (u & 0x3F));
            type(c, n);
            break;
        }
        case EV_OK:
            if (ui_dev == DEV_PAD) {
                write_dialog();
                all = 1;
            } else {
                type((const uint8_t *)"\n", 1);
            }
            break;
        case EV_BS:
            if (has_sel())
                delete_sel();
            else if (gs) {
                uint32_t p = prev_cp(gs);
                remove_at(p, gs - p, 1);
            }
            break;
        case EV_DEL:
            if (has_sel())
                delete_sel();
            else if (gs < len())
                remove_at(gs, next_cp(gs) - gs, 1);
            break;
        case EV_LEFT: moving(&e); go(prev_cp(gs)); break;
        case EV_RIGHT: moving(&e); go(next_cp(gs)); break;
        case EV_UP:
        case EV_DOWN:
        case EV_PGUP:
        case EV_PGDN: {
            moving(&e);
            if (want < 0)
                want = col_of(gs);
            int steps = e.type == EV_UP || e.type == EV_DOWN ? 1 : TEXT_ROWS - 1;
            for (int i = 0; i < steps; i++) {
                uint32_t r = e.type == EV_UP || e.type == EV_PGUP ? prev_row(row) : next_row(row);
                if (r == NONE)
                    break;
                row = r;
            }
            go(at_col(row, want));
            keep_want = 1;
            break;
        }
        /* Al principio y al final de la fila; con Ctrl, del texto. */
        case EV_HOME: moving(&e); go(e.ctrl ? 0 : row); break;
        case EV_END: moving(&e); go(e.ctrl ? len() : at_col(row, COLS - 1)); break;
        case EV_CLICK:
            if (e.row >= TEXT_ROW && e.row < TEXT_ROW + TEXT_ROWS && row_at[e.row - TEXT_ROW] != NONE) {
                mark = NONE;
                marking = 0;
                go(at_col(row_at[e.row - TEXT_ROW], e.col));
            }
            break;
        case EV_CTRL:
            switch (e.ch) {
            case 's': save(); all = 1; break;
            case 'f': find(); all = 1; break;
            case 'n': find_next(); all = 1; break;
            case 'l': goto_line(); all = 1; break;
            case 'c': copy_sel(0); break;
            case 'x': copy_sel(1); break;
            case 'v': type(clip, clip_n); break;
            case 'z': do_undo(); recenter(); break;
            case 'a':
                go(len());
                mark = 0;
                break;
            default: break;
            }
            break;
        case EV_MENU:
            if (menu())
                return;
            all = 1;
            break;
        case EV_BACK:
            if (may_leave())
                return;
            all = 1;
            break;
        default: break;
        }
        if (!keep_want)
            want = -1;
        if (all)
            redraw_all();
        else
            draw();
    }
}

/* --- El visor: cualquier fichero, en hexadecimal ------------------------------- */

void view_file(const char *name)
{
    zxv_dirent e;
    int f = zxv_file_stat(name, &e);
    if (f >= 0)
        f = zxv_file_open(name, ZXV_O_READ);
    if (f < 0) {
        ui_message(TR("Cannot open it:", "No se puede abrir:"), err_text(f));
        return;
    }
    uint32_t off = 0;
    int fresh = 1;
    for (;;) {
        int per = ui_mode ? 12 : 6, rows = ROWS - 2;        /* bytes por fila */
        uint32_t page = (uint32_t)(per * rows), total = (e.size + (uint32_t)per - 1) / (uint32_t)per;
        /* La última página: que el final del fichero quede en la última fila. */
        uint32_t last = total > (uint32_t)rows ? (total - (uint32_t)rows) * (uint32_t)per : 0;
        if (off > last)
            off = last;
        if (fresh) {
            zxv_cls(PAPER);
            char s[64], *p = s_num(s, e.size);
            s_cat(p, " B");
            bar(name, 0, s);
            ui_help(ui_dev == DEV_PAD ? TR("Button 2: back   3: mode", "Botón 2: volver   3: modo")
                                      : TR("Esc: back   Tab: mode", "Esc: volver   Tab: modo"));
            fresh = 0;
        }
        static uint8_t buf[12 * 48];
        int n = zxv_file_seek(f, (int32_t)off, ZXV_SEEK_SET) < 0 ? 0 : zxv_file_read(f, buf, page);
        if (n < 0)
            n = 0;
        for (int r = 0; r < rows; r++) {
            static const char HEX[] = "0123456789ABCDEF";
            char line[MAXCOLS + 1], *p = line;
            uint32_t a = off + (uint32_t)(r * per);
            if (r * per < n) {
                for (int d = 5; d >= 0; d--)
                    *p++ = HEX[a >> (d * 4) & 15];
                *p++ = ' ';
                for (int k = 0; k < per; k++) {
                    if (r * per + k < n) {
                        uint8_t c = buf[r * per + k];
                        *p++ = HEX[c >> 4];
                        *p++ = HEX[c & 15];
                    } else {
                        *p++ = ' ';
                        *p++ = ' ';
                    }
                    *p++ = ' ';
                }
                for (int k = 0; k < per && r * per + k < n; k++) {
                    uint8_t c = buf[r * per + k];
                    *p++ = c >= 32 && c < 127 ? (char)c : '.';
                }
            }
            *p = 0;
            ui_field(0, r, COLS, INK, PAPER, line);
        }
        event ev;
        do
            ui_event(&ev);
        while (ev.type == EV_NONE || ev.type == EV_HOVER);
        uint32_t step = (uint32_t)per;
        switch (ev.type) {
        case EV_UP: off = off >= step ? off - step : 0; break;
        case EV_DOWN: off += step; break;
        case EV_LEFT: case EV_PGUP: off = off >= page ? off - page : 0; break;
        case EV_RIGHT: case EV_PGDN: off += page; break;
        case EV_HOME: off = 0; break;
        case EV_END: off = last; break;
        case EV_MENU:
            off = off / 12 * 12;        /* en una fila de los dos modos */
            ui_set_mode(!ui_mode);
            fresh = 1;
            break;
        case EV_BACK:
        case EV_OK:
            zxv_file_close(f);
            return;
        default: break;
        }
    }
}
