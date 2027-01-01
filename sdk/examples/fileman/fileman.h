/*
 * fileman.h - El gestor de ficheros de la máquina (D284): lo que comparten
 * la pantalla y la entrada (ui.c), las operaciones con ficheros (ops.c) y
 * la lista (main.c).
 */
#ifndef FILEMAN_H
#define FILEMAN_H

#include "zxv_api.h"
#include "zxv_input.h"

/* Los dos modos de vídeo: el 1 (64 x 48 casillas, letra pequeña), que es
 * en el que empieza, como el editor y el Cargador, y el 0 (32 x 24, letra
 * del doble de grande, para una tele). Se cambia en el menú. */
#define MAXCOLS     64
extern int ui_mode, ui_cols, ui_rows;
#define COLS        ui_cols
#define ROWS        ui_rows
#define PATH_LEN    (ZXV_PATH_MAX + 1)

extern int es;                          /* la máquina está en español */
#define TR(en, sp)  (es ? (sp) : (en))

/* --- La entrada: teclado, mando y ratón, lo mismo --------------------------- */

enum {
    EV_NONE,
    EV_UP, EV_DOWN, EV_LEFT, EV_RIGHT, EV_PGUP, EV_PGDN, EV_HOME, EV_END,
    EV_OK,              /* Enter, el botón 1 */
    EV_BACK,            /* Esc, el botón 2 */
    EV_MENU,            /* Tab, el botón 3 (o Start), el botón derecho del ratón */
    EV_CHAR,            /* una letra (ch): para escribir un nombre */
    EV_WIDE,            /* una letra de fuera de ASCII (ch, su código Unicode): solo el editor */
    EV_BS,              /* Retroceso */
    EV_DEL,             /* Supr */
    EV_CTRL,            /* Ctrl y una letra o una cifra (ch; la letra, en minúscula); F3 es Ctrl+N */
    EV_HOVER,           /* el ratón se ha movido a la casilla (col, row) */
    EV_CLICK            /* un clic en la casilla (col, row) */
};

typedef struct {
    int type, ch, col, row;
    int shift;          /* con Mayúsculas pulsada (las teclas) */
    int ctrl;           /* con Ctrl pulsada */
} event;

enum { DEV_KEYS, DEV_PAD, DEV_MOUSE };
extern int ui_dev;                      /* con qué se ha manejado lo último: la ayuda dice sus teclas */

void ui_init(void);
void ui_set_mode(int mode);             /* 0 o 1: cambia el modo y borra la pantalla */
void ui_end(void);                     /* al salir: repone la paleta */
void ui_event(event *e);                /* espera un frame y da lo que haya pasado */
int ui_cancel(void);                    /* sin esperar: se ha pedido cancelar (Esc, botón 2) */

/* --- La pantalla ------------------------------------------------------------ */

/* Pinta lo que hay debajo de los recuadros (la lista, o el texto del editor):
 * así no asoma por detrás de uno el anterior, si era mayor. */
extern void (*ui_under)(void);

void ui_at(int col, int row, int ink, int paper, const char *s);
/* s en w columnas justas: cortado, o relleno con espacios. Cuenta letras, no
 * bytes (UTF-8). */
void ui_field(int col, int row, int w, int ink, int paper, const char *s);
/* Un recuadro como los de la ROM (el menú EDIT, el Cargador): su barra de
 * título con las franjas en la fila y, debajo body filas que pinta quien lo
 * abre, con UI_BOX de papel, y una línea fina alrededor. */
enum { UI_BOX = 15 };
void ui_box(int x, int y, int w, int body, const char *title);
/* La barra de abajo, en la última fila, como la del editor del BASIC: un texto
 * a la izquierda, otro a la derecha y las franjas. Si no caben, el de la
 * izquierda se queda sin sitio. */
void ui_bar(const char *left, const char *right);
/* La ayuda, en la fila de encima de la barra. */
void ui_help(const char *s);

