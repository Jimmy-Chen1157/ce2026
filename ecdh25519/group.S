    .syntax unified
    .thumb
    .text
 
	.global group_ge_cswap
	.type group_ge_cswap, %function
	.thumb_func
group_ge_cswap:
	/* void group_ge_cswap(group_ge *x, group_ge *y, unsigned char b) */
	stmdb.w sp!, {r4, lr}
	ands.w r2, r2, #1
	rsb.w r4, r2, #0             /* mask = 0 - (b & 1) */

.rept 40
	ldr.w r3, [r0]
	ldr.w r12, [r1]
	eors.w r3, r12
	ands.w r3, r4                /* d = mask & (x ^ y) */
	ldr.w r12, [r0]
	eors.w r12, r3
	str.w r12, [r0]
	ldr.w r12, [r1]
	eors.w r12, r3
	str.w r12, [r1]
	adds.w r0, #4
	adds.w r1, #4
.endr

	ldmia.w sp!, {r4, pc}
	.size group_ge_cswap, .-group_ge_cswap