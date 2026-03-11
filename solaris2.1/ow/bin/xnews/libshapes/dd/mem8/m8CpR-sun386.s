	.file	"386blt.s"
/ @(#)m8CpR-sun386.s 23.1 90/03/22 Copyright 1988 Sun Micro
/	TODO:
/
/	+	detection of zero planemask case??
/	+	detection of useless rop cases??
/		At this point in time, I feel its a detrement to performance
/		to do the compares to detect these.  Anyone eventually ending
/		up trying to DO a BLT that has a zero planemask, I think is
/		rare enough that checking up front is not a win.
/		10/31/88 
/
/	+	One might consider writing in the inc/addl and dec/subl 
/		instructions separately, reducing the rop code fragment
/		cases.  A negative performance impact, but less code
/		fragments to maintain.
/		This is NOT really feasible if the loop instructions become
/		part of the fragments.  See first note in REMEMBER section.
/		11/02/88 
/
/	REMEMBER:
/
/	+	Tried aligning the long words for the source instead
/		of destination, and saw a 20-25% slowdown for screen
/		to screen blts.  Ie: leave it as it is.
/		11/02/88 
/
/	+	One should place the loop instruction in the code
/		fragments as soon as the assembler stops changing the loop 
/		instruction to loop, jmp, jmp.	Once this is done, the special
/		case for rop 12, planemask wide open, can be better 
/		streamlined.  An exercise left to the reader, if I don't get 
/		to it.
/		Currently only the long word case is optimized, byte cases
/		could be to if this was fixed.
/		11/02/88 
/		
/		The loop instruction assembler problem is caused
/		by the fact that the assembler ignores the .optim
/		pseudo op in a .data section.  .optim will eliminate the 
/		peculiar assemble of the loop opcode.  All code fragments
/		could be moved to .text, and then do the above.
/		Not sure I'll get to it.
/		11/09/88 
/
/	+	No performance gain gotten by removing the loop
/		instructions in the byte loops, and unfolding.
/		10/31/88 
/
/	+	This code lives in .data. I assume that executing in .data
/		is allowed.  If this is not applicable, then the code can
/		be easily changed to "write" code onto the stack instead of
/		at the label bltcode, and eliminate the .data pseudo ops.
/		Some twiddling will need to be done to call onto the stack
/		and clean up afterwards.
/		11/09/88
/
/	ASSUMPTIONS:
/
/	+	Coded under the assumption that the code fragments and
/		tables at the end of this REMAIN in the current order.
/
/	+	WARNING: this code assumes a small enough instruction
/		cache such that assumptions are not made about the
/		instructions living at the label bltcode:.
/
/	+	byte line offsets are of the correct sign for the 
/		direction of the blt.  top/down OR bottom/up
/
/	+	frame buffers for blts are ALL eight bits deep
/
/	+	rop 12 is copy source to destination, NOT 3.
/
/	+ 	planemask is extended to 32 bits
/
/	bltcompile( saddr, sbytes, rop, dy, dx, daddr, dbytes, leftright)
.set	saddr,	8		/source address
.set	sbytes,	12		/scanline offset in bytes, source bitmap
.set	rop,	16		/rop index, 0-15
.set	dy,	20		/number of scanlines to do
.set	dx,	24		/width of the blt in pixels
.set    daddr,	28		/destination address
.set	dbytes,	32		/scanline offset in bytes, destination bitmap
.set	leftright,	36	/left or right? right=0, left=1
/				  a left blt is one which goes left TO right
/				  OR a left blt is one in which the source is
/				  to the LEFT of the destination.
.set	planemask,	40	/32 bit planemask
/
.set	WORDSNEEDED,	108	/ 27 longwords needed to write code into
/
/	written: September 19, 1988
/
	.version 	"sun386-1.0"
	.optim
	.text
	.globl	bltcompile
bltcompile:
	pushl	%ebp
	movl	%esp,%ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$WORDSNEEDED,%esp	/ load address to write code at
	movl	%esp,%edi
	movl	leftright(%ebp),%ebx	/ get right/left indicator
	movl	dx(%ebp),%ecx	/ get width of blt in pixels
/
/	load addresses for code fragments
/
	leal	.addrs,%esi	/ load position to write table addresses
	movl	$.leftbyte,(%esi) / make a guess, lets guess left...
	movl    $.leftlong,4(%esi) /  and no plane masks
	testl	%ebx,%ebx 	/ left or right blt
	jne	.msklft		/ its a left blt, follow jmp
	movl	$.rightbyte,(%esi)   / ok, so I was wrong, lets guess right...
	movl	$.rightlong,4(%esi) /  and assume no plane mask....
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.build		/ see, I told you no plane mask, jump
	movl	$.rhtmskbyte,(%esi) / oh well, all my guesses were wrong...
	movl    $.rhtmsklong,4(%esi) / its right with plane mask
	jmp	.build		/ lets get outta here and go do some work 
/					instead of guesses....
.msklft:
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.build		/ see, no plane mask, I told you... jump
	movl	$.lftmskbyte,(%esi) / so I was off by a little, load plane mask
	movl	$.lftmsklong,4(%esi) / table code addresses....
/
/	BUILD THE CODE
/		First determine number of bytes to copy to align destination
.build:
	movl	daddr(%ebp),%eax	/ get the destination address
	testl	%ebx,%ebx 	/ left or right blt
	je 	.rghtblt1	/ its a right blt
	negl    %eax		/ to determine bytes to copy on a left blt
	jmp	.bytecnt
.rghtblt1:
	inc	%eax		/ determine number of bytes right blt
/
/	is count 0? then no need to build first loop
.bytecnt:
	andl	$3,%eax		/ strip off the number of bytes
	cmp	$0,%eax		/ looking for 0, then already on long boundary
	je	.noloop2		/ go right to building main loop
/
/       is count to get to longword boundary greater than total blt width?
/
	cmpl	%eax,%ecx	/ compare count to longword bdry<->blt width
	jge     .build1		/ build loop with current count
	movl	%ecx,%eax	/ set count to be X count
.build1:
	subl	%eax,%ecx	/ decrement pixel count to copy in X.
/
/	write in instruction to load %ecx for first loop(count of bytes
/	  to get destination on a longword boundary)
/
	movb	$0xB9,(%edi)	/ load opcode for mov $imm,%ecx instruction
	movl	%eax,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
.noloop1:
	movl	.addrs,%esi	/ load address for right blt by byte rop code
	movl	rop(%ebp),%edx	/ rop code (0-15)
	pushl	%ecx		/ SAVE pixels per scanline remaining to copy
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi / get address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel

	popl	%ecx		/ RESTORE
/
/	Now write main loop that copies long words
/
/	See if longwords to copy is zero, if so then no main loop
/
.noloop2:
	movl	%ecx,%eax	/ copy #of pixels remaining to blt on scanline
	andl	$3,%ecx		/ get # of bytes for last loop - use later
	shrl	$2,%eax		/ number of longwords to copy on scanline
	je	.noloop4	/ long words to copy=0, no main loop
/
/	First get address of long word code fragments, and write move 
/	instructions
/
	movl	.addrs2,%esi	/ load address for right blt by longs rop code
/
/	See if only one longword to copy, then just static copy, no loop
/
	movb	$0xB9,(%edi)	/ load opcode for mov $imm,%ecx instruction
	movl	%eax,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
.noloop3:
	movl	rop(%ebp),%edx	/ rop code (0-15)
	pushl	%ecx		/ SAVE pixels per scanline remaining to copy
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi / get address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
	popl	%ecx		/ RESTORE
/
/	Reload code fragment source pointer, for last loop structure
/
.noloop4:
	movl	.addrs,%esi	/ load address for blt by byte rop code
/
/	build loop to copy end of scanline, odd bytes
/
	cmp	$0,%ecx		/ looking for 0, no bytes to copy at the end
	je	.closeyloop	/ no bytes on end, clean up and ZOOM!
/
/	Write move instruction to load %ecx with loop amount
/
	movb	$0xB9,(%edi)	/ load opcode for mov $imm,%ecx instruction
	movl	%ecx,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
	movl	rop(%ebp),%edx	/ rop code (0-15)
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi / get address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
/
/	close up the outer loop
/
.closeyloop:
	movl	dx(%ebp),%ecx	/ count of pixels per scanline
	movl	sbytes(%ebp),%eax	/ get source scanline offset
	movl    dbytes(%ebp),%edx	/ get destination scanline offset
	test	%ebx,%ebx	/ right or left blt?
	je	.rightblt2	/ jump on rightblt
/
	subl	%ecx,%eax	/ adjust scanline offsets to account
	subl	%ecx,%edx	/   for number of pixels copied
	jmp	.bumpaddrs	
.rightblt2:
	addl	%ecx,%eax	/ adjust scanline offsets to account
	addl	%ecx,%edx	/   for number of pixels copied
/
/	Write in add instructions to bump blt source and
/	  destination pointers.
/
.bumpaddrs:
	movw	$0xc681,(%edi)	/ addl opcode to add to %esi
	movl	%eax,2(%edi)	/ write in add amount
	movw	$0xc781,6(%edi)	/ addl opcode to add to %edi
	movl	%edx,8(%edi)	/ write in add amount
/
/	Write in decrement instruction to decrement scanlines completed
/
	movb	$0x4A,12(%edi) / write in dec %edx instruction
	leal	13(%edi),%edi	/ adjust destination address for previous 
/
/	write in jg instruction based on y scanline count
/
	movw	$0x8F0F,(%edi)	/ opcode for conditional jump to top of loop
	movl	%esp,%eax
	leal	6(%edi),%edi	/ adjust destination register
	subl	%edi,%eax	/ offset to top of loop
	movl	%eax,-4(%edi)	/ write in offset
/
/	write in jmp to return code
/
	movb	$0xE9,(%edi)	/ opcode for unconditional jump
	leal	.DONE,%eax	/ location to jump to
	leal	5(%edi),%edi	/ adjust destination register
	subl	%edi,%eax	/ offset to DONE label
	movl	%eax,-4(%edi)	/ write in the offset
/
/	set up stuff, so bltcode thinks it was called
/
	movl	saddr(%ebp),%esi	/ blt source address
	movl	daddr(%ebp),%edi	/ blt destination address
	movl	dy(%ebp),%edx		/ scanline count
	test	%ebx,%ebx	/ right or left blt?
	movl	planemask(%ebp),%ebx	/ plane mask
	jne	.bltcode		/ jump on leftblt
	inc	%edi
	inc	%esi
/	
/
.bltcode:
	jmp	*%esp
/
.DONE:
	addl	$WORDSNEEDED,%esp
	popl	%ebx
	popl	%esi
	popl	%edi
	leave
	ret
/
	.data
.addrs:			/ code fragment table addresses loaded at run time
	.long	0	/ byte code fragment table address
.addrs2:
	.long	0	/ long code fragment table address
/
/	WARNING   WARNING  WARNING
/		Do not alter the order of these tables AND/OR code
/		fragments.  Code such as that in the noloop3: labeled
/		block depends on it.  The case for rop 15 uses the first
/		label in the next table to compute length of the code. 
/
.rightlong:
	.long	.rllong0
	.long	.rllong1
	.long	.rllong2
	.long	.rllong3
	.long	.rllong4
	.long	.rllong5
	.long	.rllong6
	.long	.rllong7
	.long	.rllong8
	.long	.rllong9
	.long	.rllonga
	.long	.rllongb
	.long	.rllongc
	.long	.rllongd
	.long	.rllonge
	.long	.rllongf
.rightbyte:
	.long	.rlbyte0
	.long	.rlbyte1
	.long	.rlbyte2
	.long	.rlbyte3
	.long	.rlbyte4
	.long	.rlbyte5
	.long	.rlbyte6
	.long	.rlbyte7
	.long	.rlbyte8
	.long	.rlbyte9
	.long	.rlbytea
	.long	.rlbyteb
	.long	.rlbytec
	.long	.rlbyted
	.long	.rlbytee
	.long	.rlbytef
.leftlong:
	.long	.lrlong0
	.long	.lrlong1
	.long	.lrlong2
	.long	.lrlong3
	.long	.lrlong4
	.long	.lrlong5
	.long	.lrlong6
	.long	.lrlong7
	.long	.lrlong8
	.long	.lrlong9
	.long	.lrlonga
	.long	.lrlongb
	.long	.lrlongc
	.long	.lrlongd
	.long	.lrlonge
	.long	.lrlongf
.leftbyte:
	.long	.lrbyte0
	.long	.lrbyte1
	.long	.lrbyte2
	.long	.lrbyte3
	.long	.lrbyte4
	.long	.lrbyte5
	.long	.lrbyte6
	.long	.lrbyte7
	.long	.lrbyte8
	.long	.lrbyte9
	.long	.lrbytea
	.long	.lrbyteb
	.long	.lrbytec
	.long	.lrbyted
	.long	.lrbytee
	.long	.lrbytef
.rhtmsklong:
	.long	.rlmsklong0
	.long	.rlmsklong1
	.long	.rlmsklong2
	.long	.rlmsklong3
	.long	.rlmsklong4
	.long	.rlmsklong5
	.long	.rlmsklong6
	.long	.rlmsklong7
	.long	.rlmsklong8
	.long	.rlmsklong9
	.long	.rlmsklonga
	.long	.rlmsklongb
	.long	.rlmsklongc
	.long	.rlmsklongd
	.long	.rlmsklonge
	.long	.rlmsklongf
.rhtmskbyte:
	.long	.rlmskbyte0
	.long	.rlmskbyte1
	.long	.rlmskbyte2
	.long	.rlmskbyte3
	.long	.rlmskbyte4
	.long	.rlmskbyte5
	.long	.rlmskbyte6
	.long	.rlmskbyte7
	.long	.rlmskbyte8
	.long	.rlmskbyte9
	.long	.rlmskbytea
	.long	.rlmskbyteb
	.long	.rlmskbytec
	.long	.rlmskbyted
	.long	.rlmskbytee
	.long	.rlmskbytef
.lftmsklong:
	.long	.lrmsklong0
	.long	.lrmsklong1
	.long	.lrmsklong2
	.long	.lrmsklong3
	.long	.lrmsklong4
	.long	.lrmsklong5
	.long	.lrmsklong6
	.long	.lrmsklong7
	.long	.lrmsklong8
	.long	.lrmsklong9
	.long	.lrmsklonga
	.long	.lrmsklongb
	.long	.lrmsklongc
	.long	.lrmsklongd
	.long	.lrmsklonge
	.long	.lrmsklongf
.lftmskbyte:
	.long	.lrmskbyte0
	.long	.lrmskbyte1
	.long	.lrmskbyte2
	.long	.lrmskbyte3
	.long	.lrmskbyte4
	.long	.lrmskbyte5
	.long	.lrmskbyte6
	.long	.lrmskbyte7
	.long	.lrmskbyte8
	.long	.lrmskbyte9
	.long	.lrmskbytea
	.long	.lrmskbyteb
	.long	.lrmskbytec
	.long	.lrmskbyted
	.long	.lrmskbytee
	.long	.lrmskbytef
	.long	.retcode0
.rllong0:
        subl    $4,%edi
        movl    $0,(%edi)
	dec	%ecx
	jg	.rllong0
.rllong1:
        subl    $4,%esi
	subl	$4,%edi
        movl    (%edi),%eax
        orl     (%esi),%eax
        notl    %eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllong1
.rllong2:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	notl	%eax
	andl	%eax,(%edi)
	dec	%ecx
	jg	.rllong2
.rllong3:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	notl	%eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllong3
.rllong4:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%edi),%eax
	notl	%eax
	andl	(%esi),%eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllong4