/* Un menú en un recuadro: -1 si se sale sin elegir. disabled: bit n, la
 * opción n no se puede elegir (sale apagada). */
int ui_menu(const char *title, const char *const *items, int n, int sel, uint32_t disabled);
/* Uno o dos textos (cada uno, en las líneas que le hagan falta) y unas
 * opciones debajo: la elegida, o -1. El título dice qué se va a hacer. */
int ui_ask(const char *title, const char *l1, const char *l2, const char *const *options, int n);
void ui_message(const char *l1, const char *l2);        /* hasta que se pulse algo */
/* Escribir un nombre (en buf, con lo que traiga), con el teclado o con el
 * teclado de la pantalla: 1 si se acepta. */
int ui_input(const char *title, char *buf, int max);
/* El avance de una operación larga. Dice cómo cancelarla, salvo con
 * ui_can_cancel a 0. */
extern int ui_can_cancel;
void ui_progress(const char *what, const char *name, uint32_t done, uint32_t total);

/* --- Las cadenas ------------------------------------------------------------ */

int s_len(const char *s);
char *s_cat(char *d, const char *s);    /* copia s en d y da dónde acaba (el cero) */
int s_ieq(const char *a, const char *b);                /* iguales, sin mirar mayúsculas */
int s_iprefix(const char *s, const char *prefix);       /* s empieza por prefix */
char *s_num(char *p, uint32_t v);
void s_size(char *p, uint32_t bytes);   /* «999», «12K», «3,4M» */

/* --- Las rutas -------------------------------------------------------------- */

/* dir + "/" + name en out (dir lleva su unidad: "SD:/", "SD:/a"). 0 si no cabe. */
int path_join(char *out, const char *dir, const char *name);
/* La carpeta de arriba de path, en su sitio: "SD:/a/b" pasa a "SD:/a",
 * "SD:/a" a "SD:/" y "SD:/" a "" (las unidades). En last, el nombre quitado. */
void path_up(char *path, char *last);
int path_readonly(const char *path);    /* está en ROM: */
int path_same_drive(const char *a, const char *b);
/* En out, un nombre libre para un fichero de paso junto a path: fileman.tmp o,
 * si ya hay uno (de un fallo de antes, quizá con un texto entero),
 * fileman2.tmp, fileman3.tmp... Uno que ya esté no se toca nunca. 0, o un
 * error del sistema. */
int path_tmp(char *out, const char *path);

/* --- Las operaciones (ops.c) ------------------------------------------------- */

typedef struct {
    uint32_t files, dirs, bytes;
} tally;

enum { OP_OK = 0, OP_CANCEL = 1, OP_SKIP = 2 };         /* y, negativos, los errores del sistema */

/* Cuenta lo que hay en dir/name (él y, si es una carpeta, todo lo de dentro). */
int op_count(const char *dir, const char *name, tally *t);
/* Empieza una operación: el total, para la barra. */
void op_begin(const char *what, const tally *total);
/* Copia dir/name a dstdir (con lo de dentro). */
int op_copy(const char *dir, const char *name, const char *dstdir);
/* Lo mueve: en la misma unidad, le cambia la carpeta; a otra, lo copia y lo borra. */
int op_move(const char *dir, const char *name, const char *dstdir);
/* Lo borra, con lo de dentro. */
int op_delete(const char *dir, const char *name);
extern char op_where[PATH_LEN];         /* dónde ha fallado lo último */
extern char op_kept[64];                /* si no es "", el fichero de paso en el que ha quedado entera la copia */

const char *err_text(int code);         /* lo que quiere decir un error del sistema */

/* --- El editor de texto y el visor (edit.c, D285) ---------------------------- */

/* Edita el fichero de texto path (fresh: uno nuevo, que aún no existe). Si
 * no es texto o no cabe, lo dice y no lo abre. */
void edit_file(const char *path, int fresh);
/* Lo enseña en hexadecimal, sin poder cambiarlo: vale para cualquier fichero. */
void view_file(const char *path);

#endif /* FILEMAN_H */
