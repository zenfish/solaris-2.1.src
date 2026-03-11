#ident "@(#)cg6Rop.c	23.2 91/07/07 SHAPES/CG6 SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/****
 *
 *  Title:
 *
 * 	ropCg6.c 
 *
 *  Prologue:
 *
 *	cg6 conversion vectors from context rops to the various equivalent 
 *	fbc raster operation combinations. 
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "di/fb_ctx.h"
#include "ras.h"

/****
 *
 *	Discussion of cg6 fbc boolean rop code derivations:
 *
 *	The following translation vectors converts a 4 bit context rop
 *	into the equivalent four cg6 fbc rop codes. An fbc rop is
 *	derived from a context rop and stored in this table as follows.
 *	All fbc raster operations use a source other than fcolor and
 *	the frame buffer contents as the destination. Because the
 *	rasterop is not simply the blend of fcolor and destination we
 *	usually desire, we must find an fbc rop sequence that achieves the
 * 	same result without having the fcolor as source. That is, we must
 *	achieve the basic binary raster operation  (dest = dest ROP fcolor)
 *	with a set of 4 binary raster operations: dest[n]=src[n]ROP[r]dest[n]
 *	where 0<=n<=8 and 0<=r<=3. For each bit of the destination
 *	pixel the corresponding bit in fcolor and bcolor are concatenated
 *	into an index by the fbc selects one of 4 rasterops (0<=r<=3) each
 *	of which can be one of 16 rasterop functions.
 *	
 *	The rop selected by the fcolor/bcolor bit pair 'r' is used to
 *	modify the corresponding destination bit. Again, our goal is
 * 	that the new value is equivalent to that which would have resulted
 *	if the basic binary raster operation was performed on that
 *	destination bit with our concept of source. The question remains,
 *	how do we derive the four fbc rop functions that, when selected
 *	by the fcolor/bcolor bit pair, achieves the same result as the
 *	basic binary rop.
 *
 *	The method is to create a 4 binary variable truth table with
 *	columns for the 4 significant data variables, in particular
 *	foreground color, background color, source and destination.
 *	Because fcolor and bcolor are used to select the rop for an
 *	arbitrary combination of source and destination, we set the
 *	first two columns of the truth table to fcolor and bcolor so
 *	that we can select one rop for the the same folor/bcolor 
 *	bit pair index.
 *
 *	To derive the 4 fbc rops, we traverse the truth table applying
 *	the basic binary rop using whichever column for source we choose
 *	and rop it with the destination and record the result in the 5th
 *	column. The resulting 5th column now holds the desired rop result
 *	as if the fbc had applied the basic binary rop with our selection
 *	of source. However, the fbc cannot do this. It uses its idea
 *	of "source" based on the internal operation it is performing.
 *	Thus, we must analyze the fixed source column and the destination
 *	column of the truth table and attempt to determine what fbc rop
 *	must be applied to this source and destination in order to yield
 *	the result already recorded in the result column. Since fcolor
 *	and bcolor columns lie in contiguous groups of four it is very
 *	easy to examine the groups of source/destination data and deduce
 *	what single rop must be applied to the 4 source/destination pairs 
 *	in order to produce the 4 corresponding result values. Once the 
 *	four fbc rops are computed the process is done.
 *
 *	The following truth table shows how to derive the 4 fbc rops for
 *	the the basic binary XOR rop:
 *
 *	---------------------------------------------------------------
 *	fcolor	bcolor	src	dest	fcol xor dest  src ROP dst
 *	---------------------------------------------------------------
 *	0	0	0	0	0
 *	0	0	0	1	1
 *	0	0	1	0	0	
 *	0	0	1	1	1	ROP == no op
 *
 *	0	1	0	0	0
 *	0	1	0	1	1
 *	0	1	1	0	0	ROP == no op
 *	0	1	1	1	1
 *
 *	1	0	0	0	1
 *	1	0	0	1	0
 *	1	0	1	0	1	ROP == invert
 *	1	0	1	1	0	
 *
 *	1	1	0	0	1	
 *	1	1	0	1	0
 *	1	1	1	0	1	ROP == invert
 *	1	1	1	1	0
 *
 *	Thus the four fbc rops that result in the basic binary rasterop
 *	of "fcolor xor destintion" are: no op, no op, invert and invert.
 *	Applying the FBC_ROP() conversion macro completes this process
 *	by concatenating the 4 fbc rop codes into one 32 bit code with
 *	the upper 16 bits zeroed out for use with other FBC RasterOp
 *	register contents.
 *
 ****/

