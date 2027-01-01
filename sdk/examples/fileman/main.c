/*
 * main.c - El gestor de ficheros de la máquina (D284): una lista con las
 * tres unidades y sus carpetas, como el Cargador, y un portapapeles: se
 * marca, se elige Copiar o Mover en el menú, se va a la carpeta de destino y
 * se elige Pegar aquí.
 *
 *   flechas, cruceta        elegir (izquierda y derecha, de página en página)
 *   Enter, botón 1, clic    entrar en la carpeta; marcar el fichero
 *   Esc, botón 2            la carpeta de arriba
 *   Tab, botón 3, clic der. el menú
 *
 * No da por hecho que haya tarjeta: sin ella, lo dice y deja usar las otras
 * unidades. No puede lanzar programas (el sistema no deja que un programa
 * nativo cargue otro: para eso está el Cargador).
 */
#include "fileman.h"

#define LIST_ROW    1
#define LIST_ROWS   (ROWS - 6)          /* la lista; debajo, su pie, dos libres, la ayuda y la barra */
#define LIST_W      (COLS - 2)          /* lo que mide de ancho, como el Cargador */
#define MAX_ENTRIES 512
#define NAME_COLS   (LIST_W - 9)        /* la marca, el nombre, un hueco, seis del tamaño y otro hueco */

enum { INK = 0, PAPER = 7, SEL = 13, MARK = 14 };

int es;

typedef struct {
    char name[64];
    uint32_t size;
    uint8_t dir, marked, up, drive;     /* up: la línea «..»; drive: una unidad */
    int8_t state;                       /* de una unidad: 0, o el error al abrirla */
} entry;

static char cwd[PATH_LEN];              /* "" las unidades; "SD:/", "SD:/a/b" */
static entry ents[MAX_ENTRIES];
static uint16_t order[MAX_ENTRIES];
static int nents, sel, top, dir_error;
static int dir_more;                    /* la carpeta tiene más ficheros de los que caben en la lista */

/* El portapapeles: lo que se va a copiar o a mover, y de dónde. */
static char clip_dir[PATH_LEN];
static char clip_names[MAX_ENTRIES][64];
static int clip_n, clip_move;

static const char *const DRIVES[3] = { "SD:", "ROM:", "EXT:" };

/* --- La lista --------------------------------------------------------------- */

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* Las carpetas, delante; luego, por el nombre, sin mirar mayúsculas. */
static int before(const entry *a, const entry *b)
{
    if (a->up != b->up)
        return a->up;
    if (a->dir != b->dir)
        return a->dir;
    for (const char *p = a->name, *q = b->name;; p++, q++) {
        int x = lower(*p), y = lower(*q);
        if (x != y)
            return x < y;
        if (!x)
            return 0;
    }
}

static void sort(void)
{
    for (int i = 0; i < nents; i++)
        order[i] = (uint16_t)i;
    for (int gap = nents / 2; gap > 0; gap /= 2)
        for (int i = gap; i < nents; i++) {
            uint16_t v = order[i];
            int j = i;
            for (; j >= gap && before(&ents[v], &ents[order[j - gap]]); j -= gap)
                order[j] = order[j - gap];
            order[j] = v;
        }
}

static entry *at(int n)
{
    return &ents[order[n]];
}

/* Lee la carpeta (o las unidades) y deja elegido el que se llame "choose". */
static void read_dir(const char *choose)
{
    nents = sel = top = dir_error = dir_more = 0;
    if (!cwd[0]) {
        for (int i = 0; i < 3; i++) {
            entry *e = &ents[nents++];
            *e = (entry){ 0 };
            s_cat(e->name, DRIVES[i]);
            e->dir = e->drive = 1;
            char root[8];
            s_cat(s_cat(root, DRIVES[i]), "/");
            int d = zxv_dir_open(root);
            if (d >= 0)
                zxv_dir_close(d);
            else
                e->state = (int8_t)d;
        }
    } else {
        entry *e = &ents[nents++];
        *e = (entry){ 0 };
        s_cat(e->name, "..");
        e->dir = e->up = 1;
        int d = zxv_dir_open(cwd);
        if (d < 0) {
            dir_error = d;
        } else {
            zxv_dirent de;
            int r;
            while ((r = zxv_dir_read(d, &de)) > 0) {
                if (nents == MAX_ENTRIES) {     /* no caben más: que se sepa */
                    dir_more = 1;
                    break;
                }
                e = &ents[nents++];
                *e = (entry){ 0 };
                s_cat(e->name, de.name);
                e->size = de.size;
                e->dir = (de.attr & ZXV_ATTR_DIR) != 0;
            }
            zxv_dir_close(d);
        }
    }
    if (cwd[0])
        sort();
    else                                /* las unidades, en su orden: SD:, ROM: y EXT: */
        for (int i = 0; i < nents; i++)
            order[i] = (uint16_t)i;
    if (choose)
        for (int i = 0; i < nents; i++)
            if (s_ieq(at(i)->name, choose))
                sel = i;
}

