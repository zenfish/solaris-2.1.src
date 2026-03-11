/*======================================================================||
||									||
||	Filename     :	dft.4.s						||
||	Originator   :	Steve Cheng					||
||	Date	     :	August 12, 1990					||
||									||
||	Content	     :	perform dft transformation			||
||									||
||======================================================================*/

/*
 *       @(#)dft.s 1.2 92/09/02 SMI
 */

!	Calling sequence is dfts(time_r,spec_r,spec_i)
!	The program implements the following C code :

!void dft(time_r, spec_r, spec_i)
!double *time_r;                 /* real data arrays */
!double *spec_r, *spec_i;
!{
!unsigned register int   i,      /* input data array index */
!                        k,      /* output spectrum index */
!                        p;      /* coef. index */

!    for (k = 0; k < dft_size; k++) {
!        spec_r[k] = 0.0;
!        spec_i[k] = 0.0;
!        p = 0;
!        for (i = 0; i < dft_size; i++) {
!            spec_r[k] += ccoef[p] * time_r[i];
!            spec_i[k] += scoef[p] * time_r[i];
!            p += k;
!            if (p >= dft_size) p -= dft_size; 
!        }
!    }
!}

	.global	_dft_asm
	.global	_dft_size,_printf,_system
	.global _scoef,_ccoef

        .seg    "data"
	.align	8
zero:	.word	0,0

	.asciz	"@(#)dft.s 1.2 92/09/02 SMI"

        .align	4
        .seg    "text"

_dft_asm:
	save	%sp,-96,%sp	! SA(MINFRAME) = 96

loop:

	clr	%l0		! %l0 = k
	set	_dft_size,%l1
	ld	[%l1],%l1	! %l1 = dft_size
	sll	%l1,3,%l1	! %l1 = 8*def_size
	sub	%l1,8,%l6	! %l6 = 8*(def_size-1)
	set	_ccoef,%l2
	set	_scoef,%l3
	set	zero,%l7
	ld	[%l7],%f30	! %f30 = 0.0

loopk:
	fmovd	%f30,%f0	! spec_r[k] = 0.0
	fmovd	%f30,%f2	! spec_i[k] = 0.0
	clr	%l4		! %l4 = p
	clr	%l5		! %l5 = i

!	the floating point instructions are scattered
!	to take advantage of the concurrent execution
!	of floating point and interger operations.
!	However this make the code harder to understand
!	The following code will be easier to understand
!	but slower :
!loopi:
!	ldd	[%l2+%l4],%f4	! put ccoef[p] in %f4
!	ldd	[%l3+%l4],%f6	! put scoef[p] in %f6
!	ldd	[%i0+%l5],%f8	! put time_r[i] in %f8
!
!	fmuld	%f4,%f8,%f10	! ccoef[p] * time_r[i]
!	fmuld	%f6,%f8,%f12	! scoef[p] * time_r[i]
!	faddd	%f0,%f10,%f0	! spec_r[k] += ccoef[p] * time_r[i]
!	faddd	%f2,%f12,%f2	! spec_i[k] += scoef[p] * time_r[i]
!
!	add	%l4,%l0,%l4	! p += k
!	cmp	%l4,%l1		! if (p >= dft_size)
!	blt	2f
!	nop
!
!	sub	%l4,%l1,%l4	! p -= dft_size


loopi:
	ldd	[%l2+%l4],%f4	! put ccoef[p] in %f4
	ldd	[%i0+%l5],%f8	! put time_r[i] in %f8
	fmuld	%f4,%f8,%f10	! ccoef[p] * time_r[i]

	ldd	[%l3+%l4],%f6	! put scoef[p] in %f6
	fmuld	%f6,%f8,%f12	! scoef[p] * time_r[i]

	add	%l4,%l0,%l4	! p += k
	faddd	%f0,%f10,%f0	! spec_r[k] += ccoef[p] * time_r[i]

	cmp	%l4,%l1		! if (p >= dft_size)
	blt	2f
	faddd	%f2,%f12,%f2	! spec_i[k] += scoef[p] * time_r[i]

	sub	%l4,%l1,%l4	! p -= dft_size

2:
	cmp	%l5,%l6		! check i >= dft_size
	blt	loopi
	add	%l5,8,%l5	! i++

!	End of i loop

	std	%f0,[%i1+%l0]	! store spec_r[k]
	std	%f2,[%i2+%l0]	! store spec_i[k]

	cmp	%l0,%l6		! check if k >= dft_size
	blt	loopk
	add	%l0,8,%l0	! k++

!	End of k loop

	ret
	restore	%o0,0,%o0
