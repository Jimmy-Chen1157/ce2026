#include "params.h"

.syntax unified
.thumb

#define ASM_NAME(s) KYBER_NAMESPACE(s)

.equ ASM_N, 256
.equ ASM_Q, 3329
.equ ASM_QINV, 62209         /* low 16 bits of -3327 */
.equ ASM_NEG_Q, 62207        /* low 16 bits of -3329 */
.equ BARRETT_C, ((((1 << 26) + ASM_Q/2) / ASM_Q) << 6)

.section .rodata
.align 2
.global ASM_NAME(zetas)
.type ASM_NAME(zetas), %object
ASM_NAME(zetas):
  .short -1044, -758, -359, -1517, 1493, 1422, 287, 202
  .short -171, 622, 1577, 182, 962, -1202, -1474, 1468
  .short 573, -1325, 264, 383, -829, 1458, -1602, -130
  .short -681, 1017, 732, 608, -1542, 411, -205, -1571
  .short 1223, 652, -552, 1015, -1293, 1491, -282, -1544
  .short 516, -8, -320, -666, -1618, -1162, 126, 1469
  .short -853, -90, -271, 830, 107, -1421, -247, -951
  .short -398, 961, -1508, -725, 448, -1065, 677, -1275
  .short -1103, 430, 555, 843, -1251, 871, 1550, 105
  .short 422, 587, 177, -235, -291, -460, 1574, 1653
  .short -246, 778, 1159, -147, -777, 1483, -602, 1119
  .short -1590, 644, -872, 349, 418, 329, -156, -75
  .short 817, 1097, 603, 610, 1322, -1285, -1465, 384
  .short -1215, -136, 1218, -1335, -874, 220, -1187, -1659
  .short -1185, -1530, -1278, 794, -1510, -854, -870, 478
  .short -108, -308, 996, 991, 958, -1460, 1522, 1628
.size ASM_NAME(zetas), .-ASM_NAME(zetas)

/* Twiddle order used by the layer-merged Cortex-M4 NTT. */
.align 2
.global ASM_NAME(zetas_asm)
.type ASM_NAME(zetas_asm), %object
ASM_NAME(zetas_asm):
  .short 2571, 2970, 1812, 1493, 3158, 622, 1422, 1577
  .short 182, 287, 962, 2127, 202, 1855, 1468, 573
  .short 1223, 652, 2004, 2777, 1015, 264, 2036, 1491
  .short 383, 3047, 1785, 2500, 516, 3321, 1458, 3009
  .short 2663, 1727, 1711, 2167, 3199, 126, 1469, 2648
  .short 2476, 3239, 1017, 3058, 830, 732, 107, 1908
  .short 608, 3082, 2378, 1787, 2931, 961, 411, 1821
  .short 2604, 3124, 448, 2264, 1758, 677, 2054, 2226
  .short 430, 555, 843, 2078, 871, 1550, 105, 422
  .short 587, 177, 3094, 3038, 2869, 1574, 1653, 3083
  .short 778, 1159, 3182, 2552, 1483, 2727, 1119, 1739
  .short 644, 2457, 349, 418, 329, 3173, 3254, 817
  .short 1097, 603, 610, 1322, 2044, 1864, 384, 2114
  .short 3193, 1218, 1994, 2455, 220, 2142, 1670, 2144
  .short 1799, 2051, 794, 1819, 2475, 2459, 478, 3221
  .short 3021, 996, 991, 958, 1869, 1522, 1628
.size ASM_NAME(zetas_asm), .-ASM_NAME(zetas_asm)