/****
 *
 *	sh_fbc_fcol_rop[] translates context rops into fbc
 *	rops that result in the fcolor being rop'ed with the destination.
 *	This is used for fbc drawing operations only.
 *
 ****/
Unsgn32	sh_fbc_fcol_rop [] = {

    /*  clear */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  nor */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  erase */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  draw inverted */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_SET,CTX_ROP_SET),

    /*  erase reversed */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  invert */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  xor */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  nand */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_SET,CTX_ROP_SET),

    /*  and */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  equivalent */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  no op */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint inverted */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_SET,CTX_ROP_SET),

    /*  draw */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  paint reversed */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  paint */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  set */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET),
}; 

/****
 *
 *	sh_fbc_blit_rop[] converts a context rop into
 *	the equivalent fbc rop when cg6 to cg6 blit operations are
 *	performed. The source colors are preserved in transit to the
 *	destination by setting all 4 rops to the same value
 *	effectivley ignoring the fcolor/bcolor indexing.
 *
 ****/
Unsgn32	sh_fbc_blit_rop [] = {

    /*  clear */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  nor */
    FBC_ROP (CTX_ROP_NOR,CTX_ROP_NOR,CTX_ROP_NOR,CTX_ROP_NOR),

    /*  erase */
    FBC_ROP (CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  draw inverted */
    FBC_ROP (CTX_ROP_DRAW_INVERTED,CTX_ROP_DRAW_INVERTED,
	     CTX_ROP_DRAW_INVERTED,CTX_ROP_DRAW_INVERTED),

    /*  erase reversed */
    FBC_ROP (CTX_ROP_ERASE_REVERSED,CTX_ROP_ERASE_REVERSED,
	     CTX_ROP_ERASE_REVERSED,CTX_ROP_ERASE_REVERSED),

    /*  invert */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  xor */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR),

    /*  nand */
    FBC_ROP (CTX_ROP_NAND,CTX_ROP_NAND,CTX_ROP_NAND,CTX_ROP_NAND),

    /*  and */
    FBC_ROP (CTX_ROP_AND,CTX_ROP_AND,CTX_ROP_AND,CTX_ROP_AND),

    /*  equivalent */
    FBC_ROP (CTX_ROP_EQUIVALENT,CTX_ROP_EQUIVALENT,
	     CTX_ROP_EQUIVALENT,CTX_ROP_EQUIVALENT),

    /*  no op */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint inverted */
    FBC_ROP (CTX_ROP_PAINT_INVERTED,CTX_ROP_PAINT_INVERTED,
	     CTX_ROP_PAINT_INVERTED,CTX_ROP_PAINT_INVERTED),

    /*  draw */
    FBC_ROP (CTX_ROP_DRAW,CTX_ROP_DRAW,CTX_ROP_DRAW,CTX_ROP_DRAW),

    /*  paint reversed */
    FBC_ROP (CTX_ROP_PAINT_REVERSED,CTX_ROP_PAINT_REVERSED,
	     CTX_ROP_PAINT_REVERSED,CTX_ROP_PAINT_REVERSED),

    /*  paint */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT),

    /*  set */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET),
}; 

/****
 *
 *	sh_fbc_18_copy_rop[] translates from context rops
 *	to 1 bit source - 8 bit destination fonting rops. Here the
 *	1 bit source data being copied dynamically selects either
 *	the fcolor or bcolor to be rop'ed with the destination. A 1 
 *	source rops fcolor and a 0 rops bcolor.
 *
 ****/
