1 GO TO 9900
2 REM Alice Through the Looking Glass (Alicia a traves del espejo). Author: Jose Luis Cebrian Pague (c) 2025, program, pictures and English translation. MIT licence (LICENSE)
3 REM ZX-V BASIC port with the author's permission (README), the English version of alicia.bas: the same program with the author's translation (original/en.lang)
4 REM Editor: GO TO CODE c$ jumps to the line of each key: 5 waits, 6 Backspace, 7 no key, 8 and 9 arrows, 10 and 11 the previous order, 13 Enter, 32 to 91 letters. It starts at 9900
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
270 POKE 23692,255: POKE 23658,8: LET t$="": PRINT #0;x$;CHR$ 22+CHR$ 1+CHR$ 0+"What will you do, Alice?"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y=3: LET x=2: LET a$="": LET e$="": LET b$=d$: PRINT #0; AT y,0;"> ";b$;: GO TO 7
280 IF a$ <> "" THEN LET e$=a$( LEN a$)+e$: LET a$=a$( TO LEN a$-1): LET b$=d$+e$: LET x=x-1: PRINT #0; AT y,x;b$: GO TO 5
285 GO TO 5
290 IF e$ <> "" THEN LET a$=a$+e$(1): LET e$=e$(2 TO ): LET b$=d$+e$: LET x=x+1: PRINT #0; AT y,x-1;a$( LEN a$);b$: GO TO 5
295 GO TO 5
300 IF a$=" " THEN PRINT #0; AT y,x;b$: LET a$="": GO TO 5
310 LET j$=a$+e$: LET a$=j$+" ": LET a=1: PRINT #0; AT 1,0,,'',,: GO TO p+ CODE a$
320 LET b$=a$+e$: LET a$=j$: LET j$=b$: LET e$="": LET b$=d$: PRINT #0; AT y,2;a$;b$;CHR$ 23+CHR$ 31+CHR$ 0: LET x=2+ LEN (a$): GO TO 5
340 LET a= CODE f$(i)-48: IF a<1 OR a >= 35 THEN PRINT "   NOTHING": GO TO 344
341 IF f(3) THEN RESTORE 348: GO TO 346
342 RESTORE 7000+a: READ a$,b$: LET n$(a)=a$: PRINT " ";b$;a$: LET a= CODE p$(a)-48: IF a >= 1 AND a<35 THEN GO TO 342
344 IF a<1 THEN RETURN
345 RESTORE 7000+a: READ n$(a): LET a= CODE p$(a)-48: GO TO 344
346 READ a$: LET a= CODE p$(a)-48: IF a >= 1 AND a<35 THEN GO TO 346
347 PRINT "   ";a$;"..."''"You could not say quite what!";: RETURN
348 DATA "ONE","TWO","THREE","FOUR","FIVE","SIX"
350 RESTORE 8100+l: READ a$: LET a=0: LET b$="NSEW{}  ": PRINT "Visible exits: ";: FOR i=1 TO 6: IF a$(i) >= "0" THEN PRINT b$(i);" ";: LET a=a+1
351 NEXT i: IF a=0 THEN PRINT "NONE";
352 PRINT : RETURN
360 LET i= CODE f$(i)-48: IF i <= 0 OR a>17 THEN RETURN
361 GO SUB 365: IF m THEN LET b=b+1: LET c=i
362 LET i= CODE p$(i)-48: IF i>0 THEN GO TO 361
363 RETURN
365 LET m=0: FOR k=1 TO 18-a: IF n$(i,k TO k+a-1)=a$ THEN IF k=1 THEN LET m=1
366 IF n$(i,k TO k+a-1)=a$ THEN IF k>1 THEN IF n$(i,k-1)=" " THEN LET m=1
367 NEXT k: RETURN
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
460 LET k=1
461 IF a$(k) <> " " THEN LET k=k+1: GO TO 461
462 LET w$=a$( TO k-1): IF w$="X" THEN LET b$="EXITS]": LET c=6110: GO TO 266
463 RESTORE 470
464 READ b$,c,d: IF b$="" THEN GO TO 267
465 IF LEN b$<k-1 THEN GO TO 464
466 IF b$( TO k-1) <> w$ THEN GO TO 464
467 LET b$=b$+"]": GO TO 260
470 DATA "NORTH",6210,0,"SOUTH",6220,0,"EAST",6230,0,"WEST",6240,0
471 DATA "UP",6250,0,"DOWN",6260,0,"LOOK",6000,0,"INVENTORY",6100,0
472 DATA "EXAMINE",2000,6500,"EXIT",6280,0,"EXITS",6110,0,"ENTER",6270,0
473 DATA "EAT",2000,6750,"TAKE",2100,6300,"GIVE",2200,6600,"GET",2100,6300
474 DATA "DROP",2100,6400,"READ",2000,6500,"WAIT",6130,0,"WRITE",5900,0
475 DATA "OPEN",2000,6140,"CLOSE",2000,6150,"CLIMB",6250,0,"CROSS",6270,0
476 DATA "THROUGH",6270,0,"LEAVE",6280,0,"MOVE",2000,6800,"FOLLOW",2300,6700
477 DATA "FILL",5900,0,"FALL",6260,0,"SHOW",2200,6600,"OFFER",2200,6600
478 DATA "HELP",9720,0,"HINTS",9730,0,"STATUS",9800,0,"QUIT",6120,0
479 DATA "",0,0
2000 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 OR f( 3) THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"What?": GO TO 6800
2010 LET a$=a$( TO a): LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "Which one?": GO TO 6810
2015 IF b> 0 THEN GO TO 2030
2016 GO SUB 2080: IF m THEN LET a= LEN a$: GO TO 2010
2017 FOR i= 2 TO LEN a$- 1: IF a$(i)=" " THEN LET a$=a$( 1 TO i- 1): LET a=i- 1: GO TO 2010
2018 NEXT i
2019 IF d=6500 THEN GO TO 7400
2020 PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
2030 RESTORE 7000+c: READ b$: PRINT x$;" ";b$: LET i=c: GO TO d
2080 LET m=0: RESTORE 2090
2081 READ v$,w$: IF v$="" THEN RETURN
2082 IF LEN a$< LEN v$ THEN GO TO 2081
2083 FOR k=1 TO LEN a$- LEN v$+1: IF a$(k TO k+ LEN v$-1)=v$ THEN IF k=1 OR a$(k-1)=" " THEN IF k+ LEN v$> LEN a$ THEN GO TO 2086
2084 IF a$(k TO k+ LEN v$-1)=v$ THEN IF k=1 OR a$(k-1)=" " THEN IF k+ LEN v$ <= LEN a$ THEN IF a$(k+ LEN v$)=" " THEN GO TO 2086
2085 NEXT k: GO TO 2081
2086 LET a$=a$( TO k-1)+w$+a$(k+ LEN v$ TO ): LET m=1: RETURN
2090 DATA "CAT","KITTY","KITTEN","KITTY","GLASS","MIRROR","CHILD","BOY","KID","BOY","CONDUCTOR","INSPECTOR","MAN","INSPECTOR","BLOOMS","FLOWERS","ROOK","TOWER","",""
2100 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"What?": GO TO 6800
2105 IF a$="ALL " THEN PRINT x$;" ALL": GO TO d+ 20
2106 IF f( 3) THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"What?": GO TO 6800
2110 LET a$=a$( TO a): LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "Which one?": GO TO 6810
2120 IF b= 0 THEN LET t$="You can't do that.": GO TO 7400
2130 RESTORE 7000+c: READ b$: PRINT x$;" ";b$: LET i=c: GO TO d
2200 LET a$=a$(a+ 1 TO ): LET a= 1: IF LEN (a$) <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"What?": GO TO 6800
2201 IF a$(a) <> " " THEN LET a=a+ 1: GO TO 2201
2202 LET a=a+ 1: IF LEN a$<a+ 3 THEN LET e$="": LET a=a- 2: LET a$=a$( TO a): GO TO 2210
2203 IF a$(a TO a+ 2) <> "TO " THEN GO TO 2201
2204 LET e$=a$(a+ 3 TO ): LET a=a- 2: LET a$=a$( TO a): IF e$( 1)=" " THEN LET e$=e$( 2 TO )
2210 LET b= 0: LET c= 0: LET i= 35: GO SUB 360: LET i=l: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "Which one?": GO TO 6810
2215 IF b= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
2216 RESTORE 7000+c: READ b$: PRINT x$;" ";b$;" TO";: LET j=c
2220 LET a$=e$: LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"?"+CHR$ 20+CHR$ 0: PRINT "To who?": GO TO 2250
2240 GO TO 2110
2250 PRINT "Try ""GIVE object TO person""": GO TO 6810
2300 LET i=l: IF l= 1 AND CODE F$( 2)< 60 THEN LET i= 2
2305 LET a$=a$(a+ 1 TO ): LET a= LEN (a$)- 1: IF a <= 0 THEN PRINT x$;" "+CHR$ 20+CHR$ 1+"What?": GO TO 6800
2310 LET a$=a$( TO a): LET b= 0: LET c= 0: GO SUB 360: IF b> 1 THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?"+CHR$ 20+CHR$ 0: PRINT "Which one?": GO TO 6810
2320 GO TO 2120
3200 LET p= 368: IF a$="BUJBUJ " THEN GO SUB 6080: PRINT "Humpty Dumpty: ""What? But that"+CHR$ 23+CHR$ 0+CHR$ 0+"is the right answer, and only I"+CHR$ 23+CHR$ 0+CHR$ 0+"could have known it!""": BEEP 0.05, 10: BEEP 0.15, 15: BEEP 0.05, 10: BEEP 0.25, 15: PAUSE 0: PRINT '"Grief-stricken, the egg man"+CHR$ 23+CHR$ 0+CHR$ 0+"shakes and laments, with such"+CHR$ 23+CHR$ 0+CHR$ 0+"ill luck that he falls off the"+CHR$ 23+CHR$ 0+CHR$ 0+"wall!": FOR i= 10 TO 0 STEP - 0.5: BEEP 0.005,i: NEXT i: PAUSE 0: POKE 23692, 255: PRINT '"His cries are so loud that"+CHR$ 23+CHR$ 0+CHR$ 0+"presently the red army arrives,"+CHR$ 23+CHR$ 0+CHR$ 0+"but not all of you together can"+CHR$ 23+CHR$ 0+CHR$ 0+"put him together again. Taking"+CHR$ 23+CHR$ 0+CHR$ 0+"advantage of the confusion you"+CHR$ 23+CHR$ 0+CHR$ 0+"slip away and press on towards"+CHR$ 23+CHR$ 0+CHR$ 0+"the Red Zone.": PAUSE 0: LET l= 30: GO TO 6000
3201 GO SUB 6010: PRINT '"Humpty Dumpty: ""Ha, you failed!""": FOR i= 10 TO 0 STEP - 0.5: BEEP 0.005,i: NEXT i: LET f( 9)=f( 9)+ 1: IF f( 9)> 2 THEN PAUSE 0: PRINT '"Humpty Dumpty: ""You know"+CHR$ 23+CHR$ 0+CHR$ 0+"nothing!""": PAUSE 0: PRINT '"The egg man grows angry and, in"+CHR$ 23+CHR$ 0+CHR$ 0+"a tantrum, draws a wizard's wandfrom under his clothes, waves itseveral times and...": LET l= 1: LET i= 3: LET j= 4: GO SUB 370: LET i= 2: LET j= 9: GO SUB 370: PAUSE 0: GO SUB 6080: PRINT '"Oh, no!"+CHR$ 6+CHR$ 6+"You are back in your own world!": PAUSE 0: GO TO 6000
3202 GO TO 270
3999 POKE 23692,255: POKE 23658,8: SPEED 0: POKE 23560,11: LET t$="": PRINT #0;x$;CHR$ 22+CHR$ 1+CHR$ 0+"What will you do, Alice?"+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y=3: LET x=2: LET a$="": LET e$="": LET b$=d$: PRINT #0; AT y,0;"> ";b$;: GO TO 4000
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
5033 IF f(1)=2 THEN IF o$(13) <> "S" THEN LET i=13: LET j=35: GO SUB 370: PRINT '"All at once, you feel a sort of"+CHR$ 23+CHR$ 0+CHR$ 0+"tickling and a weight upon your"+CHR$ 23+CHR$ 0+CHR$ 0+"head."
5034 IF f(1) <> 2 THEN IF RND >0.2 THEN RESTORE 5035+ INT ( RND *3): READ a$: PAUSE 10: PRINT 'a$
5035 DATA "The queen stamps her feet,"+CHR$ 23+CHR$ 0+CHR$ 0+"angry. ""It is your fault, it is"+CHR$ 23+CHR$ 0+CHR$ 0+"your fault!"""
5036 DATA "The queen says: ""A white pawn,"+CHR$ 23+CHR$ 0+CHR$ 0+"on the final square!"""
5037 DATA "The queen says: ""How dare you?"+CHR$ 23+CHR$ 0+CHR$ 0+"Now you shall see!"""
5101 GO TO 270
5102 PRINT '"""All aboard!""": GO TO 270
5103 IF o$(6)=" " THEN PRINT '"A boy tries to board the train."+CHR$ 23+CHR$ 0+CHR$ 0+"""Hold there, boy!"", the"+CHR$ 23+CHR$ 0+CHR$ 0+"inspector tells him on seeing"+CHR$ 23+CHR$ 0+CHR$ 0+"his ticket. ""That ticket is"+CHR$ 23+CHR$ 0+CHR$ 0+"false!"". The boy bursts into"+CHR$ 23+CHR$ 0+CHR$ 0+"tears, grief-stricken.": PAUSE 0: PRINT '"""No exceptions!""": LET i=6: LET j=l: GO SUB 370: LET i=30: GO SUB 370: GO TO 270
5104 LET f(1)=2: GO TO 270
5110 PRINT '"A cheerful whistle is heard.": GO TO 270
5111 PRINT '"The train seems to gather speed.": GO TO 270
5112 PRINT '"The train lurches a great deal.": GO TO 270
5119 PRINT '"Something is wrong, the train isgoing off the rails! Everything"+CHR$ 23+CHR$ 0+CHR$ 0+"is spinning!": PAUSE 0: PRINT '"All at once, you and the goat"+CHR$ 23+CHR$ 0+CHR$ 0+"are flung out of the window!": PAUSE 0: LET l=19: GO TO 6000
5121 GO TO 270
5122 PRINT '"Tweedledee: ""He must be woken!"""+CHR$ 23+CHR$ 0+CHR$ 0+"Tweedledum: ""No, let him sleep!""": GO TO 270
5123 PRINT '"The argument grows heated.": GO TO 270
5124 PRINT '"The brothers set about slapping"+CHR$ 23+CHR$ 0+CHR$ 0+"each other in fine style, blows"+CHR$ 23+CHR$ 0+CHR$ 0+"flying left and right.": IF f(4)=1 THEN GO TO 5127
5125 GO TO 270
5126 LET f(1)=2: GO TO 5122
5127 PAUSE 0: PRINT '"The rattle, in all the whirling,makes a fearful din.": PAUSE 0: PRINT '"All at once, a monstrous crow"+CHR$ 23+CHR$ 0+CHR$ 0+"comes out from among the trees!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Everybody run!": PAUSE 0: PRINT '"The crow catches you in its"+CHR$ 23+CHR$ 0+CHR$ 0+"beak, and carries you off"+CHR$ 23+CHR$ 0+CHR$ 0+"flying!": PAUSE 0: PRINT '"Shortly, something in your"+CHR$ 23+CHR$ 0+CHR$ 0+"clothes tears and you fall in"+CHR$ 23+CHR$ 0+CHR$ 0+"another part of the wood. How ithurts!": PAUSE 0: LET i=8: GO SUB 380: LET l=26: GO TO 6000
5132 GO TO 270
5139 IF f(5)<4000 THEN PRINT '"""Pudding, pudding!"", cry the"+CHR$ 23+CHR$ 0+CHR$ 0+"pieces. ""We want the pudding!"""';
5140 GO TO 270
5200 PRINT '"The Red Queen says: ""But what"+CHR$ 23+CHR$ 0+CHR$ 0+"are you doing here, little"+CHR$ 23+CHR$ 0+CHR$ 0+"mouse? The game is about to"+CHR$ 23+CHR$ 0+CHR$ 0+"begin! You pawns ought to be on"+CHR$ 23+CHR$ 0+CHR$ 0+"your starting square already"".": PAUSE 0: POKE 23692, 255: PRINT '"""I shall take you, if you like."+CHR$ 23+CHR$ 0+CHR$ 0+"But first you must prove"+CHR$ 23+CHR$ 0+CHR$ 0+"yourself worthy by facing me in"+CHR$ 23+CHR$ 0+CHR$ 0+"a game of wits... and I warn"+CHR$ 23+CHR$ 0+CHR$ 0+"you: I always win!""": LET t$="Do you wish to play?": PAUSE 0: RANDOMIZE PEEK 23672+ 256* PEEK 23673
5201 PRINT 't$;" "+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;: LET t$="Another game?"
5202 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="N" THEN PRINT CHR$ 8+"NO "''"""Well then, it is your loss!"""+CHR$ 23+CHR$ 0+CHR$ 0+"The queen sweeps off the way shecame, very grand about it.": PAUSE 0: LET l= 9: GO TO 6000
5203 IF c$ <> "Y" THEN GO TO 5202
5204 PRINT CHR$ 8+"YES"''"""Let the game begin!""": PAUSE 0: GO SUB 9100: IF x <> 2 THEN PRINT '"""What? It cannot be, for I"+CHR$ 23+CHR$ 0+CHR$ 0+"always win! That game does not"+CHR$ 23+CHR$ 0+CHR$ 0+"count, let us have another!""": PAUSE 0: GO TO 5201
5205 PRINT '"""Ha, ha, ha! I told you so, I"+CHR$ 23+CHR$ 0+CHR$ 0+"always win! Come along to the"+CHR$ 23+CHR$ 0+CHR$ 0+"board, it grows late"".": PAUSE 0: LET l= 17: LET f( 1)= 0: GO SUB 6080: PRINT "With all her leisure, the queen"+CHR$ 23+CHR$ 0+CHR$ 0+"takes you to a station, within"+CHR$ 23+CHR$ 0+CHR$ 0+"the board's own country. ""Yours"+CHR$ 23+CHR$ 0+CHR$ 0+"is the second rank, with the"+CHR$ 23+CHR$ 0+CHR$ 0+"other pawns. I am off to my sideof the board, for the game"+CHR$ 23+CHR$ 0+CHR$ 0+"begins!"""+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"And with that she departs with"+CHR$ 23+CHR$ 0+CHR$ 0+"her retinue, very grand about"+CHR$ 23+CHR$ 0+CHR$ 0+"it.": PAUSE 0: GO TO 6000
5900 PRINT : IF l= 17 AND o$( 30) <> "A" AND o$( 6) <> " " AND f( 2)= 0 THEN PRINT "Very well, let us hope it does  not show...": PAUSE 0: GO TO 9600
5910 GO TO 6800
6000 GO SUB 6010: GO TO 4999
6010 IF l= 9 THEN LET i= 9: GO SUB 380
6011 IF l= 3 THEN LET i= 3: GO SUB 380
6020 GO SUB 6080: RESTORE 8000+l: READ a$: PRINT a$'': GO SUB 350
6040 LET i=l: PRINT '"You see:": GO SUB 340
6060 POKE 23692, 255: RETURN
6080 CLS : LET a= 0: GO SUB l+8300: GO SUB l+8200
6082 PRINT CHR$ 22+CHR$ 9+CHR$ 0;: RETURN
6100 PRINT '"You are carrying:": LET i= 35: GO SUB 340: GO TO 4999
6110 PRINT : GO SUB 350: GO TO 4999
6115 PRINT "You gobble up the Red Queen in"+CHR$ 23+CHR$ 0+CHR$ 0+"one bite. How outrageous!": PAUSE 0: PRINT '"The whole world of the board"+CHR$ 23+CHR$ 0+CHR$ 0+"must have heard, for there is a"+CHR$ 23+CHR$ 0+CHR$ 0+"great commotion. The reds have"+CHR$ 23+CHR$ 0+CHR$ 0+"surrendered, it seems!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Somewhere, the white king awakesand...": PAUSE 0: LET l= 1: GO SUB 6080: PRINT "It has all been a dream!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"But at least, this time, it was"+CHR$ 23+CHR$ 0+CHR$ 0+"not yours!": GO SUB 6125: PRINT '"Do you wish to play again? ";d$'
6116 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="Y" THEN CLS : GO TO 9950
6117 NEW
6120 GO SUB 6125: PRINT '"You're going to restart the"+CHR$ 23+CHR$ 0+CHR$ 0+"game!"+CHR$ 23+CHR$ 0+CHR$ 0+"Are you sure?"+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;
6121 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="Y" THEN CLS : GO TO 9950
6122 IF c$="N" THEN PRINT CHR$ 8+"NO"'"Phew, what a fright!": GO TO 5000
6123 GO TO 6121
6125 PRINT '"After ";f( 8);" turns you have solved"+CHR$ 6+"";f( 7);"% of the adventure.": RETURN
6130 PRINT '"And so the time goes by...": GO TO 4999
6140 IF i= 2 THEN GO TO 6146
6145 LET t$="You can't open that.": GO TO 6800
6146 PRINT "OK.": GO SUB 9500: IF l= 9 THEN LET i= 0: GO SUB 380: PRINT '"The flowers open, and begin to"+CHR$ 23+CHR$ 0+CHR$ 0+"sing... and not at all badly!": GO SUB 9504: IF f( 9)> 1 THEN LET f( 9)= 0: PRINT '"Presently a white pawn appears,"+CHR$ 23+CHR$ 0+CHR$ 0+"drawn by the uproar. ""Well"+CHR$ 23+CHR$ 0+CHR$ 0+"now!"", it says, ""what are you"+CHR$ 23+CHR$ 0+CHR$ 0+"doing here? The game is nearly"+CHR$ 23+CHR$ 0+CHR$ 0+"over!""": PAUSE 0: PRINT '"Swiftly the pawn takes you back"+CHR$ 23+CHR$ 0+CHR$ 0+"to the board, where you must"+CHR$ 23+CHR$ 0+CHR$ 0+"retrace your steps, once again!": PAUSE 0: LET l= 29: GO TO 6000
6148 IF l= 9 THEN PRINT '"They make such an uproar that"+CHR$ 23+CHR$ 0+CHR$ 0+"presently the Red Queen appears,with all her retinue and a very"+CHR$ 23+CHR$ 0+CHR$ 0+"sour face!": PAUSE 0: LET l= 10: LET f( 1)= 0: GO SUB 6010: GO TO 4999
6149 GO TO 5000+l
6159 LET t$="You can't close that.": GO TO 6800
6210 LET d= 1: GO TO 6290
6220 LET d= 2: GO TO 6290
6230 LET d= 3: GO TO 6290
6240 LET d= 4: GO TO 6290
6250 LET d= 5: GO TO 6290
6260 LET d= 6: IF l= 1 THEN PRINT '"You bear no intention to go back yet.": GO TO 6810
6265 GO TO 6290
6270 LET d= 7: GO TO 6290
6280 LET d= 8
6290 RESTORE 8100+l: READ a$: PRINT : IF a$(d)<"0" THEN PRINT "You can't go that way.": GO TO 6810
6291 LET l= CODE a$(d)- 48
6292 IF l= 35 THEN LET l= 19: PRINT "You are doing it already!": GO TO 4999
6293 IF l= 18 AND f( 2)= 0 THEN PRINT """Tickets, please!""": LET l= 17: LET f( 1)= 3: GO TO 6810
6294 IF l= 18 THEN PRINT "Just in time! The train whistlesagain and starts off briskly, soyou hurry to find a seat.": LET i= 7: GO SUB 380: PAUSE 0
6295 IF l= 25 THEN IF d= 7 THEN PRINT "Tweedledum: ""Here, do not go in"+CHR$ 23+CHR$ 0+CHR$ 0+"there! The King is sleeping and"+CHR$ 23+CHR$ 0+CHR$ 0+"if he wakes, it is all over!"""': PAUSE 0: LET f( 1)= 1: GO TO 6810
6296 IF l= 29 THEN GO TO 9550
6297 IF l= 33 AND f( 5) <> 5142 THEN PRINT "The doors are shut. No one"+CHR$ 23+CHR$ 0+CHR$ 0+"leaves here until the puddings"+CHR$ 23+CHR$ 0+CHR$ 0+"are done, it seems.": LET l= 31: GO TO 4999
6298 LET f( 3)=l >= 21 AND l <= 23
6299 LET f( 1)= 0: GO TO 6000
6300 IF CODE o$(i) <> 48+l THEN PRINT "You don't see that.": GO TO 6800
6310 LET d=6800: LET j= 35: GO SUB 6350: GO TO d
6320 LET d= 269: LET i= CODE f$(l)- 48: LET j= 35: IF i< 0 OR i >= 15 THEN PRINT "You see nothing useful.": GO TO 6800
6340 LET k= CODE p$(i)- 48: IF i< 15 THEN RESTORE 7000+i: READ a$: GO SUB 6348
6342 LET i=k: IF i< 1 THEN GO TO 4999
6345 GO TO 6340
6348 IF f( 3) THEN PRINT CHR$ 20+CHR$ 1+"...?"+CHR$ 20+CHR$ 0+": ";: GO TO 6350
6349 PRINT a$;": ";
6350 IF i >= 15 AND i <= 16 THEN PRINT "It's hard to catch!": RETURN
6355 IF i= 42 THEN LET i= 5: GO SUB 380: PRINT "You catch hold of the beard! Themass of hair spreads like a"+CHR$ 23+CHR$ 0+CHR$ 0+"canvas and sets you gliding."+CHR$ 23+CHR$ 0+CHR$ 0+"After a gentle descent, you let"+CHR$ 23+CHR$ 0+CHR$ 0+"go.": PAUSE 0: LET l= 20: GO TO 6000
6360 IF i >= 15 THEN RETURN
6390 PRINT "OK.": GO SUB 370
6395 IF i= 6 AND o$( 30)="A" THEN LET i= 6: GO SUB 380: PRINT "The boy goes away, crying.": LET i= 30: LET j= 34: GO SUB 370
6399 LET d=4999: RETURN
6400 IF o$(i) <> "S" THEN PRINT "You do not have it.": GO TO 6800
6410 LET j=l: GO SUB 370: PRINT "OK.": GO TO 4999
6420 IF f$( 35)=" " THEN PRINT "You are carrying nothing.": GO TO 6800
6430 LET i= CODE f$( 35)- 48: LET j=l
6440 LET k= CODE p$(i)- 48: GO SUB 370
6441 IF f( 3) THEN PRINT CHR$ 20+CHR$ 1+"...?"+CHR$ 20+CHR$ 0+": OK.": GO TO 6443
6442 RESTORE 7000+i: READ a$,b$: PRINT b$;a$;": OK."
6443 LET i=k: IF i< 1 THEN GO TO 4999
6445 GO TO 6440
6500 GO TO 6500+i
6502 GO TO 6550
6503 IF l= 2 OR l= 3 THEN GO TO 6580
6505 GO TO 6550
6506 IF o$( 30)="A" THEN PRINT "That flimsy boy has it.": GO TO 4999
6534 GO TO 6550
6535 PRINT "The world beyond beckons looks"+CHR$ 23+CHR$ 0+CHR$ 0+"weird! Everything is"+CHR$ 23+CHR$ 0+CHR$ 0+"topsy-turvy!": GO SUB 6590: GO TO 4999
6550 RESTORE 7200+i: LET k$="You see nothing special.": READ k$: PRINT k$
6551 IF i= 17 OR i= 18 THEN GO SUB 6590
6552 IF i= 6 THEN GO SUB 6570
6553 IF i= 12 THEN RESTORE 7298: READ k$: PRINT k$
6559 GO TO 4999
6570 IF z$="" THEN PRINT "Why! The part where the route"+CHR$ 23+CHR$ 0+CHR$ 0+"goes is blank."
6579 RETURN
6580 PRINT "Why! In the glass the book is"+CHR$ 23+CHR$ 0+CHR$ 0+"the other way round and can be"+CHR$ 23+CHR$ 0+CHR$ 0+"read!": PAUSE 0: PAPER 1: INK 7: BORDER 1: CLS : PRINT "          JABBERWOCKY"'''"Irradianting the day was, when"+CHR$ 23+CHR$ 0+CHR$ 0+"the flomsy fumbuses troled and"+CHR$ 23+CHR$ 0+CHR$ 0+"trilled up the fall."''"Sourly were the borogoves, as"+CHR$ 23+CHR$ 0+CHR$ 0+"the liddles louded."''"Beware of the Jabberwock, son!"+CHR$ 23+CHR$ 0+CHR$ 0+"Of its snarling claws and"+CHR$ 23+CHR$ 0+CHR$ 0+"grating jaws!"''"Beware of the Jubjub bird and"+CHR$ 23+CHR$ 0+CHR$ 0+"avoid the Bandersnatch, little"+CHR$ 23+CHR$ 0+CHR$ 0+"one!"''"Once you return the Cheshire catwill tell you... that it was alla dream."
6586 LET i= 2: GO SUB 380: PAUSE 0: GO TO 6000
6590 IF o$( 3)="S" THEN PRINT "The girl on the other side of"+CHR$ 23+CHR$ 0+CHR$ 0+"the glass holds a book in her"+CHR$ 23+CHR$ 0+CHR$ 0+"hands.": RETURN
6591 IF f$( 35) <> " " THEN PRINT "The girl on the other side of"+CHR$ 23+CHR$ 0+CHR$ 0+"the glass has her hands full.": RETURN
6592 PRINT "The girl on the other side of"+CHR$ 23+CHR$ 0+CHR$ 0+"the glass holds nothing in her"+CHR$ 23+CHR$ 0+CHR$ 0+"hands.": RETURN
6600 IF j= 1 AND i >= 15 AND i <= 16 AND l= 1 THEN LET j= 2: GO SUB 370: LET i= 1: GO SUB 370: PRINT "The kitten begins to play. With"+CHR$ 23+CHR$ 0+CHR$ 0+"one swipe the ball shoots off"+CHR$ 23+CHR$ 0+CHR$ 0+"towards the chimney, and the"+CHR$ 23+CHR$ 0+CHR$ 0+"kitten goes racing after it!": GO TO 4999
6605 IF j= 1 AND i >= 15 AND i <= 16 THEN PRINT "The kitten plays a little while.": GO TO 4999
6606 IF j= 6 AND i= 40 THEN GO TO 6650
6607 IF j= 4 AND i= 24 THEN LET i=j: LET j= 34: GO SUB 370: PRINT "Tweedledee: ""Thank you!""": LET f( 4)= 1: GO TO 4999
6608 IF i= 24 OR i= 23 OR i= 40 THEN PRINT "He does not seem interested.": GO TO 6810
6609 IF j >= 7 AND j <= 11 AND i >= 25 AND i <= 29 THEN GO TO 6660
6610 GO TO 6800
6650 IF o$( 30)="A" THEN GO TO 6506
6651 PRINT "The inspector eyes you with"+CHR$ 23+CHR$ 0+CHR$ 0+"suspicion.": PAUSE 0: IF z$="" THEN PRINT """Halt! That ticket is false!""": GO TO 6810
6652 IF z$ <> "E2E4" THEN PRINT """Halt! That ticket will not do!"+CHR$ 23+CHR$ 0+CHR$ 0+"It is for another route, child.""": GO TO 6810
6653 PRINT """All in order, you may pass!""": LET f( 2)= 1: LET i= 6: LET j= 34: GO SUB 370: GO TO 4999
6660 LET f( 5)=f( 5)+1000+(i- 24)*j: LET a=j: LET j= 34: GO SUB 370: LET i=a: GO SUB 370: PRINT "It says ""thank you, child"" and"+CHR$ 23+CHR$ 0+CHR$ 0+"wanders off with its piece.": IF f( 5) >= 5000 THEN PRINT '"Well now!"+CHR$ 23+CHR$ 0+CHR$ 0+"You have shared out the whole"+CHR$ 23+CHR$ 0+CHR$ 0+"cake!": PAUSE 0
6665 IF f( 5) >= 5000 AND f( 5) <> 5142 THEN PRINT '"Oh, no! The chess pieces return"+CHR$ 23+CHR$ 0+CHR$ 0+"to their squares in a temper."+CHR$ 23+CHR$ 0+CHR$ 0+"You have not shared it rightly!": LET j=l: FOR i= 25 TO 29: GO SUB 370: NEXT i: LET l= 32: FOR i= 7 TO 11: GO SUB 370: NEXT i: LET f( 5)= 0: GO TO 4999
6666 IF f( 5) >= 5000 THEN LET i= 4: GO SUB 380: PRINT '"The trumpets sound!": BEEP 0.05, 3: BEEP 0.05, 10: BEEP 0.25, 15: BEEP 0.05, 3: BEEP 0.25, 15: PAUSE 20: PRINT '"The pieces, satisfied, go off"+CHR$ 23+CHR$ 0+CHR$ 0+"south to carry on the game, and"+CHR$ 23+CHR$ 0+CHR$ 0+"the way to the board's end lies"+CHR$ 23+CHR$ 0+CHR$ 0+"open!": GO TO 4999
6670 GO TO 4999
6700 LET i= CODE o$(i)- 48: IF i> 0 AND i <> l THEN LET l=i: GO TO 6000
6710 GO TO 6800
6750 IF i >= 7 AND i <= 11 THEN PRINT "It's not for you.": GO TO 6800
6751 IF i= 38 THEN GO TO 6115
6752 PRINT i
6800 IF t$="" THEN LET t$="You can't do that."
6805 PRINT t$: LET t$="": IF f( 20)= 0 THEN LET f( 20)= 1: PRINT '"Type "+CHR$ 19+CHR$ 1+"HELP"+CHR$ 19+CHR$ 0+" to see what sort of"+CHR$ 23+CHR$ 0+CHR$ 0+"things you may do."
6810 BEEP 0.05,- 24: BEEP 0.025,- 7: BEEP 0.025,- 12: GO TO 5000
6820 PRINT "Sorry, I did not understand thatpart.": GO TO 6800
6900 PRINT '"OK.": GO TO 4999
7001 DATA "BALL OF WOOL",CHR$ 16+CHR$ 6+CHR$ 144+g$+" A "
7002 DATA "MUSIC BOX",CHR$ 16+CHR$ 2+CHR$ 145+g$+" A "
7003 DATA "BOOK",CHR$ 148+" A "
7004 DATA "RATTLE",CHR$ 149+" A "
7005 DATA "BELL","A "
7006 DATA "TICKET",CHR$ 150+" A "
7007 DATA "TINY PIECE",CHR$ 151+" A "
7008 DATA "SMALL PIECE",CHR$ 151+" A "
7009 DATA "MEDIUM PIECE",CHR$ 151+" A "
7010 DATA "BIG PIECE",CHR$ 151+" A "
7011 DATA "HUGE PIECE",CHR$ 151+" A "
7012 DATA "NOTE",CHR$ 150+" A "
7013 DATA "CROWN",CHR$ 152+" A "
7015 DATA "BLACK KITTY",CHR$ 147+" A "
7016 DATA "WHITE KITTY",CHR$ 146+" A "
7018 DATA "REFLECTION","  YOUR "
7020 DATA "SIGN","  A "
7022 DATA "BARBED GOAT","  A "
7023 DATA "TWEEDLEDUM","  "
7024 DATA "TWEEDLEDEE","  "
7025 DATA "RED TOWER","  THE "
7026 DATA "RED KNIGHT","  THE "
7027 DATA "RED BISHOP","  THE "
7028 DATA "RED QUEEN","  THE "
7029 DATA "RED KING","  THE "
7030 DATA "BOY","  A "
7031 DATA "HUMPTY DUMPTY","  "
7035 DATA "MIRROR"
7036 DATA "FLOWERS"
7038 DATA "RED QUEEN"
7039 DATA "KING"
7040 DATA "INSPECTOR"
7042 DATA "BEARD"
7043 DATA "TRAIN"
7044 DATA "STATION"
7045 DATA "PEN"
7099 DATA "?","?"
7201 DATA "It's a little messy ball of"+CHR$ 23+CHR$ 0+CHR$ 0+"thread."
7202 DATA "A precious little thing which"+CHR$ 23+CHR$ 0+CHR$ 0+"sings when you open it."
7203 DATA "Bummer! You can't read a thing,"+CHR$ 23+CHR$ 0+CHR$ 0+"letters are all funny and weird."
7204 DATA "A noisy silver rattle, with a"+CHR$ 23+CHR$ 0+CHR$ 0+"bell."
7205 DATA "A silver bell, very pretty."
7206 DATA "First class! You don't see thoseoften!"
7211 DATA "A piece of chocolate cake."
7212 DATA "          "+CHR$ 18+CHR$ 1+" Oh, "+CHR$ 20+CHR$ 1+" no! "+CHR$ 20+CHR$ 0+CHR$ 18+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"      Maths in the kitchen"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0
7213 DATA "It designs the owner as a queen,with all the power!"
7214 DATA k$
7216 DATA "What a cute little thing! So"+CHR$ 23+CHR$ 0+CHR$ 0+"unlike his brother!"
7218 DATA "She looks back to you!"
7219 DATA "                                "+CHR$ 18+CHR$ 1+CHR$ 134+CHR$ 18+CHR$ 0+CHR$ 141+CHR$ 142+CHR$ 18+CHR$ 1+CHR$ 137+CHR$ 18+CHR$ 0+"CAREFUL! DON'T GET LOST!"+CHR$ 18+CHR$ 1+CHR$ 134+CHR$ 18+CHR$ 0+CHR$ 141+CHR$ 142+CHR$ 18+CHR$ 1+CHR$ 137+CHR$ 18+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"The path is treacherous! To"+CHR$ 23+CHR$ 0+CHR$ 0+"avoid getting lost, you may markyour way by leaving objects on"+CHR$ 23+CHR$ 0+CHR$ 0+"the floor for places already"+CHR$ 23+CHR$ 0+CHR$ 0+"visited."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Worry not! Here, the solution isat hand: go South three times,"+CHR$ 23+CHR$ 0+CHR$ 0+"and problem solved!"
7220 DATA CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"        "+CHR$ 20+CHR$ 1+"The wood of the "+CHR$ 20+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"        "+CHR$ 20+CHR$ 1+"nameless things "+CHR$ 20+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"   Nothing can be done here!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"But do not despair. In the end,"+CHR$ 23+CHR$ 0+CHR$ 0+"everything has a solution!"
7221 DATA "The goat ignores you, in a bad"+CHR$ 23+CHR$ 0+CHR$ 0+"mood. ""Leave me alone!"" it says,""I have forms to fill!"""
7222 DATA "She shouts and kicks as you"+CHR$ 23+CHR$ 0+CHR$ 0+"fall. ""Help! My forms! My"+CHR$ 23+CHR$ 0+CHR$ 0+"forms!"" she cries, the great"+CHR$ 23+CHR$ 0+CHR$ 0+"beard flapping in the wind."
7224 DATA "Such a fatty, ugly, ill-manneredlittle man, he must be the dumb"+CHR$ 23+CHR$ 0+CHR$ 0+"brother."
7229 DATA "All red pieces here at the tabledemand their dessert. So hungry!"
7230 DATA "What an ill-mannered, tearful"+CHR$ 23+CHR$ 0+CHR$ 0+"midget! Let cheater stay out!"
7231 DATA "A great big egg with long legs,"+CHR$ 23+CHR$ 0+CHR$ 0+"swaying. It grins at you, with"+CHR$ 23+CHR$ 0+CHR$ 0+"an smarty-pants look."
7234 DATA k$
7235 DATA "The world beyond beckons to be"+CHR$ 23+CHR$ 0+CHR$ 0+"entered! Everything is"+CHR$ 23+CHR$ 0+CHR$ 0+"topsy-turvy!"
7236 DATA "So bright and colorful! But shy"+CHR$ 23+CHR$ 0+CHR$ 0+"as they are, they do not sing"+CHR$ 23+CHR$ 0+CHR$ 0+"nor speak much."
7238 DATA "Of all the chessmen, the Red"+CHR$ 23+CHR$ 0+CHR$ 0+"Queen is the most imperious, andthe most pretentious!"
7239 DATA k$
7240 DATA "A straight man of clock, beard"+CHR$ 23+CHR$ 0+CHR$ 0+"and hat."
7242 DATA "So vast! Looks like a cape."
7243 DATA "A steam train, with its whistle,smoke, and inspector. The letterE glows on the locomotive."
7244 DATA "Figures... the ticket stand is"+CHR$ 23+CHR$ 0+CHR$ 0+"closed! Oh, well, you are"+CHR$ 23+CHR$ 0+CHR$ 0+"pennyless anyway. There is a penin the counter."
7245 DATA "You can write with it, but it's"+CHR$ 23+CHR$ 0+CHR$ 0+"chained to the counter. How"+CHR$ 23+CHR$ 0+CHR$ 0+"suspicious!"
7298 DATA CHR$ 17+CHR$ 1+CHR$ 16+CHR$ 6+"        Listen closely!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"  The nobles will stand no"+CHR$ 23+CHR$ 0+CHR$ 0+"  nonsense, share it well!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"  To be equitable, the king"+CHR$ 23+CHR$ 0+CHR$ 0+"  takes 1/5 of the cake. Then"+CHR$ 23+CHR$ 0+CHR$ 0+"  2/5 for the second piece, 3/5"+CHR$ 23+CHR$ 0+CHR$ 0+"  for the third, and so on..."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"  It is cut already, so it is"+CHR$ 23+CHR$ 0+CHR$ 0+"  easy. Only remember: height"+CHR$ 23+CHR$ 0+CHR$ 0+"  settles the order!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0
7299 DATA k$
7301 DATA "ATTIC","The venerable attic remains"+CHR$ 23+CHR$ 0+CHR$ 0+"brimming with a most peculiar"+CHR$ 23+CHR$ 0+CHR$ 0+"assortment of curiosities.","TRIFLES","","THINGS","All is so dusty and useless."+CHR$ 23+CHR$ 0+CHR$ 0+"Nothing here is worth a whit,"+CHR$ 23+CHR$ 0+CHR$ 0+"honestly!",""
7303 DATA "MANTELPIECE","How towering! One must watch"+CHR$ 23+CHR$ 0+CHR$ 0+"one's step lest one tumble.","FIREPLACE","","CHIMNEY","A dreadful thing, yet that vast"+CHR$ 23+CHR$ 0+CHR$ 0+"mirror is most unsettling!",""
7304 DATA "HOUSE","Looks familiar yet queer, as"+CHR$ 23+CHR$ 0+CHR$ 0+"everything is flipped.",""
7305 DATA "PORCH","Cozy!","PATH","Into the forest it goes, to the"+CHR$ 23+CHR$ 0+CHR$ 0+"east.","HOUSE","From here, it looms quite vast!",""
7308 DATA "PATH","","WOODS","","TREES","What a muddle! Do you truly"+CHR$ 23+CHR$ 0+CHR$ 0+"tread forward, or merely return"+CHR$ 23+CHR$ 0+CHR$ 0+"to your start? One simply cannotsay!",""
7309 DATA "GARDEN","Oh! A riot of hues everywhere!",""
7310 DATA "RETINUE","","PIECES","","FIGURES","Crimson chess-pieces, of most"+CHR$ 23+CHR$ 0+CHR$ 0+"solemn countenances. Here, the"+CHR$ 23+CHR$ 0+CHR$ 0+"Queen's word is law!",""
7317 DATA "PEOPLE","","PUBLIC","Good heavens! All haste and"+CHR$ 23+CHR$ 0+CHR$ 0+"jostling!",""
7318 DATA "TRAIN","","WAGON","","CARRIAGE","","OUTSIDE","","LANDSCAPE","","SCENERY","How swiftly it flies! Or is the"+CHR$ 23+CHR$ 0+CHR$ 0+"motion yours? A most curious"+CHR$ 23+CHR$ 0+CHR$ 0+"conundrum!","FORMS","","PAPERS","One might deem them dreary in"+CHR$ 23+CHR$ 0+CHR$ 0+"the gloom, yet the goat prizes"+CHR$ 23+CHR$ 0+CHR$ 0+"them as gold!",""
7319 DATA "AIR","","WIND","","FLOOR","","SKY","Mercy, such height! Do"+CHR$ 23+CHR$ 0+CHR$ 0+"something!","FORMS","","PAPERS","Away and away they fly, out of"+CHR$ 23+CHR$ 0+CHR$ 0+"reach. So sad!",""
7320 DATA "RIVER","","WATER","It is fresh, suspicious water,"+CHR$ 23+CHR$ 0+CHR$ 0+"in quite a large river!","ARCH","It is large, yet with an air of"+CHR$ 23+CHR$ 0+CHR$ 0+"foreboding.",""
7323 DATA ""
7324 DATA "MEADOW","","PRAIRIE","","BOARD","Far off to the north, there is acastle. That must be our"+CHR$ 23+CHR$ 0+CHR$ 0+"destination.",""
7325 DATA "HOUSE","","COTTAGE","","BARN","From within, one hears a sound"+CHR$ 23+CHR$ 0+CHR$ 0+"like a great snore.","BROTHERS","","TWINS","They wear their names, to"+CHR$ 23+CHR$ 0+CHR$ 0+"prevent any mix-up.",""
7329 DATA "WALL","An obstacle as unsurmountable aspointless, as the side is open.","EGG","He is called Humpty Dumpty, as"+CHR$ 23+CHR$ 0+CHR$ 0+"everybody knows!",""
7330 DATA "PAWNS","They walk but do not move."+CHR$ 23+CHR$ 0+CHR$ 0+"Sometimes, to reach your"+CHR$ 23+CHR$ 0+CHR$ 0+"destination you need to hurry asless as you can.","CASTLE","It looks big and sturdy as they"+CHR$ 23+CHR$ 0+CHR$ 0+"come, filled with chess pieces"+CHR$ 23+CHR$ 0+CHR$ 0+"and luxury.",""
7331 DATA "CASTLE","","TABLE","A feast has just taken place"+CHR$ 23+CHR$ 0+CHR$ 0+"here, it seems.",""
7332 DATA "KITCHEN","It smells of freshly baked cake!But the cook seems to be away."+CHR$ 23+CHR$ 0+CHR$ 0+"How unprofessional!",""
7399 DATA ""
7400 RESTORE 7300+l: LET a= LEN (a$)
7401 READ b$: IF b$="" THEN PRINT x$;" "+CHR$ 20+CHR$ 1;a$;"?": GO TO 6820
7402 IF LEN b$ >= a THEN IF b$( 1 TO a)=a$ THEN PRINT x$;" ";b$: READ b$: GO TO 7404
7403 READ b$: GO TO 7401
7404 IF t$ <> "" THEN PRINT t$: LET t$="": GO TO 6810
7405 IF b$="" THEN READ b$: READ b$: GO TO 7405
7406 PRINT b$: GO TO 4999
8001 DATA "You stand in the attic, amidst aclutter of most curious trifles."
8002 DATA "You perch upon the mantelpiece,"+CHR$ 23+CHR$ 0+CHR$ 0+"beside the towering wall-glass."
8003 DATA "You find yourself beyond the"+CHR$ 23+CHR$ 0+CHR$ 0+"looking glass, where the world"+CHR$ 23+CHR$ 0+CHR$ 0+"itself lies quite inverted!"
8004 DATA "You are within the residence on"+CHR$ 23+CHR$ 0+CHR$ 0+"the far side of the glass."
8005 DATA "You stand upon the porch. A"+CHR$ 23+CHR$ 0+CHR$ 0+"cobbled path winds into the"+CHR$ 23+CHR$ 0+CHR$ 0+"neighboring wood."
8008 DATA "You are upon the winding path, alabyrinthine coil of turns and"+CHR$ 23+CHR$ 0+CHR$ 0+"tangles."
8009 DATA "You are in the garden of the"+CHR$ 23+CHR$ 0+CHR$ 0+"loquacious singing blooms."
8010 DATA "In the flowered garden, the Red"+CHR$ 23+CHR$ 0+CHR$ 0+"Queen appears with her retinue."+CHR$ 23+CHR$ 0+CHR$ 0+"What a hullabaloo!"
8017 DATA "You are at the stately station."+CHR$ 23+CHR$ 0+CHR$ 0+"The steam engine whistles its"+CHR$ 23+CHR$ 0+CHR$ 0+"next departure and the public"+CHR$ 23+CHR$ 0+CHR$ 0+"crowds before the inspector."
8018 DATA "You sit in a cozy carriage."+CHR$ 23+CHR$ 0+CHR$ 0+"Outside, the scenery sweeps pastin a dizzying blur."
8019 DATA "You are suspended in the"+CHR$ 23+CHR$ 0+CHR$ 0+"air-falling!"
8020 DATA "You stand by the riverbank,"+CHR$ 23+CHR$ 0+CHR$ 0+"where a great stone arch marks"+CHR$ 23+CHR$ 0+CHR$ 0+"the entrance to a dense wood."
8023 DATA "You are utterly lost! All about"+CHR$ 23+CHR$ 0+CHR$ 0+"you is green, leafy, and quite"+CHR$ 23+CHR$ 0+CHR$ 0+"unidentifiable."
8024 DATA "You stand upon a vast prairie ofblack and white, in the heart ofthe board (or so it seems)."
8025 DATA "You are before a tiny cottage,"+CHR$ 23+CHR$ 0+CHR$ 0+"facing two plump twins of most"+CHR$ 23+CHR$ 0+CHR$ 0+"sour countenances."
8029 DATA "You stand at the edge of a greatwall. Above, a wobbling egg"+CHR$ 23+CHR$ 0+CHR$ 0+"smiles and sways."
8030 DATA "You are near the Red Zone."+CHR$ 23+CHR$ 0+CHR$ 0+"Further off, the pawns march in"+CHR$ 23+CHR$ 0+CHR$ 0+"the opposite direction. The Red"+CHR$ 23+CHR$ 0+CHR$ 0+"Castle looms imposing."
8031 DATA "You are deep within the Red"+CHR$ 23+CHR$ 0+CHR$ 0+"Castle, where all is grand and"+CHR$ 23+CHR$ 0+CHR$ 0+"magnificent."
8032 DATA "You are in the castle kitchen."+CHR$ 23+CHR$ 0+CHR$ 0+"Oh, what a heavenly scent of"+CHR$ 23+CHR$ 0+CHR$ 0+"pastry!"
8033 DATA "You are at the final square,"+CHR$ 23+CHR$ 0+CHR$ 0+"where the coronation rites"+CHR$ 23+CHR$ 0+CHR$ 0+"unfold. The Red Queen, in her"+CHR$ 23+CHR$ 0+CHR$ 0+"finest gala, cries out in fury."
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
9100 DIM b( 9): DIM c( 9): BORDER 6: INK 0: PAPER 6: CLS : PRINT CHR$ 22+CHR$ 1+CHR$ 5+CHR$ 20+CHR$ 1+" NOUGHTS AND CROSSES "+CHR$ 22+CHR$ 7+CHR$ 12+" 1  2  3 "+CHR$ 22+CHR$ 10+CHR$ 10+"A"; AT 13, 10;"B"+CHR$ 22+CHR$ 16+CHR$ 10+"C"+CHR$ 20+CHR$ 0;: PLOT 96, 80: DRAW 72, 0: PLOT 96, 56: DRAW 72, 0: PLOT 120, 32: DRAW 0, 72: PLOT 144, 32: DRAW 0, 72: LET i= 0
9105 LET b$=CHR$ 22+CHR$ 0+CHR$ 0+"Choose a square: "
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
9410 IF b(x) <> 0 THEN BEEP 0.05,- 12: BEEP 0.05,- 24: LET b$=CHR$ 22+CHR$ 0+CHR$ 0+"Taken! Choose another: ": GO TO 9110
9411 RESTORE 9300+x: LET b(x)= 1: READ y: READ x: PRINT AT y,x;"X": GO SUB 9440: IF x <> 0 THEN GO TO 9430
9420 LET x= 0: FOR i= 1 TO 8: IF b(i) <> 0 THEN NEXT i
9421 IF i= 9 THEN GO TO 9425
9422 GO SUB 9460
9423 RESTORE 9300+x: LET b(x)= 2: READ y: READ x: PRINT AT y,x;"O": GO SUB 9440: IF x <> 0 THEN GO TO 9430
9424 RESTORE 9490+ INT ( RND * 7): READ a$: PRINT CHR$ 22+CHR$ 3+CHR$ 8+"The queen says:"+CHR$ 22+CHR$ 5+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 22+CHR$ 5+CHR$ 0;a$;: GO TO 9105
9425 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 12+"A draw!": BEEP 0.1, 12: PAUSE 6: BEEP 0.1, 12: BEEP 0.3, 24: LET x= 0
9430 PAUSE 0: GO SUB 6010: LET i= 1: GO SUB 380: RETURN
9440 BEEP 0.001,48: BEEP 0.0025,24: LET i=i+1: RESTORE 9480
9450 FOR i=1 TO 8: READ x,y,z: IF b(x)=b(y) AND b(x)=b(z) THEN LET x=b(x): GO TO 9451+x
9451 NEXT i: LET x=0: GO TO 9454
9452 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 10+"You have won!": BEEP 0.1,12: PAUSE 6: BEEP 0.1,12: BEEP 0.3,24: GO TO 9454
9453 CLS : PRINT CHR$ 22+CHR$ 12+CHR$ 9+"You have lost!": GO SUB 9510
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
9490 DATA "   ""You shall never beat me!"""
9491 DATA "    ""My victory is assured!"""
9492 DATA "       ""I am invincible!"""
9493 DATA "       ""Prepare to lose!"""
9494 DATA "         ""Ha, ha, ha!"""
9495 DATA """Ha! This game is mine already"""
9496 DATA """You have made a grave mistake!"""
9500 LET i= 0.01: LET j= 0.08: BEEP i, 19: BEEP 0.18, 31: BEEP i, 16: BEEP 0.18, 28: BEEP i, 19: BEEP 0.14, 31: PAUSE 16: BEEP i, 18: BEEP 0.16, 30: PAUSE 16: BEEP i, 15: BEEP 0.12, 27: PAUSE 16: BEEP i, 16: BEEP 0.12, 28: PAUSE 16: BEEP i, 14: BEEP j, 26: PAUSE 6: BEEP i, 14: BEEP j, 26: PAUSE 6: BEEP i, 14: BEEP j, 26: PAUSE 16: BEEP i, 13: BEEP j, 25: PAUSE 6: BEEP i, 13: BEEP j, 25: PAUSE 6: BEEP i, 13: BEEP j, 25: PAUSE 16: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 16: BEEP i, 11: BEEP j, 23: PAUSE 6: BEEP i, 16: BEEP j, 28: PAUSE 6: BEEP i, 12: BEEP j, 24: PAUSE 6: BEEP i, 16: BEEP 0.08, 28: PAUSE 6: BEEP i, 11: BEEP j, 23: RETURN
9504 GO SUB 9505: LET j= 0.08: BEEP j, 26: GO SUB 9505: BEEP j, 26: GO SUB 9505: BEEP j, 26: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 25: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 23: GO SUB 9505: BEEP j, 28: GO SUB 9505: BEEP j, 24: GO SUB 9505: BEEP j, 28: GO SUB 9505: BEEP j, 23: RETURN
9505 BEEP 0.003, RND * 64: BEEP 0.002, RND * 64: BEEP 0.003, RND * 64: RETURN
9510 BEEP 0.425, 0: PAUSE 3: BEEP 0.21, 0: PAUSE 9: BEEP 0.0525, 0: PAUSE 4.5: BEEP 0.58, 0: PAUSE 3.75: BEEP 0.3825, 3: PAUSE 4.5: BEEP 0.0675, 2: PAUSE 4.5: BEEP 0.405, 2: PAUSE 3.75: BEEP 0.0825, 0: PAUSE 3.75: BEEP 0.4575, 0: PAUSE 1.5: BEEP 0.105,- 1: PAUSE 2.25: BEEP 0.7425, 0: RETURN
9550 PRINT "Humpty Dumpty: ""Hark! gown! Thispath is not for scamps, nor lessso without poetry or wits. If"+CHR$ 23+CHR$ 0+CHR$ 0+"you think yourself so wise, try"+CHR$ 23+CHR$ 0+CHR$ 0+"to solve my riddle!"""''"Do you dare? "+CHR$ 18+CHR$ 1+"@"+CHR$ 18+CHR$ 0;
9551 PAUSE 0: BEEP 0.0005, 34: LET c$= INKEY$ : IF c$="N" THEN PRINT CHR$ 8+"NO "''"""Ha! Then there you stay!""": GO TO 4999
9552 IF c$ <> "Y" THEN GO TO 9551
9553 BORDER 1: PAPER 1: INK 7: CLS : PRINT CHR$ 22+CHR$ 4+CHR$ 8+CHR$ 20+CHR$ 1+" Riddle me this "+CHR$ 20+CHR$ 0;CHR$ 22+CHR$ 7+CHR$ 0+"When you do not look, it is not"+CHR$ 23+CHR$ 0+CHR$ 0+"there."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Beware of it, the wise ones say!"+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"It flies clawless, and croaks"+CHR$ 23+CHR$ 0+CHR$ 0+"with a b."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"What is its name the other way?": POKE 23692, 255: POKE 23658, 8: LET t$="": PRINT # 0;CHR$ 22+CHR$ 1+CHR$ 0+"Your answer: "+CHR$ 22+CHR$ 3+CHR$ 0+"> ";: LET y= 3: LET x= 2: LET a$="": LET e$="": LET b$=d$: PRINT # 0; AT y, 0;"> ";b$;: LET p=2938: GO TO 7
9600 BORDER 0: PAPER 0: INK 0: CLS : LET z$="": POKE 23658, 8: PAPER 7: PRINT CHR$ 22+CHR$ 8+CHR$ 0+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6+CHR$ 6
9604 LET y= 13: LET x= 12: PRINT CHR$ 22+CHR$ 9+CHR$ 9+"RAILWAY TICKET"+CHR$ 22+CHR$ 10+CHR$ 7+"THE CHESS COMPANY"; AT 13, 16;"-"+CHR$ 22+CHR$ 14+CHR$ 1+"From       "+CHR$ 153+" "+CHR$ 153+"   "+CHR$ 153+" "+CHR$ 153+"        To"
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
9720 GO SUB 8399: GO SUB 9723: PAUSE 0: CLS
9721 GO SUB 9725: PAUSE 0: CLS
9722 GO SUB 9727: PAUSE 0: CLS : GO TO 6000
9723 PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+" Alice Through the Looking Glass"+CHR$ 20+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"             Hello!"+CHR$ 23+CHR$ 0+CHR$ 0+"     I am a text adventure!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 17+CHR$ 6+"To play, "+CHR$ 16+CHR$ 1+"write to me"+CHR$ 16+CHR$ 0+" whatever"+CHR$ 23+CHR$ 0+CHR$ 0+"you wish to do. I am a little"+CHR$ 23+CHR$ 0+CHR$ 0+"slow and understand hardly"+CHR$ 23+CHR$ 0+CHR$ 0+"anything! But do not worry. Use"+CHR$ 23+CHR$ 0+CHR$ 0+"very "+CHR$ 16+CHR$ 2+"simple"+CHR$ 16+CHR$ 0+" commands, such as"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0;
9724 PRINT CHR$ 17+CHR$ 6+"> TAKE BALL"+CHR$ 23+CHR$ 0+CHR$ 0+"> EXAMINE BOX"+CHR$ 23+CHR$ 0+CHR$ 0+"> GIVE BALL TO BLACK CAT"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"And do not forget to press "+CHR$ 16+CHR$ 1+"ENTER"+CHR$ 16+CHR$ 0+"to send the order!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"If I do not know a word, I shalltell you which (you will soon"+CHR$ 23+CHR$ 0+CHR$ 0+"learn what I know and what I do"+CHR$ 23+CHR$ 0+CHR$ 0+"not!)": RETURN
9725 PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+" Alice Through the Looking Glass"+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+"To move about my world, use the"+CHR$ 23+CHR$ 0+CHR$ 0+"compass points. And what are"+CHR$ 23+CHR$ 0+CHR$ 0+"those? Why, the directions that"+CHR$ 23+CHR$ 0+CHR$ 0+"appear on maps! North, south,"+CHR$ 23+CHR$ 0+CHR$ 0+"east and west."+CHR$ 23+CHR$ 0+CHR$ 0+"To be brief, you may use "+CHR$ 16+CHR$ 1+"N"+CHR$ 16+CHR$ 0+", "+CHR$ 16+CHR$ 1+"S"+CHR$ 16+CHR$ 0+", "+CHR$ 16+CHR$ 1+"E"+CHR$ 16+CHR$ 0+"or "+CHR$ 16+CHR$ 1+"W"+CHR$ 16+CHR$ 0+". What a muddle! Well, do"+CHR$ 23+CHR$ 0+CHR$ 0+"not worry, I shall tell you whatways out there are wherever you"+CHR$ 23+CHR$ 0+CHR$ 0+"stand."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0;
9726 PRINT CHR$ 17+CHR$ 6+"> "+CHR$ 16+CHR$ 1+"L"+CHR$ 16+CHR$ 0+"OOK"+CHR$ 23+CHR$ 0+CHR$ 0+"Describes the place where you"+CHR$ 23+CHR$ 0+CHR$ 0+"stand."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"> "+CHR$ 16+CHR$ 1+"I"+CHR$ 16+CHR$ 0+"NVENTORY"+CHR$ 23+CHR$ 0+CHR$ 0+"Lists what you are carrying"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"> "+CHR$ 16+CHR$ 1+"EX"+CHR$ 16+CHR$ 0+"AMINE something"+CHR$ 23+CHR$ 0+CHR$ 0+"Most important, examine"+CHR$ 23+CHR$ 0+CHR$ 0+"everything!": RETURN
9727 PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+" Alice Through the Looking Glass"+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Also..."+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"    "+CHR$ 18+CHR$ 1+" This adventure is hard! "+CHR$ 18+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Type "+CHR$ 16+CHR$ 1+"HINTS"+CHR$ 16+CHR$ 0+" if you are stuck, andI shall give you a hint about"+CHR$ 23+CHR$ 0+CHR$ 0+"what is to be done where you"+CHR$ 23+CHR$ 0+CHR$ 0+"stand. Do not overuse the hints,mind! That is cheating!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0;
9728 PRINT CHR$ 17+CHR$ 6+"And above all, remember:"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"Sometimes there are ways out"+CHR$ 23+CHR$ 0+CHR$ 0+"that are not obvious, and thingsto examine that are not evident.Do not give up!"+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+CHR$ 23+CHR$ 16+CHR$ 0+CHR$ 23+CHR$ 0+CHR$ 0+"                   And have fun!": RETURN
9730 RESTORE 9740+l: READ i: GO SUB 8399: PRINT CHR$ 17+CHR$ 7+CHR$ 20+CHR$ 1+"          Book of hints"+CHR$ 6+CHR$ 20+CHR$ 0+CHR$ 17+CHR$ 6+CHR$ 6+CHR$ 6+"I have ";i;" hints for you.": IF i> 0 THEN PRINT CHR$ 22+CHR$ 20+CHR$ 0+"Press "+CHR$ 16+CHR$ 1+"P"+CHR$ 16+CHR$ 0+" to read the next hint,"+CHR$ 23+CHR$ 0+CHR$ 0+"or any other key to go back."+CHR$ 22+CHR$ 4+CHR$ 0+"> ";d$;: PAUSE 0
9731 IF INKEY$ ="P" AND i> 0 THEN LET i=i- 1: READ a$: PRINT CHR$ 8+CHR$ 8+CHR$ 8;a$': IF i> 0 THEN PRINT '"> ";d$;: PAUSE 0: GO TO 9731
9732 IF i= 0 THEN PRINT CHR$ 22+CHR$ 20+CHR$ 0+"There are no more hints!"+CHR$ 6+CHR$ 6+CHR$ 6;: PAUSE 0
9733 GO TO 6000
9741 DATA 2,"Type "+CHR$ 16+CHR$ 1+"EXITS"+CHR$ 16+CHR$ 0+" or "+CHR$ 16+CHR$ 1+"X"+CHR$ 16+CHR$ 0+" to see the ways"+CHR$ 23+CHR$ 0+CHR$ 0+"out.","Try "+CHR$ 16+CHR$ 1+"UP"+CHR$ 16+CHR$ 0+" to go above."
9742 DATA 4,"Sometimes you may go by ways"+CHR$ 23+CHR$ 0+CHR$ 0+"that are not obvious.","Examine everything, even things"+CHR$ 23+CHR$ 0+CHR$ 0+"you cannot take.","Have you examined the mirror?","Try "+CHR$ 16+CHR$ 1+"ENTER"+CHR$ 16+CHR$ 0
9743 DATA 2,"Have you seen your reflection?","Things look different the other"+CHR$ 23+CHR$ 0+CHR$ 0+"way round. Try bringing"+CHR$ 23+CHR$ 0+CHR$ 0+"something interesting to"+CHR$ 23+CHR$ 0+CHR$ 0+"examine."
9744 DATA 4,"Queer letters... What can they"+CHR$ 23+CHR$ 0+CHR$ 0+"mean?","And if they were the other way"+CHR$ 23+CHR$ 0+CHR$ 0+"round?","Do you recall anything that"+CHR$ 23+CHR$ 0+CHR$ 0+"shows things the other way"+CHR$ 23+CHR$ 0+CHR$ 0+"round?","Read the book before the mirror"
9748 DATA 5,"Oh, no, a maze!","You seem not to move, but move"+CHR$ 23+CHR$ 0+CHR$ 0+"you do. It is only that every"+CHR$ 23+CHR$ 0+CHR$ 0+"place looks the same.","Try "+CHR$ 16+CHR$ 1+"DROP"+CHR$ 16+CHR$ 0+" something on the floor"+CHR$ 23+CHR$ 0+CHR$ 0+"to mark each place","...or follow the sign's hint."+CHR$ 23+CHR$ 0+CHR$ 0+"Remember: everything is the"+CHR$ 23+CHR$ 0+CHR$ 0+"other way round!","Try "+CHR$ 16+CHR$ 1+"NORTH"+CHR$ 16+CHR$ 0+" 3 times"
9749 DATA 4,"Singing flowers, let us sing!","They are shy. Perhaps they want"+CHR$ 23+CHR$ 0+CHR$ 0+"a little accompaniment.","You cannot sing, but you may"+CHR$ 23+CHR$ 0+CHR$ 0+"make music all the same.",CHR$ 16+CHR$ 1+"OPEN BOX"+CHR$ 16+CHR$ 0
9750 DATA 3,"If the Red Queen is to help you,you must play the game.","Try losing on purpose","You must contrive to leave the"+CHR$ 23+CHR$ 0+CHR$ 0+"queen several winning moves at"+CHR$ 23+CHR$ 0+CHR$ 0+"once."
9757 DATA 6,"Have you examined the station?"+CHR$ 23+CHR$ 0+CHR$ 0+"And the train? And the"+CHR$ 23+CHR$ 0+CHR$ 0+"inspector?","You need a ticket somehow","Before the boy, "+CHR$ 16+CHR$ 1+"TAKE TICKET"+CHR$ 16+CHR$ 0,"It is blank and useless! But"+CHR$ 23+CHR$ 0+CHR$ 0+"there is a pen to "+CHR$ 16+CHR$ 1+"WRITE"+CHR$ 16+CHR$ 0,"You are a pawn and this is a"+CHR$ 23+CHR$ 0+CHR$ 0+"chess board's way out","Try E2-E4"
9758 DATA 1,"Try "+CHR$ 16+CHR$ 1+"WAIT"+CHR$ 16+CHR$ 0+", impatient one!"
9759 DATA 3,"Oh, no, we are falling!","Hold on to something! Anything"+CHR$ 23+CHR$ 0+CHR$ 0+"at all!","Try "+CHR$ 16+CHR$ 1+"TAKE BEARD"+CHR$ 16+CHR$ 0
9763 DATA 6,"Another maze!","You cannot refer to anything,"+CHR$ 23+CHR$ 0+CHR$ 0+"for here things have no name!","Try "+CHR$ 16+CHR$ 1+"TAKE ALL"+CHR$ 16+CHR$ 0+" or "+CHR$ 16+CHR$ 1+"DROP ALL"+CHR$ 16+CHR$ 0,CHR$ 16+CHR$ 1+"EAST"+CHR$ 16+CHR$ 0+" always leaves the maze","Leave a different number of"+CHR$ 23+CHR$ 0+CHR$ 0+"objects in each place","The answer is "+CHR$ 16+CHR$ 1+"UP"+CHR$ 16+CHR$ 0+", "+CHR$ 16+CHR$ 1+"W"+CHR$ 16+CHR$ 0+", "+CHR$ 16+CHR$ 1+"DOWN"+CHR$ 16+CHR$ 0
9764 DATA 0
9765 DATA 3,"Did you take the object that layin the forest maze?","One of the brothers might find ause for it, if it takes his"+CHR$ 23+CHR$ 0+CHR$ 0+"fancy",CHR$ 16+CHR$ 1+"GIVE RATTLE TO TWEEDLEDEE"+CHR$ 16+CHR$ 0+" and"+CHR$ 23+CHR$ 0+CHR$ 0+"then wait!"
9769 DATA 5,"A bespectacled fellow of the"+CHR$ 23+CHR$ 0+CHR$ 0+"sort that never leaves his"+CHR$ 23+CHR$ 0+CHR$ 0+"books! To go on, you must answerhis riddle.","It is easy if you have read the"+CHR$ 23+CHR$ 0+CHR$ 0+"book. If you have not, fail"+CHR$ 23+CHR$ 0+CHR$ 0+"three times and you shall have"+CHR$ 23+CHR$ 0+CHR$ 0+"another chance.","The answer is the name of the"+CHR$ 23+CHR$ 0+CHR$ 0+"bird","But the other way round!","The answer is "+CHR$ 16+CHR$ 1+"BUJBUJ"+CHR$ 16+CHR$ 0
9770 DATA 0
9772 DATA 5,"There is but one cake to share"+CHR$ 23+CHR$ 0+CHR$ 0+"and every noble demands the"+CHR$ 23+CHR$ 0+CHR$ 0+"exact piece","Share first and cut afterwards","What happens if you cut 1/5 of acake, then 2/5 of what is left,"+CHR$ 23+CHR$ 0+CHR$ 0+"then 3/5 of what remains, and soon?","Done rightly, the first cut is"+CHR$ 23+CHR$ 0+CHR$ 0+"not the largest: the king gets"+CHR$ 23+CHR$ 0+CHR$ 0+"the middling piece","From largest to least: queen,"+CHR$ 23+CHR$ 0+CHR$ 0+"bishop, king, knight and tower"
9773 DATA 3,"This is the end!","Remember that you are a pawn..."+CHR$ 23+CHR$ 0+CHR$ 0+"or are you no longer?","Try to "+CHR$ 16+CHR$ 1+"EAT QUEEN"+CHR$ 16+CHR$ 0
9799 DATA 0
9800 PRINT '"Version ";"1.2 (ZX-V)": GO TO 4999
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