.align 2
.global ASM_NAME(zetas_inv_asm)
.type ASM_NAME(zetas_inv_asm), %object
ASM_NAME(zetas_inv_asm):
  .short 1701, 1807, 1460, 2371, 2338, 2333, 308, 108
  .short 2851, 870, 854, 1510, 2535, 1278, 1530, 1185
  .short 1659, 1187, 3109, 874, 1335, 2111, 136, 1215
  .short 2945, 1465, 1285, 2007, 2719, 2726, 2232, 2512
  .short 75, 156, 3000, 2911, 2980, 872, 2685, 1590
  .short 2210, 602, 1846, 777, 147, 2170, 2551, 246
  .short 1676, 1755, 460, 291, 235, 3152, 2742, 2907
  .short 3224, 1779, 2458, 1251, 2486, 2774, 2899, 1103
  .short 1275, 2652, 1571, 1065, 2881, 205, 725, 1508
  .short 2918, 2368, 398, 1542, 951, 247, 2721, 1421
  .short 3222, 2597, 2499, 271, 2312, 90, 853, 681
  .short 1860, 3203, 130, 1162, 1618, 1602, 666, 320
  .short 1871, 8, 2813, 829, 1544, 282, 2946, 1838
  .short 1293, 3065, 2314, 552, 1325, 2677, 2106, 2756
  .short 1861, 1474, 3127, 1202, 2367, 3042, 3147, 1752
  .short 1907, 2707, 171, 1836, 1517, 359, 758, 1441
.size ASM_NAME(zetas_inv_asm), .-ASM_NAME(zetas_inv_asm)

.section .text
.align 2

/* Two packed 16-bit Montgomery products leave the unreduced upper lane in
 * place; PKHTB joins the reduced high halves before the packed butterfly. */
.macro montgomery q, qinv, a, tmp
  smulbb \tmp, \a, \qinv
  smulbb \tmp, \tmp, \q
  usub16 \tmp, \a, \tmp
.endm

.macro doublebarrett a, tmp, tmp2, q, barrettconst
  smulbt \tmp, \a, \barrettconst
  smultt \tmp2, \a, \barrettconst
  asr \tmp, \tmp, #26
  asr \tmp2, \tmp2, #26
  smulbb \tmp, \tmp, \q
  smulbb \tmp2, \tmp2, \q
  pkhbt \tmp, \tmp, \tmp2, lsl #16
  usub16 \a, \a, \tmp
.endm

.macro doublebutterfly_nobarrett tb, a0, a1, twiddle, tmp, tmp2, q, qinv
  smulb\tb \tmp, \a1, \twiddle
  smult\tb \a1, \a1, \twiddle
  montgomery \q, \qinv, \tmp, \tmp2
  montgomery \q, \qinv, \a1, \tmp
  pkhtb \tmp2, \tmp, \tmp2, asr #16
  usub16 \a1, \a0, \tmp2
  uadd16 \a0, \a0, \tmp2
.endm

.macro doubleinvbutterfly_nobarrett tb, a0, a1, twiddle, tmp, tmp2, q, qinv
  usub16 \tmp, \a0, \a1
  uadd16 \a0, \a0, \a1
  smulb\tb \a1, \tmp, \twiddle
  smult\tb \tmp, \tmp, \twiddle
  montgomery \q, \qinv, \a1, \tmp2
  montgomery \q, \qinv, \tmp, \a1
  pkhtb \a1, \a1, \tmp2, asr #16
.endm

.macro doubleinvbutterfly_barrett tb, a0, a1, twiddle, tmp, tmp2, q, qinv, barrettconst
  doubleinvbutterfly_nobarrett \tb, \a0, \a1, \twiddle, \tmp, \tmp2, \q, \qinv
  doublebarrett \a0, \tmp, \tmp2, \q, \barrettconst
.endm

.macro fqmulprecomp a, twiddle, tmp, tmp2, q, qinv
  smulbt \tmp, \a, \twiddle
  smultt \a, \a, \twiddle
  montgomery \q, \qinv, \a, \tmp2
  montgomery \q, \qinv, \tmp, \a
  pkhtb \a, \tmp2, \a, asr #16
.endm

.global ASM_NAME(ntt)
.type ASM_NAME(ntt), %function
.thumb_func
ASM_NAME(ntt):
  ldr r1, =ASM_NAME(zetas_asm)
  b .Lntt_fast
  .ltorg

