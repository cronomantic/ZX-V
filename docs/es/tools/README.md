**Español** · [English](../../en/tools/README.md)

# Las herramientas del PC

Con el emulador vienen los programas para hacer lo que un juego necesita:
dibujar sus gráficos, componer su música, comprobar un listado, mandarlo a
la máquina. Están en los paquetes de Windows y de Linux, junto a `zxv`; los
guiones en Python van en el SDK, en `sdk/tools`.

![Las herramientas: de qué se parte, con qué se convierte, qué sale y a dónde va](../../images/sdk-tools-es.svg)

## Con ventana

| Programa | Para qué | Dónde se cuenta |
|---|---|---|
| `zxv` | El emulador: la máquina en tu PC, con sus dos depuradores | [El emulador](../emulator.md), **[El depurador](debugger.md)** (programas nativos) y **[El depurador del BASIC](basic-debugger.md)** |
| `zxv-gfx` | Dibujar sprites, tiles, mapas, texturas y pantallas | **[El editor de gráficos](gfx.md)** |
| `zxv-tracker` | Componer música para los dos AY y los canales de muestras, y efectos de sonido | **[El tracker](tracker.md)** |
| `zxv-link-gui` | Mandar programas a la placa, ver su tarjeta y servirle una carpeta | **[La carga remota](link.md)** |

## Desde la consola

| Programa | Para qué | Dónde se cuenta |
|---|---|---|
| `zxv-cli`, `zxv-sdl` | El emulador sin ventana (para pruebas y guiones) y con una ventana sencilla | [El emulador](../emulator.md#opciones-de-la-línea-de-órdenes) |
| `zxv-check` | Comprobar un listado en BASIC sin la máquina, y convertir uno del Spectrum | [zxv-check](../emulator.md#zxv-check-comprobar-listados) |
| `sdimg` | Crear y llenar imágenes de tarjeta SD para el emulador | [La tarjeta SD](../emulator.md#la-tarjeta-sd) |
| `zxv-music` | Convertir música (PT3, MOD, S3M, XM, MIDI) al formato de ZX-V | [El formato `.zxm`](../sdk/README.md#el-formato-propio-zxm-y-zxv-music) |
| `zxv-link` | Lo mismo que `zxv-link-gui`, para guiones | [Cargar programas desde el PC](../hardware/firmware.md#cargar-programas-desde-el-pc-j5) |

## Los guiones del SDK

Hacen falta para los programas en C; el `Makefile` del SDK llama solo a los
que necesita. Cada uno tiene su entrada en la
[referencia del SDK](../sdk/reference.md#herramientas).

| Guion | Para qué |
|---|---|
| `elf2zxv.py` | Hacer el programa `.zxv` de lo que sale del compilador |
| `zxvbanks.py`, `zxvbanks-gdb.py` | Compilar y depurar un programa con bancos de código |
| `zxv-gdb.py` | Depurar con GDB pasando por encima de las rutinas del sistema |
| `png2gfx.py` | Convertir imágenes PNG en gráficos `.gfx`, sin abrir el editor |
| `ttf2gfx.py` | Dibujar un rótulo con una fuente TrueType |
| `fontconv.py` | Convertir fuentes de mapa de bits |
| `obj2c.py` | Convertir un modelo 3D |
| `textpack.py` | Comprimir los textos de un juego, por idiomas |
| `mkweb.py` | Hacer una página web con tu juego |
