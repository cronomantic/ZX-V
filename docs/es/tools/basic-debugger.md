**Español** · [English](../../en/tools/basic-debugger.md)

# El depurador del BASIC

El emulador de escritorio, `zxv`, trae un depurador para los **programas en
BASIC**: para el programa en la línea que le digas, o cuando da un error, y
enseña el listado con la sentencia que va a ejecutarse, las variables, las
llamadas en curso (`GO SUB` y `PROC`) y las expresiones que quieras vigilar.
Se abre con **Alt+B** (*Depurar > El BASIC…*).

Depura el BASIC de la ROM, el que arranca con la máquina. No hace falta
preparar nada: el programa es el que tienes en la memoria, tecleado o
cargado. Hay otras maneras de depurar, según lo que busques:

| Para | Usa |
|---|---|
| Un programa nativo (en C o en ensamblador) | [El depurador de `zxv`](debugger.md) (Alt+D) |
| Depurar el BASIC desde tu editor, con el listado que estás escribiendo | La extensión de VS Code ([más abajo](#desde-vs-code-y-en-la-placa)) |
| Depurar el BASIC en la placa | La extensión de VS Code, con `zxv-link` ([más abajo](#desde-vs-code-y-en-la-placa)) |
| Ver por qué líneas pasa un programa, sin pararlo | [`TRACE`](../basic/reference.md#trace) |

## Tu primera parada, paso a paso

Con este programa, que suma los cuadrados del 1 al 5 con una subrutina:

```
10 LET total=0: DIM n(5)
20 FOR i=1 TO 5
30 LET n(i)=i*i
40 GO SUB 100
50 NEXT i
60 PRINT "Total: ";total
70 STOP
100 LET total=total+n(i): RETURN
```

1. **Abre `zxv`** y teclea el programa en el BASIC. O guárdalo en un
   fichero `cuadrados.bas` y ábrelo con *Archivo > Abrir…*, que lo carga.
2. **Abre el depurador del BASIC** (Alt+B): sale el listado.
3. **Pon un punto de ruptura en la línea 100:** un clic en el margen, a la
   izquierda del número. Sale un punto (●) y la línea se pone rosa.
4. **Ejecuta el programa:** en la ventana del emulador, `RUN`. El programa
   **se para en la línea 100**: el depurador resalta en amarillo la
   sentencia que va a ejecutarse, y abajo dice *Parado en la línea 100:1,
   por un punto de ruptura*. A la derecha están las variables (`total` vale
   0; `i`, 1) y la pila: *GO SUB, desde la línea 40:1*.
5. **Abre la matriz:** en *Variables*, un clic en la flecha de `n` enseña
   sus cinco elementos.
6. **Vigila una expresión:** en *Vigilar*, escribe `total+n(i)` y pulsa
   Intro. Vale 1, y se vuelve a calcular en cada parada.
7. **Avanza:** F11 ejecuta la sentencia y se para en la siguiente, el
   `RETURN` de la misma línea (*100:2*); otra vez F11, y vuelve a la línea
   50. F5 sigue hasta el próximo punto de ruptura: otra vez la línea 100,
   ahora con `i` a 2.
8. **Quita el punto** (otro clic en el margen) y pulsa F5: el programa
   acaba, y abajo dice *El programa ha acabado: 9 Sentencia STOP*.

## La ventana

![El depurador del BASIC parado en la línea 100 del programa de ejemplo, y los números de la tabla](../../images/tools-basic-window-es.png)

| Nº | Qué es |
|---|---|
| 1 | **El menú Paneles:** enseña u oculta cada panel y la barra |
| 2 | **La barra de ejecución:** seguir, parar y los tres pasos |
| 3 | **Parar en los errores**, y solo en los que no recoge `ON ERROR` |
| 4 | **Quitar los puntos:** quita todos los puntos de ruptura |
| 5 | **El margen:** un clic pone o quita un punto de ruptura en esa línea |
| 6 | **El listado**, con la sentencia que va a ejecutarse en amarillo |
| 7 | **Variables:** las del programa, con su valor |
| 8 | **Pila:** los `GO SUB` y los `PROC` en curso |
| 9 | **Vigilar:** las expresiones que se calculan en cada parada |
| 10 | **El estado:** en marcha, parado (dónde y por qué) o acabado (con qué informe) |

Los paneles se pueden mover, soltar de la ventana y cerrar; el depurador
recuerda cómo los dejas.

## Ejecutar paso a paso

| Botón | Tecla | Qué hace |
|---|---|---|
| Seguir | F5 | El programa sigue hasta el próximo punto de ruptura (o hasta un error, si los para) |
| Parar | Mayús+F5 | Lo para en la sentencia siguiente |
| Paso a paso | F11 | Ejecuta una sentencia y se para en la siguiente, aunque entre en un `GO SUB` o en un `PROC` |
| Por encima | F10 | Lo mismo, pero sin entrar: el `GO SUB` o el `PROC` se ejecuta entero |
| Salir | Mayús+F11 | Sigue hasta salir del `GO SUB` o del `PROC` en curso |

- Los pasos son **de sentencia**, no de línea. Las sentencias se cuentan
  como en `GO TO línea, sentencia`: las separan `:`, `THEN` y `ELSE`. Por
  eso el estado dice dónde con las dos cosas: *100:2* es la segunda
  sentencia de la línea 100.
- **Por encima** y **Salir** paran antes si por el camino hay un punto de
  ruptura: en el ejemplo, *Por encima* en la línea 40 se para en la 100
  mientras el punto siga puesto.
- Seguir y los pasos solo valen con el programa parado; Parar, con el
  programa en marcha.

## Los puntos de ruptura

- **En una línea:** un clic en el margen (lo que hay a la izquierda del
  texto, con el número). Salta al llegar a la línea, también con un salto,
  como el de un `NEXT` que vuelve a ella. Se ve con un punto (●) y la línea
  en rosa.
- **En una sentencia:** Ctrl+clic en ella. Salta solo en esa sentencia. Se
  ve con un rombo (◆) y la sentencia en rosa.
- **Quitarlo:** lo mismo otra vez. **Quitar los puntos**, en la barra, los
  quita todos.

Caben **48**. Van por número de línea: si borras la línea, el punto se queda
sin efecto, y si escribes otra con ese número, vuelve a valer. Se pueden
poner y quitar en cualquier momento: antes de `RUN`, con el programa en
marcha o parado. No se guardan al cerrar `zxv`.

## Parar en los errores

Con **Parar en los errores** marcado (lo está al principio), el programa se
para cuando una sentencia da un error, **antes** de que salga el informe o
de que lo recoja `ON ERROR`: se ven las variables tal como estaban, y el
estado dice cuál ha sido (*Parado en la línea 20:1, por un error: 6 Número
demasiado grande*). Al seguir, el error sigue su curso: sale el informe, o
el programa salta a donde dice `ON ERROR`.

Con **Solo los que no recoge ON ERROR**, además, no se para en los errores
que el programa atrapa: solo en los que van a acabar con él.

No cuentan como error `STOP` (el programa acaba como quería) ni los errores
de una orden directa, la que tecleas sin número de línea.

## Las variables, la pila y lo que vigilas

**Variables.** Todas las del programa, con las locales de los `PROC` en
curso. Se leen de nuevo en cada parada.

| Qué es | Cómo sale |
|---|---|
| Un número | `total` · `0` |
| Una cadena | `a$` · `"hola"` |
| La variable de un `FOR` | `i` · `1 (FOR hasta 5, paso 1; el FOR, en 20:1)`: su valor, hasta dónde va y de cuánto en cuánto, y dónde está su `FOR` |
| Una matriz | `n` · `matriz (5)`, con sus dimensiones. Un clic en la flecha la abre: un elemento por fila, con sus índices (`(2,3)`). En las de cadenas, cada fila es un texto, y la última dimensión es su longitud |

De una matriz se enseñan hasta 1.000 elementos, y de una cadena, unos 200
caracteres. En las cadenas, lo que no es una letra, una cifra o un signo
corriente (los gráficos, los colores) sale como `\x90`, con su código en
hexadecimal, y una `\`, doblada.

**Pila.** Los `GO SUB` y los `PROC` en los que está el programa, del último
al primero, con dónde se hizo cada llamada: *GO SUB, desde la línea 40:1*,
o *desde una orden directa*. Un clic lleva el listado a esa línea.

**Vigilar.** Escribe una expresión arriba y pulsa Intro. Vale lo mismo que
detrás de un `PRINT`: `total+n(i)`, `a$(1 TO 3)`, `PEEK 23672`, una `FN`,
`SCREEN$ (0,0)`… Si no se puede calcular, en su lugar sale el informe (*2
Variable no encontrada*). Para quitar una, selecciónala y pulsa Supr (o
botón derecho, *Quitar*). Se guardan de una vez para otra.

Las calcula el propio BASIC, en cada parada. Una que cambia algo lo cambia
también aquí: con `RND` vigilado, el programa recibe otros números al azar.

## El listado

Es el del programa que hay en la memoria, como lo saca `LIST`, con la
sangría de los bloques. Se actualiza solo: mientras tecleas en el BASIC,
cada segundo más o menos, y en cada parada. Lo que no es una letra, una
cifra o un signo corriente sale como un punto medio (`·`), y de una línea
muy larga, los primeros 300 caracteres.

No se edita aquí: el programa se cambia en el BASIC, en la ventana del
emulador.

## El estado

| Dice | Qué pasa |
|---|---|
| Sin programa en marcha | El BASIC espera una orden. Puedes poner puntos de ruptura |
| En marcha | El programa se está ejecutando |
| Parado en la línea *L*:*S*, por… | Está parado en la sentencia *S* de la línea *L*, por un punto de ruptura, un paso, la pausa (*Parar*) o un error (y dice cuál) |
| El programa ha acabado: … | Con qué informe ha acabado |
| El depurador del BASIC lo está usando un cliente del puerto … (VS Code) | Lo lleva la extensión de VS Code: esta ventana se aparta hasta que acabe |
| Esperando a la ROM | La máquina está arrancando, o lleva una ROM sin depurador del BASIC |

## Mientras está parado

El programa espera dentro del BASIC, y la máquina sigue viva: la pantalla
se queda como está, y la música, en pausa, con los dos AY callados. Al
seguir, el sonido vuelve como estaba.

**Al cerrar la ventana, el programa sigue**, sin pararse ya en nada. Los
puntos de ruptura siguen puestos para cuando la vuelvas a abrir, también si
reinicias la máquina.

Un [programa protegido](../basic/reference.md#programas-protegidos) no se
puede depurar: no enseña su listado ni se para.

## Desde VS Code y en la placa

La [extensión de ZX-V para VS Code](https://github.com/cronomantic/zxv-vscode)
depura lo mismo desde el editor, con los puntos de ruptura sobre el listado
que estás escribiendo. Usa el mismo depurador de la ROM, por tres caminos:

- en **su propio panel**, con el emulador dentro de VS Code;
- en un **emulador aparte**, que le ofrece el depurador por un puerto:
  `--basic-debug PUERTO` en `zxv`, `zxv-sdl` y `zxv-cli`, o, con `zxv` ya
  abierto, *Depurar > Servidor del depurador del BASIC (VS Code)…*, que
  pregunta el puerto;
- en **la placa**, por la tira J5 o por Wi-Fi, con `zxv-link serve
  --basic-debug PUERTO` (ver [Cargar programas desde el
  PC](../hardware/firmware.md#cargar-programas-desde-el-pc-j5)).

Mientras la extensión está conectada a `zxv`, esta ventana se aparta: no se
pueden llevar los dos a la vez.

## El menú Paneles y lo que recuerda

*Paneles* enseña u oculta **Variables**, **Pila**, **Vigilar** y la barra
de **Ejecución**.

| Se recuerda de una vez para otra | No se recuerda |
|---|---|
| El tamaño de la ventana y dónde está cada panel | Los puntos de ruptura |
| *Parar en los errores* y *Solo los que no recoge ON ERROR* | Las matrices abiertas |
| Las expresiones vigiladas | |

## Todas las teclas

| Tecla | Qué hace |
|---|---|
| Alt+B | Abre el depurador del BASIC (en la ventana del emulador) |
| F5 | Seguir |
| Mayús+F5 | Parar |
| F11 | Paso a paso |
| F10 | Por encima |
| Mayús+F11 | Salir |
| Clic en el margen | Pone o quita un punto de ruptura en la línea |
| Ctrl+clic en una sentencia | Pone o quita un punto de ruptura en esa sentencia |
| Intro, en *Vigilar* | Añade la expresión |
| Supr, en *Vigilar* | Quita la expresión elegida |

Las teclas son las de la ventana del depurador. Para teclear en el BASIC
(`RUN`, una línea nueva), pasa antes a la ventana del emulador.

## Desde la línea de órdenes

`zxv` no tiene una opción para abrir esta ventana: se abre con Alt+B. Lo
que sí se puede pedir al arrancar:

| Opción | Efecto |
|---|---|
| `--basic-debug PUERTO` | El servidor del depurador del BASIC en `127.0.0.1:PUERTO`, para la extensión de VS Code. También en `zxv-sdl` y `zxv-cli` |

Las demás, en [Opciones de la línea de órdenes](../emulator.md#opciones-de-la-línea-de-órdenes).
En `zxv-sdl` y en la versión web no hay ventana del depurador del BASIC:
allí, Alt+B cambia el borde.
