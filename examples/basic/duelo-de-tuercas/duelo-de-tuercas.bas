10 REM ------------------------------------------------
20 REM  DUELO DE TUERCAS - juego de artilleria en MODE 1
30 REM  Dos robots en lo alto de los rascacielos se lanzan
40 REM  tuercas. Se apunta con el angulo (0-90) y la fuerza
50 REM  (1-100). Hay viento y los edificios se rompen.
60 REM  Gana quien acierte 3 veces. Esc para el programa.
70 REM  (c) MindStorm Games, 2026
80 REM ------------------------------------------------
90 RANDOMIZE
100 DIM a(20): DIM w(20): DIM t(20): DIM u(2): DIM v(2): DIM m(2)
105 DIM g(2): DIM f(2)
110 DEF FN s(k)=k>=0 AND k<>1
115 REM FN j(b): 1 si el boton b esta pulsado en cualquiera de los dos mandos
116 DEF FN j(b)=INT (JOY 0/b)-2*INT (JOY 0/(2*b)) OR INT (JOY 1/b)-2*INT (JOY 1/(2*b))
120 LET grav=0.15
130 REM sprite 0: el robot (12x16); sprite 1: la tuerca (4x4)
140 GRAB 0,12,".....6......"+".....7......"+"..77777777.."+"..7eeeeee7.."+"..7e0ee0e7.."+"..77777777.."+".....77....."+".2222222222."+"72.222222.27"+"72.2f22f2.27"+"72.222222.27"+"...222222..."+"...77..77..."+"...77..77..."+"..777..777.."+"..777..777.."
150 GRAB 1,4,".77."+"7777"+"7777"+".77."
160 @inicio
170 MODE 1: BORDER 0: PAPER 0: INK 7: CLS
180 BOX 1, 0, 0, 512, 16
190 PRINT AT 0,25; PAPER 1; INK 6; "DUELO DE TUERCAS"
200 SPRITE 0,200,90: SPRITE 0,300,90,1,"..c"
210 PRINT AT 16,23; INK 7; "1 = Un jugador (vs CPU)"
220 PRINT AT 18,23; INK 7; "2 = Dos jugadores"
230 PRINT AT 20,23; INK 7; "3 = Salir al BASIC"
240 PRINT AT 26,6; INK 5; "Arriba y abajo: el angulo. Izquierda y derecha: la fuerza"
245 PRINT AT 28,10; INK 5; "ENTER, espacio o el boton 1 lanzan la tuerca"
250 PRINT AT 30,14; INK 5; "El viento desvia la tuerca: mira la flecha"
260 PRINT AT 32,20; INK 5; "Gana quien acierte 3 veces"
270 PRINT AT 36,19; INK 5; "(c) MindStorm Games, 2026"
280 PRINT AT 42,13; FLASH 1; INK 6; "Pulsa 1, 2 o 3, o elige y pulsa ENTER"
290 PROC elige(3, 16, 21)
300 LET m$=STR$ sel
310 IF m$="3" THEN GO TO @salida
320 LET modo=VAL m$
330 LET m(1)=0: LET m(2)=0: LET turno=1
335 LET g(1)=45: LET g(2)=45: LET f(1)=50: LET f(2)=50
340 @ronda
350 PROC ciudad
360 LET cprimero=1: LET clx=0: LET cres=0
370 REPEAT
380   PROC marcador
390   IF modo=1 AND turno=2 THEN
400     PROC cpu
410   ELSE
420     PROC pedir(turno)
430   END IF
440   PROC linea("")
450   PROC disparo(turno, ang, fuerza)
460   PROC impacto
470   IF turno=2 THEN LET clx=lastx: LET cres=res
480   IF res<>2 THEN LET turno=3-turno
490 UNTIL res=2
500 LET m(gan)=m(gan)+1
510 PROC marcador
520 IF gan=1 THEN PROC linea("Impacto! Punto para el robot ROJO")
530 IF gan=2 THEN PROC linea("Impacto! Punto para el robot VERDE")
540 PAUSE 150
550 LET turno=3-gan
560 IF m(gan)<3 THEN GO TO @ronda
570 IF gan=1 THEN PROC linea("GANA EL ROBOT ROJO! Pulsa una tecla")
580 IF gan=2 THEN PROC linea("GANA EL ROBOT VERDE! Pulsa una tecla")
590 BEEP 0.3,0: BEEP 0.3,4: BEEP 0.6,7
600 PAUSE 0
610 GO TO @inicio
620 @salida
630 CLS: PRINT AT 24,26; INK 7; "Hasta otra!"
640 STOP
1000 REM -------- la ciudad --------
1010 DEF PROC ciudad
1020   LOCAL x, ww, h, col, i, j, c, b
1030   PAPER 1: CLS: CLIP 0, 0, 512, 368
1040   LET x=0: LET nb=0
1050   REPEAT
1060     LET nb=nb+1
1070     LET ww=40+INT (RND*30)
1080     IF 512-(x+ww)<40 THEN LET ww=512-x
1090     LET h=60+INT (RND*200)
1100     LET a(nb)=x: LET w(nb)=ww: LET t(nb)=368-h
1110     LET col=5
1120     IF RND<0.33 THEN LET col=7
1130     IF RND<0.33 THEN LET col=3
1140     BOX col, x, t(nb), ww-1, h
1150     FOR j=t(nb)+6 TO 356 STEP 14
1160       FOR i=x+5 TO x+ww-10 STEP 10
1170         LET c=0
1180         IF RND<0.4 THEN LET c=14
1190         BOX c, i, j, 4, 6
1200       NEXT i
1210     NEXT j
1220     LET x=x+ww
1230   UNTIL x>=512
1240   LET b=2+INT (RND*2)
1250   LET u(1)=a(b)+INT (w(b)/2)-6: LET v(1)=t(b)-16
1260   LET b=nb-1-INT (RND*2)
1270   LET u(2)=a(b)+INT (w(b)/2)-6: LET v(2)=t(b)-16
1280   SPRITE 0, u(1), v(1)
1290   SPRITE 0, u(2), v(2), 1, "..c"
1300   LET viento=INT (RND*21)-10
1310   LET wa=viento*0.003
1320 END PROC
1400 REM -------- marcador y avisos (filas 0 y 1) --------
1410 DEF PROC marcador
1420   LOCAL i
1430   LET s$=""
1440   IF viento<>0 THEN
1450     FOR i=1 TO INT (ABS viento/2)+1
1460       IF viento<0 THEN LET s$=s$+"<"
1470       IF viento>0 THEN LET s$=s$+">"
1480     NEXT i
1490   END IF
1500   PRINT AT 0,0; PAPER 1; INK 7; "                                                                "
1510   PRINT AT 0,1; PAPER 1; INK 2; "ROJO: "; m(1)
1520   PRINT AT 0,23; PAPER 1; INK 7; "Viento: "; ABS viento; " "; s$
1530   PRINT AT 0,53; PAPER 1; INK 4; "VERDE: "; m(2)
1540 END PROC
1550 DEF PROC linea(s$)
1560   PRINT AT 1,0; PAPER 1; INK 6; "                                                                "
1570   PRINT AT 1,32-INT (LEN s$/2); PAPER 1; INK 6; s$
1580 END PROC
1600 REM -------- apuntar: el angulo y la fuerza --------
1605 REM Arriba y abajo cambian el angulo; izquierda y derecha, la fuerza
1606 REM (dejando pulsado va mas deprisa). ENTER, espacio o el boton 1 lanzan.
1607 REM Cada robot empieza con lo que uso la ultima vez.
1610 DEF PROC pedir(p)
1620   LOCAL d, e, hh, k
1630   LET p$="ROJO"
1640   IF p=2 THEN LET p$="VERDE"
1650   LET ang=g(p): LET fuerza=f(p): LET hh=0
1660   PROC apunta
1670   REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR FN j(16))
1680   REPEAT
1690     WAIT 2
1700     LET d=(KEY 11 OR FN j(8))-(KEY 10 OR FN j(4))
1710     LET e=(KEY 9 OR FN j(1))-(KEY 8 OR FN j(2))
1720     IF d=0 AND e=0 THEN
1730       LET hh=0
1740     ELSE
1750       LET hh=hh+1
1760       IF hh=1 OR hh>8 THEN
1770         LET k=1: IF hh>25 THEN LET k=3
1780         LET ang=ang+d*k: IF ang<0 THEN LET ang=0
1790         IF ang>90 THEN LET ang=90
1800         LET fuerza=fuerza+e*k: IF fuerza<1 THEN LET fuerza=1
1810         IF fuerza>100 THEN LET fuerza=100
1820         PROC apunta
1830       END IF
1840     END IF
1850   UNTIL KEY 13 OR KEY 32 OR FN j(16)
1860   LET g(p)=ang: LET f(p)=fuerza
1870 END PROC
1880 DEF PROC apunta
1885   PROC linea(p$+": angulo "+STR$ ang+"  fuerza "+STR$ fuerza+"   (ENTER o boton 1: lanzar)")
1890 END PROC
2000 REM -------- la maquina (el robot verde) --------
2010 DEF PROC cpu
2020   LOCAL dx, e
2030   LET dx=u(2)-u(1)
2040   IF cprimero THEN
2050     LET ca=40+INT (RND*16)
2060     LET cf=INT (SQR (dx*grav/SIN (2*ca*PI/180))/0.12*(0.85+RND*0.3))
2070     LET cprimero=0
2080   ELSE
2090     IF cres=1 AND clx>u(2)-60 THEN
2100       REM choco cerca de si misma: mas alto
2110       LET ca=ca+10
2120       IF ca>80 THEN LET ca=80
2130       LET cf=INT (SQR (dx*grav/SIN (2*ca*PI/180))/0.12)
2140     ELSE
2150       LET e=clx-(u(1)+6)
2160       LET cf=cf+INT (e/14)+INT (RND*3)-1
2170     END IF
2180   END IF
2190   IF cf<5 THEN LET cf=5
2200   IF cf>100 THEN LET cf=100
2210   LET ang=ca: LET fuerza=cf
2220   PROC linea("La maquina: angulo "+STR$ ang+", fuerza "+STR$ fuerza)
2230   PAUSE 60
2240 END PROC
2300 REM -------- el vuelo de la tuerca --------
2310 REM deja en res: 1 edificio, 2 robot (hitq), 3 fuera; y lastx, lasty
2320 DEF PROC disparo(p, an, fz)
2330   LOCAL x, y, vx, vy, sp, rad, ox, oy, dib, k, fin
2340   LET rad=an*PI/180: LET sp=fz*0.12
2350   IF p=1 THEN LET x=u(1)+13: LET vx=sp*COS rad
2360   IF p=2 THEN LET x=u(2)-5: LET vx=-sp*COS rad
2370   LET y=v(p)-5: LET vy=-sp*SIN rad
2380   LET dib=0: LET fin=0: LET hitq=0
2390   BEEP 0.03, 20
2400   REPEAT
2410     IF dib THEN BOX 1, ox, oy, 4, 4: LET dib=0
2420     FOR k=1 TO 4
2430       IF fin=0 THEN
2440         LET x=x+vx/4: LET y=y+vy/4
2450         LET vy=vy+grav/4: LET vx=vx+wa/4
2460         PROC choque(x, y)
2470         LET fin=ch
2480       END IF
2490     NEXT k
2500     IF fin=0 AND y>=16 THEN
2510       LET ox=INT x: LET oy=INT y
2520       SPRITE 1, ox, oy
2530       LET dib=1
2540     END IF
2550     WAIT
2560   UNTIL fin
2570   IF dib THEN BOX 1, ox, oy, 4, 4
2580   LET lastx=x: LET lasty=y: LET res=fin
2590 END PROC
2600 REM ch: 0 nada, 1 edificio o suelo, 2 robot (hitq), 3 fuera por un lado
2610 DEF PROC choque(x, y)
2620   LOCAL q, ix, iy
2630   LET ch=0: LET ix=INT x: LET iy=INT y
2640   FOR q=1 TO 2
2650     IF ch=0 AND ix+3>=u(q) AND ix<=u(q)+11 AND iy+3>=v(q) AND iy<=v(q)+15 THEN LET ch=2: LET hitq=q
2660   NEXT q
2670   IF ch=0 AND iy>=364 THEN LET ch=1
2680   IF ch=0 AND (ix<-4 OR ix>515) THEN LET ch=3
2690   IF ch=0 AND iy>=16 THEN
2700     IF FN s(PIXEL(ix, iy)) OR FN s(PIXEL(ix+3, iy)) OR FN s(PIXEL(ix, iy+3)) OR FN s(PIXEL(ix+3, iy+3)) THEN LET ch=1
2710   END IF
2720 END PROC
2800 REM -------- lo que pasa al caer --------
2810 DEF PROC impacto
2820   LOCAL q, cx, cy, dx, dy
2830   LET gan=0
2840   IF res=3 THEN
2850     PROC linea("Fuera!")
2860     BEEP 0.1, -20
2870     PAUSE 40
2880   END IF
2890   IF res=1 THEN
2900     LET cx=INT lastx+2: LET cy=INT lasty+2
2910     PROC boom(cx, cy, 10)
2920     DISC 1, cx, cy, 12
2930     FOR q=1 TO 2
2940       LET dx=u(q)+6-cx: LET dy=v(q)+8-cy
2950       IF res=1 AND SQR (dx*dx+dy*dy)<18 THEN LET res=2: LET hitq=q
2960     NEXT q
2970   END IF
2980   IF res=2 THEN
2990     PROC boom(u(hitq)+6, v(hitq)+8, 22)
3000     DISC 1, u(hitq)+6, v(hitq)+8, 22
3010     LET gan=3-hitq
3020   END IF
3030 END PROC
3100 DEF PROC boom(cx, cy, rmax)
3110   LOCAL r
3120   FOR r=2 TO rmax STEP 2
3130     DISC 14, cx, cy, r
3140     DISC 10, cx, cy, r/2
3150     BEEP 0.01, 10-r
3160   NEXT r
3170 END PROC
3200 REM -------- los menus: las teclas 1 a n, o subir y bajar y ENTER --------
3210 REM Con los cursores o el mando se mueve la marca; ENTER, espacio o el
3215 REM boton 1 eligen. Deja en sel la opcion (de 1 a n).
3220 DEF PROC elige(n, fi, c)
3230   LOCAL k, d, ok
3240   LET sel=1: LET ok=0
3250   REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR KEY 10 OR KEY 11 OR FN j(16) OR FN j(4) OR FN j(8))
3260   REPEAT
3270     FOR k=1 TO n
3280       IF k=sel THEN
3290         PRINT AT fi+2*(k-1),c; INK 6; ">"
3300       ELSE
3310         PRINT AT fi+2*(k-1),c; INK 7; " "
3320       END IF
3330     NEXT k
3340     REPEAT
3350       WAIT 2
3360       LET d=(KEY 10 OR FN j(4))-(KEY 11 OR FN j(8))
3370       LET ok=KEY 13 OR KEY 32 OR FN j(16)
3380       FOR k=1 TO n
3390         IF KEY (48+k) THEN LET sel=k: LET ok=1
3400       NEXT k
3410     UNTIL d<>0 OR ok
3420     IF NOT ok THEN
3430       LET sel=sel+d
3440       IF sel<1 THEN LET sel=n
3450       IF sel>n THEN LET sel=1
3460       BEEP 0.02, 18
3470       REPEAT: WAIT 2: UNTIL NOT (KEY 10 OR KEY 11 OR FN j(4) OR FN j(8))
3480     END IF
3490   UNTIL ok
3500   REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR FN j(16) OR KEY (48+sel))
3510 END PROC
