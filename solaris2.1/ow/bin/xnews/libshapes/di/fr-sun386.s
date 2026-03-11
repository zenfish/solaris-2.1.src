/ Copyright (c) 1988 by Sun Microsystems, Inc.
/ @(#)fr-sun386.s 23.1 90/03/22 Copyright 1988 Sun Micro
	.file	"fr-sun386.s"

	.data
	.align	2
	.globl	fract_overflows
fract_overflows:
	.value	0

	.text
	.align	4
	.globl	vfradd
vfradd:	movl	4(%esp),%eax
	addl	8(%esp),%eax
	jno	LL1
	incw	fract_overflows
LL1:	ret

	.globl	vfrsub
vfrsub:	movl	4(%esp),%eax
	subl	8(%esp),%eax
	jno	LL2
	incw	fract_overflows
LL2:	ret

	.globl	frmul
frmul:	pushl	%edx
	movl	8(%esp),%eax
	imull	12(%esp)
	shrdl	$16,%edx,%eax
	popl	%edx
	ret

	.globl	vfrmul
vfrmul:	pushl	%edx
	movl	8(%esp),%eax
	imull	12(%esp)
	shrdl	$16,%edx,%eax
	roll	$16,%edx
	jo	LL3
	cmpw	$0,%dx
	je	LL4
	cmpw	$65535,%dx
	je	LL4
LL3:	incw	fract_overflows
LL4:	popl	%edx
	ret

	.globl	frdiv
frdiv:
/
/       fract library signed integer divide
/       performs 16-bit fixed point division with overflow checking
/       does NOT perform divide-by-zero check
/
        pushl   %ebp            / conform to subroutine calling conventions
        movl    %esp,%ebp
        movl    $1,%ecx         / we use sign bit of ecx as flag
                                / initial value must be strictly > 0
        movl    8(%ebp),%eax    / dividend -> eax
        cmpl    $0,%eax         / check sign
        jns     .fdabsaok       / move on if eax is already positive, else...
        negl    %eax            / negate (tested for $80000000 -> $80000000)
        notl    %ecx            / kick ecx flag, fall through
.fdabsaok:
        movl    12(%ebp),%edx   / absolute value of divisor -> edx
        cmpl    $0,%edx         / check sign
        jns     .fdabsdok       / move on if edx is already positive, else...
        negl    %edx            / negate
        notl    %ecx            / kick ecx flag, fall through
.fdabsdok:
/
/ compare shifted absolute values to check for overflow
/       IF (divisor << 31) is too small to produce (dividend << 16) then
/       we have an overflow condition
/
/       We simplify compare of least significant longwords to word
/       compares since we know the lowest 16 bits are all zeroes
/
        subw    %cx,%cx         / clear cx and carry flag, but remember
                                / the sign of ecx needs to be preserved
        rcrl    $1,%edx         / rotate divisor bit 0 through CF to ...
        rcrw    $1,%cx          / move into high bit of cx
        cmpw    %cx,%ax         / compare words
        pushf                   / save results for later
        shrl    $16,%eax        / eax MSW to ax
        cmpl    %eax,%edx       / overflow? (edx minus eax)
        je      .fdcmplow       / indeterminate? ==> look at lower bits
        jnge    .fderrv         / max quotient too small? ==> error
.fddivok:
/
/ all lights green for signed divide
/
        movl    8(%ebp),%eax    / cannot use unsigned values
        cltd                    / convert 32 to 64 (48) bit
        shldl   $16,%eax,%edx
        shll    $16,%eax
        idivl   12(%ebp)        / do it
        leave                   / normal exit
        ret
                                / NOTREACHED
.fdcmplow:
/
/ check lower bits
/
        popf                    / retrieve flags to be checked
        ja      .fderrv         / eax strictly greater than edx? ==> error
        jb      .fddivok        / eax strictly less than edx? ==> in business
	movw	$1,%cx		/ make sure cx isn't zero
        negl    %ecx            / is equals good enough?  look at ecx
                                / cannot use notl because it doesn't set flags
        jns     .fddivok        / if it isn't, fall through to...
.fderrv:
        incw    fract_overflows / mark overflow and leave
        leave
        ret


	.globl	vfrdiv
vfrdiv:
/
/	fract library signed integer divide
/	performs 16-bit fixed point division with overflow checking
/	does perform divide-by-zero check
/
	pushl	%ebp		/ conform to subroutine calling conventions
	movl	%esp,%ebp
	movl	$1,%ecx		/ we use sign bit of ecx as flag
				/ initial value must be strictly > 0
	movl	8(%ebp),%eax	/ dividend -> eax
	cmpl	$0,%eax		/ check sign
	jns	.vfdabsaok	/ move on if eax is already positive, else...
	negl	%eax		/ negate (tested for $80000000 -> $80000000)
	notl	%ecx		/ kick ecx flag, fall through
.vfdabsaok:
	movl	12(%ebp),%edx	/ absolute value of divisor -> edx
	cmpl	$0,%edx		/ check sign
	jz	.vfderrv	/divide by zero check
	jns	.vfdabsdok	/ move on if edx is already positive, else...
	negl	%edx		/ negate
	notl	%ecx		/ kick ecx flag, fall through
.vfdabsdok:
/
/ compare shifted absolute values to check for overflow
/	IF (divisor << 31) is too small to produce (dividend << 16) then
/	we have an overflow condition
/
/	We simplify compare of least significant longwords to word
/	compares since we know the lowest 16 bits are all zeroes
/
	subw	%cx,%cx		/ clear cx and carry flag, but remember
				/ the sign of ecx needs to be preserved
	rcrl	$1,%edx		/ rotate divisor bit 0 through CF to ...
	rcrw	$1,%cx		/ move into high bit of cx
	cmpw	%cx,%ax		/ compare words
	pushf			/ save results for later
	shrl	$16,%eax	/ eax MSW to ax
	cmpl	%eax,%edx	/ overflow? (edx minus eax)
	je	.vfdcmplow	/ indeterminate? ==> look at lower bits
	jnge	.vfderrv	/ max quotient too small? ==> error
.vfddivok:
/
/ all lights green for signed divide
/
	movl	8(%ebp),%eax	/ cannot use unsigned values
	cltd			/ convert 32 to 64 (48) bit
	shldl	$16,%eax,%edx
	shll	$16,%eax
	idivl	12(%ebp)	/ do it
	leave			/ normal exit
	ret
				/ NOTREACHED
.vfdcmplow:
/
/ check lower bits
/
	popf			/ retrieve flags to be checked
	ja	.vfderrv	/ eax strictly greater than edx? ==> error
	jb	.vfddivok	/ eax strictly less than edx? ==> in business
	movw	$1,%cx		/ make sure cx isn't zero
	negl	%ecx		/ is equals good enough?  look at ecx
				/ cannot use notl because it doesn't set flags
	jns	.vfddivok	/ if it isn't, fall through to...
.vfderrv:
	incw	fract_overflows	/ mark overflow and leave
	leave
	ret

	.globl	frsqrt
frsqrt:
/
/	loosely adapted from fract.c compiler output
/
	pushl	%ebp
	movl	%esp,%ebp

	movl	8(%ebp),%ecx	/ X -> ecx
	testl	%ecx,%ecx	/ check for X <= 0
	jg	.sq22		/ X is a valid value, else...
	movl	$0,%eax		/ return 0
	leave			/ unhappy but normal exit
	ret
.sq22:
/
/ after this point, ecx contains the root estimate
/
	movl	%ecx,%edx	/ X -> temp
/
/ normalize first estimate to within 2x actual root
/
	cmpl	$65536,%edx	/ choose direction for normalize shift
	jna	.sq27		
.sq24:
	shrl	$1,%ecx		/ X greater than 1 implies divide by 2
	shrl	$2,%edx
	cmpl	$65536,%edx
	ja	.sq24
	jmp	.sq26
.sq27:
	cmpl	$65536,%edx	/ X less than 1 implies multiply by 2
	jnb	.sq26
	shll	$1,%ecx
	shll	$2,%edx
	jmp	.sq27
.sq26:
/
/ Then three Newton/Raphson iterations
/
	movl	8(%ebp),%eax
	movl	%eax,%edx
	cltd
	shldl	$16,%eax,%edx
	shll	$16,%eax
	idivl	%ecx
	addl	%eax,%ecx
	shrl	$1,%ecx

	movl	8(%ebp),%eax
	movl	%eax,%edx
	cltd
	shldl	$16,%eax,%edx
	shll	$16,%eax
	idivl	%ecx
	addl	%eax,%ecx
	shrl	$1,%ecx

	movl	8(%ebp),%eax
	movl	%eax,%edx
	cltd
	shldl	$16,%eax,%edx
	shll	$16,%eax
	idivl	%ecx
	addl	%ecx,%eax	/ last iteration we economize and return eax
	shrl	$1,%eax		/ fall through to exit

	leave			/ normal exit
	ret


