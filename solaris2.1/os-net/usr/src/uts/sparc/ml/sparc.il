#ident	"@(#)sparc.il	1.2	92/07/14 SMI"
!
! In-line functions for sparc kernels.
!

! return current thread pointer

	.inline	threadp,0
	mov	%g7, %o0
	.end
