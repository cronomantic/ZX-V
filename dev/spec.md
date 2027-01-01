# Especificación de la máquina ZX-V

**Versión 1.0, congelada** (5-12-2026, D221): lo que dice §11 vale para
todas las 1.x. La cumple ZX-V desde la 1.0; lo que trajo cada versión
anterior, en §11.7.
Licencia CC BY 4.0, como el resto de la documentación ([docs/LICENSE](../docs/LICENSE)).

Este documento describe la máquina **tal como la ve el software**. La forma de
construirla con dos Pico 2 está en [Construir el hardware](../docs/es/hardware/README.md), y el BASIC
en [basic.md](basic.md).

---

## 1. Principios

1. **Una sola máquina, varias implementaciones.** La referencia hardware es la
   pareja de Pico 2 (CPU + ULA). El emulador implementa exactamente esta
   especificación. Un programa que la respete funciona igual en ambos.
2. **Registros sin efectos laterales.** Los registros de ZX-V son posiciones de
   memoria normales: leer no cambia nada, escribir solo guarda el valor, y el
   sistema los aplica en el siguiente VBLANK. Las operaciones que sí necesitan
   efecto por escritura (como el AY) usan **colas** en memoria.
3. **Sincronización por frame, no por ciclos.** La máquina funciona a 60 Hz lógicos
   (D81). Lo que imita al Spectrum (`PAUSE`, la variable `FRAMES` del 48K
   emulado) va en cincuentavos de segundo, con su propio reloj.
   Los programas se sincronizan con el VBLANK, nunca contando ciclos.
4. **Los periféricos del RP2350 no forman parte de la máquina.** Los programas solo
   usan los registros ZX-V, la API de la ROM y la propia CPU.
5. **Lo que no está descrito está reservado.** Los huecos entre registros
   (y detrás del último de cada bloque), los bits sin significado de un
   registro, los valores que no se describen (de `MODE`, de `REMAP`...) y
   las entradas libres de la tabla de la API son para versiones futuras. Un
   programa escribe a 0 los huecos y los bits reservados (o deja lo que
   había), no escribe valores que no existen y no da por hecho nada de lo que
   lea en ellos; una entrada libre de la API devuelve `ZXV_E_NOSYS` (−20). Así una versión
   nueva puede darles un sentido sin romper los programas de antes.

---

## 2. CPU

### 2.1 Perfil de instrucciones

La CPU es un **Hazard3** (núcleo RISC-V del RP2350) en modo máquina (M-mode).

| Elemento | Valor |
|---|---|
| ISA | RV32IMAC + Zicsr + Zifencei + Zba + Zbb + Zbs + Zbkb + Zcb + Zcmp |
| Opción de GCC | `-march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb_zcmp -mabi=ilp32` |
| Excluidas | Las extensiones propias del Hazard3 (`Xh3*`) y cualquier CSR no listada en 2.3 |
| Endianness | Little-endian |
| Accesos desalineados | Generan excepción (como en el Hazard3) |
| Frecuencia de referencia | 144 MHz, definitiva: dentro de los 150 MHz del RP2350 sin subir el voltaje, y múltiplo de 12 MHz por el USB host por PIO |

> **Comprobado en el chip:** `pico/isatest` ejecuta en el Hazard3 de una Pico 2
> los 200 programas aleatorios con los que el emulador se compara con QEMU, y
> los 200 dan lo mismo que en el emulador. Es también el perfil con el que la
> toolchain del SDK de la Pico compila para el RP2350
> (`rv32ima_zicsr_zifencei_zba_zbb_zbs_zbkb_zca_zcb_zcmp`).

> **Toolchain:** el binutils de Ubuntu 24.04 (2.42) todavía no conoce Zcmp. Mientras
> tanto, el SDK y la ROM se compilan con
> `-march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb`. El código sin Zcmp
> también es válido en el Hazard3.

### 2.2 Convención de llamada

Es la ABI estándar **ilp32**: argumentos en `a0`–`a7`, resultado en `a0` (y `a1`),
registros `s0`–`s11` preservados por el llamado, y `sp` alineado a 16 bytes.

### 2.3 CSR que pueden usar los programas

| CSR | Uso permitido |
|---|---|
| `mstatus` | Solo el bit `MIE` (bit 3): `csrci mstatus, 8` desactiva las interrupciones y `csrsi mstatus, 8` las activa |
| `mcycle`, `mcycleh`, `minstret`, `minstreth` | Lectura, para medir rendimiento. **No** sirven para temporizar (usa `time_us`) |
| `mepc`, `mcause`, `mtval` | Solo lectura, y solo dentro de un manejador instalado con la API |

Los programas **no** deben escribir en `mtvec`, en las CSR de interrupción del
Hazard3 ni en las de PMP. Esas pertenecen a la ROM.

### 2.4 Instrucciones especiales

- `wfi`: espera a la siguiente interrupción. Es el equivalente del `HALT` del Z80.
- `ecall`: reservada para usos futuros de la ROM. La API se llama mediante la tabla
  de vectores (sección 7).
- `ebreak`: punto de ruptura. Con un depurador activo en el emulador, para la CPU
  en él; si no, es una excepción como las de 7.5.

---

## 3. Mapa de memoria

### 3.1 Vista general

| Desde | Hasta | Tamaño | Contenido | Acceso del programa |
|---|---|---|---|---|
| `0x1000_0000` | `0x1003_FFFF` | 256 KB | Firmware de plataforma (arranque y servicios del núcleo 1) | Ninguno |
| `0x1004_0000` | `0x100B_FFFF` | 512 KB | **ROM ZX-V** (BASIC, editor y API) | Lectura y ejecución |
| `0x1040_0000` | `0x1067_AFFF` | 2.540 KB | **Disco ROM**: ficheros de solo lectura, la unidad `ROM:` (7.7) | Lectura (mediante la API) |
| `0x2000_0000` | `0x2000_3FFF` | 16 KB | **Área de sistema**: tabla API, registros y colas | Según cada registro |
| `0x2000_4000` | `0x2001_BFFF` | 96 KB | **VRAM, página 0** | Lectura y escritura |
| `0x2001_C000` | `0x2003_3FFF` | 96 KB | **VRAM, página 1** | Lectura y escritura |
| `0x2003_4000` | `0x2006_FFFF` | 240 KB | **RAM de usuario** (programas y datos del BASIC) | Lectura, escritura y ejecución |
| `0x2007_0000` | `0x2008_1FFF` | 72 KB | Reservada para el sistema (núcleo 1, USB, audio, ficheros) | **Prohibido** (protegida por PMP) |

Los tamaños son definitivos desde D114, que le dio 4 KB más al firmware antes
de congelarlos para las 1.x (antes la RAM de usuario llegaba a `0x2007_0FFF`,
244 KB; antes de D107, a `0x2007_1FFF`, 248 KB). El firmware de la Pico CPU
usa de los 64 KB reservados de `0x2007_0000` unos 58 KB para sus datos (USB,
tarjeta, disco ROM, sonido, enlace y red) y deja unos 6 KB libres, que son
también la pila de su núcleo 1; los dos bancos de 4 KB del final son las pilas
de sus dos núcleos y algo de código que tiene que ir rápido.

- La flash es de **solo lectura en tiempo de ejecución**. Escribir en ella detiene
  ambos núcleos del RP2350, así que los ficheros se guardan siempre en la tarjeta SD.
- En **modo 0** cada página de VRAM solo muestra sus primeros 24 KB. Los 72 KB
  restantes de cada página no se envían a la pantalla y el programa puede usarlos
  como RAM, salvo si usa el campo de juego virtual (4.9). El SDK los da como
  dos zonas de su `zxv.ld` (D108): `0x2000_A000` y `0x2002_2000`, de 72 KB.
- La pila del núcleo 0 empieza en `RAMTOP` (variable del sistema) y crece hacia
  abajo, como en el Spectrum.

### 3.2 Área de sistema (`0x2000_0000`)

| Desplazamiento | Tamaño | Contenido |
|---|---|---|
| `0x0000` | 1 KB | Tabla de vectores de la API (256 punteros) |
| `0x0400` | 256 B | Registros de vídeo (y en `+0x80`, las paletas: 4.6) |
| `0x0500` | 256 B | Registros de entrada |
| `0x0600` | 256 B | Registros de sonido |
| `0x0700` | 256 B | Variables del sistema |
| `0x0800` | 512 B | Cola de comandos del AY (256 × 2 B) |
| `0x0A00` | 2 KB | Cola de eventos del beeper (256 × 8 B) |
| `0x1200` | 64 B | Tablas de remapeo de color (4 × 16 B) |
| `0x1240` | ~1,5 KB | Interfaz interna ROM ↔ plataforma (no usar desde programas) |
| `0x1800` | 3,75 KB | Tabla por línea (480 × 8 B) |
| `0x2700` | 768 B | Buzón del depurador del BASIC (8.2) |
| `0x2A00` | 5,5 KB | Espacio de trabajo interno de la ROM |

---

## 4. Vídeo

### 4.1 Paleta

Cada píxel es un índice de 4 bits; el color con el que se ve lo dice la paleta
de su tabla (4.6), que se puede cambiar (D90). Los **colores de siempre**, los
de las paletas al empezar, tienen el mismo orden que la tinta del Spectrum:

```
bit 3   bit 2   bit 1   bit 0
BRIGHT    G       R       B
```

| Índice | Color | RGB | Índice | Color | RGB |
|---|---|---|---|---|---|
| 0 | Negro | `000000` | 8 | Negro (BRIGHT) | `000000` |
| 1 | Azul | `0000D7` | 9 | Azul brillante | `0000FF` |
| 2 | Rojo | `D70000` | 10 | Rojo brillante | `FF0000` |
| 3 | Magenta | `D700D7` | 11 | Magenta brillante | `FF00FF` |
| 4 | Verde | `00D700` | 12 | Verde brillante | `00FF00` |
| 5 | Cian | `00D7D7` | 13 | Cian brillante | `00FFFF` |
| 6 | Amarillo | `D7D700` | 14 | Amarillo brillante | `FFFF00` |
| 7 | Blanco | `D7D7D7` | 15 | Blanco brillante | `FFFFFF` |

- Con los colores de siempre hay **15 distintos**: el 0 y el 8 son el mismo
  negro. Con las paletas, cada índice puede ser cualquiera de los 65.536 colores
  de RGB565.
- **Convención:** el índice 8 es **transparente** en las rutinas de copia de
  gráficos (sprites, tiles transparentes, fuentes): no se escribe. Un 8 que está
  en la página se ve con el color 8 de su paleta (negro al empezar).
- El nivel "normal" (`D7`) es una calibración de la salida, no un dato del
  software. Cada salida debe acercarse a esa proporción (84 %).
- En RGB565 (rojo en los bits 15–11, verde en los 10–5 y azul en los 4–0), los
  colores de siempre tienen 27 en rojo y azul y 54 en verde en el nivel normal, y
  31 y 63 con BRIGHT (`ZXV_STD_RGB565(i)` en `zxv.h`). La Pico ULA saca el
  RGB565 tal cual por el HDMI; el emulador lo pasa a 8 bits por canal con la
  curva de la salida, que da exactamente `D7` y `FF` en los colores de siempre:

  | Canal | Hasta el nivel normal | Por encima |
  |---|---|---|
  | Rojo, azul (5 bits) | `v ≤ 27`: `(v × 215 + 13) / 27` | `215 + (v − 27) × 10` |
  | Verde (6 bits) | `v ≤ 54`: `(v × 215 + 27) / 54` | `215 + ((v − 54) × 40 + 4) / 9` |

  Y al revés, de 8 bits a RGB565 (`ZXV_RGB(r, g, b)`, `PALETTE` del BASIC), la
  misma curva: `(c × 27 + 107) / 215` hasta 215 y `27 + ((c − 215) × 4 + 20) / 40`
  por encima (en verde, 54 y `× 9`). Ida y vuelta, cada nivel vuelve a sí mismo.

### 4.2 Modos

| Modo | Resolución | Bytes por línea | Tamaño de página usado | Celdas de texto (8×8) |
|---|---|---|---|---|
| 0 | 256 × 192 | 128 | 24.576 B (o la página entera, ver 4.9) | 32 × 24 |
| 1 | 512 × 384 | 256 | 98.304 B | 64 × 48 |

### 4.3 Formato de píxel

Es **4 bpp empaquetado** y lineal: no hay entrelazado de tercios como en el
Spectrum. Para el píxel `(x, y)`:

```
desplazamiento = y * bytes_por_línea + x / 2
nibble         = bajo si x es par, alto si x es impar
```

Visto como palabras de 32 bits (little-endian), cada palabra contiene 8 píxeles
consecutivos, y **el píxel `x` ocupa los bits `4·(x mod 8)` a `4·(x mod 8)+3`**. Así
las operaciones de desplazamiento y máscara en registros de 32 bits son directas.

### 4.4 Cuadro lógico y borde

La pantalla se define como un **cuadro lógico** con borde, de 640×480 píxeles
de salida, lo mismo que sale por la pantalla (D81):

| Modo | Cuadro lógico | Área activa | Posición del área activa |
|---|---|---|---|
| 0 | 320 × 240 | 256 × 192 | (32, 24) |
| 1 | 640 × 480 | 512 × 384 | (64, 48) |

El borde es de 64 píxeles a cada lado y 48 líneas arriba y abajo (la mitad en
píxeles de modo 0). En `zxv.h`: `ZXV_FRAME_W`, `ZXV_FRAME_H`, `ZXV_BORDER_X`,
`ZXV_BORDER_Y`, `ZXV_FRAME_LINES(modo)` y `ZXV_BORDER_LINES(modo)`.

### 4.5 Registros de vídeo (`0x2000_0400`)

| Desp. | Nombre | Tipo | Descripción |
|---|---|---|---|
| `+0x00` | `MODE` | u8 | Modo de vídeo: 0 o 1 |
| `+0x01` | `PAGE` | u8 | Página visible: 0 o 1 |
| `+0x02` | `BORDER` | u8 | Color del borde (índice 0–15, sin remapeo; con la paleta de la tabla de `REMAP`) |
| `+0x03` | `VFLAGS` | u8 | Bit 0 `LINETAB`: usar la tabla por línea. Bit 1 `BLANK`: área activa apagada (solo borde) |
| `+0x04` | `SCROLL_X` | u16 | Desplazamiento horizontal del área activa (circular) |
| `+0x06` | `SCROLL_Y` | u16 | Desplazamiento vertical del área activa (circular) |
| `+0x08` | `REMAP` | u8 | Tabla de remapeo activa (0–3) |
| `+0x09` | `VSIZE` | u8 | Tamaño de la página en modo 0 (4.9): 0 = el de la pantalla |
| `+0x0C` | `OUT_INFO` | u32 | Solo lectura: tipo de salida (bits 0–3: 1 DVI, sin audio; 2 HDMI, con audio; los demás valores, reservados) y frecuencia de refresco en Hz (bits 8–15: siempre 60). Bits 16–17, el monitor, por el HPD del HDMI: 0 no se sabe (la protoboard, o aún no se ha conectado ninguno), 1 desconectado, 2 conectado (el emulador dice siempre 2). La salida la elige el usuario en la máquina (4.10); los programas solo la leen |

Con scroll, el píxel activo `(x, y)` muestra el píxel de la página
`((x + SCROLL_X) mod ancho, (y + SCROLL_Y) mod alto)`, donde `ancho` y `alto` son
los de la página: 512 × 384 en modo 1, y en modo 0 los que indique `VSIZE`.

### 4.6 Tablas de remapeo (`0x2000_1200`) y paletas (`0x2000_0480`)