static void keep_visible(void)
{
    if (sel < 0)
        sel = 0;
    if (sel >= nents)
        sel = nents ? nents - 1 : 0;
    if (sel < top)
        top = sel;
    if (sel >= top + LIST_ROWS)
        top = sel - LIST_ROWS + 1;
}

/* --- La pantalla ------------------------------------------------------------ */

static void draw_row(int n)
{
    int row = LIST_ROW + n - top;
    if (n >= nents) {
        ui_field(1, row, LIST_W, INK, UI_BOX, "");
        return;
    }
    const entry *e = at(n);
    int paper = n == sel ? SEL : e->marked ? MARK : UI_BOX;
    char name[96], *p = s_cat(name, e->name);
    if (e->dir && !e->drive)
        s_cat(p, "/");
    if (e->drive && e->state) {         /* una unidad que no se puede abrir: por qué */
        p = s_cat(p, "  ");
        s_cat(p, err_text(e->state));
    }
    ui_at(1, row, INK, paper, e->marked ? "*" : " ");
    if (e->drive) {                     /* sin tamaño: hasta el final */
        ui_field(2, row, LIST_W - 1, INK, paper, name);
        return;
    }
    /* Un nombre que no cabe acaba en >. */
    if (s_len(name) > NAME_COLS) {
        name[NAME_COLS - 1] = '>';
        name[NAME_COLS] = 0;
    }
    ui_field(2, row, NAME_COLS + 1, INK, paper, name);
    char right[16];
    right[0] = 0;
    if (!e->dir)
        s_size(right, e->size);
    /* A la derecha, en seis columnas. */
    char cell[8];
    int l = s_len(right), pad = 6 - l;
    for (int i = 0; i < pad; i++)
        cell[i] = ' ';
    s_cat(cell + (pad > 0 ? pad : 0), right);
    ui_field(LIST_W - 6, row, 7, INK, paper, cell);
}

static void draw_status(void)
{
    /* La barra de abajo: lo marcado. */
    char line[96], *p = line;
    int marks = 0;
    uint32_t bytes = 0;
    for (int i = 0; i < nents; i++)
        if (ents[i].marked) {
            marks++;
            bytes += ents[i].size;
        }
    line[0] = 0;
    if (marks) {
        p = s_num(p, (uint32_t)marks);
        p = s_cat(p, marks == 1 ? TR(" marked, ", " marcado, ") : TR(" marked, ", " marcados, "));
        s_size(p, bytes);
    }
    ui_bar(TR("File manager", "Gestor de ficheros"), line);
    /* El pie de la lista: a la izquierda, lo que haya que decir; a la
     * derecha, por dónde va, como en el Cargador. */
    line[0] = 0;
    if (dir_error) {
        s_cat(s_cat(line, TR("Cannot read: ", "No se lee: ")), err_text(dir_error));
    } else if (clip_n) {
        p = s_cat(line, clip_move ? TR("To move: ", "Para mover: ") : TR("To copy: ", "Para copiar: "));
        s_num(p, (uint32_t)clip_n);
    } else if (dir_more) {
        s_cat(line, TR("Only the first 511 are shown", "Solo se ven los 511 primeros"));
    }
    int row = LIST_ROW + LIST_ROWS, last = top + LIST_ROWS < nents ? top + LIST_ROWS : nents;
    char where[32];
    p = s_num(where, (uint32_t)(nents ? top + 1 : 0));
    p = s_cat(p, TR(" TO ", " A "));
    p = s_num(p, (uint32_t)last);
    p = s_cat(p, TR(" OF ", " DE "));
    s_num(p, (uint32_t)nents);
    ui_field(1, row, LIST_W, INK, UI_BOX, "");
    ui_at(2, row, INK, UI_BOX, line);
    int w = s_len(where);
    if (s_len(line) + 2 + 4 + w <= LIST_W) {
        ui_at(LIST_W - w, row, INK, UI_BOX, where);
        if (top > 0)                    /* hay más arriba, o abajo */
            ui_at(LIST_W - w - 3, row, INK, UI_BOX, "\xE2\x96\xB2");
        if (last < nents)
            ui_at(LIST_W - w - 2, row, INK, UI_BOX, "\xE2\x96\xBC");
    }
}

