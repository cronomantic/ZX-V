/*
 * ops.c - Las operaciones del gestor de ficheros: contar, copiar, mover y
 * borrar un fichero o una carpeta con todo lo que lleva.
 *
 * El sistema solo deja cuatro carpetas abiertas a la vez en cada unidad, y
 * puede haber 64 de hondo: al bajar no se deja ninguna abierta. Los nombres
 * de cada carpeta se leen de una vez a una pila (names), se cierra, y se
 * recorren desde ahí; al acabar con ella, se sueltan.
 */
#include "fileman.h"

char op_where[PATH_LEN], op_kept[64];

static char ps[PATH_LEN], pd[PATH_LEN];         /* por dónde va: el origen y el destino */
static char names[48 * 1024];                   /* los nombres de las carpetas abiertas hacia arriba */
static int names_top;
static uint8_t chunk[8192];

static const char *op_what;
static uint32_t op_total, op_done;
static int replace_all;
static int skipped;                             /* ficheros que el usuario ha dejado sin sustituir */

enum { COUNT, COPY, DELETE };

const char *err_text(int code)
{
    switch (code) {
    case ZXV_E_NOENT: return TR("it does not exist", "no existe");
    case ZXV_E_EXIST: return TR("it already exists", "ya existe");
    case ZXV_E_NAME: return TR("the name is not valid", "el nombre no vale");
    case ZXV_E_NOTDIR: return TR("it is not a folder", "no es una carpeta");
    case ZXV_E_ISDIR: return TR("it is a folder", "es una carpeta");
    case ZXV_E_NOTEMPTY: return TR("the folder is not empty", "la carpeta no está vacía");
    case ZXV_E_MFILE: return TR("too many open files", "demasiados ficheros abiertos");
    case ZXV_E_ACCESS: return TR("it is not allowed", "no se puede");
    case ZXV_E_IO: return TR("reading or writing failed", "ha fallado al leer o escribir");
    case ZXV_E_NOCARD: return TR("there is no card", "no hay tarjeta");
    case ZXV_E_NOSPC: return TR("there is no room left", "no queda sitio");
    case ZXV_E_RANGE: return TR("too many files, or too deep", "demasiados ficheros, o muy hondo");
    case ZXV_E_OFFLINE: return TR("EXT: has no server", "EXT: no tiene servidor");
    default: return TR("it failed", "ha fallado");
    }
}

void op_begin(const char *what, const tally *total)
{
    op_what = what;
    op_total = total ? total->bytes + total->files + total->dirs : 0;
    op_done = 0;
    replace_all = 0;
    skipped = 0;
    names_top = 0;
    op_kept[0] = 0;
    ui_can_cancel = 1;
}

/* El avance cuenta los bytes y, además, uno por fichero y por carpeta: con
 * ficheros vacíos también se mueve. */
static void advance(uint32_t n, const char *name)
{
    op_done += n;
    ui_progress(op_what, name, op_done, op_total);
}

/* El último nombre de una ruta. */
static const char *leaf(const char *path)
{
    const char *l = path;
    for (const char *p = path; *p; p++)
        if (*p == '/')
            l = p + 1;
    return l;
}

/* Añade "/name" a una ruta de len letras: la longitud nueva, o -1 si no cabe. */
static int push(char *path, int len, const char *name)
{
    int m = s_len(name), slash = len && path[len - 1] != '/';
    if (len + slash + m >= PATH_LEN)
        return -1;
    if (slash)
        path[len++] = '/';
    s_cat(path + len, name);
    return len + m;
}

int path_tmp(char *out, const char *path)
{
    char dir[PATH_LEN], name[64];
    zxv_dirent e;
    s_cat(dir, path);
    path_up(dir, name);
    for (int i = 1; i < 100; i++) {
        char *p = s_cat(name, "fileman");
        if (i > 1)
            p = s_num(p, (uint32_t)i);
        s_cat(p, ".tmp");
        if (!path_join(out, dir, name))
            return ZXV_E_NAME;
        if (s_ieq(out, path))           /* el propio path, que aún no existe */
            continue;
        int r = zxv_file_stat(out, &e);
        if (r == ZXV_E_NOENT)
            return 0;
        if (r < 0)
            return r;
    }
    return ZXV_E_EXIST;
}