Hay 4 tablas. Cada una tiene su **remapeo**, 16 bytes en `0x2000_1200`: la entrada
`v` dice qué índice se muestra para el valor de píxel `v` (al empezar, la
identidad). Y su **paleta**, 16 colores RGB565 (u16) en `0x2000_0480 + 32 × t`:
el color de cada índice (al empezar, los de siempre, 4.1). Un píxel de valor `v`
en una línea que usa la tabla `t` (`REMAP` o la tabla por línea) se ve con

```
PALETA[t][REMAP[t][v]]
```

- El remapeo sirve para fundidos, ciclos de color y efectos sin cambiar los
  colores: un ciclo con el remapeo gira por los colores de la paleta.
- Las paletas dan hasta 64 colores en la pantalla a la vez, 16 por línea,
  eligiendo la tabla en cada línea (4.7).
- El borde no pasa por el remapeo: su índice se ve con la paleta de la tabla
  del registro `REMAP`, `PALETA[REMAP][BORDER]` (también en las líneas con otra
  tabla en la tabla por línea, para que los lados y las franjas de arriba y
  abajo se vean iguales).
- La ROM las pone con los colores de siempre al arrancar y al empezar un
  programa nativo (`zxv_exec`, que pone después la de la pantalla de carga si la
  trae). En el BASIC, la tabla 3 es la del editor: su remapeo y su paleta se
  quedan como al principio.

### 4.7 Tabla por línea (`0x2000_1800`)

Cuando `VFLAGS.LINETAB = 1`, cada línea del cuadro lógico (240 en modo 0, 480 en
modo 1, empezando por la primera línea del borde superior) tiene una entrada de 8
bytes:

| Desp. | Tipo | Campo | Valor especial |
|---|---|---|---|
| `+0` | u8 | Color de borde de esta línea | `0xFF` = usar `BORDER` |
| `+1` | u8 | Tabla de remapeo de esta línea | `0xFF` = usar `REMAP` |
| `+2` | u16 | Scroll horizontal de esta línea | `0xFFFF` = usar `SCROLL_X` |
| `+4` | u16 | Línea de la página que se muestra aquí (0 a `alto` − 1) | `0xFFFF` = `(y + SCROLL_Y) mod alto` |
| `+6` | u16 | Reservado (escribir 0) | |

En las líneas de borde solo se usa el campo de borde. Con esta tabla se consiguen
las rayas de borde, las pantallas partidas con scroll independiente y los
degradados, **sin tener que cambiar registros a mitad de frame**.

### 4.8 Cuándo se aplican los cambios

En cada VBLANK el sistema toma una **instantánea** de los registros de vídeo, las
tablas de remapeo, las paletas, la tabla por línea (si está activa) y la página
visible, y la envía a la pantalla. Esa instantánea se muestra en el frame siguiente.

- Escribir en una página **que no es la visible** es siempre seguro.
- Mientras `SYSFLAGS.LINK_BUSY = 1` (ver 8.1), el sistema todavía está leyendo la
  página que era visible en el último VBLANK, junto con los registros y tablas. **No
  escribas en esa página ni en la tabla por línea hasta que el bit vuelva a 0.** La
  lectura dura como máximo unos 6 ms en modo 1 y 1,5 ms en modo 0.
- **Doble buffer recomendado:** dibujar en la página oculta, cambiar `PAGE`, llamar
  a `wait_vblank` y seguir dibujando en la otra página.
- En el emulador, el modo estricto avisa si se escribe en una página mientras se
  está transfiriendo.

### 4.9 Campo de juego virtual (modo 0)

En modo 0 la página puede ser **mayor que la pantalla**. El área activa es
entonces una ventana sobre la página, que se mueve con `SCROLL_X`, `SCROLL_Y` y
la tabla por línea:

| `VSIZE` | Página | Bytes por línea | Uso |
|---|---|---|---|
| 0 | 256 × 192 | 128 | Normal; los 72 KB restantes quedan como RAM |
| 1 | 512 × 384 | 256 | Scroll en las dos direcciones (2 × 2 pantallas) |
| 2 | 1024 × 192 | 512 | Scroll horizontal (4 pantallas de ancho) |
| 3 | 256 × 768 | 128 | Scroll vertical (4 pantallas de alto) |

- Vale para las dos páginas. En modo 1 se ignora, porque la página ya es de
  512 × 384.
- El formato de píxel es el de 4.3, con los bytes por línea de la tabla.
- Como el scroll es circular, un juego puede desplazarse sin fin, igual que en
  las consolas: dibuja la columna o fila de tiles que va a entrar justo fuera de
  la ventana y luego mueve el scroll.
- Con `VSIZE` distinto de 0 se envía la página entera a la pantalla, como en
  modo 1, así que `LINK_BUSY` dura lo mismo que en modo 1 (unos 6 ms).
- En el BASIC, `MODE 0, ancho, alto` elige el tamaño de la página (y `MODE n`
  vuelve a `VSIZE = 0`); el editor siempre usa `VSIZE = 0`.
- La línea de origen de la tabla por línea (4.7) va de 0 a `alto` − 1 de la
  página, y el scroll de cada línea, de 0 a `ancho` − 1.
- Ejemplo: `sdk/examples/scroll` (página de 1024 × 192, solo se dibuja la
  columna de tiles que entra, y parallax con la tabla por línea).

### 4.10 Salidas (informativo)

| Salida | Señal | Notas |
|---|---|---|
| DVI/HDMI | 640×480@60 | Digital: HDMI con el audio (48 kHz, estéreo), o DVI sin audio para las pantallas que no acepten HDMI |

640×480 a 60 Hz es el modo que toda pantalla HDMI tiene que aceptar, y el VBLANK
llega en cada imagen de la salida: la máquina y la pantalla van al mismo ritmo
(D81). Se ve el cuadro lógico entero (4.4).

**HDMI o DVI lo elige el usuario**, no los programas: en la Pico, con un
pulsador de la placa, y se conserva al apagar. Un programa lo lee en `OUT_INFO`
(4.5).

No hay salida de vídeo analógica (decisiones D36). El sonido sale también por una
salida analógica de línea, en la placa.


---

## 5. Sonido

### 5.1 Componentes

- **Beeper** de 1 bit, como el del Spectrum.
- **Dos AY-3-8912** (como TurboSound), compatibles con el del 128K: reloj de
  1,7734475 MHz y los 16 registros de cada uno con la semántica original,
  incluido que **escribir R13 reinicia la envolvente**. El primero es el del
  128K; el segundo usa los registros 16–31 (5.3) y empieza en silencio, así que
  los programas de un solo AY no notan que existe.
- **Doce canales de muestras** (5.6), que reproducen muestras de una memoria de
  sonido de 96 KB, con su nota, su volumen y su panorama.
- **Salida:** estéreo a 48 kHz, 16 bits. El AY admite mezcla mono, ABC o ACB.

### 5.2 Registros de sonido (`0x2000_0600`)

| Desp. | Nombre | Tipo | Escribe | Descripción |
|---|---|---|---|---|
| `+0x00` | `BEEPER` | u8 | programa | Bit 0 = nivel del beeper. Se muestrea a 48 kHz |
| `+0x01` | `AY_STEREO` | u8 | programa | 0 mono, 1 ABC, 2 ACB |
| `+0x02` | `VOLUME` | u8 | programa | Volumen general (0–255) |
| `+0x03` | `AFLAGS` | u8 | programa | Bit 0: silencio |
| `+0x04` | `AY_HEAD` | u16 | programa | Índice de escritura de la cola del AY |
| `+0x06` | `AY_TAIL` | u16 | sistema | Índice de lectura de la cola del AY |
| `+0x08` | `BEEP_HEAD` | u16 | programa | Índice de escritura de la cola del beeper |
| `+0x0A` | `BEEP_TAIL` | u16 | sistema | Índice de lectura de la cola del beeper |
| `+0x0C` | `SMP_VOLUME` | u8 | programa | Volumen de los canales de muestras (0–255); la ROM lo pone a 255 al arrancar (5.6) |
| `+0x0D` | `AY_ATTEN` | u8 | programa | Cuánto se bajan los dos AY en la mezcla: 0, nada; 255, callados (5.5). La ROM lo pone a 0 al arrancar (D267, desde la 1.3.0) |
| `+0x10` | `AY_REGS` | 16 × u8 | sistema | Copia de solo lectura de los registros del AY ya aplicados |
| `+0x20` | `AY2_REGS` | 16 × u8 | sistema | Lo mismo, del segundo AY |
| `+0x40` | `SMP_REGS` | 96 × u8 | sistema | Copia de solo lectura de los registros de los 12 canales de muestras (5.6) |
| `+0xA0` | `SMP_SRC` | u32 | programa | Subida a la memoria de sonido: desde aquí (la RAM del programa)... |
| `+0xA4` | `SMP_DST` | u32 | programa | ... a aquí (la memoria de sonido)... |
| `+0xA8` | `SMP_LEN` | u32 | programa | ... tantos bytes (múltiplo de 4) |
| `+0xAC` | `SMP_UPLOAD` | u8 | los dos | 1 empieza la subida; el sistema lo deja a 0 al acabar, o a 0x80 si no ha podido |

### 5.3 Cola del AY (`0x2000_0800`)

Es un buffer circular de 256 entradas `{u8 registro, u8 valor}`. Cada entrada
equivale exactamente a **una escritura** en un AY: los registros 0–15 son los del
primero y los 16–31 los del segundo (`ZXV_AY2 + n`); los 64–159, los de los
canales de muestras, y el 36 y el 37, arrancar varios a la vez (5.6); los demás
se ignoran.

```
entrada[AY_HEAD mod 256] = {reg, valor}
fence w, w
AY_HEAD = AY_HEAD + 1
```

La cola está llena cuando `AY_HEAD - AY_TAIL == 256`. El sistema consume las
entradas con una latencia de unos pocos milisegundos; el emulador lo hace en la
siguiente muestra de audio. La función de la API `ay_write` lo hace por ti.

### 5.4 Beeper y la cola con marca de tiempo

Hay dos formas de usar el beeper:

1. **Directa:** escribir en `BEEPER`. Basta para efectos normales. La resolución es
   la de la frecuencia de muestreo (unos 21 µs).
2. **Precisa:** la cola con marca de tiempo (`0x2000_0A00`), con 256 entradas
   `{u32 tiempo_us, u32 dato}`, donde el tiempo se obtiene con `time_us()`. Con
   el bit 31 del dato a 0, es un cambio del beeper: cualquier valor distinto de
   0 cuenta como 1. El sistema reproduce cada cambio en su instante exacto, con
   una latencia fija de **2 ms** (`ZXV_BEEP_LATENCY_US`). Los eventos con una
   marca de tiempo ya pasada se aplican de inmediato. Está pensada para motores
   de beeper multicanal. La función de la API `beeper_event` añade la marca de
   tiempo automáticamente, la hora actual; `beeper_event_at` (55), la que se le
   da: para ir por delante, como la música que va con `ay_event`.

Si se usan las dos formas a la vez, se suman.

**Escrituras del AY con su hora.** Con el bit 31 del dato a 1, la entrada es una
escritura en un AY: el registro en los bits 8–15 (0–31, o 64–159 los canales de
muestras, como en la cola del AY; los demás se ignoran) y el valor en los bits 0–7 (`ZXV_EV_AY_WRITE(reg, valor)`
en el SDK). Suena a su hora, con la misma latencia de 2 ms, antes de la muestra
de 48 kHz en la que cae (unos 21 µs de resolución), y en orden con los cambios
del beeper. Sirve para la **música digitalizada**: muestras por el volumen de
un canal con el tono y el ruido apagados, o efectos que necesitan su momento
exacto. La función de la API `ay_event` (51) pone la hora que se le da, así que
el programa puede ir por delante: la cola, de 256 entradas, son 32 ms de
muestras a 8 kHz. Lo escrito así sale también en `AY_REGS`.

- Las entradas se aplican en orden: una con la hora en el futuro hace esperar
  a las que van detrás, así que las horas deben ir de menor a mayor.
- Caben unas 36.000 escrituras por segundo entre las dos colas (las de la cola
  del AY y las de esta); las que no caben en una muestra salen en la siguiente.
- El orden entre la cola del AY y esta no está definido: un mismo registro se
  escribe por una o por otra.

### 5.5 Mezcla

| Fuente | Izquierda | Derecha |
|---|---|---|
| AY en mono (`AY_STEREO = 0`) | A, B y C al 50 % | A, B y C al 50 % |
| AY en ABC (`AY_STEREO = 1`) | A + 50 % de B | C + 50 % de B |
| AY en ACB (`AY_STEREO = 2`) | A + 50 % de C | B + 50 % de C |
| Beeper | 100 % | 100 % |

Con los dos AY, los canales del mismo nombre se suman antes de la panorámica
(`AY_STEREO` vale para los dos). Seis canales a todo volumen a la vez pueden
saturar: basta con bajar `VOLUME` o el volumen de los canales.

- Los niveles del AY siguen su DAC logarítmico.
- `VOLUME` escala la mezcla final; con `VOLUME = 0` no suena nada. La ROM lo pone
  a 200, con estéreo ABC, al arrancar.
- **Los cinco registros que escribe el programa** (`VOLUME`, `AY_STEREO`,
  `AFLAGS`, `SMP_VOLUME` y `AY_ATTEN`) vuelven a sus valores de encender (200,
  ABC, sin silencio, 255 y 0) cuando un programa nativo vuelve al BASIC o al
  monitor, acabe como acabe (§9.2), y con `NEW`: el siguiente programa no
  hereda lo que dejó el anterior (D271, desde la 1.3.0). En el BASIC, entre un
  `RUN` y otro, se quedan como estén; y al volver un programa a otro que lo
  lanzó con `zxv_exec`, también.
- `AY_ATTEN` baja los dos AY antes de sumarlos con lo demás: cada canal queda
  en (255 − `AY_ATTEN`) / 255 de su nivel, también cuando lo lleva la
  envolvente, que no tiene volumen que el programa pueda bajar. El beeper y
  los canales de muestras no cambian: sirve para poner la música de los AY
  por debajo de unos efectos hechos con muestras. Vale 0 al arrancar, que es
  como sonaba antes de existir (11.2); no va por las colas, así que se aplica
  en la muestra siguiente a escribirlo.
- Los canales de muestras (5.6) se suman con su panorama, por `SMP_VOLUME`:
  uno a tope, en un lado, va de punta a punta lo mismo que un canal del AY.
- La salida pasa por un filtro paso alto de unos 3,7 Hz (coeficiente 1 − 2⁻¹¹ a
  48 kHz), como el condensador de acoplo de una salida real, que quita la
  continua del beeper.

### 5.6 Canales de muestras

Doce canales que reproducen muestras de la **memoria de sonido**: 96 KB de
muestras (`ZXV_SMP_MEM`) y detrás la **tabla de muestras**, 256 entradas de 12
bytes (`ZXV_SMP_TABLE`). Lo describe en detalle `sdk/sound/smpsynth.h`, que lo
hace en la Pico ULA y en el emulador (D97).

- **La tabla:** cada entrada dice dónde empieza la muestra (u24, en bytes), su
  formato (u8: 0, 8 bits con signo; 1, ADPCM), cuántas muestras tiene (u32) y
  desde cuál vuelve a empezar al llegar al final (u32; si no es menor que la
  longitud, sin bucle: se para).
- **El ADPCM** es el IMA, en bloques independientes de 64 muestras (36 bytes:
  la primera en la cabecera, i16 y el índice del paso, y las demás de 4 bits).
  Cada muestra sale de la anterior, así que en ADPCM el paso no pasa de
  `ZXV_SMP_ADPCM_MAX_STEP` (2,0): lo que pase cuenta como eso.