/* La ayuda dice las teclas de lo que se está usando. En el modo 0 caben 30
 * letras. */
static int help_shown = -1;

static void draw_help(void)
{
    if (ui_dev == help_shown)
        return;
    help_shown = ui_dev;
    if (ui_dev == DEV_PAD)
        ui_help(ui_mode ? TR("Button 1: open or mark   2: up   3: menu", "Botón 1: entrar o marcar   2: subir   3: menú")
                        : TR("1 open  2 up  3 menu", "1 abrir  2 subir  3 menú"));
    else if (ui_dev == DEV_MOUSE)
        ui_help(ui_mode ? TR("Click: open or mark   Right button: menu", "Clic: entrar o marcar   Botón derecho: menú")
                        : TR("Click: open  Right: menu", "Clic: abrir  Derecho: menú"));
    else
        ui_help(ui_mode ? TR("Enter: open or mark   Esc: up   Tab: menu", "Enter: entrar o marcar   Esc: subir   Tab: menú")
                        : TR("Enter open  Esc up  Tab menu", "Enter abrir Esc subir Tab menú"));
}

static void draw_list(void)
{
    for (int i = 0; i < LIST_ROWS; i++)
        draw_row(top + i);
    draw_status();
}

static void draw_all(void)
{
    draw_list();
    ui_box(1, 0, LIST_W, LIST_ROWS + 1, cwd[0] ? cwd : TR("Drives", "Unidades"));
    help_shown = -1;
    draw_help();
}

/* --- Moverse por las carpetas ----------------------------------------------- */

static void enter(const entry *e)
{
    char name[64];
    s_cat(name, e->name);
    if (e->up) {
        path_up(cwd, name);
        read_dir(name);
    } else if (e->drive) {
        s_cat(s_cat(cwd, name), "/");
        read_dir(0);
    } else {
        char next[PATH_LEN];
        if (!path_join(next, cwd, name)) {
            ui_message(TR("The path is too long.", "La ruta es demasiado larga."), 0);
            return;
        }
        s_cat(cwd, next);
        read_dir(0);
    }
    keep_visible();
}

static void go_up(void)
{
    if (!cwd[0])
        return;
    char last[64];
    path_up(cwd, last);
    read_dir(last);
    keep_visible();
}

/* --- Lo marcado y el portapapeles ------------------------------------------- */

/* Los nombres sobre los que actúa una orden: los marcados o, si no hay, el
 * elegido (que no sea «..» ni una unidad). Da cuántos. */
static int targets(char names[][64])
{
    int n = 0;
    for (int i = 0; i < nents; i++)
        if (at(i)->marked)
            s_cat(names[n++], at(i)->name);
    if (!n && nents && !at(sel)->up && !at(sel)->drive)
        s_cat(names[n++], at(sel)->name);
    return n;
}

static void report(int r, const char *what)
{
    if (r == OP_OK || r == OP_CANCEL)
        return;
    char l1[96], *p = s_cat(l1, what);
    p = s_cat(p, ": ");
    s_cat(p, err_text(r));
    const char *leaf = op_where;
    for (const char *q = op_where; *q; q++)
        if (*q == '/')
            leaf = q + 1;
    char l2[96];
    if (op_kept[0]) {                   /* al sustituir, la copia no ha cogido su nombre */
        s_cat(s_cat(l2, TR("The whole copy is in ", "La copia entera está en ")), op_kept);
        leaf = l2;
        op_kept[0] = 0;
    }
    ui_message(l1, leaf);
}