.rllong5:
	subl	$4,%edi
	xorl	$-1,(%edi)
	dec	%ecx
	jg	.rllong5
.rllong6:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rllong6
.rllong7:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%edi),%eax
	andl	(%esi),%eax
	notl	%eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllong7
.rllong8:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	andl	%eax,(%edi)
	dec	%ecx
	jg	.rllong8
.rllong9:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	xorl	(%edi),%eax
	notl	%eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllong9
.rllonga:
.rllongb:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	notl	%eax
	orl	%eax,(%edi)
	dec	%ecx
	jg	.rllongb
.rllongc:
	subl	$4,%esi
	subl	$4,%edi
	std		
/
/ 			  the std and cld could probably be moved
/			  outside this loop to a higher point, but
/			  deciding way up there for such a rare case
/			  ie: sun does not scroll windows left, right.
/			  is kinda not worth it.  
/			  Boils down to 25+9*n cycles vs 21+9*n...
/
	rep
	movsl
	cld
	addl	$4,%esi
	addl	$4,%edi
.rllongd:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%edi),%eax
	notl	%eax
	orl	(%esi),%eax
	movl	%eax,(%edi)
	dec	%ecx
	jg	.rllongd
.rllonge:
	subl	$4,%esi
	subl	$4,%edi
	movl	(%esi),%eax
	orl	%eax,(%edi)
	dec	%ecx
	jg	.rllonge