/* Copia el fichero ps en pd. Si pd ya existe y se va a sustituir, a un fichero
 * de paso, que solo ocupa su sitio cuando está entero: si se cancela o falla
 * (no queda sitio, se saca la tarjeta), el que había sigue. */
static int copy_file(uint32_t size)
{
    zxv_dirent e;
    char tmp[PATH_LEN];
    const char *to = pd;
    if (zxv_file_stat(pd, &e) == 0) {
        if (e.attr & ZXV_ATTR_DIR)
            return ZXV_E_ISDIR;
        if (!replace_all) {
            const char *opts[4] = { TR("Replace", "Sustituir"), TR("Replace all", "Sustituir todos"),
                                    TR("Skip", "Saltar"), TR("Cancel", "Cancelar") };
            int a = ui_ask(op_what, TR("It already exists:", "Ya existe:"), leaf(pd), opts, 4);
            if (a < 0 || a == 3)
                return OP_CANCEL;
            if (a == 2) {
                skipped++;
                advance(size + 1, leaf(ps));
                return OP_OK;
            }
            replace_all = a == 1;
            ui_progress(op_what, leaf(ps), 0, op_total);        /* el recuadro, otra vez */
        }
        int t = path_tmp(tmp, pd);
        if (t < 0)
            return t;
        to = tmp;
    }
    int in = zxv_file_open(ps, ZXV_O_READ);
    if (in < 0)
        return in;
    int out = zxv_file_open(to, ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC);
    if (out < 0) {
        zxv_file_close(in);
        return out;
    }
    int r = OP_OK;
    advance(1, leaf(ps));
    for (;;) {
        int n = zxv_file_read(in, chunk, sizeof chunk);
        if (n < 0)
            r = n;
        if (n <= 0)
            break;
        int w = zxv_file_write(out, chunk, (uint32_t)n);
        if (w != n) {
            r = w < 0 ? w : ZXV_E_NOSPC;
            break;
        }
        advance((uint32_t)n, leaf(ps));
        if (ui_cancel()) {
            r = OP_CANCEL;
            break;
        }
    }
    zxv_file_close(in);
    int c = zxv_file_close(out);
    if (r == OP_OK && c < 0)
        r = c;
    if (r == OP_OK && to == tmp) {
        r = zxv_file_remove(pd);
        if (r == OP_OK && (r = zxv_file_rename(tmp, pd)) < 0) {
            s_cat(op_kept, leaf(tmp));  /* el de antes ya no está: la copia, entera, se queda */
            return r;
        }
    }
    if (r != OP_OK)
        zxv_file_remove(to);            /* lo que quedó a medias, fuera */
    return r;
}

/* Lo que hay en ps (de ls letras), que es un fichero (dir 0, de size bytes)
 * o una carpeta, con todo lo de dentro. En COPY, a pd (de ld letras). */
static int walk(int mode, int ls, int ld, int dir, uint32_t size, tally *t)
{
    /* También al borrar y con ficheros vacíos. Si no se puede cancelar, se
     * tira la tecla: que no actúe después, en la lista. */
    if (mode != COUNT && ui_cancel() && ui_can_cancel)
        return OP_CANCEL;
    if (!dir) {
        if (mode == COUNT) {
            t->files++;
            t->bytes += size;
            return OP_OK;
        }
        if (mode == COPY)
            return copy_file(size);
        advance(1, leaf(ps));
        return zxv_file_remove(ps);
    }
    if (mode == COUNT)
        t->dirs++;
    if (mode == COPY) {
        int r = zxv_dir_make(pd);
        if (r < 0 && r != ZXV_E_EXIST)
            return r;
        advance(1, leaf(ps));
    }
    /* Los nombres de la carpeta, a la pila: 1 byte (es carpeta), 4 del
     * tamaño y el nombre con su cero. */
    int mark = names_top, r = OP_OK;
    int d = zxv_dir_open(ps);
    if (d < 0)
        return d;
    zxv_dirent e;
    int n;
    while ((n = zxv_dir_read(d, &e)) > 0) {
        int l = s_len(e.name);
        if (names_top + 5 + l + 1 > (int)sizeof names) {
            r = ZXV_E_RANGE;
            break;
        }
        names[names_top++] = (char)(e.attr & ZXV_ATTR_DIR ? 1 : 0);
        for (int i = 0; i < 4; i++)
            names[names_top++] = (char)(e.size >> (i * 8));
        s_cat(names + names_top, e.name);
        names_top += l + 1;
    }
    if (n < 0)
        r = n;
    zxv_dir_close(d);
    int end = names_top;
    for (int at = mark; r == OP_OK && at < end;) {
        int isdir = names[at];
        uint32_t sz = 0;
        for (int i = 0; i < 4; i++)
            sz |= (uint32_t)(uint8_t)names[at + 1 + i] << (i * 8);
        const char *name = names + at + 5;
        at += 5 + s_len(name) + 1;
        int ns = push(ps, ls, name), nd = mode == COPY ? push(pd, ld, name) : 0;
        if (ns < 0 || nd < 0) {
            r = ZXV_E_NAME;
        } else {
            r = walk(mode, ns, nd, isdir, sz, t);
            if (r != OP_OK)
                s_cat(op_where, ps);
        }
        ps[ls] = 0;
        if (mode == COPY)
            pd[ld] = 0;
    }
    names_top = mark;
    if (r == OP_OK && mode == DELETE) {
        advance(1, leaf(ps));
        r = zxv_file_remove(ps);
    }
    return r;
}