Unsgn32	sh_fbc_18_copy_rop [] = {

    /*  clear */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  nor */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_NOR,CTX_ROP_ERASE_REVERSED,CTX_ROP_INVERT),

    /*  erase */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_ERASE,CTX_ROP_AND,CTX_ROP_DRAW),

    /*  draw inverted */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_DRAW_INVERTED,CTX_ROP_DRAW,CTX_ROP_SET),

    /*  erase reversed */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_ERASE_REVERSED,CTX_ROP_NOR,CTX_ROP_CLEAR),

    /*  invert */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  xor */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_XOR,CTX_ROP_EQUIVALENT,CTX_ROP_NO_OP),

    /*  nand */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_NAND,CTX_ROP_NOR,CTX_ROP_SET),

    /*  and */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_AND,CTX_ROP_ERASE,CTX_ROP_CLEAR),

    /*  equivalent */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_EQUIVALENT,CTX_ROP_XOR,CTX_ROP_INVERT),

    /*  no op */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint inverted */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_PAINT_INVERTED,CTX_ROP_PAINT,CTX_ROP_SET),

    /*  draw */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_DRAW,CTX_ROP_DRAW_INVERTED,CTX_ROP_CLEAR),

    /*  paint reversed */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_PAINT_REVERSED,CTX_ROP_NAND,CTX_ROP_INVERT),

    /*  paint */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_PAINT,CTX_ROP_PAINT_INVERTED,CTX_ROP_NO_OP),

    /*  set */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET),
}; 

/****
 *
 *	sh_fbc_18_stipple_rop[] translates from context rops
 *	to transparent fonting rops. That is, the 1 bit source
 *	selects either the fcolor to rop with the destination, when a
 *	1 bit source is encountered, or performs a no op, when a 0
 *	source bit is encountered. This has the effect of rendering the
 *	source transparently into the frame buffer as opposed to opaque
 *	which would write the bcolor when a 0 source bit is encountered.
 *
 ****/
Unsgn32	sh_fbc_18_stipple_rop [] = {

    /*  clear */
    FBC_ROP (CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  nor */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_NO_OP,CTX_ROP_INVERT,CTX_ROP_NO_OP),

    /*  erase */
    FBC_ROP (CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  draw inverted */
    FBC_ROP (CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_PAINT,CTX_ROP_PAINT),

    /*  erase reversed */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  invert */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR),

    /*  xor */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  nand */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_PAINT,CTX_ROP_PAINT),

    /*  and */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  equivalent */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_XOR,CTX_ROP_XOR),

    /*  no op */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint inverted */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_PAINT,CTX_ROP_PAINT),

    /*  draw */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  paint reversed */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_XOR,CTX_ROP_XOR),

    /*  paint */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  set */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT),
}; 


/****
 *
 *	sh_fbc_linear_rop[] translates context rops into fbc
 *	linear rops that result in the corresponding hires monochrome
 *	antialiasing rop.  This is used for antialiasing operations only.
 * 	Note that CTX_ROP_NOR, CTX_ROP_DRAW_INVERTED, CTX_ROP_ERASE_REVERSED,
 *	CTX_ROP_NAND, CTX_ROP_DRAW, and CTX_ROP_PAINT_REVERSED have no
 *	simple single linear rop equivalent and are thus treated as
 *	CTX_ROP_NO_OP.
 *
 ****/
Unsgn32	sh_fbc_linear_rop [] = {

    /*  clear */
    FBC_ROP (CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR,CTX_ROP_CLEAR),

    /*  nor */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  erase */
    FBC_ROP (CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE,CTX_ROP_ERASE),

    /*  draw inverted */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  erase reversed */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  invert */
    FBC_ROP (CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT,CTX_ROP_INVERT),

    /*  xor */
    FBC_ROP (CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR,CTX_ROP_XOR),

    /*  nand */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  and */
    FBC_ROP (CTX_ROP_AND,CTX_ROP_AND,CTX_ROP_AND,CTX_ROP_AND),

    /*  equivalent */
    FBC_ROP (CTX_ROP_EQUIVALENT,CTX_ROP_EQUIVALENT,CTX_ROP_EQUIVALENT,
		CTX_ROP_EQUIVALENT),

    /*  no op */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint inverted */
    FBC_ROP (CTX_ROP_PAINT_INVERTED,CTX_ROP_PAINT_INVERTED,
		CTX_ROP_PAINT_INVERTED,CTX_ROP_PAINT_INVERTED),

    /*  draw */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint reversed */
    FBC_ROP (CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP,CTX_ROP_NO_OP),

    /*  paint */
    FBC_ROP (CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT,CTX_ROP_PAINT),

    /*  set */
    FBC_ROP (CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET,CTX_ROP_SET),
}; 
