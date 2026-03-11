#pragma ident	"@(#)GsShmemInline4.il	1.1	92/10/20 SMI"	/* SOURCE	*/

#ident	"@(#)GsShmemInline.c	1.4	92/09/08 SMI"


	.inline	__gp1_lock,4
	sethi	%hi( ( 2000 * 1000 ) * 8 ) , %o2
	ldstub	[%o0], %o1
1:	tst	%o1
	bz,a	2f
	mov	0, %o0
	deccc	%o2
	bge,a	1b
	ldstub	[%o0], %o1
	mov	-1, %o0
2:
	.end
#ident "acomp: (CDS) SPARCompilers 2.0.1 03 Sep 1992"
