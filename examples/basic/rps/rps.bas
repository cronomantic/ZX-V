10 REM ZX-V: Rock, Paper, Scissors
20 REM El IF de bloque, SELECT CASE y procedimientos (ver README.md)
22 REM Los textos y las teclas, en el idioma de la maquina: PEEK 536872736 y
24 REM 536872737 son sus dos letras ("es": 101 y 115); si no es "es", en ingles
26 LET en=PEEK 536872736<>101 OR PEEK 536872737<>115
30 DIM n$(3,8): FOR i=1 TO 3: READ n$(i),e$
32 IF en THEN LET n$(i)=e$
34 NEXT i
40 DATA "piedra","rock","papel","paper","tijera","scissors"
42 IF en THEN
43 LET k$="RPSQ": LET t$="ROCK, PAPER, SCISSORS": LET a$="R rock  P paper  S scissors": LET b$="Q quit"
44 LET u$="You": LET y$="Me": LET d$="Draw": LET g$="You win": LET h$="I win"
45 LET w$="You won the game!": LET m$="The machine wins...": LET f$="Game over"
46 ELSE
47 LET k$="PATS": LET t$="PIEDRA, PAPEL O TIJERA": LET a$="P piedra  A papel  T tijera": LET b$="S salir"
48 LET u$="Tu": LET y$="Yo": LET d$="Empate": LET g$="Ganas tu": LET h$="Gano yo"
49 LET w$="Has ganado la partida!": LET m$="Gana la maquina...": LET f$="Fin de la partida"
50 END IF
52 REM k$: las teclas de piedra, papel, tijera y salir, en mayusculas; u$ y y$, los
53 REM nombres del marcador; d$, g$ y h$, el resultado de una ronda; w$, m$ y f$, el final
55 RANDOMIZE
60 BORDER 1: PAPER 1: INK 7: CLS
70 LET yo=0: LET tu=0: LET fin=0
80 PRINT AT 1,(32-LEN t$)/2; INK 6; BRIGHT 1;t$
90 PRINT AT 18,0;a$'b$
100 PROC marcador
110 REPEAT
120 LET c$=INKEY$
130 SELECT CASE c$
140 CASE k$(1),CHR$ (CODE k$(1)+32): PROC ronda(1)
150 CASE k$(2),CHR$ (CODE k$(2)+32): PROC ronda(2)
160 CASE k$(3),CHR$ (CODE k$(3)+32): PROC ronda(3)
170 CASE k$(4),CHR$ (CODE k$(4)+32): LET fin=1
180 CASE "": WAIT 1
190 CASE ELSE: BEEP .05,-12
200 END SELECT
210 UNTIL fin
230 IF tu>yo THEN
240 PRINT AT 12,2; INK 4; BRIGHT 1;w$
250 PLAY "T200O5 3ceg5C"
260 ELSE IF tu<yo THEN
270 PRINT AT 12,2; INK 2; BRIGHT 1;m$
280 ELSE
290 PRINT AT 12,2;d$
300 END IF
310 PRINT AT 21,0;f$;"              "
320 STOP
1000 REM --- Una ronda: t es lo tuyo; la maquina elige al azar ---
1010 DEF PROC ronda(t)
1020 LOCAL m
1030 LET m=INT (RND*3)+1
1040 PRINT AT 8,2;u$;": ";n$(t);"  ";y$;": ";n$(m);" "
1050 REM 0: empate, 1: gana el primero, 2: gana el segundo
1060 SELECT CASE t-m+3-3*INT ((t-m+3)/3)
1070 CASE 0
1080 PRINT AT 10,2;d$;"          "
1090 CASE 1
1100 PRINT AT 10,2; INK 4;g$;"        "
1110 LET tu=tu+1
1120 BEEP .1,12
1130 CASE 2
1140 PRINT AT 10,2; INK 2;h$;"         "
1150 LET yo=yo+1
1160 BEEP .1,-5
1170 END SELECT
1175 PROC marcador
1178 REPEAT: WAIT 1: UNTIL INKEY$="": REM hasta que se suelte la tecla
1180 END PROC
2000 REM --- El marcador ---
2010 DEF PROC marcador
2020 PRINT AT 4,2;u$;" ";tu;"  -  ";yo;" ";y$;"   "
2030 END PROC
