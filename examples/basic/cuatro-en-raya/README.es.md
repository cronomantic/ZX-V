[English](README.md) · **Español**

# Cuatro en raya

El clásico juego de mesa, en el BASIC de ZX-V, de **Tranqui69 (MindStorm
Games)**, 2026. Su autor lo publica con su listado en
[casioriginal.com/zxv](https://casioriginal.com/zxv/), con licencia MIT
([LICENSE](LICENSE)), y nos dejó traerlo a ZX-V tal cual. Sirve para ver el
modo 1 (512 x 384), los dibujos de la ROM (`BOX`, `DISC`, `POLY`), los
procedimientos con variables locales y una máquina que piensa sus jugadas en
BASIC. Los textos están en español.

| Fichero | Contenido |
|---|---|
| `cuatro-en-raya.bas` | El programa, en texto con números de línea |
| `LICENSE` | La licencia MIT, con el aviso de copyright del autor |

## Probarlo

`cuatro-en-raya.bas` es un listado en texto: no hace falta convertirlo.
Cópialo a la tarjeta y escribe:

```
LOAD "cuatro-en-raya"
RUN
```

También está en el disco ROM de la máquina: `LOAD "ROM:cuatro-en-raya"` y
`RUN`.

| Tecla | Mando | Qué hace |
|---|---|---|
| 1, 2, 3 | | En el menú: contra la máquina, dos jugadores o salir al BASIC; luego, el nivel de la máquina |
| Cursores arriba y abajo | Arriba y abajo | En el menú: mueven la marca |
| Enter o espacio | Botón 1 | En el menú: eligen la opción de la marca |
| O y P, o los cursores izquierda y derecha | Izquierda y derecha | Mueven la flecha a otra columna |
| Enter, espacio o cursor abajo | Botón 1 o abajo | Sueltan la ficha |
| Q | Botón 2 | Vuelve al menú en tu turno |

Vale cualquiera de los dos mandos; con dos jugadores, cada uno puede usar el
suyo. El mando y la marca del menú los añadimos al traerlo a ZX-V.

## Cómo se juega

El tablero tiene siete columnas y seis filas. Por turnos, cada jugador
suelta una ficha en una columna y cae hasta el hueco libre más bajo. Gana
quien junte antes cuatro fichas seguidas en horizontal, en vertical o en
diagonal; si se llenan las 42 casillas sin que nadie lo consiga, son tablas.
Si la columna está llena, la flecha cambia de color y el juego avisa.

La máquina tiene tres niveles:

- **Fácil:** juega al azar.
- **Normal:** aprovecha cualquier jugada ganadora, tapa las tuyas y evita
  las que te dejarían ganar en la siguiente.
- **Difícil:** además, prepara dobles amenazas que no se pueden tapar a la
  vez y se adelanta a las tuyas.

Quien empieza va alternando de una partida a otra. Al acabar, las cuatro
fichas de la jugada ganadora quedan resaltadas.
