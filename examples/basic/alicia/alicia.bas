1 GO TO 9900
2 REM Alicia a traves del espejo. Autor: Jose Luis Cebrian Pague (c) 2025, programa y dibujos. Licencia MIT (LICENSE)
3 REM Port al BASIC de ZX-V con permiso del autor (README). Tildes en su fuente: [=a ]=i ^=o ~=u |=e &=n *=N #=! $=?
4 REM Editor: GO TO CODE c$ salta a la linea de cada tecla: 5 espera, 6 Retroceso, 7 sin tecla, 8 y 9 cursores, 10 y 11 la orden de antes, 13 Enter, 32 a 91 letras. Empieza en la 9900
5 BEEP 0.0005,34: PAUSE 0: LET c$= INKEY$ : GO TO CODE c$+7*(c$="")
6 IF a$ <> "" THEN LET x=x-1: LET a$=a$( TO LEN a$-1): PRINT #0; AT y,x;b$;" ";: GO TO 5
7 PAUSE 0: LET c$= INKEY$ : GO TO CODE c$+7*(c$="")
8 GO TO 280
9 GO TO 290
11 GO TO 320
12 GO TO 6
13 BEEP 0.0005,34: GO TO 300
31 GO TO 7
32 IF x<3 THEN GO TO 7
91 IF x<30 THEN BEEP 0.0005,34: PRINT #0; AT y,x;c$;b$;: LET x=x+1: LET a$=a$+c$: PAUSE 0: LET c$= INKEY$ : GO TO CODE c$+7*(c$="")
255 GO TO 7
260 IF b$(a)=a$(a) THEN LET a=a+1: GO TO 260
264 IF a$(a) <> " " THEN GO TO 267
265 IF LEN a$>a+1 THEN IF a$(a+1)=" " THEN LET a=a+1: GO TO 265
266 PRINT 'x$;"> ";b$(1 TO LEN b$-1);: GO TO c
267 IF a$(a) <> " " THEN LET a=a+1: GO TO 267
268 PRINT 'x$;"> "+CHR$ 20+CHR$ 1;a$(1 TO a-1);"?": GO TO 6820
270 POKE 23692,255: POKE 23658,8: LET t$="": PRINT #0;x$;CHR$ 22+CHR$ 1+CHR$ 0+"$Qu| haces, Alicia?"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y=3: LET x=2: LET a$="": LET e$="": LET b$=d$: PRINT #0; AT y,0;"> ";b$;: GO TO 7
280 IF a$ <> "" THEN LET e$=a$( LEN a$)+e$: LET a$=a$( TO LEN a$-1): LET b$=d$+e$: LET x=x-1: PRINT #0; AT y,x;b$: GO TO 5
285 GO TO 5
290 IF e$ <> "" THEN LET a$=a$+e$(1): LET e$=e$(2 TO ): LET b$=d$+e$: LET x=x+1: PRINT #0; AT y,x-1;a$( LEN a$);b$: GO TO 5
295 GO TO 5
300 IF a$=" " THEN PRINT #0; AT y,x;b$: LET a$="": GO TO 5
310 LET j$=a$+e$: LET a$=j$+" ": LET a=1: PRINT #0; AT 1,0,,'',,: GO TO p+ CODE a$
320 LET b$=a$+e$: LET a$=j$: LET j$=b$: LET e$="": LET b$=d$: PRINT #0; AT y,2;a$;b$;CHR$ 23+CHR$ 31+CHR$ 0: LET x=2+ LEN (a$): GO TO 5
340 LET a= CODE f$(i)-48: IF a<1 OR a >= 35 THEN PRINT "   NADA": GO TO 344
341 IF f(3) THEN RESTORE 348: GO TO 346
342 RESTORE 7000+a: READ a$,b$: LET n$(a)=a$: PRINT " ";b$;a$: LET a= CODE p$(a)-48: IF a >= 1 AND a<35 THEN GO TO 342
344 IF a<1 THEN RETURN
345 RESTORE 7000+a: READ n$(a): LET a= CODE p$(a)-48: GO TO 344
346 READ a$: LET a= CODE p$(a)-48: IF a >= 1 AND a<35 THEN GO TO 346
347 PRINT "   ";a$;"..."''"#no sabr]as decir qu|!";: RETURN
348 DATA "UN","DOS","TRES","CUATRO","CINCO","SEIS"
350 RESTORE 8100+l: READ a$: LET a=0: LET b$="NSEO{}  ": PRINT "Salidas visibles: ";: FOR i=1 TO 6: IF a$(i) >= "0" THEN PRINT b$(i);" ";: LET a=a+1
351 NEXT i: IF a=0 THEN PRINT "NINGUNA";
352 PRINT : RETURN
360 LET i= CODE f$(i)-48: IF i <= 0 OR a>17 THEN RETURN
361 IF n$(i, TO a)=a$ THEN LET b=b+1: LET c=i
362 LET i= CODE p$(i)-48: IF i>0 THEN GO TO 361
363 RETURN
370 RESTORE 7000+i: READ n$(i)
371 IF p$(i) <> " " THEN LET q$( CODE p$(i)- 48)=q$(i)
372 IF q$(i) <> " " THEN LET p$( CODE q$(i)- 48)=p$(i): GO TO 374
373 IF o$(i) <> " " THEN LET f$( CODE o$(i)- 48)=p$(i)
374 LET o$(i)= CHR$ ( 48+j): LET p$(i)=f$(j): LET q$(i)=" ": LET f$(j)= CHR$ ( 48+i): IF p$(i) <> " " THEN LET q$( CODE p$(i)- 48)= CHR$ ( 48+i)
375 RETURN
380 IF f( 10+i)= 0 THEN LET f( 10+i)= 1: LET f( 7)=f( 7)+ 10: BEEP 0.05, 24: BEEP 0.05, 31: BEEP 0.05, 36
381 RETURN
400 GO TO 270
432 GO TO 267
433 GO TO 1368+ CODE a$( 2)
434 LET b$="BAJAR]": LET c=6260: GO TO 260
435 GO TO 468+ CODE a$( 2)
436 GO TO 1468+ CODE a$( 2)
437 GO TO 1068+ CODE a$( 2)
438 LET b$="FIN]": LET c=6120: GO TO 260
441 LET b$="INVENTARIO]": LET c=6100: GO TO 260
444 LET b$="LEER]": LET c=2000: LET d=6500: GO TO 260
445 GO TO 568+ CODE a$( 2)
446 LET b$="NORTE]": LET c=6210: GO TO 260
447 LET b$="OESTE]": LET c=6240: GO TO 260
448 LET b$="PISTAS]": LET c=9730: GO TO 260
450 GO TO 267
451 GO TO 668+ CODE a$( 2)
455 GO TO 267
456 GO TO 1168+ CODE a$( 2)
500 GO TO 267
537 LET b$="CERRAR]": LET c=2000: LET d=6150: GO TO 260
541 LET b$="CIERRA]": LET c=2000: LET d=6150: GO TO 260
547 GO TO 1330
550 LET b$="CRUZAR]": LET c=6270: GO TO 260
641 LET b$="MIRAR]": LET c=6000: GO TO 260
647 LET b$="MOVER]": LET c=2000: LET d=6800: GO TO 260
653 LET b$="MUEVE]": LET c=2000: LET d=6800: GO TO 260
700 LET b$="SUR]": LET c=6220: GO TO 260
732 GO TO 267
733 GO TO 768+ CODE a$( 3)
737 LET b$="SEGUIR]": LET c=2300: LET d=6700: GO TO 260
741 LET b$="SIGUE]": LET c=2300: LET d=6700: GO TO 260
752 LET b$="STATUS]": LET c=9800: GO TO 260
753 GO TO 1320
843 GO TO 267
844 GO TO 868+ CODE a$( 4)
900 LET b$="SALIR]": LET c=6280: GO TO 260
940 GO TO 267
941 GO TO 968+ CODE a$( 5)
1036 LET b$="SALIDAS]": LET c=6110: GO TO 260
1050 LET b$="SALIR]": LET c=6280: GO TO 260
1100 LET b$="ESTE]": LET c=6230: GO TO 260
1146 LET b$="ENTRAR]": LET c=6270: GO TO 260
1151 GO TO 1310
1156 LET b$="EXAMINAR]": LET c=2000: LET d=6500: GO TO 260
1200 LET b$="SALIDAS]": LET c=6110: GO TO 266
1300 IF a$( 3)="A" THEN LET b$="ABAJO]": LET c=6260: GO TO 260
1301 IF a$( 3) <> "R" THEN GO TO 267
1302 LET b$="ABRIR]": IF LEN (a$)> 4 THEN IF A$( 4)="E" THEN LET b$="ABRE]"
1303 LET c=2000: LET d=6140: GO TO 260
1310 IF A$( 3)="T" THEN LET b$="ESTE]": LET c=6230: GO TO 260
1311 IF A$( 3)="P" THEN LET b$="ESPERAR]": LET c=6130: GO TO 260
1312 IF A$( 3)="C" THEN LET b$="ESCRIBIR]": LET c=5900: GO TO 260
1313 GO TO 267
1320 IF A$( 3)="B" THEN GO TO 1324
1322 IF A$( 3)="R" THEN LET b$="SUR]": LET c=6220: GO TO 260
1323 GO TO 267
1324 IF A$( 4)="E" THEN LET b$="SUBE]": LET c=6250: GO TO 260
1325 LET b$="SUBIR]": LET c=6250: GO TO 260
1330 IF A$( 3)="G" THEN LET b$="COGER]": LET c=2100: LET d=6300: GO TO 260
1331 IF A$( 3)="M" THEN LET b$="COMER]": LET c=2000: LET d=6750: GO TO 260
1332 GO TO 267
1400 GO TO 267
1434 GO TO 1300
1450 LET b$="ARRIBA]": LET c=6250: GO TO 260
1452 LET b$="ATRAVESAR]": LET c=6270: GO TO 260
1457 LET b$="AYUDA]": LET c=9720: GO TO 260
1533 LET b$="DAR]": LET c=2200: LET d=6600: GO TO 260
1537 LET b$="DEJAR]": LET c=2100: LET d=6400: GO TO 260
1999 GO TO 267
2000 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 OR f( 3) THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"$Qu|?": GO TO 6800
2010 LET a$=a$( TO a): LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "$Cual?": GO TO 6810
2015 IF b> 0 THEN GO TO 2030
2016 IF LEN a$> 3 THEN IF A$( TO 4)="NINO" THEN LET A$( 3)="*": GO TO 2010
2017 FOR i= 2 TO LEN a$- 1: IF a$(i)=" " THEN LET a$=a$( 1 TO i- 1): LET a=i- 1: GO TO 2010
2018 NEXT i
2019 IF d=6500 THEN GO TO 7400
2020 PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
2030 RESTORE 7000+c: READ b$: PRINT x$;" ";b$: LET i=c: GO TO d
2100 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"$Qu|?": GO TO 6800
2105 IF a$="TODO " THEN PRINT x$;" TODO": GO TO d+ 20
2106 IF f( 3) THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"$Qu|?": GO TO 6800
2110 LET a$=a$( TO a): LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "$Cual?": GO TO 6810
2120 IF b= 0 THEN LET t$="No puedes.": GO TO 7400
2130 RESTORE 7000+c: READ b$: PRINT x$;" ";b$: LET i=c: GO TO d
2200 LET a$=a$(a+ 1 TO ): LET a= 1: IF LEN (a$) <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"$El qu|?": GO TO 6800
2201 IF a$(a) <> " " THEN LET a=a+ 1: GO TO 2201
2202 LET a=a+ 1: IF LEN a$<a+ 2 THEN LET e$="": LET a=a- 2: LET a$=a$( TO a): GO TO 2210
2203 IF a$(a TO a+ 1) <> "A " AND a$(a TO a+ 2) <> "AL " THEN GO TO 2201
2204 LET e$=a$(a+ 2 TO ): LET a=a- 2: LET a$=a$( TO a): IF e$( 1)=" " THEN LET e$=e$( 2 TO )
2210 LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "$Cual?": GO TO 6810
2215 IF b= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
2216 RESTORE 7000+c: READ b$: PRINT x$;" ";b$;" A";: LET j=c
2220 LET a$=e$: LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"?"+CHR$ 20+CHR$ 0: PRINT "$A qui|n?": GO TO 2250
2240 GO TO 2110
2250 PRINT "Intenta ""DAR objeto A personaje""": GO TO 6810
2300 LET i=l: IF l= 1 AND CODE F$( 2)< 60 THEN LET i= 2
2305 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"$Qu|?": GO TO 6800
2310 LET a$=a$( TO a): LET b= 0: LET c= 0: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "$Cual?": GO TO 6810
2320 GO TO 2120
3200 LET p= 368: IF a$="BUJBUJ " THEN GO SUB 6080: PRINT "Humpty Dumpty: ""$C^mo? #Pero si esa es la respuesta correcta, y s^lo yo pod]a saberla!""": BEEP 0.05, 10: BEEP 0.15, 15: BEEP 0.05, 10: BEEP 0.25, 15: PAUSE 0: PRINT '"Apesadumbrado, el hombre huevo  se agita y lamenta, con tan malasuerte que #se cae del muro!": FOR i= 10 TO 0 STEP - 0.5: BEEP 0.005,i: NEXT i: PAUSE 0: POKE 23692, 255: PRINT '"Sus gritos son tan fuertes que, al rato, llega el ej|rcito rojo,pero ni entre todos sois capacesde recomponerlo. Aprovechando laconfusi^n te escabulles y siguesadelante hacia la zona roja.": PAUSE 0: LET l= 30: GO TO 6000
3201 GO SUB 6010: PRINT '"Humpty Dumpty: ""#Ja, fallaste!""": FOR i= 10 TO 0 STEP - 0.5: BEEP 0.005,i: NEXT i: LET f( 9)=f( 9)+ 1: IF f( 9)> 2 THEN PAUSE 0: PRINT '"Humpty Dumpty: ""#No sabes nada!""": PAUSE 0: PRINT '"El hombre huevo se enfada y, en-rabietado, saca una varita de   mago de debajo de sus ropas, la agita varias veces y...": LET l= 1: LET i= 3: LET j= 4: GO SUB 370: LET i= 2: LET j= 9: GO SUB 370: PAUSE 0: GO SUB 6080: PRINT '"#Oh, no!"+CHR$ 6+CHR$ 6+"#Has vuelto a tu mundo!": PAUSE 0: GO TO 6000
3202 GO TO 270
3999 POKE 23692,255: POKE 23658,8: SPEED 0: POKE 23560,11: LET t$="": PRINT #0;x$;CHR$ 22+CHR$ 1+CHR$ 0+"$Qu| haces, Alicia?"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y=3: LET x=2: LET a$="": LET e$="": LET b$=d$: PRINT #0; AT y,0;"> ";b$;: GO TO 4000
4000 FOR i=69 TO 0 STEP -2: BEEP 0.01,i: FOR j=1 TO 10: GO TO PEEK 23560+4000
4007 GO TO 4031
4008 GO TO 4280
4009 GO TO 4290
4011 NEXT j: NEXT i: GO TO 4000
4012 GO TO 4270
4013 IF a$ <> "" THEN PRINT #0; AT y,x;b$(6 TO );" ";: SPEED 1: GO TO 300
4031 POKE 23560,11: LET j=j+6: NEXT j: NEXT i: GO TO 4000
4032 IF x<3 THEN GO TO 4031
4091 LET c$= CHR$ PEEK 23560: IF x<30 THEN PRINT #0; AT y,x;c$;b$;: LET x=x+1: LET a$=a$+c$
4255 GO TO 4031
4270 IF a$ <> "" THEN LET x=x-1: LET a$=a$( TO LEN a$-1): PRINT #0; AT y,x;b$;" ";
4275 GO TO 4031
4280 IF a$ <> "" THEN LET e$=a$( LEN a$)+e$: LET a$=a$( TO LEN a$-1): LET b$=d$+e$: LET x=x-1: PRINT #0; AT y,x;b$: GO TO 4031
4285 GO TO 4031
4290 IF e$ <> "" THEN LET a$=a$+e$(1): LET e$=e$(2 TO ): LET b$=d$+e$: LET x=x+1: PRINT #0; AT y,x-1;a$( LEN a$);b$: GO TO 4031
4295 GO TO 4031
4999 BEEP 0.05,15: BEEP 0.05,10
5000 LET f(1)=f(1)+1: LET f(8)=f(8)+1: GO TO 5000+l
5009 GO TO 270
5010 IF f(1)>1 THEN GO TO 5200
5016 GO TO 270
5017 GO TO 5100+f(1)
5018 GO TO 5109+f(1)
5019 GO TO 3999
5024 GO TO 270
5025 GO TO 5120+f(1)
5030 GO TO 270
5031 GO TO 5130+ RND *7
5032 GO TO 270
5033 IF f(1)=2 THEN IF o$(13) <> "S" THEN LET i=13: LET j=35: GO SUB 370: PRINT '"De repente, notas como un cos-  quilleo y un peso en la cabeza."
5034 IF f(1) <> 2 THEN IF RND >0.2 THEN RESTORE 5035+ INT ( RND *3): READ a$: PAUSE 10: PRINT 'a$
5035 DATA "La reina patalea, enfadada. ""#Esculpa tuya, es culpa tuya!"""
5036 DATA "La reina dice: ""#un pe^n blanco,en la casilla final!"""
5037 DATA "La reina dice: ""$pero c^mo te"+CHR$ 6+"atreves? #Ahora ver[s!"""
5101 GO TO 270
5102 PRINT '"""#Pasajeros al tren!""": GO TO 270
5103 IF o$(6)=" " THEN PRINT '"Un ni&o intenta subir al tren.  ""#Quieto ah], ni&o!"", le dice elrevisor al ver su billete. ""#Esebillete es falso!"". El ni&o se  echa a llorar, apesadumbrado.": PAUSE 0: PRINT '"""#Y no hay excepciones!""": LET i=6: LET j=l: GO SUB 370: LET i=30: GO SUB 370: GO TO 270
5104 LET f(1)=2: GO TO 270
5110 PRINT '"Se escucha un alegre pitido.": GO TO 270
5111 PRINT '"El tren parece ganar velocidad.": GO TO 270
5112 PRINT '"El tren da muchos trompicones.": GO TO 270
5119 PRINT '"#Algo va mal, el tren est[ des- carrilando! #Todo da vueltas!": PAUSE 0: PRINT '"De repente, #la cabra y t~ sal]sdespedidas por la ventana!": PAUSE 0: LET l=19: GO TO 6000
5121 GO TO 270
5122 PRINT '"Tarar[n: ""#Hay que despertarle!""Tarar]n: ""#No, d|jale dormir!""": GO TO 270
5123 PRINT '"La discusi^n se vuelve tensa.": GO TO 270
5124 PRINT '"Los hermanos se lian a bofetadasque da gusto, manotazos volando a diestro y siniestro.": IF f(4)=1 THEN GO TO 5127
5125 GO TO 270
5126 LET f(1)=2: GO TO 5122
5127 PAUSE 0: PRINT '"El sonajero, con el revoleo, liaun gran esc[ndalo.": PAUSE 0: PRINT '"#De pronto, un cuervo gigantescosale de entre los [rboles!"+CHR$ 6+CHR$ 6+CHR$ 6+"#Todos a correr!": PAUSE 0: PRINT '"El cuervo te pilla con su pico, #y te lleva volando!": PAUSE 0: PRINT '"Al poco rato, algo en tu ropa serasga y caes en otro lugar del  bosque. #Qu| da&o!": PAUSE 0: LET i=8: GO SUB 380: LET l=26: GO TO 6000
5132 GO TO 270
5139 IF f(5)<4000 THEN PRINT '"""#Postre, postre!"", gritan las  fichas. ""#Queremos el postre!"""';
5140 GO TO 270
5200 PRINT '"La reina roja dice: ""Pero, $qu| haces aqu], ratilla? #El juego  va a empezar! Los peones tienen que ir a su casilla de salida"".": PAUSE 0: POKE 23692, 255: PRINT '"""Si quieres te llevo. Pero antestendr[s que demostrar que eres  digna enfrent[ndote a mi en un  juego de inteligencia... Y te loadvierto: #yo siempre gano!""": LET t$="$Quieres jugar?": PAUSE 0: RANDOMIZE PEEK 23672+ 256* PEEK 23673
5201 PRINT 't$;" "+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;: LET t$="$Otra partida?"
5202 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="N" THEN PRINT CHR$ 8+"NO "''"""#Bueno, pues t~ te lo pierdes!""La reina se larga por donde ha  venido, muy digna ella.": PAUSE 0: LET l= 9: GO TO 6000
5203 IF c$ <> "S" THEN GO TO 5202
5204 PRINT CHR$ 8+"SI"''"""#Que empiece el juego!""": PAUSE 0: GO SUB 9100: IF x <> 2 THEN PRINT '"""$C^mo? #No puede ser, pero si  yo siempre gano! Esa partida no vale, #hagamos otra!""": PAUSE 0: GO TO 5201
5205 PRINT '"""#Ja, ja, ja! Ya te lo dije, #yosiempre gano! Venga, v[monos al tablero, que se nos hace tarde"".": PAUSE 0: LET l= 17: LET f( 1)= 0: GO SUB 6080: PRINT "Con toda su parsimonia, la reinate lleva hasta una estaci^n, ya"+CHR$ 6+"en la zona del tablero. ""A ti tetoca la segunda fila, con los"+CHR$ 6+"dem[s peones. Yo, #me voy a mi"+CHR$ 6+"parte del tablero, que va a em- pezar la partida, ala!"""+CHR$ 6+CHR$ 6+CHR$ 6+"Y dicho esto, se marcha con su  s|quito, muy digna ella.": PAUSE 0: GO TO 6000
5900 PRINT : IF l= 17 AND o$( 30) <> "A" AND o$( 6) <> " " AND f( 2)= 0 THEN PRINT "Vale, a ver si no se nota...": PAUSE 0: GO TO 9600
5910 GO TO 6800
6000 GO SUB 6010: GO TO 4999
6010 IF l= 9 THEN LET i= 9: GO SUB 380
6011 IF l= 3 THEN LET i= 3: GO SUB 380
6020 GO SUB 6080: RESTORE 8000+l: READ a$: PRINT a$'': GO SUB 350
6040 LET i=l: PRINT '"Ves:": GO SUB 340
6060 POKE 23692, 255: RETURN
6080 CLS : LET a= 0: GO SUB l+8300: GO SUB l+8200
6082 PRINT CHR$ 22+CHR$ 9+CHR$ 0;: RETURN
6100 PRINT '"Llevas:": LET i= 35: GO SUB 340: GO TO 4999
6110 PRINT : GO SUB 350: GO TO 4999
6115 PRINT "Te zampas a la reina roja de un bocado. #Qu| barbaridad!": PAUSE 0: PRINT '"El mundo entero del tablero debehaberse enterado, porque hay un gran revuelo. #Las rojas se han rendido, al parecer!"+CHR$ 6+CHR$ 6+CHR$ 6+"En alg~n lugar, el rey blanco"+CHR$ 6+"despierta y...": PAUSE 0: LET l= 1: GO SUB 6080: PRINT "#Todo ha sido un sue&o!"+CHR$ 6+CHR$ 6+CHR$ 6+"Pero bueno, al menos, #esta vez no ha sido el tuyo!": GO SUB 6125: PRINT '"$Quieres jugar otra vez? ";d$'
6116 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="S" THEN CLS : GO TO 9950
6117 NEW
6120 GO SUB 6125: PRINT '"#Vas a reiniciar la partida!"+CHR$ 6+"$Seguro? "+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;
6121 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="S" THEN CLS : GO TO 9950
6122 IF c$="N" THEN PRINT CHR$ 8+"NO"'"Uf, #qu| susto!": GO TO 5000
6123 GO TO 6121
6125 PRINT '"Tras ";f( 8);" turnos has resuelto"+CHR$ 6+"el ";f( 7);"% de la aventura.": RETURN
6130 PRINT '"Pues nada, el tiempo pasa...": GO TO 4999
6140 IF i= 2 THEN GO TO 6146
6145 LET t$="No puedes abrir eso.": GO TO 6800
6146 PRINT "Vale.": GO SUB 9500: IF l= 9 THEN LET i= 0: GO SUB 380: PRINT '"Las flores se abren, empiezan a cantar... #Y no lo hacen mal!": GO SUB 9504: IF f( 9)> 1 THEN LET f( 9)= 0: PRINT '"Al rato, aparece un peon blanco,atraido por el esc[ndalo. ""#Perobueno!"", dice, ""$qu| haces aqu]?#La partida est[ terminando ya!""": PAUSE 0: PRINT '"R[pidamente, el pe^n te lleva devuelta al tablero, donde te tocadesandar lo andado, #otra vez!": PAUSE 0: LET l= 29: GO TO 6000
6148 IF l= 9 THEN PRINT '"Arman tanto jaleo que, al rato, la reina roja aparece, con todo su s|quito #y muy mala cara!": PAUSE 0: LET l= 10: LET f( 1)= 0: GO SUB 6010: GO TO 4999
6149 GO TO 5000+l
6159 LET t$="No puedes cerrar eso.": GO TO 6800
6210 LET d= 1: GO TO 6290
6220 LET d= 2: GO TO 6290
6230 LET d= 3: GO TO 6290
6240 LET d= 4: GO TO 6290
6250 LET d= 5: GO TO 6290
6260 LET d= 6: IF l= 1 THEN PRINT '"No tienes ganas de volver a~n.": GO TO 6810
6265 GO TO 6290
6270 LET d= 7: GO TO 6290
6280 LET d= 8
6290 RESTORE 8100+l: READ a$: PRINT : IF a$(d)<"0" THEN PRINT "No puedes ir por ah].": GO TO 6810
6291 LET l= CODE a$(d)- 48
6292 IF l= 35 THEN LET l= 19: PRINT "#Ya lo est[s haciendo!": GO TO 4999
6293 IF l= 18 AND f( 2)= 0 THEN PRINT """#Billetes, por favor!""": LET l= 17: LET f( 1)= 3: GO TO 6810
6294 IF l= 18 THEN PRINT "#Justo a tiempo! El tren pita denuevo y arranca raudo, as] que  te apresuras a buscar asiento.": LET i= 7: GO SUB 380: PAUSE 0
6295 IF l= 25 THEN IF d= 7 THEN PRINT "Tarar]n: ""#Eh, no entres ah]! ElRey est[ durmiendo y si se des- pierta, #se acab^ todo!"""': PAUSE 0: LET f( 1)= 1: GO TO 6810
6296 IF l= 29 THEN GO TO 9550
6297 IF l= 33 AND f( 5) <> 5142 THEN PRINT "Las puertas est[n cerradas. Aqu]no se sale hasta que terminen   los postres, por lo visto.": LET l= 31: GO TO 4999
6298 LET f( 3)=l >= 21 AND l <= 23
6299 LET f( 1)= 0: GO TO 6000
6300 IF CODE o$(i) <> 48+l THEN PRINT "No est[ aqu].": GO TO 6800
6310 LET d=6800: LET j= 35: GO SUB 6350: GO TO d
6320 LET d= 269: LET i= CODE f$(l)- 48: LET j= 35: IF i< 0 OR i >= 15 THEN PRINT "No ves nada ~til. ";: GO TO 6800
6340 LET k= CODE p$(i)- 48: IF i< 15 THEN RESTORE 7000+i: READ a$: GO SUB 6348
6342 LET i=k: IF i< 1 THEN GO TO 4999
6345 GO TO 6340
6348 IF f( 3) THEN PRINT CHR$ 20+CHR$ 1+"...?"+CHR$ 20+CHR$ 0+": ";: GO TO 6350
6349 PRINT a$;": ";
6350 IF i >= 15 AND i <= 16 THEN PRINT "#Es muy escurridizo!": RETURN
6355 IF i= 42 THEN LET i= 5: GO SUB 380: PRINT "#Te coges a la barba! La masa depelos se despliega como una lonay te hace planear. Tras un suavedescenso, te sueltas.": PAUSE 0: LET l= 20: GO TO 6000
6360 IF i >= 15 THEN RETURN
6390 PRINT "Vale.": GO SUB 370
6395 IF i= 6 AND o$( 30)="A" THEN LET i= 6: GO SUB 380: PRINT "El ni&o se larga, berreando.": LET i= 30: LET j= 34: GO SUB 370
6399 LET d=4999: RETURN
6400 IF o$(i) <> "S" THEN PRINT "No lo tienes.": GO TO 6800
6410 LET j=l: GO SUB 370: PRINT "Vale.": GO TO 4999
6420 IF f$( 35)=" " THEN PRINT "No llevas nada.": GO TO 6800
6430 LET i= CODE f$( 35)- 48: LET j=l
6440 LET k= CODE p$(i)- 48: GO SUB 370
6441 IF f( 3) THEN PRINT CHR$ 20+CHR$ 1+"...?"+CHR$ 20+CHR$ 0+": Vale.": GO TO 6443
6442 RESTORE 7000+i: READ a$,b$: PRINT b$;a$;": Vale."
6443 LET i=k: IF i< 1 THEN GO TO 4999
6445 GO TO 6440
6500 GO TO 6500+i
6502 GO TO 6550
6503 IF l= 2 OR l= 3 THEN GO TO 6580
6505 GO TO 6550
6506 IF o$( 30)="A" THEN PRINT "Lo tiene el ni&o flojo ese.": GO TO 4999
6534 GO TO 6550
6535 PRINT "El mundo del otro lado se ve muyraro, #todo est[ al rev|s!"+CHR$ 6+"Invita a entrar, la verdad.": GO SUB 6590: GO TO 4999
6550 RESTORE 7200+i: LET k$="No ves nada especial.": READ k$: PRINT k$
6551 IF i= 17 OR i= 18 THEN GO SUB 6590
6552 IF i= 6 THEN GO SUB 6570
6559 GO TO 4999
6570 IF z$="" THEN PRINT "#Anda! La parte donde pone el   trayecto est[ en blanco."
6579 RETURN
6580 PRINT "#Anda! En el reflejo, el libro  est[ al rev|s y #se puede leer!": PAUSE 0: PAPER 1: INK 7: BORDER 1: CLS : PRINT "          JABBERWOCKY"'''"    Irradiaba el d]a, y los       flexibabosos toves giraban y      taladraban por el vado."''"Mimados estaban los borogovos, y  los lidios ranos zoladraban."''" #Cu]date del Jabberwock, hijo!  #De sus mand]bulas que trolan,    de sus garras que zara&an!"''"#Gu[rdate del ave Jubjub y evita a la Bandersnatch, mi peque&o!"''"   Al volver el gato Cheshire   te dir[... que todo es un sue&o."
6586 LET i= 2: GO SUB 380: PAUSE 0: GO TO 6000
6590 PRINT "La ni&a del otro lado del espejo";: IF o$( 3)="S" THEN PRINT "tiene un libro entre las manos.": RETURN
6591 IF f$( 35) <> " " THEN PRINT "tiene las manos ocupadas.": RETURN
6592 PRINT "no tiene nada en las manos.": RETURN
6600 IF j= 1 AND i >= 15 AND i <= 16 AND l= 1 THEN LET j= 2: GO SUB 370: LET i= 1: GO SUB 370: PRINT "El gatito se pone a jugar. De unzarpazo el ovillo sale disparadohacia la chimenea, #y el gatito sale corriento detr[s de |l!": GO TO 4999
6605 IF j= 1 AND i >= 15 AND i <= 16 THEN PRINT "El gatito juega un ratillo.": GO TO 4999
6606 IF j= 6 AND i= 40 THEN GO TO 6650
6607 IF j= 4 AND i= 24 THEN LET i=j: LET j= 34: GO SUB 370: PRINT "Tarar[n: ""#Gracias!""": LET f( 4)= 1: GO TO 4999
6608 IF i= 24 OR i= 23 OR i= 40 THEN PRINT "No parece interesado.": GO TO 6810
6609 IF j >= 7 AND j <= 11 AND i >= 25 AND i <= 29 THEN GO TO 6660
6610 GO TO 6800
6650 IF o$( 30)="A" THEN GO TO 6506
6651 PRINT "El revisor te mira desconfiado.": PAUSE 0: IF z$="" THEN PRINT """#Alto! #Ese billete es falso!""": GO TO 6810
6652 IF z$ <> "E2E4" THEN PRINT """#Alto! #Ese billete no vale! Espara otro trayecto, ni&a.""": GO TO 6810
6653 PRINT """#Todo correcto, puede pasar!""": LET f( 2)= 1: LET i= 6: LET j= 34: GO SUB 370: GO TO 4999
6660 LET f( 5)=f( 5)+1000+(i- 24)*j: LET a=j: LET j= 34: GO SUB 370: LET i=a: GO SUB 370: PRINT "Dice ""gracias, ni&a"" y se larga por ah] con su trozo.": IF f( 5) >= 5000 THEN PRINT '"#Vaya!"+CHR$ 6+CHR$ 6+"#Has repartido todo el pastel!": PAUSE 0
6665 IF f( 5) >= 5000 AND f( 5) <> 5142 THEN PRINT '"#Oh, no! Las piezas de ajedrez  vuelven malhumoradas a sus casi-llas. #No lo has repartido bien!": LET j=l: FOR i= 25 TO 29: GO SUB 370: NEXT i: LET l= 32: FOR i= 7 TO 11: GO SUB 370: NEXT i: LET f( 5)= 0: GO TO 4999
6666 IF f( 5) >= 5000 THEN LET i= 4: GO SUB 380: PRINT '"#Suenan las trompetas!": BEEP 0.05, 3: BEEP 0.05, 10: BEEP 0.25, 15: BEEP 0.05, 3: BEEP 0.25, 15: PAUSE 20: PRINT '"Las piezas, satisfechas, se van al sur a continuar la partida,  #el camino hacia el final del   tablero queda libre!": GO TO 4999
6670 GO TO 4999
6700 LET i= CODE o$(i)- 48: IF i> 0 AND i <> l THEN LET l=i: GO TO 6000
6710 GO TO 6800
6750 IF i >= 7 AND i <= 11 THEN PRINT "No es para ti.": GO TO 6800
6751 IF i= 38 THEN GO TO 6115
6752 PRINT i
6800 IF t$="" THEN LET t$="No puedes."
6805 PRINT t$: LET t$="": IF f( 20)= 0 THEN LET f( 20)= 1: PRINT '"Escribe "+CHR$ 19+CHR$ 1+"AYUDA"+CHR$ 19+CHR$ 0+" para ver qu|"+CHR$ 6+"clase de acciones puedes hacer."
6810 BEEP 0.05,- 24: BEEP 0.025,- 7: BEEP 0.025,- 12: GO TO 5000
6820 PRINT "Lo siento, no entend] esa parte.": GO TO 6800
6900 PRINT '"Vale.": GO TO 4999
7001 DATA "OVILLO", CHR$ 16+CHR$ 6+CHR$ 144+g$+" UN "
7002 DATA "CAJA DE MUSICA", CHR$ 16+CHR$ 2+CHR$ 145+g$+" UNA "
7003 DATA "LIBRO", CHR$ 148+" UN "
7004 DATA "SONAJERO", CHR$ 149+" UN "
7005 DATA "CASCABEL", "UN "
7006 DATA "BILLETE", CHR$ 150+" UN "
7007 DATA "TROZO DIMINUTO", CHR$ 151+" UN "
7008 DATA "TROZO PEQUE*O", CHR$ 151+" UN "
7009 DATA "TROZO MEDIANO", CHR$ 151+" UN "
7010 DATA "TROZO GRANDE", CHR$ 151+" UN "
7011 DATA "TROZO ENORME", CHR$ 151+" UN "
7012 DATA "NOTA", CHR$ 150+" UNA "
7013 DATA "CORONA", CHR$ 152+" UNA "
7015 DATA "GATITO NEGRO",CHR$ 147+" UN "
7016 DATA "GATITO BLANCO",CHR$ 146+" UN "
7018 DATA "REFLEJO","  TU "
7020 DATA "LETRERO","  UN "
7022 DATA "CABRA BARBUDA","  UNA "
7023 DATA "TARARIN","  A "
7024 DATA "TARARAN","  A "
7025 DATA "TORRE ROJA", "  LA "
7026 DATA "CABALLO ROJO", "  EL "
7027 DATA "ALFIL ROJO", "  EL "
7028 DATA "REINA ROJA", "  LA "
7029 DATA "REY ROJO", "  EL "
7030 DATA "NI*O", "  UN "
7031 DATA "HUMPTY DUMPTY", "  A "
7035 DATA "ESPEJO"
7036 DATA "FLORES"
7038 DATA "REINA ROJA"
7039 DATA "REY"
7040 DATA "REVISOR"
7042 DATA "BARBA"
7043 DATA "TREN"
7044 DATA "ESTACION"
7045 DATA "PLUMA"
7099 DATA "?","?"
7201 DATA "Es un ovillo liado y redondito."
7202 DATA "Una preciosa cajita, de esas quesuenan cuando las abres."
7203 DATA "#Vaya! No se entiende nada, las letras son como muy raras."
7204 DATA "Es un ruidoso sonajero de plata,con un cascabel."
7205 DATA "Un cascabel de plata, muy bonito."
7206 DATA "Es de primera, #y no se pueden  comprar en cualquier sitio!"
7211 DATA "Un trozo de pastel de chocolate."
7212 DATA "          "+CHR$ 18+CHR$ 1+" #Oh, "+CHR$ 20+CHR$ 1+" no! "+CHR$ 20+CHR$ 0+CHR$ 18+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 6+"    Matem[ticas en la cocina"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 17+CHR$ 1+CHR$ 16+CHR$ 6+CHR$ 6+CHR$ 6+"     #Escucha atentamente!"+CHR$ 6+CHR$ 6+CHR$ 6+"  Los nobles no se andan con"+CHR$ 6+"  tonter]as, #reparte bien!"+CHR$ 6+CHR$ 6+CHR$ 6+"  Para ser equitativos, el rey"+CHR$ 6+"  se lleva 1/5 del pastel."+CHR$ 6+"  Luego, 2/5 ir[n para la"+CHR$ 6+"  segunda pieza, 3/5 para la"+CHR$ 6+"  tercera, y as]..."+CHR$ 6+CHR$ 6+CHR$ 6+"  Ya est[ cortado, as] que es"+CHR$ 6+"  f[cil. S^lo recuerda: #la"+CHR$ 6+"  altura define el orden!"+CHR$ 6+CHR$ 6+CHR$ 6
7213 DATA "Denota que el poseedor es una   reina, #con todo su poder!"
7214 DATA k$
7216 DATA "#Qu| mono! Este gatito s] que esbonito, no como su hermano."
7218 DATA "Es un reflejo rec]proco."
7219 DATA CHR$ 6+CHR$ 6+CHR$ 18+CHR$ 1+CHR$ 134+CHR$ 18+CHR$ 0+CHR$ 141+CHR$ 142+CHR$ 18+CHR$ 1+CHR$ 137+CHR$ 18+CHR$ 0+" #CUIDADO CON PERDERSE! "+CHR$ 18+CHR$ 1+CHR$ 134+CHR$ 18+CHR$ 0+CHR$ 141+CHR$ 142+CHR$ 18+CHR$ 1+CHR$ 137+CHR$ 18+CHR$ 0+CHR$ 6+CHR$ 6+"#El camino es traicionero! Para no perderte, puedes dejar cosas por el suelo marcando los sitiosque ya has visitado."+CHR$ 6+CHR$ 6+CHR$ 6+"#Pero no te preocupes! Como estees tu primer laberinto, te dar| la soluci^n: ve al SUR tres ve- ces, #y problema resuelto!"
7220 DATA CHR$ 20+CHR$ 1+CHR$ 6+CHR$ 6+CHR$ 23+CHR$ 8+CHR$ 0+"El bosque de las"+CHR$ 6+CHR$ 23+CHR$ 8+CHR$ 0+"cosas sin nombre"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 6+CHR$ 6+"  #Ah] no hay quien haga nada!"+CHR$ 6+CHR$ 6+CHR$ 6+"Pero t~ no desesperes. Al final,#todo tiene soluci^n!"
7221 DATA "La cabra te ignora, malhumorada.""#D|jame en paz!"", dice, ""#tengoformularios que rellenar!"""
7222 DATA "Grita y patalea mientras ca|is. ""#Socorro! #Mis formularios, misformularios!"" grita, su enorme  barba agit[ndose al viento."
7224 DATA "Es feo, maleducado y gordinfl^n.Debe ser el hermano tonto."
7229 DATA "Todas las piezas rojas presentesse encuentran a la mesa y clamanpor el postre, hambrientas."
7230 DATA "Un enano malcriado y llor^n. Quese quede fuera, #por tramposo!"
7231 DATA "Un huevo grande, de patas largasque se balancea sobre un muro.  Sonr]e, con cara de listo."
7234 DATA k$
7235 DATA "El mundo al otro lado invita a  entrar, #todo est[ al rev|s!"
7236 DATA "Las hay de todos los colores,   pero no cantan ni hablan mucho, las muy t]midas."
7238 DATA "De todas las piezas de ajedrez, la reina roja es la m[s mandona,#y la m[s presumida!"
7239 DATA k$
7240 DATA "Es un hombre recto, de reloj,   bigote y sombrero."
7242 DATA "#Enorme! Parece una batamanta."
7243 DATA "Un tren de vapor, con su pitido,su humo y su revisor. La letra Ebrilla en la locomotora."
7244 DATA "Vaya... #La tienda de billetes  est[ cerrada! Pero bueno, no es que tuvieras dinero tampoco. Haypluma y tinta en el mostrador."
7245 DATA "Puedes escribir con ella, pero  eso s], est[ encadenada al mos- trador. #Qu| desconfiados!"
7299 DATA k$
7301 DATA "DESVAN","El viejo desv[n siempre est["+CHR$ 6+"lleno de trastos de lo m[s raro.","TRASTOS","Est[ todo polvoriento e inservi-ble. Nada vale la pena, #jo!",""
7303 DATA "REPISA","#Qu| alta! Hay que andar con ojopara no descalabrarse.","CHIMENEA","Es una cosa horrorosa. Pero ese espejo enorme #es inquietante!",""
7304 DATA "CASA","Es familiar y rara a la vez, al estar todo al rev|s.",""
7305 DATA "PORCHE","Es muy acogedor.","CAMINO","Se interna en bosque, el Este.","CASA","Desde aqu], #se ve enorme!",""
7308 DATA "CAMINO","","BOSQUE","#Qu| l]o! $Te mueves al andar, ovuelves siempre al mismo sitio? #No sabr]as decirlo!",""
7309 DATA "JARDIN","#Oooh! #Colorines por doquier!",""
7310 DATA "SEQUITO","","FICHAS","","FIGURAS","Figuras rojas de ajedrez, con"+CHR$ 6+"cara de circunstancias. #Aqu] sehace lo que la reina diga!",""
7317 DATA "GENTE","","PUBLICO","#Uf! Son todo prisa y empujones.",""
7318 DATA "TREN","","VAGON","","FUERA","","PAISAJE","#Qu| r[pido se mueve! $O eres t~quien lo hace? #Qu| enigma!","FORMULARIOS","T~ dir]as que aburren al mal"+CHR$ 6+"tiempo, pero la cabra los guardacomo oro en pa&o.",""
7319 DATA "AIRE","","SUELO","","CIELO","#Pero qu| alto! #Haz algo!","FORMULARIOS","Vuelan y vuelan, fuera de"+CHR$ 6+"vuestro alcance. #Qu| pena!",""
7320 DATA "RIO","","AGUA","Ag\ita fresquita y traicionera, #es un r]o bastante grande!","ARCO","Es grande, pero un poco ominoso.",""
7323 DATA ""
7324 DATA "PRADERA","","TABLERO","Al norte, muy lejos, se ve un"+CHR$ 6+"castillo. Debe ser la meta.",""
7325 DATA "CASA","","CASITA","Dentro se escucha como si fuera un ronquido. Est[ abierta.","GEMELOS","Llevan su nombre escrito en un  collar, para no confundir.", ""
7329 DATA "MURO","Es alto y grande, pero se puede pasar por el lado.","HUEVO","Se llama Humpty Dumpty, #como"+CHR$ 6+"todo el mundo sabe!", ""
7330 DATA "PEONES","Marchan sin moverse. Y es que, aveces, para llegar a tu destino hay que correr lo menos posible.","CASTILLO","Rojo, grande y, seguro, lleno delujos y figuras de ajedrez.",""
7331 DATA "CASTILLO","","MESA","Acaba de terminar aqu] un gran"+CHR$ 6+"banquete, por lo visto.",""
7332 DATA "COCINA","#Huele a pastel reci|n hecho!"+CHR$ 6+"Pero el cocinero parece que no"+CHR$ 6+"est[. #Qu| poco profesional!",""
7399 DATA ""
7400 RESTORE 7300+l: LET a= LEN (a$)
7401 READ b$: IF b$="" THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
7402 IF LEN b$ >= a THEN IF b$( 1 TO a)=a$ THEN PRINT x$;" ";b$: READ b$: GO TO 7404
7403 READ b$: GO TO 7401
7404 IF t$ <> "" THEN PRINT t$: LET t$="": GO TO 6810
7405 IF b$="" THEN READ b$: READ b$: GO TO 7405
7406 PRINT b$: GO TO 4999
8001 DATA "Est[s en el desv[n, rodeada de  trastos de todo tipo."
8002 DATA "Est[s subida a la repisa de la  chimenea, al lado del gran      espejo de pared."
8003 DATA "Est[s al otro lado del espejo,  #donde todo est[ al rev|s!"
8004 DATA "Est[s en la casa del otro lado  del espejo."
8005 DATA "Est[s en el porche de la casa.  Un camino empedrado se interna  en el bosque cercano."
8008 DATA "Est[s en el camino torticero,   que gira, l]a, y es un enredo."
8009 DATA "Est[s en el jard]n de las floresparlanchinas y cantarinas."
8010 DATA "En el jard]n de las flores, la  reina roja ha aparecido con todosu s|quito. #Qu| alboroto!"
8017 DATA "Est[s en la imponente estaci^n  de trenes. El tren de vapor pitasu pr^xima salida y el p~blico  se apelotona ante el revisor."
8018 DATA "Est[s dentro de un c^modo vag^n.Fuera, el paisaje se desliza a  toda velocidad."
8019 DATA "Est[s en el aire, #cayendo!"
8020 DATA "Est[s a la orilla de un r]o. Un enorme arco de piedra preside laentrada a un bosque cerrado."
8023 DATA "#Est[s completamente perdida!   Todo cuanto te rodea es verde,  frondoso e inidentificable."
8024 DATA "Est[s en una enorme pradera de  tintes blanquinegros, en mitad  del tablero (o eso parece)."
8025 DATA "Est[s frente a una peque&a casi-ta, ante dos gemelos rechonchos con cara de mal humor."
8029 DATA "Est[s al borde de un gran muro. Sobre |l, sonrie y se balancea  un enorme huevo patizambo."
8030 DATA "Est[s cerca de la zona roja. Un poco m[s lejos, los peones mar- chan en direcci^n contraria. El castillo rojo se alza imponente."
8031 DATA "Est[s en mitad del castillo rojodonde todo es hermoso y lujoso."
8032 DATA "Est[s en la cocina del castillo.#Qu| olor a pastel!"
8033 DATA "Est[s en la casilla final, dondelas ceremonias de coronaci^n se celebran. La reina roja, en sus mejores galas, grita con enfado."
8101 DATA "    21  "
8102 DATA "     13 "
8103 DATA "     42 "
8104 DATA "  5 3   "
8105 DATA "  64    "
8106 DATA "7686    "
8107 DATA "8676    "
8108 DATA "9666    "
8109 DATA "5555    "
8110 DATA "5555    "
8117 DATA "    B   "
8118 DATA "       C"
8119 DATA "     S  "
8120 DATA "   E    "
8121 DATA "EEDEFE  "
8122 DATA "EEDGEE  "
8123 DATA "EEDEEH  "
8124 DATA "IE      "
8125 DATA " H    I "
8129 DATA "M       "
8130 DATA "O       "
8131 DATA "QMP     "
8132 DATA "   O    "
8133 DATA " O      "
8190 IF LEN a$=1 THEN LET a$="0"+a$
8195 LOAD "alicia"+a$ GRAPHICS: MAP 0,0,0,0,0,256,64: RETURN
8205 LET a$= STR$ (l): GO TO 8190
8208 LET a$="6": GO TO 8190
8210 LET a$= STR$ (l- 2): GO TO 8190
8220 LET a$= STR$ (l- 8): GO TO 8190
8223 GO TO 8208
8224 LET a$="13": GO TO 8190
8225 LET a$="14": GO TO 8190
8229 LET a$="15": GO TO 8190
8230 LET a$="16": GO TO 8190
8231 LET a$="17": GO TO 8190
8232 LET a$="18": GO TO 8190
8233 LET a$="19": GO TO 8190
8299 RETURN
8302 BORDER 0: PAPER 0: INK 0: CLS : INK 7: LET x$=CHR$ 16+CHR$ 6: LET g$=CHR$ 16+CHR$ 7: RETURN
8304 BORDER 7: PAPER 7: INK 7: CLS : INK 0: LET x$=CHR$ 16+CHR$ 1: LET g$=CHR$ 16+CHR$ 0: RETURN
8308 BORDER 4: PAPER 4: INK 4: CLS : INK 0: LET x$=CHR$ 16+CHR$ 1: LET g$=CHR$ 16+CHR$ 0: RETURN
8316 GO TO 8399
8317 GO TO 8302
8318 GO TO 8399
8323 GO TO 8308
8330 GO TO 8399
8333 GO TO 8302
8399 BORDER 6: PAPER 6: INK 6: CLS : INK 0: LET x$=CHR$ 16+CHR$ 1: LET g$=CHR$ 16+CHR$ 0: RETURN
9100 DIM b( 9): DIM c( 9): BORDER 6: INK 0: PAPER 6: CLS : PRINT CHR$ 22+CHR$ 1+CHR$ 9+CHR$ 20+CHR$ 1+" TRES  EN RAYA "+CHR$ 22+CHR$ 7+CHR$ 12+" 1  2  3 "+CHR$ 22+CHR$ 10+CHR$ 10+"A"; AT 13, 10;"B"+CHR$ 22+CHR$ 16+CHR$ 10+"C"+CHR$ 20+CHR$ 0;: PLOT 96, 80: DRAW 72, 0: PLOT 96, 56: DRAW 72, 0: PLOT 120, 32: DRAW 0, 72: PLOT 144, 32: DRAW 0, 72: LET i= 0
9105 LET b$=CHR$ 22+CHR$ 0+CHR$ 0+"Elige una casilla: "
9110 POKE 23692, 255: POKE 23658, 8: LET a$="": PRINT # 0;b$;d$;CHR$ 8;: GO TO 9200
9198 BEEP 0.05,- 12: BEEP 0.05,- 24
9200 PAUSE 0: LET c$= INKEY$ : GO TO 9200+ CODE c$
9212 IF LEN a$> 0 THEN BEEP 0.0005, 34: LET a$=a$( TO LEN a$- 1): PRINT # 0;" "+CHR$ 8+CHR$ 8;d$;CHR$ 8;: GO TO 9199
9213 IF LEN a$= 2 THEN BEEP 0.0005, 34: PRINT # 0;CHR$ 22+CHR$ 0+CHR$ 0,,;: GO TO 9410
9248 GO TO 9198
9251 GO TO 9403
9264 GO TO 9198
9267 GO TO 9401
9301 DATA 10, 13
9302 DATA 10, 16
9303 DATA 10, 19
9304 DATA 13, 13
9305 DATA 13, 16
9306 DATA 13, 19
9307 DATA 16, 13
9308 DATA 16, 16
9309 DATA 16, 19
9399 GO TO 9198
9401 IF a$="" THEN BEEP 0.0005, 34: LET a$=c$: PRINT # 0;c$;d$;CHR$ 8;: GO TO 9199
9402 GO TO 9198
9403 IF LEN a$= 1 THEN BEEP 0.0005, 34: LET a$=a$+c$: PRINT # 0;c$;d$;CHR$ 8;: LET x= 3* CODE a$+ CODE c$- 243: GO TO 9199
9404 GO TO 9198
9410 IF b(x) <> 0 THEN BEEP 0.05,- 12: BEEP 0.05,- 24: LET b$=CHR$ 22+CHR$ 0+CHR$ 0+"#Ocupada! Elige otra: ": GO TO 9110
9411 RESTORE 9300+x: LET b(x)= 1: READ y: READ x: PRINT AT y,x;"X": GO SUB 9440: IF x <> 0 THEN GO TO 9430
9420 LET x= 0: FOR i= 1 TO 8: IF b(i) <> 0 THEN NEXT i
9421 IF i= 9 THEN GO TO 9425
9422 GO SUB 9460
9423 RESTORE 9300+x: LET b(x)= 2: READ y: READ x: PRINT AT y,x;"O": GO SUB 9440: IF x <> 0 THEN GO TO 9430
9424 RESTORE 9490+ INT ( RND * 7): READ a$: PRINT CHR$ 22+CHR$ 3+CHR$ 9+"La reina dice:"+CHR$ 22+CHR$ 5+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 5+CHR$ 0;a$;: GO TO 9105
9425 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 12+"#Empate!": BEEP 0.1, 12: PAUSE 6: BEEP 0.1, 12: BEEP 0.3, 24: LET x= 0
9430 PAUSE 0: GO SUB 6010: LET i= 1: GO SUB 380: RETURN
9440 BEEP 0.001,48: BEEP 0.0025,24: LET i=i+1: RESTORE 9480
9450 FOR i=1 TO 8: READ x,y,z: IF b(x)=b(y) AND b(x)=b(z) THEN LET x=b(x): GO TO 9451+x
9451 NEXT i: LET x=0: GO TO 9454
9452 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 10+"#Has ganado!": BEEP 0.1,12: PAUSE 6: BEEP 0.1,12: BEEP 0.3,24: GO TO 9454
9453 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 10+"#Has perdido!": GO SUB 9510
9454 RETURN
9460 RESTORE 9480
9461 FOR i=1 TO 9: LET c(i)=-b(i): NEXT i
9462 FOR i=1 TO 8: READ x,y,z: IF b(x)=2 AND b(y)=2 THEN LET c(z)=-1
9463 IF b(x)=2 AND b(z)=2 THEN LET c(y)=-1
9464 IF b(y)=2 AND b(z)=2 THEN LET c(x)=-1
9465 NEXT i
9466 FOR i=1 TO 9: IF c(i)=0 THEN GO TO 9470
9467 NEXT i
9468 LET x= INT ( RND *9)+1: IF b(x) <> 0 THEN GO TO 9468
9469 RETURN
9470 LET x= INT ( RND *9)+1: IF c(x) <> 0 THEN GO TO 9470
9471 GO TO 9469
9480 DATA 1,2,3,4,5,6,7,8,9,1,4,7,2,5,8,3,6,9,1,5,9,3,5,7
9490 DATA "      ""#Nunca me ganar[s!"""
9491 DATA "    ""#Mi victoria es segura!"""
9492 DATA "       ""#Soy invencible!"""
9493 DATA "     ""#Prep[rate a perder!"""
9494 DATA "         ""#Ja, ja, ja!"""
9495 DATA " ""#Ja! Esta partida ya es m]a"""
9496 DATA "   ""#Cometiste un grave error!"""
9500 LET i= 0.01: LET j= 0.08: BEEP i, 19: BEEP 0.18, 31: BEEP i, 16: BEEP 0.18, 28: BEEP i, 19: BEEP 0.14, 31: PAUSE 16: BEEP i, 18: BEEP 0.16, 30: PAUSE 16: BEEP i, 15: BEEP 0.12, 27: PAUSE 16: BEEP i, 16: BEEP 0.12, 28: PAUSE 16: BEEP i, 14: BEEP j, 26: PAUSE 6: BEEP i, 14: BEEP j, 26: PAUSE 6: BEEP i, 14: BEEP j, 26: PAUSE 16: BEEP i, 13: BEEP j, 25: PAUSE 6: BEEP i, 13: BEEP j, 25: PAUSE 6: BEEP i, 13: BEEP j, 25: PAUSE 16: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 16: BEEP i, 11: BEEP j, 23: PAUSE 6: BEEP i, 16: BEEP j, 28: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 16: BEEP 0.08, 28: PAUSE 6: BEEP i, 11: BEEP j, 23: RETURN
9504 GO SUB 9505: LET j= 0.08: BEEP j, 26: GO SUB 9505: BEEP j, 26: GO SUB 9505: BEEP j, 26: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 23: GO SUB 9505: BEEP j, 28: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 28: GO SUB 9505: BEEP j, 23: RETURN
9505 BEEP 0.003, RND * 64: BEEP 0.002, RND * 64: BEEP 0.003, RND * 64: RETURN
9510 BEEP 0.425, 0: PAUSE 3: BEEP 0.21, 0: PAUSE 9: BEEP 0.0525, 0: PAUSE 4.5: BEEP 0.58, 0: PAUSE 3.75: BEEP 0.3825, 3: PAUSE 4.5: BEEP 0.0675, 2: PAUSE 4.5: BEEP 0.405, 2: PAUSE 3.75: BEEP 0.0825, 0: PAUSE 3.75: BEEP 0.4575, 0: PAUSE 1.5: BEEP 0.105,- 1: PAUSE 2.25: BEEP 0.7425, 0: RETURN
9550 PRINT "Humpty Dumpty: ""#Eh, gualdrapa! Este no es paso para zagalas, y menos sin erudici^n ni poes]a.  Si te crees tan sagaz, #prueba aresolver mi acertijo!"""''"$Te atreves? "+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;
9551 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="N" THEN PRINT CHR$ 8+"NO "''"""#Ja! #Pues ah] te quedas!""": GO TO 4999
9552 IF c$ <> "S" THEN GO TO 9551
9553 BORDER 1: PAPER 1: INK 7: CLS : PRINT CHR$ 22+CHR$ 4+CHR$ 6+CHR$ 20+CHR$ 1+" Adivina, adivinanza "+CHR$ 20+CHR$ 0;CHR$ 22+CHR$ 7+CHR$ 0+"Cuando no la miras, no la ves,"+CHR$ 6+CHR$ 6+CHR$ 6+"gu[rdate de ella, dice el saber,"+CHR$ 6+CHR$ 6+"vuela sin garras, grazna con be."+CHR$ 6+CHR$ 6+"$C^mo se llama si est[ al rev|s?": POKE 23692, 255: POKE 23658, 8: LET t$="": PRINT # 0;CHR$ 22+CHR$ 1+CHR$ 0+"Tu respuesta: "+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y= 3: LET x= 2: LET a$="": LET e$="": LET b$=d$: PRINT # 0; AT y, 0;"> ";b$;: LET p=2938: GO TO 7
9600 BORDER 0: PAPER 0: INK 0: CLS : LET z$="": POKE 23658, 8: PAPER 7: PRINT CHR$ 22+CHR$ 8+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6
9604 LET y= 13: LET x= 12: PRINT CHR$ 22+CHR$ 9+CHR$ 8+"BILLETE DE TREN"+CHR$ 22+CHR$ 10+CHR$ 6+"COMPA*IA DE AJEDREZ"; AT 13, 16;"-"+CHR$ 22+CHR$ 14+CHR$ 1+"Origen     "+CHR$ 153+" "+CHR$ 153+"   "+CHR$ 153+" "+CHR$ 153+"   Destino"
9605 PLOT 2, 109: DRAW 251, 0: DRAW 0,- 60: DRAW - 251, 0: DRAW 0, 60: INK 0: PAPER 7
9610 PRINT AT y,x;CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0+CHR$ 8;: PAUSE 0: GO TO 9610+ CODE INKEY$
9647 GO TO 9610
9690 DATA 12
9691 DATA 14
9692 DATA 18
9693 DATA 20
9694 DATA 0
9700 LET c$= INKEY$ : LET z$=z$+c$: PRINT c$;: RESTORE 9690+ LEN z$: READ x: IF x= 0 THEN GO TO 6000
9710 BEEP 0.0005, 34: GO TO 9610
9720 GO SUB 8399: PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+"   Alicia a trav|s del espejo"+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 6+CHR$ 6+"             #Hola!"+CHR$ 6+"   #Soy una aventura de texto!"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 17+CHR$ 6+CHR$ 6+CHR$ 6+"Para jugar, "+CHR$ 16+CHR$ 1+"escr]beme"+CHR$ 16+CHR$ 0+" lo que"+CHR$ 6+"quieras hacer. Soy un poco torpey #no entiendo casi nada! Pero  no te preocupes. Usa ^rdenes muysencillas en "+CHR$ 16+CHR$ 2+"infinitivo"+CHR$ 16+CHR$ 0+", como"+CHR$ 6+CHR$ 6+CHR$ 6+"> COGER OVILLO"+CHR$ 6+CHR$ 6+"> EXAMINAR CAJA."+CHR$ 6+"> DAR OVILLO A GATITO NEGRO"+CHR$ 6+CHR$ 6+CHR$ 6+"#Y no te olvider de pulsar "+CHR$ 16+CHR$ 1+"ENTER"+CHR$ 16+CHR$ 0+"para mandar la orden!"+CHR$ 6+CHR$ 6+CHR$ 6+"Si no entiendo una palabra, te  dir| cu[l es (#en seguida sabr[squ| entiendo y qu| no!)": PAUSE 0: CLS
9721 PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+"   Alicia a trav|s del espejo"+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+CHR$ 6+CHR$ 6+"Para moverte por mi mundo, usa  los puntos cardinales. $Y qu| eseso? #Pues las direcciones que  salen en los mapas! Norte, sur, este y oeste."+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+"Para abreviar, puedes usar "+CHR$ 16+CHR$ 1+"N"+CHR$ 16+CHR$ 0+", "+CHR$ 16+CHR$ 1+"S"+CHR$ 16+CHR$ 0+","+CHR$ 16+CHR$ 1+"E"+CHR$ 16+CHR$ 0+" u "+CHR$ 16+CHR$ 1+"O"+CHR$ 16+CHR$ 0+". #Vaya l]o! Bueno, no te  preocupes, te ir| diciendo qu|  salidas hay all[ donde est|s."+CHR$ 6+CHR$ 6+CHR$ 6+"> "+CHR$ 16+CHR$ 1+"M"+CHR$ 16+CHR$ 0+"IRAR"+CHR$ 6+CHR$ 6+"Describe el lugar donde est|s."+CHR$ 6+CHR$ 6+CHR$ 6+"> "+CHR$ 16+CHR$ 1+"I"+CHR$ 16+CHR$ 0+"NVENTARIO"+CHR$ 6+CHR$ 6+"Lista los objetos que llevas"+CHR$ 6+CHR$ 6+CHR$ 6+"> "+CHR$ 16+CHR$ 1+"EX"+CHR$ 16+CHR$ 0+"AMINAR algo"+CHR$ 6+CHR$ 6+"#Muy importante, exam]nalo todo!": PAUSE 0: CLS
9722 PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+"   Alicia a trav|s del espejo"+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+CHR$ 6+CHR$ 6+"Y por cierto..."+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+"  "+CHR$ 18+CHR$ 1+" #Esta aventura es dif]cil! "+CHR$ 18+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 6+"Escribe "+CHR$ 16+CHR$ 1+"PISTAS"+CHR$ 16+CHR$ 0+" si te atascas, y te dar| una pista sobre qu| hay que hacer all] donde est|s. No  abuses de las pistas, $eh?"+CHR$ 6+"#Que es trampa!"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+"Y sobre todo, recuerda:"+CHR$ 6+CHR$ 6+CHR$ 6+"A veces, hay salidas que no son obvias, y cosas a examinar que  no son evidentes. #No te rindas!"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+"  #Y divi|rtete!": PAUSE 0: CLS : GO TO 6000
9730 RESTORE 9740+l: READ i: GO SUB 8399: PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+"         Libro de pistas"+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+CHR$ 6+CHR$ 6+"Tengo ";i;" pistas para ti.": IF i> 0 THEN PRINT CHR$ 22+CHR$ 20+CHR$ 0+"Pulsa "+CHR$ 16+CHR$ 1+"P"+CHR$ 16+CHR$ 0+" para leer la siguiente  pista u otra tecla para volver."+CHR$ 22+CHR$ 4+CHR$ 0+"> ";d$;: PAUSE 0
9731 IF INKEY$ ="P" AND i> 0 THEN LET i=i- 1: READ a$: PRINT CHR$ 8+CHR$ 8+CHR$ 8;a$': IF i> 0 THEN PRINT '"> ";d$;: PAUSE 0: GO TO 9731
9732 IF i= 0 THEN PRINT CHR$ 22+CHR$ 20+CHR$ 0+"#No hay m[s pistas!"+CHR$ 6+CHR$ 6+CHR$ 6;: PAUSE 0
9733 GO TO 6000
9741 DATA 2,"Escribe "+CHR$ 16+CHR$ 1+"SALIDAS"+CHR$ 16+CHR$ 0+" o "+CHR$ 16+CHR$ 1+"X"+CHR$ 16+CHR$ 0+" para ver lassalidas disponibles.","Prueba "+CHR$ 16+CHR$ 1+"SUBIR"+CHR$ 16+CHR$ 0+" para ir por {"
9742 DATA 4,"A veces, puedes ir por sitios   que no son evidentes.","Exam]nalo todo, aunque no sean  objetos que puedas coger.","$Has examinado el espejo?","Prueba a "+CHR$ 16+CHR$ 1+"ENTRAR"+CHR$ 16+CHR$ 0
9743 DATA 2,"$Has visto tu reflejo?","Las cosas, al rev|s, se ven"+CHR$ 6+"diferentes. Prueba a traer algo interesante para examinar."
9744 DATA 4,"Letras raras... $Qu| significa?","$Y si est[n al rev|s?","$Te acuerdas de algo que sirva  para ver cosas al rev|s?","Lee el libro delante del espejo"
9748 DATA 5,"#Oh, no, un laberinto!","Parece que no te mueves, pero enrealidad s] lo haces. Lo que"+CHR$ 6+"pasa es que las localidades se  ven todas igual.","Prueba a "+CHR$ 16+CHR$ 1+"DEJAR"+CHR$ 16+CHR$ 0+" algo en el suelo para marcar cada sitio","...o sigue la pista del letrero.Recuerda: #todo es al rev|s!","Prueba a ir al "+CHR$ 16+CHR$ 1+"NORTE"+CHR$ 16+CHR$ 0+" 3 veces"
9749 DATA 4,"Flores cantarinas, #a cantar!","Son t]midas. Igual necesitan un poco de acompa&amiento.","T~ no sabes cantar, pero"+CHR$ 6+"puedes hacer m~sica igual.",CHR$ 16+CHR$ 1+"ABRIR CAJA"+CHR$ 16+CHR$ 0
9750 DATA 3,"Para que la reina roja te ayude,tendr[s que jugar al juego.","Intenta perder a prop^sito","Tendr[s que conseguir que la"+CHR$ 6+"reina tenga varias jugadas"+CHR$ 6+"ganadoras a la vez."
9757 DATA 6,"$Has examinado la estaci^n? $Y  el tren? $Y al revisor?","Necesitas un billete como sea","Ante el ni&o, "+CHR$ 16+CHR$ 1+"COGER BILLETE"+CHR$ 16+CHR$ 0,"#Est[ en blanco y no sirve! Perohay una pluma para "+CHR$ 16+CHR$ 1+"ESCRIBIR"+CHR$ 16+CHR$ 0,"Eres un pe^n y esta es la salidade un tablero de ajedrez","Prueba E2-E4"
9758 DATA 1,"Prueba a "+CHR$ 16+CHR$ 1+"ESPERAR"+CHR$ 16+CHR$ 0+", #impaciente!"
9759 DATA 3,"#Oh, no, nos caemos!","#Ag[rrate a algo! #Lo que sea!","Prueba "+CHR$ 16+CHR$ 1+"COGER BARBA"+CHR$ 16+CHR$ 0
9763 DATA 6,"#Otro laberinto!","#No te puedes referir a nada,"+CHR$ 6+"aqu] las cosas no tienen nombre!","Prueba "+CHR$ 16+CHR$ 1+"COGER TODO"+CHR$ 16+CHR$ 0+" o "+CHR$ 16+CHR$ 1+"DEJAR TODO"+CHR$ 16+CHR$ 0,CHR$ 16+CHR$ 1+"ESTE"+CHR$ 16+CHR$ 0+" siempre sale del laberinto","Deja un n~mero de objetos dife- rentes en cada sitio","La soluci^n es "+CHR$ 16+CHR$ 1+"SUBIR"+CHR$ 16+CHR$ 0+","+CHR$ 16+CHR$ 1+" O"+CHR$ 16+CHR$ 0+","+CHR$ 16+CHR$ 1+" BAJAR"+CHR$ 16+CHR$ 0
9764 DATA 0
9765 DATA 3,"$Cogiste el objeto que hab]a en el laberinto del bosque?","Uno de los hermanos podr]a darleuso, si le interesa",CHR$ 16+CHR$ 1+"DAR SONAJERO A TARARAN"+CHR$ 16+CHR$ 0+CHR$ 6+"#y a esperar!"
9769 DATA 5,"#Un gafotas de los que no se"+CHR$ 6+"despegan de sus libros! Para"+CHR$ 6+"continuar, tendr[s que resolver su acertijo.","Es f[cil si has le]do el libro. Si no lo hiciste, falla tres ve-ces y tendr[s otra oportunidad.","La soluci^n es el nombre del ave","#Pero al rev|s!","La soluci^n es "+CHR$ 16+CHR$ 1+"BUJBUJ"
9770 DATA 0
9772 DATA 5,"Hay un solo pastel a repartir y cada noble exige el trozo exacto","Reparte primero y corta despu|s","$Qu| pasa si cortas 1/5 de un"+CHR$ 6+"pastel, 2/5 de lo que queda, 3/5de lo que quede luego, y as]?","Si lo haces bien, el primer cor-te no es el m[s grande: al rey, le toca el trozo mediano","De m[s grande a menos: reina,"+CHR$ 6+"alfil, rey, caballo y torre"
9773 DATA 3,"#Es el final!","Recuerda que eres un pe^n..."+CHR$ 6+"$o ya no?","Prueba a "+CHR$ 16+CHR$ 1+"COMER REINA"+CHR$ 16+CHR$ 0
9799 DATA 0
9800 PRINT '"Versi^n ";"1.2 (ZX-V)": GO TO 4999
9829 REM La fuente (96 caracteres, en 64600; CHARS 64344) y los 21 UDG (en 65368)
9830 DATA 0,0,0,0,0,0,0,0,24,24,24,24,24,0,24,0
9831 DATA 108,108,0,0,0,0,0,0,0,24,0,24,24,24,24,24
9832 DATA 0,24,0,24,48,96,99,62,198,206,28,56,112,230,198,0
9833 DATA 124,0,220,230,198,198,198,0,24,24,0,0,0,0,0,0
9834 DATA 12,24,48,48,48,24,12,0,48,24,12,12,12,24,48,0
9835 DATA 124,0,230,246,222,206,198,0,0,24,24,126,24,24,0,0
9836 DATA 0,0,0,0,0,0,24,48,0,0,0,254,0,0,0,0
9837 DATA 0,0,0,0,0,0,24,0,2,6,12,24,48,96,64,0
9838 DATA 56,108,206,214,230,108,56,0,24,56,24,24,24,24,24,0
9839 DATA 124,198,6,28,112,192,254,0,254,6,12,28,6,198,124,0
9840 DATA 12,24,48,108,204,254,12,0,254,192,252,6,6,198,124,0
9841 DATA 60,96,192,252,198,198,124,0,254,6,12,24,48,96,192,0
9842 DATA 124,198,198,124,198,198,124,0,124,198,198,126,6,12,120,0
9843 DATA 0,0,24,0,0,0,24,0,0,0,24,0,0,0,24,48
9844 DATA 14,30,62,126,62,30,14,0,0,0,126,0,126,0,0,0
9845 DATA 112,120,124,126,124,120,112,0,124,198,6,12,24,0,24,0
9846 DATA 204,204,51,51,204,204,51,51,56,108,198,198,254,198,198,0
9847 DATA 252,198,198,252,198,198,252,0,60,102,192,192,192,102,60,0
9848 DATA 248,204,198,198,198,204,248,0,254,192,192,252,192,192,254,0
9849 DATA 254,192,192,252,192,192,192,0,60,102,192,206,198,102,62,0
9850 DATA 198,198,198,254,198,198,198,0,126,24,24,24,24,24,126,0
9851 DATA 6,6,6,6,6,198,124,0,198,204,216,240,216,204,198,0
9852 DATA 192,192,192,192,192,192,254,0,198,238,254,214,198,198,198,0
9853 DATA 198,230,246,222,206,198,198,0,56,108,198,198,198,108,56,0
9854 DATA 252,198,198,252,192,192,192,0,56,108,198,198,202,108,54,0
9855 DATA 252,198,198,252,216,204,198,0,124,198,192,124,6,198,124,0
9856 DATA 126,24,24,24,24,24,24,0,198,198,198,198,198,198,124,0
9857 DATA 198,198,198,108,108,56,16,0,198,198,198,214,254,238,68,0
9858 DATA 198,198,108,56,108,198,198,0,102,102,102,60,24,24,24,0
9859 DATA 254,12,24,48,96,192,254,0,12,24,124,6,126,198,126,0
9860 DATA 198,0,198,198,198,206,118,0,12,24,0,56,24,24,60,0
9861 DATA 12,24,124,198,198,198,124,0,0,0,0,0,0,0,0,255
9862 DATA 60,102,96,248,96,96,254,0,0,0,124,6,126,198,126,0
9863 DATA 192,192,220,230,198,198,252,0,0,0,124,198,192,198,124,0
9864 DATA 6,6,118,206,198,198,126,0,0,0,124,198,254,192,126,0
9865 DATA 30,48,48,252,48,48,48,0,0,0,126,198,198,126,6,124
9866 DATA 192,192,220,230,198,198,198,0,24,0,56,24,24,24,60,0
9867 DATA 6,0,6,6,6,6,102,60,192,192,198,220,240,220,198,0
9868 DATA 112,48,48,48,48,48,30,0,0,0,236,254,214,214,214,0
9869 DATA 0,0,220,230,198,198,198,0,0,0,124,198,198,198,124,0
9870 DATA 0,0,220,230,198,252,192,192,0,0,118,206,198,126,6,6
9871 DATA 0,0,220,230,192,192,192,0,0,0,126,192,124,6,252,0
9872 DATA 48,48,252,48,48,48,30,0,0,0,198,198,198,206,118,0
9873 DATA 0,0,198,198,108,56,16,0,0,0,198,214,214,124,40,0
9874 DATA 0,0,198,108,56,108,198,0,0,0,198,198,108,56,48,96
9875 DATA 0,0,254,12,56,96,254,0,24,60,126,24,24,24,24,0
9876 DATA 12,24,124,198,254,192,126,0,24,24,24,24,126,60,24,0
9877 DATA 12,24,198,198,198,206,118,0,60,66,157,177,177,157,66,60
9878 DATA 60,90,173,211,173,90,63,0,63,67,255,141,139,143,254,0
9879 DATA 8,28,62,24,60,125,126,0,8,20,38,24,36,69,126,0
9880 DATA 127,161,161,161,161,161,254,0,6,9,9,30,56,112,96,0
9881 DATA 0,254,129,129,129,255,0,0,56,100,90,71,65,65,57,7
9882 DATA 0,130,170,254,254,170,254,0,0,255,0,0,0,0,0,0
9883 DATA 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
9884 DATA 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
9885 DATA 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
9886 DATA 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
9887 DATA 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
9888 DATA 0,0,0,0,0,0,0,0
9900 BORDER 0: PAPER 0: INK 7: BRIGHT 0: CLS : LOAD "alicia" SCREEN$: INK 6: BRIGHT 1
9901 FOR i=1 TO 19: LET a$=STR$ i: IF i<10 THEN LET a$="0"+a$
9902 LOAD "alicia"+a$ GRAPHICS: NEXT i
9905 RESTORE 9830: FOR a=64600 TO 65367: READ n: POKE a,n: NEXT a: FOR a=65368 TO 65535: READ n: POKE a,n: NEXT a
9906 POKE 23606,88: POKE 23607,251: BRIGHT 0: PAUSE 250
9910 DIM n$( 45, 17): DIM o$( 45): DIM f$( 35): DIM p$( 45): DIM q$( 45): LET a$="": LET a= 0: LET i= 0: LET j= 0: LET b$="": LET d$=CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0
9950 DIM f( 20): LET z$="": LET l= 1: LET p= 368
9951 LET f$="1AB3C   TU      ]EFD 4  HO    M<V"
9952 LET p$="2@     789:;   ?S   YZ G IJKL             X[\"
9953 LET o$="114F  PPPPPP  11235DBCIIOOOOO J   29:Q ABCAAA"
9954 LET q$=" 1    89:;<   @2      H JKLM      A    [EF\] "
9995 LET j$="": GO TO 6000
9999 POKE 23606, 0: POKE 23607, 60
