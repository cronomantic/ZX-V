/*
 * asmsprite.S - Un mapa de tiles y un sprite, en ensamblador RISC-V, sin C.
 *
 * Un pato pasea por un jardín más grande que la pantalla, con el mando 1 o
 * con los cursores; no pasa por los muros, el agua ni los setos. Cualquier
 * otra tecla, o el fuego 1, vuelve al BASIC.
 *
 * Enseña: el motor gráfico de la ROM (zxv_gfx.h) desde ensamblador, con sus
 * estructuras (ZXV_TM_..., ZXV_BM_...); preparar y dibujar un sprite, y
 * darle la vuelta; dibujar un trozo de un mapa y mirar qué hay en un punto;
 * el doble buffer; y leer las teclas que están pulsadas (KEYMAP).
 */
#include "zxv_gfx.h"

#define SCR_W       256                 /* la pantalla del modo 0 */
#define SCR_H       192
#define MAP_W       48                  /* el mapa, en tiles de 8 x 8 */
#define MAP_H       36
#define SPR         16                  /* el lado del pato */
#define STEP        2                   /* lo que anda en cada imagen */
#define FIRST_SOLID 4                   /* los tiles desde este no se pisan */

/* Las teclas de los cursores en la cola: 0xF000 | su código HID, seguidas
 * (derecha, izquierda, abajo y arriba). */
#define K_FIRST     0xF04F
#define K_LAST      0xF052

/* --- Los gráficos ----------------------------------------------------------- */

/* Los colores, con una letra; el 8 (_) es el transparente. */
    .equ K, 0                           /* negro */
    .equ B, 1                           /* azul */
    .equ G, 4                           /* verde */
    .equ O, 6                           /* amarillo oscuro */
    .equ D, 7                           /* gris */
    .equ _, ZXV_TRANSPARENT
    .equ R, 10                          /* rojo vivo */
    .equ L, 12                          /* verde vivo */
    .equ C, 13                          /* celeste */
    .equ Y, 14                          /* amarillo */
    .equ W, 15                          /* blanco */

/* Una fila de píxeles, de izquierda a derecha: dos por byte, el de la
 * izquierda en los 4 bits bajos. */
    .macro PIX a, b, more:vararg
    .byte (\a) | (\b) << 4
    .ifnb \more
    PIX \more
    .endif
    .endm

    .section .rodata
    .balign 4
tiles:                                  /* 32 bytes cada uno */
    /* 0: hierba */
    PIX G,G,G,G,G,G,G,G
    PIX G,G,G,G,G,G,G,G
    PIX G,G,G,G,L,G,G,G
    PIX G,G,G,G,G,G,G,G
    PIX G,G,G,G,G,G,G,G
    PIX G,L,G,G,G,G,G,G
    PIX G,G,G,G,G,G,G,G
    PIX G,G,G,G,G,G,G,G
    /* 1: hierba alta */
    PIX G,G,G,G,G,G,G,G
    PIX G,G,L,G,G,G,G,G
    PIX G,G,L,G,G,L,G,G
    PIX L,G,L,G,G,L,G,G
    PIX G,L,L,G,L,G,G,G
    PIX G,G,L,G,L,G,L,G
    PIX G,G,G,G,L,L,G,G
    PIX G,G,G,G,G,G,G,G
    /* 2: una flor */
    PIX G,G,G,G,G,G,G,G
    PIX G,G,G,R,G,G,G,G
    PIX G,G,R,Y,R,G,G,G
    PIX G,G,G,R,G,G,G,G
    PIX G,G,G,L,G,G,L,G
    PIX G,G,G,L,L,L,G,G
    PIX G,G,G,L,G,G,G,G
    PIX G,G,G,G,G,G,G,G
    /* 3: el camino */
    PIX O,O,O,O,O,O,O,O
    PIX O,O,O,O,O,Y,O,O
    PIX O,O,O,O,O,O,O,O
    PIX O,Y,O,O,O,O,O,O
    PIX O,O,O,O,O,O,O,O
    PIX O,O,O,O,O,O,O,O
    PIX O,O,O,Y,O,O,O,O
    PIX O,O,O,O,O,O,O,Y
    /* 4: un muro */
    PIX W,W,W,W,W,W,W,K
    PIX D,D,D,D,D,D,D,K
    PIX D,D,D,D,D,D,D,K
    PIX K,K,K,K,K,K,K,K
    PIX W,W,W,K,W,W,W,W
    PIX D,D,D,K,D,D,D,D
    PIX D,D,D,K,D,D,D,D
    PIX K,K,K,K,K,K,K,K
    /* 5: agua */
    PIX B,B,B,B,B,B,B,B
    PIX B,B,C,C,B,B,B,B
    PIX B,C,B,B,C,B,B,B
    PIX B,B,B,B,B,B,B,B
    PIX B,B,B,B,B,B,B,B
    PIX B,B,B,B,B,C,C,B
    PIX B,B,B,B,C,B,B,C
    PIX B,B,B,B,B,B,B,B
    /* 6: un seto */
    PIX K,L,L,L,L,L,L,K
    PIX L,L,G,L,L,G,L,L
    PIX L,G,L,L,G,L,L,G
    PIX L,L,L,G,L,L,L,L
    PIX L,L,G,L,L,L,G,L
    PIX L,G,L,L,G,L,L,G
    PIX G,L,L,G,L,L,G,G
    PIX K,G,G,G,G,G,G,K

    .balign 4
