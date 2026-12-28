[English](../../en/hardware/README.md) · **Español**

# Construir el hardware

ZX-V no es solo un emulador: puedes construir la máquina de verdad y
enchufarla a la tele. Está hecha con dos placas **Raspberry Pi Pico 2** (en la
placa, la de la CPU es una Pico 2 W, con Wi-Fi), unos cuantos conectores y unas decenas de piezas pequeñas. No hace falta programar
nada: el software de las dos Pico viene listo para copiarlo en ellas.

> **Estado.** **Las placas funcionan**, con las dos Pico juntas: arrancan en
> el BASIC en una pantalla HDMI, y el programa `boardtest` pasa la imagen y
> las paletas, el sonido, el teclado USB, los mandos, el ratón, el botón del
> modo y el reloj (con su pila, guarda la hora apagada), y la tarjeta microSD
> lee, guarda y actualiza el firmware. Por la tira J5 también funcionan la
> carga de programas desde el PC, la unidad `EXT:` y la actualización del
> firmware sin tarjeta. La revisión 2 de la placa, la recomendada, añade el
> Wi-Fi y un hub con cuatro USB-A, también probados. En una protoboard nadie
> ha montado todavía la máquina. Si la montas ahora, serás de los primeros:
> lee con calma [La placa](board.md).

## Qué necesitas

- **Dos Raspberry Pi Pico 2.** Tienen que ser Pico **2** (con el chip
  RP2350): la Raspberry Pi Pico original no puede con el firmware. Para la
  placa, una **Pico 2 W** (la CPU, con Wi-Fi) y una **Pico 2** (la ULA).
- **La placa**, pedida a JLCPCB ya montada, y las pocas piezas que sueldas tú
  ([La placa](board.md)). O, en su lugar, una protoboard y las piezas de
  [En una protoboard](protoboard.md).
- **El firmware**: dos ficheros `.uf2`, uno para cada Pico
  ([El firmware](firmware.md)).
- **Una pantalla con entrada HDMI** (una tele o un monitor) y un cable HDMI.
- **Un teclado USB.** Si quieres, también un ratón USB y hasta cuatro mandos
  USB: la placa tiene cuatro puertos USB-A (con más aparatos, un hub).
- **Una tarjeta microSD**, para guardar tus programas y cargar otros.
- **Un cargador de móvil USB-C** de 5 V que dé 3 A (2 A como mínimo), con su
  cable.
- Si quieres, **unos altavoces con amplificador** para la salida de audio, y
  **una pila de botón CR2032** para que el reloj no pierda la fecha y la hora.