/* Prepara ps (y pd) para dir/name y dice si es una carpeta y lo que ocupa. */
static int start(const char *dir, const char *name, const char *dstdir, zxv_dirent *e)
{
    if (!path_join(ps, dir, name) || (dstdir && !path_join(pd, dstdir, name)))
        return ZXV_E_NAME;
    s_cat(op_where, ps);
    return zxv_file_stat(ps, e);
}

int op_count(const char *dir, const char *name, tally *t)
{
    zxv_dirent e;
    int r = start(dir, name, 0, &e);
    if (r < 0)
        return r;
    names_top = 0;
    return walk(COUNT, s_len(ps), 0, (e.attr & ZXV_ATTR_DIR) != 0, e.size, t);
}

int op_copy(const char *dir, const char *name, const char *dstdir)
{
    zxv_dirent e;
    int r = start(dir, name, dstdir, &e);
    if (r < 0)
        return r;
    return walk(COPY, s_len(ps), s_len(pd), (e.attr & ZXV_ATTR_DIR) != 0, e.size, 0);
}

int op_delete(const char *dir, const char *name)
{
    zxv_dirent e;
    int r = start(dir, name, 0, &e);
    if (r < 0)
        return r;
    return walk(DELETE, s_len(ps), 0, (e.attr & ZXV_ATTR_DIR) != 0, e.size, 0);
}

int op_move(const char *dir, const char *name, const char *dstdir)
{
    zxv_dirent e, there;
    int r = start(dir, name, dstdir, &e);
    if (r < 0)
        return r;
    if (!path_same_drive(dir, dstdir)) {
        /* A otra unidad: se copia y, si ha ido todo (sin saltar ninguno), se borra. */
        int before = skipped;
        r = walk(COPY, s_len(ps), s_len(pd), (e.attr & ZXV_ATTR_DIR) != 0, e.size, 0);
        if (r != OP_OK || skipped != before)
            return r;
        r = start(dir, name, 0, &e);
        if (r < 0)
            return r;
        /* Borrar los originales no mueve la barra ni se puede cancelar: la
         * copia ya está entera, y quedarían unos sí y otros no. */
        uint32_t keep_done = op_done, keep_total = op_total;
        ui_can_cancel = 0;
        r = walk(DELETE, s_len(ps), 0, (e.attr & ZXV_ATTR_DIR) != 0, e.size, 0);
        ui_can_cancel = 1;
        op_done = keep_done;
        op_total = keep_total;
        return r;
    }
    advance(1, name);
    if (zxv_file_stat(pd, &there) == 0) {
        if ((there.attr & ZXV_ATTR_DIR) || (e.attr & ZXV_ATTR_DIR))
            return ZXV_E_EXIST;
        if (!replace_all) {
            const char *opts[4] = { TR("Replace", "Sustituir"), TR("Replace all", "Sustituir todos"),
                                    TR("Skip", "Saltar"), TR("Cancel", "Cancelar") };
            int a = ui_ask(op_what, TR("It already exists:", "Ya existe:"), name, opts, 4);
            if (a < 0 || a == 3)
                return OP_CANCEL;
            if (a == 2)
                return OP_OK;
            replace_all = a == 1;
            ui_progress(op_what, name, 0, op_total);
        }
        r = zxv_file_remove(pd);
        if (r < 0)
            return r;
    }
    return zxv_file_rename(ps, pd);
}