duck_pix:
    PIX _,_,_,_,_,_,_,_,K,K,K,K,_,_,_,_
    PIX _,_,_,_,_,_,_,K,Y,Y,Y,Y,K,_,_,_
    PIX _,_,_,_,_,_,K,Y,Y,Y,Y,Y,Y,K,_,_
    PIX _,_,_,_,_,_,K,Y,Y,Y,K,W,Y,K,_,_
    PIX _,_,_,_,_,_,K,Y,Y,Y,K,K,Y,R,R,K
    PIX K,K,_,_,_,_,K,Y,Y,Y,Y,Y,Y,R,R,K
    PIX K,Y,K,_,_,_,K,Y,Y,Y,Y,Y,Y,K,K,_
    PIX K,Y,Y,K,K,K,Y,Y,Y,Y,Y,Y,K,_,_,_
    PIX K,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,K,_,_,_
    PIX K,Y,Y,O,O,O,O,Y,Y,Y,Y,Y,Y,K,_,_
    PIX K,Y,Y,Y,O,O,O,O,O,Y,Y,Y,Y,K,_,_
    PIX _,K,Y,Y,Y,O,O,O,Y,Y,Y,Y,Y,K,_,_
    PIX _,K,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,K,_,_,_
    PIX _,_,K,K,Y,Y,Y,Y,Y,Y,K,K,_,_,_,_
    PIX _,_,_,_,K,R,K,K,R,K,_,_,_,_,_,_
    PIX _,_,_,_,K,R,R,K,R,R,K,_,_,_,_,_

/* El pato, como zxv_bitmap: con sus campos en orden. */
    .balign 4
duck_bmp:
    .word duck_pix
    .half SPR / 2, SPR, SPR, 0          /* bytes por línea, ancho, alto, 0 */

/* Qué tile es cada letra del mapa: su sitio aquí. */
legend:
    .ascii ".,*=#~@"

map_text:
    .ascii "################################################"
    .ascii "#..*....,.............,.......,..*,.*...,......#"
    .ascii "#.........,........,..==..*.,,...,,.*.,......*.#"
    .ascii "#.,*....,....,........==...........,,..........#"
    .ascii "#.......,.............==*.........*,...........#"
    .ascii "#.*..############.....==..*....~~~~............#"
    .ascii "#...*#==========#.....==....~~~~~~~~~~,...*.,..#"
    .ascii "#....#==========#.,...==.*.~~~~~~~~~~~~,.,.....#"
    .ascii "#....#==========#...,.==..~~~~~~~~~~~~~~....,.,#"
    .ascii "#,...#==========#.....==.~~~~~~~~~~~~~~~~..,...#"
    .ascii "#,..,#==========#,....==,~~~~~~~~~~~~~~~~......#"
    .ascii "#..*.#==========#...,.==..~~~~~~~~~~~~~~.......#"
    .ascii "#....#==========#.....==...~~~~~~~~~~~~........#"
    .ascii "#..*.#####==#####....,==....~~~~~~~~~~,.....*..#"
    .ascii "#,.....,..==.......,..==...,...~~~~............#"
    .ascii "#......,,.==.......,..==.,...*......,......,...#"
    .ascii "#,........==..,....,..==...............,...,,..#"
    .ascii "#.============================================.#"
    .ascii "#.============================================,#"
    .ascii "#.....,...,.......*...==...,.......==.......*..#"
    .ascii "#..,.*..........,.....==.**.,..,.,.==,.........#"
    .ascii "#.....,.............,.==....*......==..........#"
    .ascii "#,.......~~~~~~.*..,,.==......*...,==...,......#"
    .ascii "#.,...,.~~~~~~~~....,.==,....@@@@@@==@@@@@@....#"
    .ascii "#,.....~~~~~~~~~~.....==..,..@*...,,....,.@...,#"
    .ascii "#.*.*,~~~~~~~~~~~~,...==....,@.......,..,.@.,..#"
    .ascii "#.....~~~~~~~~~~~~...,==.....@............@...*#"
    .ascii "#......~~~~~~~~~~.*...==..*..@.....##.....@....#"
    .ascii "#.......~~~~~~~~......==..,..@..*.........@...*#"
    .ascii "#,..,....~~~~~~...*...==.....@...*........@....#"
    .ascii "#.....,......,,...*...==.....@............@..,.#"
    .ascii "#...,........,..,.....==.,...@@@@@@@@@@@@@@....#"
    .ascii "#.....,...,.,.........==.....*.,..............,#"
    .ascii "#*....,......*...,,.*.==*,....,....,.......,,..#"
    .ascii "#....,................,.................,.....,#"
    .ascii "################################################"
    .if . - map_text - MAP_W * MAP_H
    .error "el mapa no mide MAP_W x MAP_H"
    .endif

    .bss
    .balign 4
