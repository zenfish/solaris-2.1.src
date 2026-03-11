/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)bcopy_inner.s	1.18	92/09/23 SMI"

#if defined(lint)

#include <sys/types.h>
#include <sys/bcopy_if.h>

/* ARGSUSED */
void
hwbc_scan(u_int blks, paddr64_t src)
{}

/* ARGSUSED */
void
hwbc_fill(u_int blks, paddr64_t dest, paddr64_t pattern)
{}

/* ARGSUSED */
void
hwbc_copy(u_int blks, paddr64_t src, paddr64_t dest)
{}

#else	/* lint */

	.global	hwbc_scan
	.global	hwbc_fill
	.global	hwbc_copy

/*
 * This fragment of code comes from hwbcopy.c
 * It provokes an optimizer bug in older versions of SPARCompilers,
 * so to avoid that bug it's been translated and left here - yech!
 */

	.ident	"acomp: (CDS) SPARCompilers 2.0.1 beta 11 Jun 1992"

	.section ".text"			! [internal]
	.proc	18
	.align	4
hwbc_scan:
!#PROLOGUE# 0
!#PROLOGUE# 1
	save	%sp,-96,%sp
	b	.L77012
	sethi	%hi(-0x80000000),%i4
.L77002:
	call	disable_traps,0
	nop
	mov	%o0,%i3
	srl	%i3,8,%o1
	and	%o1,15,%o1
	mov	1,%o3
	sll	%o3,%o1,%o3
	b	.L77006
	sub	%o3,1,%i5
.LY2:					! [internal]
	or	%o3,%lo(0x1f00100),%o3	! [internal]
	mov	%i2,%o1
	mov	%i1,%o0
	inccc	64,%i2
	stda	%o0,[%o3]2
	inc	774,%o3
	lduha	[%o3]2,%o3
	addx	%i1,0,%i1
	andcc	%o3,%i5,%g0
	bne	.L77010
	dec	%i0
.L77006:
	tst	%i0
	bne,a	.LY2
	sethi	%hi(0x1f00100),%o3	! [internal]
.L77010:
	sethi	%hi(0x1f00100),%o0
.LY1:					! [internal]
	or	%o0,%lo(0x1f00100),%o0	! [internal]
	ldda	[%o0]2,%o0
	andcc	%o0,%i4,%g0
	be,a	.LY1
	sethi	%hi(0x1f00100),%o0
	call	enable_traps,1
	mov	%i3,%o0
.L77012:
	tst	%i0
	bne	.L77002
	nop
	ret
	restore
	.type	hwbc_scan,#function
	.size	hwbc_scan,(.-hwbc_scan)
	.proc	18
	.align	4
hwbc_fill:
!#PROLOGUE# 0
!#PROLOGUE# 1
	b	.L77030
	save	%sp,-96,%sp
.L77020:
	call	disable_traps,0
	mov	1,%l5
	mov	%o0,%l7
	sethi	%hi(0x1f00100),%o2
	or	%o2,%lo(0x1f00100),%o2	! [internal]
	mov	%i3,%o0
	mov	%i4,%o1
	srl	%l7,8,%l3
	and	%l3,15,%l3
	sll	%l5,%l3,%l5
	sub	%l5,1,%i5
	b	.L77024
	stda	%o0,[%o2]2
.LY4:					! [internal]
	or	%o3,%lo(0x1f00200),%o3	! [internal]
	mov	%i2,%o1
	mov	%i1,%o0
	inccc	64,%i2
	stda	%o0,[%o3]2
	inc	518,%o3
	lduha	[%o3]2,%o3
	addx	%i1,0,%i1
	andcc	%o3,%i5,%g0
	bne	.L77035
	dec	%i0
.L77024:
	tst	%i0
	bne,a	.LY4
	sethi	%hi(0x1f00200),%o3	! [internal]
.L77035:
	sethi	%hi(-0x80000000),%i5
	sethi	%hi(0x1f00200),%o0
.LY3:					! [internal]
	or	%o0,%lo(0x1f00200),%o0	! [internal]
	ldda	[%o0]2,%o0
	andcc	%o0,%i5,%g0
	be,a	.LY3
	sethi	%hi(0x1f00200),%o0
	call	enable_traps,1
	mov	%l7,%o0
.L77030:
	tst	%i0
	bne	.L77020
	nop
	ret
	restore
	.type	hwbc_fill,#function
	.size	hwbc_fill,(.-hwbc_fill)
	.proc	18
	.align	4
hwbc_copy:
!#PROLOGUE# 0
!#PROLOGUE# 1
	b	.L77050
	save	%sp,-96,%sp
.L77037:
	call	disable_traps,0
	mov	1,%l0
	mov	%o0,%l7
	srl	%l7,8,%o5
	and	%o5,15,%o5
	sll	%l0,%o5,%l0
	b	.L77041
	sub	%l0,1,%i5
.LY7:					! [internal]
	or	%o3,%lo(0x1f00100),%o3	! [internal]
	mov	%i2,%o1
	mov	%i1,%o0
	add	%o3,256,%o2
	stda	%o0,[%o3]2
	mov	%i3,%o0
	mov	%i4,%o1
	inccc	64,%i2
	addx	%i1,0,%i1
	inccc	64,%i4
	inc	774,%o3
	stda	%o0,[%o2]2
	lduha	[%o3]2,%o3
	addx	%i3,0,%i3
	andcc	%o3,%i5,%g0
	bne	.L77055
	dec	%i0
.L77041:
	tst	%i0
	bne,a	.LY7
	sethi	%hi(0x1f00100),%o3	! [internal]
.L77055:
	sethi	%hi(-0x80000000),%i5
	sethi	%hi(0x1f00100),%o0
.LY6:					! [internal]
	or	%o0,%lo(0x1f00100),%o0	! [internal]
	ldda	[%o0]2,%o0
	andcc	%o0,%i5,%g0
	be,a	.LY6
	sethi	%hi(0x1f00100),%o0
	sethi	%hi(-0x80000000),%i5
	sethi	%hi(0x1f00200),%o0
.LY5:					! [internal]
	or	%o0,%lo(0x1f00200),%o0	! [internal]
	ldda	[%o0]2,%o0
	andcc	%o0,%i5,%g0
	be,a	.LY5
	sethi	%hi(0x1f00200),%o0
	call	enable_traps,1
	mov	%l7,%o0
.L77050:
	tst	%i0
	bne	.L77037
	nop
	ret
	restore
	.type	hwbc_copy,#function
	.size	hwbc_copy,(.-hwbc_copy)

#endif	/* lint */
