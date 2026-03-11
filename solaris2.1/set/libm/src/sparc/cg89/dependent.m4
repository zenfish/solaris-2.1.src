
!	.asciz	"@(#)dependent.m4 1.7 92/02/21 SMI"

!	Copyright (c) 1990 by Sun Microsystems, Inc.
!	CG89-implementation specific inline expansion templates

! x0 = 0x44	! shadow area of %o0
! x1 = 0x48	! shadow area of %o1
! x2 = 0x4c	! shadow area of %o2
! x3 = 0x50	! shadow area of %o3
! x4 = 0x54	! shadow area of %o4
! x5 = 0x58	! shadow area of %o5
!

ifdef(`ELFOBJ',
	`define(NAME,$1)' ,
	`define(NAME,_$1)'
)

!	begin fsqrt[sd] inline expansion templates

        .inline NAME(sqrt),2
        std     %o0,[%sp+0x48]          ! store to 8-aligned address
        ldd     [%sp+0x48],%f0
        fsqrtd  %f0,%f0
	.end

        .inline NAME(r_sqrt_),1
        ld      [%o0],%f0
        fsqrts  %f0,%f0
	.end

        .inline NAME(d_sqrt_),1
        ld      [%o0],%f0
        ld      [%o0+4],%f1
        fsqrtd  %f0,%f0
        .end

	.inline	NAME(r_hypot_),2
	ld	[%o0],%o4
	sethi	0x1fffff,%o5
	or	%o5,1023,%o5
	and	%o4,%o5,%o4
	sethi	0x1fe000,%o3
	cmp	%o4,%o3
	ld	[%o0],%f0	! load result with first argument
	bne	2f
	nop
	fabss	%f0,%f0
	ld	[%o1],%f1
	fcmps	%f0,%f1		! generate invalid for Snan
	fbe	5f		! first argument is inf
	nop
	fba	5f
	nop
2:		
	ld	[%o1],%o4
	sethi	0x1fffff,%o5
	or	%o5,1023,%o5
	and	%o4,%o5,%o4
	sethi	0x1fe000,%o3
	cmp	%o4,%o3
	bne	4f
	nop
	ld	[%o1],%f0	! second argument inf
	fabss	%f0,%f0
	ld	[%o0],%f1
	fcmps	%f0,%f1		! generate invalid for Snan
	fbe	5f
	nop
	fba	5f
	nop
4:
	fstod	%f0,%f0
	ld	[%o1],%f3
	fmuld	%f0,%f0,%f0
	fstod	%f3,%f2
	fmuld	%f2,%f2,%f2
	faddd	%f2,%f0,%f0
	fsqrtd	%f0,%f0
	fdtos	%f0,%f0
5:
	.end

	.inline	NAME(__c_abs),1
	ld	[%o0],%o4
	sethi	0x1fffff,%o5
	or	%o5,1023,%o5
	and	%o4,%o5,%o4
	sethi	0x1fe000,%o3
	cmp	%o4,%o3
	ld	[%o0],%f0
	bne	2f
	nop
	fabss	%f0,%f0
	ld	[%o0+4],%f1
	fcmps	%f0,%f1		! generate invalid for Snan
	fbe	5f
	nop
	fba	5f
	nop
2:		
	ld	[%o0+4],%o4
	sethi	0x1fffff,%o5
	or	%o5,1023,%o5
	and	%o4,%o5,%o4
	sethi	0x1fe000,%o3
	cmp	%o4,%o3
	bne	4f
	nop
	ld	[%o0+4],%f0
	fabss	%f0,%f0
	ld	[%o0],%f1
	fcmps	%f0,%f1		! generate invalid for Snan
	fbe	5f
	nop
	fba	5f
	nop
! store to 8-aligned address
4:
	fstod	%f0,%f0
	ld	[%o0+4],%f3
	fmuld	%f0,%f0,%f0
	fstod	%f3,%f2
	fmuld	%f2,%f2,%f2
	faddd	%f2,%f0,%f0
	fsqrtd	%f0,%f0
	fdtos	%f0,%f0
5:
	.end
