/*
 *       @(#)svr4_ldstublock.s 1.1 91/10/03 Copyright(c) Sun Microsystems, Inc.
 */
	.seg	".text"
	.global	mplock
mplock:ldstub	[%o0],%o1
	tst	%o1
	be	out
	nop
loop:	ldub	[%o0],%o1
	tst	%o1
	be	skip
	nop
	b	loop
	nop
skip:	ba,a	mplock
	nop
out:	retl
	nop

	.global	mpunlk
mpunlk:
	stb	%g0,[%o0]
	retl
	nop

