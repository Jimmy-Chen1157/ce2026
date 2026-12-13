.syntax unified
.thumb
.text

.align  2
.global fe25519_add
.type   fe25519_add, %function
fe25519_add:
	vmov      s0, r4
	vmov      s1, r5
	vmov      s2, r6
	vmov 	  s3, r7
	vmov      s4, r8
	vmov	  s5, r9
	vmov	  s6, r10
	vmov	  s7, r11

    ldrd    r3, r4, [r1], #8
    ldrd    r5, r6, [r2], #8
	ldrd    r7, r8, [r1], #8
	ldrd    r9, r10, [r2], #8
	ldrd    r11, r12, [r1], #8
	adds.w  r3, r3, r5
	adcs.w  r4, r4, r6
	adds.w  r7, r7, r9
	adcs.w  r8, r8, r10
	ldrd    r5, r6, [r2], #8
	ldrd    r9, r10, [r1], #8
	adds.w  r11, r11, r5
	adcs.w  r12, r12, r6
	strd    r3, r4, [r0], #8
	strd    r7, r8, [r0], #8
	strd    r11, r12, [r0], #8
	ldrd    r3, r4, [r2], #8
	ldrd    r5, r6, [r1], #8
	ldrd	r7, r8, [r2], #8
	adds.w  r9, r9, r3
	adcs.w  r10, r10, r4
	adds.w  r5, r5, r7
	adcs.w  r6, r6, r8

	strd    r9, r10, [r0], #8
	strd    r5, r6, [r0], #8

	vmov    r4, s0
	vmov    r5, s1
	vmov    r6, s2
	vmov    r7, s3
	vmov	r8, s4
	vmov	r9, s5
	vmov	r10, s6
	vmov	r11, s7
    bx      lr

.align 2
.global fe25519_double
.type   fe25519_double, %function
fe25519_double:
	vmov      s0, r4
	vmov      s1, r5
	vmov      s2, r6
	vmov 	  s3, r7
	vmov      s4, r8
	vmov	  s5, r9
	vmov	  s6, r10
	vmov	  s7, r11

	ldrd      r3, r4, [r1], #8
	ldrd      r5, r6, [r1], #8
	ldrd      r7, r8, [r1], #8
	ldrd	  r9, r10, [r1], #8
	ldrd	  r11, r12, [r1], #8

	lsl       r4, r4, #1
	orr       r4, r4, r3, lsr #31
	lsl       r3, r3, #1
	lsl       r6, r6, #1
	orr       r6, r6, r5, lsr #31
	lsl       r5, r5, #1
	lsl       r8, r8, #1
	orr       r8, r8, r7, lsr #31
	lsl       r7, r7, #1
	lsl       r10, r10, #1
	orr       r10, r10, r9, lsr #31
	lsl       r9, r9, #1
	lsl       r12, r12, #1
	orr       r12, r12, r11, lsr #31
	lsl       r11, r11, #1

	strd	  r3, r4, [r0], #8
	strd	  r5, r6, [r0], #8
	strd	  r7, r8, [r0], #8
	strd	  r9, r10, [r0], #8
	strd	  r11, r12, [r0], #8

	vmov    r4, s0
	vmov    r5, s1
	vmov    r6, s2
	vmov    r7, s3
	vmov	r8, s4
	vmov	r9, s5
	vmov	r10, s6
	vmov	r11, s7

	bx      lr

.align  2
.global fe25519_cmov
.type   fe25519_cmov, %function
fe25519_cmov:
    vmov      s0, r4
    vmov      s1, r5
    vmov      s2, r6
    vmov      s3, r7
    vmov      s4, r8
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

    vmov      r4, s0
    vmov      r5, s1
    vmov      r6, s2
    vmov      r7, s3
    vmov      r8, s4
    bx        lr
.syntax unified
.thumb
.text

/* Adapted from Emil Lenngren's X25519-Cortex-M4 implementation.
 * Copyright (c) 2017, Emil Lenngren. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Source redistributions retain this notice, conditions, and disclaimer.
 * 2. Binary redistributions, except in Nordic/Dialog semiconductor products
 *    or software updates, reproduce this notice, conditions, and disclaimer
 *    in accompanying documentation and/or materials.
 * THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT EXPRESS OR IMPLIED WARRANTIES.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER BE LIABLE FOR ANY DAMAGES.
 */

/* C ABI wrappers: preserve AAPCS callee-saved registers and store the core's
 * register result into out[8]. The imported arithmetic cores use a private ABI.
 */