/* Pega aquí lo del portapapeles. */
static void paste(void)
{
    if (path_readonly(cwd)) {
        ui_message(TR("ROM: is read-only.", "ROM: es de solo lectura."), 0);
        return;
    }
    if (s_ieq(clip_dir, cwd)) {
        ui_message(TR("It is already in this folder.", "Ya está en esta carpeta."), 0);
        return;
    }
    /* Una carpeta no se copia dentro de sí misma. */
    for (int i = 0; i < clip_n; i++) {
        char inside[PATH_LEN];
        if (!path_join(inside, clip_dir, clip_names[i]))
            continue;
        int l = s_len(inside);
        if (s_iprefix(cwd, inside) && (cwd[l] == '/' || !cwd[l])) {
            ui_message(TR("A folder cannot go inside itself:", "Una carpeta no cabe dentro de sí misma:"), clip_names[i]);
            return;
        }
    }
    const char *what = clip_move ? TR("Moving", "Moviendo") : TR("Copying", "Copiando");
    tally total = { 0, 0, 0 };
    int r = OP_OK;
    for (int i = 0; i < clip_n && r == OP_OK; i++)
        r = op_count(clip_dir, clip_names[i], &total);
    if (r == OP_OK) {
        /* Mover dentro de la misma unidad es instantáneo: uno por cosa. */
        if (clip_move && path_same_drive(clip_dir, cwd))
            total = (tally){ (uint32_t)clip_n, 0, 0 };
        op_begin(what, &total);
        ui_progress(what, "", 0, 1);
        for (int i = 0; i < clip_n && r == OP_OK; i++)
            r = clip_move ? op_move(clip_dir, clip_names[i], cwd) : op_copy(clip_dir, clip_names[i], cwd);
        ui_cancel();                    /* un Esc que llegue tarde no es para la lista */
    }
    report(r, clip_move ? TR("Cannot move", "No se puede mover") : TR("Cannot copy", "No se puede copiar"));
    clip_n = 0;
    char keep[64];
    s_cat(keep, nents ? at(sel)->name : "");
    read_dir(keep);
    keep_visible();
}

/* Lo que se borra: lo marcado o, si no hay nada marcado, lo elegido. */
static int doomed(int i, int marks)
{
    return marks ? at(i)->marked : i == sel && !at(i)->up && !at(i)->drive;
}

static void erase(void)
{
    int marks = 0, n = 0;
    const char *first = "";
    for (int i = 0; i < nents; i++)
        marks += ents[i].marked;
    for (int i = 0; i < nents; i++)
        if (doomed(i, marks) && !n++)
            first = at(i)->name;
    if (!n)
        return;
    if (path_readonly(cwd)) {
        ui_message(TR("ROM: is read-only.", "ROM: es de solo lectura."), 0);
        return;
    }
    tally total = { 0, 0, 0 };
    int r = OP_OK;
    for (int i = 0; i < nents && r == OP_OK; i++)
        if (doomed(i, marks))
            r = op_count(cwd, at(i)->name, &total);
    if (r == OP_OK) {
        char l1[64], l2[64], *p = s_cat(l1, TR("Delete ", "¿Borrar "));
        p = s_num(p, total.files);
        p = s_cat(p, total.files == 1 ? TR(" file", " fichero") : TR(" files", " ficheros"));
        s_cat(p, "?");
        l2[0] = 0;
        if (total.dirs) {
            p = s_cat(l2, TR("and ", "y "));
            p = s_num(p, total.dirs);
            s_cat(p, total.dirs == 1 ? TR(" folder", " carpeta") : TR(" folders", " carpetas"));
        } else if (n == 1) {
            s_cat(l2, first);
        }
        const char *opts[2] = { TR("No", "No"), TR("Yes, delete", "Sí, borrar") };
        if (ui_ask(TR("Delete", "Borrar"), l1, l2, opts, 2) != 1)
            return;
        const char *what = TR("Deleting", "Borrando");
        total.bytes = 0;                /* al borrar, uno por fichero y por carpeta */
        op_begin(what, &total);
        ui_progress(what, "", 0, 1);
        for (int i = 0; i < nents && r == OP_OK; i++)
            if (doomed(i, marks))
                r = op_delete(cwd, at(i)->name);
        ui_cancel();
    }
    report(r, TR("Cannot delete", "No se puede borrar"));
    int keep = sel;
    read_dir(0);
    sel = keep;
    keep_visible();
}

