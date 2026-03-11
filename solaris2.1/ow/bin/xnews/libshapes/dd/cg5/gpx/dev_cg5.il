# 1 "dev_cg5.IL" 









	.file	"cg5_shmem.IL"
	.version	"1.1"
















	.inline	bts,4
/ASMQ
	.noopt

	movl	$5000000,%ecx	/ timeout value
	movl	(%esp),%eax	/ get address
	btsw	$0,(%eax)	/ test and set bit 0
	jnc	.+26		/ *p == 0 lock available
	decw	%cx		/ decrement only cx
	jnz	.-2		/ spin 64k to free acc.
	decl	%ecx		/ bump next 64k
	jns	.-20		/ if + try again
	jmp	.+7		/ exit w/eax != 0
	xorl	%eax,%eax	/ exit ok, eax == 0

	.optim
/ASMEND
	.end
