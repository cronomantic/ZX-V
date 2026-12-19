[English](../../en/hardware/board.md) · **Español**

# La placa

La placa de ZX-V lleva las dos Pico y todo lo que necesitan: HDMI, cuatro
puertos USB-A para el teclado, el ratón y los mandos (con un hub en la
placa), microSD, jack de audio, USB-C para la corriente, un reloj con su pila,
Wi-Fi y los mandos. Es la **revisión 2** (v0.2): mide 120 × 100 mm, es de dos
capas, y está pensada para que JLCPCB la haga **con casi todo montado** y
para meterla en una caja impresa en 3D. Cuando llega, solo te quedan por
soldar las dos Pico, tres LED y una tira de pines.

> **Fabricada y probada (diciembre de 2026):** pasa `boardtest`; el hub
> funciona con teclado, ratón y mando a la vez y enchufados en caliente; el
> Wi-Fi empareja y carga programas desde el PC; la tarjeta, el reloj, la
> carga y la actualización por J5 y desde la tarjeta, y que la Pico CPU
> vuelva a grabar a la Pico ULA. La caja está diseñada, pero nadie la ha
> impreso todavía. El diseño está en [`pcb/`](../../../pcb/) (KiCad), como
> hardware abierto: licencia CERN-OHL-W v2. Las revisiones anteriores, al
> final: [la 1](#la-revisión-1), la primera que se fabricó, y
> [la 1.1](#la-revisión-11-un-diseño-de-referencia-sin-fabricar), un diseño
> con piezas genéricas, sin fabricar.

![La cara de arriba de la placa, sin las Pico ni los LED. El frontal, con los
mandos, está abajo.](../../images/hardware-board-v2-top.png)

*La placa sin las Pico ni los LED, dibujada por KiCad. El frontal queda
abajo; algunos conectores solo se ven por sus pads. Los rótulos de la
serigrafía están en inglés (ver [Conectores y mandos](#conectores-y-mandos)).*

## Cómo pedirla a JLCPCB

Todo lo que hay que subir está en
[`pcb/fabrication_v2/`](../../../pcb/fabrication_v2/). Lo genera y lo
comprueba `pcb/tools/rev2/fabricate.py`; para pedirla no hace falta KiCad.

| Fichero | Qué es | Dónde va |
|---|---|---|
| `zxv-gerber.zip` | Los Gerber: cobre, máscara, serigrafía y pasta de las dos caras, el contorno y los taladros | La placa («Add gerber file») |
| `zxv-bom.csv` | La lista de piezas del montaje: 104 piezas, 36 números LCSC distintos | El montaje, «BOM file» |
| `zxv-cpl.csv` | Dónde va cada pieza y cómo va girada | El montaje, «CPL file» |
| `zxv-schematic.pdf` | El esquema, para consultarlo | No se sube |

Los nombres de los botones y opciones de abajo son los que usa la web de
JLCPCB (en inglés) mientras se escribe esto; pueden cambiar un poco.

### 1. La placa

1. En jlcpcb.com, empieza un pedido de PCB y sube `zxv-gerber.zip`. La web lee
   el tamaño de los ficheros: tiene que decir **2 capas, 120 × 100 mm**.
2. Elige estas opciones (lo demás, como venga):

   | Opción | Qué elegir |
   |---|---|
   | Base material | FR-4 |
   | Layers | 2 |
   | PCB thickness | 1,6 mm |
   | Surface finish | **HASL sin plomo** (*LeadFree HASL*) |
   | PCB color | El que quieras |
   | **Remove order number** | **Specify a location** |

   JLCPCB propone ahora OSP como acabado: cámbialo. Las Pico y los LED se
   sueldan a mano después, a veces mucho después, y OSP aguanta mal el tiempo
   y un segundo calentón. Si no hubiera HASL sin plomo, ENIG.
3. **El número de pedido.** JLCPCB imprime su número de pedido en la
   serigrafía. La placa tiene marcado el sitio **debajo de la Pico CPU**: el
   texto `JLCJLCJLCJLC`. Con *Specify a location* lo imprimen ahí, donde la
   Pico lo tapará. (Debajo de la Pico ULA hay otra marca, `WayWayWay`, para
   pedirla a PCBWay.)

### 2. El montaje

1. Activa **PCB Assembly** en el mismo pedido.
2. Elige el montaje **Economic**, por la cara de arriba (**Top side**), y
   cuántas placas quieres montadas.
3. Sube `zxv-bom.csv` como BOM y `zxv-cpl.csv` como CPL (el fichero de
   colocación).
4. En la lista de piezas, mira que **las 36 líneas tengan su pieza** y que
   todas estén **en existencias**. Van todas las SMD y, soldados a mano por
   JLCPCB, los dos pulsadores y el interruptor. Las Pico, los LED y las tiras
   de pines no salen: los sueldas tú.

Si una pieza está agotada, busca en el catálogo de JLCPCB una igual, del mismo
valor y encapsulado.

### 3. La vista previa de la colocación

JLCPCB coloca cada pieza según su propia huella, que no siempre está girada
como la de KiCad ni tiene el centro en el mismo sitio. El CPL ya corrige las
diferencias conocidas, pero **mira la vista previa de la colocación** antes de
pagar. Amplía y comprueba que:

- el punto del pin 1 de **U3** (el reloj, 8 patas), de **U4** (el hub USB, 28
  patas), de **Q1** y **D4** (3 patas) y de **D5 a D8** (las protecciones de
  los USB-A, 6 patas) cae sobre la marca del pin 1 de la placa;
- la raya de los diodos **D1, D2 y D3** queda del lado de la raya dibujada en
  la placa;
- el **USB-C** (J1), el zócalo de la **microSD** (J3), el **jack** (J8) y los
  cuatro **USB-A** (J4, J9, J10 y J11) caen bien sobre sus pads, y también el
  HDMI (J7) y el portapilas (BT1);
- el botón de los pulsadores **SW1** y **SW2** y la palanca del interruptor
  **SW3** miran hacia su borde: SW1 y SW3 hacia delante, SW2 hacia detrás.

Si una pieza sale girada, normalmente se puede girar en la propia vista
previa, o pedírselo a JLCPCB en las notas del pedido.

### Lo que cuesta

Además de las piezas, JLCPCB cobra una vez **por pedido** (no por placa) cada
pieza *Extended* que no sea *preferida*: aquí son quince (el portapilas, los
fusibles, el USB-C, la microSD, el USB-A, el HDMI, el jack, el hub, los
cristales, las protecciones USB, el condensador de 220 µF, los pulsadores y el
interruptor), a unos 3 dólares cada una, y una tarifa por soldar a mano los
pulsadores y el interruptor. Las cifras de verdad salen en el presupuesto de
la web.

## Las piezas que sueldas tú

| Ref. | Pieza | Cant. | LCSC | Notas |
|---|---|---|---|---|
| U1 | Raspberry Pi Pico 2 **W** | 1 | — | La Pico CPU (la del Wi-Fi), a la derecha. Su huella dice `Pico 2 W` |
| U2 | Raspberry Pi Pico 2 (sin W) | 1 | — | La Pico ULA, a la izquierda. Su huella dice `Pico 2 (no W)` |
| LED1 | LED de 3 mm, verde | 1 | C125082 | `SD` (la tarjeta) |
| LED2 | LED de 3 mm, azul | 1 | C779435 | `LINK` (el enlace entre las Pico) |
| LED3 | LED de 3 mm, rojo | 1 | C125081 | `POWER` (el encendido) |
| J5 | Tira de pines macho **acodada** de 1 × 3, 2,54 mm (cuerpo de 2,5 y pines de 6 mm) | 1 | C32713262 | `UART`: la carga remota desde el PC |
| J6 | Tira de pines macho de 1 × 4, 2,54 mm (opcional) | 1 | — | `I2C`: el bus del reloj |
| — | Pila de botón CR2032 | 1 | — | Va en BT1, que viene montado |

## Cómo se sueldan

En este orden: los LED y las tiras; las comprobaciones sin las Pico; el
firmware en cada Pico; las Pico, y la pila.

### Los LED

Los tres van tumbados en el borde de delante y asoman por los agujeros del
frontal de la caja: `POWER` (LED3, rojo) a la izquierda, junto al interruptor;
`SD` (LED1, verde) y `LINK` (LED2, azul) a la derecha, junto a `RESET`.

- Dobla las dos patas a 90° para que el LED quede paralelo a la placa, **a
  2 mm de ella**, con la punta hacia fuera del borde. Un separador de 2 mm
  bajo el cuerpo mientras sueldas lo deja siempre igual; esa altura hace que
  la punta salga por su agujero de la caja.
- **Ojo con la polaridad:** el cátodo (la pata más corta, del lado plano del
  reborde del LED) va al **pad cuadrado**.
- Cada color en su sitio: las resistencias están pensadas para cada uno.

### Las tiras

**J5** (3 pines, `UART`: `GND`, `TX`, `RX`) es una tira macho acodada en el
borde de detrás, entre `MODE` y el HDMI. Suéldala con el cuerpo de plástico
apoyado en la placa y los pines hacia fuera, perpendiculares al borde: con la
caja puesta quedan dentro de una ranura donde entra el conector del cable del
adaptador. Sirve para la carga remota (mandar programas desde el PC, depurar
el BASIC en la placa y servir la unidad `EXT:`; ver
[Cargar programas desde el PC](firmware.md#cargar-programas-desde-el-pc-j5))
y para actualizar el firmware sin tarjeta.

**J6** (4 pines, `I2C`: `3V3`, `GND`, `SDA`, `SCL`), detrás a la izquierda,
es opcional y queda dentro de la caja: una tira macho recta de 2,54 mm, con
el pin 1 en el pad cuadrado. Saca el bus del reloj, para mirarlo con un
analizador o para conectar un módulo de reloj DS3231, que se usa en lugar del
de la placa (los programas no usan el I2C).

### Antes de las Pico

Con un polímetro, sin nada enchufado y sin las Pico:

1. **Que no haya un cortocircuito.** Mide la resistencia entre los contactos
   de los extremos de un USB-A (el 1, 5 V, y el 4, masa): no tiene que estar
   cerca de 0 Ω. Los cuatro USB-A comparten esos 5 V.
2. **El encendido.** Enchufa un cargador USB-C (de 3 A; 2 A como mínimo) en
   `5 V`, detrás a la derecha. Con la palanca de SW3 a la **derecha** (`ON`)
   se enciende el LED rojo `POWER` y hay unos 5 V entre el contacto 1 y el 4
   de los USB-A; a la izquierda (`OFF`), el LED se apaga y hay 0 V.
3. **Lo que llega a cada Pico.** Encendida, en la huella de cada Pico, entre
   el pin 39 (VSYS) y el 38 (GND), el segundo y el tercero desde el lado del
   micro-USB por la columna del pin 40: algo menos de 5 V (un diodo de
   protección se come unas décimas de voltio).
4. Apaga y desenchufa el cargador.

### El firmware, antes de soldarlas

Cada Pico lleva el suyo: `zxv_cpu.uf2` en la Pico 2 W (la CPU) y
`zxv_ula_link.uf2` en la Pico 2 (la ULA), los mismos ficheros que para la
revisión 1 ([Cómo se carga en una Pico](firmware.md#cómo-se-carga-en-una-pico)).
**Cárgalo antes de soldarlas, y márcalas:** soldadas a ras, su micro-USB
queda pegado a la placa y el cable no entra. Después, el firmware se
actualiza desde la tarjeta o por J5
([Cómo se actualiza](firmware.md#cómo-se-actualiza)). Si al actualizar la
Pico ULA no contesta, la Pico CPU la vuelve a grabar por sus puntos de
depuración (SWD), que la placa une.

### Las Pico

**La orientación:** los componentes de la Pico hacia arriba y su **micro-USB
hacia el frontal**. La **Pico ULA (Pico 2) a la izquierda** y la **Pico CPU
(Pico 2 W) a la derecha**, vistas desde delante: la placa pone `ULA` y `CPU`
delante de cada una, y la huella de cada una, `Pico 2 (no W)` y `Pico 2 W`.
No las cambies: la antena de la Pico 2 W va sobre el hueco recortado de
detrás a la derecha, y sobre el cobre el Wi-Fi no funcionaría bien.

**Se sueldan a ras, por sus bordes almenados, y solo por arriba:**

1. Pon un poco de flux en los pads de la placa.
2. Apoya la Pico con cada medio agujero de su borde sobre su pad y suelda dos
   esquinas opuestas.
3. Mira que quede plana y centrada. Si no, recalienta una esquina y
   colócala.
4. Suelda el resto: el estaño baja por el medio agujero y moja el pad, que
   asoma por fuera de la Pico.
5. Repasa con lupa que no haya puentes entre pines vecinos.

**Los puntos de depuración (SWD)**, para que la Pico CPU pueda volver a grabar
a la ULA. Sin ellos todo funciona menos eso.

- **Pico ULA (Pico 2):** sus tres puntos están en el extremo de detrás, con
  medio agujero en el canto, como las patas: se sueldan igual.
- **Pico CPU (Pico 2 W):** sus tres puntos están en medio de la Pico (la
  antena ocupa el extremo): son agujeros con aro, y en la placa, debajo de
  cada uno, hay otro. Mete estaño desde arriba por el agujero de la Pico hasta
  que baje por el de la placa y se vea salir por debajo. El del medio es de
  masa y pide más calor. **No sueldes nada por debajo de la placa.**

**En zócalos o con tiras de pines** también funciona, menos el rescate por
SWD (los puntos de debajo de las Pico no llegan a la placa), y la caja
necesita la tapa alta ([La caja](#la-caja)).

### La pila

Mete una CR2032 en el portapilas (BT1, a la izquierda) con el **lado `+` (el
plano, el de las letras) hacia arriba**, como indica el `+` de la placa. Sin
ella la máquina funciona, pero al apagarla olvida la hora, el idioma y la
distribución del teclado.

## Lista de comprobación

- [ ] La placa montada no tiene puentes de estaño a la vista, sobre todo en
      el HDMI, el USB-C y el hub (U4).
- [ ] LED3 rojo en `POWER`, LED1 verde en `SD` y LED2 azul en `LINK`, a 2 mm
      de la placa, con el cátodo en el pad cuadrado.
- [ ] J5, acodada, con los pines hacia el borde de detrás; si la quieres, J6.
- [ ] Sin las Pico: ni un corto en los USB-A, y el LED `POWER` y los 5 V con
      `ON`.
- [ ] Cada Pico con su firmware: `zxv_cpu.uf2` en la Pico 2 W y
      `zxv_ula_link.uf2` en la Pico 2.
- [ ] La Pico 2 (ULA) a la izquierda y la Pico 2 W (CPU) a la derecha, con el
      micro-USB hacia delante, planas.
- [ ] Los 80 pines de las Pico soldados, sin puentes, y nada por debajo.
- [ ] Los seis puntos SWD: los tres del canto de la ULA y los tres agujeros
      de la CPU, con el estaño asomando por debajo.
- [ ] La CR2032 puesta, con el `+` hacia arriba.

## El primer encendido

1. Mete una tarjeta microSD y conecta la pantalla HDMI y un teclado USB.
2. **Enciende.** Se enciende el LED rojo `POWER`. El azul `LINK` parpadea una
   vez (el modo 0) y luego se queda encendido mientras la Pico ULA recibe
   imágenes de la Pico CPU. En la pantalla sale el BASIC.
3. **Pruébala:** `PRINT 6*7`, luego `CAT` (el LED verde `SD` se enciende
   mientras lee la tarjeta) y `BEEP 1,0` para el sonido.
4. **La prueba de la placa:** `LOAD "ROM:boardtest"` comprueba, uno a uno, lo
   que ve un programa: el monitor, el reloj, la tarjeta, el teclado, los
   mandos, el ratón y el sonido (teclas 1, 2 y 3). Pulsa `MODE` para ver
   cambiar la línea del vídeo y Esc para volver. Con **P**, las paletas
   ([en la revisión 1](board-rev1.md#el-primer-encendido) está qué mirar).
5. **El hub:** enchufa un aparato en cada uno de los cuatro USB-A, y luego
   todos a la vez. Enchufar y quitar un mando con la máquina en marcha no la
   reinicia.
6. **El Wi-Fi:** en **EDIT > Wi-Fi**, elige tu red y empareja el PC
   ([Cargar programas por Wi-Fi](firmware.md#cargar-programas-por-wi-fi-pico-2-w)).

Si algo no funciona, mira [Qué mirar](firmware.md#si-no-hay-imagen-o-no-hay-sonido).

## La caja

Una caja impresa en 3D, de 125 × 105 mm, en dos piezas: la base, donde apoya
la placa, y la tapa, que se juntan a la altura de la cara de arriba de la
placa. La tapa sube en cuña hacia detrás. Hay dos tapas para la misma base;
elige la de tus Pico:

| Fichero | Para | Alto de la caja |
|---|---|---|
| `zxv-caja-base` | Todas | La base, 6,6 mm |
| `zxv-caja-tapa` | Las Pico soldadas a ras | De 16,9 mm delante a 21,9 detrás |
| `zxv-caja-tapa-zocalo` | Las Pico en zócalos o con tiras de pines | De 20,8 mm delante a 25,8 detrás |

Están en [`pcb/fabrication_v2/caja/`](../../../pcb/fabrication_v2/caja/), en
STEP y en STL, con unas vistas en PNG para ver cómo queda.

- **Cómo se imprime:** con las reglas de diseño de JLC3DP para una pieza de
  ese tamaño (pared de 2 mm y 0,5 de holgura con la placa), que valen para
  cualquier servicio de impresión y para resina, nailon o filamento.
- **Cómo se cierra:** cuatro tornillos M3 × 10 por debajo, que pasan por la
  base y por los taladros de las esquinas de la placa y roscan en la tapa (en
  un taladro guía de 2,5 mm: tornillo para plástico o de rosca chapa).
- **Los conectores llegan a la cara de fuera** de la caja: la placa se diseñó
  para ella. El USB-C no llega: su agujero es del tamaño del cuerpo del
  enchufe, 13 × 7 mm. Si el de tu cable es más grueso, cambia `TAPON_USBC`, al
  principio de [`pcb/tools/rev2/caja.py`](../../../pcb/tools/rev2/caja.py), y
  vuelve a generar la caja (la receta está en el guion).
- **La tira `UART` (J5)** queda dentro de una ranura de la cara de detrás: el
  cable del adaptador se enchufa sin abrir la caja.
- **La microSD** queda un poco por dentro del lado derecho, con un rebaje
  redondeado para llegar a ella con el dedo. Los pulsadores y el interruptor
  asoman; los LED se ven por sus agujeros.

> **Sin imprimir todavía.** Las medidas salen del modelo de la placa, de las
> hojas de datos y de una placa montada, y el modelo comprueba que la caja no
> toca ninguna pieza, pero no se ha probado una impresa.

## Conectores y mandos

| Rótulo | Dónde | Pieza | Qué es |
|---|---|---|---|
| `5 V` | Detrás, a la derecha | J1, USB-C | La corriente: un cargador USB-C de 5 V y 3 A (2 A como mínimo). Solo corriente, sin datos |
| `AUDIO` | Detrás, tras la CPU | J8, jack de 3,5 mm | El sonido estéreo, a nivel de línea, siempre |
| `HDMI` | Detrás, tras la ULA | J7 | La pantalla: la imagen, y el sonido en el modo HDMI |
| `UART` `GND` `TX` `RX` | Detrás, entre el HDMI y `MODE` | J5 | La carga remota: programas desde el PC con `zxv-link` y un adaptador USB-serie de 3,3 V ([cómo](firmware.md#cargar-programas-desde-el-pc-j5)). `TX` es la salida de la Pico |
| `MODE` | Detrás, a la izquierda | SW2 | Una pulsación corta cambia el modo de vídeo; apretado un segundo, enseña o quita la página de diagnóstico; apretado al encender, el modo seguro |
| `I2C` `3V3` `GND` `SDA` `SCL` | Detrás, a la izquierda, dentro de la caja | J6 (opcional) | El bus I2C del reloj, a 3,3 V: para mirarlo con un analizador o para un módulo de reloj DS3231. Los programas no usan el I2C |
| `OFF` `ON` | Delante, en la esquina izquierda | SW3 | El encendido: con la palanca a la derecha, encendida; a la izquierda, apagada |
| `POWER` | Delante, a la izquierda | LED3, rojo | Encendido mientras la placa tiene corriente |
| `USB` | Delante, en el centro (dos) y uno en cada lado | J4, J9, J10, J11, USB-A | Teclado, ratón y mandos, por el hub de la placa (y más con otro hub). Con un fusible común de 2 A |
| `SD` | Delante, a la derecha | LED1, verde | Encendido mientras la máquina usa la tarjeta o el reloj |
| `LINK` | Delante, a la derecha | LED2, azul | Al arrancar parpadea el número del modo más uno; luego, encendido mientras llegan imágenes de la Pico CPU, parpadeando si algunas llegan con errores y apagado si no llega ninguna |
| `RESET` | Delante, en la esquina derecha | SW1 | Reinicia las dos Pico, como apagar y encender |
| `microSD` | Lateral derecho | J3 | La tarjeta SD (se empuja para meterla y otra vez para sacarla) |
| `+` | Lateral izquierdo, dentro | BT1 | La pila del reloj, con el `+` hacia arriba |
| `ULA` *video & sound* | En el centro, a la izquierda | U2 | La Pico ULA (Pico 2) |
| `CPU` *BASIC & programs* | En el centro, a la derecha | U1 | La Pico CPU (Pico 2 W) |

Para arrancar en el modo de vídeo seguro, mantén apretado `MODE` mientras
enciendes, o mientras pulsas y sueltas `RESET`.

## La revisión 1

La primera placa que se fabricó (v0.1), probada en noviembre de 2026: 100 ×
100 mm, dos Pico 2, un solo USB-A, sin Wi-Fi, sin LED de encendido y sin
rescate por SWD; los mandos y los LED, delante, y las Pico se pueden soldar o
poner en zócalos. Tiene su caja impresa en 3D. Cómo pedirla, montarla y
encenderla está en su página: [La revisión 1 de la placa](board-rev1.md).

## La revisión 1.1: un diseño de referencia, sin fabricar

> **Nadie ha fabricado ni probado todavía esta placa.** La revisión 1.1 es
> solo un diseño: sus ficheros pasan las comprobaciones del diseño, pero no se
> ha pedido, montado ni encendido ninguna. Si la haces, nadie la habrá
> probado antes: revísalo todo antes de pedirla.

La revisión 1.1 es el modelo básico, para quien quiera hacer ZX-V **con piezas
genéricas y cualquier fabricante de placas**. Es la [revisión 1](board-rev1.md)
(100 × 100 mm, dos capas, los mismos circuitos y el mismo firmware), sin el hub de la 2,
con estos cambios:

- **Mejor alimentación del USB:** un fusible rearmable de 2 A y un chip de
  protección USBLC6-2SC6 en el puerto USB-A, y más condensadores en sus 5 V
  (220 µF + 22 µF).
- **Un reinicio más firme:** un condensador de 100 nF en cada extremo de la
  línea del reinicio.
- **Un LED rojo de encendido** (`POWER`) junto al interruptor; el del enlace
  (`LINK`) pasa a ser azul.
- **Los pads de depuración (SWD) de cada Pico, unidos a la otra**, para que
  una Pico pueda reprogramar a la otra por su puerto de depuración.
- **Pensada para una caja impresa en 3D:** los conectores llegan a la cara de
  fuera de una pared de 2 mm. La caja va incluida: base y tapa en STEP y STL,
  con cuatro tornillos M3 × 10.
- **La Pico CPU puede ser una Pico 2 o una Pico 2 W.** Las Pico van soldadas a
  ras: cárgales el firmware antes de soldarlas ([Las Pico](#las-pico)).
  Una Pico 2 W también puede ir en zócalos, con una tapa más alta para la
  caja.
- **Los mandos cambian de sitio:** `MODE` y la tira `UART` (ahora acodada)
  van detrás; `POWER`, `RESET`, `SD` y `LINK`, delante. Los rótulos están en
  inglés.
- **Todas las piezas se sueldan a mano** (pasivos de 0805 y 1206, SOT-23,
  SOIC; lo más fino, el conector HDMI, con las patas a 0,5 mm). Cada una va con el número de su fabricante y al menos dos fuentes
  (LCSC y Mouser o DigiKey).

| | Dónde |
|---|---|
| Proyecto de KiCad | [`pcb/ZX-V/ZX-V_v1.1/`](../../../pcb/ZX-V/ZX-V_v1.1/) |
| Ficheros para fabricarla | [`pcb/fabrication_v1.1/`](../../../pcb/fabrication_v1.1/): los Gerber, la lista de piezas y las posiciones en el formato que pide PCBWay (valen para cualquier montador), el plano de montaje y el esquema. En `jlcpcb/`, lo mismo para JLCPCB. Su README dice qué es cada fichero |
| La caja | [`pcb/fabrication_v1.1/caja/`](../../../pcb/fabrication_v1.1/caja/) |
| Los scripts | [`pcb/tools/rev1_1/`](../../../pcb/tools/rev1_1/) |