static void rename_one(void)
{
    if (!nents || at(sel)->up || at(sel)->drive)
        return;
    if (path_readonly(cwd)) {
        ui_message(TR("ROM: is read-only.", "ROM: es de solo lectura."), 0);
        return;
    }
    char name[64], from[PATH_LEN], to[PATH_LEN];
    s_cat(name, at(sel)->name);
    if (!ui_input(TR("New name", "Nombre nuevo"), name, ZXV_NAME_MAX))
        return;
    if (!path_join(from, cwd, at(sel)->name) || !path_join(to, cwd, name))
        return;
    int r = zxv_file_rename(from, to);
    if (r < 0) {
        s_cat(op_where, to);
        report(r, TR("Cannot rename", "No se puede renombrar"));
    }
    read_dir(name);
    keep_visible();
}

static void new_folder(void)
{
    if (!cwd[0])
        return;
    if (path_readonly(cwd)) {
        ui_message(TR("ROM: is read-only.", "ROM: es de solo lectura."), 0);
        return;
    }
    char name[64], full[PATH_LEN];
    name[0] = 0;
    if (!ui_input(TR("New folder", "Carpeta nueva"), name, ZXV_NAME_MAX) || !path_join(full, cwd, name))
        return;
    int r = zxv_dir_make(full);
    if (r < 0) {
        s_cat(op_where, full);
        report(r, TR("Cannot create", "No se puede crear"));
    }
    read_dir(name);
    keep_visible();
}

/* Abre el fichero elegido en el editor de texto o en el visor (D285). */
static void open_selected(int view)
{
    char name[64], full[PATH_LEN];
    s_cat(name, at(sel)->name);
    if (!path_join(full, cwd, name))
        return;
    if (view)
        view_file(full);
    else
        edit_file(full, 0);
    read_dir(name);                     /* puede ocupar otra cosa */
    keep_visible();
}

/* Un fichero de texto nuevo: pide el nombre y lo abre vacío; no existe hasta
 * que se guarda. */
static void new_file(void)
{
    char name[64], full[PATH_LEN];
    zxv_dirent e;
    name[0] = 0;
    if (!ui_input(TR("New file", "Fichero nuevo"), name, ZXV_NAME_MAX) || !path_join(full, cwd, name))
        return;
    if (zxv_file_stat(full, &e) == 0) {
        ui_message(TR("It already exists:", "Ya existe:"), name);
        return;
    }
    edit_file(full, 1);
    read_dir(name);
    keep_visible();
}

/* Guarda en el portapapeles lo marcado (o lo elegido). */
static void to_clipboard(int move)
{
    clip_n = targets(clip_names);
    clip_move = move;
    s_cat(clip_dir, cwd);
    for (int i = 0; i < nents; i++)
        ents[i].marked = 0;
}

/* El menú. Da 1 si hay que salir. */
static int menu(void)
{
    enum { M_COPY, M_MOVE, M_PASTE, M_DELETE, M_RENAME, M_FOLDER, M_NEWFILE, M_EDIT, M_VIEW, M_ALL, M_NONE, M_MODE,
           M_EXIT, M_COUNT };
    const char *items[M_COUNT] = {
        TR("Copy", "Copiar"), TR("Move", "Mover"), TR("Paste here", "Pegar aquí"), TR("Delete", "Borrar"),
        TR("Rename", "Renombrar"), TR("New folder", "Carpeta nueva"), TR("New file", "Fichero nuevo"),
        TR("Edit", "Editar"), TR("View", "Ver"), TR("Mark all", "Marcar todo"),
        TR("Unmark all", "Desmarcar todo"),
        /* Como el menú EDIT del editor: dice el modo al que pasa. */
        ui_mode ? TR("Mode 0", "Modo 0") : TR("Mode 1", "Modo 1"),
        TR("Exit", "Salir"),
    };
    int marks = 0, files = 0;
    for (int i = 0; i < nents; i++) {
        marks += ents[i].marked;
        files += !ents[i].up && !ents[i].drive;
    }
    int one = nents && !at(sel)->up && !at(sel)->drive;
    int any = marks || one, here = cwd[0] != 0, ro = path_readonly(cwd);
    uint32_t off = 0;
    if (!any)
        off |= 1u << M_COPY | 1u << M_MOVE | 1u << M_DELETE;
    if (ro)
        off |= 1u << M_MOVE | 1u << M_DELETE | 1u << M_RENAME | 1u << M_FOLDER | 1u << M_PASTE;
    if (!clip_n || !here)
        off |= 1u << M_PASTE;
    if (!one)
        off |= 1u << M_RENAME;
    if (!here)
        off |= 1u << M_FOLDER;
    if (!here || ro)
        off |= 1u << M_NEWFILE;
    if (!one || at(sel)->dir)           /* Editar y Ver, un fichero */
        off |= 1u << M_EDIT | 1u << M_VIEW;
    if (!files)
        off |= 1u << M_ALL;
    if (!marks)
        off |= 1u << M_NONE;
    int a = ui_menu(TR("Options", "Opciones"), items, M_COUNT, clip_n && here && !ro ? M_PASTE : M_COPY, off);
    /* Fuera el menú, antes de lo que venga (una pregunta, el nombre, la barra). */
    zxv_cls(PAPER);
    draw_all();
    switch (a) {
    case M_COPY: to_clipboard(0); break;
    case M_MOVE: to_clipboard(1); break;
    case M_PASTE: paste(); break;
    case M_DELETE: erase(); break;
    case M_RENAME: rename_one(); break;
    case M_FOLDER: new_folder(); break;
    case M_NEWFILE: new_file(); break;
    case M_EDIT: open_selected(0); break;
    case M_VIEW: open_selected(1); break;
    case M_ALL:
        for (int i = 0; i < nents; i++)
            ents[i].marked = !ents[i].up && !ents[i].drive;
        break;
    case M_NONE:
        for (int i = 0; i < nents; i++)
            ents[i].marked = 0;
        break;
    case M_MODE:
        ui_set_mode(!ui_mode);
        top = 0;                        /* caben otras filas: la lista, otra vez desde lo elegido */
        keep_visible();
        break;
    case M_EXIT: return 1;
    default: break;
    }
    return 0;
}

