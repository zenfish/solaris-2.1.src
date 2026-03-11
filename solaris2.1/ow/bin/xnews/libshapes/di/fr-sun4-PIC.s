!ident "@(#)fr-sun4-PIC.s	1.1 92/03/24 SMI"

!  ----------------------------------------------------------------- 
!         Copyright (C) 1986,1991  Sun Microsystems, Inc
!                     All rights reserved. 
!           Notice of copyright on this source code 
!           product does not indicate publication. 
!  
!                   RESTRICTED RIGHTS LEGEND: 
!  Use, duplication, or disclosure by the Government is subject 
!  to restrictions as set forth in subparagraph (c)(1)(ii) of 
!  the Rights in Technical Data and Computer Software clause at 
!  DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
!  FAR Supplement. 
!  ----------------------------------------------------------------- 

	.seg	"data"

	.align	2
	.global	_fract_overflows
_fract_overflows:
	.half	0
	.half	0

	.seg	"text"

	.proc	4
	.align	4
	.global	_vfradd
_vfradd:
#ifdef	PIC
	sethi	%hi(-64),%g1
	add	%g1,%lo(-64),%g1
	save	%sp,%g1,%sp
1:
	call	2f
        sethi	%hi(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
2:
	or	%l7, %lo(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
	add	%l7, %o7, %l7
	addcc	%i0,%i1,%i0
	bvc	1f
	set	_fract_overflows,%o3
	ld	[%l7+%o3], %o2
	ldsh	[%o2], %o3
	inc	%o3
	sth	%o3, [%o2]
	mov	0,%i0
1:	ret
	restore
#else	/* !PIC */	
	addcc	%o0,%o1,%o0
	bvc	1f
	sethi	%hi(_fract_overflows),%o2
	ldsh	[%o2+%lo(_fract_overflows)],%o3
	inc	%o3
	sth	%o3,[%o2+%lo(_fract_overflows)]
	mov	0,%o0
1:	retl
	nop
#endif	/* PIC */

	.proc	4
	.align	4
	.global	_vfrsub
_vfrsub:
#ifdef	PIC
	sethi	%hi(-64),%g1
	add	%g1,%lo(-64),%g1
	save	%sp,%g1,%sp
1:
	call	2f
        sethi	%hi(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
2:
	or	%l7, %lo(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
	add	%l7, %o7, %l7
	subcc	%i0,%i1,%i0
	bvc	1f
	set	_fract_overflows,%o3
	ld	[%l7+%o3], %o2
	ldsh	[%o2], %o3
	inc	%o3
	sth	%o3, [%o2]
	mov	0,%i0
1:	ret
	restore
#else	/* !PIC	*/
	subcc	%o0,%o1,%o0
	bvc	1f
	sethi	%hi(_fract_overflows),%o2
	ldsh	[%o2+%lo(_fract_overflows)],%o3
	inc	%o3
	sth	%o3,[%o2+%lo(_fract_overflows)]
	mov	0,%o0
1:	retl
	nop
#endif	/* PIC */

	.proc	4
	.align	4
	.global	_vfrmul
_vfrmul:			! leaf routine
#ifdef	PIC
	sethi	%hi(-64),%g1
	add	%g1,%lo(-64),%g1
	save	%sp,%g1,%sp
1:
	call	2f
        sethi	%hi(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
2:
	or	%l7, %lo(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
	add	%l7, %o7, %l7
	mov	%i0,%o0
	mov	%i1,%o1
#endif	/* PIC	*/
	mov	%o0,%y		! multiplier to Y register
	andcc	%g0,%g0,%o3	! clear partial product and cc
	nop			! delay after write to %y
	nop			! delay after write to %y

	!
	! long signed multiply - 32bit x 32bit = 64bit
	! requires 33 multiply step instructions
	!
	mulscc	%o3,%o1,%o3	! first of 33 steps
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3	! 32nd step
	mulscc	%o3,%o1,%o3	! result is in (%o3:%y)
	!
	! if %o0 (multiplier) was negative, the result is:
	!    (%o0 * %o1) + %o1 * (2**32)
	! or   (%o3:%y)  + %o1 * (2**32)
	! or   (%o3+%o1:%y)
	! We fix that here (i.e. subtract the %o1 part back out from %o3).
	!
	tst	%o0
	bge	.vfrmpos
	rd	%y, %o0
	sub	%o3, %o1, %o3		! %o3 is upper 32 bits of result, so
					! this is same as result -= (%o1 << 32)
.vfrmpos:
	sll	%o3, 16, %o1		! align most significant 16 bits
	sra	%o1, 16, %o2		! reverse shift with sign to check
	cmp	%o2, %o3		!    for non-sign bits above the 24th
	be	.vfrmnoov		! no significant bits beyond the 24th
	srl	%o0, 16, %o0		! align least significant 16 bits

	!
	! indicate that an overflow occured
	!
#ifdef	PIC
	set	_fract_overflows,%o3
	ld	[%l7+%o3], %o2
	ldsh	[%o2], %o3
	inc	%o3
	sth	%o3, [%o2]
.vfrmnoov:
	or	%o0, %o1, %i0		! compose 32 bit result
	ret
	restore
#else	/* PIC */
	sethi	%hi(_fract_overflows),%o3
	ldsh	[%o3+%lo(_fract_overflows)],%o2
	inc	%o2
	sth	%o2,[%o3+%lo(_fract_overflows)]
.vfrmnoov:
	retl
	or	%o0, %o1, %o0		! compose 32 bit result
#endif	/* PIC */

	.proc	4
	.align	4
	.global	_frmul
_frmul:				! leaf routine
	mov	%o0,%y		! multiplier to Y register
	andcc	%g0,%g0,%o3	! clear partial product and cc
	nop			! delay after write to %y
	nop			! delay after write to %y

	!
	! long signed multiply - 32bit x 32bit = 64bit
	! requires 33 multiply step instructions
	!
	mulscc	%o3,%o1,%o3	! first of 33 steps
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3
	mulscc	%o3,%o1,%o3	! 32nd step
	mulscc	%o3,%o1,%o3	! result is in (%o3:%y)
	!
	! if %o0 (multiplier) was negative, the result is:
	!    (%o0 * %o1) + %o1 * (2**32)
	! or   (%o3:%y)  + %o1 * (2**32)
	! or   (%o3+%o1:%y)
	! We fix that here (i.e. subtract the %o1 part back out from %o3).
	!
	tst	%o0
	bge	.frmpos
	rd	%y, %o0
	sub	%o3, %o1, %o3		! %o3 is upper 32 bits of result, so
					! this is same as result -= (%o1 << 32)
.frmpos:
	sll	%o3, 16, %o1		! align most significant 16 bits
	srl	%o0, 16, %o0		! align least significant 16 bits
	retl
	or	%o0, %o1, %o0		! compose 32 bit result

	.proc	4
	.align	4
	.global	_frsqrt
	! Calculate square roots by bit-wise approximation.
	! A = input to take square root of
	! X = estimation of square root (initially 0)
	! N = power of two to consider changing X by (initially 2^15)
	!
	! The only values needed for the loop (16 iterations) are:
	!	A - X^2		at start == A, at end == remainder
	!	2N^2		at start == 2^31, at end == 2^(-1)
	!	2NX + N^2	at start == 2^30, at end == X
	!
	! Basic operation, through each loop:
	!	Decide whether to add N to X,
	!		yes if (A >= (X+N)^2) /* or (A - X^2 >= 2NX + N^2) */
	!		no  otherwise
	!	Perform addition, (X+N), if OK, in this order:
	!		setting (A - X^2)   to (A - (X+N)^2)
	!					== ((A - X^2) - (2NX - N^2))
	!					== [A-X^2] - [2NX+N^2]
	!					using "old" [2NX+N^2]
	!		setting (2NX + N^2) to (2N(X+N) + N^2)
	!					== ((2NX + N^2) + 2N^2)
	!					== [2NX+N^2] + [2N^2]
	!	Increment to next choice of N, (N/2), in this order:
	!		setting (2N^2)      to (2(N/2)^2)
	!					== ((2N^2)/4)
	!					== [2N^2] >> 2
	!		setting (2NX + N^2) to (2(N/2)X + (N/2)^2)
	!					== (2NX/2 + N^2/4)
	!					== (2NX/2 + (N^2/2)/2)
	!					== (2NX + N^2/2)/2
	!					== ((2NX + N^2 - (2N^2)/4)/2
	!					== ([2NX+N^2] - [2N^2]) >> 2
	!					using "new" [2N^2]
	!
	! For fracts, repeat the loop eight more times after shifting the
	! values left 16 bits.  Since shifting by 16 bits would overflow,
	! use two stages of shift left 8 bits, do 4 iterations.
	!
	! Uses register %o0 for the value [A-X^2]
	!  and register %o1 for the value [2N^2]
	!  and register %o2 for the value [2NX+N^2]
_frsqrt:
	orcc	%g0, %o0, %o2
	ble	.frsqrtdone
	sethi	%hi(0x40000000), %o1

.frsqrtbit:				! quick scan to find starting bit
	cmp	%o1, %o0
	bgu,a	.frsqrtbit
	srl	%o1, 2, %o1
	sll	%o1, 1, %o1
	mov	%o1, %o2

.frsqrtloop:				! generate first 16 bits of result
	srl	%o2, 1, %o2
	subcc	%o0, %o2, %o0
	bl,a	.frsqrtnext
	add	%o0, %o2, %o0
	add	%o2, %o1, %o2
.frsqrtnext:
	srl	%o1, 2, %o1
	tst	%o1
	bne	.frsqrtloop
	sub	%o2, %o1, %o2

	mov	0x80, %o1		! shift values by 8 bits
	sll	%o2, 8, %o2
	sll	%o0, 8, %o0
	sub	%o2, %o1, %o2
.frsqrtloop2:				! generate next 4 bits of result
	srl	%o2, 1, %o2
	subcc	%o0, %o2, %o0
	bl,a	.frsqrtnext2
	add	%o0, %o2, %o0
	add	%o2, %o1, %o2
.frsqrtnext2:
	srl	%o1, 2, %o1
	tst	%o1
	bne	.frsqrtloop2
	sub	%o2, %o1, %o2

	mov	0x80, %o1		! shift values by 8 bits
	sll	%o2, 8, %o2
	sll	%o0, 8, %o0
	sub	%o2, %o1, %o2
.frsqrtloop3:				! generate last 4 bits of result
	srl	%o2, 1, %o2
	subcc	%o0, %o2, %o0
	bl,a	.frsqrtnext3
	add	%o0, %o2, %o0
	add	%o2, %o1, %o2
.frsqrtnext3:
	srl	%o1, 2, %o1
	tst	%o1
	bne	.frsqrtloop3
	sub	%o2, %o1, %o2

	srl	%o2, 1, %o2
.frsqrtdone:				! return all 24 bits from %o2 [2NX+N^2]
	retl
	mov	%o2, %o0

	.proc	4
	.align	4
	.global	_vfrdiv
_vfrdiv:
#ifdef	PIC
	sethi	%hi(-64),%g1
	add	%g1,%lo(-64),%g1
	save	%sp,%g1,%sp
1:
	call	2f
        sethi	%hi(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
2:
	or	%l7, %lo(__GLOBAL_OFFSET_TABLE_ - (1b-.)), %l7
	add	%l7, %o7, %l7
	mov	%i0,%o0
	mov	%i1,%o1
#endif	/* PIC	*/
	tst	%o1			! test for denominator negative or zero
	bg	.vfrddenpos
	mov	0,%o2
	be	.vfrdov
	mov	-1,%o2
	sub	%g0,%o1,%o1
.vfrddenpos:
	tst	%o0			! test for numerator negative or zero
	bg	.vfrdnumpos
	sethi	%hi(0x10000), %o3
	be	.vfrdret
	subcc	%g0,%o0,%o0
	bneg	.vfrdnumneg		! test for numerator == MSB
	xor	%o2,-1,%o2
.vfrdnumpos:
	cmp	%o1, %o0
	bgeu	.vfrdivide
	mov	0, %o4
.vfrdbitloop:
	sll	%o1, 1, %o1
	cmp	%o1, %o0
	bleu	.vfrdbitloop
	addcc	%o3, %o3, %o3
.vfrdivchk:
	srl	%o3, 1, %o3		! back off last shift of bit
	bne	.vfrdivide		! bit wasn't shifted off end - divide
	srl	%o1, 1, %o1		! back off last shift of denominator
	cmp	%o1, %o0		! if equal, absolute result is 32768
.vfrdretmsb:
	bne	.vfrdov
	tst	%o2			! is result positive or negative
	bneg	.vfrdret		! positive result 32768 - overflow
	sethi	%hi(0x80000000), %o0
.vfrdov:
#ifdef	PIC
	set	_fract_overflows,%o3
	ld	[%l7+%o3], %o1
	ldsh	[%o1], %o3
	inc	%o3
	sth	%o3, [%o1]
.vfrdret:
	mov	%o0,%i0
	ret
	restore
#else	/* PIC */
	sethi	%hi(_fract_overflows), %g1
	ldsh	[%g1+%lo(_fract_overflows)], %g3
	inc	%g3
	sth	%g3, [%g1+%lo(_fract_overflows)]
.vfrdret:
	retl
	nop
#endif	/* PIC */

.vfrdnumneg:
	cmp	%o1, %o3
	bleu	.vfrdretmsb
	mov	0, %o4
	tst	%o1
	bpos	.vfrdloopbit
	addcc	%o1, %o1, %o1
	ba	.vfrdret
	mov	%o3, %o0
.vfrdloopbit:
	bneg,a	.vfrdivide
	srl	%o1, 1, %o1
	sll	%o3, 1, %o3
	ba	.vfrdloopbit
	addcc	%o1, %o1, %o1

.vfrdivide:
	subcc	%o0, %o1, %o0
	bcs,a	.vfrdnosub
	add	%o0, %o1, %o0
	be	.vfrddone
	or	%o4, %o3, %o4
.vfrdnosub:
	srl	%o3, 1, %o3
	tst	%o3
	bne	.vfrdivide
	sll	%o0, 1, %o0
.vfrddone:
	tst	%o2
	bneg,a	.vfrdretl
	sub	%g0, %o4, %o4
.vfrdretl:
#ifdef	PIC
	mov	%o4, %i0
	ret
	restore
#else	/* !PIC */
	retl
	mov	%o4, %o0
#endif	/* PIC */

	.proc	4
	.align	4
	.global	_frdiv
_frdiv:
	tst	%o1			! test for denominator negative or zero
	bg	.frddenpos
	mov	0,%o2
	be	.frdret
	mov	-1,%o2
	sub	%g0,%o1,%o1
.frddenpos:
	tst	%o0			! test for numerator negative or zero
	bg	.frdnumpos
	sethi	%hi(0x10000), %o3
	be	.frdret
	subcc	%g0,%o0,%o0
	bneg	.frdnumneg		! test for numerator == MSB
	xor	%o2,-1,%o2
.frdnumpos:
	cmp	%o1, %o0
	bgeu	.frdivide
	mov	0, %o4
.frdbitloop:
	sll	%o1, 1, %o1
	cmp	%o1, %o0
	bleu	.frdbitloop
	addcc	%o3, %o3, %o3
.frdivchk:
	srl	%o3, 1, %o3		! back off last shift of bit
	bne	.frdivide		! bit wasn't shifted off end - divide
	srl	%o1, 1, %o1		! back off last shift of denominator
	cmp	%o1, %o0		! if equal, absolute result is 32768
.frdretmsb:
	sethi	%hi(0x80000000), %o0
.frdret:
	retl
	nop

.frdnumneg:
	cmp	%o1, %o3
	bleu	.frdretmsb
	mov	0, %o4
	tst	%o1
	bpos	.frdloopbit
	addcc	%o1, %o1, %o1
	ba	.frdret
	mov	%o3, %o0
.frdloopbit:
	bneg,a	.frdivide
	srl	%o1, 1, %o1
	sll	%o3, 1, %o3
	ba	.frdloopbit
	addcc	%o1, %o1, %o1

.frdivide:
	subcc	%o0, %o1, %o0
	bcs,a	.frdnosub
	add	%o0, %o1, %o0
	be	.frddone
	or	%o4, %o3, %o4
.frdnosub:
	srl	%o3, 1, %o3
	tst	%o3
	bne	.frdivide
	sll	%o0, 1, %o0
.frddone:
	tst	%o2
	bneg,a	.frdretl
	sub	%g0, %o4, %o4
.frdretl:
	retl
	mov	%o4, %o0