.rllongf:
	subl	$4,%edi
	movl	$-1,(%edi)
	dec	%ecx
	jg	.rllongf
.rlbyte0:
	decl	%edi
	movb	$0,(%edi)
	dec	%ecx
	jg	.rlbyte0
.rlbyte1:
	decl	%esi
	decl	%edi
	movb	(%edi),%al
	orb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte1
.rlbyte2:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	notb	%al
	andb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte2
.rlbyte3:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte3
.rlbyte4:
	decl	%esi
	decl	%edi
	movb	(%edi),%al
	notb	%al
	andb	(%esi),%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte4
.rlbyte5:
	decl	%edi
	xorb	$255,(%edi)
	dec	%ecx
	jg	.rlbyte5
.rlbyte6:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte6
.rlbyte7:
	decl	%esi
	decl	%edi
	movb	(%edi),%al
	andb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte7
.rlbyte8:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	andb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte8
.rlbyte9:
	decl	%esi
	decl	%edi
	movb	(%edi),%al
	xorb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte9
.rlbytea:
.rlbyteb:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	notb	%al
	orb	%al,(%edi)
	dec	%ecx
	jg	.rlbyteb
.rlbytec:
	decl	%esi
	decl	%edi
	std		
/
/ 			  the std and cld could probably be moved
/			  outside this loop to a higher point, but
/			  deciding way up there for such a rare case
/			  ie: sun does not scroll windows left, right.
/			  is kinda not worth it.  
/			  Boils down to 25+9*n cycles vs 21+9*n...
/
	rep
	movsb
	cld
	inc	%esi
	inc	%edi