- **Los registros de cada canal**, 8, en `SMP_REGS` (copia de solo lectura)
  y escritos por las colas del AY (5.3 y 5.4) con el número `64 + 8 × canal +
  registro` (`ZXV_SMP_REG`):

| Desp. | Nombre | Qué es |
|---|---|---|
| `+0` | `SLOT` | La muestra (0–255): cuenta al dispararla |
| `+1` | `VOL` | Volumen, 0–64 |
| `+2` | `PAN` | 0 izquierda, 128 centro, 255 derecha |
| `+3` | `CTRL` | Al escribirlo: bit 0 (`KEY`) la dispara; bit 1 (`STOP`) la para. Se quedan: bit 2 (`NOINTERP`), sin interpolar; bit 3 (`DIRECT`), modo directo |
| `+4` | `STEP` | 3 bytes (u24, 8.16): el paso por cada muestra de 48 kHz de la salida |
| `+7` | `OFFSET` | Desde dónde se dispara, de 256 en 256 muestras; en modo directo, lo que suena (i8) |

- **Arrancar varios a la vez:** `KEY` en cada canal es una escritura por
  canal, y si hay muchas seguidas (una fila de un MOD) pueden repartirse entre
  dos tramos de la línea del sonido y arrancar unos canales 1,3 ms antes que
  otros. Para que arranquen en la misma muestra, se escriben sus registros
  sin `KEY` y luego el registro 37 (`ZXV_SMP_KEYON`) con los canales 0–7
  (bit n, el canal n); el 36 (`ZXV_SMP_KEYON_HI`), escrito antes, añade los
  8–11 (bits 0–3). Los dos van por la misma cola y no son estado: el 36 se
  guarda hasta el 37, que dispara todos sus canales en la misma muestra.
- **Con interpolación** (lo normal), cada muestra de la salida se interpola
  entre dos de la muestra, y la última va hacia la primera del bucle.
- **El modo directo** no lee la memoria: suena `OFFSET`, con la hora de su
  escritura. Es un DAC de 8 bits.
- **La subida** (`SMP_SRC`, `SMP_DST`, `SMP_LEN` y `SMP_UPLOAD`) copia de la RAM
  del programa a la memoria de sonido a trozos (en la Pico, por el enlace, en
  el sitio que deja la imagen: hasta 32 KB en el modo 0 sin campo virtual,
  4.468 bytes con la página entera y 628 en el modo 1 con tabla por línea),
  uno en cada imagen: sale en el VBLANK siguiente y la ULA dice que lo tiene
  en cuanto llega (unos 2,5 ms después en el modo 0, 7 con la página entera).
  Una pequeña, pedida justo tras un VBLANK, acaba a los ~19 ms en el modo 0 y
  a los ~24 en el modo 1. El emulador lo hace igual (D260, D261). El programa no toca el origen hasta que
  `SMP_UPLOAD` vuelve a 0.
- **Al encender**, la memoria de sonido está a cero y los canales, parados;
  la ROM los para también al arrancar en frío.

---

## 6. Entrada

El sistema actualiza estos registros con la información de los dispositivos USB
(teclado, mandos y ratón, a través de un hub).

### 6.1 Registros de entrada (`0x2000_0500`)

| Desp. | Nombre | Tipo | Descripción |
|---|---|---|---|
| `+0x00` | `KEYROWS` | 8 × u8 | Matriz del Spectrum por semifilas (ver 6.2). Bits 0–4 a **0 = pulsada**, bits 5–7 a 1 |
| `+0x08` | `KEY_HEAD` | u8 | Índice de escritura de la cola de teclas (sistema) |
| `+0x09` | `KEY_TAIL` | u8 | Índice de lectura de la cola de teclas (programa) |
| `+0x10` | `KEYMAP` | 32 × u8 | Mapa de 256 bits indexado por código de uso HID. 1 = pulsada |
| `+0x30` | `KEY_MODS` | u8 | Modificadores HID (Ctrl, Shift, Alt, GUI, izquierda y derecha) |
| `+0x31` | `KBD_INFO` | u8 | Bit 0: 1 = no hay ningún teclado conectado; 0 = lo hay, o la plataforma no lo sabe (D262, desde la 1.3.0). Al encender vale 1 hasta que se reconoce uno. Los demás bits, reservados |
| `+0x40` | `JOY0` | u16 | Mando del jugador 1 (ver 6.3) |
| `+0x42` | `JOY1` | u16 | Mando del jugador 2 |
| `+0x44` | `JOY2` | u16 | El tercer mando (D122) |
| `+0x46` | `JOY3` | u16 | El cuarto mando (D122) |
| `+0x48` | `MOUSE_X` | i16 | Movimiento acumulado (circular), positivo a la derecha |
| `+0x4A` | `MOUSE_Y` | i16 | Movimiento acumulado (circular), positivo hacia abajo |
| `+0x4C` | `MOUSE_BTN` | u8 | Bits 0–2: izquierdo, derecho y central |
| `+0x4D` | `MOUSE_WHEEL` | i8 | Rueda acumulada, positiva hacia arriba |
| `+0x50` | `KEY_HITS` | 32 × u8 | Las pulsaciones (D157): un bit por código HID, como `KEYMAP`, que cambia (0 ↔ 1) cada vez que la tecla se pulsa, no al soltarla |
| `+0x70` | `JOY0_HITS` a `JOY3_HITS` | 4 × u16 | Las pulsaciones de cada mando (D157): el bit de cada botón (los de `JOYn`, sin «conectado») cambia cada vez que se pulsa |
| `+0x80` | `KEY_FIFO` | 64 × u16 | Cola de teclas tecleadas (ver 6.4) |

**Pulsaciones.** Con `KEYMAP` y `JOYn` un programa solo ve lo que está
pulsado al mirar: una tecla pulsada y soltada mientras hace otra cosa (un
frame largo, una carga) se le escapa. `KEY_HITS` y `JOYn_HITS` lo apuntan:
el sistema cambia el bit de la tecla o del botón en cada pulsación, y lo
hace **antes** de poner `KEYMAP` o `JOYn` (quien ve la tecla pulsada ve ya
su pulsación). El programa guarda la lectura anterior y compara (con
o exclusivo): cada bit distinto, una pulsación al menos. Dos pulsaciones
de la misma tecla entre dos lecturas dejan el bit como estaba y no se ven.

**Ratón.** El sistema suma a `MOUSE_X`, `MOUSE_Y` y `MOUSE_WHEEL` lo que
trae cada informe HID, sin aceleración ni límites: son contadores, no una
posición. Quien los usa guarda la última lectura y mira cuánto han avanzado
(con aritmética de 16 u 8 bits, para que dé igual que den la vuelta). El
BASIC (`MOUSE`) y el SDK (`zxv_mouse_update`) llevan así un puntero en
píxeles.

### 6.2 Matriz del Spectrum

| Semifila | Puerto original | Bit 0 | Bit 1 | Bit 2 | Bit 3 | Bit 4 |
|---|---|---|---|---|---|---|
| 0 | `0xFEFE` | CAPS SHIFT | Z | X | C | V |
| 1 | `0xFDFE` | A | S | D | F | G |
| 2 | `0xFBFE` | Q | W | E | R | T |
| 3 | `0xF7FE` | 1 | 2 | 3 | 4 | 5 |
| 4 | `0xEFFE` | 0 | 9 | 8 | 7 | 6 |
| 5 | `0xDFFE` | P | O | I | U | Y |
| 6 | `0xBFFE` | ENTER | L | K | J | H |
| 7 | `0x7FFE` | SPACE | SYMBOL SHIFT | M | N | B |

Traducción del teclado USB:
- **Shift** → CAPS SHIFT; **Ctrl** → SYMBOL SHIFT.
- **Retroceso** → CAPS SHIFT + 0 (DELETE). **Esc** → CAPS SHIFT + SPACE
  (BREAK). **Cursores** → CAPS SHIFT + 5/6/7/8.
- La matriz es para los programas que leen las semifilas, como en el Spectrum.
  El sistema no la usa: el BASIC y su editor trabajan con las teclas del PC
  (la cola de teclas y el mapa HID), y su BREAK es la tecla Esc en el mapa
  HID, no CAPS SHIFT + SPACE.
- **Los signos de puntuación** se traducen a su combinación con SYMBOL SHIFT (por
  ejemplo `,` → SYMBOL SHIFT + N), según el signo que da la tecla en la
  distribución del teclado, no su posición: `"` es SYMBOL SHIFT + P tanto con
  Shift + 2 (ES) como con Shift + ' (US). Mientras se mantiene, el Shift que
  hizo falta para el signo no pulsa CAPS SHIFT.
- Se traducen `! @ # $ % & ' ( ) _ < > ; " ^ - + = : £ ? / * , .`. Los que en
  el Spectrum piden el modo extendido (`[ ] { } \ | ~ ©`) no pulsan nada en la
  matriz (sí llegan a la cola de teclas).
- La distribución del teclado (ES, UK, US) es configurable. En el emulador la
  da el sistema anfitrión. En la Pico, **Ctrl+Alt+F1, F2 y F3** eligen la española, la
  británica y la de EE. UU.; la elegida se guarda en el reloj y es la de
  arranque (sin él, la española). Los acentos muertos dan la
  letra sin acento.