.align 2
.global fe25519_mul32_words
.type fe25519_mul32_words, %function
fe25519_mul32_words:
    vmov s0, r4
    vmov s1, r5
    vmov s2, r6
    vmov s3, r7
    vmov s4, r8
    vmov s5, r9
    vmov s6, r10
    vmov s7, r11
    vmov s8, r0
    mov r3, lr
    vmov s9, r3
    bl fe25519_mul32_core
    vmov r12, s8
    stmia r12, {r0-r7}
    vmov r4, s0
    vmov r5, s1
    vmov r6, s2
    vmov r7, s3
    vmov r8, s4
    vmov r9, s5
    vmov r10, s6
    vmov r11, s7
    vmov r3, s9
    bx r3
.size fe25519_mul32_words, .-fe25519_mul32_words

.align 2
.global fe25519_square32_words
.type fe25519_square32_words, %function
fe25519_square32_words:
    vmov s0, r4
    vmov s1, r5
    vmov s2, r6
    vmov s3, r7
    vmov s4, r8
    vmov s5, r9
    vmov s6, r10
    vmov s7, r11
    vmov s8, r0
    mov r3, lr
    vmov s9, r3
    ldmia r1, {r0-r7}
    bl fe25519_square32_core
    vmov r12, s8
    stmia r12, {r0-r7}
    vmov r4, s0
    vmov r5, s1
    vmov r6, s2
    vmov r7, s3
    vmov r8, s4
    vmov r9, s5
    vmov r10, s6
    vmov r11, s7
    vmov r3, s9
    bx r3
.size fe25519_square32_words, .-fe25519_square32_words

// input: *r1=a, *r2=b
// output: r0-r7
// clobbers all other registers
// cycles: 173
	.type fe25519_mul32_core, %function
