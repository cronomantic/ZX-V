[English](README.md) · **Español**

# Duelo de Tuercas

Un juego de artillería en el BASIC de ZX-V, de **Tranqui69 (MindStorm
Games)**, 2026: dos robots, cada uno en lo alto de un rascacielos, se lanzan
tuercas por encima de la ciudad. Su autor lo publica con su listado en
[casioriginal.com/zxv](https://casioriginal.com/zxv/), con licencia MIT
([LICENSE](LICENSE)), y nos dejó traerlo a ZX-V tal cual. Sirve para ver el
modo 1 (512 x 384), sprites hechos con `GRAB` desde el propio listado,
`PIXEL` para saber dónde choca la tuerca, `KEY` y `JOY` para apuntar y la
trigonometría del BASIC. Los textos están en español.

| Fichero | Contenido |
|---|---|
| `duelo-de-tuercas.bas` | El programa, en texto con números de línea |
| `LICENSE` | La licencia MIT, con el aviso de copyright del autor |

## Probarlo

`duelo-de-tuercas.bas` es un listado en texto: no hace falta convertirlo.
Cópialo a la tarjeta y escribe:

```
LOAD "duelo-de-tuercas"
RUN
```

También está en el disco ROM de la máquina: `LOAD "ROM:duelo-de-tuercas"` y
`RUN`.

| Tecla | Mando | Qué hace |
|---|---|---|
| 1, 2, 3 | | En el menú: contra la máquina, dos jugadores o salir al BASIC |
| Cursores arriba y abajo | Arriba y abajo | En el menú, mueven la marca; al apuntar, suben y bajan el ángulo (de 0 a 90 grados) |
| Cursores izquierda y derecha | Izquierda y derecha | Al apuntar, bajan y suben la fuerza (de 1 a 100) |
| Enter o espacio | Botón 1 | En el menú, eligen la opción de la marca; al apuntar, lanzan la tuerca |
| Esc | | Para el programa (BREAK) |

Dejando pulsada una dirección, el número cambia cada vez más deprisa. Cada
robot empieza a apuntar con lo que usó en su tiro anterior. Vale cualquiera de
los dos mandos. El mando, el selector y la marca del menú los añadimos al
traerlo a ZX-V; antes, el ángulo y la fuerza se tecleaban.

## Cómo se juega

Cada ronda empieza con una ciudad nueva: edificios de alturas y anchos al
azar, con sus ventanas encendidas o apagadas, y un viento que puede soplar
hacia cualquier lado. Arriba, el marcador dice hacia dónde sopla y con
cuánta fuerza.

En tu turno eliges el ángulo y la fuerza. La tuerca vuela en parábola: si
sube demasiado deja de verse, pero acaba cayendo. Cada impacto contra un
edificio abre un cráter, y los disparos siguientes pueden pasar por el
hueco. Si la tuerca cae cerca de un robot, lo destruye, aunque sea el tuyo.
Gana quien acierte tres veces.

Contra la máquina, el robot verde corrige su puntería según dónde cayó su
disparo anterior.
