.file	"VEC-sun386.s"
/
/ @(#)m8VC-sun386.s 23.1 90/03/22 Copyright 1988 Sun Micro
/
/	This file contains the routine "vectcompile", which rasterizes 
/	"zero width" lines for the i386, depth 8. Called from "sh_fb_Vect_386"
/	in vector_386.c

/
/	vectcompile(pix, color, ropcode, err, erra, errb, bpsl, left,
/		    lineiny, count, plane_enable);
.set	addr,		8	/ dest address
.set	color,		12	/ what to put there
.set	rop,		16	/ rop index, 0-15
.set	err,		20	/ err
.set	erra,		24	/ erra
.set	errb,		28	/ errb
.set	bpsl,		32	/ scanline offset in bytes
.set	left,		36	/ right to left boolean, 1 if r->l
.set	lineiny,	40	/ iny or inx boolean
.set	count,		44	/ how many pixels to light
.set	planemask,	48	/ plane mask
/
.set	WORDSNEEDED,	92	/ 23 longwords needed to write code in
.version	"sun386-1.0"
.optim
.data
.iflabela:
	addl	%ebp,%esi
	testl	%esi,%esi
	jl	.iflabJMP	/ THIS label overwritten at runtime.
.iflabJMP:
	subl	40+WORDSNEEDED(%esp),%esi	/ 40(%esp) is errb, but is 40 
                                             / cuz of the pushs to save regs.
.iflabelb:
.text
.globl	vectcompile_8
/
/ this first part decides what kind of line we are dealing with: vertical,
/ horizontal, 45 degree, or general. just figure it out, and jump to the
/ appropriate label.
/
vectcompile_8:
	pushl	%ebp
	movl	%esp,%ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$WORDSNEEDED,%esp	/ space on the stack to write code
	movl	erra(%ebp),%eax
	cmp	$0,%eax		/ see if erra == 0
	je	.chkbuildhori	/ if so, check if horiz
				/ else, is 45 degree?
	cmp	%eax,errb(%ebp)	/ check if erra == errb
	je	.build45	/ it's a 45 deg line
	jmp	.buildgen	/ general vector, go build it
.chkbuildhori:
	cmp	$0,lineiny(%ebp) / erra == 0, check if horizontal
	jne	.buildvert	/ if so, jump to build vertical vector
				/ else fall into horizontal case
/
/   HORIZONTAL CASE - writes appropriate code to do a horizontal vector, either
/		      left to right, or right to left. builds 3 loops: first
/		      loop lights up pixels until a longword boundary is 
/		      reached, second loop lights up 4 pixels at a time, and
/		      third loop lights up residuals.
/
.buildhori:
	movl	%esp,%edi	/ load address to write code at
	movl	addr(%ebp),%eax / dest addr into eax
	movl	left(%ebp),%ebx / left into ebx
	movl	count(%ebp),%ecx / count into ecx
	incl	%ecx		/ need to loop >= 0, easier to inc count
	leal	.addrs,%esi	/ load position to write table addresses
	movl	$.lrbyte,(%esi)	/ byte is a table that has fragments to
				/ light up a pixel correctly
	movl	$.lrlong,4(%esi) / long tables light 4 pixels at once
	testl	%ebx,%ebx	/ left or right
	je	.msklft		/ its a left line follow jmp
	incl	%eax		/ determine number of bytes on r-l
	movl	$.rlbyte,(%esi)	/ not a l-r line, so load r-l versions 
	movl	$.rllong,4(%esi)
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.starthoribuild	/ no plane mask, jump
	movl	$.rlmskbyte,(%esi) / have a planemask, load msk tables
	movl	$.rlmsklong,4(%esi)
	jmp	.starthoribuild
.msklft:
	negl	%eax		/ to determine bytes to copy on a l-r
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.starthoribuild
	movl	$.lrmskbyte,(%esi) / have mask, load msk tables
	movl	$.lrmsklong,4(%esi)
.starthoribuild:
	andl	$3,%eax		/ strip off the number of bytes
	cmp	$0,%eax		/ looking for 0, then already on long boundary
	je	.noloop2	/ go right to building main loop
	cmpl	%eax,%ecx	/ compare count to lngword bdry vs. vect length
	jge	.build1		/ build loop with current count
	movl	%ecx,%eax	/ set count to be X count
.build1:
	subl	%eax,%ecx	/ decrement pixel count to copy in X.
/
/	write in instruction to load %ecx for first loop (count of bytes
/	to get destination on a longword boundary)
/
	movb	$0xB9,(%edi)	/ load opcode for mov instruction (ecx)
	movl	%eax,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
	movl	.addrs,%esi	/ load address for byte table
	movl	rop(%ebp),%edx	/ rop code (0-15)
	pushl	%ecx		/ SAVE pixels per scanline remaining to copy
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry itable
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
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
	movl	%ecx,%eax	/ copy #of pixels remaining to hit on scanline
	shrl	$2,%eax		/ number of longwords to copy on scanline
	je	.noloop4	/ long words to copy=0, no main loop
/
/	First get address of long word code fragments, and write move
/	instructions
/
	movl	.addrs2,%esi	/ table that has frags to do 4 pixels
	movb	$0xB9,(%edi)	/ load opcode for mov instruction (ecx)
	movl	%eax,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
	movl	rop(%ebp),%edx	/ rop code (0-15)
	pushl	%ecx		/ SAVE pixels per scanline remaining to copy
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry in table
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
	popl	%ecx		/ RESTORE
/
/	Reload code fragment source pointer, for last loop structure
/
.noloop4:
	movl	.addrs,%esi	/ load address for byte rop code
/
/	build loop to fill to end of scanline, odd bytes
/
	andl	$3,%ecx		/ get # of bytes for last loop - use later
				/ looking for 0, no bytes to copy at the end
	je	.horretcode	/ no bytes on end, clean up and ZOOM!

/
/	Write move instruction to load %ecx with loop amount
/
	movb	$0xB9,(%edi)	/ load opcode for mov $XX,%ecx
	movl	%ecx,1(%edi)	/ write immediate count for mov instruction
	addl	$5,%edi		/ bump write code address
/
/	write in code to do pixel write with raster op
/
	movl	rop(%ebp),%edx	/ rop code (0-15)
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry in table
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
.horretcode:
        movb    $0xE9,(%edi)    / opcode for unconditional jump
        leal    .retcode0,%eax  / location to jump to
        leal    5(%edi),%edi    / adjust destination register
        subl    %edi,%eax       / offset to retcode0 label
        movl    %eax,-4(%edi)   / write in the offset
/
/	set up stuff, so compiled code can run.
/
	movl	addr(%ebp),%edi / destination address
	movl	color(%ebp),%eax / pixel value
	movl	%eax,%ecx	/ copy pixel value to ecx
	shll	$8,%ecx		/ spread the pixel value
	orl	%ecx,%eax
	movl	%eax,%ecx
	shll	$16,%ecx
	orl	%ecx,%eax
	movl	count(%ebp),%ecx / count
	test	%ebx,%ebx	/ right or left
	movl	planemask(%ebp),%ebx / plane mask
	je	.horizrun	/ jump on l-r line
	inc	%edi
.horizrun:
	jmp	*%esp		/ draw the vector
/   END HORIZONTAL
/
/
/
/   VERTICAL CASE - writes code to do one vertical line. basically just like
/		    the general case, except there are less decisions to make,
/		    so there is less setup time.
/
.buildvert:
	movl	%esp,%edi	/ load address to write code at
	leal	.byte,%esi	/ put addr of table in addr
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.startvertbuild	/ no plane mask, jump
	leal	.mskbyte,%esi	/ there is a planemask, load msktable
.startvertbuild:
	movl	bpsl(%ebp),%eax / bpsl in eax
	movl	rop(%ebp),%edx	/ put ropcode in edx
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry in table
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
/
/	Insert add $XXX,%edi to increase pointer by bytes per line
/
	movl	$0xc781,(%edi)	/ opcode for addl to edi
	movl	%eax,2(%edi)	/ mov bpsl into instr
	leal	6(%edi),%edi	/ update code ptr
	jmp	.finish
/   END VERTICAL
/
/
/   45 DEGREE CASE - might be getting out of hand with special cases, but this
/		     was fairly easy to check for, so what the heck. Looks a 
/		     lot like the general case, except we *know* we are going
/		     to step every iteration, so we don't put in logic to test
/		     err each time. makes a big difference.
/
.build45:
	movl	%esp,%edi	/ load address to write code at
	leal	.byte,%esi	/ load addr of table into esi
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.start45build	/ no plane mask, jump
	leal	.mskbyte,%esi	/ there is a planemask, load msktable
.start45build:
	movl	bpsl(%ebp),%eax / bpsl in eax
	movl	left(%ebp),%ebx / left into ebx
	movl	rop(%ebp),%edx	/ put ropcode in edx
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry in table
	movl	lineiny(%ebp),%edx / move lineiny into edx for later
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
/
/ now need to insert code to update the address pointer. first, three possible,
/ increment addr, decrement addr, or add bpsl to addr. once that is decided,
/ we need to make another update to the address pointer, but the first choice
/ limits what the second one will be: if we chose to inc or dec the pointer,
/ we will add bpsl to the pointer. if we added bpsl to the pointer, we check
/ left and either inc or dec.
/
	cmp	$0,%edx		/ lineiny?
	je	.dec45addrx	/ jump to decrement address in x
	movl	$0xc781,(%edi)	/ opcode for addl to esi
	movl	%eax,2(%edi)	/ mov bpsl into instr
	leal	6(%edi),%edi	/ update code address pointer
	cmp	$0,%ebx		/ left?
	je	.inc45addry	/ iny, l-r, so jump to inc45addry
	movb	$0x4f,(%edi)	/ load opcode for decrement instruction
	incl	%edi		/ bump write code address
	jmp	.finish
.inc45addry:
	movb	$0x47,(%edi)	/ load opcode for increment instruction
	incl	%edi		/ bump write code address
	jmp	.finish
.dec45addrx:
	cmp	$0,%ebx		/ left?
	je	.inc45addrx	/ if l-r, go increment addr
	movb	$0x4f,(%edi)	/ load opcode for decrement instruction
	movl	$0xc781,1(%edi) / opcode for addl to esi
	movl	%eax,3(%edi)	/ mov bpsl into instr
	leal	7(%edi),%edi	/ update write code address
	jmp	.finish 
.inc45addrx:
	movb	$0x47,(%edi)	/ load opcode for increment instruction
	movl	$0xc781,1(%edi) / opcode for addl to esi 
	movl	%eax,3(%edi)	/ mov bpsl into instr 
	leal	7(%edi),%edi	/ update write code address
	jmp	.finish
/  END 45 CASE
/

/
/   GENERAL CASE - handles all other types of vectors. one while loop: lights
/		   up a pixel, updates pointer, computes err and possibly
/		   takes step, loop.
/
.buildgen:
	movl	%esp,%edi	/ load address to write code at
	leal	.byte,%esi	/ load addr of table into esi
	cmp	$0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.startbuild	/ see, I told you no plane mask, jump
	leal	.mskbyte,%esi	/ oh well, my guess was wrong...
.startbuild:
	movl	bpsl(%ebp),%eax / bpsl in eax
	movl	left(%ebp),%ebx	/ left into ebx
	movl	rop(%ebp),%edx	/ put ropcode in edx
	shl	$2,%edx		/ index into table of code fragment pointers
	addl	%edx,%esi	/ address of correct entry in table
	movl	lineiny(%ebp),%edx / move lineiny into edx for later
	movl	4(%esi),%ecx	/ address of code fragment from next entry in
				/ table.  This is where to end the copy.
	movl	(%esi),%esi	/ address of code fragment to copy
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the rop and set pixel
	cmp	$0,%edx		/ lineiny?
	je	.decaddrx	/ jump to decrement address in x
				/ else increment in y
	movl	$0xc781,(%edi)	/ opcode for addl to esi
	movl	%eax,2(%edi)	/ mov bpsl into instr
	leal	6(%edi),%edi	/ update write code address
	jmp	.calcerr
/
.decaddrx:
	cmp	$0,%ebx		/ left?
	je	.incaddrx	/ l-r, go increment addr
	movb	$0x4f,(%edi)	/ load opcode for decrement instruction
	incl	%edi		/ bump write code address
	jmp	.calcerr
/
.incaddrx:
	movb	$0x47,(%edi)	/ load opcode for increment instruction
	incl	%edi		/ bump write code address
/
.calcerr:
	leal	.iflabela,%esi	/ start of if code
	leal	.iflabelb,%ecx	/ end of if code
	subl	%esi,%ecx	/ determine length of copy
	rep			/ copy number of bytes whose count is in %ecx
	movsb			/ copy in the code to do the err calc
	cmp	$0,%edx		/ are we in y or x?
	je	.incaddrx2	/ add bpsl to pix
	cmp	$0,%ebx		/ left?
	je	.incaddry	/ iny, l-r, so jump to incaddry
	movb	$0x4f,(%edi)	/ load opcode for decrement instruction
	incl	%edi		/ bump write code address
	movl	$[.iflabelb - .iflabJMP + 0x1],[.iflabJMP - .iflabelb - 0x1 - 0x4](%edi)
				/ write in offset to jmp to
				/ This instruction writes in a jump offset in
				/ a preceding jl instruction that is in the 
				/ iflabela - iflabelb code fragment.  In this
				/ case the +0x1 is the size of the deccrement
				/ instruction written in.  the -0x4 is the 
				/ difference between the offset and where the
				/ offset is written too.  Ie: the offset is
				/ is minus 4 back into the jl instruction.
	jmp	.finish
/
.incaddrx2:
	movl	$0xc781,(%edi)	/ opcode for addl to esi
	movl	%eax,2(%edi)	/ mov bpsl into instr
	leal	6(%edi),%edi	/ update write code address
	movl	$[.iflabelb - .iflabJMP + 0x6],[.iflabJMP - .iflabelb - 0x6 - 0x4](%edi)
	jmp	.finish
/
.incaddry:
	movb	$0x47,(%edi)	/ load opcode for increment instruction
	incl	%edi		/ bump write code address
	movl	$[.iflabelb - .iflabJMP + 0x1],[.iflabJMP - .iflabelb - 0x1 - 0x4](%edi)
/
.finish:
	movl	$0x49,(%edi)	/ write in decrement instruction (ecx)
	movw	$0x8D0F,1(%edi) / opcode for cond jump to top of loop (jge)
	leal	7(%edi),%edi	/ adjust destination register
	movl	%esp,%eax	/ stack top is where we will jump back to, so
				/ load it for jump calculation
	subl	%edi,%eax	/ subtract current addr from stack top, then...
	movl	%eax,-4(%edi)	/ write in offset
/
/	write in return code
/
.retcode:
        movb    $0xE9,(%edi)    / opcode for unconditional jump
        leal    .retcode0,%eax  / location to jump to
        leal    5(%edi),%edi    / adjust destination register
        subl    %edi,%eax       / offset to retcode0 label
        movl    %eax,-4(%edi)   / write in the offset
/
/	set up stuff, so compiled code is set to run.
/
	movl	addr(%ebp),%edi	/ destination address
	movl	color(%ebp),%eax / pixel value
	movl	planemask(%ebp),%ebx / plane mask
	movl	err(%ebp),%esi	/ err
	movl	count(%ebp),%ecx / count
	movl	erra(%ebp),%ebp	/ erra
	jmp	*%esp		/ draw the vector
/
/
.retcode0:
	addl	$WORDSNEEDED,%esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
/
	.data
.addrs:
	.long	0
.addrs2:
	.long	0
.byte:
	.long	.byte0
	.long	.byte1
	.long	.byte2
	.long	.byte3
	.long	.byte4
	.long	.byte5
	.long	.byte6
	.long	.byte7
	.long	.byte8
	.long	.byte9
	.long	.bytea
	.long	.byteb
	.long	.bytec
	.long	.byted
	.long	.bytee
	.long	.bytef
.mskbyte:
	.long	.mskbyte0
	.long	.mskbyte1
	.long	.mskbyte2
	.long	.mskbyte3
	.long	.mskbyte4
	.long	.mskbyte5
	.long	.mskbyte6
	.long	.mskbyte7
	.long	.mskbyte8
	.long	.mskbyte9
	.long	.mskbytea
	.long	.mskbyteb
	.long	.mskbytec
	.long	.mskbyted
	.long	.mskbytee
	.long	.mskbytef
.rlbyte:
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
.rlmskbyte:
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
.lrbyte:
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
.lrmskbyte:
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
.rllong:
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
.rlmsklong:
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
.lrlong:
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
.lrmsklong:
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
	.long	.lrmskend
.byte0:
	movb	$0,(%edi)
.byte1:	
	movb	(%edi),%dl
	orb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
.byte2:
	movb	%al,%dl
	notb	%dl
	andb	%dl,(%edi)
.byte3:
	movb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
.byte4:
	movb	(%edi),%dl
	notb	%dl
	andb	%al,%dl
	movb	%dl,(%edi)
.byte5:
	xorb	$255,(%edi)
.byte6:
	xorb	%al,(%edi)
.byte7:
	movb	(%edi),%dl
	andb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
.byte8:
	andb	%al,(%edi)
.byte9:
	movb	(%edi),%dl
	xorb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
.bytea:
.byteb:
	movb	%al,%dl
	notb	%dl
	orb	%dl,(%edi)
.bytec:
	movb	%al,(%edi)
.byted:
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	movb	%dl,(%edi)
.bytee:
	movb	%al,%dl
	orb	%dl,(%edi)
.bytef:
	movb	$255,(%edi)
.mskbyte0:
	movb	%bl,%dl
	notb	%dl
	andb	%dl,(%edi)
.mskbyte1:
	movb	%al,%dl
	notb	%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyte2:
	movb	%al,%dl
	andb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyte3:
	movb	%al,%dl
	notb	%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyte4:
	movb	%al,%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyte5:
	xorb	%bl,(%edi)
.mskbyte6:
	movb	%bl,%dl
	andb	%al,%dl
	xorb	%dl,(%edi)
.mskbyte7:
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyte8:
	movb	%al,%dl
.mskbyte9:
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbytea:
.mskbyteb:
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	orb	%dl,(%edi)
.mskbytec:
	movb	%al,%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbyted:
	movb	%al,%dl
	andb	(%edi),%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
.mskbytee:
	movb	%bl,%dl
	andb	%al,%dl
	orb	%dl,(%edi)
.mskbytef:
	orb	%bl,(%edi)
.rlbyte0:
	decl	%edi
	movb	$0,(%edi)
	dec	%ecx
	jg	.rlbyte0
.rlbyte1:
	decl	%edi
	movb	(%edi),%dl
	orb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte1
.rlbyte2:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	andb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte2
.rlbyte3:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte3
.rlbyte4:
	decl	%edi
	movb	(%edi),%dl
	notb	%dl
	andb	%al,%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte4
.rlbyte5:
	decl	%edi
	xorb	$255,(%edi)
	dec	%ecx
	jg	.rlbyte5
.rlbyte6:
	decl	%edi
	xorb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte6
.rlbyte7:
	decl	%edi
	movb	(%edi),%dl
	andb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte7
.rlbyte8:
	decl	%edi
	andb	%al,(%edi)
	dec	%ecx
	jg	.rlbyte8
.rlbyte9:
	decl	%edi
	movb	(%edi),%dl
	xorb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyte9
.rlbytea:
.rlbyteb:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	orb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyteb
.rlbytec:
	decl	%edi
	movb	%al,(%edi)
	dec	%ecx
	jg	.rlbytec
.rlbyted:
	decl	%edi
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	movb	%dl,(%edi)
	dec	%ecx
	jg	.rlbyted
.rlbytee:
	decl	%edi
	movb	%al,%dl
	orb	%dl,(%edi)
	dec	%ecx
	jg	.rlbytee
.rlbytef:
	decl	%edi
	movb	$255,(%edi)
	dec	%ecx
	jg	.rlbytef
.rlmskbyte0:
	decl	%edi
	movb	%bl,%dl
	notb	%dl
	andb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte0
.rlmskbyte1:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte1
.rlmskbyte2:
	decl	%edi
	movb	%al,%dl
	andb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte2
.rlmskbyte3:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte3
.rlmskbyte4:
	decl	%edi
	movb	%al,%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte4
.rlmskbyte5:
	decl	%edi
	xorb	%bl,(%edi)
	dec	%ecx
	jg	.rlmskbyte5
.rlmskbyte6:
	decl	%edi
	movb	%bl,%dl
	andb	%al,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte6
.rlmskbyte7:
	decl	%edi
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte7
.rlmskbyte8:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	andb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte8
.rlmskbyte9:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyte9
.rlmskbytea:
.rlmskbyteb:
	decl	%edi
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	orb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyteb
.rlmskbytec:
	decl	%edi
	movb	%al,%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbytec
.rlmskbyted:
	decl	%edi
	movb	%al,%dl
	andb	(%edi),%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbyted
.rlmskbytee:
	decl	%edi
	movb	%bl,%dl
	andb	%al,%dl
	orb	%dl,(%edi)
	dec	%ecx
	jg	.rlmskbytee
.rlmskbytef:
	decl	%edi
	orb	%bl,(%edi)
	dec	%ecx
	jg	.rlmskbytef
.lrbyte0:
	movb	$0,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte0
.lrbyte1:
	movb	(%edi),%dl
	orb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte1
.lrbyte2:
	movb	%al,%dl
	notb	%dl
	andb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte2
.lrbyte3:
	movb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte3
.lrbyte4:
	movb	(%edi),%dl
	notb	%dl
	andb	%al,%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte4
.lrbyte5:
	xorb	$255,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte5
.lrbyte6:
	xorb	%al,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte6
.lrbyte7:
	movb	(%edi),%dl
	andb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte7
.lrbyte8:
	andb	%al,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte8
.lrbyte9:
	movb	(%edi),%dl
	xorb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyte9
.lrbytea:
.lrbyteb:
	movb	%al,%dl
	notb	%dl
	orb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyteb
.lrbytec:
	movb	%al,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbytec
.lrbyted:
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	movb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbyted
.lrbytee:
	movb	%al,%dl
	orb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbytee
.lrbytef:
	movb	$255,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrbytef
.lrmskbyte0:
	movb	%bl,%dl
	notb	%dl
	andb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte0
.lrmskbyte1:
	movb	%al,%dl
	notb	%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte1
.lrmskbyte2:
	movb	%al,%dl
	andb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte2
.lrmskbyte3:
	movb	%al,%dl
	notb	%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte3
.lrmskbyte4:
	movb	%al,%dl
	orb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte4
.lrmskbyte5:
	xorb	%bl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte5
.lrmskbyte6:
	movb	%bl,%dl
	andb	%al,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte6
.lrmskbyte7:
	movb	(%edi),%dl
	notb	%dl
	orb	%al,%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte7
.lrmskbyte8:
	movb	%al,%dl
	notb	%dl
	andb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte8
.lrmskbyte9:
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyte9
.lrmskbytea:
.lrmskbyteb:
	movb	%al,%dl
	notb	%dl
	andb	%bl,%dl
	orb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyteb
.lrmskbytec:
	movb	%al,%dl
	xorb	(%edi),%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbytec
.lrmskbyted:
	movb	%al,%dl
	andb	(%edi),%dl
	notb	%dl
	andb	%bl,%dl
	xorb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbyted
.lrmskbytee:
	movb	%bl,%dl
	andb	%al,%dl
	orb	%dl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbytee
.lrmskbytef:
	orb	%bl,(%edi)
	incl	%edi
	dec	%ecx
	jg	.lrmskbytef
.rllong0:
	subl	$4,%edi
	movl	$0,(%edi)
	dec	%ecx
	jg	.rllong0
.rllong1:
	subl	$4,%edi
	movl	(%edi),%edx
	orl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllong1
.rllong2:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	andl	%edx,(%edi)
	dec	%ecx
	jg	.rllong2
.rllong3:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllong3
.rllong4:
	subl	$4,%edi
	movl	(%edi),%edx
	notl	%edx
	andl	%eax,%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllong4
.rllong5:
	subl	$4,%edi
	xorl	$-1,(%edi)
	dec	%ecx
	jg	.rllong5
.rllong6:
	subl	$4,%edi
	movl	%eax,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rllong6
.rllong7:
	subl	$4,%edi
	movl	(%edi),%edx
	andl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllong7
.rllong8:
	subl	$4,%edi
	movl	%eax,%edx
	andl	%edx,(%edi)
	dec	%ecx
	jg	.rllong8
.rllong9:
	subl	$4,%edi
	movl	%eax,%edx
	xorl	(%edi),%edx
	notl	%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllong9
.rllonga:
.rllongb:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	orl	%edx,(%edi)
	dec	%ecx
	jg	.rllongb
.rllongc:
	subl	$4,%edi
	std
	rep
	stosl
	cld
	addl	$4,%edi
.rllongd:
	subl	$4,%edi
	movl	(%edi),%edx
	notl	%edx
	orl	%eax,%edx
	movl	%edx,(%edi)
	dec	%ecx
	jg	.rllongd
.rllonge:
	subl	$4,%edi
	movl	%eax,%edx
	orl	%edx,(%edi)
	dec	%ecx
	jg	.rllonge
.rllongf:
	subl	$4,%edi
	movl	$-1,(%edi)
	dec	%ecx
	jg	.rllongf
.rlmsklong0:
	subl	$4,%edi
	movl	%ebx,%edx
	notl	%edx
	andl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong0
.rlmsklong1:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	orl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong1
.rlmsklong2:
	subl	$4,%edi
	movl	%eax,%edx
	andl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong2
.rlmsklong3:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	xorl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong3
.rlmsklong4:
	subl	$4,%edi
	movl	%eax,%edx
	orl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong4
.rlmsklong5:
	subl	$4,%edi
	xorl	%ebx,(%edi)
	dec	%ecx
	jg	.rlmsklong5
.rlmsklong6:
	subl	$4,%edi
	movl	%eax,%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong6
.rlmsklong7:
	subl	$4,%edi
	movl	(%edi),%edx
	notl	%edx
	orl	%eax,%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong7
.rlmsklong8:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	andl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong8
.rlmsklong9:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklong9
.rlmsklonga:
.rlmsklongb:
	subl	$4,%edi
	movl	%eax,%edx
	notl	%edx
	andl	%ebx,%edx
	orl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklongb
.rlmsklongc:
	subl	$4,%edi
	movl	%eax,%edx
	xorl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklongc
.rlmsklongd:
	subl	$4,%edi
	movl	%eax,%edx
	andl	(%edi),%edx
	notl	%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklongd
.rlmsklonge:
	subl	$4,%edi
	movl	%eax,%edx
	andl	%ebx,%edx
	orl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklonge
.rlmsklongf:
	subl	$4,%edi
	movl	%ebx,%edx
	orl	%edx,(%edi)
	dec	%ecx
	jg	.rlmsklongf
.lrlong0:
	movl	$0,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong0
.lrlong1:
	movl	(%edi),%edx
	orl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong1
.lrlong2:
	movl	%eax,%edx
	notl	%edx
	andl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong2
.lrlong3:
	movl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong3
.lrlong4:
	movl	(%edi),%edx
	notl	%edx
	andl	%eax,%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong4
.lrlong5:
	xorl	$-1,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong5
.lrlong6:
	movl	%eax,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong6
.lrlong7:
	movl	(%edi),%edx
	andl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong7
.lrlong8:
	movl	%eax,%edx
	andl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong8
.lrlong9:
	movl	%eax,%edx
	xorl	(%edi),%edx
	notl	%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlong9
.lrlonga:
.lrlongb:
	movl	%eax,%edx
	notl	%edx
	orl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongb
.lrlongc:
	rep
	stosl
.lrlongd:
	movl	(%edi),%edx
	notl	%edx
	orl	%eax,%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongd
.lrlonge:
	movl	%eax,%edx
	orl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlonge
.lrlongf:
	movl	$-1,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrlongf
.lrmsklong0:
	movl	%ebx,%edx
	notl	%edx
	andl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong0
.lrmsklong1:
	movl	%eax,%edx
	notl	%edx
	orl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong1
.lrmsklong2:
	movl	%eax,%edx
	andl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong2
.lrmsklong3:
	movl	%eax,%edx
	notl	%edx
	xorl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong3
.lrmsklong4:
	movl	%eax,%edx
	orl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong4
.lrmsklong5:
	xorl	%ebx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong5
.lrmsklong6:
	movl	%eax,%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong6
.lrmsklong7:
	movl	(%edi),%edx
	notl	%edx
	orl	%eax,%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong7
.lrmsklong8:
	movl	%eax,%edx
	notl	%edx
	andl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong8
.lrmsklong9:
	movl	%eax,%edx
	notl	%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklong9
.lrmsklonga:
.lrmsklongb:
	movl	%eax,%edx
	notl	%edx
	andl	%ebx,%edx
	orl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklongb
.lrmsklongc:
	movl	%eax,%edx
	xorl	(%edi),%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklongc
.lrmsklongd:
	movl	%eax,%edx
	andl	(%edi),%edx
	notl	%edx
	andl	%ebx,%edx
	xorl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklongd
.lrmsklonge:
	movl	%eax,%edx
	andl	%ebx,%edx
	orl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklonge
.lrmsklongf:
	movl	%ebx,%edx
	orl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.lrmsklongf
.lrmskend:
	.long	0