fe25519_mul32_core:
	.global fe25519_mul32_core
	push {r2,lr}
	//frame push {lr}
	//frame address sp,8

	sub sp,#28
	//frame address sp,36
	ldm r2,{r2,r3,r4,r5}

	ldm r1!,{r0,r10,lr}
	umull r6,r11,r2,r0

	umull r7,r12,r3,r0
	umaal r7,r11,r2,r10

	push {r6,r7}
	//frame address sp,44

	umull r8,r6,r4,r0
	umaal r8,r11,r3,r10

	umull r9,r7,r5,r0
	umaal r9,r11,r4,r10

	umaal r11,r7,r5,r10

	umaal r8,r12,r2,lr
	umaal r9,r12,r3,lr
	umaal r11,r12,r4,lr
	umaal r12,r7,r5,lr

	ldm r1!,{r0,r10,lr}

	umaal r9,r6,r2,r0
	umaal r11,r6,r3,r0
	umaal r12,r6,r4,r0
	umaal r6,r7,r5,r0

	strd r8,r9,[sp,#8]

	mov r9,#0
	umaal r11,r9,r2,r10
	umaal r12,r9,r3,r10
	umaal r6,r9,r4,r10
	umaal r7,r9,r5,r10

	mov r10,#0
	umaal r12,r10,r2,lr
	umaal r6,r10,r3,lr
	umaal r7,r10,r4,lr
	umaal r9,r10,r5,lr

	ldr r8,[r1],#4
	mov lr,#0
	umaal lr,r6,r2,r8
	umaal r7,r6,r3,r8
	umaal r9,r6,r4,r8
	umaal r10,r6,r5,r8
	//_ _ _ _ _ 6 10 9| 7 | lr 12 11 _ _ _ _

	ldr r8,[r1],#-28
	mov r0,#0
	umaal r7,r0,r2,r8
	umaal r9,r0,r3,r8
	umaal r10,r0,r4,r8
	umaal r6,r0,r5,r8

	push {r0}
	//frame address sp,48

	//_ _ _ _ s 6 10 9| 7 | lr 12 11 _ _ _ _

	ldr r2,[sp,#40]
	adds r2,r2,#16
	ldm r2,{r2,r3,r4,r5}

	ldr r8,[r1],#4
	mov r0,#0
	umaal r11,r0,r2,r8
	str r11,[sp,#16+4]
	umaal r12,r0,r3,r8
	umaal lr,r0,r4,r8
	umaal r0,r7,r5,r8 // 7=carry for 9

	//_ _ _ _ s 6 10 9+7| 0 | lr 12 _ _ _ _ _
	ldr r8,[r1],#4
	mov r11,#0
	umaal r12,r11,r2,r8
	str r12,[sp,#20+4]
	umaal lr,r11,r3,r8
	umaal r0,r11,r4,r8
	umaal r11,r7,r5,r8 // 7=carry for 10

	//_ _ _ _ s 6 10+7 9+11| 0 | lr _ _ _ _ _ _

	ldr r8,[r1],#4
	mov r12,#0
	umaal lr,r12,r2,r8
	str lr,[sp,#24+4]
	umaal r0,r12,r3,r8
	umaal r11,r12,r4,r8
	umaal r10,r12,r5,r8 // 12=carry for 6

	//_ _ _ _ s 6+12 10+7 9+11| 0 | _ _ _ _ _ _ _

	ldr r8,[r1],#4
	mov lr,#0
	umaal r0,lr,r2,r8
	str r0,[sp,#28+4]
	umaal r11,lr,r3,r8
	umaal r10,lr,r4,r8
	umaal r6,lr,r5,r8 // lr=carry for saved

	//_ _ _ _ s+lr 6+12 10+7 9+11| _ | _ _ _ _ _ _ _

	ldm r1!,{r0,r8}
	umaal r11,r9,r2,r0
	str r11,[sp,#32+4]
	umaal r9,r10,r3,r0
	umaal r10,r6,r4,r0
	pop {r11}
	//frame address sp,44
	umaal r11,r6,r5,r0 // 6=carry for next

	//_ _ _ 6 11+lr 10+12 9+7 _ | _ | _ _ _ _ _ _ _

	umaal r9,r7,r2,r8
	umaal r10,r7,r3,r8
	umaal r11,r7,r4,r8
	umaal r6,r7,r5,r8

	ldm r1!,{r0,r8}
	umaal r10,r12,r2,r0
	umaal r11,r12,r3,r0
	umaal r6,r12,r4,r0
	umaal r7,r12,r5,r0

	umaal r11,lr,r2,r8
	umaal r6,lr,r3,r8
	umaal lr,r7,r4,r8
	umaal r7,r12,r5,r8

	// 12 7 lr 6 11 10 9 stack*9

	//now reduce

	ldrd r4,r5,[sp,#28]
	movs r3,#38
	mov r8,#0
	umaal r4,r8,r3,r12
	lsl r8,r8,#1
	orr r8,r8,r4, lsr #31
	and r12,r4,#0x7fffffff
	movs r4,#19
	mul r8,r8,r4

	pop {r0-r2}
	//frame address sp,32
	umaal r0,r8,r3,r5
	umaal r1,r8,r3,r9
	umaal r2,r8,r3,r10
	mov r9,#38
	pop {r3,r4}
	//frame address sp,24
	umaal r3,r8,r9,r11
	umaal r4,r8,r9,r6
	pop {r5,r6}
	//frame address sp,16
	umaal r5,r8,r9,lr
	umaal r6,r8,r9,r7
	add r7,r8,r12

	add sp,#12
	//frame address sp,4
	pop {pc}

	.size fe25519_mul32_core, .-fe25519_mul32_core

// input/result in (r0-r7)
// clobbers all other registers
// cycles: 115
	.type fe25519_square32_core, %function
fe25519_square32_core:
	.global fe25519_square32_core
	push {lr}
	//frame push {lr}
	sub sp,#20
	//frame address sp,24

	//mul 01, 00
	umull r9,r10,r0,r0
	umull r11,r12,r0,r1
	adds r11,r11,r11
	mov lr,#0
	umaal r10,r11,lr,lr

	//r9 r10 done
	//r12 carry for 3rd before col
	//r11+C carry for 3rd final col

	push {r9,r10}
	//frame address sp,32

	//mul 02, 11
	mov r8,#0
	umaal r8,r12,r0,r2
	adcs r8,r8,r8
	umaal r8,r11,r1,r1

	//r8 done (3rd col)
	//r12 carry for 4th before col
	//r11+C carry for 4th final col

	//mul 03, 12
	umull r9,r10,r0,r3
	umaal r9,r12,r1,r2
	adcs r9,r9,r9
	umaal r9,r11,lr,lr

	//r9 done (4th col)
	//r10+r12 carry for 5th before col
	//r11+C carry for 5th final col

	strd r8,r9,[sp,#8]

	//mul 04, 13, 22
	mov r9,#0
	umaal r9,r10,r0,r4
	umaal r9,r12,r1,r3
	adcs r9,r9,r9
	umaal r9,r11,r2,r2

	//r9 done (5th col)
	//r10+r12 carry for 6th before col
	//r11+C carry for 6th final col

	str r9,[sp,#16]

	//mul 05, 14, 23
	umull r9,r8,r0,r5
	umaal r9,r10,r1,r4
	umaal r9,r12,r2,r3
	adcs r9,r9,r9
	umaal r9,r11,lr,lr

	//r9 done (6th col)
	//r10+r12+r8 carry for 7th before col
	//r11+C carry for 7th final col

	str r9,[sp,#20]

	//mul 06, 15, 24, 33
	mov r9,#0
	umaal r9,r8,r1,r5
	umaal r9,r12,r2,r4
	umaal r9,r10,r0,r6
	adcs r9,r9,r9
	umaal r9,r11,r3,r3

	//r9 done (7th col)
	//r8+r10+r12 carry for 8th before col
	//r11+C carry for 8th final col

	str r9,[sp,#24]

	//mul 07, 16, 25, 34
	umull r0,r9,r0,r7
	umaal r0,r10,r1,r6
	umaal r0,r12,r2,r5
	umaal r0,r8,r3,r4
	adcs r0,r0,r0
	umaal r0,r11,lr,lr

	//r0 done (8th col)
	//r9+r8+r10+r12 carry for 9th before col
	//r11+C carry for 9th final col

	//mul 17, 26, 35, 44
	umaal r9,r8,r1,r7 //r1 is now dead
	umaal r9,r10,r2,r6
	umaal r12,r9,r3,r5
	adcs r12,r12,r12
	umaal r11,r12,r4,r4

	//r11 done (9th col)
	//r8+r10+r9 carry for 10th before col
	//r12+C carry for 10th final col

	//mul 27, 36, 45
	umaal r9,r8,r2,r7 //r2 is now dead
	umaal r10,r9,r3,r6
	movs r2,#0
	umaal r10,r2,r4,r5
	adcs r10,r10,r10
	umaal r12,r10,lr,lr

	//r12 done (10th col)
	//r8+r9+r2 carry for 11th before col
	//r10+C carry for 11th final col

	//mul 37, 46, 55
	umaal r2,r8,r3,r7 //r3 is now dead
	umaal r9,r2,r4,r6
	adcs r9,r9,r9
	umaal r10,r9,r5,r5

	//r10 done (11th col)
	//r8+r2 carry for 12th before col
	//r9+C carry for 12th final col

	//mul 47, 56
	movs r3,#0
	umaal r3,r8,r4,r7 //r4 is now dead
	umaal r3,r2,r5,r6
	adcs r3,r3,r3
	umaal r9,r3,lr,lr

	//r9 done (12th col)
	//r8+r2 carry for 13th before col
	//r3+C carry for 13th final col
	//mul 57, 66
	umaal r8,r2,r5,r7 //r5 is now dead
	adcs r8,r8,r8
	umaal r3,r8,r6,r6

	//r3 done (13th col)
	//r2 carry for 14th before col
	//r8+C carry for 14th final col

	//mul 67
	umull r4,r5,lr,lr // set 0
	umaal r4,r2,r6,r7
	adcs r4,r4,r4
	umaal r4,r8,lr,lr

	//r4 done (14th col)
	//r2 carry for 15th before col
	//r8+C carry for 15th final col

	//mul 77
	adcs r2,r2,r2
	umaal r8,r2,r7,r7
	adcs r2,r2,lr

	//r8 done (15th col)
	//r2 done (16th col)
	//msb -> lsb: r2 r8 r4 r3 r9 r10 r12 r11 r0 sp+24 sp+20 sp+16 sp+12 sp+8 sp+4 sp
	//lr: 0
	//now do reduction

	mov r6,#38
	umaal r0,lr,r6,r2
	lsl lr,lr,#1
	orr lr,lr,r0, lsr #31
	and r7,r0,#0x7fffffff
	movs r5,#19
	mul lr,lr,r5

	pop {r0,r1}
	//frame address sp,24
	umaal r0,lr,r6,r11
	umaal r1,lr,r6,r12

	mov r11,r3
	mov r12,r4

	pop {r2,r3,r4,r5}
	//frame address sp,8
	umaal r2,lr,r6,r10
	umaal r3,lr,r6,r9

	umaal r4,lr,r6,r11
	umaal r5,lr,r6,r12

	pop {r6}
	//frame address sp,4
	mov r12,#38
	umaal r6,lr,r12,r8
	add r7,r7,lr

	pop {pc}

	.size fe25519_square32_core, .-fe25519_square32_core
