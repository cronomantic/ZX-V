[English](README.md) · **Español**

# Street Justice

Un juego de peleas por las calles, en C, para ZX-V: Kai avanza por el barrio
a puñetazo limpio contra los matones de las bandas, al estilo de los de las
recreativas. Usa el motor gráfico de la ROM (polígonos, círculos, lienzos que
se convierten en sprites, copias de bitmaps), el doble buffer y los dos AY.

```sh
make -C sdk                       # build/street.zxv
make -C sdk run SD=mi_tarjeta     # y en el BASIC: LOAD "street"
```

También está en el disco ROM de la máquina: `LOAD "ROM:street"`.

## El juego

- **Tres fases:** la calle de noche (bares, tiendas con el cierre echado y
  pintadas, un callejón), el mercado de día y las azoteas al atardecer. Se
  anda hacia la derecha; la pantalla se queda quieta hasta acabar con cada
  grupo de matones, y entonces «GO» deja seguir.
- **Profundidad:** los luchadores andan por una franja del suelo, hacia el
  fondo o hacia delante, y se dibujan por orden de profundidad. Un golpe da
  si el otro está delante, a su alcance y casi a la misma altura del suelo.
- **Los golpes de Kai:** una serie de puñetazos (directo, cruzado y
  gancho, que tira al suelo), el salto y la patada en el aire, y la patada
  giratoria (X o el botón 3), que da a los dos lados. Andando
  contra un enemigo se le agarra: pegar da rodillazos y saltar lo lanza.
- **Los matones:** el macarra (equilibrado), el corredor (rápido, con
  patadas) y el armario (lento, aguanta mucho y embiste). Solo dos atacan a
  la vez; los demás rondan esperando su turno. Al final de cada fase, el jefe
  de la banda: Llave, Cadenas y El Jefe, cada uno más duro.
- **Lo que se rompe:** cubos de basura, cajas y barriles, con comida dentro
  (una manzana, pan o pollo) que devuelve vida.
- **Tres vidas**, una más cada 30 000 puntos, bonificación al acabar cada
  fase y por las vidas que queden al final.
- **Récord** en `SD:street.sav`, con la biblioteca `zxv_save.h` (si se va la luz a medias, se queda el de antes; si no hay `.sav`, lee el `SD:street.txt` de las versiones anteriores) (en la tarjeta, aunque el juego se cargue
  desde `ROM:`, que no se puede escribir). Sin tarjeta, dura lo que la
  sesión.
- **Demostración:** sin tocar nada en el título, a los 12 segundos el piloto
  automático juega una fase (cada vez, la siguiente).
- **Textos en español o en inglés**, según el idioma de la máquina
  (`zxv_lang_get`).

| Tecla | Mando | |
|---|---|---|
| Cursores o OPQA | Cruceta | Andar |
| Espacio o M | Botón 1 | Pegar (contra un enemigo agarrado, rodillazos) |
| N o Z | Botón 2 | Saltar (en el aire, patada; agarrando, lanzar) |
| X | Botón 3 | Patada giratoria |
| Enter | Start | Pausa |
| Esc | Select | Al título; en el título, al BASIC |

## Cómo está hecho

