/* Generado por dev/sprites3d/street_floor.py; no lo edites a mano. */
#ifndef STREET_FLOOR_H
#define STREET_FLOOR_H
#include <stdint.h>

/* El suelo en perspectiva (la cámara A): el horizonte, el periodo de cada
 * línea en px de la fachada y el ancho de la imagen (4 bpp). */
#define FLOOR_YH        (-400)
#define FLOOR_PERIOD    64
#define FLOOR_WB        336
#define FLOOR_BYTES     12096
#define FLOOR_STAGES    3

extern const uint8_t *const floor_data[FLOOR_STAGES];
extern const uint16_t floor_size[FLOOR_STAGES];

/* Las juntas hacia el fondo, dibujadas en cada frame: en las filas y0 a y1,
 * una cada paso px de la fachada desde desfase, del color c. */
typedef struct { uint8_t y0, y1, step, off, c; } floor_joint;
extern const floor_joint *const floor_joints[FLOOR_STAGES];
extern const uint8_t floor_njoints[FLOOR_STAGES];

#endif
