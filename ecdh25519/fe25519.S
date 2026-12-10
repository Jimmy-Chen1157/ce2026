.syntax unified
.thumb
.text

.align  4
.global fe25519_add
.type   fe25519_add, %function
fe25519_add:
    stmdb.w   sp!, {r4-r6}
    mov.w     r4, r0                  /* output */
    mov.w     r5, r1                  /* x */
    mov.w     r6, r2                  /* y */

.rept 5
    ldrd    r0, r2, [r5], #8
    ldrd    r1, r3, [r6], #8
    adds.w  r0, r0, r1
    adcs.w  r2, r2, r3
    strd    r0, r2, [r4], #8
.endr

    ldmia.w  sp!, {r4-r6}
    bx      lr

.align  4
.global fe25519_cmov 
.type   fe25519_cmov, %function
fe25519_cmov:
    stmdb.w   sp!, {r4-r8}
    rsb       r2, r2, #0  /* mask */

.rept 5
    ldrd      r4, r5, [r0]
    ldrd      r6, r7, [r1], #8

    eor       r8, r4, r6
    and       r8, r8, r2
    eor       r4, r4, r8

    eor       r8, r5, r7
    and       r8, r8, r2
    eor       r5, r5, r8

    strd      r4, r5, [r0], #8
.endr

    ldmia.w   sp!, {r4-r8}
    bx        lr