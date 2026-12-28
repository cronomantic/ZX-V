**Español** · [English](../../en/tools/tracker.md)

# El tracker: `zxv-tracker`

`zxv-tracker` es el programa del PC para hacer la música y los efectos de
sonido de un juego de ZX-V. Guarda:

- canciones **`.zxm`**, el [formato propio](../sdk/README.md#el-formato-propio-zxm-y-zxv-music):
  los dos chips AY (seis voces) y hasta 12 pistas de muestras;
- módulos **PT3**, los de Vortex Tracker y los reproductores del Spectrum,
  si la canción solo usa los AY;
- bancos de efectos **AYFX** (`.afb`).

Suena con el mismo código que la máquina (el sintetizador de la ULA, con sus
AY y sus canales de muestras): lo que se oye es lo que sonará. Las canciones
y los efectos los tocan el BASIC, con [`MUSIC`](../basic/reference.md#music)
y [`SFX`](../basic/reference.md#sfx), y los programas en C, con la
[biblioteca de música](../sdk/README.md#música-y-efectos-de-los-trackers).

Viene con el emulador, para Windows y Linux (en la AppImage,
`./ZX-V-*.AppImage zxv-tracker`). Habla español o inglés, el del sistema, y
tiene dos temas, oscuro y claro (desde la 1.3.0). Es software libre con la
licencia MIT: su código está en [`sdk/tools/tracker`](../../../sdk/tools/tracker),
y el del sonido de la máquina, en [`sdk/sound`](../../../sdk/sound) (el mismo
que compilan la Pico ULA y el emulador). Se compila solo con Qt 6 y SDL2
(`cmake -S sdk/tools/tracker -B build-tracker`).

Si ya tienes la música en otro formato (MOD, S3M, XM, MIDI), puedes
convertirla sin abrir el tracker, con
[`zxv-music`](../sdk/README.md#el-formato-propio-zxm-y-zxv-music).

## Tu primera canción, paso a paso

De abrir el programa a oír tu música en la máquina:

1. **Abre `zxv-tracker`.** Empieza con una canción vacía con un AY, en la
   pestaña **Patrones**, con el cursor en la fila 00 del canal A.
2. **Pon el Paso en 4**, en la barra de arriba: es lo que baja el cursor
   cada vez que escribes una nota.
3. **Teclea Z X C V B N M Q.** Las letras hacen de piano: do, re, mi, fa,
   sol, la, si y el do siguiente. Cada nota suena al escribirla, lleva el
   instrumento 1 (que en una canción nueva es una nota plana) y deja el
   cursor cuatro filas más abajo.
4. **Pulsa 1:** pone un silencio (`R--`), para que la última nota no se
   quede sonando.
5. **Pulsa F5** para oír la canción desde el principio; al llegar al final
   vuelve a empezar. **F8** o **Esc** la paran.
6. **Guárdala** (*Archivo > Guardar como*) como `escala.zxm` en la carpeta
   que hace de tarjeta del emulador: `Documentos/ZX-V`, si no la has
   cambiado.
7. **Tócala en la máquina.** Abre el emulador y teclea este programa:

   ```
   10 LOAD "escala" MUSIC
   20 MUSIC PLAY
   30 PRINT "Suena la escala"
   40 PAUSE 0
   ```

   `LOAD … MUSIC` trae la canción y `MUSIC PLAY` la pone a sonar de fondo:
   el programa sigue mientras suena.

![La escala del ejemplo en el patrón: una nota cada cuatro filas en el canal A](../../images/tools-tracker-first-es.png)

A partir de aquí: más notas en los canales B y C, otros instrumentos
(pestaña **Instrumentos AY**, con sus plantillas), más posiciones para
alargar la canción y, si quieres sonidos grabados, pistas de muestras.

## La ventana

![La ventana de zxv-tracker con la escala del ejemplo, y los números de la tabla](../../images/tools-tracker-window-es.png)

| Nº | Qué es |
|---|---|
| 1 | **Los menús** ([Los menús](#los-menús)) |
| 2 | **La barra:** tocar la canción, la posición o desde el cursor, parar y seguir lo que suena; y lo que llevan las notas que escribes: la octava, el paso y los instrumentos |
| 3 | **Las pestañas:** los patrones, los instrumentos AY, los ornamentos, las muestras, los instrumentos de muestras y los efectos AYFX |
| 4 | **Canción:** el título, el autor, la velocidad, el tempo y cuántos AY y pistas de muestras usa |
| 5 | **Posiciones:** el orden de la canción; en cada posición, qué patrón toca cada AY y cada pista |
| 6 | **Las pistas:** el nombre de cada una. Un clic en un nombre la silencia |
| 7 | **El patrón:** las filas de la posición, con la del cursor en el centro. Aquí se escribe la música |
| 8 | **La barra de estado:** dónde está el cursor (o lo que suena) y lo que ocupa la canción |

## Los patrones

Una canción es una lista de **posiciones**, y cada posición dice qué
**patrón** toca cada AY y cada pista de muestras durante sus filas. Un mismo
patrón puede sonar en varias posiciones.

**Las pistas de un AY**, como en Vortex Tracker. Cada fila tiene, primero,
el periodo de la envolvente (`Env.`) y el del ruido (`Ru`), que son de todo
el chip; y, en cada canal (A, B y C):

| Columna | Qué es | Cómo se escribe |
|---|---|---|
| La nota | `C-4`, `D#4`…; `R--` es el silencio | Con el teclado como un piano |
| El instrumento | El instrumento AY que la toca | 1-9 y A-V |
| La envolvente | Su forma (1-E), o F sin ella | En hexadecimal |
| El ornamento | Del 0 al F | En hexadecimal |
| El volumen | Del 1 al F | En hexadecimal |
| El efecto | 1 y 2, el tono baja y sube; 3, portamento; 4 y 5, la posición en el instrumento y en el ornamento; 6, vibrato; 9 y A, la envolvente baja y sube; B, el tempo | El número y su parámetro, en hexadecimal |

**Las pistas de muestras**, a la derecha de las de los AY (M1, M2…): la
nota (`===` suelta la nota), el instrumento (01-80), el volumen (00-40) y
dos efectos, con la letra y el parámetro del MOD, el S3M y el XM.

- **Las notas** se escriben con dos filas del teclado: `Z S X D C V G B H N
  J M` es una octava (las teclas de la fila de arriba hacen de teclas
  negras) y `Q 2 W 3 E R 5 T 6 Y 7 U`, la siguiente. Suenan al escribirlas.
  `1` o `A` ponen el silencio.
- **La octava** de lo que escribes está en la barra, y se cambia con `*` y
  `/` del teclado numérico. El **paso** es lo que baja el cursor tras cada
  nota (0: no se mueve).
- **Seleccionar:** con Mayúsculas y las flechas, o con Mayúsculas y un clic.
  Lo seleccionado se copia, se corta, se pega y se transpone (Ctrl+↑ y
  Ctrl+↓, un semitono; con Mayúsculas, una octava). Sin nada seleccionado,
  se transpone la pista.
- **Supr** borra, **Insert** mete una fila y **Retroceso** la quita.
- **Silenciar una pista:** un clic en su nombre, en la cabecera.
- **Deshacer y rehacer** no tienen límite práctico.

### La canción y las posiciones

En el panel **Canción**:

| Campo | Qué es |
|---|---|
| Título, Autor | Van en el fichero |
| Velocidad | Los pasos por fila, de 1 a 255: más, más lento (el «tempo» de Vortex Tracker). De salida, 3 |
| Tempo | Los pasos por segundo, de 32 a 255: 125 son 50, como en un PT3 (que no tiene otro) |
| AY | Los AY que usa la canción: ninguno, uno o los dos (un TurboSound: seis voces) |
| Pistas de muestras | De 0 a 12. Con ellas, la canción solo se guarda en `.zxm` |
| AY 1 / AY 2 | Con dos AY: el AY cuya tabla y versión se ven, y cuyos instrumentos y ornamentos se editan |
| Tabla, Versión | La tabla de notas y la versión de Pro Tracker 3 (Vortex Tracker usa la tabla 2 y la 3.6) |

En el panel **Posiciones**, la lista del orden y, debajo:

| Botón o campo | Qué hace |
|---|---|
| **+** | Añade una posición detrás, con los mismos patrones |
| **-** | Quita la posición |
| **Copia** | Hace una copia del patrón de la pista del cursor en un patrón libre, y lo pone en esta posición: para variar un trozo sin tocar el original |
| **L** | La canción vuelve a esta posición al acabar |
| Patrón | El patrón de la pista del cursor en esta posición (`--`, ninguno) |
| Filas | Las filas de la posición, de 1 a 256 |

Caben 256 posiciones, 85 patrones por AY y 256 para las pistas de muestras.

## Los instrumentos AY y los ornamentos

Un **instrumento AY** dice cómo suena una nota paso a paso (cada paso, 1/50
de segundo): hasta 64 líneas, con la **vuelta**, la línea a la que vuelve al
acabar. Hay 31, del 1 al V.

![Los instrumentos AY: los pasos de un instrumento, cómo suena una nota y el piano](../../images/sdk-tracker-ins-es.png)

| Columna | Qué es |
|---|---|
| T, N, E | Si en ese paso suenan el tono, el ruido y la envolvente (espacio o un clic los cambia) |
| Tono | El desplazamiento del tono (`^` lo acumula de paso en paso) |
| R/E | El del ruido o, sin ruido, el de la envolvente |
| Vol | El volumen (`+` o `-` lo deslizan); se pinta arrastrando el ratón por su barra |

- **Plantilla…** empieza de un instrumento hecho: nota plana, ataque y
  caída, pulsación, bombo o caja. Se puede deshacer.
- Debajo de las líneas, una gráfica de cómo suena una nota, y un **piano**
  para oírlo (también con el teclado).
- **Insert** y **Supr** añaden y quitan líneas.

Un **ornamento** es lo que se suma a la nota en cada paso, en semitonos (`+`
o `-` cambian el signo): un arpegio, un trino. Hay 16, hasta 64 líneas cada
uno, con su vuelta. En su pestaña suena con el instrumento elegido en la
barra.

## Las muestras y sus instrumentos

Las pistas de muestras tocan sonidos grabados. Hacen falta dos cosas: la
**muestra** (la grabación) y un **instrumento de muestras** que diga qué
muestra suena con cada nota.

**Pestaña Muestras:**

- **Importar WAV…** trae una muestra de un WAV (de 8 o 16 bits, mono o
  estéreo, con su bucle si lo trae), afinada para que un C-4 suene a la
  altura de la grabación, y hace un instrumento que la toca en todas las
  notas. Si la canción no tenía pistas de muestras, pone una.
- Se ve la onda, y el bucle se pone con el ratón.
- Una barra dice lo que ocupan las muestras de los **96 KB** de la memoria
  de sonido. Si una no cabe, al importarla se pasa a ADPCM y, si hace
  falta, a la mitad de muestras.

| Campo o botón | Qué es |
|---|---|
| Formato | 8 bits (suena como se grabó) o ADPCM (ocupa algo más de la mitad) |
| Nota rel. | Los semitonos que se suben a todas las notas |
| Afinación | En 1/128 de semitono |
| Volumen | De 0 a 64 |
| Panorama | Su panorama (0 a la izquierda, 128 en el centro, 255 a la derecha); sin marcar, el de la pista |
| Bucle desde | Se repite mientras suena la nota, desde esa muestra hasta el final |
| **A la mitad** | La mitad de muestras: ocupa la mitad y suena a la misma altura, con menos agudos |
| **Quitar** | Quita la muestra; las notas de los instrumentos que la tenían se quedan sin ella |

**Pestaña Instrumentos de muestras**, como en FastTracker 2. Hay hasta 128,
y su número es el de la columna del instrumento en el patrón:

- **El mapa de notas:** qué muestra suena con cada una de las 96 notas. Se
  elige la muestra y se pinta con el ratón sobre las notas; **En todas las
  notas** la pone en las 96.
- **Las envolventes de volumen y de panorama:** hasta 12 puntos. Un clic
  añade un punto, arrastrarlo lo mueve y el botón derecho lo quita. Cada
  una tiene **Puesta**, **Sostener en el punto** (mientras no se suelte la
  nota, se para ahí) y **Bucle del punto** (al llegar al segundo, vuelve al
  primero).
- **Desvanecer:** lo que baja el volumen en cada paso al soltar la nota (0,
  no baja; 4095, se calla en seguida).
- **Vibrato** automático: la onda (seno, sierra o cuadrada), el barrido (los
  pasos que tarda en llegar a su profundidad), la profundidad y la
  velocidad.
- **Nuevo**, **Copia** y **Quitar**, para la lista de instrumentos.

## Los efectos AYFX

La pestaña **Efectos AYFX** edita un banco de efectos de sonido (`.afb`),
aparte de la canción: tiene sus propios botones de **Nuevo**, **Abrir…**,
**Guardar** y **Guardar como…**. A la izquierda, los efectos del banco, con
su número (el que usa `SFX n`); doble clic cambia el nombre.

Cada efecto es una lista de frames, uno por cada 1/50 de segundo:

| Columna | Qué es |
|---|---|
| T, N | Si suenan el tono y el ruido (espacio o un clic) |
| Tono | El periodo del tono |
| Ru | El periodo del ruido |
| Vol | El volumen; se pinta arrastrando el ratón |

- **Tocar (Intro)** lo hace sonar.
- **Insert** y **Supr** añaden y quitan frames.
- Los botones de debajo de la lista hacen un efecto nuevo o una **copia**,
  lo **quitan** y lo **suben** o lo **bajan** un puesto (su número cambia).
- **Importar .afx…** y **Exportar .afx…**, para efectos sueltos.

En BASIC, `LOAD "efectos" SFX` carga el banco y `SFX 0` toca el primero.

## Abrir canciones de otros programas

*Archivo > Abrir* (o arrastrar el fichero a la ventana) abre, además de los
`.zxm`:

- **PT3**, de Vortex Tracker y de Pro Tracker 3, y los TurboSound: leídos y
  guardados otra vez suenan igual. Si algo no se ha podido pasar (dos
  efectos en la misma fila, por ejemplo), lo avisa al abrirlo.
- **MOD, S3M y XM**, convertidos (como hace `zxv-music`). De uno con más de
  12 canales con notas, pregunta cuáles van, con los que más notas tocan ya
  marcados.
- **MIDI** (`.mid`), con un diálogo: una fila por canal, con sus notas y
  cuántas toca a la vez, en la que se elige:
    - con qué suena: las voces de los AY, o las pistas de muestras con un
      WAV, con una onda (seno, sierra o triangular) o con el sonido de su
      programa en una SoundFont;
    - cuántas voces tiene (o ninguna), su instrumento del AY (por la familia
      de su programa, o una plantilla), si va una octava arriba o abajo y si
      es la batería;
    - y, para toda la canción, el kit de la batería (un WAV para el bombo,
      los toms, la caja, los charles y los platos, o lo que falte, de la
      SoundFont), la SoundFont, la rejilla, si va al tempo de un PT3 y
      cuánta memoria de sonido se deja para `SAMPLE`.

  El diálogo dice lo que sale (las voces y las pistas que usa, lo que ocupan
  las muestras, las notas que no caben, la velocidad y el tempo) y
  **Escuchar** lo toca antes de convertirlo. Lo elegido se guarda junto al
  MIDI, en `cancion.mid.json`: la próxima vez empieza con eso, y `zxv-music`
  también lo usa.

Lo convertido hay que guardarlo como `.zxm`.

## Guardar y exportar

- **Guardar** deja la canción en su formato: un PT3 sigue siendo PT3
  mientras solo use los AY y quepa (85 patrones, el tempo de 50 pasos por
  segundo); si ya no cabe, ofrece guardarlo como `.zxm`.
- **Guardar como…** deja elegir entre `.zxm` y PT3.
- **Exportar como WAV…** graba la canción una vez, como suena.
- La barra de estado dice lo que ocupa la canción en su formato.

## Los menús

**Archivo**

| Opción | Tecla | Qué hace |
|---|---|---|
| Nuevo | Ctrl+N | Empieza una canción vacía |
| Abrir... | Ctrl+O | Abre una canción (`.zxm`, PT3, MOD, S3M, XM o MIDI) |
| Abrir reciente | | Las últimas que has abierto |
| Guardar, Guardar como... | Ctrl+S, Ctrl+Mayús+S | [Guardar y exportar](#guardar-y-exportar) |
| Exportar como WAV... | | Graba la canción en un WAV |
| Salir | Ctrl+Q (en Linux) | Cierra el programa; si hay cambios sin guardar, pregunta |

**Editar** (en los patrones)

| Opción | Tecla | Qué hace |
|---|---|---|
| Deshacer, Rehacer | Ctrl+Z, Ctrl+Y (o Ctrl+Mayús+Z) | |
| Cortar, Copiar, Pegar | Ctrl+X, Ctrl+C, Ctrl+V | Lo seleccionado |
| Seleccionar todo | Ctrl+A | |
| Subir un semitono, Bajar un semitono | Ctrl+↑, Ctrl+↓ | Transpone lo seleccionado, o la pista |
| Subir una octava, Bajar una octava | Ctrl+Mayús+↑, Ctrl+Mayús+↓ | |
| Insertar una fila | Insert | |
| Quitar la fila | Retroceso | |

**Tocar**

| Opción | Tecla | Qué hace |
|---|---|---|
| La canción | F5 | Desde el principio |
| La posición | F6 | Solo la posición del cursor, una y otra vez |
| Desde el cursor | F7 | |
| Parar | F8 (o Esc) | |
| Seguir lo que suena | Bloq Despl | El cursor va con lo que suena |
| Octava más alta, Octava más baja | `*` y `/` del teclado numérico | La de las notas que se escriben |

**Ver > Tema:** oscuro o claro; lo recuerda.

**Ayuda > Teclas** (F1) enseña un resumen de las teclas, y **Acerca de
zxv-tracker**, la versión.

## La barra

| Campo | Qué es |
|---|---|
| Octava | La de las notas que se escriben, de 1 a 8 |
| Paso | Las filas que baja el cursor al escribir, de 0 a 16 |
| Instr. AY | El instrumento de las notas que se escriben en los AY (y el que se edita en su pestaña) |
| Ornamento | El ornamento que se edita, y el que se oye en su pestaña |
| Instr. muestras | El instrumento de las notas que se escriben en las pistas de muestras |

## Todas las teclas

En los patrones:

| Teclas | Qué hacen |
|---|---|
| Z S X D C V G B H N J M · Q 2 W 3 E R 5 T 6 Y 7 U | Las notas, en la columna de la nota: dos octavas desde la elegida |
| 1 o A | El silencio (`R--` en los AY; `===`, soltar la nota, en las pistas de muestras) |
| 0-9 y A-F | Lo demás, en hexadecimal (el instrumento AY, de 1 a 9 y de A a V); el efecto de una pista de muestras, con su letra |
| \* y / del teclado numérico | Una octava más alta o más baja |
| Flechas, Re Pág, Av Pág, Inicio y Fin | Moverse |
| Tab, Mayús+Tab | A la pista siguiente o a la anterior |
| Mayúsculas y las flechas | Seleccionar |
| Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+A | Copiar, cortar, pegar y seleccionar todo |
| Ctrl+↑ y Ctrl+↓ (con Mayúsculas, una octava) | Transponer lo seleccionado, o la pista |
| Supr · Insert · Retroceso | Borrar · meter una fila · quitarla |
| F5 · F6 · F7 · F8 o Esc | Tocar la canción · la posición · desde el cursor · parar |
| Bloq Despl | Seguir lo que suena |
| Ctrl+Z · Ctrl+Y | Deshacer · rehacer |
| F1 | El resumen de las teclas |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Mayús+S | Nuevo, abrir, guardar y guardar como |

En los instrumentos AY, los ornamentos y los efectos:

| Teclas | Qué hacen |
|---|---|
| Flechas, Re Pág, Av Pág, Inicio y Fin | Moverse |
| Espacio (o un clic) | Cambia los interruptores T, N y E |
| Insert, Supr | Mete y quita una línea |
| Las del piano | Tocan el instrumento o el ornamento |
| Enter | Toca el efecto |

Con el ratón: el volumen se pinta arrastrando por su barra; en las
envolventes de los instrumentos de muestras, un clic añade un punto,
arrastrarlo lo mueve y el botón derecho lo quita.

## Desde la línea de órdenes

```
zxv-tracker [FICHERO.zxm | .pt3 | .mod | .s3m | .xm | .mid | .afb]
zxv-tracker --wav SALIDA.wav FICHERO
```

| Opción | Efecto |
|---|---|
| `--wav SALIDA.wav` | Toca la canción una vez a un WAV, sin ventana, y acaba |
| `--channels LISTA` | De un MOD, un S3M o un XM de más de 12 canales, los que van (`1,2,5-9`, desde 1, hasta 12), sin preguntar |
| `--lang es\|en` | El idioma (por defecto, el del sistema) |
| `--screenshot CAPTURA.png [--tab N]` | Para guiones y pruebas: abre, guarda la ventana (con la pestaña N, de 0 a 5) y acaba |

Un MIDI, sin nadie delante (con `--wav` o `--screenshot`), se convierte sin
preguntar, con su `.json` o con lo de por defecto.
