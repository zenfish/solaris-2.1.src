       .file   "FIL-sun386.s"
/ @(#)m8FlR-sun386.s 23.1 90/03/22 Copyright 1988 Sun Micro
/
/	FUNCTIONAL DESCRIPTION
/
/	Routine runtime compiles code to accomplish optimal fill loop 
/	according to rop and planemask.  This routine is tied to the 
/	Shapes data structure for scanline data that is created from 
/	the decomposition algorithm.  The data pointed to by sptr is 
/	assumed to be of the following format:
/
/	  +---
/	  |   short    yscan line to start on
/         |   short    yscan line to end on
/	  |   short    left X 
/      A -|   short    right X
/	  | +-
/	  | | short    left X   \___  zero to any number of these
/	  | | short    right X  /
/	  | +-
/	  |   0x8001   (end of X segments for this scanline)
/	  +---
/	  +---
/	  |   A   ---> zero to any number of these
/	  +---
/	      0x8000   (end of yscan blocks)
/
/	The code that actually gets the work done looks like this:
/
/	/* labels here closely match those actually used in this routine */
/		PrevY = *sptr++  	Get the Yscan line to start on
/		IF PrevY==EOL then DONE	
/		StopY = *sptr++
/		Yaddr = BaseAddr + ( StartY - dst_base_y) * lbytes
/		leftx = *sptr++
/		GOTO WhileX
/       WHILEY:
/		StartY = *sptr++;
/		if (StartY = EOL) goto DONE;
/		StopY = *sptr++;
/		PrevY = StartY;
/		Yaddr = (StartY - PrevY) * lbytes + Yaddr;
/		leftx = *sptr++;
/	WHILEX:
/		rightx = *sptr++;
/		widthx = (rightx-leftx)
/		writeYaddr = Yaddr + (leftx - dst_base_x)
/		endaddr = writeYaddr + widthx;
/	gowhile:
/		if ((writeYaddr & 3) == 0) goto writelongs
/	whileloops:
/		/* from this point is the code that is runtime compiled. */
/		/* Excuse the syntactically incorrect C... */
/		write a byte with rop, through planemask.
/		decrement count.
/		if (current address != endaddr) goto gowhile;
/	writelongs:
/		N = count >> 2;
/		write N longwords with rop, through planemask
/		determine bytes remaining to write
/		if (bytes to write == 0) goto closescanlines
/       finalbytes:
/		write a byte with rop, through planemask
/		decrement count
/		if (count != 0) goto finalbytes;
/	closescanlines:
/		add linebytes to get next scanline address start position
/		determine new ending address
/		decrement count of scanlines done
/		if (scanlines done != 0) goto gowhile
/
/         	leftx = *sptr++;
/		if (leftx == EOL) goto WHILEY;
/		goto WHILEX;
/	DONE:
/		return;
/
/	Here is an example of code generated for rop 12, planemask FF:
/
/gowhile:        		testl  $3,%edi
/gowhile+6:      		je     whileloops+0xb
/
/whileloops:     		movb   %al,(%edi)
/whileloops+2:   		incl   %edi
/whileloops+3:   		cmpl   %edi,%ecx
/whileloops+5:   		jne    gowhile
/whileloops+0xb: 		subl   %edi,%ecx
/whileloops+0xd: 		shrl   $2,%ecx
/whileloops+0x10:               repz stosl %eax,(%edi)
/whileloops+0x12:               movl   -0xe(%ebp),%ecx
/whileloops+0x15:               cmpl   %edi,%ecx
/whileloops+0x17:               je     whileloops+0x28
/whileloops+0x1d:               movb   %al,(%edi)
/whileloops+0x1f:               incl   %edi
/whileloops+0x20:               cmpl   %edi,%ecx
/whileloops+0x22:               jne    whileloops+0x1d
/whileloops+0x28:               addl   0x18(%ebp),%edi
/whileloops+0x2b:               subl   (%esp,1),%edi
/whileloops+0x2e:               addl   0x18(%ebp),%ecx
/whileloops+0x31:               movl   %ecx,-0xe(%ebp)
/whileloops+0x34:               decl   %esi
/whileloops+0x35:               jg     gowhile
/whileloops+0x3b:               popl   %esi
/whileloops+0x3c:               movl   8(%ebp),%esi
/whileloops+0x3f:               xorl   %edi,%edi
/whileloops+0x41:               movw   (%esi),%di
/whileloops+0x44:               addl   $2,%esi
/whileloops+0x47:               cmpw   $-0x7fff,%di
/whileloops+0x4c:               je     WhileY
/whileloops+0x52:		jmp    WhileX
/
/***************************************************************************
/
/	Register USAGE NOTATION
/		Usage of registers is noted in the margin.  Whenever a 
/		register is loaded or cleared of values used prior/loaded
/		before a note is made in the margin.  Note has the format
/		of a comment.  Form being:
/ABCDSI		
/		Each letter indicating use of that register is now current.
/		A eax, B ebx, C ecx, D edx, S esi, I edi.  - indicates 
/		register is free for use.
/		So:
/--C-S-		means that %ecx, and %esi are in use.  Don't touch them.
/		Any note is in effect until the next note.  You will find a 
/		note at every label, if any usage is in effect.
/
/       ASSUMPTIONS:
/	+	This code is written assuming that difference in the yscans
/		is usually more than one.  Therefore setup time is sacraficed
/		for optimal loop code.  On small areas, with constant yscan
/		differences of one, this code is not optimal.  For that reason
/		the copy and Xor write modes are hard coded.  The real 
/		solution would be a rewrite of the decomp routine to use
/		a different data description of the areas to fill.
/
/       +       frame buffers for blts are ALL eight bits deep
/
/       +       rop 12 is copy source to destination, NOT 3.
/
/       +       planemask is extended to 32 bits
/
/       fillscans(sptr, plmask, rop, fillval, lbytes, dbase_x, dbase_y, BAddr)
/
.set	sptr,	8	/pointer to structure holding scanline data
.set	plmask,	12	/planemask, extended to 32 bits
.set	rop,	16	/rop
.set	fillval,20	/intended fill value
.set	lbytes,	24	/byte offset from one scanline to the next
.set	dbase_x,28	/x position offset on bitmap
.set	dbase_y,32	/y position offset on bitmap
.set	BAddr,	36	/start address of bitmap
/
/	LOCAL variables
/
.set	prevy,	-2	/previous yscan drawn at
.set	Yaddr,	-6	/scanline address for top of current rectangle
.set	source,	-10	/storage of adjusted pixel fill value
.set	endaddr,-14	/storage of the completion address of each scanline
.set	scnlncnt,-18	/scanline count
/
.set	WORDSNEEDED,	140	/ 35 longwords needed on stack to write 
				/  code into.
/
/	written: November 9, 1988
/
        .version        "sun386-1.0"
        .optim
/
/  ****  NOTE  ****
/		Code from here to the label fillscans is DATA.  These code
/		fragments are copied onto the stack for execution.
/
	.data
.gowhile:
	testl	$3,%edi
	je	.DONE			/ branch offset to be run time modified
.whileloops:
	.long	0
.byteloop1:	
	movl	endaddr(%ebp),%ecx
	cmpl	%edi,%ecx
.byteloopend:   
/
/	Close scanline loop code	
/
.closescans:
	/ Might consider a restore of the beginning y address and bump
	/ by linebytes.  clock cycle savings???
	/
	addl	lbytes(%ebp),%edi
	subl	(%esp),%edi	/ subtract off the length of current line
	addl	lbytes(%ebp),%ecx	/ update the ending address
	movl	%ecx,endaddr(%ebp)	/ save for loop reference/restore
	dec	%esi		/ decrement the scanline count
/	Code that copies this segment puts a jg here to label gowhile
.endclscans:
/
.closewhiles:
	popl	%esi		/ dump the length of scan line on the stack
/
/	Leftx = *sptr++
/
	movl	sptr(%ebp),%esi	/ Restore sptr
	xorl	%edi,%edi
	movw	(%esi),%edi	/ Leftx
	addl	$2,%esi		/ sptr++
/
/	If Leftx == EOL then GOTO whileY
/
	cmpw	$0x8001,%edi	/ Compare to EOL value
.closewhiles1:
	.text
        .globl  fillscans
fillscans:
        pushl   %ebp
        movl    %esp,%ebp
	subl	$22,%esp
        pushl   %edi
        pushl   %esi
        pushl   %ebx
	subl	$WORDSNEEDED,%esp	/ make space to write code into
	movl	fillval(%ebp),%eax	/ fill value expected here for changes
/
/	Load in table pointer depending on planemask.
/
	movl	rop(%ebp),%edx	/ get the raster op
	movl	$.WITHmask,%ebx	/ make a guess, lets guess planemask
	cmp	$0xFFFFFFFF,plmask(%ebp) / check the plane mask
	jne	.make		/ see, I told you to use plane mask, jump
	movl	$.NOmask,%ebx 	/ oh well, all my guess was wrong...
/
/	jump through table to setup code (adjust source based on rop and mask
/
	cmp	$12,%edx	/ is it rop 12? (copy)
	je	.fillcopy
	cmp	$6,%edx		/ is it rop 6? (Xor)
	je	.fillxor
.make:
/-B----				%ebx loaded with table fragments address
/
	movl	(%ebx),%ecx
	jmp	*(%ecx,%edx,4)	/ do make setup code
/
/	the setup code frags, all jmp to build.  Now build the code
/	section for the inner while loops.
/
.build:
	movl	%eax,source(%ebp)	/ save the new source fill value
/
	movl	%esp,%edi	/ destination address for while loop code
/
/-B---I				%ebx loaded with table fragments address
/				%edi loaded with destination address
/
/	write in code to open the byte loop
/
	lea	.gowhile,%esi	/ source address
	movl	$[.whileloops - .gowhile],%ecx / get length in bytes
/
	movl	%ecx,%eax	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep
	movsl			/ copy the code
/
	andl	$3,%eax		/ AND off the bits
	addl	%eax,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
	movl	%edi,.whileloops / save address of this position on the stack.
				/ we need to calculate a jump to here later.
/
/	copy in code fragment for first while loop ( copy bytes)
/
	movl	4(%ebx),%esi
	movl	rop(%ebp),%edx	/ rop code (0-15)
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next 
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi	/ address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
/
	movl	%ecx,%eax	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep			/ copy number of longs whose count is in %ecx
	movsl			/ copy in the code to do the rop and set pixel
/
	andl	$3,%eax		/ AND off the bits
	addl	%eax,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
/
/	Write in the jne gowhile
/
/-B-D-I				%ebx loaded with table fragments address
/				%edx loaded with rop
/				%edi loaded with destination address
/
	movw	$0x850F,(%edi)	/ write in opcode for jne
	movl	%esp,%eax	/ address on the stack for destination of brnch
	lea	6(%edi),%edi	/ address of instruction pointer at execution
	subl	%edi,%eax	/ offset for jump
	movl	%eax,-4(%edi)	/ write in the offset
/
/	Calculate je offset for previous to byte loop jump and write it in.
/	Jumping to current address.
/
/	If anything in this code is a bit of a hack, this is it.  At this time
/	%edi is pointing to the location we would wish to jump to on a 
/	branch condition we have already constructed earlier.  Specifically its
/	the je instruction appearing right after the gowhile label.  We are
/ 	now going to change its offset so that it jumps to the beginning of
/	the longword write loop.  (Current point)
/
/-B-D-I				%ebx loaded with table fragments address
/				%edx loaded with rop
/				%edi loaded with destination address
/
	movl	%edi,%eax	/ copy of current address
	movl	.whileloops,%ecx	/ address of loop top
	subl	%ecx,%eax	/ calculate the offset
	movl	%eax,-4(%ecx)	/ write in the offset
/
/	copy in code fragment for second while loop ( copy longwords )
/
	movl	8(%ebx),%esi
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next 
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi	/ address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
/
	movl	%ecx,%eax	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep			/ copy number of longs whose count is in %ecx
	movsl			/ copy in the code to do the rop and set pixel
/
	andl	$3,%eax		/ AND off the bits
	addl	%eax,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
/
/	copy in setup code for the final byte loop
/
/-B-D-I				%ebx loaded with table fragments address
/				%edx loaded with rop
/				%edi loaded with destination address
/
	lea	.byteloop1,%esi	/ source address for byteloop setup code
	movl	$[.byteloopend - .byteloop1],%ecx
				/ %ecx has length of setup code in bytes
	rep			/ copy in the code
	movsb
/
/	Write in je to get around final byte loop.  Je is on condition
/	of the current and ending address being the same.
/
	movw	$0x840F,(%edi)	/ write in opcode for je
	lea	6(%edi),%edi	/ adjust destination pointer
	movl	%edi,%eax	/ save address for offset calculation
/
/	copy in code fragment for final while loop ( copy bytes)
/
/AB-D-I				%eax =address of je instr to bypass byte loop
/				%ebx loaded with table fragments address
/				%edx loaded with rop
/				%edi loaded with destination address
/
	movl	4(%ebx),%esi
/
/A--D-I				%eax =address of je instr to bypass byte loop
/				%ebx freed
/				%edx loaded with rop
/				%edi loaded with destination address
/
	movl	4(%esi,%edx,4),%ecx	/ address of code fragment from next 
				/ entry in table.  Where to end the copy.
	movl	(%esi,%edx,4),%esi	/ address of correct entry in table
	subl	%esi,%ecx	/ determine length of copy
	movl	%edi,%edx	/ SAVE destination for late jne instruction
/
/A--D-I				%eax =address of je instr to bypass byte loop
/				%edx loaded with copy of destination address
/				%edi loaded with destination address
/
	movl	%ecx,%ebx	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep			/ copy number of longs whose count is in %ecx
	movsl			/ copy in the code to do the rop and set pixel
/
	andl	$3,%ebx		/ AND off the bits
	addl	%ebx,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
/
/	Write in the jne writefinal here
/
	movw	$0x850F,(%edi)	/ opcode for the jne instruction
	leal 	6(%edi),%edi	/ adjust pointer
	subl	%edi,%edx	/ determine offset
	movl	%edx,-4(%edi)	/ write in the offset
/
/A----I				%eax =address of je instr to bypass byte loop
/				%edx freed
/				%edi loaded with destination address
/
/	Write in offset for the je instruction written just a segment 
/	before this....
/
	movl	%edi,%edx	/ copy current address
	subl	%eax,%edx	/ calculate the offset
	movl	%edx,-4(%eax)	/ write in the offset
	xorl	%edx,%edx	/ WAY later we expect top word cleared.
/
/-----I				%eax freed
/				%edi loaded with destination address
/
/	write in code to close scanline loop
/
	lea	.closescans,%esi	/ source address
	movl	$[.endclscans - .closescans],%ecx 	/ code length in bytes
/
	movl	%ecx,%eax	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep
	movsl			/ copy the code
/
	andl	$3,%eax		/ AND off the bits
	addl	%eax,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
/
/	write in jg instruction based on y scanline count
/
/-----I				%edi loaded with destination address
/
	movw	$0x8F0F,(%edi)	/ opcode for conditional jump to top of loop
	movl	%esp,%eax	/ top of loop address (loop top at stack top)
	leal	6(%edi),%edi	/ adjust destination register
	subl	%edi,%eax	/ offset to top of loop
	movl	%eax,-4(%edi)	/ write in offset
/
/	write in code to close WhileX and WhileY loops
/
	lea	.closewhiles,%esi	/ source address
	movl	$[.closewhiles1 - .closewhiles],%ecx	/ code length in bytes
/
	movl	%ecx,%eax	/ make the rep, mov copy longwords for speed
	shrl	$2,%ecx		/ shift to obtain long word count
	inc	%ecx		/ round up to nearest longword
/
	rep
	movsl			/ copy the code
/
	andl	$3,%eax		/ AND off the bits
	addl	%eax,%edi	/ back up destination pointer, by fraction
	subl	$4,%edi
/
/	write in je WhileY instruction, previous code frag ends with a cmp.
/
/-----I				%edi loaded with destination address
/
	movw	$0x840F,(%edi)	/ opcode for conditional jump to top of loop
	leal	.WhileY,%eax	/ top of loop address
	leal	6(%edi),%edi	/ adjust destination register
	subl	%edi,%eax	/ offset to top of loop
	movl	%eax,-4(%edi)	/ write in offset
/
/	write in jmp WhileX
/
	movb	$0xE9,(%edi)	/ opcode for unconditional jump to top of loop
	leal	.WhileX,%eax	/ top of loop address
	leal	5(%edi),%edi	/ adjust destination register
	subl	%edi,%eax	/ offset to top of loop
	movl	%eax,-4(%edi)	/ write in offset
/
/	setup registers, fall into actual code to do the fill
/
	movl	sptr(%ebp),%esi	/ %esi gets the sptr value, walk structure
/----S-				%edi freed
/				%esi has the structure pointer value
/
/	PrevY = *sptr++  	Get the Yscan line to start on
/
	xorl	%eax,%eax	/ we depend on top being clear later...
	movw	(%esi),%ax	/ Starting Y into %al
	addl	$2,%esi		/ Bump the pointer
/A---S-				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	IF StartY==EOL then DONE	
/
	cmpw	$0x8000,%ax	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
	movw	%ax,prevy(%ebp) / Not EOL, so we will need Prevy later
/
/	StopY = *sptr++
/
	xorl	%ebx,%ebx
	movw	(%esi),%bx	/ get stopy
	subw	%ax,%bx		/ get scanline count, stopy - prevy
	movl	%ebx,scnlncnt(%ebp)	/ store away for later
	addl	$2,%esi
/AB--S-				%ebx loaded with ending y scanline value
/				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	Yaddr = BaseAddr + ( StartY - dst_base_y) * lbytes
/
	subl	dbase_y(%ebp),%eax	/ load dst_base_y
	imull	lbytes(%ebp),%eax	/ multiply by lbytes
	addl	BAddr(%ebp),%eax	/ add in BaseAddr
	mov	%eax,Yaddr(%ebp)	/ store Yaddr for later
/-B--S-				%eax freed
/
/	Leftx = *sptr++
/
	xorl	%edi,%edi
	movw	(%esi),%edi	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di     / weird case: NO xvalues
        je     .WhileY		/ oh well, jmp to get yvalues
/-B--SI				%edi loaded with starting x value
/
/	GOTO WhileX
/
	jmp	.WhileX
/
/	While Y scan line to start is NOT EOL do
/
.WhileY:
/----S-				%esi has structure pointer
/	StartY = *sptr++
/
	movw	(%esi),%cx	/ get the starting Y scan line
	addl	$2,%esi		/ sptr++
/--C-S-				%ecx loaded with starting Y scanline value
/
/	IF StartY==EOL then DONE	
/	
	cmpw	$0x8000,%cx	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
/
/	calculate count of scanlines to fill ( Ending Y scan is next
/	    thing in the structure.
/	StopY = *sptr++
/
	xorl	%ebx,%ebx
	movw	(%esi),%bx	/ ending Y scan, *sptr
	addl	$2,%esi		/ sptr++
	subw	%cx,%bx		/ count on scanlines to do, for group of X's
	movl	%ebx,scnlncnt(%ebp)	/ save the scanline count
/
/-BC-S-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%esi has structure pointer
/
/	PrevY = StartY
/
	movw	prevy(%ebp),%dx		/ copy of previous Y
	movw	%cx,prevy(%ebp)		/ PrevY = StartY
/
/-BCDS-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%edx loaded with copy of previous Y
/				%esi has structure pointer
/
/	Yaddr = (StartY - PrevY) * lbytes + Yaddr
/
	subw	%dx,%cx		/ (StartY - PrevY)
	xorl	%eax,%eax	/ clear before multiply loop
.multiply:	/ BETTING THAT case is ONE most the time.
	addl	lbytes(%ebp),%eax	/ * lbytes
	decw	%cx
	jg	.multiply
	addl	%eax,Yaddr(%ebp)	/ add to previous Yaddr
/
/-B--S-				%ecx, %edx freed
/
/	Leftx = *sptr++
/
	movw	(%esi),%edi	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di     / weird case: NO xvalues
        je     .WhileY		/ oh well, jmp to get yvalues
/
/	While starting X != EOL do
/
.WhileX:
/-B--SI				%ebx = ending y scanline value
/				%esi = structure pointer
/				%edi = starting x value
/
/	Rightx = *sptr++
/	widthx = (Rightx-Leftx)
/
	xorl	%edx,%edx	/ clear upper register half
	movw	(%esi),%dx	/ Rightx
	subl	%edi,%edx	/ Leftx 
	addl	$2,%esi		/ sptr++
/
/-B-DSI				%ebx = ending y scanline value
/				%edx = x width
/				%esi = structure pointer
/				%edi = starting x value
/
/	WriteY = Yaddr + (Leftx - dst_base_x)
/
	subw	dbase_x(%ebp),%edi	/ subtract dst_base_x from Leftx
	addl	Yaddr(%ebp),%edi	/ add in Yaddr
/
/	Store the right address 
/
	movl	%edi,%ecx		/ write in left address
	addl	%edx,%ecx		/ add in the x width
	movl	%ecx,endaddr(%ebp)	/ store away for later
/
/	Set up registers for the while loops
/
/	edx	scratch
/	eax	source pixel value
/	ebx	planemask
/	esi	scanline counter
/	ecx	ending address on this scanline
/	edi	Destination pointer
/
	movl	source(%ebp),%eax	/ Load source pixel value
	movl	%esi,sptr(%ebp)		/ Save updated sptr
	movl	scnlncnt(%ebp),%esi	/ scanline count
	movl	plmask(%ebp),%ebx	/ planemask
	movl	%esp,.jmpaddr		/ load address to jump to
	pushl	%edx			/ until you figure out something 
					/  better, this must be pushed for the
					/  lbytes calculation at the end
	lea	.jmpaddr,%edx
	jmp	*(%edx)			/ jump to main loop
/
/	Flow of control from here is transfered to the stack.  Code on the
/	stack has conditional jumps to the labels WhileX, WhileY and DONE.
/
/
/	All Done code
/
.DONE:
	addl	$WORDSNEEDED,%esp	/ release code space
	popl	%ebx
	popl	%esi
	popl	%edi
	addl	$22,%esp	/ clean up local storage
	leave
	ret
/
/	the following code segments are used to alter the source fill value
/	based on rop and mask.  This reduces operations needed in the inner
/	loop.
/
.mkeNOmsk0:
	mov	$0,%eax
	jmp	.build
.mkeNOmsk1:
	jmp	.build
.mkeNOmsk2:
	not	%eax
	jmp	.build
.mkeNOmsk3:
	not	%eax
	jmp	.build
.mkeNOmsk4:
	not	%eax
	jmp	.build
.mkeNOmsk5:
	jmp	.build
.mkeNOmsk6:
	jmp	.build
.mkeNOmsk7:
	not	%eax
	jmp	.build
.mkeNOmsk8:
	jmp	.build
.mkeNOmsk9:
	not	%eax
	jmp	.build
.mkeNOmska:
	jmp	.build
.mkeNOmskb:
	not	%eax
	jmp	.build
.mkeNOmskc:
	jmp	.build
.mkeNOmskd:
	jmp	.build
.mkeNOmske:
	jmp	.build
.mkeNOmskf:
	mov	$-1,%eax
	jmp	.build
.mkemsk0:
	movl	plmask(%ebp),%eax
	notl	%eax
	jmp	.build
.mkemsk1:
	andl	plmask(%ebp),%eax
	jmp	.build
.mkemsk2:
	movl	plmask(%ebp),%edx
	andl	%edx,%eax
	notl	%eax
	jmp	.build
.mkemsk3:
	andl	plmask(%ebp),%eax
	jmp	.build
.mkemsk4:
	jmp	.build
.mkemsk5:
	jmp	.build
.mkemsk6:
	andl	plmask(%ebp),%eax
	jmp	.build
.mkemsk7:
	movl	plmask(%ebp),%edx
	notl	%edx
	orl	%edx,%eax
	movl	%edx,plmask(%ebp)
	jmp	.build
.mkemsk8:
	movl	plmask(%ebp),%edx
	notl	%edx
	orl	%edx,%eax
	movl	%edx,plmask(%ebp)
	jmp	.build
.mkemsk9:
	notl	%eax
	andl 	plmask(%ebp),%eax
	jmp	.build
.mkemska:
	jmp	.build
.mkemskb:
	notl	%eax
	andl 	plmask(%ebp),%eax
	jmp	.build
.mkemskc:
	movl	plmask(%ebp),%edx
	andl	%edx,%eax
	xorl	%edx,%eax
	jmp	.build
.mkemskd:
	andl	plmask(%ebp),%eax
	notl	%eax
	jmp	.build
.mkemske:
	andl	plmask(%ebp),%eax
	jmp	.build
.mkemskf:
	jmp	.build
/
/	JUMP HERE to do special case for fill.
/
.fillcopy:
	movl	%eax,source(%ebp)	/ save the new source fill value
/
/	setup registers, fall into actual code to do the fill
/
	movl	sptr(%ebp),%esi	/ %esi gets the sptr value, walk structure
/----S-				%edi freed
/				%esi has the structure pointer value
/
/	PrevY = *sptr++  	Get the Yscan line to start on
/
	xorl	%eax,%eax	/ we depend on top being clear later...
	movw	(%esi),%ax	/ Starting Y into %al
	addl	$2,%esi		/ Bump the pointer
/A---S-				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	IF StartY==EOL then DONE	
/
	cmpw	$0x8000,%ax	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
	movw	%ax,prevy(%ebp) / Not EOL, so we will need Prevy later
/
/	StopY = *sptr++
/
	xorl	%ebx,%ebx
	movw	(%esi),%bx	/ get stopy
	subw	%ax,%bx		/ get scanline count, stopy - prevy
	movl	%ebx,scnlncnt(%ebp)	/ store away for later
	addl	$2,%esi
/AB--S-				%ebx loaded with ending y scanline value
/				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	Yaddr = BaseAddr + ( StartY - dst_base_y) * lbytes
/
	subl	dbase_y(%ebp),%eax	/ load dst_base_y
	imull	lbytes(%ebp),%eax	/ multiply by lbytes
	addl	BAddr(%ebp),%eax	/ add in BaseAddr
	mov	%eax,Yaddr(%ebp)	/ store Yaddr for later
/-B--S-				%eax freed
/
/	Leftx = *sptr++
/
	xorl	%edi,%edi
	movw	(%esi),%di	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di	/ weird case: NO xvalues
        je     .WhileYcopy	/ oh well, jmp to get yvalues
/-B--SI				%edi loaded with starting x value
/
/	GOTO WhileX
/
	xorl	%edx,%edx	/ clear upper register half
	jmp	.WhileXcopy
/
/	While Y scan line to start is NOT EOL do
/
.WhileYcopy:
/----S-				%esi has structure pointer
/	StartY = *sptr++
/
	movw	(%esi),%cx	/ get the starting Y scan line
	addl	$2,%esi		/ sptr++
/--C-S-				%ecx loaded with starting Y scanline value
/
/	IF StartY==EOL then DONE	
/	
	cmpw	$0x8000,%cx	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
/
/	calculate count of scanlines to fill ( Ending Y scan is next
/	    thing in the structure.
/	StopY = *sptr++
/
	movw	(%esi),%bx	/ ending Y scan, *sptr
	addl	$2,%esi		/ sptr++
	subw	%cx,%bx		/ count on scanlines to do, for group of X's
	movl	%ebx,scnlncnt(%ebp)	/ save the scanline count
/
/-BC-S-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%esi has structure pointer
/
/	PrevY = StartY
/
	movw	prevy(%ebp),%dx		/ copy of previous Y
	movw	%cx,prevy(%ebp)		/ PrevY = StartY
/
/-BCDS-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%edx loaded with copy of previous Y
/				%esi has structure pointer
/
/	Yaddr = (StartY - PrevY) * lbytes + Yaddr
/
	subw	%dx,%cx		/ (StartY - PrevY)
	xorl	%eax,%eax	/ clear before multiply loop
.multiplycopy:	/ BETTING THAT case is ONE most the time.
	addl	lbytes(%ebp),%eax	/ * lbytes
	decw	%cx
	jg	.multiplycopy
	addl	%eax,Yaddr(%ebp)	/ add to previous Yaddr
/
/-B--S-				%ecx, %edx freed
/
/	Leftx = *sptr++
/
	movw	(%esi),%di	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di     / weird case: NO xvalues
        je     .WhileYcopy      / oh well, jmp to get yvalues
/
/	While starting X != EOL do
/
.WhileXcopy:
/-B--SI				%ebx = ending y scanline value
/				%esi = structure pointer
/				%edi = starting x value
/
/	Rightx = *sptr++
/	widthx = (Rightx-Leftx)
/
	movw	(%esi),%dx	/ Rightx
	subl	%edi,%edx	/ Leftx 
	addl	$2,%esi		/ sptr++
/
/-B-DSI				%ebx = ending y scanline value
/				%edx = x width
/				%esi = structure pointer
/				%edi = starting x value
/
/	WriteY = Yaddr + (Leftx - dst_base_x)
/
	subw	dbase_x(%ebp),%edi	/ subtract dst_base_x from Leftx
	addl	Yaddr(%ebp),%edi	/ add in Yaddr
/
/	Store the right address 
/
	movl	%edi,%ecx		/ write in left address
	addl	%edx,%ecx		/ add in the x width
	movl	%ecx,endaddr(%ebp)	/ store away for later
/
/	Set up registers for the while loops
/
/	edx	scratch
/	eax	source pixel value
/	ebx	length of fill on this scanline
/	esi	scanline counter
/	ecx	ending address on this scanline
/	edi	Destination pointer
/
	movl	source(%ebp),%eax	/ Load source pixel value
	movl	%esi,sptr(%ebp)		/ Save updated sptr
	movl	scnlncnt(%ebp),%esi	/ scanline count
	movl	%edx,%ebx		/ length of fill on scanline, used in
					/  lbytes calculation
.gowhilecopy:
	testl  $3,%edi
  	je     .longscopy
   	movb   %al,(%edi)
  	incl   %edi
	cmpl   %edi,%ecx
	jne    .gowhilecopy
.longscopy:
 	subl   %edi,%ecx
	shrl   $2,%ecx
	rep
	stosl  
	movl   endaddr(%ebp),%ecx
	cmpl   %edi,%ecx
	je     .nxtscancopy
.bytecopy:
	movb   %al,(%edi)
	incl   %edi
	cmpl   %edi,%ecx
	jne    .bytecopy
.nxtscancopy:
	addl   lbytes(%ebp),%edi
	subl   %ebx,%edi
	addl   lbytes(%ebp),%ecx
	movl   %ecx,endaddr(%ebp)
	decl   %esi
	jg     .gowhilecopy
	movl   sptr(%ebp),%esi
	xorl   %edi,%edi
	movw   (%esi),%di
	addl   $2,%esi
	cmpw   $-0x7fff,%di
	je     .WhileYcopy
	jmp    .WhileXcopy
/
/	JUMP HERE to do special case for Xor.
/
.fillxor:
	movl	%eax,source(%ebp)	/ save the new source fill value
/
/	setup registers, fall into actual code to do the fill
/
	movl	sptr(%ebp),%esi	/ %esi gets the sptr value, walk structure
/----S-				%edi freed
/				%esi has the structure pointer value
/
/	PrevY = *sptr++  	Get the Yscan line to start on
/
	xorl	%eax,%eax	/ we depend on top being clear later...
	movw	(%esi),%ax	/ Starting Y into %al
	addl	$2,%esi		/ Bump the pointer
/A---S-				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	IF StartY==EOL then DONE	
/
	cmpw	$0x8000,%ax	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
	movw	%ax,prevy(%ebp) / Not EOL, so we will need Prevy later
/
/	StopY = *sptr++
/
	xorl	%ebx,%ebx
	movw	(%esi),%bx	/ get stopy
	subw	%ax,%bx		/ get scanline count, stopy - prevy
	movl	%ebx,scnlncnt(%ebp)	/ store away for later
	addl	$2,%esi
/AB--S-				%ebx loaded with ending y scanline value
/				%esi has the structure pointer value
/				%eax has starting Y scanline value
/
/	Yaddr = BaseAddr + ( StartY - dst_base_y) * lbytes
/
	subl	dbase_y(%ebp),%eax	/ load dst_base_y
	imull	lbytes(%ebp),%eax	/ multiply by lbytes
	addl	BAddr(%ebp),%eax	/ add in BaseAddr
	mov	%eax,Yaddr(%ebp)	/ store Yaddr for later
/-B--S-				%eax freed
/
/	Leftx = *sptr++
/
	xorl	%edi,%edi
	movw	(%esi),%edi	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di	/ weird case: NO xvalues.
	je     .WhileYxor	/ oh well, jmp to get yvalues
/-B--SI				%edi loaded with starting x value
/
/	GOTO WhileX
/
	jmp	.WhileXxor
/
/	While Y scan line to start is NOT EOL do
/
.WhileYxor:
/----S-				%esi has structure pointer
/	StartY = *sptr++
/
	movw	(%esi),%cx	/ get the starting Y scan line
	addl	$2,%esi		/ sptr++
/--C-S-				%ecx loaded with starting Y scanline value
/
/	IF StartY==EOL then DONE	
/	
	cmpw	$0x8000,%cx	/ Compare to EOL value
	je	.DONE		/ It is EOL, take jump
/
/	calculate count of scanlines to fill ( Ending Y scan is next
/	    thing in the structure.
/	StopY = *sptr++
/
	movw	(%esi),%bx	/ ending Y scan, *sptr
	addl	$2,%esi		/ sptr++
	subw	%cx,%bx		/ count on scanlines to do, for group of X's
	movl	%ebx,scnlncnt(%ebp)	/ save the scanline count
/
/-BC-S-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%esi has structure pointer
/
/	PrevY = StartY
/
	movw	prevy(%ebp),%dx		/ copy of previous Y
	movw	%cx,prevy(%ebp)		/ PrevY = StartY
/
/-BCDS-				%ebx loaded with scanline count
/				%ecx loaded with starting Y scanline value
/				%edx loaded with copy of previous Y
/				%esi has structure pointer
/
/	Yaddr = (StartY - PrevY) * lbytes + Yaddr
/
	subw	%dx,%cx		/ (StartY - PrevY)
	xorl	%eax,%eax	/ clear before multiply loop
.multiplyxor:	/ BETTING THAT case is ONE most the time.
	addl	lbytes(%ebp),%eax	/ * lbytes
	decw	%cx
	jg	.multiplyxor
	addl	%eax,Yaddr(%ebp)	/ add to previous Yaddr
/
/-B--S-				%ecx, %edx freed
/
/	Leftx = *sptr++
/
	movw	(%esi),%edi	/ *sptr
	addl	$2,%esi		/ sptr++
	cmpw   $-0x7fff,%di	/ weird case: got 2 yvalues but NO xvalues
	je     .WhileYxor	/ oh well, jmp to get more yvalues
/
/	While starting X != EOL do
/
.WhileXxor:
/-B--SI				%ebx = ending y scanline value
/				%esi = structure pointer
/				%edi = starting x value
/
/	Rightx = *sptr++
/	widthx = (Rightx-Leftx)
/
	xorl	%edx,%edx	/ clear upper register half
	movw	(%esi),%dx	/ Rightx
	subl	%edi,%edx	/ Leftx 
	addl	$2,%esi		/ sptr++
/
/-B-DSI				%ebx = ending y scanline value
/				%edx = x width
/				%esi = structure pointer
/				%edi = starting x value
/
/	WriteY = Yaddr + (Leftx - dst_base_x)
/
	subw	dbase_x(%ebp),%edi	/ subtract dst_base_x from Leftx
	addl	Yaddr(%ebp),%edi	/ add in Yaddr
/
/	Store the right address 
/
	movl	%edi,%ecx		/ write in left address
	addl	%edx,%ecx		/ add in the x width
	movl	%ecx,endaddr(%ebp)	/ store away for later
/
/	Set up registers for the while loops
/
/	edx	scratch
/	eax	source pixel value
/	ebx	length of the fill on the scanline
/	esi	scanline counter
/	ecx	ending address on this scanline
/	edi	Destination pointer
/
	movl	source(%ebp),%eax	/ Load source pixel value
	movl	%esi,sptr(%ebp)		/ Save updated sptr
	movl	scnlncnt(%ebp),%esi	/ scanline count
	movl	%edx,%ebx		/ length of fill on scanline, used in
					/  lbytes calculation
.gowhilexor:
	testl   $3,%edi
  	je      .longsxor
	xorb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
	jne     .gowhilexor
.longsxor:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.dnexor
.XXXxor:
	xorl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXXxor
.dnexor:
	movl	endaddr(%ebp),%ecx
	cmpl    %edi,%ecx
	je      .nxtscanxor
.bytexor:
	xorb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
	jne     .bytexor
.nxtscanxor:
	addl    lbytes(%ebp),%edi
	subl    %ebx,%edi
	addl    lbytes(%ebp),%ecx
	movl    %ecx,endaddr(%ebp)
	decl    %esi
	jg      .gowhilexor
	movl    sptr(%ebp),%esi
	xorl    %edi,%edi
	movw    (%esi),%di
	addl    $2,%esi
	cmpw    $-0x7fff,%di
	je      .WhileYxor
	jmp     .WhileXxor
/
/	FOLLOWING code is all used as .data to build the executable loop
/
	.data
.jmpaddr:
	.long	0
/
.NOmask:
	.long	.mkeNOmsk
	.long	.wrtbyte
	.long	.wrtlong
.WITHmask:
	.long	.mkeWITHmsk
	.long	.wrtmskbyte
	.long	.wrtmsklong
.mkeNOmsk:
	.long	.mkeNOmsk0
	.long	.mkeNOmsk1
	.long	.mkeNOmsk2
	.long	.mkeNOmsk3
	.long	.mkeNOmsk4
	.long	.mkeNOmsk5
	.long	.mkeNOmsk6
	.long	.mkeNOmsk7
	.long	.mkeNOmsk8
	.long	.mkeNOmsk9
	.long	.mkeNOmska
	.long	.mkeNOmskb
	.long	.mkeNOmskc
	.long	.mkeNOmskd
	.long	.mkeNOmske
	.long	.mkeNOmskf
.mkeWITHmsk:
	.long	.mkemsk0
	.long	.mkemsk1
	.long	.mkemsk2
	.long	.mkemsk3
	.long	.mkemsk4
	.long	.mkemsk5
	.long	.mkemsk6
	.long	.mkemsk7
	.long	.mkemsk8
	.long	.mkemsk9
	.long	.mkemska
	.long	.mkemskb
	.long	.mkemskc
	.long	.mkemskd
	.long   .mkemske
	.long	.mkemskf
.wrtlong:
	.long	.wrtlong0
	.long	.wrtlong1
	.long	.wrtlong2
	.long	.wrtlong3
	.long	.wrtlong4
	.long	.wrtlong5
	.long	.wrtlong6
	.long	.wrtlong7
	.long	.wrtlong8
	.long	.wrtlong9
	.long	.wrtlonga
	.long	.wrtlongb
	.long	.wrtlongc
	.long	.wrtlongd
	.long	.wrtlonge
	.long	.wrtlongf
.wrtbyte:
	.long	.wrtbyte0
	.long	.wrtbyte1
	.long	.wrtbyte2
	.long	.wrtbyte3
	.long	.wrtbyte4
	.long	.wrtbyte5
	.long	.wrtbyte6
	.long	.wrtbyte7
	.long	.wrtbyte8
	.long	.wrtbyte9
	.long	.wrtbytea
	.long	.wrtbyteb
	.long	.wrtbytec
	.long	.wrtbyted
	.long	.wrtbytee
	.long	.wrtbytef
.wrtmskbyte:
	.long	.wrtmskbyte0
	.long	.wrtmskbyte1
	.long	.wrtmskbyte2
	.long	.wrtmskbyte3
	.long	.wrtmskbyte4
	.long	.wrtmskbyte5
	.long	.wrtmskbyte6
	.long	.wrtmskbyte7
	.long	.wrtmskbyte8
	.long	.wrtmskbyte9
	.long	.wrtmskbytea
	.long	.wrtmskbyteb
	.long	.wrtmskbytec
	.long	.wrtmskbyted
	.long	.wrtmskbytee
	.long	.wrtmskbytef
.wrtmsklong:
	.long	.wrtmsklong0
	.long	.wrtmsklong1
	.long	.wrtmsklong2
	.long	.wrtmsklong3
	.long	.wrtmsklong4
	.long	.wrtmsklong5
	.long	.wrtmsklong6
	.long	.wrtmsklong7
	.long	.wrtmsklong8
	.long	.wrtmsklong9
	.long	.wrtmsklonga
	.long	.wrtmsklongb
	.long	.wrtmsklongc
	.long	.wrtmsklongd
	.long	.wrtmsklonge
	.long	.wrtmsklongf
	.long   .wrtmskend
.wrtlong0:	
	subl	%edi,%ecx
	shrl	$2,%ecx
	rep
	stosl
.wrtlong1:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong2
.XXX1a:
	movl	(%edi),%edx
	orl	%eax,%edx
	notl	%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX1a
.wrtlong2:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong3
.XXX2a:
	andl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX2a
.wrtlong3:
	subl	%edi,%ecx
	shrl	$2,%ecx
	rep
	stosl
.wrtlong4:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong5
.XXX4a:
	movl	(%edi),%edx
	orl	%eax,%edx
	xorl	$-1,%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX4a
.wrtlong5:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong6
.XXX5a:
	xorl	$-1,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX5a
.wrtlong6:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong7
.XXX6a:
	xorl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX6a
.wrtlong7:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong8
.XXX7a:
	movl	(%edi),%edx
	xorl	$-1,%edx
	orl	%eax,%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX7a
.wrtlong8:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlong9
.XXX8a:
	andl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX8a
.wrtlong9:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlonga
.XXX9a:
	xorl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXX9a
.wrtlonga:
        subl    %edi,%ecx
        shrl    $2,%ecx
        je      .wrtlongb
.XXXaa:
	addl	$4,%edi
	dec	%ecx
	jg	.XXXaa
.wrtlongb:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlongc
.XXXba:
	orl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXXba
.wrtlongc:
	subl	%edi,%ecx
	shrl	$2,%ecx
	rep
	stosl
.wrtlongd:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlonge
.XXXda:
	movl	(%edi),%edx
	notl	%edx
	orl	%eax,%edx
	movl	%edx,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXXda
.wrtlonge:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtlongf
.XXXea:
	orl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.XXXea
.wrtlongf:
	subl	%edi,%ecx
	shrl	$2,%ecx
	rep
	stosl
.wrtbyte0:
	movb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte1:
	movb	(%edi),%dl
	orb	%al,%dl
	notb	%dl
	movb	%dl,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte2:
	andb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte3:
	movb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte4:
	orb	%al,(%edi)
	xorb	$-1,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte5:
	xorb	$-1,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte6:
	xorb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte7:
	xorb	$-1,(%edi)
	orb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte8:
	andb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyte9:
	xorb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbytea:
	inc	%edi
	cmp	%edi,%ecx
.wrtbyteb:
	orb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbytec:
	movb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbyted:
	notb	(%edi)
	orb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbytee:
	orb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtbytef:
	movb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtmskbyte0:
	andb	%al,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtmskbyte1:
	movb	(%edi),%dl
	orb	%al,%dl
	xorb	%al,%dl
	movb	%dl,(%edi)
	inc	%edi
	cmp	%edi,%ecx
.wrtmskbyte2:
	andb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte3:
	movb	(%edi),%dl
	orb	%bl,%dl
	xorb	%al,%dl
	movb	%dl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte4:
	movb	(%edi),%dl
	xorb	%bl,%dl
	andb	%al,%dl
	movb	%dl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte5:
	xorb	%bl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte6:
	xorb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte7:
	movb	(%edi),%dl
	andb	%al,%dl
	xorb	%bl,%dl
	movb	%dl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte8:
	andb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyte9:
	xorb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbytea:
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyteb:
	orb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbytec:
	movb	(%edi),%dl
	orb	%bl,%dl
	xorb	%al,%dl
	movb	%dl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbyted:
	movb	(%edi),%dl
	andb	%al,%dl
	xorb	%bl,%dl
	movb	%dl,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbytee:
	orb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmskbytef:
	orb	%al,(%edi)
        inc     %edi
	cmp	%edi,%ecx
.wrtmsklong0:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong1
.MMM0a:
	andl	%eax,(%edi)
	addl	$4,%edi
	dec	%ecx
	jg	.MMM0a
.wrtmsklong1:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong2
.MMM1a:
	movl	(%edi),%edx
	orl	%eax,%edx
	xorl	%ebx,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM1a
.wrtmsklong2:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong3
.MMM2a:
	andl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM2a
.wrtmsklong3:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong4
.MMM3a:
	movl	(%edi),%edx
	orl	%ebx,%edx
	xorl	%eax,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM3a
.wrtmsklong4:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong5
.MMM4a:
	movl	(%edi),%edx
	xorl	%ebx,%edx
	andl	%eax,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM4a
.wrtmsklong5:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong6
.MMM5a:
	xorl	%ebx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM5a
.wrtmsklong6:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong7
.MMM6a:
	xorl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM6a
.wrtmsklong7:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong8
.MMM7a:
	movl	(%edi),%edx
	andl	%eax,%edx
	xorl	%ebx,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM7a
.wrtmsklong8:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklong9
.MMM8a:
	andl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM8a
.wrtmsklong9:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklonga
.MMM9a:
	xorl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMM9a
.wrtmsklonga:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklongb
.MMMaa:
        addl    $4,%edi
	dec	%ecx
	jg	.MMMaa
.wrtmsklongb:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklongc
.MMMba:
	orl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMMba
.wrtmsklongc:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklongd
.MMMca:
	movl	(%edi),%edx
	orl	%ebx,%edx
	xorl	%eax,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMMca
.wrtmsklongd:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklonge
.MMMda:
	movl	(%edi),%edx
	andl	%eax,%edx
	xorl	%ebx,%edx
	movl	%edx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMMda
.wrtmsklonge:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmsklongf
.MMMea:
	orl	%eax,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMMea
.wrtmsklongf:
	subl	%edi,%ecx
	shrl	$2,%ecx
	je	.wrtmskend
.MMMfa:
	orl	%ebx,(%edi)
        addl    $4,%edi
        dec     %ecx
        jg      .MMMfa
.wrtmskend:
	.long	0