- Si quieres, **un adaptador USB-serie de 3,3 V** para la tira J5 de la
  placa: con él mandas programas desde el PC y los ejecutas sin sacar la
  tarjeta, depuras el BASIC en la placa y sirves una carpeta del PC como la
  unidad `EXT:` ([Cargar programas desde el PC](firmware.md#cargar-programas-desde-el-pc-j5)).
- Con la Pico 2 W de la CPU, todo eso va también por **Wi-Fi**, sin cables,
  con el mismo firmware ([Cargar programas por
  Wi-Fi](firmware.md#cargar-programas-por-wi-fi-pico-2-w)).
- Soldador, estaño, y un ordenador con un cable micro-USB para cargar el
  firmware en las Pico.
- Si quieres, **la caja**, impresa en 3D ([La caja](board.md#la-caja)).

## Dos maneras de montarla

| | La placa (lo recomendado) | Una protoboard |
|---|---|---|
| Qué es | Una placa de 120 × 100 mm con todo, pensada para una caja impresa en 3D | Las dos Pico y unos módulos, cableados a mano |
| Qué se suelda | Solo las dos Pico, tres LED y la tira J5 para la carga remota (la pila va a presión en su portapilas) | Muchos cables; el HDMI y el enlace entre las Pico piden cables cortos y ordenados |
| Conectores | HDMI, cuatro USB-A con un hub, microSD, jack de audio, USB-C para la corriente, reloj y Wi-Fi | Placas de conexión (*breakouts*) y módulos |
| Estado | **Funciona**: pasa `boardtest`, usa la tarjeta microSD, guarda la hora con la pila, carga programas por J5 y por Wi-Fi, se actualiza por J5 o desde la tarjeta, y el hub va con varios aparatos a la vez | Cada Pico probada por separado; el cableado de las dos juntas en una protoboard, **todavía no** (juntas funcionan en la placa) |
| Guía | [La placa](board.md) | [En una protoboard](protoboard.md) |

Las dos llevan el mismo firmware y funcionan igual.

## Qué hace cada Pico

Las dos Pico se reparten el trabajo como los chips del Spectrum original. La
**Pico CPU** es el ordenador en sí: ejecuta el BASIC y tus programas, y se
ocupa del teclado, el ratón y los mandos (por los puertos USB-A), de la tarjeta
SD y del reloj. La **Pico ULA** hace la imagen y el sonido: recibe de la Pico
CPU cada imagen terminada, la manda a la pantalla por HDMI, y saca el sonido
por el HDMI y por el jack de audio. Además lleva el pulsador del modo de vídeo
y el LED del enlace. Se hablan por un bus de 8 bits y unos pocos cables más.
Para tus programas solo hay una máquina: no notan que haya dos chips.

![Las dos Pico: qué va conectado a cada una y lo que va de una a otra](../../images/hardware-picos-es.svg)

## Cómo se conecta

### La pantalla (HDMI)

Enchufa cualquier tele o monitor HDMI al conector **HDMI**. La imagen es
siempre de 640 × 480 a 60 Hz, un modo que toda pantalla HDMI tiene que
aceptar, y la Pico ULA tiene dos modos de salida:

| Modo | Salida | Sonido en la pantalla | El LED del enlace parpadea al arrancar |
|---|---|---|---|
| 0 | HDMI (el de partida) | Sí | Una vez |
| 1 | DVI (el **modo seguro**) | No | Dos veces |

- **Una pulsación corta del pulsador del modo** (`MODE`; `MODO` en la
  revisión 1) pasa al otro modo. La Pico ULA se
  reinicia con él (el BASIC sigue a lo suyo) y lo recuerda al apagar.
- **Apretado un segundo**, enseña o quita la página de diagnóstico (ver
  [El firmware](firmware.md#la-página-de-diagnóstico)).
- **Si lo mantienes apretado al encender**, arranca en el modo seguro, solo esa
  vez. Lo acepta cualquier pantalla, también los monitores DVI antiguos que no
  admiten HDMI.
- Los programas no pueden cambiar el modo; solo leerlo.

### El sonido

El sonido sale por el HDMI (en el modo 0) y, siempre, por el **jack
estéreo de 3,5 mm** (rotulado `AUDIO`). El jack da nivel de línea: conecta unos
altavoces con amplificador, un amplificador o la entrada de audio de la tele.
Unos auriculares necesitan un amplificador.

### Teclado, ratón y mandos

Van a cualquiera de los cuatro puertos **USB-A** de la placa (dos delante y
uno en cada lado; la revisión 1 tiene uno, delante). Para más aparatos, un hub
USB (mejor si tiene alimentación propia). ZX-V entiende los teclados y ratones USB normales
y la mayoría de los mandos. Con un mando y sin teclado, a los 3 segundos de
encenderla abre sola el [menú de arranque](../basic/editor.md#el-menú-de-arranque),
que se maneja con el mando (desde la 1.3.0).

- **Ctrl+Alt+F1**, **F2** y **F3** eligen la distribución del teclado:
  española, británica o de EE. UU. La máquina la recuerda.
- **Ctrl+Alt+Supr** es el reinicio de emergencia: reinicia la máquina, como
  al encenderla, aunque un programa se haya colgado. El programa en BASIC que
  no hayas guardado se pierde.
- **Ctrl+Alt+F12** enseña o quita la página de diagnóstico (ver
  [El firmware](firmware.md#la-página-de-diagnóstico)).

Los aparatos USB se pueden enchufar y quitar con la máquina encendida. Con un
hub sin alimentación propia, lo que tira mucha corriente (un mando de Xbox, o el hub
entero con lo suyo) puede reiniciar la máquina entera al enchufarlo o
quitarlo: conéctalo antes de encender ([La
máquina](../machine.md#los-dispositivos-de-entrada) lo cuenta).

En [La máquina](../machine.md) se explica cómo ven los programas el teclado,
el ratón y los mandos.

### La tarjeta SD

Mete una tarjeta microSD en la ranura del lateral derecho. Puede estar en FAT,
FAT32 o exFAT (como vienen de fábrica), de cualquier tamaño. Se puede sacar y
volver a meter con la máquina encendida. En la placa la máquina se da cuenta
enseguida: la tarjeta que entra queda lista, y un fichero que estuviera abierto
al sacarla solo se puede cerrar (lo que ya se había escrito en él se queda).
Cierra tus ficheros antes de sacarla.
El LED verde **SD** se enciende mientras la máquina lee o escribe en ella.

Los ejemplos de serie no están en la tarjeta: están en la unidad `ROM:`, que
va dentro del firmware de la Pico CPU.

### La corriente

Enchufa un cargador USB-C al conector **5 V** de detrás, y pasa el interruptor
(delante, a la izquierda) a la derecha, a `ON`; a la izquierda es `OFF`. Con un
cargador de 3 A sobra, y con uno de 2 A basta: la máquina entera gasta menos
de 1 A con unos pocos aparatos USB, y el Wi-Fi tiene picos al transmitir. El USB-C solo lleva corriente, no datos.

### El reloj y el idioma

La placa tiene un reloj con una pila CR2032. Con la máquina apagada conserva la
fecha y la hora (con ellas se fechan los ficheros que guardas), el idioma de la
máquina y la distribución del teclado. Para ponerlo en hora, abre el menú del
editor (EDIT, la tecla Tab) y elige **Fecha y hora** ([cómo
funciona](../basic/editor.md#la-fecha-y-la-hora)), o usa `CLOCK` en el BASIC,
por ejemplo `CLOCK 2026,10,20,18,30` (año, mes, día, hora y minutos).

La máquina empieza en **inglés**. Para pasar al español, `LANGUAGE "es"`; con
la pila puesta, se recuerda.

## En esta sección

- **[La placa](board.md)**: la revisión 2, cómo pedirla montada a JLCPCB,
  las piezas que sueldas tú, una lista de comprobación, el primer encendido,
  la caja y qué es cada conector y cada mando; y la revisión 1.1, con piezas
  genéricas para cualquier fabricante (diseñada, sin fabricar todavía).
- **[La revisión 1 de la placa](board-rev1.md)**: la primera que se fabricó,
  con un solo USB-A y sin Wi-Fi.
- **[El firmware](firmware.md)**: dónde están los `.uf2`, cómo se cargan en
  cada Pico, cómo se actualizan, cómo compilarlos y qué mirar si no hay imagen
  o no hay sonido.
- **[En una protoboard](protoboard.md)**: ZX-V sin la placa, con el cableado
  entre las dos Pico y a cada conector.
- **[El protocolo](protocol.md)**: lo que viaja por J5, para quien quiera
  hacer su propio servidor de la unidad `EXT:` o hablar con la placa.
