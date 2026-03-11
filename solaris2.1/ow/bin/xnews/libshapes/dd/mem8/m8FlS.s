! Copyright (c) 1989 by Sun Microsystems, Inc.
! @(#)m8FlS.s 23.2 91/02/26 Copyright 1989 Sun Micro
! sh_fillrect_mem8(char *s, int color, int w, int h, int bpsl)

#ifdef	sparc

#ifdef SYSV
	.seg	".text"
	.proc	16

	.global	sh_fillrect_mem8
#else
	.seg	"text"
	.proc	16

	.global	_sh_fillrect_mem8
#endif

!
! Algorithm:
!
!  Since the logic required to decide how a given rectangle aligns with the
!  longword address boundries on a SPARC is expensive, and the fact that it
!  costs the same on a SPARC to add a register to a register as it does to
!  increment a register, this code fills the four separate data  areas from
!  top to bottom rather than the more traditional "raster-scan" fill routine.
!
!  There are four possible starting alignments for a color filled rectangle,
!  thus we need three inner loops to fill the left edge of the rectangle.
!
!	1) aligned with the longword address.	(...32)
!		no leftedge code required.
!	2) one past the address.		(...33)
!		forall scanlines {
!		    write a byte;
!		    write a halfword;
!		}
!	3) two past it.				(...34)
!		forall scanlines {
!		    write a halfword;
!		}
!	4) three past it.			(...35)
!		forall scanlines {
!		    write a byte;
!		}
!
!  Then there is the middle part which is unrolled into a loop writing four
!  longwords at a time to fill out each scanline.
!  Then there are possibly 1, 2, or 3 longword stores at the end
!  of each line which are done in a simple double loop.
!  Then all that is left is a possible 1, 2, or 3 byte stores at the end
!  of each line which are done in the same way as the left bytes.
!
!		loop 1		 loop 2		loop 3		loop 4
!
!     | 0..3 alignment bytes | 0..n quad words | 0..3 words | 0..3 bytes |
!
!

#define ptr		%i0
#define color		%i1
#define width		%i2
#define height		%i3
#define bpsl		%i4

#define saveptr		%l0
#define ycount		%l1
#define altptr		%l2
#define rowptr		%l3
#define xcount		%l4
#define alignment	%l5
#define tmpcount	%l5

#ifdef SYSV
sh_fillrect_mem8:
#else
_sh_fillrect_mem8:
#endif
	save	%sp,-64,%sp

	subcc	width,2,tmpcount
	bg	wider_than_two
	nop
	bneg	one
	nop

two:	stb	color,[ptr]
	deccc	height
	stb	color,[ptr+1]
	bne	two
	add	ptr,bpsl,ptr		! move down.
	ret
	restore

one:	stb	color,[ptr]
	deccc	height
	bne	one
	add	ptr,bpsl,ptr		! move down.
	ret
	restore


wider_than_two:
	andcc	ptr,3,alignment		! are we word aligned?
	be	startalignedstores	! yup... we're done with left edge.
	mov	ptr,saveptr

! ----------------------------------------------------------------------
	mov	4,xcount		! 4 - align (turns 1..3 into 3..1)
	sub	xcount,alignment,xcount	! xcount = # of bytes to store.
	sub	width,xcount,width
	add	saveptr,xcount,saveptr

	deccc	2,xcount
	bneg	l_stb			! xcount == 1
	mov	height,ycount
	be	l_sth			! xcount == 2
	nop				! xcount == 3

! store three bytes in the vertical column at the left edge of this rect.
l_stbh:	stb	color,[ptr]
	deccc	ycount
	sth	color,[ptr+1]
	bne	l_stbh
	add	ptr,bpsl,ptr		! move down.
	ba,a	startalignedstores

! store two bytes in the vertical column at the left edge of this rect.
l_sth:	sth	color,[ptr]
	deccc	ycount
	bne	l_sth
	add	ptr,bpsl,ptr		! move down.
	ba,a	startalignedstores

! store one byte in the vertical column at the left edge of this rect.
l_stb:	stb	color,[ptr]
	deccc	ycount
	bne	l_stb
	add	ptr,bpsl,ptr		! move down.

! ----------------------------------------------------------------------
! saveptr = start of word aligned data.
! width = number of bytes left to write per scanline.
! 
startalignedstores:
	mov	height,ycount
	andncc	width,15,xcount		! xcount = bytes in the middle.
	be	startwordloop
	mov	saveptr,rowptr		! set rowptr to start of middle.
	add	saveptr,xcount,saveptr	! move saveptr to start of right.
outerquadloop:
	mov	rowptr,ptr		! restore ptr to start of this line.
	sub	ptr,12,altptr
	mov	xcount,tmpcount
innerquadloop:
	deccc	16,tmpcount
	st	color,[ptr]
	inc	16,altptr
	st	color,[altptr]
	inc	16,ptr
	st	color,[ptr-8]
	bne	innerquadloop
	st	color,[altptr+8]
	deccc	ycount
	bne	outerquadloop
	add	rowptr,bpsl,rowptr	! move down.
	mov	height,ycount

! ----------------------------------------------------------------------
! saveptr = start of word aligned data.
! width = number of bytes left to write per scanline.
! ycount = height
! 
startwordloop:
	andcc	width,12,xcount
	be	start_right_bytes
	mov	saveptr,ptr

	add	saveptr,xcount,saveptr
	deccc	8,xcount
	bneg	tail_one
	nop
	be	tail_two
	nop

tail_three:
	st	color,[ptr]
	deccc	ycount
	st	color,[ptr+4]
	st	color,[ptr+8]
	bne	tail_three
	add	ptr,bpsl,ptr		! move down.
	ba,a	start_right_bytes

tail_two:
	st	color,[ptr]
	deccc	ycount
	st	color,[ptr+4]
	bne	tail_two
	add	ptr,bpsl,ptr		! move down.
	ba,a	start_right_bytes

tail_one:
	st	color,[ptr]
	deccc	ycount
	bne	tail_one
	add	ptr,bpsl,ptr		! move down.

start_right_bytes:
	andcc	width,3,xcount		! how many bytes are left to write?
	bne	fill_rightbytes		! some... go do them.
	mov	saveptr,ptr

	ret				! none... all done.
	restore

fill_rightbytes:
	deccc	2,xcount		! set flags for three way switch.
	bneg	r_stb			! one... store a byte.
	mov	height,ycount
	be	r_sth			! two... store a halfword.
	nop

! store three bytes in the vertical column at the right edge of this rect.
r_sthstb:
	sth	color,[ptr]
	deccc	ycount
	stb	color,[ptr+2]
	bne	r_sthstb
	add	ptr,bpsl,ptr		! move down.
	ret
	restore

! store two bytes in the vertical column at the right edge of this rect.
r_sth:
	sth	color,[ptr]
	deccc	ycount
	bne	r_sth
	add	ptr,bpsl,ptr		! move down.
	ret
	restore

! store one byte in the vertical column at the right edge of this rect.
r_stb:	stb	color,[ptr]
	deccc	ycount
	bne	r_stb
	add	ptr,bpsl,ptr		! move down.
	ret
	restore

	.seg	"data"

#endif