static int manage(void)
{
    es = zxv_lang_get() == ZXV_LANG_ES;
    ui_init();
    /* Si hay tarjeta, en su raíz; si no, en la lista de las unidades. */
    int d = zxv_dir_open("SD:/");
    if (d >= 0) {
        zxv_dir_close(d);
        s_cat(cwd, "SD:/");
    }
    read_dir(0);
    draw_all();
    ui_under = draw_all;
    for (;;) {
        event e;
        ui_event(&e);
        draw_help();
        if (e.type == EV_NONE)
            continue;
        int old_sel = sel, old_top = top, redraw = 0;
        switch (e.type) {
        /* Por un extremo se sale al otro, como en el Cargador; con la rueda
         * del ratón, no: se llega de golpe y sorprende. */
        case EV_UP: sel = sel || ui_dev == DEV_MOUSE ? sel - 1 : nents - 1; break;
        case EV_DOWN: sel = sel < nents - 1 || ui_dev == DEV_MOUSE ? sel + 1 : 0; break;
        case EV_LEFT:
        case EV_PGUP: sel -= LIST_ROWS; break;
        case EV_RIGHT:
        case EV_PGDN: sel += LIST_ROWS; break;
        case EV_HOME: sel = 0; break;
        case EV_END: sel = nents - 1; break;
        case EV_HOVER:
        case EV_CLICK:
            if (e.row < LIST_ROW || e.row >= LIST_ROW + LIST_ROWS || top + e.row - LIST_ROW >= nents)
                break;
            sel = top + e.row - LIST_ROW;
            if (e.type != EV_CLICK)
                break;
            /* fallthrough */
        case EV_OK:
            if (!nents)
                break;
            if (at(sel)->dir) {
                enter(at(sel));
                redraw = 1;
            } else {
                at(sel)->marked ^= 1;
                draw_row(sel);
                draw_status();
            }
            break;
        case EV_BACK:
            if (cwd[0]) {
                go_up();
                redraw = 1;
            } else {
                const char *opts[2] = { TR("No", "No"), TR("Yes, exit", "Sí, salir") };
                if (ui_ask(TR("Exit", "Salir"), TR("Exit the file manager?", "¿Salir del gestor de ficheros?"), 0, opts, 2) == 1)
                    return 0;
                redraw = 1;
            }
            break;
        case EV_MENU:
            if (menu())
                return 0;
            redraw = 1;
            break;
        default: break;
        }
        keep_visible();
        if (redraw) {
            zxv_cls(PAPER);
            draw_all();
            /* Lo de la ayuda se ha borrado: que se vuelva a pintar. */
        } else if (top != old_top) {
            draw_list();
        } else if (sel != old_sel) {
            draw_row(old_sel);
            draw_row(sel);
        }
    }
}

int main(void)
{
    manage();
    ui_end();
    return 0;
}
