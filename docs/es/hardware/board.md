[English](../../en/hardware/board.md) · **Español**

# La placa

La placa de ZX-V lleva las dos Pico y todo lo que necesitan: HDMI, USB-A para
el teclado, microSD, jack de audio, USB-C para la corriente, un reloj con su
pila y los mandos del frontal. Mide 100 × 100 mm, es de dos capas, y está
pensada para que JLCPCB la haga **con todas las piezas pequeñas de montaje
superficial (SMD) ya soldadas**. Cuando llega, solo te quedan por soldar las
dos Pico y unas pocas piezas grandes de agujero pasante.

> **Las primeras placas ya están hechas y una se ha probado:** con las dos
> Pico juntas pasa `boardtest`, usa la tarjeta microSD, guarda la hora con la
> pila del reloj y carga y se actualiza por J5. Si la pides, comprueba todo lo
> que dice esta página. El diseño está en [`pcb/`](../../../pcb/) (KiCad), como hardware
> abierto: licencia CERN-OHL-W v2. Hay también una [revisión 1.1](#la-revisión-11-un-diseño-de-referencia-sin-fabricar)
> con piezas genéricas, para cualquier fabricante: diseñada, pero sin fabricar todavía.

![La cara de arriba de la placa, sin las Pico. El frontal, con los mandos,
está abajo.](../../images/hardware-board-top.png)

*La placa sin las Pico, dibujada por KiCad. El frontal queda abajo; algunos
conectores solo se ven por sus pads. Los rótulos de la serigrafía están en
español (ver [Conectores y mandos](#conectores-y-mandos)).*

## Cómo pedirla a JLCPCB

Todo lo que hay que subir está en
[`pcb/fabrication/`](../../../pcb/fabrication/). Lo genera y lo comprueba
`pcb/tools/fabricate.py`; para pedirla no hace falta KiCad.

| Fichero | Qué es | Dónde va |
|---|---|---|
| `zxv-gerber.zip` | Los Gerber: cobre, máscara, serigrafía y pasta de las dos caras, el contorno y los taladros | La placa («Add gerber file») |
| `zxv-bom.csv` | La lista de piezas del montaje: 76 piezas, 28 números LCSC distintos | El montaje, «BOM file» |
| `zxv-cpl.csv` | Dónde va cada pieza y cómo va girada | El montaje, «CPL file» |
| `zxv-schematic.pdf` | El esquema, para consultarlo | No se sube |

Los nombres de los botones y opciones de abajo son los que usa la web de
JLCPCB (en inglés) mientras se escribe esto; pueden cambiar un poco.

### 1. La placa

1. En jlcpcb.com, empieza un pedido de PCB y sube `zxv-gerber.zip`. La web lee
   el tamaño de los ficheros: tiene que decir **2 capas, 100 × 100 mm**.
2. Elige estas opciones (lo demás, como venga):

   | Opción | Qué elegir |
   |---|---|
   | Base material | FR-4 |
   | Layers | 2 |
   | PCB thickness | 1,6 mm |
   | Surface finish | HASL sin plomo (*lead-free*) |
   | PCB color | El que quieras |
   | **Remove order number** | **Specify a location** |

3. **El número de pedido.** JLCPCB imprime su número de pedido en la
   serigrafía. La placa tiene marcado el sitio **debajo de la Pico CPU**: el
   texto `JLCJLCJLCJLC`. Con *Specify a location* lo imprimen ahí, donde la
   Pico lo tapará; si dejas lo que viene, lo ponen donde quieren, a lo mejor
   en pleno frontal. (Debajo de la Pico ULA hay otra marca, `WayWayWay`, para
   pedirla a PCBWay.)

### 2. El montaje

1. Activa **PCB Assembly** en el mismo pedido.
2. Elige el montaje **Economic**, por la cara de arriba (**Top side**). Todo
   lo que se monta es SMD y está arriba, así que vale el barato. Elige cuántas
   placas quieres montadas.
3. Sube `zxv-bom.csv` como BOM y `zxv-cpl.csv` como CPL (el fichero de
   colocación).
4. En la lista de piezas, mira que **las 28 líneas tengan su pieza** y que
   todas estén **en existencias**. Las Pico, los pulsadores, el interruptor,
   los LED y las tiras de pines no salen: los sueldas tú, así que no van en
   los ficheros.

Si una pieza está agotada, busca en el catálogo de JLCPCB una igual, del mismo
valor y encapsulado. Por ejemplo, si se agotaran las ocho resistencias de
240 Ω del HDMI (C17572), valdría cualquier otra de 240 Ω con el mismo
encapsulado 0805.

### 3. La vista previa de la colocación

JLCPCB coloca cada pieza según su propia huella, que no siempre está girada
como la de KiCad ni tiene el centro en el mismo sitio. El CPL ya corrige las
diferencias conocidas, pero **mira la vista previa de la colocación** antes de
pagar. Amplía y comprueba que:

- el punto del pin 1 de **U3** (el chip del reloj, de 8 patas), de **Q1** y de
  **D4** (de 3 patas cada uno) cae sobre la marca del pin 1 de la placa;
- la raya de los diodos **D1, D2 y D3** queda del lado de la raya dibujada en
  la placa;
- el **USB-C** (J1), el zócalo de la **microSD** (J3) y el **jack** (J8)
  caen bien sobre sus pads, y también el HDMI (J7), el USB-A (J4) y el
  portapilas (BT1).

Si una pieza sale girada, normalmente se puede girar en la propia vista
previa, o pedírselo a JLCPCB en las notas del pedido.

### Lo que cuesta

Las piezas salen por unos 5 dólares por placa (sin las Pico). Además, JLCPCB
cobra una vez **por pedido** (no por placa) cada pieza *Extended* que no sea
*preferida*: aquí son ocho (el portapilas, los dos fusibles, el USB-C, la
microSD, el USB-A, el HDMI y el jack), a unos 3 dólares cada una. En un pedido
de 5 placas, unos 5 dólares por placa. Son cifras aproximadas: las de verdad salen
en el presupuesto de la web.

### Sin el montaje de JLCPCB

Todas las piezas SMD se pueden soldar a mano: las resistencias y los
condensadores son de 0805 (un tamaño cómodo) con pads largos, los chips tienen
las patas a la vista, y solo el cristal del reloj es pequeño (3,2 × 1,5 mm, dos
pads; con flux se suelda bien). También puedes pedir el stencil con las placas
y usar una placa caliente o un horno: todo lo SMD está en la cara de arriba.
Los mismos números LCSC de `zxv-bom.csv` valen en LCSC o en cualquier tienda.

## Las piezas que sueldas tú

| Ref. | Pieza | Cant. | LCSC | Notas |
|---|---|---|---|---|
| U1, U2 | Raspberry Pi Pico 2 | 2 | — | U1 es la Pico CPU; U2, la Pico ULA |
| (U1, U2) | Tira de pines macho de 1 × 20, 2,54 mm | 4 | C50981 | No hacen falta si sueldas las Pico por sus bordes, o si tus Pico ya las traen |
| (U1, U2) | Tira de pines hembra de 1 × 20, 2,54 mm (opcional) | 4 | — | Zócalos, para poder quitar las Pico; con las tiras macho en las Pico |
| SW1, SW2 | Pulsador de 6 × 6 mm en ángulo recto (Omron B3F-3152) | 2 | C231320 | RESET y MODO |
| SW3 | Interruptor deslizante en ángulo recto (Shou Han SK12D07VG4) | 1 | C393937 | El encendido (`OFF` / `ON`) |
| LED1 | LED de 3 mm, verde difuso (Lite-On LTL-4231N) | 1 | C125082 | SD |
| LED2 | LED de 3 mm, rojo difuso (Lite-On LTL-4221N) | 1 | C125081 | ENLACE |
| J5 | Tira de pines macho de 1 × 3, 2,54 mm (opcional) | 1 | — | UART |
| J6 | Tira de pines macho de 1 × 4, 2,54 mm (opcional) | 1 | — | I2C |
| — | Pila de botón CR2032 | 1 | — | Va en BT1, que viene montado |

## Cómo se sueldan

Primero lo bajo del frontal, luego las tiras opcionales y, al final, las Pico.

### Los mandos y LED del frontal

Los cinco van en el borde de delante y asoman por él, para salir por los
agujeros del frontal de una caja. Son piezas en ángulo recto que van tumbadas
sobre la placa.

- **Los pulsadores (SW1, SW2)**: mételos hasta el fondo, con el cuerpo hasta
  el borde; el botón asoma unos 4 mm. Las patas solo entran de una manera.
- **El interruptor (SW3)**: mételo hasta el fondo y suelda sus tres patas y
  sus dos pestañas de sujeción. La palanca asoma unos 3,4 mm. Visto desde
  delante, con la palanca a la **derecha** está encendido y a la **izquierda**,
  apagado: la placa pone `OFF` encima de la mitad izquierda y `ON` encima de
  la derecha.
- **Los LED (LED1 verde, LED2 rojo)**: van tumbados, apuntando hacia fuera
  del borde. Dobla las dos patas en ángulo recto para que el LED quede
  paralelo a la placa, a unos 2 mm de ella, con la punta saliendo 1 mm del
  borde. **Ojo con la polaridad:** el cátodo (la pata más corta, del lado
  plano del reborde del LED) va al **pad cuadrado**. No los cambies: el verde
  es LED1 (`SD`) y el rojo, LED2 (`ENLACE`).

### Las tiras opcionales

**J5** (3 pines, `UART`) y **J6** (4 pines, `I2C`) están detrás a la derecha.
Solo hacen falta para la carga remota (J5: mandar programas desde el PC,
depurar el BASIC en la placa y servir la unidad `EXT:`; ver
[Cargar programas desde el PC](firmware.md#cargar-programas-desde-el-pc-j5))
o para mirar el bus del reloj con un analizador, o conectar un módulo de reloj
DS3231, que se usa en lugar del de la placa (J6; los programas no usan el I2C).
Tiras macho rectas de 2,54 mm.

### Las Pico

La huella admite las Pico de tres maneras:

- **En zócalos** (lo recomendado en una placa que estás probando): suelda dos
  tiras hembra de 1 × 20 en los agujeros de la placa, y dos tiras macho en la
  Pico (o cómprala con ellas puestas). La Pico se enchufa y se quita sin
  desoldar nada: puedes cambiarla por otra, intercambiar las dos o medir la
  placa sin ellas. Queda más alta, a unos 8,5 mm de la placa: mírala si la vas
  a meter en una caja.
- **Con tiras de pines**: las tiras macho de la Pico, soldadas directamente en
  los agujeros de la placa. La Pico queda un poco separada de la placa.
- **Por sus bordes almenados**: apoya la Pico sobre la placa, cada medio
  agujero sobre su pad, y suelda los dos lados. La mitad de soldaduras y la
  más baja; la más difícil de quitar.

**Para que queden rectas**, usa la placa de plantilla: mete las tiras en sus
agujeros (en los zócalos, las hembra con las macho encajadas), apoya la Pico
encima y suelda primero las cuatro esquinas por arriba. Mira que la Pico queda
plana, suelda el resto y luego, con la Pico puesta para que no se tuerzan, las
tiras por debajo de la placa, también empezando por las esquinas. Hazlo sin
nada enchufado y repasa con lupa que no haya puentes entre pines vecinos.

**La orientación:** los componentes de la Pico hacia arriba y su **conector
micro-USB hacia el frontal** (hacia el USB-A y los pulsadores). La **Pico ULA
va a la izquierda** y la **Pico CPU a la derecha**, vistas desde delante; la
placa pone `ULA` y `CPU` delante de cada una.

Las dos Pico son iguales hasta que llevan su firmware. **Si las sueldas
directamente** (con tiras de pines o por sus bordes), **cárgales el firmware
antes** y márcalas, CPU o ULA ([Cómo se carga en una Pico](firmware.md#cómo-se-carga-en-una-pico)):
así sabes que cada una arranca y acepta su firmware antes de que quitarla
cueste, y no tienes que cargarla después con la placa encendida. En zócalos da
igual: las sacas y las cargas cuando quieras. Ya soldadas también se puede: el
micro-USB y el botón BOOTSEL quedan a mano.

### La pila

Mete una CR2032 en el portapilas (`CR2032`, en el lateral derecho) con el
**lado `+` (el plano, el de las letras) hacia arriba**, como indica el `+` de
la placa. Sin ella la máquina funciona, pero al apagarla olvida la hora, el
idioma y la distribución del teclado.

### Un condensador en el USB-A (recomendado)

Con un hub sin alimentación propia, enchufar o quitar algo que tira mucha
corriente (un mando de Xbox, o el hub entero con lo suyo) puede bajar un
instante la tensión de la placa y reiniciar la máquina entera. Un condensador
electrolítico en el USB-A lo evita; está probado en la placa con uno de
220 µF:

- **Cuál:** un electrolítico de 100 a 220 µF y 10 V o más.
- **Dónde:** en la cara de arriba, detrás de `J4` (el USB-A), soldado a las
  colas de sus patillas 1 (VBUS) y 4 (GND), que quedan a 7 mm. Mirando el
  puerto de frente, la 1 es la de la izquierda: ahí va la pata **+**; la 4, a
  la derecha, la **−**. Entre ellas, muy cerca, están las de los datos (2 y
  3): que el estaño no las toque.
- **Con cuidado:** justo detrás de los pads están los diodos de protección
  `D5` y `D6`: tápalos con cinta aislante y apoya el condensador encima. Nada
  por debajo de la placa (tiene que apoyar plana) ni en las Pico.

La [revisión 1.1](#la-revisión-11-un-diseño-de-referencia-sin-fabricar) ya lo
lleva en la placa.

## Lista de comprobación

- [ ] La placa montada no tiene puentes de estaño a la vista, sobre todo en
      el HDMI y el USB-C.
- [ ] SW1 (`RESET`) y SW2 (`MODO`), hasta el fondo y soldados.
- [ ] SW3 (`OFF` / `ON`) soldado, con sus pestañas.
- [ ] LED1 verde en `SD`, LED2 rojo en `ENLACE`, con el cátodo en el pad
      cuadrado.
- [ ] Si las quieres: J5 y J6.
- [ ] Cada Pico con su firmware: `zxv_cpu.uf2` en la Pico CPU y
      `zxv_ula_link.uf2` en la Pico ULA.
- [ ] La Pico ULA a la izquierda, la Pico CPU a la derecha, con el micro-USB
      hacia delante.
- [ ] Los 80 pines de las Pico soldados (40 cada una), o en sus zócalos con
      los 80 de los zócalos soldados.
- [ ] La CR2032 puesta, con el `+` hacia arriba.

## El primer encendido

Las primeras comprobaciones, **antes de soldar las Pico**, con un polímetro.

1. **Que no haya un cortocircuito.** Sin nada enchufado, mide la resistencia
   entre los dos contactos de los extremos del puerto USB-A (5 V y masa). No
   tiene que estar cerca de 0 Ω.
2. **El interruptor.** Enchufa el cargador USB-C y mide la tensión entre esos
   mismos dos contactos del USB-A: unos 5 V con la palanca a la derecha (`ON`)
   y 0 V a la izquierda (`OFF`). También puedes medir, en la huella de cada
   Pico, entre el pin 39 (VSYS) y el 38 (GND), el segundo y el tercero desde el
   extremo del micro-USB por el lado del pin 40: algo menos de 5 V encendida
   (un diodo de protección se come unas décimas de voltio). Desenchufa el
   cargador.
3. **Suelda las Pico**, mete una tarjeta microSD y conecta la pantalla HDMI y
   un teclado USB.
4. **Enciende.** El LED rojo `ENLACE` parpadea una vez (el modo 0) y luego se
   queda encendido mientras la Pico ULA recibe imágenes de la Pico CPU. En la
   pantalla sale el BASIC.
5. **Pruébala:** `PRINT 6*7`, luego `CAT` (el LED verde `SD` se enciende
   mientras lee la tarjeta) y `BEEP 1,0` para el sonido.
6. **La prueba de la placa:** `LOAD "ROM:boardtest"` comprueba, uno a uno, lo que
   ve un programa: el monitor (por su HPD), el reloj, la tarjeta, el teclado,
   los mandos, el ratón y el sonido (teclas 1, 2 y 3: beeper, AY por la
   izquierda y por la derecha). Pulsa MODO para ver cambiar la línea del vídeo,
   y Esc para volver. Con **P**, las paletas: los colores de siempre de la ROM
   y los mismos puestos a mano, línea a línea, sin que se vean rayas; una rampa
   gris; una de fuego que gira, y el borde, que cambia cada segundo (negro,
   negro, naranja y morado) sin que cambie nada más. Con Espacio se para la
   rampa, y el «CRC paletas» debe ser `95AF97D6`, el mismo que en el emulador y
   que el de la página de diagnóstico (Ctrl+Alt+F12), en la línea de la ULA:
   así las paletas llegan bien a la ULA. P otra vez vuelve a la prueba.
7. **Las preferencias, en el reloj:** la línea «Clic» de la prueba dice si las
   teclas del editor hacen clic. Vuelve al BASIC con Esc, cámbialo en el menú
   EDIT (Tab, «Quitar el clic»), pulsa RESET y carga otra vez la prueba: la
   línea tiene que haber cambiado. RESET reinicia el firmware, que lo vuelve
   a leer del reloj (Ctrl+Alt+Supr también vale, porque también lo reinicia).
   Si vuelve a «sí», el reloj no lo guarda (o no hay reloj).

Las Pico se pueden conectar al ordenador por su micro-USB con la placa
encendida: los diodos de protección separan las dos alimentaciones. **Con la
placa apagada, no**: una Pico sola alimentaría a la otra por los pines del
enlace. Si algo no funciona, mira [Qué mirar](firmware.md#si-no-hay-imagen-o-no-hay-sonido).

## Conectores y mandos

| Rótulo | Dónde | Pieza | Qué es |
|---|---|---|---|
| `5 V` | Detrás, a la izquierda | J1, USB-C | La corriente: cualquier cargador USB-C de 5 V y 2 A. Solo corriente, sin datos |
| `HDMI` | Detrás, tras la ULA | J7 | La pantalla: la imagen, y el sonido en el modo HDMI |
| `AUDIO` | Detrás, tras la CPU | J8, jack de 3,5 mm | El sonido estéreo, a nivel de línea, siempre |
| `OFF` `ON` | Delante, en la esquina izquierda | SW3 | El encendido: con la palanca a la derecha, encendida; a la izquierda, apagada |
| `MODO` | Delante, a la izquierda | SW2 | Una pulsación corta cambia el modo de vídeo; apretado un segundo, enseña o quita la página de diagnóstico; apretado al encender, el modo seguro |
| `USB` | Delante, en el centro | J4, USB-A | Teclado, ratón y mandos (varios, con un hub). Con un fusible de 500 mA |
| `RESET` | Delante, a la derecha | SW1 | Reinicia las dos Pico, como apagar y encender |
| `SD` | Delante, a la derecha | LED1, verde | Encendido mientras la máquina usa la tarjeta o el reloj |
| `ENLACE` | Delante, en la esquina derecha | LED2, rojo | Al arrancar parpadea el número del modo más uno; luego, encendido mientras llegan imágenes de la Pico CPU, parpadeando si algunas llegan con errores y apagado si no llega ninguna |
| `microSD` | Lateral derecho | J3 | La tarjeta SD (se empuja para meterla y otra vez para sacarla) |
| `CR2032` `+` | Lateral derecho | BT1 | La pila del reloj, con el `+` hacia arriba |
| `UART` `GND` `TX` `RX` | Detrás, a la derecha | J5 (sin montar) | La carga remota: programas desde el PC con `zxv-link` y un adaptador USB-serie de 3,3 V ([cómo](firmware.md#cargar-programas-desde-el-pc-j5)). `TX` es la salida de la Pico |
| `I2C` `3V3` `GND` `SDA` `SCL` | Detrás, a la derecha | J6 (sin montar) | El bus I2C del reloj, a 3,3 V: para mirarlo con un analizador o para un módulo de reloj DS3231, que se usa en lugar del de la placa. Los programas no usan el I2C |
| `ULA` *vídeo y sonido* | En el centro, a la izquierda | U2 | La Pico ULA |
| `CPU` *BASIC y programas* | En el centro, a la derecha | U1 | La Pico CPU |

Para arrancar en el modo de vídeo seguro con esta placa, mantén apretado
`MODO` mientras enciendes, o mientras pulsas y sueltas `RESET`.

## La revisión 1.1: un diseño de referencia, sin fabricar

> **Nadie ha fabricado ni probado todavía esta placa.** La revisión 1.1 es
> solo un diseño: sus ficheros pasan las comprobaciones del diseño, pero no se
> ha pedido, montado ni encendido ninguna. Si la haces, nadie la habrá
> probado antes: revísalo todo antes de pedirla.

La revisión 1.1 es el modelo básico, para quien quiera hacer ZX-V **con piezas
genéricas y cualquier fabricante de placas**. Es la placa de esta página
(100 × 100 mm, dos capas, los mismos circuitos y el mismo firmware) con estos
cambios:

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