map:                                    /* un zxv_tilemap: lo rellena main */
    .skip ZXV_TILEMAP_SIZE
duck_spr:                               /* el sprite preparado */
    .skip ZXV_SPR_SIZE(SPR, SPR)
cells:
    .skip 2 * MAP_W * MAP_H

/* --- El programa ------------------------------------------------------------- */

/* s0, s1: dónde está el pato en el mapa, en píxeles
 * s2: ZXV_FLIP_H si mira a la izquierda, o 0
 * s3: la página en la que se dibuja
 * s4, s5: la esquina del mapa que se ve
 * s6: hacia dónde anda, con los bits del mando */
    .text
    .globl main
main:
    addi sp, sp, -32
    sw ra, 28(sp)
    sw s0, 24(sp)
    sw s1, 20(sp)
    sw s2, 16(sp)
    sw s3, 12(sp)
    sw s4, 8(sp)
    sw s5, 4(sp)
    sw s6, 0(sp)

    li a0, 0
    ZXV_CALL(ZXV_API_SET_MODE)          # set_mode(0)

    /* Las letras del mapa, a celdas: una celda es el número del tile. */
    la t0, map_text
    la t1, cells
    li t2, MAP_W * MAP_H
1:  lbu t3, 0(t0)
    la t4, legend
    li t5, -1
2:  addi t5, t5, 1                      # t5 = el sitio de la letra
    lbu t6, 0(t4)
    addi t4, t4, 1
    bne t6, t3, 2b
    sh t5, 0(t1)
    addi t0, t0, 1
    addi t1, t1, 2
    addi t2, t2, -1
    bnez t2, 1b

    /* El zxv_tilemap, campo a campo. */
    la t0, map
    la t1, cells
    sw t1, ZXV_TM_CELLS(t0)
    li t1, MAP_W
    sh t1, ZXV_TM_W(t0)
    li t1, MAP_H
    sh t1, ZXV_TM_H(t0)
    la t1, tiles
    sw t1, ZXV_TM_TILES(t0)
    li t1, 8
    sb t1, ZXV_TM_SIZE(t0)
    sb zero, ZXV_TM_FLAGS(t0)           # no se repite

    la a0, duck_bmp
    li a1, 0
    li a2, 0
    li a3, SPR
    li a4, SPR
    la a5, duck_spr
    ZXV_CALL(ZXV_API_SPR_PREPARE)       # spr_prepare(bitmap, 0, 0, 16, 16, sprite)

    li s0, 22 * 8                       # en el cruce de los caminos
    li s1, 17 * 8
    li s2, 0
    li s3, 1                            # se ve la página 0: se dibuja en la 1