.rlbyted:
	decl	%esi
	decl	%edi
	movb	(%edi),%al
	notb	%al
	orb	(%esi),%al
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbyted
.rlbytee:
	decl	%esi
	decl	%edi
	movb	(%esi),%al
	orb	%al,(%edi)
	dec	%ecx
	jg	.rlbytee
.rlbytef:
	decl	%edi
	movb	$255,(%edi)
	dec	%ecx
	jg	.rlbytef
.lrlong0:
	movl	$0,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong0
.lrlong1:
	movl	(%edi),%eax
	orl	(%esi),%eax
	notl	%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong1
.lrlong2:
	movl	(%esi),%eax
	notl	%eax
	andl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong2
.lrlong3:
	movl	(%esi),%eax
	notl	%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong3
.lrlong4:
	movl	(%edi),%eax
	notl	%eax
	andl	(%esi),%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong4
.lrlong5:
	xorl	$-1,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong5
.lrlong6:
	movl	(%esi),%eax
	xorl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong6
.lrlong7:
	movl	(%edi),%eax
	andl	(%esi),%eax
	notl	%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong7
.lrlong8:
	movl	(%esi),%eax
	andl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrlong8
.lrlong9:
	movl	(%esi),%eax
	xorl	(%edi),%eax
	notl	%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong9
