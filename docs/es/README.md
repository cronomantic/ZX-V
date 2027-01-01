[English](../en/README.md) · **Español**

# Documentación de ZX-V

ZX-V es un ordenador de 32 bits para aficionados, inspirado en el ZX Spectrum:
lo enciendes y estás en el BASIC. Estas páginas explican cómo usarlo, cómo
programarlo en BASIC o en C y cómo construir la máquina real.

## Para empezar

- **[Primeros pasos](getting-started.md)**: consigue el emulador, escribe tu
  primer programa y carga los ejemplos que trae.
- **[El emulador](emulator.md)**: las versiones de escritorio y web: menús,
  teclas, la carpeta que hace de tarjeta SD, instantáneas y opciones.
- **[La máquina](machine.md)**: cómo es ZX-V por dentro: la pantalla y sus
  colores, el sonido, la entrada, la memoria y los ficheros que usa.

## Programar en BASIC

- **[Aprende BASIC](basic/README.md)**: un curso desde cero, sin haber
  programado nunca ni conocer el Spectrum. Acaba con un juego completo.
- **[El editor](basic/editor.md)**: escribir y corregir programas, las teclas
  y el menú de opciones.
- **[Referencia del BASIC](basic/reference.md)**: cada orden, cada función y
  cada mensaje de error.
- **[Si vienes del Spectrum](basic/spectrum.md)**: qué trucos del Sinclair
  BASIC funcionan igual, cuáles tienen ahora una forma mejor y qué hacer con
  los demás.

## Programar en C y en ensamblador

- **[Programas nativos (SDK)](sdk/README.md)**: las herramientas, tu primer
  programa, gráficos, sonido, entrada y ficheros.
- **[Gráficos](sdk/graphics.md)**: el motor gráfico a fondo: la memoria de
  vídeo, sprites, mapas de tiles, scroll, figuras con trama, el modo 7 y
  convertir imágenes.
- **[Las bibliotecas del SDK](sdk/libraries.md)**: lo que casi todos los
  juegos necesitan, en C y opcional: cuentas en coma fija, mover por un
  mapa, teclado y mando, guardar, fuentes de letra, fundidos y 3D.
- **[Referencia de la API](sdk/reference.md)**: cada función del SDK.
- **[Las llamadas del sistema en ensamblador](sdk/assembly.md)**: las 59, con
  lo que va en cada registro, y recetas: un cursor, subir la pantalla,
  escribir un número, guardar un fichero.

## Herramientas para el PC

Vienen con el emulador, para Windows y Linux. **[Las herramientas del
PC](tools/README.md)** dice cuál sirve para qué.

- **[El editor de gráficos, `zxv-gfx`](tools/gfx.md)**: sprites, tiles,
  mapas, texturas y pantallas para el BASIC y los programas en C. Su
  manual: el primer sprite paso a paso, la ventana, cada menú y cada tecla.
- **[El tracker, `zxv-tracker`](tools/tracker.md)**:
  música para los dos AY y los canales de muestras (canciones `.zxm` y
  módulos PT3) y efectos de sonido AYFX para el BASIC y los programas en C.
  Abre también, convertidos, los MOD, S3M y XM (de uno con más de 12
  canales, pregunta cuáles van) y los MIDI, eligiendo qué toca cada canal y
  con qué suena.
- **[El depurador de `zxv`](tools/debugger.md)**: para los programas
  nativos: el código, puntos de ruptura y vigilancias, los registros, la
  memoria y los chips de vídeo y de sonido.
- **[El depurador del BASIC](tools/basic-debugger.md)**: para un programa
  en BASIC en una línea o en un error, y enseña el listado, las variables,
  la pila de `GO SUB` y `PROC` y las expresiones que vigilas.