.Lntt_fast:
  push {r4-r11, lr}
  /* ABI aliases used by the packed, layer-merged butterflies. */
  poly .req r0
  twiddle_ptr .req r1
  loopctr .req r2
  poly0 .req r3
  poly1 .req r4
  poly2 .req r5
  poly3 .req r6
  twiddle2 .req r7
  tmp3 .req r8
  tmp2 .req r9
  tmp .req r10
  twiddle .req r11
  qinv .req r12
  q .req r14
  barrettconst .req r12

  movw q, #3329
  movw qinv, #62209
  movt barrettconst, #20159

  /* Merge NTT layers 7+6. */
  mov loopctr, #32
  ldrh twiddle, [twiddle_ptr], #2
  ldr twiddle2, [twiddle_ptr], #4
.Lntt_l76:
  ldr.w poly0, [poly]
  ldr.w poly1, [poly, #128]
  ldr.w poly2, [poly, #256]
  ldr.w poly3, [poly, #384]
  doublebutterfly_nobarrett b, poly0, poly2, twiddle, tmp, tmp2, q, qinv
  doublebutterfly_nobarrett b, poly1, poly3, twiddle, tmp, tmp2, q, qinv
  doublebutterfly_nobarrett b, poly0, poly1, twiddle2, tmp, tmp2, q, qinv
  doublebutterfly_nobarrett t, poly2, poly3, twiddle2, tmp, tmp2, q, qinv
  str.w poly1, [poly, #128]
  str.w poly2, [poly, #256]
  str.w poly3, [poly, #384]
  str.w poly0, [poly], #4
  subs.w loopctr, #1
  bne.w .Lntt_l76
  sub.w poly, #128

  /* Merge layers 5+4. */
  .rept 4
    mov loopctr, #8
    ldrh twiddle, [twiddle_ptr], #2
    ldr twiddle2, [twiddle_ptr], #4
  1:
    ldr.w poly0, [poly]
    ldr.w poly1, [poly, #32]
    ldr.w poly2, [poly, #64]
    ldr.w poly3, [poly, #96]
    doublebutterfly_nobarrett b, poly0, poly2, twiddle, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett b, poly1, poly3, twiddle, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett b, poly0, poly1, twiddle2, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett t, poly2, poly3, twiddle2, tmp, tmp2, q, qinv
    str.w poly1, [poly, #32]
    str.w poly2, [poly, #64]
    str.w poly3, [poly, #96]
    str.w poly0, [poly], #4
    subs.w loopctr, #1
    bne.w 1b
    add.w poly, #96
  .endr
  sub.w poly, #512

  /* Merge layers 3+2. */
  mov loopctr, #16
.Lntt_l32:
  ldrh twiddle, [twiddle_ptr], #2
  ldr twiddle2, [twiddle_ptr], #4
  .rept 2
    ldr.w poly0, [poly]
    ldr.w poly1, [poly, #8]
    ldr.w poly2, [poly, #16]
    ldr.w poly3, [poly, #24]
    doublebutterfly_nobarrett b, poly0, poly2, twiddle, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett b, poly1, poly3, twiddle, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett b, poly0, poly1, twiddle2, tmp, tmp2, q, qinv
    doublebutterfly_nobarrett t, poly2, poly3, twiddle2, tmp, tmp2, q, qinv
    str.w poly1, [poly, #8]
    str.w poly2, [poly, #16]
    str.w poly3, [poly, #24]
    str.w poly0, [poly], #4
  .endr
  add.w poly, #24
  subs.w loopctr, #1
  bne.w .Lntt_l32
  sub.w poly, #512

  /* Layer 1. Layer 0 is represented by the base multiplication. */
  mov loopctr, #32
.Lntt_l1:
  ldr twiddle, [twiddle_ptr], #4
  ldr poly0, [poly]
  ldr poly1, [poly, #4]
  ldr poly2, [poly, #8]
  ldr poly3, [poly, #12]
  doublebutterfly_nobarrett b, poly0, poly1, twiddle, tmp, tmp2, q, qinv
  doublebutterfly_nobarrett t, poly2, poly3, twiddle, tmp, tmp2, q, qinv
  doublebarrett poly0, tmp, tmp2, q, barrettconst
  doublebarrett poly1, tmp, tmp2, q, barrettconst
  doublebarrett poly2, tmp, tmp2, q, barrettconst
  doublebarrett poly3, tmp, tmp2, q, barrettconst
  str.w poly1, [poly, #4]
  str.w poly2, [poly, #8]
  str.w poly3, [poly, #12]
  str.w poly0, [poly], #16
  subs.w loopctr, #1
  bne.w .Lntt_l1
  pop {r4-r11, pc}
.size ASM_NAME(ntt), .-ASM_NAME(ntt)

.global ASM_NAME(invntt)
.type ASM_NAME(invntt), %function
.thumb_func
ASM_NAME(invntt):
  ldr r1, =ASM_NAME(zetas_inv_asm)
  b .Linvt_fast
  .ltorg

.Linvt_fast:
  push {r4-r11, lr}
  poly .req r0
  twiddle_ptr .req r1
  loopctr .req r2
  poly0 .req r3
  poly1 .req r4
  poly2 .req r5
  poly3 .req r6
  twiddle2 .req r7
  tmp3 .req r8
  tmp2 .req r9
  tmp .req r10
  twiddle .req r11
  qinv .req r12
  barrettconst .req r12
  q .req r14

  movw q, #3329
  movt q, #3329
  movw qinv, #62209
  movt barrettconst, #20159

  /* Layer 1. */
  mov loopctr, #32
.Linvt_l1:
  ldr twiddle, [twiddle_ptr], #4
  ldr poly0, [poly]
  ldr poly1, [poly, #4]
  ldr poly2, [poly, #8]
  ldr poly3, [poly, #12]
  doubleinvbutterfly_nobarrett b, poly0, poly1, twiddle, tmp, tmp2, q, qinv
  doubleinvbutterfly_nobarrett t, poly2, poly3, twiddle, tmp, tmp2, q, qinv
  str.w poly1, [poly, #4]
  str.w poly2, [poly, #8]
  str.w poly3, [poly, #12]
  str.w poly0, [poly], #16
  subs.w loopctr, #1
  bne.w .Linvt_l1
  sub poly, #512

  /* Merge layers 2+3. */
  mov loopctr, #16
.Linvt_l23:
  ldr twiddle, [twiddle_ptr], #4
  ldrh twiddle2, [twiddle_ptr], #2
  .rept 2
    ldr poly0, [poly]
    ldr poly1, [poly, #8]
    ldr poly2, [poly, #16]
    ldr poly3, [poly, #24]
    doubleinvbutterfly_nobarrett b, poly0, poly1, twiddle, tmp, tmp2, q, qinv
    doubleinvbutterfly_nobarrett t, poly2, poly3, twiddle, tmp, tmp2, q, qinv
    doubleinvbutterfly_barrett b, poly0, poly2, twiddle2, tmp, tmp2, q, qinv, barrettconst
    doubleinvbutterfly_barrett b, poly1, poly3, twiddle2, tmp, tmp2, q, qinv, barrettconst
    str.w poly1, [poly, #8]
    str.w poly2, [poly, #16]
    str.w poly3, [poly, #24]
    str.w poly0, [poly], #4
  .endr
  add poly, #24
  subs.w loopctr, #1
  bne.w .Linvt_l23
  sub poly, #512

  /* Merge layers 4+5. */
  .rept 4
    ldr twiddle, [twiddle_ptr], #4
    ldrh twiddle2, [twiddle_ptr], #2
    mov loopctr, #8
  1:
    ldr poly0, [poly]
    ldr poly1, [poly, #32]
    ldr poly2, [poly, #64]
    ldr poly3, [poly, #96]
    doubleinvbutterfly_nobarrett b, poly0, poly1, twiddle, tmp, tmp2, q, qinv
    doubleinvbutterfly_nobarrett t, poly2, poly3, twiddle, tmp, tmp2, q, qinv
    doubleinvbutterfly_barrett b, poly0, poly2, twiddle2, tmp, tmp2, q, qinv, barrettconst
    doubleinvbutterfly_barrett b, poly1, poly3, twiddle2, tmp, tmp2, q, qinv, barrettconst
    str.w poly1, [poly, #32]
    str.w poly2, [poly, #64]
    str.w poly3, [poly, #96]
    str.w poly0, [poly], #4
    subs.w loopctr, #1
    bne.w 1b
    add poly, #96
  .endr

  mov tmp3, #256
  sub poly, #512

  /* Merge layers 6+7, including the final inverse-twiddle scaling. */
  ldr twiddle, [twiddle_ptr], #4
  ldr twiddle2, [twiddle_ptr], #4
  mov loopctr, #32
.Linvt_l67:
  ldr.w poly0, [poly]
  ldr.w poly1, [poly, #128]
  ldr.w poly2, [poly, #256]
  ldr.w poly3, [poly, #384]
  doubleinvbutterfly_nobarrett b, poly0, poly1, twiddle, tmp, tmp2, q, qinv
  doubleinvbutterfly_nobarrett t, poly2, poly3, twiddle, tmp, tmp2, q, qinv
  doubleinvbutterfly_barrett b, poly0, poly2, twiddle2, tmp, tmp2, q, qinv, barrettconst
  doubleinvbutterfly_barrett b, poly1, poly3, twiddle2, tmp, tmp2, q, qinv, barrettconst
  fqmulprecomp poly0, twiddle2, tmp, tmp2, q, qinv
  fqmulprecomp poly1, twiddle2, tmp, tmp2, q, qinv
  fqmulprecomp poly2, twiddle2, tmp, tmp2, q, qinv
  fqmulprecomp poly3, twiddle2, tmp, tmp2, q, qinv
  str.w poly1, [poly, #128]
  str.w poly2, [poly, #256]
  str.w poly3, [poly, #384]
  str.w poly0, [poly], #4
  subs.w loopctr, #1
  bne.w .Linvt_l67
  pop {r4-r11, pc}
.size ASM_NAME(invntt), .-ASM_NAME(invntt)

/* Kept as an ABI entry point; poly multiplication uses the inlined C form. */
.align 2
.global ASM_NAME(basemul)
.type ASM_NAME(basemul), %function
.thumb_func
ASM_NAME(basemul):
  push {r4-r7, lr}
  movw r4, #ASM_QINV
  movw r5, #ASM_NEG_Q

  ldrsh r6, [r1, #2]
  ldrsh r7, [r2, #2]
  smulbb r6, r6, r7
  smulbb r7, r6, r4
  smlabb r6, r7, r5, r6
  asrs r6, r6, #16
  smulbb r6, r6, r3
  smulbb r7, r6, r4
  smlabb r6, r7, r5, r6
  asrs r6, r6, #16
  strh r6, [r0]

  ldrsh r6, [r1]
  ldrsh r7, [r2]
  smulbb r6, r6, r7
  smulbb r7, r6, r4
  smlabb r6, r7, r5, r6
  asrs r6, r6, #16
  ldrsh r7, [r0]
  adds r6, r6, r7
  strh r6, [r0]

  ldrsh r6, [r1]
  ldrsh r7, [r2, #2]
  smulbb r6, r6, r7
  smulbb r7, r6, r4
  smlabb r6, r7, r5, r6
  asrs r6, r6, #16
  strh r6, [r0, #2]

  ldrsh r6, [r1, #2]
  ldrsh r7, [r2]
  smulbb r6, r6, r7
  smulbb r7, r6, r4
  smlabb r6, r7, r5, r6
  asrs r6, r6, #16
  ldrsh r7, [r0, #2]
  adds r6, r6, r7
  strh r6, [r0, #2]

  pop {r4-r7, pc}
.size ASM_NAME(basemul), .-ASM_NAME(basemul)

/* Batched base multiplication adapted from the Cortex-M4 DSP kernel in pqm4:
 * https://github.com/masked-kyber-m4/mkm4/blob/main/crypto_kem/kyber768/m4/fastbasemul.S
 * Process both quadratic components with packed halfword instructions. */
.global ASM_NAME(poly_basemul_asm)
.type ASM_NAME(poly_basemul_asm), %function
.align 2
.thumb_func
ASM_NAME(poly_basemul_asm):
  push {r4-r11, lr}
  bm_rptr    .req r0
  bm_aptr    .req r1
  bm_bptr    .req r2
  bm_zetaptr .req r3
  bm_poly0   .req r4
  bm_poly1   .req r6
  bm_poly2   .req r5
  bm_poly3   .req r7
  bm_q       .req r8
  bm_qinv    .req r8
  bm_tmp     .req r9
  bm_tmp2    .req r10
  bm_tmp3    .req r11
  bm_zeta    .req r12
  bm_loop    .req r14

  movw bm_q, #3329
  movt bm_qinv, #3327
  movw bm_loop, #64
1:
  ldr bm_poly0, [bm_aptr], #4
  ldr bm_poly1, [bm_bptr], #4
  ldr bm_poly2, [bm_aptr], #4
  ldr bm_poly3, [bm_bptr], #4
  ldrh bm_zeta, [bm_zetaptr], #2

  /* Pair at coefficients 4*i and 4*i+1. */
  smultt bm_tmp, bm_poly0, bm_poly1
  smulbt bm_tmp2, bm_tmp, bm_qinv
  smlabb bm_tmp2, bm_q, bm_tmp2, bm_tmp
  smultb bm_tmp2, bm_tmp2, bm_zeta
  smlabb bm_tmp2, bm_poly0, bm_poly1, bm_tmp2
  smulbt bm_tmp, bm_tmp2, bm_qinv
  smlabb bm_tmp, bm_q, bm_tmp, bm_tmp2
  smuadx bm_tmp2, bm_poly0, bm_poly1
  smulbt bm_tmp3, bm_tmp2, bm_qinv
  smlabb bm_tmp3, bm_q, bm_tmp3, bm_tmp2
  pkhtb bm_tmp, bm_tmp3, bm_tmp, asr #16
  str bm_tmp, [bm_rptr], #4

  /* Pair at coefficients 4*i+2 and 4*i+3 uses -zeta. */
  neg bm_zeta, bm_zeta
  smultt bm_tmp, bm_poly2, bm_poly3
  smulbt bm_tmp2, bm_tmp, bm_qinv
  smlabb bm_tmp2, bm_q, bm_tmp2, bm_tmp
  smultb bm_tmp2, bm_tmp2, bm_zeta
  smlabb bm_tmp2, bm_poly2, bm_poly3, bm_tmp2
  smulbt bm_tmp, bm_tmp2, bm_qinv
  smlabb bm_tmp, bm_q, bm_tmp, bm_tmp2
  smuadx bm_tmp2, bm_poly2, bm_poly3
  smulbt bm_tmp3, bm_tmp2, bm_qinv
  smlabb bm_tmp3, bm_q, bm_tmp3, bm_tmp2
  pkhtb bm_tmp, bm_tmp3, bm_tmp, asr #16
  str bm_tmp, [bm_rptr], #4

  subs.w bm_loop, #1
  bne.w 1b
  pop {r4-r11, pc}
.size ASM_NAME(poly_basemul_asm), .-ASM_NAME(poly_basemul_asm)

/* Two coefficients per iteration for the polynomial vector accumulations. */
.global ASM_NAME(poly_add_asm)
.type ASM_NAME(poly_add_asm), %function
.align 2
.thumb_func
ASM_NAME(poly_add_asm):
  push {r4, lr}
  movw r12, #128
1:
  ldr r3, [r1], #4
  ldr r4, [r2], #4
  uadd16 r3, r3, r4
  str r3, [r0], #4
  subs r12, r12, #1
  bne 1b
  pop {r4, pc}
.size ASM_NAME(poly_add_asm), .-ASM_NAME(poly_add_asm)

.global ASM_NAME(poly_sub_asm)
.type ASM_NAME(poly_sub_asm), %function
.align 2
.thumb_func
ASM_NAME(poly_sub_asm):
  push {r4, lr}
  movw r12, #128
1:
  ldr r3, [r1], #4
  ldr r4, [r2], #4
  usub16 r3, r3, r4
  str r3, [r0], #4
  subs r12, r12, #1
  bne 1b
  pop {r4, pc}
.size ASM_NAME(poly_sub_asm), .-ASM_NAME(poly_sub_asm)

/* Keep the M4 Keccak implementation in the assembly object already linked
 * by this project; its permutation entry point is called from fips202.c. */
#include "keccak_m4.S"

.section .note.GNU-stack,"",%progbits