.lrlonga:
.lrlongb:
	movl	(%esi),%eax
	notl	%eax
	orl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongb
.lrlongc:
	rep
	movsl
.lrlongd:
	movl	(%edi),%eax
	notl	%eax
	orl	(%esi),%eax
	movl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongd
.lrlonge:
	movl	(%esi),%eax
	orl	%eax,(%edi)
	addl	$4,%esi
	addl	$4,%edi
	dec	%ecx
	jg	.lrlonge
.lrlongf:
	movl	$-1,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongf
.lrbyte0:
	movb	$0,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte0
.lrbyte1:
	movb	(%edi),%al
	orb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte1
.lrbyte2:
	movb	(%esi),%al
	notb	%al
	andb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte2
.lrbyte3:
	movb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte3
.lrbyte4:
	movb	(%edi),%al
	notb	%al
	andb	(%esi),%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte4
.lrbyte5:
	xorb	$255,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte5
.lrbyte6:
	movb	(%esi),%al
	xorb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte6
.lrbyte7:
	movb	(%edi),%al
	andb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte7
.lrbyte8:
	movb	(%esi),%al
	andb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte8
.lrbyte9:
	movb	(%edi),%al
	xorb	(%esi),%al
	notb	%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyte9
.lrbytea:
.lrbyteb:
	movb	(%esi),%al
	notb	%al
	orb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyteb
