10 REM ------------------------------------------------
20 REM  CUATRO EN RAYA 2 - version grafica en MODE 1
30 REM  Mueve el cursor con O/P o los cursores y suelta
40 REM  con ENTER, espacio o cursor abajo. Q vuelve al menu.
45 REM  Quien empieza alterna en cada partida (tu, CPU, tu...)
50 REM ------------------------------------------------
60 DIM b(7,6): DIM h(7)
61 REM empieza = 1 si empieza el jugador 1, 2 si el jugador 2/CPU
62 LET empieza=1
63 REM FN j(b): 1 si el boton b esta pulsado en cualquiera de los dos mandos
64 DEF FN j(b)=INT (JOY 0/b)-2*INT (JOY 0/(2*b)) OR INT (JOY 1/b)-2*INT (JOY 1/(2*b))
70 MODE 1: BORDER 0: PAPER 0: INK 7: CLS
80 @inicio
90 CLS
100 FOR c=1 TO 7
110   LET h(c)=0
120   FOR r=1 TO 6: LET b(c,r)=0: NEXT r
130 NEXT c
140 LET p=1: LET movs=0: LET won=0
141 LET cc=4: LET fcol=0
142 BOX 1, 0, 0, 512, 16
143 PRINT AT 0,25; PAPER 1; FLASH 0; INK 6; "CUATRO EN RAYA"
144 PRINT AT 16,23; BRIGHT 1; FLASH 0; INK 7; "1 = Un jugador (vs CPU)"
145 PRINT AT 18,23; BRIGHT 1; FLASH 0; INK 7; "2 = Dos jugadores"
146 PRINT AT 20,23; BRIGHT 1; FLASH 0; INK 7; "3 = Salir al BASIC"
147 PRINT AT 26,13; BRIGHT 0; FLASH 0; INK 5; "Mueve con O/P, los cursores o el mando"
148 PRINT AT 28,8; BRIGHT 0; FLASH 0; INK 5; "Suelta con ENTER, espacio, abajo o el botón 1"
149 PRINT AT 30,17; BRIGHT 0; FLASH 0; INK 5; "Q o el botón 2 vuelven al menú"
150 PRINT AT 36,19; BRIGHT 0; FLASH 0; INK 5; "(c) MindStorm Games, 2026"
151 PRINT AT 38,16; BRIGHT 0; FLASH 0; INK 5; "Juego de prueba para ZX-V BASIC"
152 PRINT AT 42,13; BRIGHT 1; FLASH 1; INK 6; "Pulsa 1, 2 ó 3, o elige y pulsa ENTER"
153 PROC elige(3, 16, 21)
154 LET m$=STR$ sel
155 IF m$="3" THEN GO TO @fin
156 LET modo=VAL m$
157 LET nivel=2
158 IF modo=1 THEN GO TO @nivel
159 GO TO @listo
160 @nivel
161 CLS
162 BOX 1, 0, 0, 512, 16
163 PRINT AT 0,25; PAPER 1; FLASH 0; INK 6; "CUATRO EN RAYA"
164 PRINT AT 16,21; BRIGHT 1; FLASH 0; INK 7; "Elige nivel de la CPU"
165 PRINT AT 18,27; BRIGHT 1; FLASH 0; INK 7; "1 = Fácil"
166 PRINT AT 20,27; BRIGHT 1; FLASH 0; INK 7; "2 = Normal"
167 PRINT AT 22,27; BRIGHT 1; FLASH 0; INK 7; "3 = Difícil"
168 PRINT AT 42,13; BRIGHT 1; FLASH 1; INK 6; "Pulsa 1, 2 ó 3, o elige y pulsa ENTER"
169 PROC elige(3, 18, 25)
170 LET m$=STR$ sel
171 LET nivel=VAL m$
172 @listo
173 LET p=empieza: LET empieza=3-empieza
174 CLS
175 BOX 1, 0, 0, 512, 16
176 PRINT AT 0,25; PAPER 1; FLASH 0; INK 6; "CUATRO EN RAYA"
177 PRINT AT 0,44; PAPER 1; FLASH 0; INK 7; "Q = Menú"
178 PRINT AT 1,26; PAPER 1; FLASH 0; INK 7; "O/P mueve, ESPACIO o ABAJO suelta"
190 PROC tablero
200 @pide
210 PROC mensaje
211 IF modo=1 AND p=2 THEN
212   PROC cpu
213   PROC flecha
214   WAIT 15
215   BEEP 0.05, 16
216   GO TO @suelta
217 END IF
220 PROC flecha
230 REPEAT
240   WAIT 2
250   IF (KEY 8) OR (KEY CODE "o") OR FN j(2) THEN
251     IF cc>1 THEN
252       LET cc=cc-1: PROC flecha: BEEP 0.02, 18
253       REPEAT: WAIT 2: UNTIL NOT (KEY 8 OR KEY 9 OR KEY CODE "o" OR KEY CODE "p" OR FN j(2) OR FN j(1))
254     END IF
255   END IF
260   IF (KEY 9) OR (KEY CODE "p") OR FN j(1) THEN
261     IF cc<7 THEN
262       LET cc=cc+1: PROC flecha: BEEP 0.02, 22
263       REPEAT: WAIT 2: UNTIL NOT (KEY 8 OR KEY 9 OR KEY CODE "o" OR KEY CODE "p" OR FN j(2) OR FN j(1))
264     END IF
265   END IF
270   LET salir=KEY CODE "q" OR FN j(32)
280 UNTIL salir OR (KEY 13) OR (KEY 32) OR (KEY 10) OR FN j(16) OR FN j(4)
285 IF salir THEN GO TO @inicio
350 IF h(cc)=6 THEN
360   PRINT AT 44,0; BRIGHT 1; FLASH 1; INK 2; "ESA COLUMNA ESTA LLENA!"
370   PAUSE 40
380   PRINT AT 44,0; BRIGHT 0; FLASH 0; INK 7; "                                        "
390   GO TO @pide
400 END IF
405 @suelta
410 LET r=6-h(cc)
420 FOR i=1 TO r
430   IF i>1 THEN PROC hueco(cc, i-1)
440   IF p=1 THEN PROC ficha(cc, i, 14)
450   IF p=2 THEN PROC ficha(cc, i, 10)
460   BEEP 0.02, 30-4*i
470   WAIT 2
480 NEXT i
490 LET b(cc,r)=p
500 LET h(cc)=h(cc)+1
510 LET movs=movs+1
520 BEEP 0.08, 10
530 PROC gana(p)
540 IF won=1 THEN GO TO @gano
550 IF movs=42 THEN GO TO @empate
560 LET p=3-p
570 REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR KEY 10 OR FN j(16) OR FN j(4))
580 GO TO @pide
590 @gano
600 IF p=1 THEN PROC victoria(1)
610 IF p=2 THEN PROC victoria(2)
620 GO TO @inicio
630 @empate
640 BEEP 0.3, 0: BEEP 0.3, -4
650 BOX 4, 0, 347, 512, 26
651 PRINT AT 44,13; PAPER 4; FLASH 1; INK 0; "TABLAS! Nadie ha hecho cuatro en raya."
652 PRINT AT 45,24; PAPER 4; FLASH 0; INK 0; "Pulsa una tecla"
660 PAUSE 0
670 GO TO @inicio
750 @fin
760 CLS: PRINT AT 24,26; BRIGHT 0; FLASH 0; INK 7; "Hasta otra!"
770 STOP
771 REM ------ la maquina ------
772 DEF PROC cpu
773   LOCAL c, d, r, rr, jug, jug2, n1, n2v, n3, minn, bestn, bestn3, dc, dj
774   LET jug=0: LET jug2=0: LET minn=99: LET bestn=0: LET bestn3=9
775   IF nivel=1 THEN
776     REM facil: jugada al azar, sin mirar el tablero
777     REPEAT
778       LET jug=1+INT(RND*7)
779     UNTIL h(jug)<6
780   END IF
781   REM ganar si se puede (normal y dificil)
782   IF jug=0 THEN
783     PROC puntos(2, 0, 0)
784     IF n>=1 THEN LET jug=colw
785   END IF
786   REM bloquear la victoria inmediata del rival
787   IF jug=0 THEN
788     PROC puntos(1, 0, 0)
789     IF n>=1 THEN LET jug=colw
790   END IF
791   IF jug=0 AND nivel>1 THEN
792     REM puntua cada jugada y busca horquilla propia
793     FOR c=1 TO 7
794       IF jug=0 AND h(c)<6 THEN
795         LET r=6-h(c)
796         LET n1=0: LET n2v=0: LET n3=0
797         LET b(c,r)=2
798         PROC puntos(1, c, 0)
799         LET n1=n
800         IF n1=0 AND nivel=3 THEN
801           PROC puntos(2, c, 0)
802           IF n>=2 THEN LET jug=c
803           LET n2v=n
804           IF r>=2 THEN
805             REM mi jugada deja al rival hacer horquilla por encima?
806             LET b(c,r-1)=1
807             PROC puntos(1, c, c)
808             IF n>=2 THEN LET n3=1
809             LET b(c,r-1)=0
810           END IF
811         END IF
812         LET b(c,r)=0
813         IF jug=0 THEN
814           IF n1<minn THEN
815             LET minn=n1: LET bestn=n2v: LET bestn3=n3: LET jug2=c
816           ELSE
817             IF n1=minn THEN
818               IF n3<bestn3 THEN
819                 LET bestn3=n3: LET bestn=n2v: LET jug2=c
820               ELSE
821                 IF n3=bestn3 THEN
822                   IF n2v>bestn THEN
823                     LET bestn=n2v: LET jug2=c
824                   ELSE
825                     IF n2v=bestn THEN
826                       LET dc=(c-4)*(c-4)
827                       LET dj=(jug2-4)*(jug2-4)
828                       IF dc<dj THEN LET jug2=c
829                     END IF
830                   END IF
831                 END IF
832               END IF
833             END IF
834           END IF
835         END IF
836       END IF
837     NEXT c
838   END IF
839   IF jug=0 AND nivel=3 THEN
840     REM si el rival puede hacer horquilla, ocupa la casilla clave
841     FOR d=1 TO 7
842       IF jug=0 AND h(d)<6 THEN
843         LET rr=6-h(d)
844         LET b(d,rr)=1
845         PROC puntos(1, d, 0)
846         IF n>=2 THEN
847           LET b(d,rr)=2
848           PROC puntos(1, d, 0)
849           IF n=0 THEN
850             IF rr>=2 THEN
851               REM que el bloque no habilite otra horquilla encima
852               LET b(d,rr-1)=1
853               PROC puntos(1, d, d)
854               IF n>=2 THEN LET n=9
855               LET b(d,rr-1)=0
856             END IF
857             IF n<2 THEN LET jug=d
858           END IF
859         END IF
860         LET b(d,rr)=0
861       END IF
862     NEXT d
863   END IF
864   IF jug=0 THEN LET jug=jug2
865   IF jug=0 THEN
866     REPEAT
867       LET jug=1+INT(RND*7)
868     UNTIL h(jug)<6
869   END IF
870   LET cc=jug
871 END PROC
880 REM -------- procedimientos --------
890 DEF PROC tablero
900   LOCAL c, r
910   BOX 9, 61, 24, 390, 320
920   FOR r=1 TO 6
930     FOR c=1 TO 7: PROC hueco(c, r): NEXT c
940   NEXT r
950 END PROC
960 DEF PROC hueco(c, r)
970   DISC 0, 94+54*(c-1), 53+52*(r-1), 21
980 END PROC
990 DEF PROC ficha(c, r, colr)
1000   LOCAL cx, cy
1010   LET cx=94+54*(c-1)
1020   LET cy=53+52*(r-1)
1030   DISC colr, cx, cy, 21
1040   DISC 15, cx-8, cy-8, 5
1050 END PROC
1060 DEF PROC flecha
1070   LOCAL ox, cx, ac
1080   LET ox=94+54*(fcol-1)
1090   LET cx=94+54*(cc-1)
1100   IF fcol<>cc THEN POLY 0, ox-9,16, ox+9,16, ox,23
1110   IF h(cc)=6 THEN
1120     LET ac=10
1130   ELSE
1140     LET ac=14
1150   END IF
1160   POLY ac, cx-9,16, cx+9,16, cx,23
1170   LET fcol=cc
1180 END PROC
1190 DEF PROC mensaje
1200   PRINT AT 1,2; PAPER 1; BRIGHT 0; FLASH 0; INK 7; "Turno: "
1210   IF p=1 THEN
1220     PRINT AT 1,9; BRIGHT 1; FLASH 0; INK 6; "Jugador 1 (X)"
1230   ELSE
1240     IF modo=1 THEN
1250       PRINT AT 1,9; BRIGHT 1; FLASH 0; INK 2; "CPU (O)"
1260     ELSE
1270       PRINT AT 1,9; BRIGHT 1; FLASH 0; INK 2; "Jugador 2 (O)"
1280     END IF
1290   END IF
1300 END PROC
1310 DEF PROC gana(q)
1320   LOCAL r, c
1330   LET won=0
1340   FOR r=1 TO 6
1350     FOR c=1 TO 4
1360       IF b(c,r)=q AND b(c+1,r)=q AND b(c+2,r)=q AND b(c+3,r)=q THEN LET won=1
1370     NEXT c
1380   NEXT r
1390   FOR c=1 TO 7
1400     FOR r=1 TO 3
1410       IF b(c,r)=q AND b(c,r+1)=q AND b(c,r+2)=q AND b(c,r+3)=q THEN LET won=1
1420     NEXT r
1430   NEXT c
1440   FOR c=1 TO 4
1450     FOR r=1 TO 3
1460       IF b(c,r)=q AND b(c+1,r+1)=q AND b(c+2,r+2)=q AND b(c+3,r+3)=q THEN LET won=1
1470     NEXT r
1480   NEXT c
1490   FOR c=1 TO 4
1500     FOR r=4 TO 6
1510       IF b(c,r)=q AND b(c+1,r-1)=q AND b(c+2,r-2)=q AND b(c+3,r-3)=q THEN LET won=1
1520     NEXT r
1530   NEXT c
1540 END PROC
1550 DEF PROC victoria(q)
1560   LOCAL r, c, k, colr
1570   IF q=1 THEN
1580     LET colr=14
1590   ELSE
1600     LET colr=10
1610   END IF
1620   FOR r=1 TO 6
1630     FOR c=1 TO 4
1640       IF b(c,r)=q AND b(c+1,r)=q AND b(c+2,r)=q AND b(c+3,r)=q THEN
1650         FOR k=0 TO 3
1660           DISC 15, 94+54*(c+k-1), 53+52*(r-1), 26
1670           PROC ficha(c+k, r, colr)
1680         NEXT k
1690       END IF
1700     NEXT c
1710   NEXT r
1720   FOR c=1 TO 7
1730     FOR r=1 TO 3
1740       IF b(c,r)=q AND b(c,r+1)=q AND b(c,r+2)=q AND b(c,r+3)=q THEN
1750         FOR k=0 TO 3
1760           DISC 15, 94+54*(c-1), 53+52*(r+k-1), 26
1770           PROC ficha(c, r+k, colr)
1780         NEXT k
1790       END IF
1800     NEXT r
1810   NEXT c
1820   FOR c=1 TO 4
1830     FOR r=1 TO 3
1840       IF b(c,r)=q AND b(c+1,r+1)=q AND b(c+2,r+2)=q AND b(c+3,r+3)=q THEN
1850         FOR k=0 TO 3
1860           DISC 15, 94+54*(c+k-1), 53+52*(r+k-1), 26
1870           PROC ficha(c+k, r+k, colr)
1880         NEXT k
1890       END IF
1900     NEXT r
1910   NEXT c
1920   FOR c=1 TO 4
1930     FOR r=4 TO 6
1940       IF b(c,r)=q AND b(c+1,r-1)=q AND b(c+2,r-2)=q AND b(c+3,r-3)=q THEN
1950         FOR k=0 TO 3
1960           DISC 15, 94+54*(c+k-1), 53+52*(r-k-1), 26
1970           PROC ficha(c+k, r-k, colr)
1980         NEXT k
1990       END IF
2000     NEXT r
2010   NEXT c
2020   IF q=1 THEN
2030     BOX 6, 0, 347, 512, 26
2031     PRINT AT 44,21; PAPER 6; FLASH 1; INK 0; "GANA EL JUGADOR 1 (X)!"
2032     PRINT AT 45,24; PAPER 6; FLASH 0; INK 0; "Pulsa una tecla"
2033   ELSE
2034     IF modo=1 THEN
2035       BOX 2, 0, 347, 512, 26
2036       PRINT AT 44,22; PAPER 2; FLASH 1; INK 7; "GANA LA MAQUINA (O)!"
2037     ELSE
2038       BOX 2, 0, 347, 512, 26
2039       PRINT AT 44,21; PAPER 2; FLASH 1; INK 7; "GANA EL JUGADOR 2 (O)!"
2040     END IF
2041     PRINT AT 45,24; PAPER 2; FLASH 0; INK 7; "Pulsa una tecla"
2042   END IF
2044   BEEP 0.3, 0: BEEP 0.3, 4: BEEP 0.6, 7
2046   PAUSE 0
2048 END PROC
2060 REM ------ analisis rapido de jugadas ------
2062 DEF PROC ganaen(x, y, q)
2063   REM tiene q cuatro en raya pasando por (x,y)? (ficha ya colocada)
2064   LOCAL w
2065   LET won=0
2066   REM horizontal
2067   FOR w=1 TO 7
2068     IF w>=x-3 AND w<=x AND w+3<=7 THEN
2069       IF b(w,y)=q AND b(w+1,y)=q AND b(w+2,y)=q AND b(w+3,y)=q THEN LET won=1
2070     END IF
2071   NEXT w
2072   REM vertical
2073   FOR w=1 TO 6
2074     IF w>=y-3 AND w<=y AND w+3<=6 THEN
2075       IF b(x,w)=q AND b(x,w+1)=q AND b(x,w+2)=q AND b(x,w+3)=q THEN LET won=1
2076     END IF
2077   NEXT w
2078   REM diagonal descendente
2079   FOR w=1 TO 7
2080     IF w>=x-3 AND w<=x AND w+3<=7 THEN
2081       IF y-x+w>=1 AND y-x+w+3<=6 THEN
2082         IF b(w,y-x+w)=q AND b(w+1,y-x+w+1)=q AND b(w+2,y-x+w+2)=q AND b(w+3,y-x+w+3)=q THEN LET won=1
2083       END IF
2084     END IF
2085   NEXT w
2086   REM diagonal ascendente
2087   FOR w=1 TO 7
2088     IF w>=x-3 AND w<=x AND w+3<=7 THEN
2089       IF x+y-w>=4 AND x+y-w<=6 THEN
2090         IF b(w,x+y-w)=q AND b(w+1,x+y-w-1)=q AND b(w+2,x+y-w-2)=q AND b(w+3,x+y-w-3)=q THEN LET won=1
2091       END IF
2092     END IF
2093   NEXT w
2094 END PROC
2100 DEF PROC puntos(q, cx, dx)
2101   REM cuenta en n las jugadas ganadoras de q (piezas virtuales en cx y dx)
2102   LOCAL k, r2
2103   LET n=0: LET colw=0
2104   FOR k=1 TO 7
2105     IF h(k)<6 THEN
2106       LET r2=6-h(k)
2107       IF k=cx THEN LET r2=r2-1
2108       IF k=dx THEN LET r2=r2-1
2109       IF r2>=1 THEN
2110         LET b(k,r2)=q
2111         PROC ganaen(k, r2, q)
2112         LET b(k,r2)=0
2113         IF won=1 THEN
2114           LET n=n+1
2115           IF colw=0 THEN LET colw=k
2116         END IF
2117       END IF
2118     END IF
2119   NEXT k
2120 END PROC
2200 REM ------ los menus: las teclas 1 a n, o subir y bajar y ENTER ------
2210 REM Con los cursores o el mando se mueve la marca; ENTER, espacio o el
2215 REM boton 1 eligen. Deja en sel la opcion (de 1 a n).
2220 DEF PROC elige(n, f, c)
2230   LOCAL k, d, ok
2240   LET sel=1: LET ok=0
2250   REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR KEY 10 OR KEY 11 OR FN j(16) OR FN j(4) OR FN j(8))
2260   REPEAT
2270     FOR k=1 TO n
2280       IF k=sel THEN
2290         PRINT AT f+2*(k-1),c; BRIGHT 1; FLASH 0; INK 6; ">"
2300       ELSE
2310         PRINT AT f+2*(k-1),c; BRIGHT 1; FLASH 0; INK 7; " "
2320       END IF
2330     NEXT k
2340     REPEAT
2350       WAIT 2
2360       LET d=(KEY 10 OR FN j(4))-(KEY 11 OR FN j(8))
2370       LET ok=KEY 13 OR KEY 32 OR FN j(16)
2380       FOR k=1 TO n
2390         IF KEY (48+k) THEN LET sel=k: LET ok=1
2400       NEXT k
2410     UNTIL d<>0 OR ok
2420     IF NOT ok THEN
2430       LET sel=sel+d
2440       IF sel<1 THEN LET sel=n
2450       IF sel>n THEN LET sel=1
2460       BEEP 0.02, 18
2470       REPEAT: WAIT 2: UNTIL NOT (KEY 10 OR KEY 11 OR FN j(4) OR FN j(8))
2480     END IF
2490   UNTIL ok
2500   REPEAT: WAIT 2: UNTIL NOT (KEY 13 OR KEY 32 OR FN j(16) OR KEY (48+sel))
2510 END PROC