- **[El conversor de música, `zxv-music`](sdk/README.md#el-formato-propio-zxm-y-zxv-music)**:
  convierte PT3, TurboSound, MOD, S3M, XM y MIDI al formato propio, `.zxm`.
- **[El comprobador de listados, `zxv-check`](emulator.md#zxv-check-comprobar-listados)**:
  comprueba un listado BASIC (`.bas`) sin la máquina y dice qué líneas tienen
  errores, todas de una vez.
- **[Las imágenes de tarjeta, `sdimg`](emulator.md#la-tarjeta-sd)**: crea y
  llena imágenes de tarjeta SD para el emulador desde la línea de órdenes.
- **[La carga remota, `zxv-link-gui`](tools/link.md)** y, en la consola,
  [`zxv-link`](hardware/firmware.md#cargar-programas-desde-el-pc-j5):
  mandan programas del PC a la placa por la tira J5 (o [por
  Wi-Fi](hardware/firmware.md#cargar-programas-por-wi-fi-pico-2-w), con una
  Pico 2 W) y los ejecutan, enseñan su tarjeta y su ROM como un explorador
  (mandar, traer, carpetas, borrar) y sirven una carpeta del PC como la
  [unidad `EXT:`](hardware/firmware.md#la-unidad-ext) de la máquina.
- **[Publicar tu juego en la web](sdk/web.md)**: `mkweb.py` (en el SDK) hace
  una página con tu juego solo, en C o en BASIC, para itch.io o tu web, con
  controles táctiles para los móviles.

## Compilar BASIC

- **[ZX Basic](zxbasic.md)**: el compilador de BASIC de Boriel, con un target
  para ZX-V: programas en BASIC que van como los nativos.

## La máquina real

- **[Construir el hardware](hardware/README.md)**: qué hace falta y cómo se
  conecta todo.
- **[La placa](hardware/board.md)**: pedir la placa montada, las piezas que
  sueldas tú y la caja.
- **[La revisión 1 de la placa](hardware/board-rev1.md)**: la primera que se
  fabricó.
- **[El firmware](hardware/firmware.md)**: poner el software en las dos
  Pico y actualizarlo, y cargar programas desde el PC por la tira J5, con
  `zxv-link` y la unidad `EXT:`.
- **[En una protoboard](hardware/protoboard.md)**: montarla sin la placa.
- **[El protocolo](hardware/protocol.md)**: la unidad `EXT:` y la carga
  remota por J5, para hacer tu propio servidor.

## Ejemplos

- [Un juego de plataformas en BASIC](../../examples/basic/platformer/README.es.md):
  sprites, un mapa de tiles, scroll y música.
- [Rock, Paper, Scissors en BASIC](../../examples/basic/rps/README.es.md):
  el IF de bloque, `SELECT CASE` y procedimientos, en un listado que se carga
  en texto.
- [Sentry, defensa contra misiles en BASIC](../../examples/basic/sentry/README.es.md):
  el ratón, los gráficos rápidos y explosiones en cadena, a 60 imágenes por
  segundo.
- [Estela, un matamarcianos en C](../../sdk/examples/estela/README.es.md): un juego nativo
  completo.
- [Route 128, un juego de carreras en C](../../sdk/examples/route128/README.es.md): una
  carretera en pseudo-3D con curvas y rasantes, y sprites escalados.
- [Muncher en BASIC](../../examples/basic/muncher/README.es.md): un
  laberinto con cuatro perseguidores, cada uno con su manera de buscarte, con
  un mapa de tiles y sprites a 60 imágenes por segundo.
- [Cascade en BASIC](../../examples/basic/cascade/README.es.md): un juego de
  gemas que caen, con sus gráficos, su música y sus efectos en ficheros que se
  editan.
- [Alicia a través del espejo en BASIC](../../examples/basic/alicia/README.es.md):
  una aventura de texto con dibujos de José Luis Cebrián, basada en Lewis
  Carroll, traída del Spectrum 128K con permiso de su autor, en español y en
  inglés.
- [Cuatro en raya en BASIC](../../examples/basic/cuatro-en-raya/README.es.md): el
  juego de mesa, de Tranqui69 (MindStorm Games), a dos o contra una máquina
  con tres niveles.
- [Duelo de Tuercas en BASIC](../../examples/basic/duelo-de-tuercas/README.es.md):
  dos robots se lanzan tuercas por encima de la ciudad, de Tranqui69
  (MindStorm Games): ángulo, fuerza y viento.
- [The Mine, un juego de cavar en C](../../sdk/examples/mine/README.es.md):
  piedras y diamantes que caen y ruedan, en cuevas más grandes que la
  pantalla.
- [Street Justice, un juego de peleas en C](../../sdk/examples/street/README.es.md):
  por las calles contra los matones de las bandas, con luchadores dibujados
  por el motor a partir de un esqueleto.
- [Umbra, un laberinto en 3D en C](../../sdk/examples/umbra/README.es.md):
  paredes por raycasting, suelo con el modo 7 y una lámpara cuya luz se
  acorta al gastarse el aceite.
- [The Keep, una aventura de mazmorras en C](../../sdk/examples/keep/README.es.md):
  cuatro plantas de salas vistas desde arriba, cuyos mapas puedes redibujar
  en `zxv-gfx`.
- [ZXV Chess, ajedrez en C](../../sdk/examples/chess/README.es.md), de ximoKom:
  contra la máquina o entre dos, con el teclado, el mando o el ratón.
- [Gone Silent, una aventura en 3D en C](../../sdk/examples/gonesilent/README.es.md):
  polígonos sólidos con tramas, criaturas en pixel art y una colonia que
  explorar con tu traje.
- [Stardust, un juego en ZX Basic](../../examples/zxbasic/stardust/README.es.md):
  doble buffer, sprites y choques con `zxv.bas`, a 60 imágenes por segundo.
- [Petit Soccer, fútbol en ZX Basic](../../examples/zxbasic/petitsoccer/README.es.md):
  un campo más grande que la pantalla con scroll, equipos pintados con los
  mismos sprites, música y efectos, contra la máquina o entre dos jugadores.
- [Fases, en ZX Basic](../../examples/zxbasic/fases/README.es.md): dos fases
  de un juego, cada una con su código en un banco que se carga al llegar a
  ella.
- [Nave 3D, en ZX Basic](../../examples/zxbasic/nave3d/README.es.md): una
  nave de caras planas hecha en un `.obj`, que gira con luz entre estrellas.

---

Esta documentación tiene licencia [CC BY 4.0](../LICENSE); sus ejemplos de código son
de dominio público (CC0): puedes copiarlos en tus programas sin más.
