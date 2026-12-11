/* Generado por dev/sprites3d/street_props.py; no lo edites a mano. */
#ifndef STREET_PROPS_H
#define STREET_PROPS_H
#include "zxv_gfx.h"

/* El mobiliario de la calle: cada pieza y su pie (la columna del suelo). */
enum { FURN_FAROLA, FURN_FAROL, FURN_SENAL, FURN_BOCA, FURN_PARQUIMETRO, FURN_BOLARDO, PROP_KINDS };
typedef struct { uint16_t x; uint8_t kind; } street_prop;

extern const zxv_bitmap furn_bmp[PROP_KINDS];
extern const uint8_t furn_foot[PROP_KINDS];
extern const street_prop *const furn_stage[3];
extern const uint8_t furn_count[3];

#endif