- **Ctrl+Alt+F12** no llega al programa: en la Pico enseña o quita la página de
  diagnóstico de la ULA ([El firmware](../docs/es/hardware/firmware.md#la-página-de-diagnóstico)). En el emulador no hace nada.
- Mantener una tecla la repite en la cola de teclas (a los 500 ms, y luego 20 veces
  por segundo); en la matriz sigue pulsada.

### 6.3 Mandos

| Bit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Función | Derecha | Izquierda | Abajo | Arriba | Fuego 1 | Fuego 2 | Fuego 3 | Start | Select | Fuego 4 | L | R | Conectado |

Los 5 bits bajos coinciden con la **interfaz Kempston**. Se admiten mandos HID
genéricos, DualShock 4 o DualSense, y los XInput como el de Xbox 360 con cable
(y los compatibles, como los 8BitDo en modo X), y los de Xbox One y Series
con cable (GIP). Los inalámbricos con su receptor, no.

- **Dirección:** la cruceta o el stick izquierdo, pasado un cuarto de su recorrido.
- **Botones de un mando genérico:** los botones 1, 2, 3 y 4 son los fuegos; el
  5 es L, el 6 es R, el 9 es Select y el 10, Start.
- **DualShock 4 y DualSense:**

  | Botón | Bit |
  |---|---|
  | ✕ | Fuego 1 |
  | ○ | Fuego 2 |
  | □ | Fuego 3 |
  | △ | Fuego 4 |
  | L1 | L |
  | R1 | R |
  | Share o Create | Select |
  | Options | Start |
- **XInput (Xbox 360):** A, B, X e Y son los fuegos 1, 2, 3 y 4; LB es L y RB
  es R; Back es Select y Start, Start.
- **GIP (Xbox One y Series):** los mismos; Vista es Select y Menú, Start. El
  botón Xbox no se usa. En los de Xbox 360, el aro de luz enciende el cuadrante del mando (del 1 al 4:
  JOY0 a JOY3).
- **JOY0 a JOY3:** cada mando que se conecta va al primero libre (el primero, a
  JOY0; el segundo, a JOY1...). Si se desconecta uno, su registro se queda a 0
  (sin el bit «conectado») y el siguiente que se conecte ocupa ese hueco. Un
  quinto mando no se usa (D122).

### 6.4 Cola de teclas

Cada entrada es un u16:
- el **código Unicode** del carácter tecleado (BMP);
- un código de control ASCII para Enter (`0x0D`), Retroceso (`0x08`), Tab
  (`0x09`) y Esc (`0x1B`);
- `0xF000 | código_HID` para el resto de teclas sin carácter (F1–F12,
  cursores, Inicio…).

Para leer:
mientras `KEY_TAIL != KEY_HEAD`, toma `KEY_FIFO[KEY_TAIL mod 64]` e incrementa
`KEY_TAIL`. La función de la API `key_get` lo hace por ti.

**En el BASIC** (el editor e `INPUT`) se escriben los códigos del 32 al 126,
`£` (que es el 96) y `©` (el 127). El juego de caracteres del BASIC es el del
Spectrum, sin sitio para más letras (del `0x80` en adelante van los bloques,
los UDG y los tokens), así que:
- las letras de Latin-1 con tilde, diéresis, cedilla o virgulilla
  (U+00C0–U+00FF) se escriben sin ella: `á` → `a`, `Ü` → `U`, `ñ` → `n`,
  `ç` → `c`, `ý`/`ÿ` → `y` (y también `æ` → `a`, `ø` → `o`, `ð` → `d`);
- `¿` → `?` y `¡` → `!`;
- los demás caracteres que no son ASCII (`€`, `ß`, `þ`, `×`…) se ignoran.

---

## 7. ROM y API

### 7.1 Contenido de la ROM ZX-V

La ROM (`0x1004_0000`) contiene el intérprete BASIC, el editor, las rutinas de la
API y el manejador de interrupciones y excepciones. **Es el mismo binario en el
hardware y en el emulador.** Todo lo que depende de la plataforma (USB, SD, audio,
reconocer interrupciones) lo hace la capa de plataforma a través de la interfaz
interna (`0x2000_1240`): en la Pico la implementa el firmware y en el emulador el
propio emulador.

La plataforma rellena la interfaz antes de saltar a la ROM. Versión 7:

| Desp. | Contenido |
|---|---|
| `+0x00` | Versión de la interfaz (7) |
| `+0x04` | `void irq_ack(void)`: reconoce la interrupción de VBLANK; la ROM la llama al principio del manejador |
| `+0x08` | `u32 time_us(void)`: contador de microsegundos |
| `+0x0C`…`+0x40` | Sistema de ficheros de la tarjeta (desde la versión 2), en este orden: `fs_open`, `fs_read`, `fs_write`, `fs_close`, `fs_seek`, `fs_stat`, `fs_remove`, `fs_rename`, `fs_mkdir`, `fs_chdir`, `fs_getcwd`, `fs_opendir`, `fs_readdir`, `fs_closedir`. Mismas firmas que las funciones 14–17 y 21–30 de la API (§7.3) |
| `+0x44`, `+0x48` | El reloj (desde la versión 3): `clock_get` y `clock_set`, con las firmas de las funciones 48 y 49 (§7.9) |
| `+0x4C`, `+0x50` | El idioma (desde la versión 4): `u32 lang_get(void)` y `int lang_set(u32 idioma)` (§7.10) |
| `+0x54`, `+0x58` | Las preferencias (desde la versión 5): `u32 prefs_get(void)` y `void prefs_set(u32 prefs)` (§7.11) |
| `+0x5C`, `+0x60` | Actualizar el firmware (desde la versión 6, solo la Pico): `int update_info(void *info)` y `int update_start(void)` (§7.12) |
| `+0x64` | El Wi-Fi (desde la versión 7, solo la Pico): `int wifi(int op, void *buf)` (§7.13) |

En la Pico, el sistema de ficheros es FatFs en el núcleo de servicios: la
función de la plataforma deja la petición en un buzón y espera la respuesta. La
ROM rellena las entradas de ficheros de la API con estos mismos punteros.

En el emulador, estas funciones apuntan a ranuras de la zona de firmware que
contienen una instrucción *custom-0* (opcode `0x0B`), que el emulador ejecuta
en C. En la Pico, su código está en la propia interfaz (desde `+0x100`), porque
la flash del firmware está cerrada con PMP para la CPU.

**La ROM aparte.** Desde la 1.2.0, cada versión publica, junto a los demás paquetes,
`zxv-rom.zip`, para quien hace su propia plataforma (otro emulador, otra
placa): la ROM y el disco ROM, los mismos bytes que llevan el emulador y el
firmware, sin depender de dónde van en la flash de la Pico ni de cómo son
los `.uf2`. La última está siempre en
`https://github.com/cronomantic/ZX-V/releases/latest/download/zxv-rom.zip`.
Lleva tres ficheros:

| Fichero | Qué es |
|---|---|
| `rom.bin` | La ROM, en bruto: va en `0x1004_0000` y se entra por su principio |
| `romdisk.bin` | El disco ROM (la unidad `ROM:`, §7.7), en bruto, con su cabecera `ZXVROMD1`: va en `ZXV_ROMDISK_BASE` |
| `manifest.json` | Lo que hay que saber de los dos, abajo |

```json
{
  "format": 1,
  "version": "1.2.0",
  "interface": 7,
  "rom": { "file": "rom.bin", "address": "0x10040000", "max_size": 524288,
           "size": 204892, "sha256": "…" },
  "romdisk": { "file": "romdisk.bin", "address": "0x10400000", "max_size": 2600960,
               "size": 1425328, "sha256": "…" }
}
```

- `format`: el del manifiesto, 1. Las claves nuevas se añaden sin cambiarlo
  (quien lo lee se salta las que no conoce). Si una clave cambiara de
  sentido, sería otro paquete, con otro nombre.
- `version`: la de ZX-V (`ZXV_RELEASE`).
- `interface`: la versión más alta de la interfaz de arriba que conoce esta
  ROM. Con una plataforma de una versión anterior, la ROM no usa lo que
  falta (mira `+0x00`); si la plataforma es de una más alta, también
  funciona.
- `rom` y `romdisk`: el fichero, la dirección donde va (en hexadecimal), lo
  que puede medir como máximo, lo que mide y su SHA-256.

El nombre del paquete y este formato no cambian; la interfaz sí puede cambiar
(§11.5): la versión dice qué hay.

### 7.2 Tabla de vectores

La API es una **tabla de 256 punteros a función** en `0x2000_0000`, que la ROM
rellena al arrancar. Para llamar a la función `n`:

```asm
    lui  t0, 0x20000          # t0 = 0x2000_0000
    lw   t0, 4*n(t0)          # puntero a la función n
    jalr ra, t0               # llamada con la ABI ilp32
```

Como la tabla está en RAM, un programa puede **redirigir** una entrada para
interceptar una rutina del sistema, igual que se hacía con los ganchos del Spectrum.

### 7.3 Funciones

| n | Función | Descripción |
|---|---|---|
| 0 | `u32 api_version(void)` | La versión de la especificación que cumple la ROM (`mayor << 16 \| menor`, la misma que la variable `VERSION`, §8.1): `0x00010000` en la 1.0; para saber si tiene una función de una 1.x posterior |
| 1 | `void wait_vblank(void)` | Espera al siguiente VBLANK (equivale a `HALT`) |
| 2 | `void set_frame_hook(void (*fn)(void))` | Instala (o quita, con NULL) la función que se llama en cada VBLANK |
| 3 | `u32 time_us(void)` | Contador de microsegundos (circular) |
| 4 | `void set_mode(int modo)` | Cambia el modo de vídeo |
| 5 | `void set_page(int página)` | Cambia la página visible |
| 6 | `void cls(int color)` | Borra la página de dibujo y lleva el cursor del texto arriba a la izquierda |
| 7 | `void plot(int x, int y, int color)` | Dibuja un píxel (origen arriba a la izquierda) |
| 8 | `void print_char(int c)` | Imprime un carácter (su código Unicode) en la posición del cursor, con los colores de `text_colors`. Dibuja ASCII, `©` y las letras del español de la fuente de la ROM (§7.10); los demás salen como `?`. Al escribir en la última columna, el cursor se queda detrás de ella: el carácter siguiente sale al principio de la fila de abajo, un salto de línea baja solo una fila y `\b` borra el último de la fila. En la última fila, lo que baja sube la pantalla una fila; un salto de línea, al momento. `text_at`, `cls`, `set_mode` o cambiar de página de dibujo dejan el cursor donde toca sin subirla. Esto, desde ZX-V 1.4.0 (D292, D293); antes, el cursor bajaba (y la pantalla subía) nada más escribir en la última columna |
| 9 | `void print_str(const char *s)` | Imprime una cadena en UTF-8, como `print_char` |
| 10 | `int key_get(void)` | Siguiente tecla de la cola, o −1 si está vacía |
| 11 | `u32 joy_read(int n)` | Estado del mando `n` (0 a 3: `JOY0` a `JOY3`); con otro `n`, 0 |
| 12 | `void ay_write(int reg, int valor)` | Escribe en el AY mediante la cola |
| 13 | `void beeper_event(int nivel)` | Cambio del beeper con marca de tiempo |
| 14 | `int file_open(const char *nombre, int modo)` | Abre un fichero de la SD |
| 15 | `int file_read(int f, void *buf, u32 n)` | Lee de un fichero |
| 16 | `int file_write(int f, const void *buf, u32 n)` | Escribe en un fichero |
| 17 | `int file_close(int f)` | Cierra un fichero |
| 18 | `int file_load(const char *nombre, void *dir, u32 max)` | Carga un fichero entero en `dir` si cabe en `max` bytes (si no, `ZXV_E_RANGE` y no carga nada); devuelve su tamaño |
| 19 | `void exit_to_basic(int código)` | Vuelve al BASIC: con 0, el informe `0 OK`; con otro código, `W` con ese número (§9.2) |
| 20 | `void report_error(int código, const char *msg)` | Vuelve al BASIC con el informe `W` y el texto `msg` (UTF-8, hasta 79 bytes, que se copian), más ` (código)` si no es 0 (§9.2) |
| 21 | `int file_seek(int f, i32 desp, int desde)` | Mueve la posición (`desde`: 0 inicio, 1 actual, 2 final); devuelve la nueva |
| 22 | `int file_stat(const char *nombre, dirent *e)` | Nombre, tamaño y atributos |
| 23 | `int file_remove(const char *nombre)` | Borra un fichero o una carpeta vacía |
| 24 | `int file_rename(const char *de, const char *a)` | Renombra o mueve |
| 25 | `int dir_make(const char *nombre)` | Crea una carpeta |
| 26 | `int dir_change(const char *nombre)` | Cambia la carpeta actual |
| 27 | `int dir_current(char *buf, u32 n)` | Copia la carpeta actual; devuelve su longitud |
| 28 | `int dir_open(const char *nombre)` | Abre una carpeta para listarla (`""` = la actual) |
| 29 | `int dir_read(int d, dirent *e)` | Siguiente entrada: 1, o 0 al final |
| 30 | `int dir_close(int d)` | Cierra la carpeta |
| 31 | `int zxv_exec(const char *nombre, int *resultado)` | Carga y ejecuta un `.ZXV` (§9.2); deja en `*resultado` lo que devuelve. Desde un programa `.ZXV` da `ZXV_E_ACCESS`: todos se cargan en la misma dirección |
| 32–47 | Gráficos | Ver §7.8 |
| 48 | `int clock_get(zxv_clock *c)` | La fecha y la hora (§7.9) |
| 49 | `int clock_set(const zxv_clock *c)` | Pone el reloj en hora (§7.9) |
| 50 | `int lang_set(u32 idioma)` | Cambia el idioma de la máquina (§7.10) |
| 51 | `void ay_event(u32 tiempo_us, int reg, int valor)` | Escritura en el AY a su hora, por la cola con marca de tiempo (§5.4); con la cola llena, espera |
| 52 | Gráficos | Ver §7.8 |
| 53 | `void text_colors(int tinta, int papel)` | Colores (0–15) del texto de `print_char` y `print_str`. Al arrancar, 0 y 7. `set_mode` borra con el papel |
| 54 | `void text_at(int col, int fila)` | Lleva el cursor del texto a esa celda (desde 0, arriba a la izquierda) |
| 55 | `void beeper_event_at(u32 tiempo_us, int nivel)` | Cambio del beeper a esa hora, por la cola con marca de tiempo (§5.4); con la cola llena, espera |
| 56–58 | Gráficos | Ver §7.8 |
| 59–255 | Libres | Devuelven `ZXV_E_NOSYS` (principio 5) |

Las funciones de ficheros devuelven un valor ≥ 0 si todo va bien o un código
de error negativo (§7.7).

Los números de función no se reordenan nunca. Una función nueva toma el
siguiente número libre, sea de lo que sea (los grupos de las primeras ya se
mezclaron: 48–51 y 53–55 no son gráficos), y la especificación sube su
versión menor, para que un programa la busque con `api_version`.

### 7.4 Interrupciones

- La ROM es dueña de `mtvec`. En cada VBLANK (60 Hz):
  1. Incrementa `FRAMES`.
  2. Llama al gancho de frame, si hay uno, con las interrupciones desactivadas.
  3. Vuelve.
- El gancho es una función C normal: debe ser breve y no puede llamar a
  `wait_vblank`.
- Un programa puede desactivar las interrupciones (`mstatus.MIE`) durante el tiempo
  que quiera. Mientras estén desactivadas no se incrementa `FRAMES`, pero el vídeo,
  el sonido y la entrada **siguen funcionando**, porque los atiende otro núcleo.

### 7.5 Excepciones

Una instrucción ilegal, un acceso indebido (incluida la zona protegida), un acceso
desalineado o un `ebreak` vuelven al BASIC, que lo cuenta con un informe al estilo
Spectrum:

- Si fallaba código nativo llamado desde el BASIC (`USR`), el informe es
  `W Error en el código nativo, línea:sentencia`, y el programa BASIC sigue ahí.
- Si fallaba un programa `.ZXV`, el informe es
  `W Error en el código nativo, 0:1` (o el texto de `report_error`, si lo
  dio). La memoria del BASIC empieza de nuevo: el programa nativo la ocupaba.
- En el MONITOR, el informe dice la causa y el PC, por ejemplo
  `Instrucción ilegal, PC=2003A1F0`.

### 7.6 Reset de emergencia

**Ctrl + Alt + Supr** lo vigila el núcleo de servicios, no la CPU. Reinicia la
máquina entera, como al encenderla, aunque el programa se haya colgado con las
interrupciones desactivadas.

- **Lo que se pierde:** la memoria de la máquina se borra, como al encender: el
  programa que hubiera (BASIC o `.ZXV`) y lo que no se haya guardado. Para
  parar un programa BASIC sin perderlo está BREAK.
- **Lo que queda:** lo que guarda la plataforma, el idioma (§7.10) y las
  preferencias (§7.11). Los ficheros abiertos se cierran: lo escrito antes de
  cerrarlos puede no estar en la tarjeta.
- **Lo que no recibe el programa:** la tecla Supr de esa combinación no llega a la
  cola de teclas.
- **La entrada `ZXV_ROM_BASE + 4`** de la ROM queda reservada: hasta D101 era la
  de Ctrl+Alt+Supr, que reiniciaba solo la CPU para conservar el programa. En el
  RP2350, reiniciar la CPU se lleva también el núcleo de servicios.
- **En el emulador** se hace lo mismo, con las teclas de verdad o con `{RESET}` en
  `--type`. Como Windows (y algunos escritorios de Linux) se quedan
  Ctrl+Alt+Supr, `zxv` y `zxv-sdl` reinician también con **Ctrl+Alt+Fin**, que
  tampoco llega al programa. En la placa, Ctrl+Alt+Fin es una combinación más.

### 7.7 Ficheros (tarjeta SD, disco ROM y unidad EXT:)

La tarjeta usa FAT, FAT32 o exFAT. El emulador la imita sobre una carpeta del
anfitrión (`--sd`), o usa una imagen de tarjeta con el mismo código que la Pico
(`--sd-image`).

**Las unidades.** Las mismas funciones sirven para tres unidades:

- `SD:`, la tarjeta, donde se lee y se escribe.
- `ROM:`, el **disco ROM**: ficheros de solo lectura en la flash
  (`0x1040_0000`, 2.540 KB) que vienen con la máquina, con los ejemplos. En el
  emulador es un fichero (`romdisk.bin`, o `--romdisk`). Lo que escribe en él
  (abrir para escribir, borrar, renombrar, crear carpetas) da `ZXV_E_ACCESS`.
- `EXT:`, la **unidad remota**: los ficheros de una carpeta que sirve otro
  equipo por un enlace de comunicaciones, donde se lee y se escribe (abajo).

Una ruta que empieza por `ROM:`, `SD:` o `EXT:` (sin distinguir mayúsculas) va
a esa unidad **desde su raíz**: `ROM:graphics` es `ROM:/graphics`, y `ROM:`
sola, la raíz. Sin prefijo, la ruta es de la unidad en la que está la carpeta
actual. La carpeta actual puede estar en cualquiera de las tres:
`dir_change("ROM:")` entra en el disco ROM, `dir_change("EXT:")` en la unidad
remota y `dir_change("SD:")` vuelve a la raíz de la tarjeta. `dir_current` da
`/...` en la tarjeta (como siempre), `ROM:/...` en el disco ROM y `EXT:/...`
en la unidad remota. Si no hay disco ROM, lo que va a `ROM:` da
`ZXV_E_NOENT`.

**La unidad EXT:** (D101, fase 4).
- **Quién la sirve.** Cualquier equipo que hable el protocolo de la unidad
  remota (`docs/es/hardware/protocol.md`): un PC, una Raspberry Pi, un móvil,
  otra ZX-V... A ese equipo se le llama **el servidor**. Sirve una carpeta y
  nada fuera de ella: `..` en su raíz se queda en la raíz, como en la tarjeta.
- **Por dónde.** La tira J5 de la placa (la UART de la Pico CPU, la de la
  carga remota) o, con una Pico 2 W, la red (§7.13). Es **una sola unidad**
  sea cual sea el enlace: un programa que usa `EXT:datos.dat` funciona igual
  por cable que por Wi-Fi. Si hay un servidor en cada enlace a la vez, se usa
  el del cable.
- **Sin servidor**, todo lo que va a `EXT:` da `ZXV_E_OFFLINE`. Si el servidor
  se va con ficheros o carpetas abiertos en `EXT:`, siguen ocupando su número
  hasta cerrarlos, y lo que se haga con ellos da `ZXV_E_OFFLINE`. Cuando la
  máquina se reinicia (Ctrl+Alt+Supr, §7.6), el servidor cierra lo que tuviera
  abierto de ella.
- **Las mismas reglas** que en la tarjeta: rutas, nombres (sin distinguir
  mayúsculas, conservando la grafía al crear), modos de `file_open` y
  entradas de carpeta. El servidor no enseña lo que no cumple las reglas de
  los nombres (por ejemplo, con acentos).
- **Lo que no sustituye.** Un servidor puede negarse a sustituir un fichero
  que no escribió la máquina (lo que había en su carpeta con otro
  contenido): `ZXV_E_ACCESS`. El de referencia (`zxv-link`) lo hace, salvo que
  quien lo maneja lo permita.
- **Velocidad.** Por J5, unos 80 KB por segundo: un programa de 100 KB carga
  en algo más de un segundo. La tarjeta es más rápida; leer de `EXT:` mientras
  se juega (música, por ejemplo) va más justo.
- **Qué carpeta.** Siempre una que se elige a propósito, nunca la de un
  programa: la máquina puede crear ficheros en ella. En el emulador, la de
  `--ext` (o la de sus ajustes); sin ella, `EXT:` no tiene servidor.

**La carpeta del programa (el BASIC).** El BASIC apunta la carpeta del
fichero del que cargó el programa (`.zvb`, `.tap`, `.tzx` o `.bas`; `NEW` y los
`.zxv` la borran). `LOAD`, `VERIFY`, `MERGE` y `OPEN #` para leer, con un
nombre relativo que no está en la carpeta actual (probando las extensiones
de cada orden), lo buscan ahí. La carpeta actual va antes; lo que se graba
no cambia. Los programas nativos no la usan: llevan sus ficheros dentro y
miran la carpeta actual (D82).

**Rutas:**
- El separador es `/`. Una ruta que empieza por `/` es absoluta; si no, es
  relativa a la carpeta actual.
- `.` y `..` funcionan. `..` en la raíz se queda en la raíz: no se puede salir de
  la tarjeta.
- **No se distinguen mayúsculas y minúsculas**, pero se conserva la grafía al crear.
- Nombres de hasta 63 caracteres ASCII imprimibles, sin `\ : * ? " < > |` y sin
  acabar en espacio ni en punto. Rutas de hasta 255 caracteres.

**Modos de `file_open`** (se combinan):

| Bit | Nombre | Efecto |
|---|---|---|
| `0x01` | `ZXV_O_READ` | Lectura |
| `0x02` | `ZXV_O_WRITE` | Escritura |
| `0x04` | `ZXV_O_CREATE` | Crea el fichero si no existe (requiere escritura) |
| `0x08` | `ZXV_O_TRUNC` | Lo vacía al abrir |
| `0x10` | `ZXV_O_APPEND` | Empieza al final |

**Límites:** 8 ficheros y 4 carpetas abiertos a la vez en cada unidad. Los
números de los ficheros del disco ROM son el 8 y siguientes, y los de sus
carpetas, el 4 y siguientes; los de la unidad `EXT:`, el 16 y siguientes, y
los de sus carpetas, el 8 y siguientes.

No se puede borrar ni renombrar un fichero abierto, ni abrir para escribir uno que
ya está abierto (`ZXV_E_ACCESS`): en la tarjeta y también en el emulador, con una
carpeta como tarjeta.

**En una tarjeta de verdad** (y con `--sd-image`):
- No salen en los listados los ficheros y carpetas ocultos o de sistema (los que deja
  Windows o macOS), aunque se pueden abrir por su nombre.
- Tampoco salen los nombres que no cumplen las reglas de arriba (por ejemplo, con
  acentos), y esos no se pueden abrir.

**Entrada de carpeta (`dirent`, 72 bytes):** nombre (`char[64]`, terminado en
cero), tamaño (u32, en el desplazamiento 64) y atributos (u32 en el 68; bit 0 =
carpeta). `dir_read` devuelve las entradas en orden alfabético, sin distinguir
mayúsculas.

**Buffers:** deben estar enteros en la SRAM accesible (o en la flash de la ROM,
desde `0x10040000`, si solo se leen). Si no, la función devuelve `ZXV_E_FAULT` sin tocar nada. Leer un fichero
sobre memoria que contiene código es válido: después hay que ejecutar `fence.i`.

**Códigos de error:**

| Código | Nombre | Significado |
|---|---|---|
| −1 | `ZXV_E_NOENT` | No existe |
| −2 | `ZXV_E_EXIST` | Ya existe |
| −3 | `ZXV_E_NAME` | Nombre o ruta no válidos |
| −4 | `ZXV_E_NOTDIR` | Una parte de la ruta no es una carpeta |
| −5 | `ZXV_E_ISDIR` | Es una carpeta |
| −6 | `ZXV_E_NOTEMPTY` | Carpeta no vacía |
| −7 | `ZXV_E_BADF` | Descriptor no válido |
| −8 | `ZXV_E_MFILE` | Demasiados abiertos |
| −9 | `ZXV_E_ACCESS` | Operación no permitida (por el modo, borrar la raíz, o `zxv_exec` desde un programa `.ZXV`) |
| −10 | `ZXV_E_FAULT` | Buffer fuera de la memoria permitida |
| −11 | `ZXV_E_IO` | Error de lectura o escritura |
| −12 | `ZXV_E_NOCARD` | No hay tarjeta |
| −13 | `ZXV_E_NOSPC` | Tarjeta llena |
| −14 | `ZXV_E_FORMAT` | Fichero `.ZXV` no válido |
| −15 | `ZXV_E_RANGE` | No cabe (en la memoria de usuario, o en el buffer de `dir_current` o `file_load`) |
| −16 | `ZXV_E_NOCLOCK` | El reloj no está en hora (§7.9) |
| −17 | `ZXV_E_INVAL` | Valor no válido (una fecha que no existe, §7.9) |
| −18 | `ZXV_E_OFFLINE` | La unidad `EXT:` no tiene servidor (o ha dejado de contestar) |
| −19 | `ZXV_E_CHANGED` | El fichero del programa ha cambiado: sus bancos, o al cargarlo (§9.2) |
| −20 | `ZXV_E_NOSYS` | La ROM no tiene esa función: una entrada libre de la API (§7.3) |

Del −1 al −63 son los de la ROM; del −64 al −127, los de las bibliotecas del
SDK. Ninguno cambia de número en las 1.x.

### 7.8 Gráficos para juegos

ZX-V no tiene hardware de sprites ni de tiles. El «chip gráfico» es un
**motor de la ROM** que se ejecuta en la CPU y dibuja en la VRAM o en memoria; la
pantalla solo muestra la página terminada (4.8). Así:

- El emulador ejecuta el mismo código, así que los píxeles son idénticos en el
  hardware y en el PC, y el motor se prueba como el BASIC.
- La carga del enlace no depende de lo que se dibuje: se envía la página haya un
  sprite o mil.
- Los formatos se pueden mejorar en la ROM sin cambiar la máquina.

El hardware de vídeo aporta lo que no se puede hacer bien por software:

| Recurso | Uso en juegos |
|---|---|
| Dos páginas | Doble buffer: dibujar en la oculta y cambiar `PAGE`, sin parpadeo |
| Scroll y campo virtual (4.9) | Recorrer un escenario mayor que la pantalla dibujando solo la franja que entra |
| Tabla por línea (4.7) | Parallax, pantallas partidas, agua y carreteras pseudo-3D: cada línea elige qué línea de la página muestra y con qué scroll (escala vertical y desplazamiento, sin coste de CPU) |
| Tablas de remapeo (4.6) | Ciclos de color, fundidos y destellos sin tocar la VRAM |

#### Formatos

Todos los gráficos son de **4 bpp como la VRAM** (4.3), y el índice **8 es
transparente** donde se indica. Los tipos y las llamadas están en
`sdk/include/zxv_gfx.h` (con el prefijo `zxv_`). Los bitmaps, los tiles
y los sprites preparados van alineados a 4 bytes.

```c
typedef struct {            // Bitmap: una pantalla, una hoja de sprites, un buffer
    u8  *pix;               // primer píxel, alineado a 4
    u16  stride;            // bytes por línea, múltiplo de 4
    u16  w, h;              // en píxeles
    u16  reservado;
} bitmap;

typedef struct {            // Mapa de tiles
    const u16 *cells;       // celdas, fila a fila
    u16  w, h;              // en celdas
    const u8 *tiles;        // gráficos de los tiles, seguidos (32 o 128 B cada uno)
    u8   size;              // lado del tile: 8 o 16
    u8   flags;             // bit 0: el mapa se repite en las dos direcciones
} tilemap;

typedef struct {            // Textura del modo 7
    const u8 *texels;       // 1 byte por texel (0–15), fila a fila
    u8   log2size;          // lado = 2^log2size (de 1 a 10: de 2 a 1024; en la
                            // RAM de usuario caben hasta 256 × 256, 64 KB)
    u8   wrap;              // 1: se repite; 0: fuera se ve el color 'out'
    u8   out;
    u8   flags;             // bit 0: el 8 no se dibuja
} m7tex;

typedef struct { i32 u, v, du, dv; } m7line;   // coma fija 16.16

typedef struct {            // Plano girado y ampliado, para m7_affine (16.16)
    i32  x, y;              // el punto del plano que va en el centro
    i32  angle;             // 0x10000 = una vuelta, en el sentido del reloj
    i32  zoom_x, zoom_y;    // aumento en cada eje del plano: 0x10000 = 1
    i16  cx, cy;            // el centro, en el destino (enteros)
} m7aff;

typedef struct {            // Cámara para m7_camera (coma fija 16.16)
    i32  x, y;              // posición sobre la textura
    i32  height;            // altura sobre el suelo
    i32  angle;             // 0x10000 = una vuelta completa
    i32  focal;             // distancia focal, en píxeles
    i16  horizon;           // línea del destino donde está el horizonte (entera)
    i16  reservado;
} m7cam;
```

- **Sprite preparado:** `spr_prepare` convierte un rectángulo de un bitmap en un
  bloque opaco con la máscara de cada palabra de 32 bits ya calculada, para
  dibujar 8 píxeles por operación con `dst = (dst & ~m) | (src & m)`. Su formato
  interno lo decide la ROM.
- **Sprite escalado:** `spr_draw_scaled` lo dibuja en `w × h` píxeles
  eligiendo el más cercano: el píxel `i` de los `w` del destino es el
  `floor((2·i + 1)·ancho / (2·w))` del sprite (el que cae en su centro), y lo
  mismo en vertical. Con espejo, el píxel `i` es el que sería el `w − 1 − i`
  (la imagen sin espejo, al revés). A su tamaño da lo mismo que `spr_draw`.
  Usa unos 2,5 KB de la pila del que la llama.
- **Celda de mapa (u16):** bits 0–11, número de tile (hasta 4096); bit 12, espejo
  horizontal; bit 13, espejo vertical; bit 14, transparente (el 8 deja ver lo de
  debajo; si no, el tile es opaco y se dibuja más deprisa); bit 15, prioridad.
- **Modo 7:** en cada línea del destino, el píxel `x` muestra el texel
  `(u + x·du, v + x·dv)`, con la parte entera de cada coordenada (aritmética
  de 32 bits sin signo: lo negativo cae fuera). Cambiando los parámetros línea
  a línea salen la rotación, el zoom y la perspectiva, como con el HDMA de la
  SNES. Los texels valen 0–15. Con el bit 0 de `flags`, los del 8 (y lo de
  fuera, si `out` es el 8) no se dibujan.
- **Modo 7 con un mapa** (`m7_draw_map`): el plano es un mapa de tiles,
  como en la SNES. El píxel `x` muestra el píxel `(px, py)` del mapa, con
  `px = (u + x·du) >> 16` y `py = (v + x·dv) >> 16` en aritmética de 32 bits
  **con signo**, tal como lo dibujaría `map_draw` (espejos y transparencia
  de cada celda). Si el mapa se repite (`flags` bit 0), se repite en las dos
  direcciones; si no, lo de fuera es del color `out` (0–15), o no se dibuja
  con otro valor (`-1`).
- **Plano girado** (`m7_affine`): rellena `l[i]` para la línea `i` del
  destino (desde la 0) de forma que el píxel `(X, Y)` muestra
  `(x, y) + Z⁻¹·R(−angle)·(X − cx, Y − cy)`, con `Z = diag(zoom_x, zoom_y)`
  y `R` la rotación (la imagen se ve girada en el sentido del reloj, con la
  y hacia abajo). Usa el mismo seno que `m7_camera`. Con un aumento de 0 o
  menos no escribe nada.
- **Trama** (`gfx_pattern`): con una trama, línea, rectángulo, triángulo,
  polígono y círculo pintan el píxel `(x, y)` del destino con su color si
  el bit `7 − (x mod 8)` de `pat[y mod 8]` es 1, y si es 0, con el color
  `paper` (0–15) o nada (otro valor, `-1`). Sin trama (`NULL`), color
  liso. Cada programa empieza sin trama; el resto del motor no la usa.
- **Cámara:** `m7_camera` rellena `l[i]` para la línea `i` del destino (desde
  la 0): a la distancia `height·focal / (i − horizon)`, mirando en la
  dirección `angle` (0 = hacia `u` creciente), con el centro del destino en
  `x`. Las líneas del horizonte para arriba quedan a cero; se dibuja con
  `m7_draw(t, l + y0, y0, n)`.
- **Líneas:** en cada paso del eje mayor, el otro avanza
  `floor((2·k·dm + dM) / (2·dM))` (el píxel más cercano a la recta).
- **Seno:** el motor usa una tabla de un cuarto de vuelta con interpolación
  lineal, solo con enteros.

#### Funciones

Las funciones de gráficos son las 32–47, 52 y 56–58 de la tabla de vectores;
las nuevas, de lo que sean, toman el siguiente número libre (§7.3).

| n | Función | Descripción |
|---|---|---|
| 32 | `void gfx_target(const bitmap *b)` | Destino de dibujo; `NULL` = la página de dibujo |
| 33 | `void gfx_draw_page(int página)` | Elige la página de dibujo (también para `cls`, `plot` y el texto). Su tamaño sigue a `MODE` y `VSIZE` |
| 34 | `void gfx_clip(int x0, int y0, int x1, int y1)` | Rectángulo de recorte del destino (x1 e y1 excluidos) |
| 35 | `void gfx_blit(const bitmap *src, int sx, int sy, int w, int h, int x, int y, int flags)` | Copia un rectángulo. `flags`: bit 0 espejo horizontal, bit 1 espejo vertical, bit 2 transparente |
| 36 | `u32 spr_prepare(const bitmap *src, int sx, int sy, int w, int h, void *buf)` | Prepara un sprite (hasta 1024 × 1024; lo que cae fuera del bitmap es transparente); con `buf = NULL` solo devuelve los bytes que necesita: 8 + h·⌈w/8⌉·8 |
| 37 | `void spr_draw(const void *spr, int x, int y, int flags, const u8 *colores)` | Dibuja un sprite con máscara. `flags` como en `gfx_blit`; `colores` es una tabla de 16 para recolorearlo (`NULL` = tal cual) |
| 38 | `int spr_collide(const void *a, int ax, int ay, const void *b, int bx, int by)` | 1 si algún píxel opaco de los dos sprites coincide (a su tamaño) |
| 39 | `void map_draw(const tilemap *m, int mx, int my, int x, int y, int w, int h, int filtro)` | Dibuja la parte del mapa que empieza en el píxel `(mx, my)` del mapa en el rectángulo `(x, y, w, h)` del destino. `filtro`: 0 todas las celdas, 1 sin prioridad, 2 solo con prioridad |
| 40 | `u16 map_cell(const tilemap *m, int px, int py)` | Celda que hay en el píxel `(px, py)` del mapa (para colisiones con el escenario) |
| 41 | `void m7_draw(const m7tex *t, const m7line *l, int y, int n)` | Dibuja `n` líneas en modo 7 a partir de la línea `y` del destino |
| 42 | `void m7_camera(m7line *l, int n, const m7cam *c)` | Calcula las líneas de un suelo en perspectiva a partir de una cámara (posición, altura, ángulo, horizonte y distancia focal) |
| 43 | `void gfx_line(int x0, int y0, int x1, int y1, int c)` | Línea |
| 44 | `void gfx_rect(int x, int y, int w, int h, int c)` | Rectángulo relleno |
| 45 | `void gfx_tri(const i16 *p, int c)` | Triángulo relleno (3 pares x, y) |
| 46 | `void gfx_poly(const i16 *p, int n, int c)` | Polígono relleno de 3 a 64 vértices (regla par-impar) |
| 47 | `void gfx_circle(int x, int y, int r, int c, int relleno)` | Círculo o disco |
| 56 | `void gfx_pattern(const u8 *pat, int papel)` | Trama de 8 × 8 para las figuras (43–47); `NULL`, color liso |
| 57 | `void m7_draw_map(const tilemap *m, const m7line *l, int y, int n, int fuera)` | Como `m7_draw`, con un mapa de tiles como plano; `fuera`: el color de lo de fuera de un mapa que no se repite, o `-1` |
| 58 | `void m7_affine(m7line *l, int n, const m7aff *a)` | Calcula las líneas de un plano girado y ampliado alrededor de un punto |
| 52 | `void spr_draw_scaled(const void *spr, int x, int y, int w, int h, int flags, const u8 *colores)` | Dibuja un sprite estirado o encogido a `w × h` (de 1 a 4096; si no, nada), con `flags` y `colores` como `spr_draw`: para lo que se acerca o se aleja |

Reglas comunes:

- Las coordenadas son con signo y todo se recorta contra el rectángulo de
  recorte: un sprite puede estar a medias fuera de la pantalla, y nunca se
  escribe fuera del destino.
- El orden de dibujo da las prioridades. Un frame típico es: mapa de fondo
  (`filtro` 1), sprites y la parte delantera del mapa (`filtro` 2).
- Los triángulos y polígonos usan la regla de cobertura superior-izquierda, así
  que dos triángulos con un lado común no se solapan ni dejan huecos.
- **El resultado está definido píxel a píxel por el código de la ROM.** Si una
  implementación acelera una función, debe dar exactamente los mismos píxeles, y
  las pruebas lo comprueban.
- Copiar un bitmap sobre sí mismo con zonas que se solapan no está definido.

Desde el BASIC se usa con `GRAB`, `TILE`, `MAP`, `TEXTURE`, `SPRITE`,
`FLOOR`, `POLY`, `BOX`, `DISC`, `CLIP`, `WAIT`, `HIT`, `CELL` y `PIXEL` (ver
[basic.md §9.8](basic.md)).

El motor está en `rom/src/gfx/`, en C portable. Las pruebas lo comparan con
versiones de referencia escritas píxel a píxel (con parámetros y recortes
aleatorios) y comprueban que la ROM, compilada para RISC-V, dibuja la misma
escena que el motor compilado para el PC, bit a bit.

#### Rendimiento (medido en una Pico 2)

A 144 MHz y 60 fps hay **2,4 millones de ciclos por frame**. Estas cifras son
ciclos reales en una Pico 2 (medidos a 150 MHz: en ciclos apenas cambia), con
el motor ejecutándose desde la flash como la ROM (`pico/bench`). El emulador cuenta los ciclos de
cada instrucción como el Hazard3 (las divisiones, las esperas de las cargas y
los saltos: D175; y ejecutar desde la flash, D197); en la máquina, lo que
no cuenta son los fallos de la caché de la flash, compartida con el núcleo 1
(D173): el motor tarda de un 2 a un 4 % más que en el emulador, y hasta un
10 % en las llamadas que más fallan (medido el 1-12-2026). Desde la RAM no
mejora más de un 16 % (y en las operaciones largas, nada): la caché de la
flash basta.

| Operación | Modo 0 (256×192) | Modo 1 (512×384) |
|---|---|---|
| Borrar la página | 28.000 ciclos (1,2 %) | 64.000 (2,7 %) |
| Mapa de tiles de 8×8 completo, alineado | 93.000 (3,9 %) | 280.000 (11,7 %) |
| Mapa de tiles de 8×8 completo, desplazado | 315.000 (13,1 %) | 1,14 M (48 %) |
| Mapa de tiles de 16×16 completo, alineado | 52.000 (2,2 %) | 153.000 (6,4 %) |
| 100 sprites de 16×16 con máscara | 146.000 (6,1 %) | 134.000 (5,6 %) |
| 100 sprites de 16×16 escalados a 32×32 | 1,50 M (63 %) | 1,48 M (62 %) |
| 100 sprites de 16×16 escalados a 12×12 | 668.000 (28 %) | 653.000 (27 %) |
| Modo 7 a pantalla completa (~15 ciclos por píxel) | 738.000 (31 %) | 2,90 M (121 %) |
| Modo 7 con un mapa de tiles de 8 × 8, pantalla completa (~36 por píxel; en el emulador, falta la Pico) | ~1,77 M (72 %) | ~7 M (290 %) |
| 100 triángulos de unos 470 píxeles | 688.000 (29 %) | 675.000 (28 %) |
| 100 líneas al azar (con D195, medido en la máquina) | 249.000 (10 %) | 483.000 (20 %) |

- Con el campo virtual (4.9) el escenario no se redibuja: el scroll lo hace el
  vídeo y solo se dibuja la franja que entra (una columna de 8 × 144 píxeles
  cuesta unos 19.000 ciclos en modo 0, el 0,8 %). En modo 1 es casi obligatorio:
  redibujar el mapa desplazado entero se lleva el 48 % del frame.
- En modo 1, el modo 7 a pantalla completa no cabe en un frame: hay que
  limitarlo al suelo (en `sdk/examples/graphics`, 56 líneas en modo 0 cuestan
  unos 215.000 ciclos) o ir a 30 fps.
- Un sprite escalado cuesta unas tres veces lo que uno de su tamaño final, y
  algo más en los pequeños (unos 6.700 ciclos por sprite de 12×12): para unos
  pocos objetos que se acercan, no para todos. En la Pico va a 1,08 ciclos
  por instrucción, casi lo que cuenta el emulador.
- `zxv --profile` da un perfil por muestreo del programa (ver
  [la guía del emulador](../docs/es/emulator.md)).

#### Aceleración (opcional)

El RP2350 tiene interpoladores (pensados para el modo 7 y para buscar tiles, a
unos 3–5 ciclos por píxel) y DMA, pero los programas no pueden usarlos (9.1).
Si las medidas lo piden, algunas funciones de esta sección pasarán a la
interfaz de plataforma (7.1), como los ficheros: en la Pico usarán esos
periféricos, y en el emulador habrá una versión en C con los mismos píxeles.
Para el programa no cambia nada: llama a la misma entrada de la tabla.

### 7.9 Reloj

La máquina tiene **fecha y hora**: en la Pico, un reloj con su pila (un PCF8563 o un
DS3231);
en el emulador, el reloj del ordenador. Con ellas se fechan los ficheros que
se crean o se cambian en la tarjeta.

**`zxv_clock` (8 bytes):**

| Desp. | Tipo | Contenido |
|---|---|---|
| `+0` | u16 | Año, de 2000 a 2099 |
| `+2` | u8 | Mes, 1–12 |
| `+3` | u8 | Día, 1–31 |
| `+4` | u8 | Hora, 0–23 |
| `+5` | u8 | Minutos, 0–59 |
| `+6` | u8 | Segundos, 0–59 |
| `+7` | u8 | Día de la semana, 1 (lunes) a 7 (domingo). Lo pone `clock_get`; `clock_set` no lo mira |

- **`clock_get`** devuelve 0, o `ZXV_E_NOCLOCK` si el reloj no está en hora: no hay
  reloj, se le acabó la pila o nunca se puso en hora. Entonces no toca `*c`.
- **`clock_set`** devuelve 0, o `ZXV_E_INVAL` si la fecha no existe o está fuera
  de 2000–2099. Sin reloj, la hora se mantiene hasta que se apaga la máquina.
- **La hora es la local**, sin zonas ni cambio de horario: la que se le pone.
- Las dos son lentas (pasan por la plataforma): para medir tiempos, `time_us` o
  `FRAMES`.
- Los ficheros sin reloj en hora se fechan el 1 de enero de 2026.

### 7.10 Idioma

La máquina tiene un **idioma**: el de los textos de la ROM (los informes del
BASIC, la barra y el menú del editor). Es un código ISO 639-1 de dos letras
minúsculas guardado en un u32, la primera letra en el byte bajo:
`ZXV_LANG('e', 's')` = `0x7365`.

- **Dónde está.** La variable `LANG` (§8.1) tiene el actual; los programas la
  leen ahí (`zxv_lang_get()` en el SDK). Para cambiarlo, `lang_set` (función 50),
  que lo guarda también en la plataforma: devuelve 0, o `ZXV_E_INVAL` si no son
  dos letras minúsculas. En el BASIC, `LANGUAGE "es"`.
- **Al arrancar en frío**, la ROM lo pide a la plataforma (`lang_get`, desde la
  versión 4 de la interfaz); tras una excepción se queda el que había.
  Con una plataforma anterior, o si lo que da no vale, el inglés.
- **Persistencia.** En la Pico se guarda con la hora en el reloj (en registros
  de la alarma que ZX-V no usa): sobrevive al
  apagado mientras dure la pila. Sin reloj se queda hasta que se apaga; el de
  fábrica es el inglés, como cuando la ROM no sabe el idioma. En el emulador
  lo da `--lang` o la aplicación, que lo guarda en sus ajustes.
- **Idiomas de la ROM:** inglés (`en`) y español (`es`). Cualquier otro código vale,
  y la ROM saca sus textos en inglés; así un programa puede usar `LANG` para
  elegir los suyos.
- **Los textos** van en UTF-8. La fuente de la ROM tiene, además de ASCII, las
  letras del español (`á é í ó ú ü ñ Á É Í Ó Ú Ü Ñ ¿ ¡`) en una tabla aparte:
  no cambian los códigos de los caracteres del BASIC (de `0x80` en adelante
  siguen siendo los bloques, los UDG y los tokens). En la impresora y en los
  ficheros, esas letras salen sin tilde.

### 7.11 Preferencias

La máquina guarda unas **preferencias**: bits que cambia el usuario y que
siguen al apagarla, como el idioma. Están en la variable `PREFS` (§8.1).

| Bit | Nombre (SDK) | Qué es |
|---|---|---|
| 0 | `ZXV_PREF_NO_CLICK` | Las teclas del editor del BASIC no hacen clic |
| 1 | `ZXV_PREF_BOOT_MENU` | El arranque en frío empieza en el menú de arranque, no en el editor (D237) |
| 2–3 | | Reservados, a 0 |

- **El clic de las teclas**, como el del 128K: cada tecla del editor del
  BASIC (y de `INPUT`, del menú EDIT y de las esperas de una tecla) hace un
  clic de 2 ms en el beeper, cuatro ciclos a 2 kHz, por la cola con marca de
  tiempo (§5.4), sin esperar. Si quedan más teclas en la cola (un texto
  pegado o tecleado por el anfitrión), no suena: así no zumba. Los programas
  que leen el teclado (`INKEY$`, la API) no lo hacen. Se quita y se pone en
  el menú EDIT del editor.
- **El menú de arranque**, como el del 128 (D237): con el bit 1, al
  encender (o tras RESET o Ctrl+Alt+Supr) la ROM enseña un cuadro con el
  Cargador (un navegador de los programas de `SD:`, `ROM:` y `EXT:`, que los
  lanza y al que se vuelve cuando acaban), el BASIC, las Opciones de la
  máquina, Diagnóstico (la prueba de la placa, `ROM:/boardtest.zxv`) y Acerca de, que se
  maneja con el teclado o con el mando; tras una excepción o un programa, no
  (salvo que el programa lo lanzara el Cargador o el menú). Se pone y se
  quita en el menú EDIT del editor y en las Opciones del propio menú.
- **Dónde están.** La ROM las lee de la plataforma al arrancar en frío
  (`prefs_get`, desde la versión 5 de la interfaz) y las deja en `PREFS`; tras
  una excepción se quedan las que había. Al cambiarlas, se las pasa
  (`prefs_set`). Con una plataforma anterior, ninguna, hasta que se apague.
- **Persistencia.** En la Pico se guardan en el reloj, con el idioma. En el emulador, `zxv` las guarda en sus ajustes
  y la web en el almacenamiento del navegador; `zxv-cli` y `zxv-sdl` empiezan
  sin ninguna, o con `--no-click`. Al cargar una instantánea, el emulador
  pone en `PREFS` las de ahora, no las que traía la memoria: son del
  usuario, no del programa.

### 7.12 Actualizar el firmware

En la máquina, el firmware de las dos Pico (con la ROM y el disco ROM) se
actualiza desde la tarjeta (D96): el fichero `zxv-update.bin`
(`ZXV_UPDATE_FILE`) en la carpeta raíz y, en el menú EDIT del editor,
**Actualizar firmware**. El emulador no lo tiene (la versión 5 de la
interfaz), y el cuadro lo dice.

- **`int update_info(void *info)`** mira el fichero y deja en `info`
  (`ZXV_UPDATE_INFO_SIZE`, 48 bytes) tres versiones, cadenas de hasta 15
  caracteres con su 0: la del fichero (`+0`), la de la Pico CPU (`+16`) y la
  de la Pico ULA (`+32`, vacía si la ULA no la cuenta). Da 0 si se puede
  actualizar, o `ZXV_E_NOCARD`, `ZXV_E_NOENT` (no está el fichero),
  `ZXV_E_FORMAT` (no es una actualización de ZX-V) o `ZXV_E_ACCESS` (la
  flash de la CPU no tiene particiones: hay que grabarla por USB una vez).
- **`int update_start(void)`** reinicia las dos Pico en el modo de
  actualización; si vuelve, con el error. Lo que pasa después, con su propia
  pantalla, lo cuenta [El firmware](../docs/es/hardware/firmware.md#cómo-se-actualiza).

Sin tarjeta, también desde un PC por J5 (D105): `zxv-link update` sirve el
fichero como `EXT:/zxv-update.bin` y se lo pide a la máquina (la petición
`UPDATE` del protocolo de la carga remota, docs/es/hardware/protocol.md).
Los programas no lo ven: no cambia esta interfaz.

### 7.13 Wi-Fi

Con una **Pico 2 W** como Pico CPU (D106), la carga remota y la unidad
`EXT:` van también por la red: las tramas de J5, cada una en un paquete UDP
firmado (puerto 5612), con un emparejamiento por comparación de números con
cada PC (docs/es/hardware/protocol.md). Los paquetes de la red llevan la
dirección firmada (del PC a la máquina o al revés) y el protocolo de la red
tiene su propia versión (la 2), aparte de la de las tramas: con otra,
`zxv-link` no habla con la máquina y dice cuál hay que actualizar. El firmware es el mismo para la Pico 2
y la Pico 2 W: ve si hay radio al arrancar. El cuadro **Wi-Fi** del menú EDIT
lo maneja con una sola función de la interfaz; los programas no la tienen.

**`int wifi(int op, void *buf)`** (`ZXV_PIF_WIFI`), según `op`:

| `op` | Qué hace |
|---|---|
| `ZXV_WIFI_INFO` (0) | Deja el estado en `buf` (`ZXV_WIFI_INFO_SIZE`, 96 bytes, abajo) |
| `ZXV_WIFI_SCAN` (1) | Empieza a buscar redes; tarda unos segundos (INFO dice cuándo acaba) |
| `ZXV_WIFI_LIST` (2) | Las redes encontradas en `buf` (`ZXV_WIFI_LIST_SIZE`): hasta 10 de 36 bytes, el nombre (32 y su 0), la señal (i8, dBm), si pide contraseña (u8) y el canal (u8); da cuántas |
| `ZXV_WIFI_JOIN` (3) | `buf`: la red y la contraseña, cada una con su 0 (la contraseña, vacía o de 8 a 63 letras): la guarda y se conecta |
| `ZXV_WIFI_OFF` (4) | Olvida la red y se desconecta |
| `ZXV_WIFI_PAIR` (5) | `buf[0]`: `ZXV_WP_OPEN` o `ZXV_WP_CLOSE` (abrir o cerrar el emparejamiento), `ZXV_WP_ACCEPT` o `ZXV_WP_REJECT` (lo que contesta el usuario al código); da el estado |
| `ZXV_WIFI_FORGET` (6) | Olvida todos los PC emparejados |

**INFO:** el estado (`+0`, u8: `ZXV_WS_NONE` sin radio, `OFF` sin red
elegida, `JOINING`, `UP` conectada, `BADAUTH` contraseña incorrecta, `NONET`
no encuentra la red, `FAIL` otro fallo), si está buscando (`+1`), la señal
(`+2`, i8), el emparejamiento (`+3`: `ZXV_WP_CLOSE`, `OPEN` espera a un PC,
`CODE` enseña el código, `DONE` aceptado, `FAILED`), cuántos PC hay
emparejados (`+4`), el código (`+8`, u32, seis cifras), la red (`+12`), la
IP (`+45`, texto), el nombre de la máquina en la red (`+61`: `ZX-V-1A2B`, de
su MAC) y el del PC que se empareja (`+78`).

Sin radio (una Pico 2), INFO da `ZXV_WS_NONE` y lo demás `ZXV_E_ACCESS`. Con
una interfaz anterior a la 7 (el emulador), la ROM no la llama y el cuadro
dice que no hay Wi-Fi.

**Dónde se guarda.** La red, la contraseña y las claves de los PC (hasta 8)
van en un sector de la flash de la CPU (`FLASHMAP_CPU_WIFI`, `0x3FE000`),
fuera de las particiones. Lo escribe el núcleo de servicios mientras el
núcleo 0 espera en la RAM (dentro de la llamada), y la PMP lo cierra al
núcleo 0: un programa no puede leer la contraseña ni las claves.

**Lo que no va por la red:** actualizar el firmware (§7.12): el modo de
actualización solo escucha a J5.

---

## 8. Variables del sistema

### 8.1 Variables (`0x2000_0700`)

| Desp. | Nombre | Tipo | Descripción |
|---|---|---|---|
| `+0x00` | `FRAMES` | u32 | Contador de frames (60 Hz). No es el `FRAMES` del Spectrum (23672 en el BASIC), que cuenta cincuentavos de segundo |
| `+0x04` | `VERSION` | u32 | Versión de la especificación (`mayor << 16 \| menor`): `0x00010000`, la 1.0 (las anteriores, en §11.7) |
| `+0x08` | `FRAME_HOOK` | u32 | Gancho de frame actual (cámbialo con `set_frame_hook`) |
| `+0x0C` | `RAMTOP` | u32 | Tope de la RAM usable; la pila del núcleo 0 empieza aquí |
| `+0x10` | `URAM_START` | u32 | Inicio de la RAM de usuario |
| `+0x14` | `URAM_END` | u32 | Fin de la RAM de usuario (exclusivo) |
| `+0x18` | `CPU_HZ` | u32 | Frecuencia de la CPU |
| `+0x1C` | `SYSFLAGS` | u32 | Bit 0 `LINK_BUSY` (ver 4.8). Bit 1 `BREAK` (tecla de interrupción pulsada) |
| `+0x20` | `LANG` | u32 | El idioma de la máquina (§7.10). Solo lectura: se cambia con `lang_set` |
| `+0x24` | `EDITOR` | u32 | 1 mientras el BASIC espera una orden (en el editor, con un informe en la pantalla o en el menú de arranque, §7.11, donde lo que se teclea lleva al editor); 0 mientras ejecuta algo, también un programa nativo. La escribe la ROM; la página de los juegos para la web (D85) la mira para empezarlos y volver a empezarlos |
| `+0x28` | `PREFS` | u32 | Las preferencias de la máquina (§7.11). Solo lectura: las cambia la ROM |
| `+0x2C` | `PROG_FILE` | u32 | El fichero del programa `.ZXV` en marcha, abierto si lleva bancos (§9.2): su número + 1; 0 si no |
| `+0x30` | `PROG_CRC` | u32 | El CRC de la imagen del programa en marcha; 0 sin programa |

### 8.2 Buzón del depurador del BASIC (`0x2000_2700`)

Lo comparten la ROM y un **anfitrión** que depura un programa del BASIC (el
emulador, el panel de VS Code): el anfitrión escribe órdenes y lee las
respuestas, sin saber BASIC (D86). Cada palabra la escribe solo uno de los
dos. La ROM lo pone a cero al arrancar y escribe su firma; los programas no
lo usan. Las constantes están en `zxv.h` (`ZXV_DBG_...`).

| Desp. | Tipo | Nombre | Quién | Qué |
|---|---|---|---|---|
| `+0x00` | u32 | `MAGIC` | ROM | `0x4456585A` (`ZXVD`): esta ROM tiene depurador |
| `+0x04` | u32 | `VERSION` | ROM | La versión del buzón: 2 (la 1 no tenía el listado) |
| `+0x08` | u32 | `CTRL` | anfitrión | Bit 0 conectado; bit 1 parar en los errores; bit 2 solo en los que no recoge `ON ERROR` |
| `+0x0C` | u32 | `PAUSE` | anfitrión | Al cambiar, el programa para en la sentencia siguiente |
| `+0x10` | u32 | `CMD` | anfitrión | La orden (byte bajo) y su argumento (`<< 8`) |
| `+0x14` | u32 | `SEQ` | anfitrión | Cambia con cada orden: se escribe después de `CMD` y `TEXT` |
| `+0x18` | u32 | `BPGEN` | anfitrión | Cambia cuando cambian los puntos de ruptura |
| `+0x20` | u32 | `STATE` | ROM | 0 sin programa en marcha; 1 en marcha; 2 parado |
| `+0x24` | u32 | `PAUSE_ACK` | ROM | El último `PAUSE` atendido |
| `+0x28` | u32 | `ACK` | ROM | El último `SEQ` atendido |
| `+0x2C` | u32 | `RESULT` | ROM | Lo que devuelve la orden (abajo) |
| `+0x30` | u32 | `ENDS` | ROM | Cuántos programas depurados han acabado |
| `+0x34` | u16, u8, u8 | `LINE`, `STMT`, `REASON` | ROM | Dónde está parado y por qué: 1 punto de ruptura, 2 paso, 3 pausa, 4 error |
| `+0x38` | u8, u8, u8 | `ERR`, `DEPTH`, `END_REPORT` | ROM | El informe del error que lo ha parado; los `GO SUB` y `PROC` en curso; el informe con el que acabó el programa |
| `+0x3C` | 48 × 4 B | `BP` | anfitrión | Puntos de ruptura: línea (u16), sentencia (u8; 0, la línea entera), activo (u8) |
| `+0x100` | 512 B | `TEXT` | los dos | La expresión o el nombre que se pregunta; la respuesta (con un 0 al final). Al parar por un error y al acabar el programa, la ROM deja ahí el informe, como sale en la pantalla |

**Paradas.** Conectado, antes de cada sentencia de un programa la ROM mira,
por este orden, `PAUSE`, los puntos de ruptura y el paso en curso. Un punto
de una línea entera salta al llegar a ella (también con un salto, como el de
un `NEXT` a la misma línea); uno de una sentencia, en esa sentencia. Las
sentencias se cuentan como en `GO TO línea, sentencia`: separan `:`, `THEN`
y `ELSE`. Con el bit 1 de `CTRL`, también para en los errores de un
programa (no en los de una orden directa, ni en `STOP`), antes de
`ON ERROR` o del informe; al seguir, el error sigue su curso. Parado, la ROM pone la música
en pausa y calla los dos AY, y espera órdenes frame a frame (la máquina
sigue viva); al seguir, devuelve el sonido como estaba. Si el anfitrión
quita el bit 0, el programa sigue.

**Órdenes** (solo con el programa parado, salvo el listado, que también se
atiende sin programa en marcha, mientras el BASIC espera una tecla; la ROM
responde escribiendo `ACK` con el `SEQ` de la orden):

| `CMD` | Orden | `RESULT` y `TEXT` |
|---|---|---|
| 1 | Seguir | — |
| 2 | Paso a paso: la sentencia siguiente, aunque entre en un `GO SUB` o un `PROC` | — |
| 3 | Paso por encima: la siguiente con la misma profundidad o menos | — |
| 4 | Salir: la siguiente con menos profundidad | — |
| 5 | Evaluar la expresión de `TEXT` | 0 y `n⇥valor` o `s⇥longitud⇥texto`; o el informe del error y su mensaje |
| 6 | Las variables, desde la número argumento | Una por línea (abajo) |
| 7 | La pila, desde la llamada número argumento | `gosub⇥línea⇥sentencia` o `proc⇥línea⇥sentencia` por llamada, de la última a la primera: dónde se hizo (línea −1: desde una orden directa) |
| 8 | Los elementos de la matriz de `TEXT` (`a`, `a$`), desde el número argumento | Uno por línea en el orden de la memoria; en las de cadenas, el texto de cada fila. `RESULT` `0xFFFFFFFF` si no existe |
| 9 | El listado, desde la línea argumento | `línea⇥s1,s2...⇥texto` por línea del programa: el texto como lo saca `LIST`, sin el número, con la sangría de los bloques y sin los espacios del final; s1, s2..., dónde empieza cada sentencia en él (en caracteres del texto sin escapar). `RESULT`: la línea por la que seguir, 0 si están todas, o `0xFFFFFFFF` si no queda memoria para hacerlo |

Las respuestas que no caben en `TEXT` siguen por páginas: `RESULT` es por
dónde seguir (el argumento de la orden siguiente), o 0 si está todo. Las
variables: `nombre⇥n⇥valor` (número), `nombre⇥f⇥valor⇥límite⇥paso⇥línea⇥sentencia`
(variable de `FOR`, con dónde está su `FOR`), `nombre$⇥s⇥longitud⇥texto`
(cadena), `nombre⇥N⇥d1,d2...` y `nombre$⇥S⇥d1,d2...` (matrices). En el
texto de las cadenas, lo imprimible va tal cual, `\` doblada y el resto como
`\xHH`, hasta unos 200 caracteres (la longitud es la de verdad); el del
listado se escapa igual, hasta 300. Los números
salen como los escribe `PRINT`.

---

## 9. Programas nativos

### 9.1 Reglas

1. Solo usan la CPU, la memoria de usuario, la VRAM, los registros ZX-V y la
   API. **No acceden a los periféricos del RP2350** (`0x4000_0000`–`0x5FFF_FFFF`,
   `0xD000_0000` y superiores). El emulador lo detecta y lo trata como error.
2. Se sincronizan con el VBLANK (`wfi`, `wait_vblank` o el gancho de frame), nunca
   contando ciclos.
3. Pueden usar toda la RAM de usuario, desactivar las interrupciones y quedarse con
   el núcleo 0 indefinidamente.
4. No escriben en la página de VRAM que se está transfiriendo (ver 4.8).

### 9.2 Formato `.ZXV`

Es un ejecutable con una cabecera de 72 bytes o más (little-endian), seguida
de la pantalla de carga, si la hay, y de la imagen que se copia en
`load_addr`:

| Desp. | Tipo | Campo |
|---|---|---|
| `0x00` | 4 B | Firma `ZXV1` |
| `0x04` | u16 | Tamaño de la cabecera: 72, o más en múltiplos de 4 (hasta 4.096); lo de detrás de los 72 bytes que se describen aquí, de una 1.x posterior, se salta |
| `0x06` | u16 | Versión del perfil de la especificación |
| `0x08` | u32 | `load_addr`: dirección de carga |
| `0x0C` | u32 | `entry`: punto de entrada |
| `0x10` | u32 | Tamaño de la imagen |
| `0x14` | u32 | Tamaño del BSS (se rellena con ceros después de la imagen) |
| `0x18` | u32 | Tope de pila (0 = seguir en la pila actual) |
| `0x1C` | u8 | Modo de vídeo inicial |
| `0x1D` | u8 | Reservado: se escribe a 0 y se ignora al leer (fue el indicador «puede volver») |
| `0x1E` | u16 | Reservado |
| `0x20` | u32 | CRC-32 de la imagen (el de zlib / IEEE 802.3) |
| `0x24` | 28 B | Nombre (ASCII, terminado en cero) |
| `0x40` | u32 | Tamaño de la pantalla de carga (0 = no hay) |
| `0x44` | u32 | Reservado (0) |

- **La pantalla de carga** (D89) va justo detrás de la cabecera (donde dice su tamaño), antes de la
  imagen: los datos de un objeto pantalla de un `.gfx` (modo, color del
  borde, marcas, 0, la paleta si la lleva y los píxeles de la página;
  `dev/basic.md` §9.8). La ROM la pone antes de cargar la imagen, en el modo
  y con el borde que dice, y con su paleta en la tabla 0 si la trae. Si es
  del modo de la cabecera, el programa empieza con ella en la página 0, la
  visible; si no, con la pantalla borrada en su modo.

- **Carga** (`zxv_exec`, `LOAD`). Si el nombre no existe y no tiene extensión,
  se prueba con `.zxv`. La ROM comprueba:
  - la firma, el tamaño de la cabecera y el perfil;
  - que la dirección de carga esté alineada a 4 y el punto de entrada dentro de
    la imagen;
  - que la imagen y el BSS quepan en la RAM de usuario, por debajo de la pila
    actual de la ROM con 4 KB de margen;
  - la cabecera de la pantalla de carga, si la hay;
  - el CRC.

  Todo eso lo comprueba antes de tocar nada, leyendo la imagen a trozos: si
  algo no vale, da el error y lo que había en la memoria (el programa BASIC)
  sigue ahí. Luego vuelve a leer el fichero, pone la pantalla de carga y
  copia la imagen; si entonces la imagen ya no es la misma (el fichero ha
  cambiado), da `ZXV_E_CHANGED`, y el BASIC empieza de nuevo, como al volver
  un programa. Después borra el BSS, ejecuta `fence.i` y pone el modo de
  vídeo de la cabecera, con `VSIZE` a 0 (el tamaño de la pantalla, §4.9). El
  programa empieza justo después de enviarse un cuadro, con el enlace libre
  (`LINK_BUSY` a 0).
- **Pila.** Con tope 0, el programa sigue en la pila actual, por debajo de la de
  la ROM (que empieza en `RAMTOP`), como hacía `USR` en el Spectrum. Con otro
  tope (alineado a 16, por encima del BSS), usa el suyo, y la ROM recupera la
  suya al volver.
- **Ejecución.** El punto de entrada se llama como `int entry(void)`, con la ABI
  ilp32. Para retornar debe conservar `s0`–`s11`, como pide la ABI.
- **La vuelta al BASIC.** El programa ocupaba la memoria del BASIC, que
  empieza de nuevo (el programa BASIC y sus variables se pierden). Lo que
  sonara se calla y los registros de sonido que escribe el programa vuelven a
  sus valores de encender (§5.5). El informe depende de cómo acabe:
  - retorno de `entry`, o `exit_to_basic`, con **0**: `0 OK, 0:1`;
  - con otro código: `W Error en el código nativo (código), 0:1`
    (`W Native code error (código)` en inglés);
  - `report_error(código, msg)`: `W` y el texto del programa, con
    ` (código)` si no es 0; por ejemplo, `W Fichero dañado (5), 0:1`. El
    texto (UTF-8, hasta 79 bytes) se copia
    antes de reiniciar la memoria.
    Con `msg` vacío, el texto de siempre;
  - una excepción (§7.5): `W Error en el código nativo, 0:1`.

  El código nativo llamado con `USR` es distinto: el valor de `a0` es el
  resultado de `USR`, y el programa BASIC sigue ahí.
- **Un `.ZXV` no lanza otro.** Todos se cargan en la misma dirección, así que
  `zxv_exec` desde un programa `.ZXV` devuelve `ZXV_E_ACCESS`; solo el BASIC
  (`LOAD`) y el monitor lanzan programas.
- También se pueden cargar binarios en bruto con `LOAD "x" CODE dirección` y
  ejecutarlos con `RANDOMIZE USR dirección` (ver [basic.md](basic.md)).
- **Los bancos** (D109): datos y código que van detrás de la imagen (el
  cargador no los mira), con un índice y un cierre de 16 bytes al final (`ZXVBANK1`). Si el
  fichero acaba en ese cierre, el cargador lo deja abierto mientras va el
  programa y lo dice en `PROG_FILE`, con la huella en `PROG_CRC` (§8.1); lo
  cierra al volver el programa, al lanzar otro y tras una excepción. El
  formato, en la referencia del SDK; el SDK los lee con `zxv_bank_load` y
  carga los de código desde sus puentes (`tools/zxvbanks.py`).

### 9.3 SDK

Ver [sdk/README.md](../sdk/README.md). Sus cabeceras (`sdk/include`), las
que promete §11.1:
- `zxv.h`: direcciones y constantes.
- `zxv_api.h`: la API desde C (incluye `<stdint.h>` y `<stddef.h>`, así que
  `NULL` y `size_t` están a mano); `zxv_gfx.h`, el motor gráfico.
- `zxv_gfxfile.h` (`gfxfile.c`): lee los ficheros `.gfx`. `zxv_music.h`
  (`music/`): la música y los efectos de los dos AY. `zxv_bank.h`
  (`zxvbank.c`): los bancos. `zxv_page.h`: dibujar en la página sin la ROM.
  `zxv_version.h`: la versión de ZX-V con la que salió el SDK.
- Las bibliotecas opcionales de `sdk/lib` (D111): `zxv_math.h`, `zxv_m7.h`,
  `zxv_mapmove.h`, `zxv_fade.h`, `zxv_input.h`, `zxv_save.h`,
  `zxv_inflate.h`, `zxv_font.h` y `zxv_3d.h`.
- Lo que comparten la ROM, el firmware y el emulador y los programas no
  usan (la interfaz con la plataforma, la actualización, el Wi-Fi) está en
  `zxv_internal.h`, que no es del SDK (D221).
- `zxv.ld` y `crt0.S`: enlazado y arranque.
- La biblioteca estándar de C (picolibc), con los ficheros y carpetas sobre la API.
- `tools/elf2zxv.py`: convierte un ELF en `.ZXV`; `tools/png2gfx.py`, los gráficos
  en PNG en sprites, tiles y mapas; `tools/mkweb.py`, la página web de un
  juego (D85).
- Ejemplos en C: `hello`, `graphics`, `scroll`, `digital`, `files`, `boardtest`,
  `samples`, `estela`, `route128`, `mine`, `street`, `umbra`, `keep`,
  `gonesilent`, `chess`, `player`, `gfxedit`, `fileman` (el gestor de
  ficheros) y `fases` (los bancos); en
  ensamblador, `asmhello` y `asmsprite`. Todos devuelven 0 al acabar bien.
- Ensamblador: `zxv.h` vale en los `.S`, con sus macros (D289), y trae
  `ZXV_CALL(n)`, la llamada a la función *n* por la tabla; `zxv_gfx.h` da ahí
  sus constantes y los desplazamientos de sus estructuras.

---

## 10. Emulador

El emulador es la implementación de referencia en software y el entorno de
desarrollo principal: un núcleo en C11 con cuatro frontales, la aplicación `zxv`
(Qt 6, Windows y Linux), `zxv-sdl`, `zxv-cli` (sin ventana, para pruebas) y la
versión web (WebAssembly). Ver [la guía del emulador](../docs/es/emulator.md).

- **Implementa esta especificación**, no el RP2350: CPU con el perfil de 2.1, mapa
  de memoria, registros, vídeo, los dos AY, beeper, entrada (teclado, ratón y
  mandos del sistema anfitrión) y una carpeta del anfitrión o una imagen como
  tarjeta SD.
- **Instantáneas**: guardan la máquina entera y la continúan exactamente.
- **Ejecuta el mismo binario de la ROM ZX-V** que el hardware. La capa de
  plataforma la implementa el propio emulador.
- **Modo estricto**: avisa de instrucciones fuera del perfil, accesos a periféricos
  del RP2350, accesos a la zona reservada, accesos desalineados y escrituras en una
  página de VRAM en transferencia. Este último aviso solo se da para código fuera
  de la ROM, porque la ROM dibuja con un solo buffer a propósito.
- **Velocidad**: por defecto, los ciclos por frame de la CPU de referencia
  (`--cpu-hz`), y `--turbo` va mucho más deprisa. Cuenta los ciclos de cada
  instrucción como el Hazard3 (las divisiones, las esperas de las cargas, los
  saltos y ejecutar desde la flash: D175, D197); lo que no cuenta son los
  fallos de la caché de la flash (§7.8).
- **Depuración**: desensamblador, puntos de ruptura, vigilancias, paso a paso,
  visor de VRAM, de las colas del AY y de la tabla por línea, y **servidor GDB
  remoto** (`--gdb PUERTO`) para depurar con `riscv gdb`. Los puntos de ruptura
  no cambian la memoria del programa. Con un depurador activo, `ebreak` para la
  CPU en él (2.4). Con `--basic-debug PUERTO`, el buzón del depurador del BASIC
  (8.2) por TCP. Ver [la guía del emulador](../docs/es/emulator.md).

---

## 11. Compatibilidad en las 1.x

Desde la 1.0, esta especificación es una promesa: **un programa hecho
para la 1.0, en BASIC o nativo, funciona igual en todas las 1.x, y los
ficheros que guarda se siguen leyendo.** Lo nuevo de una 1.x puede faltar en
una máquina anterior; cuando falta, se nota de una forma descrita (la función
da −1, el fichero da un error al cargarlo), nunca haciendo otra cosa.

Corregir un error (que la máquina no haga lo que dice esta especificación) no
rompe la promesa: se corrige, y lo dicen las notas de la versión.

### 11.1 Lo que no cambia

- **La CPU** (§2): el perfil de instrucciones, la convención de llamada, los
  CSR que pueden usar los programas y las instrucciones especiales.
- **El mapa de memoria** (§3.1): las zonas, sus direcciones y sus tamaños; la
  RAM de usuario va de `0x2003_4000` a `0x2006_FFFF` (D114), como dicen
  `URAM_START` y `URAM_END`.
- **El área de sistema** (§3.2), en lo que es para los programas: la tabla de
  la API, los registros de vídeo, entrada y sonido, las variables del
  sistema, las colas del AY y del beeper, las tablas de remapeo, las
  paletas, la tabla por línea y el buzón del depurador. Cada registro y cada
  variable conserva su dirección, su tamaño, sus bits y sus valores, con su
  significado.
- **La API** (§7.3): los números de las funciones y lo que hace cada una, con
  sus argumentos, su resultado y sus códigos de error (§7.7).
- **La máquina por frame**: los 60 Hz lógicos, el VBLANK y cuándo se aplican
  los cambios (§4.8); el vídeo (los modos, el formato de píxel, los colores
  de siempre, el campo de juego virtual); el sonido (los dos AY, el beeper,
  la mezcla, los canales de muestras); la entrada (la matriz del Spectrum,
  los mandos, la cola de teclas, el ratón).
- **El BASIC**: sus palabras y lo que hacen, sus informes y los códigos de
  sus palabras en los ficheros (los de ZX-V, con el prefijo `0x01`,
  [basic.md](basic.md)): un `.zvb` de la 1.0 se carga en todas las 1.x. La
  memoria libre al arrancar (93.832 bytes) no baja.
- **El SDK**: los nombres de todas sus cabeceras (§9.3) se conservan, con
  sus tipos, la forma de sus estructuras y el significado de sus valores,
  así que un programa de la 1.0 se compila con el SDK de cualquier 1.x. Un
  `.zxv` ya compilado no necesita compilarse otra vez. Una biblioteca de
  `sdk/lib` no ocupa más memoria en una 1.x con los mismos valores de sus
  `-D` (`ZXV_3D_MAX_FACES`, `ZXV_3D_CHUNK`...): lo nuevo que cueste memoria
  va con un `-D` suyo, apagado.

### 11.2 Cómo crece una 1.x

- **Funciones nuevas:** toman el siguiente número libre de la tabla (§7.3) y
  la versión menor de la especificación sube. Un programa que las use mira
  antes `api_version` (o la variable `VERSION`): en una ROM anterior, esa
  entrada da `ZXV_E_NOSYS`.
- **Códigos de error nuevos:** el siguiente libre, del −1 al −63 los de la
  ROM y del −64 al −127 los de las bibliotecas.
- **Registros, variables, bits y valores nuevos:** van a lo reservado
  (principio 5). En una máquina anterior se leen como 0, así que se
  diseñan para que 0 sea «como antes».
- **La versión** de una 1.x es `1 << 16 | menor` en `api_version` y en
  `VERSION`: un programa compara con la que necesita, nunca con una igual.
- **Una revisión de la placa** (más puertos USB, otra Pico) es una 1.x si
  los programas no ven nada distinto, más allá de lo que ya está reservado.

### 11.3 Los ficheros

| Fichero | Lo que se lee siempre | Cómo crece |
|---|---|---|
| `.zxv` (§9.2) | La firma `ZXV1`, la cabecera de 72 bytes o más y el perfil 1, con los bancos (`ZXVBANK1`) | Los campos reservados, a 0, y más cabecera detrás (que una ROM 1.0 se salta). Usar funciones nuevas no cambia el perfil (el programa mira `api_version`); el perfil solo subiría si cambiara la forma de cargar, y entonces una ROM anterior lo rechaza |
| `.zvb`, `.zvd` ([basic.md](basic.md)) | La versión 1, con sus tipos y sus marcas | Las palabras nuevas, con códigos nuevos. Una marca o una versión que no se conoce no se carga (`R`): nunca se carga a medias |
| `.gfx` ([basic.md](basic.md)) | La versión 1 y sus cinco tipos de objeto | Un tipo de objeto nuevo no cambia la versión: los lectores se saltan los que no conocen (la ROM y el SDK) |
| `.zxm` (D98, D221) | La firma `ZXVMUS02` | Más cabecera (dice lo que mide), su versión menor, efectos nuevos (se saltan) y campos de casilla como efectos. Lo que un reproductor tiene que saber hacer va en un bit de lo obligatorio: uno anterior no la toca (`ZXV_MUSIC_NONE`). Lo que no se pueda leer igual, otra firma |
| Los de `zxv_save.h` (SDK) | El contenedor `ZXVS`, versión 0 | La versión de los datos la pone el programa: si no es la suya, `zxv_save_read` no los carga; uno de otra versión del contenedor, tampoco |
| Los modelos de `zxv_3d.h` (SDK, D220) | La firma `ZX3D`, la versión 1 | Marcas, bits del material y el byte reservado, a 0; lo que no conoce, la biblioteca no lo dibuja (`zxv_3d_add` da −1). Lo que no se pueda leer igual, otra versión |
| Las instantáneas del emulador | Las de la versión 2 a la de la 1.0 | Bloques con nombre: los que no se conocen se saltan. Un emulador anterior no abre las de uno nuevo y lo dice |
| El manifiesto de `zxv-rom.zip` (§7.1) | El formato 1 y el nombre del paquete | Claves nuevas, que quien lo lee se salta. Lo que no se pueda leer igual, otro paquete |

Y una máquina con la 1.0 se actualiza a cualquier 1.x, desde la tarjeta o por
J5 (§7.12): el fichero de actualización se sigue pudiendo leer con el
firmware de la 1.0.

### 11.4 Los protocolos

- **La carga remota por J5** (`HELLO`, versión 6,
  [docs/es/hardware/protocol.md](../docs/es/hardware/protocol.md)): las
  órdenes de la versión 6 no cambian. Las nuevas suben la versión, y un PC
  mira la de `HELLO` antes de usarlas. La unidad `EXT:` va en este mismo
  protocolo.
- **La carga por la red** (versión 2): las dos puntas tienen que tener la
  misma. Si una 1.x la cambiara (por seguridad, por ejemplo), `zxv-link` no
  habla con la máquina y dice cuál de los dos hay que actualizar.
- **El buzón del depurador del BASIC** (§8.2), versión 2: sus palabras no
  cambian. Lo nuevo va a lo reservado del buzón y sube su versión
  (`ZXV_DBG_VERSION`), que un depurador mira si lo necesita.

### 11.5 Lo que queda fuera

- **Lo interno**, marcado así en §3.2: la interfaz entre la ROM y la
  plataforma (`0x2000_1240`) y el espacio de trabajo de la ROM
  (`0x2000_2A00`); además, la RAM reservada, el contenido de la flash (el
  código de la ROM y sus direcciones), el enlace entre las dos Pico y el
  formato interno del fichero de actualización. Sus nombres están en
  `zxv_internal.h`, que no es del SDK; en las cabeceras del SDK, las
  guardas, `ZXV_GFX_NO_API`, las cuentas de dentro de `ZXV_RGB` y
  `ZXV_STD_RGB565` (`ZXV_TO5`, `ZXV_TO6`, `ZXV_STD_CHAN5`,
  `ZXV_STD_CHAN6`), `ZXV_CAST` y lo que una
  estructura de una biblioteca guarda para sí (`zxv_input.priv`).
- **El tiempo**: las cifras de rendimiento (§7.8), la frecuencia de la CPU
  (`CPU_HZ`) y lo que tarda cada instrucción. Una 1.x puede ir más deprisa;
  los programas se sincronizan con el VBLANK (principio 3).
- **Lo que un programa no debe usar**: los periféricos del RP2350 (principio
  4), lo reservado (principio 5) y lo que esta especificación no describe.
- **Los límites del BASIC que dependen del compilador de la ROM**: cuántos
  paréntesis o `FN` anida una expresión puede variar un poco de una versión
  a otra; pasar del límite da siempre `4 Out of memory`.
- **El emulador y las herramientas**: sus opciones pueden crecer, y el modo
  estricto puede avisar de más cosas.

### 11.6 Qué obliga a una 2.0

Cambiar algo de 11.1, quitarlo o darle otro sentido: mover una zona de
memoria, cambiar un registro, una variable o una función, dejar de leer un
fichero de la 1.0, o una máquina en la que los programas vean otra cosa.

### 11.7 Las versiones anteriores a la 1.0

Lo que una máquina con una ROM de antes de la 1.0 no tiene (la variable
`VERSION` dice cuál es):

| Versión | ZX-V | Lo que trajo |
|---|---|---|
| 0.1 | Hasta la 0.10.x | Todo lo demás |
| 0.2 (D109) | 0.11.0 | Las funciones 56–58 (`gfx_pattern`, `m7_draw_map`, `m7_affine`); el bit 0 de `flags` de la textura del modo 7; `PROG_FILE` y `PROG_CRC` (los bancos); los mensajes de `report_error` de hasta 79 bytes (antes, 47) |
| 0.3 (D123) | 0.12.0 | `JOY2` y `JOY3`; el fuego 4, L y R (bits 9 a 11, D118); `joy_read` de 0 a 3 (hasta la 0.11, cualquier `n` distinto de 0 leía `JOY1`) |
| 0.4 (D157) | 0.13.0 | `KEY_HITS` y `JOY0_HITS` a `JOY3_HITS` (antes no cambian: un programa que los compara no ve pulsaciones; con una anterior, se usan los flancos de `KEYMAP` y `JOYn`) |
| 1.0 (D221) | 1.0 | Las entradas libres de la API dan `ZXV_E_NOSYS` (antes, −1); la cabecera del `.zxv` puede medir más de 72 bytes; la versión, congelada |

Lo que falta en una ROM anterior se lee a 0 o, si es una función, no hace
nada (§11.2).

---

## 12. Pendiente

Nada: la 1.0 está congelada (D221). Lo que se añada irá en una 1.x, como
dice §11.2.