.lrbytec:
	rep
	movsb
.lrbyted:
	movb	(%edi),%al
	notb	%al
	orb	(%esi),%al
	movb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbyted
.lrbytee:
	movb	(%esi),%al
	orb	%al,(%edi)
	incl	%esi
	incl	%edi
	dec	%ecx
	jg	.lrbytee
.lrbytef:
	movb	$255,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbytef
.rlmsklong0:
	subl	$4,%edi
	movl	%ebx,%eax
	notl	%eax
	andl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong0
.rlmsklong1:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	notl	%eax
	orl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong1
.rlmsklong2:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	andl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong2
.rlmsklong3:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	notl	%eax
	xorl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong3
.rlmsklong4:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	orl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong4
.rlmsklong5:
	subl	$4,%edi
	xorl	%ebx,(%edi)
	dec	%ecx
	jg	.rlmsklong5
.rlmsklong6:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong6
.rlmsklong7:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%edi),%eax
	notl	%eax
	orl	(%esi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong7
.rlmsklong8:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	notl	%eax
	andl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong8
.rlmsklong9:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	notl	%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklong9
.rlmsklonga:
.rlmsklongb:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	notl	%eax
	andl	%ebx,%eax
	orl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklongb
.rlmsklongc:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	xorl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklongc
.rlmsklongd:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	andl	(%edi),%eax
	notl	%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklongd
.rlmsklonge:
	subl	$4,%edi
	subl	$4,%esi
	movl	(%esi),%eax
	andl	%ebx,%eax
	orl	%eax,(%edi)
	dec	%ecx
	jg	.rlmsklonge
.rlmsklongf:
	subl	$4,%edi
	orl	%ebx,(%edi)
	dec	%ecx
	jg	.rlmsklongf
.rlmskbyte0:
	dec	%edi
	movb	%bl,%al
	notb	%al
	andb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte0
.rlmskbyte1:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	notb	%al
	orb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte1
.rlmskbyte2:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	andb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte2
.rlmskbyte3:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	notb	%al
	xorb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte3
.rlmskbyte4:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	orb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte4
.rlmskbyte5:
	dec	%edi
	xorb	%bl,(%edi)
	dec	%ecx
	jg	.rlmskbyte5
.rlmskbyte6:
	dec	%edi
	dec	%esi
	movb	%bl,%al
	andb	(%esi),%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte6
.rlmskbyte7:
	dec	%edi
	dec	%esi
	movb	(%edi),%al
	notb	%al
	orb	(%esi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte7
.rlmskbyte8:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	notb	%al
	andb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte8
.rlmskbyte9:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	notb	%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyte9
.rlmskbytea:
.rlmskbyteb:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	notb	%al
	andb	%bl,%al
	orb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyteb
.rlmskbytec:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	xorb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbytec
.rlmskbyted:
	dec	%edi
	dec	%esi
	movb	(%esi),%al
	andb	(%edi),%al
	notb	%al
	andb	%bl,%al
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbyted
.rlmskbytee:
	dec	%edi
	dec	%esi
	movb	%bl,%al
	andb	(%esi),%al
	orb	%al,(%edi)
	dec	%ecx
	jg	.rlmskbytee
.rlmskbytef:
	dec	%edi
	orb	%bl,(%edi)
	dec	%ecx
	jg	.rlmskbytef
.lrmsklong0:
	movl	%ebx,%eax
	notl	%eax
	andl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong0
.lrmsklong1:
	movl	(%esi),%eax
	notl	%eax
	orl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong1
.lrmsklong2:
	movl	(%esi),%eax
	andl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong2
.lrmsklong3:
	movl	(%esi),%eax
	notl	%eax
	xorl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong3
.lrmsklong4:
	movl	(%esi),%eax
	orl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong4
.lrmsklong5:
	xorl	%ebx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong5
.lrmsklong6:
	movl	(%esi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong6
.lrmsklong7:
	movl	(%edi),%eax
	notl	%eax
	orl	(%esi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong7
.lrmsklong8:
	movl	(%esi),%eax
	notl	%eax
	andl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong8
.lrmsklong9:
	movl	(%esi),%eax
	notl	%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklong9
.lrmsklonga:
.lrmsklongb:
	movl	(%esi),%eax
	notl	%eax
	andl	%ebx,%eax
	orl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklongb
.lrmsklongc:
	movl	(%esi),%eax
	xorl	(%edi),%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklongc
.lrmsklongd:
	movl	(%esi),%eax
	andl	(%edi),%eax
	notl	%eax
	andl	%ebx,%eax
	xorl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklongd
.lrmsklonge:
	movl	(%esi),%eax
	andl	%ebx,%eax
	orl	%eax,(%edi)
	addl	$4,%edi
	addl	$4,%esi
	dec	%ecx
	jg	.lrmsklonge
.lrmsklongf:
	movl	%ebx,%eax
	orl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklongf
.lrmskbyte0:
	movb	%bl,%al
	notb	%al
	andb	%al,(%edi)
	inc	%edi
	dec	%ecx
	jg	.lrmskbyte0
.lrmskbyte1:
	movb	(%esi),%al
	notb	%al
	orb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte1
.lrmskbyte2:
	movb	(%esi),%al
	andb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte2
.lrmskbyte3:
	movb	(%esi),%al
	notb	%al
	xorb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte3
.lrmskbyte4:
	movb	(%esi),%al
	orb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte4
.lrmskbyte5:
	xorb	%bl,(%edi)
	inc	%edi
	dec	%ecx
	jg	.lrmskbyte5
.lrmskbyte6:
	movb	%bl,%al
	andb	(%esi),%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte6
.lrmskbyte7:
	movb	(%edi),%al
	notb	%al
	orb	(%esi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte7
.lrmskbyte8:
	movb	(%esi),%al
	notb	%al
	andb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte8
.lrmskbyte9:
	movb	(%esi),%al
	notb	%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyte9
.lrmskbytea:
.lrmskbyteb:
	movb	(%esi),%al
	notb	%al
	andb	%bl,%al
	orb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyteb
.lrmskbytec:
	movb	(%esi),%al
	xorb	(%edi),%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbytec
.lrmskbyted:
	movb	(%esi),%al
	andb	(%edi),%al
	notb	%al
	andb	%bl,%al
	xorb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbyted
.lrmskbytee:
	movb	%bl,%al
	andb	(%esi),%al
	orb	%al,(%edi)
	inc	%edi
	inc	%esi
	dec	%ecx
	jg	.lrmskbytee
.lrmskbytef:
	orb	%bl,(%edi)
	inc	%edi
	dec	%ecx
	jg	.lrmskbytef
.retcode0:
	.long 	0
