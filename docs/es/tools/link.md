**Español** · [English](../../en/tools/link.md)

# La carga remota: `zxv-link-gui`

`zxv-link-gui` es el programa del PC para trabajar con la **máquina de
verdad** sin sacar la tarjeta: ejecutar en la placa un programa que está en
el PC, ver y cambiar lo que hay en su tarjeta, servirle una carpeta del PC
como una unidad más y actualizar su firmware.

Habla con la placa de una de dos maneras:

- **por cable**, con un adaptador USB-serie de 3,3 V en la tira `UART`
  (J5): [cómo se conecta](../hardware/firmware.md#cargar-programas-desde-el-pc-j5);
- **por Wi-Fi**, si la Pico CPU es una Pico 2 W:
  [cómo se prepara](../hardware/firmware.md#cargar-programas-por-wi-fi-pico-2-w).

Viene con el emulador, para Windows y Linux (en la AppImage,
`./ZX-V-*.AppImage zxv-link-gui`). Habla español o inglés, el del sistema, y
tiene dos temas, oscuro y claro (desde la 1.3.0). Lo mismo se hace desde la
consola, para guiones, con
[`zxv-link`](../hardware/firmware.md#cargar-programas-desde-el-pc-j5), y
desde VS Code con la [extensión de ZX-V](https://github.com/cronomantic/zxv-vscode).

## Tu primer programa en la placa, paso a paso

1. **Conecta la placa al PC:** el adaptador en J5 (masa con masa, TX con RX
   cruzados, `VCC` sin conectar), o la Wi-Fi de la máquina puesta.
2. **Enciende la máquina** y déjala en el BASIC.
3. **Abre `zxv-link-gui`.** En **Máquina** salen los adaptadores
   (`COM5 · cable (J5)`) y las ZX-V de la red (`ZX-V-1A2B · Wi-Fi`).
4. **Elige la tuya:** al elegirla, se conecta, y debajo dice qué firmware
   tiene y si el BASIC espera una orden. Una de la red, la primera vez, pide
   [emparejarla](#conectar).
5. **Arrastra a la ventana un programa del PC** (un `.bas`, un `.zxv`), o
   elígelo con **Elegir…**
6. **Pulsa Ejecutar.** La máquina lo lee del PC y lo ejecuta: no se copia a
   la tarjeta.

Cambia el programa en el PC y pulsa **Ejecutar** otra vez: si el anterior
sigue en marcha, pregunta antes de reiniciar la máquina.

Para dejarlo en la tarjeta, arrástralo a la lista de **En la máquina**, con
la unidad **Tarjeta** elegida.

## La ventana

![La ventana de zxv-link-gui conectada a la máquina por el cable, con su disco ROM a la vista, y los números de la tabla](../../images/tools-link-window-es.png)

| Nº | Qué es |
|---|---|
| 1 | **Los menús:** Máquina y Ver |
| 2 | **Máquina:** la lista de adaptadores y de ZX-V de la red, el botón de buscar otra vez y **Conectar** o **Desconectar** |
| 3 | **El estado:** sin conectar, o conectada, con el firmware de la máquina |
| 4 | **Ejecutar un fichero del PC, directo a la memoria** |
| 5 | **Las unidades** de la máquina: la tarjeta, la ROM y `EXT:` |
| 6 | **Lo que se hace con lo elegido:** ejecutar, mandar, traer, carpeta nueva, renombrar y borrar |
| 7 | **La carpeta** en la que estás, con el botón de subir a la de arriba y, a la derecha, el de volver a leerla |
| 8 | **La lista** de lo que hay en esa carpeta |
| 9 | **Cómo va** lo que se está haciendo; mientras dura, aquí sale **Parar** |
| 10 | **Informe de la máquina**, plegado: un clic lo abre |

## Conectar

- **Por cable:** elige el adaptador en **Máquina**. Es el que aparece al
  enchufarlo (`COM5` en Windows, `/dev/ttyUSB0` en Linux). En Linux tienes
  que estar en el grupo `dialout`.
- **Por Wi-Fi:** elige la ZX-V de la red. La primera vez hay que
  **emparejarla** con este PC: hasta entonces no acepta nada de él. Con
  **Emparejar…**, abre en la máquina *EDIT > Wi-Fi > Emparejar un PC* y,
  cuando espere a un PC, acepta aquí. Los dos enseñan el mismo código de
  seis cifras: comprueba que coincide y acepta en la máquina (Enter). Si no
  coincide, recházalo allí.
- El botón de las flechas **busca otra vez** los adaptadores y las ZX-V de
  la red (tarda un segundo y medio).
- **Desconectar** suelta el puerto, para usarlo con otro programa (como la
  extensión de VS Code).
- La próxima vez que lo abras, se conecta solo con la última máquina, si
  está.

## Ejecutar un fichero del PC

Elige el programa (`.zxv`, `.bas`, `.zvb`, `.tap`) con **Elegir…**,
arrastrándolo a la ventana o de la lista de los recientes, y **Ejecutar**.

- La máquina lo lee del PC y lo ejecuta: **no se copia a la tarjeta**.
- Si el programa carga otros ficheros (gráficos, música…), tienen que estar
  en la máquina: es para programas sencillos, como un `.bas` de pruebas. Para
  un juego con sus ficheros, usa [la unidad `EXT:`](#la-unidad-ext) o
  mándalo todo a la tarjeta.
- Si hay un programa en marcha, pregunta antes: la máquina se reinicia
  entera, como con Ctrl+Alt+Supr, y lo que haya en su memoria sin guardar se
  pierde.

## El explorador de la máquina

**En la máquina** es un explorador con tres unidades:

| Unidad | Qué es | Qué se puede hacer |
|---|---|---|
| **Tarjeta** | La tarjeta SD de la máquina (`SD:`) | Todo |
| **ROM (solo leer)** | El disco ROM de la máquina | Ejecutar y traer; no cambiar |
| **EXT: (carpeta del PC)** | La carpeta de este PC que la máquina ve como `EXT:` mientras está conectada | Todo; lo que se borra va a la papelera del PC |

Doble clic (o Enter) en una carpeta entra en ella; en un programa, lo
ejecuta, entrando antes en su carpeta para que encuentre sus ficheros.

| Botón | Tecla | Qué hace |
|---|---|---|
| **Ejecutar** | Enter | Ejecuta en la máquina el programa elegido |
| **Mandar…** | | Manda ficheros del PC a esta carpeta. También arrastrándolos a la lista |
| **Traer…** | | Copia lo elegido a una carpeta del PC (las carpetas no se traen: entra y elige sus ficheros) |
| **Carpeta nueva…** | | |
| **Renombrar…** | F2 | |
| **Borrar** | Supr | Las carpetas, con todo lo que tienen dentro |
| La flecha de subir | Retroceso | La carpeta de arriba |
| Volver a leer | F5 | Lee otra vez la carpeta |

- **Sustituir y borrar preguntan antes.** En la tarjeta no hay papelera: lo
  que se borra no se puede recuperar.
- **Un fichero llega entero o no llega.** La placa lo escribe aparte y solo
  al final, con todo comprobado, le pone su nombre: si algo lo corta
  (**Parar**, el adaptador desenchufado, la placa apagada), el que había con
  ese nombre sigue como estaba.
- Lo que ya está igual en la máquina no se vuelve a mandar.
- **Los nombres** en la máquina: de 1 a 63 letras sin acentos, sin
  `\ / : * ? " < > |` y sin acabar en punto o espacio.

### La unidad EXT:

Con **EXT: (carpeta del PC)** elegida sale el botón **Carpeta…**, que elige
la carpeta del PC que la máquina ve como la unidad `EXT:`. Mientras el
programa está conectado, la máquina lee y escribe en ella como en su
tarjeta: `LOAD "EXT:juego"` carga de tu carpeta de trabajo, sin copiar nada.
Elige una carpeta a propósito, porque la máquina puede escribir en ella. Lo
cuenta [La unidad EXT:](../hardware/firmware.md#la-unidad-ext).

## Actualizar el firmware

*Máquina > Actualizar firmware…* pide un `zxv-update.bin`, dice su versión y
la de la máquina y, si aceptas, actualiza las dos Pico sin tarjeta.

- Solo **por cable**: al reiniciarse para actualizar, la máquina solo
  escucha a J5. Por la red no se puede (hazlo con el adaptador, o desde la
  tarjeta con *EDIT > Actualizar firmware*).
- La máquina se reinicia (lo que haya en su memoria sin guardar se pierde) y
  tarda dos o tres minutos. No la apagues ni desenchufes el adaptador, y no
  cierres el programa: la máquina lee el fichero de este PC.

Los detalles, en [Cómo se actualiza](../hardware/firmware.md#cómo-se-actualiza).

## El informe de la máquina

Abajo, plegado. Es lo que cuenta la máquina cada 5 segundos: el enlace entre
las dos Pico, el sonido, la tarjeta, el USB, el reloj y la Wi-Fi. Sirve para
ver qué pasa cuando algo no va; **Limpiar** lo vacía. Qué dice cada línea,
en [El informe](../hardware/firmware.md#el-informe).

## Los menús y las teclas

| Menú | Opción | Qué hace |
|---|---|---|
| **Máquina** | Buscar otra vez | Vuelve a buscar los adaptadores y las ZX-V de la red |
| | Emparejar... | Empareja este PC con la ZX-V de la red elegida |
| | Actualizar firmware... | [Actualizar el firmware](#actualizar-el-firmware) |
| | Salir | |
| **Ver** | Tema | Oscuro o claro; lo recuerda |

Las teclas son las del explorador: Enter, F2, Supr, Retroceso y F5.

El programa recuerda la última máquina, los programas recientes, la carpeta
de `EXT:` y el tema.

## Desde la línea de órdenes

```
zxv-link-gui [PROGRAMA]
```

Con un programa detrás, lo deja listo para ejecutarlo en la placa. Con
`--lang es` o `--lang en` habla ese idioma (si no, el del sistema); `--help`
y `--version`, lo de siempre. Para guiones y pruebas,
`--screenshot CAPTURA.png` guarda la ventana y acaba, sin conectar con
ninguna máquina; con `--port PUERTO` (un puerto serie o una ZX-V de la red),
conecta antes con ella y espera a que enseñe su carpeta.

Para hacerlo todo sin ventana, [`zxv-link`](../hardware/firmware.md#cargar-programas-desde-el-pc-j5).