| Fichero | |
|---|---|
| `street.h` | Lo que comparten las partes: tamaños, los luchadores, las poses, los objetos |
| `logo.c`, `logo.h`, `logo2.c`, `logo2.h` | Los logotipos del título, hechos con [`ttf2gfx.py`](../../../docs/es/sdk/graphics.md#rótulos-y-logotipos-con-fuentes-truetype-ttf2gfxpy) y la fuente Bangers de [`logo/`](logo) (licencia OFL); para rehacerlos, `make logos` en `sdk/` |
| `draw.c` | La pantalla: doble buffer, la fuente de 5 × 7 (con los acentos y la Ñ), los lienzos en los que se dibujan los sprites, las sombras y los trazos gruesos |
| `art.c` | Los luchadores (un esqueleto en poses) y los decorados de las tres fases |
| `floor.c`, `floor.h` | El suelo de las tres fases en perspectiva, comprimido, y sus juntas; los genera un guion del PC (no lo edites a mano) |
| `fachadas1.bin` … `fachadas3.bin` | Las fachadas de cada fase, en tiles y mapa, para los bancos de datos del `.zxv`; las genera un guion del PC |
| `props.c`, `props.h` | El mobiliario de la calle y dónde va en cada fase; lo genera un guion del PC |
| `fight.c` | Los luchadores: el jugador, los matones y los jefes, sus golpes, la inteligencia de los enemigos, lo que se rompe y lo que se come, y el piloto de la demostración |
| `sound.c` | La música (primer AY) y los efectos (segundo AY) |
| `game.c` | Las fases, la cámara, los grupos, el marcador, el título, la demostración y el récord |

- **Doble buffer:** cada frame (60 por segundo) se dibuja entero en la
  página oculta, que se enseña en el siguiente VBLANK. Un frame perdido se
  nota en `ZXV_SV_FRAMES`.
- **Luchadores sin ficheros:** cada uno es un esqueleto (muslos, piernas,
  torso, brazos) con sus largos y anchos, puesto en una de 22 poses (andar,
  los golpes, el salto, caer, levantarse...) con ángulos de 64 pasos por
  vuelta. Al empezar se dibuja cada pose con polígonos y círculos del motor
  en un lienzo, con su contorno, y se guarda como sprite. Cada parte tiene
  su forma: el tronco con pecho, cintura y espalda; el brazo con hombro y
  bíceps; el antebrazo más ancho en el codo; el muslo, ancho arriba; la
  pierna, con su gemelo; los puños, con los nudillos; y los zapatos, con su
  suela. La luz viene de delante y de arriba: cada parte de delante tiene su
  lado de luz y su lado de sombra, y las de detrás van en sombra. Las
  cabezas van aparte, dibujadas píxel a píxel. Cada matón lleva sus colores
  en una tabla que se le pasa al sprite al dibujarlo (`zxv_spr_draw`): la luz
  y la sombra de cada prenda son una pareja de la paleta, el color brillante
  y el normal. En la partida solo se copian sprites.
- **La escala:** los luchadores miden unos 50 píxeles, y los decorados están
  hechos a su medida: en la calle se ve la planta baja, con puertas y
  escaparates de unas 1,35 veces un luchador y los letreros por encima de
  las cabezas, y los edificios siguen por encima de la pantalla.
- **El fondo lejano** se dibuja al empezar la fase con el motor y se
  desplaza a un cuarto de velocidad.
- **Las fachadas** están renderizadas en el PC a partir de modelos 3D
  sencillos de cada pieza: portales y escaparates hundidos, toldos,
  marquesinas, letreros, escaleras de incendios, soportales con arcos y
  puestos, y en las azoteas depósitos, casetas y el cartel. Se hacen con la
  misma cámara que el suelo, con la luz y las sombras en tramas y los 15
  colores de siempre. Cada fase es una calle entera de 1664 píxeles, sin
  piezas repetidas seguidas, guardada en un banco de datos (`fachadasN.bin`)
  como tiles de 8 × 8 (los repetidos, una vez) y su mapa. Se carga al
  empezar la fase (`zxv_bank_load`) y se dibuja con el mapa de tiles del
  motor (`zxv_map_draw`). Donde no hay nada, como detrás del pretil de las
  azoteas, se ve el fondo lejano.
- **El mobiliario de la calle** (`props.c`): farolas, señales, bocas de
  riego, parquímetros, faroles y bolardos, junto al bordillo. Se dibujan
  por orden de profundidad con los luchadores y los objetos, así que quien
  pasa por detrás de una farola queda tapado.
- **El suelo, en perspectiva** (`floor.c`, generado en el PC): la cámara está
  un poco elevada, como en los beat 'em up de 16 bits, con el horizonte muy
  por encima de la pantalla. Se pinta proyectado línea a línea y se guarda
  comprimido (`zxv_inflate`). Cada frame, cada línea se copia con su
  desplazamiento: más deprisa cuanto más cerca (rowscroll, como el suelo de
  Street Fighter II). Las juntas que van hacia el fondo se dibujan
  proyectadas, con líneas rectas. Los luchadores y los objetos se colocan
  con la misma proyección (`screen_x`), así que no resbalan sobre el suelo.
  Todos miden lo mismo a cualquier profundidad, como en los 16 bits.
- **Las posiciones** van en 1/576 de píxel (16 × 36): nada de coma flotante.
- **El tiempo:** el juego se ajustó cuando la máquina enseñaba 50 imágenes
  por segundo, y sus tiempos y velocidades siguen escritos en cincuentavos
  de segundo. `F50`, `VEL` y `ACC` (en `street.h`) los pasan a frames de la
  máquina (`ZXV_FRAME_HZ`, 60 por segundo), así que se juega a la misma
  velocidad, pero más suave; con el 36 de las posiciones, las velocidades y
  la gravedad salen exactas. La música y los efectos siguen avanzando 50
  pasos por segundo.
- **El teclado y el mando:** con la biblioteca `zxv_input` (un mapa de
  teclas y botones por acción), para andar y pegar a la vez; la biblioteca
  vacía la cola de teclas para que lo tecleado no le llegue al BASIC al
  volver.

## La dificultad

Compilado con `make -C sdk -B build/street.zxv EXTRA_CFLAGS=-DSTREET_BOT=1`
(el número es la semilla) y ejecutado con `zxv-cli --test`, el piloto de la
demostración juega las tres fases desde el principio, recibe los golpes como
un jugador y escribe, al terminar cada fase, las vidas que ha perdido,
cuántas con el jefe, los golpes recibidos, lo que ha tardado y los frames
perdidos. No se queda nunca sin vidas, para poder medir la partida entera.

Con él se ajustó la dificultad: en una partida, el piloto pierde de 1 a 3
vidas, casi siempre con los jefes, y cada fase le dura unos dos minutos.

## Rendimiento

Compilado con `EXTRA_CFLAGS=-DSTREET_STATS`, el marcador enseña los frames
perdidos. En el emulador (a 144 MHz) no se pierde ninguno, ni con cinco
luchadores en pantalla. En la Pico 2 no está medido.

