.file	"m8FlGlR-sun386"
/
/ @(#)m8FlGlR-sun386.s 23.1 90/03/22 Copyright 1988 Sun Micro
/
/ This file contains assembly code glyph routines for the i386. Unlike most
/ of the other assembly routines (eg., BLT and VEC) these routines do NOT
/ construct code loops at run time and then execute them.  This is just good
/ old straightforward assembly code, with no tricks.
/
/ This file contains 3 routines that handle different width glyphs:
/		glyph_386_1_8: handles glyphs over 32 bits wide
/		glyph_386o32_1_8: handles glyphs between 17 and 32 bits wide
/		glyph_386o16_1_8: handles glyphs between 9 and 16 bits wide
/
/ Each one of the routines has 2 parts: an optimized section that does rop
/ 12 with an open planemask, and a section that handles all other combinations
/ of rops and planemasks.
/
/ The first of these routines, glyph_386_1_8, is the best commented of the 3,
/ so refer to it no matter which of the routines you need to look at. Call me
/ lazy, but all four routines are basically the same.
/
/	glyph_386_1_8(addr, width, nsl, bpsl, glyaddr, glybpsl, color,
/		      rop, planemask);
/
.set	addr,		8	/ destination address
.set	width,		12	/ scanline width of glyph
.set	nsl,		16	/ number of scanlines in the glyph
.set	bpsl,		20	/ bytes per scanline of destination
.set	glyaddr,	24	/ address of glyph data
.set	glybpsl,	28	/ bytes per scanline of glyph data
.set	color,		32	/ pixel value
.set	rop,		36	/ rop code value
.set	planemask,	40	/ plane mask value
/	
/	LOCAL VARS
/
.set	glyint,		-4	/ used in general cases, since esi has jmp addr
/
/	REGISTER USAGE
/
/	edi - dest addr
/	eax - pixel value (color)
/	ecx - width
/	ebx - planemask, or glyph data
/	esi - address of glyph data, or address of fragment to jmp to
/	edx - used for scratch
.version        "sun386-1.0"
.optim
.text
/
.globl  glyph_386_1_8
/
glyph_386_1_8:
	pushl   %ebp
        movl    %esp,%ebp
        subl    $4,%esp
        pushl   %edi
        pushl   %esi
        pushl   %ebx
/
/ First a small test: see if we are doing rop12 and open mask. If so, fall
/ through to optimized code for that case. Else, jmp to the general case.
        cmp     $12,rop(%ebp)
        jne     .GENCASE		/ not rop 12, jmp to general case
        cmp     $0xFFFFFFFF,planemask(%ebp)
        jne     .GENCASE		/ not open mask, jmp to general case
/
.ROP12NOMSK:
/ Compute "bpsl" to get us to beginning of next scanline from the end of
/ previous scan line. At the end of each scan line, we don't want to reload
/ the address of the beginning of the scanline. Get it?
	movl	bpsl(%ebp),%edx
	subl	width(%ebp),%edx	/ "bpsl" now gets from end of SL to
	movl	%edx,bpsl(%ebp)		/ beg of next SL
/
        movl    addr(%ebp),%edi         / dest addr into edi
        movl    color(%ebp),%eax        / pixel into eax
.TOPOUTER:
/ Outer loop to do each scan line.
        movl    nsl(%ebp),%edx		/ these 4 statements are basically
        decl    %edx			/ while (--n) {
        movl    %edx,nsl(%ebp)
        jl      .RET
/
        movl    glyaddr(%ebp),%esi      / mov ptr to glyph data into esi
/
        movl    (%esi),%ebx		/ mov 32 bits 'o glyph data into ebx
        addl    $4,%esi			/ inc glyph addr ptr to next 32 bits
/
        movl    width(%ebp),%ecx        / count into ecx; not 32, but the width
					/ of the glyph
/
.TOPINNER:
/ Inner loop to draw one scan line.
        decl    %ecx			/ these 2 statements are control loop
        jl      .ENDINNER		/ for 1 scanline of the glyph
/
        shrl    $1,%ebx                 / shift glyph data right, put low bit
                                        / into CF
        jnc     .INCADDR                / if bit is 0, jmp, no light pixel
/
/       SET PIXEL
        movb    %al,(%edi)		/ CF is set, so light pixel
/
.INCADDR:
/ Just increment destination address, but also check glyph data. Side note:
/ We can't do the inc before the jz, or else the ZF is trashed. Hence the
/ incl %edi instruction in .SKIPLINE.
	jz      .SKIPLINE		/ trick: if rest of glyph data is 0
					/ why bother looking at each bit?
					/ instead, jmp to .SKIPLINE where
					/ we just adjust ptrs and count, and
					/ get some more glyph data, then skip
					/ the rest of this scan line
/
        incl    %edi			/ rest of glyph data is not 0, inc
					/ dest ptr
/
        jmp     .TOPINNER
/
.SKIPLINE:
	movl    (%esi),%ebx             / refill glyph data
        addl    $4,%esi                 / inc glyph data addr ptr
        movl    width(%ebp),%edx	/ mov width into edx
        subl    %ecx,%edx		/ subtract what we have left from it
        andl    $31,%edx		/ now mask to get number from lst lword
	negl	%edx			/ 2's compl will get number to nxt lwrd
	andl    $31,%edx		/ mask, in case overflow
	cmpl	%ecx,%edx		/ see if count is less than this amt.
	jl	.NOUSECOUNT
	movl	%ecx,%edx		/ count is less than amt to nxt lngwrd
.NOUSECOUNT:
        subl    %edx,%ecx		/ subtract amt from count
        addl    %edx,%edi		/ add amt to dest ptr.
	incl	%edi			/ to make up for missing inc in INCADDR
	jmp     .TOPINNER
/
.ENDINNER:
	addl	bpsl(%ebp),%edi		/ get to beg of next scanline
	movl	glybpsl(%ebp),%edx	/ get glyaddr pointing to start of next
	addl	%edx,glyaddr(%ebp)	/ scanline of glyph
        jmp     .TOPOUTER
/
.RET:
        popl    %ebx
        popl    %esi
        popl    %edi
        addl    $4,%esp
        leave
        ret
/
/ General case glyph handler, handles non rop12, non open planemask requests.
/ Same code as above, just jumps to appropriate fragment to light pixel.
/
.GENCASE:
	movl	rop(%ebp),%edx
	movl    .lrbyte(,%edx,4),%esi   / load addr of fragment into esi
        cmp     $0xFFFFFFFF,planemask(%ebp) / check the plane mask
        je      .GENTABLE
	movl    .lrmskbyte(,%edx,4),%esi / woops, load msk fragment addr
.GENTABLE:
	movl    addr(%ebp),%edi         / dest addr into edi
        movl    color(%ebp),%eax        / pixel into eax
/
/ Compute "bpsl" to get us to beginning of next scanline from the end of
/ previous scan line. At the end of each scan line, we don't want to reload
/ the address of the beginning of the scanline. Get it?
        movl    bpsl(%ebp),%edx
        subl    width(%ebp),%edx        / "bpsl" now gets from end of SL to
        movl    %edx,bpsl(%ebp)         / beg of next SL
/
.GENTOPOUTER:
/ Outer loop to do each scan line.
        movl    nsl(%ebp),%edx		/ these 4 statements are basically
        decl    %edx			/ while (--n) {
        movl    %edx,nsl(%ebp)
        jl      .GENRET
/
	movl    glyaddr(%ebp),%edx	/ mov ptr to glyph data scan line to
					/ local var, glyint
/
/ Move 32 bits of glyph data pointed to by glyint into ebx. glyaddr(%ebp)
/ always points to the beginning of a fresh scan line, glyint is the guy we
/ bump along.
        movl    (%edx),%ebx		
        addl    $4,%edx
        movl    %edx,glyint(%ebp)
/
        movl    width(%ebp),%ecx        / count into ecx
/
.GENTOPINNER:
/ Inner loop to draw one scan line.
        decl    %ecx
        jl      .GENENDINNER
/
        shrl    $1,%ebx			/ shift glyph data right, put low bit
					/ into CF
	jz	.GENSKIPLINE		/ need to do this check here, since
					/ setting pixel may trash ZF
        jnc     .GENINCADDR		
/
/       SET PIXEL
        pushl   $.GENINCADDR		/ push addr onto stack, then jmp to
        jmp	*%esi			/ frag to set pixel, later we will pop
					/ the addr then jmp back through it.
/
.GENINCADDR:
        incl    %edi			/ update destination address
/
        jmp     .GENTOPINNER
/
.GENSKIPLINE:
/ Sigh, if we are here it means we never did check to see if the pixel needs
/ to be set. So check it. . .
	jnc	.NOSET
	pushl	$.NOSET
	jmp	*%esi
.NOSET:
	movl    glyint(%ebp),%edx	/ refill glyph data
	movl    (%edx),%ebx
        addl    $4,glyint(%ebp)		/ inc glyph data addr ptr
	movl    width(%ebp),%edx        / mov width into edx
        subl    %ecx,%edx               / subtract what we have left from it
        andl    $31,%edx                / now mask to get number from lst lword
	negl    %edx			/ 2's compl will get number to nxt lwrd
	andl    $31,%edx		/ mask, in case overflow
	cmpl    %ecx,%edx		/ see if count is less than this amt.
	jl	.GENNOUSECOUNT
	movl    %ecx,%edx               / count is less than amt to nxt lngwrd
.GENNOUSECOUNT:
        subl    %edx,%ecx               / subtract amt from count
        addl    %edx,%edi               / add amt to dest ptr.
        incl    %edi                    / to make up for missing inc in INCADDR
        jmp     .GENTOPINNER
/
.GENENDINNER:
	addl    bpsl(%ebp),%edi         / get to beg of next scanline
	movl	glybpsl(%ebp),%edx	/ get glyaddr pointing to start of next
	addl    %edx,glyaddr(%ebp)      / scanline of glyph
        jmp     .GENTOPOUTER
/
.GENRET:
        popl    %ebx
        popl    %esi
        popl    %edi
        addl    $4,%esp
        leave
        ret
/
/
/
.globl	glyph_386o32_1_8
/
glyph_386o32_1_8:
	pushl   %ebp
        movl    %esp,%ebp
        pushl   %edi
        pushl   %esi
        pushl   %ebx
/
/ First a small test: see if we are doing rop12 and open mask. If so, jump
/ to optimized code for that case. Else, jmp to the general case.
	cmp	$12,rop(%ebp)
	jne	.GENCASE32	/ not rop 12, jmp to general case
	cmp	$0xFFFFFFFF,planemask(%ebp)
	jne     .GENCASE32	/ not open mask, jmp to general case
/
.ROP12NOMSK32:
	movl    bpsl(%ebp),%edx
        subl    width(%ebp),%edx        / "bpsl" now gets from end of SL to
        movl    %edx,bpsl(%ebp)         / beg of next SL
/
	movl    glyaddr(%ebp),%esi
	movl    addr(%ebp),%edi         / dest addr into edi
        movl    color(%ebp),%eax        / pixel into eax
.TOPOUTER32:
	movl	nsl(%ebp),%edx
	decl	%edx
	movl	%edx,nsl(%ebp)
	jl	.RET32
/
        movl    width(%ebp),%ecx        / count into ecx
/
	movl	(%esi),%ebx
	addl	$4,%esi
/
.TOPINNER32:
	decl	%ecx
	jl	.ENDINNER32
/
	shrl	$1,%ebx			/ shift glyph data right, put low bit
					/ into CF
	jnc	.INCADDR32		/ if bit is 0, jmp, no light pixel
/
/	SET PIXEL
	movb    %al,(%edi)
/
.INCADDR32:
	jz	.SKIPLINE32
	incl	%edi
/
	jmp	.TOPINNER32
/
.ENDINNER32:
	addl	bpsl(%ebp),%edi		/ get from end of SL to beg of next
/
	jmp	.TOPOUTER32
/
.SKIPLINE32:
	addl	%ecx,%edi		/ get dest ptr to where it would be
	incl	%edi			/ we missed the inc in INCADDR32
	addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
	jmp     .TOPOUTER32
.RET32:
	popl	%ebx
	popl	%esi
	popl	%edi
	leave
        ret
/
/ General case glyph handler, handles non rop12, non open planemask requests.
/ Same code as above, just jumps to appropriate fragment to light pixel.
/
.GENCASE32:
	movl    rop(%ebp),%edx
	movl    .lrbyte(,%edx,4),%esi   / load addr of fragment into esi
	cmp     $0xFFFFFFFF,planemask(%ebp) / check the plane mask
	je	.GENTABLE32
	movl	.lrmskbyte(,%edx,4),%esi / woops, load msk fragment addr
.GENTABLE32:
	movl    bpsl(%ebp),%edx
        subl    width(%ebp),%edx        / "bpsl" now gets from end of SL to
        movl    %edx,bpsl(%ebp)         / beg of next SL
/
	movl    addr(%ebp),%edi         / dest addr into edi
	movl    color(%ebp),%eax        / pixel into eax
/
.GENTOPOUTER32:
        movl    nsl(%ebp),%edx
        decl    %edx
        movl    %edx,nsl(%ebp)
        jl      .GENRET32
/
/       gly_pxls = *gly_int++;
        movl    glyaddr(%ebp),%edx
        movl    (%edx),%ebx
        addl    $4,%edx
	movl	%edx,glyaddr(%ebp)
/
        movl    width(%ebp),%ecx        / count into ecx
/
.GENTOPINNER32:
        decl    %ecx
        jl      .GENENDINNER32
/
	shrl	$1,%ebx
	jz      .GENSKIPLINE32
        jnc	.GENINCADDR32
/
/       SET PIXEL
	pushl	$.GENINCADDR32
	jmp	*%esi
/
.GENINCADDR32:
        incl    %edi
/
        jmp     .GENTOPINNER32
/
.GENSKIPLINE32:
	jnc     .NOSET32
	pushl   $.NOSET32
	jmp	*%esi
.NOSET32:
	addl    %ecx,%edi               / get dest ptr to where it would be
	incl	%edi			/ missing inc from INCADDR
        addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
	jmp	.GENTOPOUTER32
.GENENDINNER32:
	addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
/
        jmp     .GENTOPOUTER32
/
.GENRET32:
        popl    %ebx
        popl    %esi
        popl    %edi
        leave
        ret
/
/
/
.globl  glyph_386o16_1_8
/
glyph_386o16_1_8:
        pushl   %ebp
        movl    %esp,%ebp
        pushl   %edi
        pushl   %esi
        pushl   %ebx
/
/ First a small test: see if we are doing rop12 and open mask. If so, jump
/ to optimized code for that case. Else, jmp to the general case.
        cmp     $12,rop(%ebp)
        jne     .GENCASE16       / not rop 12, jmp to general case
        cmp     $0xFFFFFFFF,planemask(%ebp)
        jne     .GENCASE16       / not open mask, jmp to general case
/
.ROP12NOMSK16:
        movl    bpsl(%ebp),%edx
        subl    width(%ebp),%edx        / "bpsl" now gets from end of SL to
        movl    %edx,bpsl(%ebp)         / beg of next SL
/
        movl    glyaddr(%ebp),%esi
        movl    addr(%ebp),%edi         / dest addr into edi
        movl    color(%ebp),%eax        / pixel into eax
.TOPOUTER16:
        movl    nsl(%ebp),%edx
        decl    %edx
        movl    %edx,nsl(%ebp)
        jl      .RET16
/
        movl    width(%ebp),%ecx        / count into ecx
/
	movl	$0,%ebx
        movw    (%esi),%bx
        addl    $2,%esi
/
.TOPINNER16:
        decl    %ecx
        jl      .ENDINNER16
/
        shrl    $1,%ebx                 / shift glyph data right, put low bit
                                        / into CF
        jnc     .INCADDR16               / if bit is 0, jmp, no light pixel
/
/       SET PIXEL
        movb    %al,(%edi)
/
.INCADDR16:
        jz      .SKIPLINE16
        incl    %edi
/
        jmp     .TOPINNER16
/
.ENDINNER16:
        addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
/
        jmp     .TOPOUTER16
/
.SKIPLINE16:
        addl    %ecx,%edi               / get dest ptr to where it would be
	incl	%edi			/ missing INC from INCADDR
        addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
        jmp     .TOPOUTER16
.RET16:
        popl    %ebx
        popl    %esi
        popl    %edi
        leave
        ret
/
/ General case glyph handler, handles non rop12, non open planemask requests.
/ Same code as above, just jumps to appropriate fragment to light pixel.
/
.GENCASE16:
	movl    rop(%ebp),%edx
	movl    .lrbyte(,%edx,4),%esi   / load addr of fragment into esi
        cmp     $0xFFFFFFFF,planemask(%ebp) / check the plane mask
        je      .GENTABLE16
	movl    .lrmskbyte(,%edx,4),%esi / woops, load msk fragment addr
.GENTABLE16:
        movl    bpsl(%ebp),%edx
        subl    width(%ebp),%edx        / "bpsl" now gets from end of SL to
        movl    %edx,bpsl(%ebp)         / beg of next SL
/
        movl    addr(%ebp),%edi         / dest addr into edi
        movl    color(%ebp),%eax        / pixel into eax
/
.GENTOPOUTER16:
        movl    nsl(%ebp),%edx
        decl    %edx
        movl    %edx,nsl(%ebp)
        jl      .GENRET16
/
        movl    glyaddr(%ebp),%edx
	movl	$0,%ebx
        movw    (%edx),%ebx
        addl    $2,%edx
        movl    %edx,glyaddr(%ebp)
/
        movl    width(%ebp),%ecx        / count into ecx
/
.GENTOPINNER16:
        decl    %ecx
        jl      .GENENDINNER16
/
        shrl    $1,%ebx
        jz      .GENSKIPLINE16
        jnc     .GENINCADDR16
/
/       SET PIXEL
        pushl   $.GENINCADDR16
        jmp	*%esi
/
.GENINCADDR16:
        incl    %edi
/
        jmp     .GENTOPINNER16
/
.GENSKIPLINE16:
        jnc     .NOSET16
        pushl   $.NOSET16
        jmp	*%esi
.NOSET16:
        addl    %ecx,%edi               / get dest ptr to where it would be
	incl	%edi			/ missing inc from INCADDR
        addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
        jmp     .GENTOPOUTER16
.GENENDINNER16:
        addl    bpsl(%ebp),%edi         / get from end of SL to beg of next
/
        jmp     .GENTOPOUTER16
/
.GENRET16:
        popl    %ebx
        popl    %esi
        popl    %edi
        leave
        ret
/
.lrbyte:
        .long   .lrbyte0
        .long   .lrbyte1
        .long   .lrbyte2
        .long   .lrbyte3
        .long   .lrbyte4
        .long   .lrbyte5
        .long   .lrbyte6
        .long   .lrbyte7
        .long   .lrbyte8
        .long   .lrbyte9
        .long   .lrbytea
        .long   .lrbyteb
        .long   .lrbytec
        .long   .lrbyted
        .long   .lrbytee
        .long   .lrbytef
.lrmskbyte:
        .long   .lrmskbyte0
        .long   .lrmskbyte1
        .long   .lrmskbyte2
        .long   .lrmskbyte3
        .long   .lrmskbyte4
        .long   .lrmskbyte5
        .long   .lrmskbyte6
        .long   .lrmskbyte7
        .long   .lrmskbyte8
        .long   .lrmskbyte9
        .long   .lrmskbytea
        .long   .lrmskbyteb
        .long   .lrmskbytec
        .long   .lrmskbyted
        .long   .lrmskbytee
        .long   .lrmskbytef
/
.lrbyte0:
        movb    $0,(%edi)
	ret
.lrbyte1:
        movb    (%edi),%dl
        orb     %al,%dl
        notb    %dl
        movb    %dl,(%edi)
	ret
.lrbyte2:
        movb    %al,%dl
        notb    %dl
        andb    %dl,(%edi)
	ret
.lrbyte3:
        movb    %al,%dl
        notb    %dl
        movb    %dl,(%edi)
	ret
.lrbyte4:
        movb    (%edi),%dl
        notb    %dl
        andb    %al,%dl
        movb    %dl,(%edi)
	ret
.lrbyte5:
        xorb    $255,(%edi)
	ret
.lrbyte6:
        xorb    %al,(%edi)
	ret
.lrbyte7:
        movb    (%edi),%dl
        andb    %al,%dl
        notb    %dl
        movb    %dl,(%edi)
	ret
.lrbyte8:
        andb    %al,(%edi)
	ret
.lrbyte9:
        movb    (%edi),%dl
        xorb    %al,%dl
        notb    %dl
        movb    %dl,(%edi)
	ret
.lrbytea:
	ret
.lrbyteb:
        movb    %al,%dl
        notb    %dl
        orb     %dl,(%edi)
	ret
.lrbytec:
        movb    %al,(%edi)
	ret
.lrbyted:
        movb    (%edi),%dl
        notb    %dl
        orb     %al,%dl
        movb    %dl,(%edi)
	ret
.lrbytee:
        movb    %al,%dl
        orb     %dl,(%edi)
	ret
.lrbytef:
        movb    $255,(%edi)
	ret
.lrmskbyte0:
        movb    planemask(%ebp),%dl
        notb    %dl
        andb    %dl,(%edi)
	ret
.lrmskbyte1:
        movb    %al,%dl
        notb    %dl
        orb     (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte2:
        movb    %al,%dl
        andb    (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte3:
        movb    %al,%dl
        notb    %dl
        xorb    (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte4:
        movb    %al,%dl
        orb     (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte5:
	movl	planemask(%ebp),%edx
        xorb    %dl,(%edi)
	ret
.lrmskbyte6:
        movb    planemask(%ebp),%dl
        andb    %al,%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte7:
        movb    (%edi),%dl
        notb    %dl
        orb     %al,%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte8:
        movb    %al,%dl
        notb    %dl
        andb    (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyte9:
        movb    %al,%dl
        notb    %dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbytea:
	ret
.lrmskbyteb:
        movb    %al,%dl
        notb    %dl
        andb    planemask(%ebp),%dl
        orb     %dl,(%edi)
	ret
.lrmskbytec:
        movb    %al,%dl
        xorb    (%edi),%dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbyted:
        movb    %al,%dl
        andb    (%edi),%dl
        notb    %dl
        andb    planemask(%ebp),%dl
        xorb    %dl,(%edi)
	ret
.lrmskbytee:
        movb    planemask(%ebp),%dl
        andb    %al,%dl
        orb     %dl,(%edi)
	ret
.lrmskbytef:
	movl	planemask(%ebp),%edx
        orb     %dl,(%edi)
	ret
