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
    ldr     r0, [r5], #4
    ldr     r1, [r6], #4
    adds.w    r0, r0, r1
    ldr     r2, [r5], #4
    ldr     r3, [r6], #4
    adcs.w    r2, r2, r3
    str     r0, [r4], #4
    str     r2, [r4], #4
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
    ldr.w       r4, [r0]
    ldr.w       r5, [r0, #4]
    ldr.w       r6, [r1]
    ldr.w       r7, [r1, #4]

    eor       r8, r4, r6
    and       r8, r8, r2
    eor       r4, r4, r8

    eor       r8, r5, r7
    and       r8, r8, r2
    eor       r5, r5, r8

    str.w     r4, [r0], #4
    str.w     r5, [r0], #4
    add       r1, r1, #8
.endr

    ldmia.w   sp!, {r4-r8}
    bx        lr