[English](../../en/basic/spectrum.md) · **Español**

# Si vienes del Spectrum

El BASIC de ZX-V es el del ZX Spectrum, así que los programas del Spectrum
48K se cargan tal cual, también desde sus cintas (`.tap` y `.tzx`, ver
[Ficheros de cinta](reference.md#ficheros-de-cinta)). Esta página repasa los
trucos de entonces: cuáles funcionan igual, cuáles tienen ahora una forma
mejor y qué hacer con los que no funcionan. Los detalles de cada orden están
en [la referencia](reference.md).

Para un programa que use trucos con la ROM del Spectrum (`RANDOMIZE USR
3582`, `PRINT 65536-USR 7962`...), `zxv-check --spectrum` lo convierte y dice
lo que no va a funcionar (ver [Convertir programas del
Spectrum](../emulator.md#convertir-programas-del-spectrum)).

## Lo que funciona igual

Por debajo de la dirección 65536, `PEEK` y `POKE` van a una memoria que
imita la del Spectrum (ver [La memoria del Spectrum
virtual](reference.md#la-memoria-del-spectrum-virtual)), así que funcionan los
trucos que escriben en la pantalla o en las variables del sistema que ZX-V
imita.

| Truco | En ZX-V |
|---|---|
| Dibujar con `POKE 16384+...` y poner colores con `POKE 22528+...` | Igual, en los primeros 256 × 192 píxeles y 32 × 24 celdas |
| Gráficos propios con `POKE USR "a"+i, BIN ...` | Igual, de la A a la U ([UDG](reference.md#gráficos-definidos-por-el-usuario-udg)) |
| Una fuente propia cambiando `CHARS` (23606) | Igual |
| Mayúsculas fijas con `POKE 23658,8` | Igual |
| Quitar el `scroll?` con `POKE 23692,255` | Igual |
| Cambiar las líneas de la parte inferior con `POKE 23659,n` | De 0 a 2 |
| La última tecla con `PEEK 23560`, sin esperar | Igual |
| Un cronómetro con `FRAMES` (23672) | Igual, a 50 por segundo |
| El teclado con `IN 254`, el Kempston con `IN 31`, el borde y el beeper con `OUT 254` | Igual ([IN, OUT](reference.md#in-out)) |
| Códigos de control dentro de las cadenas (`CHR$ 22` es `AT`, 16 es `INK`...) | Igual ([Juego de caracteres](reference.md#juego-de-caracteres)) |
| Saltos calculados: `GO TO n*100`, `GO SUB 1000+k*10` | Igual |
| Cuentas con comparaciones: `LET x=x+(a$="p")-(a$="o")` | Igual: una comparación da 1 o 0 |
| `PAUSE 0` para esperar una tecla | Igual |
| Dibujar y borrar con `OVER 1` | Igual |
| `SCREEN$`, `ATTR`, `POINT`, `DEF FN`, trocear cadenas con `a$(2 TO 5)` | Igual |
| Arrancar solo con `SAVE "x" LINE 10` | Igual; con `LINE 10 SCREEN$` lleva además pantalla de carga ([SAVE](reference.md#save)) |
| La música con `PLAY` del Spectrum 128 | Igual ([PLAY](reference.md#play)) |
| El resto de una división, con `x-INT (x/n)*n` | Igual: no hay `MOD` |

## Lo que tiene ahora una forma mejor

Estos trucos funcionan, pero ZX-V tiene órdenes que lo hacen más fácil, más
rápido o sin parpadeo:

| Truco | Mejor en ZX-V |
|---|---|
| Bucles `FOR` vacíos para esperar | [`WAIT`](reference.md#wait), a un ritmo fijo de 60 frames por segundo. ZX-V va unas 200 veces más deprisa que un Spectrum: para un programa antiguo que espera así, [`SPEED 0`](reference.md#speed) |
| Calcular el tiempo con tres `PEEK` de `FRAMES` | [`TIME`](reference.md#time), los frames desde que se encendió |
| `INKEY$` o `IN 254` para moverse en un juego | [`KEY`](reference.md#key), que ve varias teclas a la vez, y [`JOY`](reference.md#joy) para el mando |
| Personajes hechos con UDG y borrados con `OVER 1` | [`GRAB`](reference.md#grab) y [`SPRITE`](reference.md#sprite), y [`HIT`](reference.md#hit) para los choques. Con [`PAGE` y `SCREEN`](reference.md#page-screen) se dibuja en una página mientras se ve la otra |
| Bloques de color con los atributos | Cada píxel tiene su color: [`BOX`](reference.md#box), [`DISC`](reference.md#disc), [`POLY`](reference.md#poly), [`PIXEL`](reference.md#pixel) |
| Sonidos con bucles de `BEEP` o `OUT 254` | [`SOUND`](reference.md#sound), [`SFX`](reference.md#sfx) y [`SAMPLE`](reference.md#sample); música de fondo con [`MUSIC`](reference.md#music) |
| Subir la pantalla con `RANDOMIZE USR 3582` o `3280` | [`SCROLL LINE`](reference.md#scroll) |
| La memoria libre con `PRINT 65536-USR 7962` | [`FREE`](reference.md#free) |
| Números con `VAL "123"`, `NOT PI` o `SGN PI` para ahorrar memoria | No hace falta: hay unos 94 KB para el programa ([Límites](reference.md#límites)) |
| Nombres de una letra | Las variables numéricas pueden tener nombres largos ([Variables](reference.md#variables)); las de cadena, las matrices y las de `FOR` siguen siendo de una letra |
| Muchos `GO SUB` y saltos calculados | Procedimientos con [`DEF PROC`](reference.md#def-proc-proc-end-proc) y [`LOCAL`](reference.md#local), [etiquetas](reference.md#etiqueta), [`SELECT CASE`](reference.md#select-case), [`WHILE`](reference.md#while-wend) y [`REPEAT`](reference.md#repeat-until) |

## Lo que no funciona

| Truco | Qué hacer en ZX-V |
|---|---|
| Código máquina Z80: en un `REM`, metido con `POKE` desde `DATA`, cargado con `LOAD "" CODE` y llamado con `RANDOMIZE USR` | Da `S Código Z80 no admitido`. Casi siempre hay una orden que hace lo mismo (`SCROLL LINE`, `SPRITE`, `MAP`, `BOX`...). [`USR`](reference.md#usr) solo llama a código nativo de ZX-V, de 65536 en adelante |
| Llamadas a rutinas de la ROM del Spectrum con `RANDOMIZE USR` | Las conocidas, `zxv-check --spectrum` las cambia por su orden (ver [Convertir programas del Spectrum](../emulator.md#convertir-programas-del-spectrum)) |
| Leer la ROM con `PEEK` (sus tablas, o como números al azar) | Por debajo de 15616 lee 0. Para el azar, [`RND`](reference.md#rnd-randomize) |
| Atrapar errores o quitar BREAK cambiando `ERR SP` con `POKE` | [`ON ERROR GO TO`](reference.md#on-error), que atrapa también BREAK |
| Proteger un programa con `POKE` en sus números de línea, tinta invisible y trucos así | `SAVE "x" LINE 10 PROTECT` ([Programas protegidos](reference.md#programas-protegidos)) |
| `POKE` en la ROM o en variables del sistema que ZX-V no imita (`PIP`, 23609, el clic de las teclas; `ERR SP`...) | No hacen nada. Las que funcionan, en [La memoria del Spectrum virtual](reference.md#la-memoria-del-spectrum-virtual) |
| Leer con `IN 254` un mando que se presenta como teclas | Funciona, pero [`KEY`](reference.md#key) no lo ve: para el mando, [`JOY`](reference.md#joy) |
