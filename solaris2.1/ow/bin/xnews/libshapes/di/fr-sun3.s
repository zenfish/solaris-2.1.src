| Copyright (c) 1988 by Sun Microsystems, Inc.
| @(#)fr-sun3.s 23.1 90/03/22 Copyright 1988 Sun Micro

	.globl	_fract_overflows
	.data
_fract_overflows:
	.word	0
|	.align	2
|	.comm	_fract_overflows,2

	.text
|	.align	4
	.globl	_vfradd
_vfradd:
	movl	sp@(4),d0
	addl	sp@(8),d0
	jvc	1f
	addqw	#1,_fract_overflows
1:
	rts

	.globl	_vfrsub
_vfrsub:
	movl	sp@(4),d0
	subl	sp@(8),d0
	jvc	1f
	addqw	#1,_fract_overflows
1:
	rts

	.globl	_frmul
_frmul:	movl	sp@(4),d1
	mulsl	sp@(8),d0:d1
	swap	d0
	swap	d1
	movw	d1,d0
	rts

	.globl	_vfrmul
_vfrmul:
	movl	sp@(4),d1
	mulsl	sp@(8),d0:d1
	asll	#8,d0
	bvs	1f
	asll	#8,d0
	bvc	2f
1:
	addqw	#1,_fract_overflows
2:
	swap	d1
	movw	d1,d0
	rts

	.globl	_frdiv
_frdiv:	movl	sp@(4),d0
	swap	d0
	movl	d0,d1
	clrw	d0
	extl	d1
	divsl	sp@(8),d1:d0
	rts

	.globl	_vfrdiv
_vfrdiv:
	movl	sp@(4),d0
	swap	d0
	movl	d0,d1
	clrw	d0
	extl	d1
	divsl	sp@(8),d1:d0
	bvc	1f
	addqw	#1,_fract_overflows
1:
	rts

	.globl	_frsqrt
_frsqrt:
	moveml	#0x0f00,sp@-	| save d7,d6,d5,d4
	movl	#65536,d4
	movl	sp@(20),d7
	jgt	1f		| if (x <= 0)
	moveq	#0,d0		|   return 0;
	jra	9f
1:
	movl	d7,d5		| root = temp = x;
	movl	d5,d6
	cmpl	d4,d5		| if (temp > fracti(1)) {
	jle	4f
2:
	cmpl	d4,d5		|   while (temp > fracti(1))
	jle	5f
	asrl	#1,d6		|     root >>= 1, temp >>= 2;
	asrl	#2,d5
	jra	2b		|   }
3:				| else do
	asll	#1,d6
	asll	#2,d5		|   root <<= 1, temp <<= 2;
4:
	cmpl	d4,d5		|  while (temp < fracti(1));
	jlt	3b
5:
	movl	d7,d0		| root = (root + frdiv(x, root)) >> 1;
	swap	d0
	movw	d0,d1
	clrw	d0
	extl	d1
	divsl	d6,d1:d0
	addl	d6,d0
	asrl	#1,d0
	movl	d0,d6
	movl	d7,d0		| root = (root + frdiv(x, root)) >> 1;
	swap	d0
	movw	d0,d1
	clrw	d0
	extl	d1
	divsl	d6,d1:d0
	addl	d6,d0
	asrl	#1,d0		| root = (root + frdiv(x, root)) >> 1;
	swap	d7
	movw	d7,d1
	clrw	d7
	extl	d1
	divsl	d0,d1:d7
	addl	d0,d7
	asrl	#1,d7
	movl	d7,d0		| return root;
9:
	moveml	sp@+,#0x00f0
	rts
