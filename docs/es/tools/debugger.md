**Español** · [English](../../en/tools/debugger.md)

# El depurador de `zxv`

El emulador de escritorio, `zxv`, trae un depurador para los **programas
nativos** (en C o en ensamblador): para la máquina donde le digas y enseña
el código que se ejecuta, los registros, la pila, la memoria y los chips de
vídeo y de sonido. Se abre con **Alt+D** (*Depurar > Depurador*).

Trabaja con direcciones e instrucciones de RISC-V; con los **símbolos** del
programa (su `.elf`), las funciones y las variables salen por su nombre. Hay
otras maneras de depurar, según lo que busques:

| Para | Usa |
|---|---|
| Un programa en BASIC, línea a línea | [El depurador del BASIC](basic-debugger.md) (Alt+B) |
| Un programa en C, línea a línea, con sus variables | [GDB](../sdk/README.md#gdb), con el servidor del emulador |
| Saber qué fallaría en la máquina de verdad | [El modo estricto](../sdk/README.md#el-modo-estricto) |
| Depurar sin ventana, en un guion | `zxv-cli --debug` ([más abajo](#sin-ventana-zxv-cli---debug)) |

## Tu primera parada, paso a paso

Con el ejemplo `hello` del SDK, ya compilado (`sdk/build/hello.zxv` y, a su
lado, `hello.elf`):

1. **Abre `zxv`** y déjalo en el BASIC.
2. **Carga los símbolos:** *Depurar > Cargar los símbolos de un programa…* y
   elige `hello.elf`.
3. **Abre el depurador** (Alt+D).
4. **Pon un punto de ruptura en `main`:** en el panel *Puntos de ruptura*
   (abajo), **Punto de ruptura…** y escribe `main`.
5. **Abre el programa** en la ventana del emulador: *Archivo > Abrir…*,
   `hello.zxv`. La máquina lo carga, lo ejecuta y **se para en `main`**: el
   depurador marca la instrucción en amarillo y abajo dice *Parada en un
   punto de ruptura: 200340b0 (main)*.
6. **Avanza:** F11 ejecuta una instrucción; F10, también, pero sin entrar en
   las funciones a las que llama; F5 sigue hasta el próximo punto de
   ruptura.

Al abrir un `.zxv`, `zxv` carga solo los símbolos del `.elf` que haya a su
lado con el mismo nombre (el SDK lo deja ahí): el paso 2 solo hace falta
para poner el punto de ruptura **antes** de que el programa arranque. Sin
símbolos, vale la dirección: todos los programas empiezan en `20034000`.

## La ventana

![El depurador parado en el main del ejemplo hello, y los números de la tabla](../../images/tools-debugger-window-es.png)

| Nº | Qué es |
|---|---|
| 1 | **El menú Paneles:** enseña u oculta cada panel y la barra |
| 2 | **La barra de ejecución:** seguir, parar y los pasos; y, a su derecha, **Ir a**, que lleva el código a una dirección, un registro o un símbolo |
| 3 | **El código:** el desensamblado, con la instrucción que se va a ejecutar en amarillo y los puntos de ruptura con un punto rojo |
| 4 | **Seguir al pc:** al pararse, el código va a donde está el programa |
| 5 | **Registros** y, en la otra pestaña, **Pila** |
| 6 | **Memoria:** una zona de la memoria, byte a byte |
| 7 | **Los otros paneles**, en pestañas: los puntos de ruptura, el vídeo, el sonido y la tabla por línea |
| 8 | **El estado:** en marcha o parada (y por qué), y de qué programa son los símbolos |

Los paneles se pueden mover, soltar de la ventana y cerrar; el depurador
recuerda cómo los dejas. Lo que ha cambiado desde la parada anterior sale en
rojo.

## Ejecutar paso a paso

| Botón | Tecla | Qué hace |
|---|---|---|
| Seguir | F5 | La máquina sigue hasta el próximo punto de ruptura o vigilancia |
| Parar | Mayús+F5 | La para donde esté |
| Una instrucción | F11 | Ejecuta una instrucción; si es una llamada, entra en la función |
| Saltar la llamada | F10 | Ejecuta una instrucción; si es una llamada, la función entera |
| Salir de la función | Mayús+F11 | Sigue hasta la dirección de vuelta (el registro `ra`) |
| Hasta el final del frame | F6 | Sigue hasta que acaba el frame: para ver lo que se dibuja en cada uno |

En la ventana del emulador, *Depurar* tiene también **Una instrucción**
(Alt+N) y **Hasta el final del frame** (Alt+F), sin abrir el depurador.

## El código

Cada línea es una instrucción: su **dirección**, su **código**, la
**instrucción** desensamblada y unas **notas**: `◆ nombre` donde empieza una
función o una etiqueta, y `→ destino` en los saltos y las llamadas.

- **Un clic en el margen** pone o quita un punto de ruptura en esa
  instrucción.
- **Ir a** (en la barra) acepta una dirección en hexadecimal (`200340b0` o
  `0x200340b0`), un registro (`pc`, `ra`, `sp`, `a0`, `x10`…) o un símbolo
  (`main`).
- Con el botón derecho:

| Opción | Qué hace |
|---|---|
| Poner o quitar un punto de ruptura | Lo mismo que el clic en el margen |
| Seguir hasta aquí | La máquina sigue y se para al llegar a esa instrucción |
| Poner el pc aquí | La próxima instrucción será esa (se salta lo de en medio) |
| Ver en la memoria | Lleva el panel de la memoria a esa dirección |

## Los registros y la pila

**Registros:** los 32 del procesador, con su nombre y su número
(`a0 (x10)`), el `pc`, los de control (`mstatus`, `mepc`, `mcause`…) y los
contadores de ciclos y de instrucciones. Cada uno, en hexadecimal y en
decimal, y en las notas, a qué símbolo apunta. **Doble clic en un valor** lo
cambia, con la máquina parada.

**Pila:** lo que hay desde `sp` hacia arriba, de cuatro en cuatro bytes
(`sp+0`, `sp+4`…), con el símbolo al que apunta cada valor: así se ven las
direcciones de vuelta. **Doble clic** lleva el código a donde apunta.

## La memoria

Arriba se elige la zona:

| Zona | Qué es |
|---|---|
| RAM de usuario | Tu programa y sus datos (desde `20034000`) |
| Área de sistema | Las variables del sistema |
| Registros de vídeo, de entrada y de sonido | Los registros de la máquina |
| Tabla por línea | La tabla de los efectos por línea |
| Página de VRAM 0 y 1 | Las dos páginas de vídeo |
| ROM | La ROM |
| Toda la SRAM | Toda la memoria RAM |

- **Ir a** lleva a una dirección, un registro o un símbolo, como en el
  código.
- **Doble clic en un byte** lo cambia, con la máquina parada.
- **Actualizar en marcha:** la memoria se vuelve a leer con la máquina
  andando, unas doce veces por segundo.
- A la derecha, los mismos bytes como texto.
- Con el botón derecho en un byte:

| Opción | Qué hace |
|---|---|
| Vigilar escrituras (1 byte o 4 bytes) | La máquina se para cuando el programa escribe ahí |
| Vigilar lecturas (4 bytes) | Se para cuando lo lee |
| Desensamblar aquí | Lleva el código a esa dirección |

## Los puntos de ruptura y las vigilancias

Un **punto de ruptura** para la máquina al llegar a una instrucción. Una
**vigilancia** la para cuando el programa lee o escribe una dirección de la
memoria: para saber quién cambia una variable.

El panel *Puntos de ruptura* los enseña todos (el tipo, la dirección y
dónde está: el símbolo). Doble clic en uno lleva el código allí.

| Botón | Qué hace |
|---|---|
| **Punto de ruptura…** | Pide una dirección, un registro o un símbolo |
| **Vigilancia…** | Pide la dirección, cuántos bytes y en qué parar: escrituras, lecturas o las dos |
| **Quitar** | Quita el elegido |
| **Quitar todos** | |

En un programa con [bancos de código](../sdk/README.md#bancos-de-código-más-código-del-que-cabe-a-la-vez),
un punto de ruptura puesto por su símbolo solo para en la función de ese
banco, aunque otra de otro banco ocupe la misma dirección.

Al pararse, el estado dice por qué: *Parada en un punto de ruptura*, *Parada
por una vigilancia: escritura de 20034210, en…* o *Parada en un ebreak* (la
instrucción con la que un programa pide pararse).

## El vídeo, el sonido y la tabla por línea

**Vídeo:** los registros (`MODE`, `PAGE`, `BORDER`, `SCROLL`, `REMAP`,
`VFLAGS`, `VSIZE`), las dos páginas en miniatura, diciendo cuál es la que se
ve, y la paleta con las cuatro tablas de remapeo: cada casilla, el color en
que se convierte cada índice. Sirve para ver lo que hay dibujado en la
página que **no** se enseña.

**Sonido:** los registros generales (`BEEPER`, `AY_STEREO`, `VOLUME`,
`AFLAGS`); de cada AY, sus tres canales (el periodo, la frecuencia, la nota,
el volumen y si suenan el tono y el ruido), el ruido, la envolvente y sus 16
registros; y las colas del AY y del beeper, con las últimas escrituras.

**Tabla por línea:** si está activa y, de cada línea que cambia algo, el
borde, el remapeo, el scroll horizontal y la línea de origen.

## Los símbolos

Con símbolos, el depurador pone nombre a las direcciones: en las notas del
código, en los registros, en la pila y en los puntos de ruptura, y los
acepta donde se escribe una dirección.

- Al abrir un `.zxv` se cargan solos los del `.elf` del mismo nombre que
  haya a su lado.
- *Depurar > Cargar los símbolos de un programa…* los carga de cualquier
  `.elf`.
- El estado dice de qué programa son: *símbolos de hello.elf*.

## Con GDB

*Depurar > Servidor GDB…* (o `zxv --gdb PUERTO`) hace del emulador un
servidor GDB: GDB lleva la ejecución, línea a línea de tu código en C, y la
ventana del depurador sigue enseñando los registros, la memoria y los chips.
El estado lo dice: *GDB conectado (lleva la ejecución)*. Lo cuenta
[GDB](../sdk/README.md#gdb).

## Sin ventana: `zxv-cli --debug`

`zxv-cli --debug` empieza parado en un depurador de consola, con las mismas
paradas y vigilancias. Ctrl+C para la máquina y vuelve a él.

| Orden | Qué hace |
|---|---|
| `c` | Seguir |
| `s [N]` | Ejecutar N instrucciones (1 si no se dice) |
| `b [DIR]` | Poner un punto de ruptura; sin la dirección, los lista |
| `bd DIR` | Quitar un punto de ruptura |
| `w DIR [LONG]` | Vigilar escrituras (LONG bytes; 1 si no se dice) |
| `rw DIR [LONG]` | Vigilar lecturas |
| `wd DIR [LONG]`, `rwd DIR [LONG]` | Quitar una vigilancia de escritura o de lectura |
| `r` | Los registros |
| `d [DIR [N]]` | Desensamblar (desde el `pc`, 10 instrucciones) |
| `x DIR [N]` | Volcar la memoria (64 bytes) |
| `set REG VALOR` | Cambiar un registro (o el `pc`) |
| `h` | La lista de las órdenes |
| `q` | Salir |

Las direcciones y los valores van en hexadecimal (también valen los nombres
de los registros: `pc`, `sp`, `a0`…), y las cantidades, en decimal. Las
vigilancias paran después de la instrucción que hace el acceso. Todos los
programas empiezan en `20034000`: `b 20034000` y `c` paran en su primera
instrucción cuando lo cargas con `LOAD`.

## Todas las teclas

| Tecla | Qué hace |
|---|---|
| Alt+D | Abre el depurador (en la ventana del emulador) |
| F5 | Seguir |
| Mayús+F5 | Parar |
| F11 | Una instrucción |
| F10 | Saltar la llamada |
| Mayús+F11 | Salir de la función |
| F6 | Hasta el final del frame |
| Alt+N, Alt+F | Una instrucción y hasta el final del frame, desde la ventana del emulador |
| Alt+B | [El depurador del BASIC](basic-debugger.md) |

## Desde la línea de órdenes

`zxv` no tiene una opción para abrir el depurador: se abre con Alt+D. Lo que
sí se puede pedir al arrancar:

| Opción | Efecto |
|---|---|
| `--gdb PUERTO` | Arranca con el servidor GDB: la máquina espera parada a que GDB se conecte |
| `--strict` | El modo estricto |
| `--basic-debug PUERTO` | El servidor del depurador del BASIC, para la extensión de VS Code |

Las demás, en [Opciones de la línea de órdenes](../emulator.md#opciones-de-la-línea-de-órdenes).