frame:
    mv a0, s3
    ZXV_CALL(ZXV_API_GFX_DRAW_PAGE)     # gfx_draw_page(página)

    /* Lo que se ve: el pato en el centro, sin salirse del mapa. */
    li t2, MAP_W * 8 - SCR_W
    addi s4, s0, SPR / 2 - SCR_W / 2
    max s4, s4, zero
    min s4, s4, t2
    li t2, MAP_H * 8 - SCR_H
    addi s5, s1, SPR / 2 - SCR_H / 2
    max s5, s5, zero
    min s5, s5, t2

    la a0, map
    mv a1, s4
    mv a2, s5
    li a3, 0
    li a4, 0
    li a5, SCR_W
    li a6, SCR_H
    li a7, ZXV_MAP_ALL
    ZXV_CALL(ZXV_API_MAP_DRAW)          # map_draw(mapa, desde x, y, en x, y, ancho, alto, todo)

    la a0, duck_spr
    sub a1, s0, s4
    sub a2, s1, s5
    mv a3, s2
    li a4, 0                            # con sus colores
    ZXV_CALL(ZXV_API_SPR_DRAW)          # spr_draw(sprite, x, y, opciones, colores)

    mv a0, s3
    ZXV_CALL(ZXV_API_SET_PAGE)          # se verá desde el VBLANK
    ZXV_CALL(ZXV_API_WAIT_VBLANK)
    xori s3, s3, 1                      # y la siguiente, en la otra

    ZXV_CALL(ZXV_API_KEY_GET)           # a0 = tecla, o -1
    bltz a0, 1f
    li t0, K_FIRST
    bltu a0, t0, done
    li t0, K_LAST
    bgtu a0, t0, done                   # no es un cursor: se acabó
1:
    /* Hacia dónde: el mando y los cursores pulsados. KEYMAP lleva un bit por
     * código HID, y los de los cursores (0x4F a 0x52) van en el mismo orden
     * que los del mando: derecha, izquierda, abajo y arriba. */
    li t0, ZXV_I_JOY0
    lhu s6, 0(t0)
    andi t1, s6, ZXV_JOY_FIRE1
    bnez t1, done
    li t0, ZXV_I_KEYMAP
    lbu t1, 0x4F / 8(t0)
    srli t1, t1, 7
    or s6, s6, t1
    lbu t1, 0x50 / 8(t0)
    andi t1, t1, 7
    slli t1, t1, 1
    or s6, s6, t1

    /* Primero en horizontal y luego en vertical: así, contra un muro, se
     * desliza por él. */
    mv a0, s0
    andi t0, s6, ZXV_JOY_RIGHT
    beqz t0, 1f
    addi a0, a0, STEP
    li s2, 0
1:  andi t0, s6, ZXV_JOY_LEFT
    beqz t0, 1f
    addi a0, a0, -STEP
    li s2, ZXV_FLIP_H
1:  mv a1, s1
    call try_move
    mv a0, s0
    mv a1, s1
    andi t0, s6, ZXV_JOY_DOWN
    beqz t0, 1f
    addi a1, a1, STEP
1:  andi t0, s6, ZXV_JOY_UP
    beqz t0, 1f
    addi a1, a1, -STEP
1:  call try_move
    j frame

done:
    li a0, 0                            # se ve y se dibuja en la página 0
    ZXV_CALL(ZXV_API_SET_PAGE)
    li a0, 0
    ZXV_CALL(ZXV_API_GFX_DRAW_PAGE)
    li a0, 0                            # main devuelve 0: ha acabado bien
    lw s6, 0(sp)
    lw s5, 4(sp)
    lw s4, 8(sp)
    lw s3, 12(sp)
    lw s2, 16(sp)
    lw s1, 20(sp)
    lw s0, 24(sp)
    lw ra, 28(sp)
    addi sp, sp, 32
    ret

/* Lleva el pato a (a0, a1) si ahí cabe: si no hay nada sólido en las cuatro
 * esquinas de sus pies (de 3 a 12 a lo ancho y de 9 a 15 a lo alto). */
try_move:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw a0, 8(sp)
    sw a1, 4(sp)
    addi a0, a0, 3
    addi a1, a1, 9
    call solid
    bnez a0, 1f
    lw a0, 8(sp)
    lw a1, 4(sp)
    addi a0, a0, 12
    addi a1, a1, 9
    call solid
    bnez a0, 1f
    lw a0, 8(sp)
    lw a1, 4(sp)
    addi a0, a0, 3
    addi a1, a1, 15
    call solid
    bnez a0, 1f
    lw a0, 8(sp)
    lw a1, 4(sp)
    addi a0, a0, 12
    addi a1, a1, 15
    call solid
    bnez a0, 1f
    lw s0, 8(sp)                        # cabe: ahí se queda
    lw s1, 4(sp)
1:  lw ra, 12(sp)
    addi sp, sp, 16
    ret

/* a0 = 1 si el tile del punto (a0, a1) del mapa no se puede pisar, o 0. */
solid:
    addi sp, sp, -16
    sw ra, 12(sp)
    mv a2, a1
    mv a1, a0
    la a0, map
    ZXV_CALL(ZXV_API_MAP_CELL)          # map_cell(mapa, x, y)
    li t0, ZXV_CELL_TILE
    and a0, a0, t0                      # sin sus atributos
    sltiu a0, a0, FIRST_SOLID
    xori a0, a0, 1
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
