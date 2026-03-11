#ident "@(#)rasRop.h	23.3 91/07/07 LIBSHAPES_DD_CG2 SMI"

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


/*
 * Shapes cg2 specific ropio macros.
 *
 * Macros for cg2/3/5 rop chip based pixel manipulation.
 * This file is conditionally included by draw_mac_int.h
 * when the manifest constant "CG2" is #defined.
 *
 * The following documents will be helpful when working
 * with the cg2/3/5 rop chips and these macros:
 *
 * cg2 programmers reference manual - part # 800-1189-01
 * cg3 color graphics board hdwr. ref. man. - part #800-1377-02
 * RasterOp chip preliminary data sheet - part #16160.
 * Supplementary document for cg2/3 programming - Sin-yaw Wang.
 *
 */

#ifndef	_RAS_ROP
#define	_RAS_ROP

/****
 *
 *	Fill_Rectangle() is virtually the same as fill scanline except 
 *	that "height" virtically contiguous scanlines are filled
 *	instead of just one.  Again, we have two versions. One for rop
 *	draw and one for the generic rops.
 *
 *	Notes:
 *
 *	Like Fill_Scanline(), we special case narrow and wide scanline 
 *	segments. To eliminate the switch overhead for wide scanline
 *	segments we have separated the wide and narrow segment code
 *	by testing the WIDTH before entering the loop.
 *
 *  	Local variables:
 *
 *	dst == short word aligned FAST copy of left.
 *	cg == pointer to cg2 control regs and ropio space.
 *	allrop == pointer to rop chip pseudo register to facilitate
 *		  initialization of all registers simultaneously.
 *	last_left == short word aligned FAST copy of previous value of dst.
 *	c == short word dup. of color where both bytes equal color.
 *	count == # of contiguous scanline segments to fill.
 *	ras_linebytes == # of byte in one complete scanl;ine of "ras".	
 *	WIDTH == # of short word boundries crossed by scanline to be filled.
 *
 ****/

#ifdef	ROP_GENERIC

#define	Fill_Special_Rectangle(ras,color,left,right)			\
    {									\
	FAST Unsgn16 *dst = (Unsgn16 *)((Unsgn32)left & (Unsgn32)~0xF);	\
             struct cg2fb   *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);	\
        FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
	FAST Unsgn16 c = (Unsgn16)(color) & (Unsgn16)0xff;		\
	FAST Sgn32	    width;					\
	FAST Sgn32	    WIDTH = ((Unsgn32)(right) >> 4)		\
					- ((Unsgn32)(left) >> 4);	\
									\
	c |= (c<<8);							\
	allrop->mrc_width = allrop->mrc_opcount = WIDTH;		\
	allrop->mrc_mask2 = cg2_rmask((right));				\
	allrop->mrc_mask1 = cg2_lmask((left));				\
	if (WIDTH > 3) {						\
	    width = WIDTH;						\
	    do {  *dst = c; 						\
	    	  dst = (Unsgn16 *)((Unsgn32)dst + 16);			\
	    } while (width--);						\
	} else {							\
	  /* unwind loop for scanlines <= 48 pixels */			\
	    switch (WIDTH) {						\
	      case 3: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 2: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 1: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 0: *dst = c; break;					\
	    }								\
	}								\
    }

#define	Fill_Rectangle(ras,color,left,right,height,bitmask,rop)		\
    {									\
	FAST Unsgn16 *dst;						\
             struct cg2fb   *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);	\
        FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
	FAST Unsgn16 *last_left = (Unsgn16 *) (left);			\
	FAST Unsgn16 c = (Unsgn16)(color) & (Unsgn16)0xff;		\
	FAST Sgn32	    width;					\
	FAST Sgn32 	    count = (height);				\
	FAST Sgn32	    ras_linebytes = (ras)->RAS_LINEBYTES;	\
	FAST Sgn32	    WIDTH = ((Unsgn32)(right) >> 4)		\
					- ((Unsgn32)(left) >> 4);	\
									\
	c |= (c<<8);							\
	allrop->mrc_width = allrop->mrc_opcount = WIDTH;		\
	allrop->mrc_mask2 = cg2_rmask((right));				\
	allrop->mrc_mask1 = cg2_lmask((left));				\
	last_left = (Unsgn16 *)((Unsgn32)last_left & (Unsgn32)~0xF);	\
	if (WIDTH > 3) {						\
	  while (count--) {						\
	    dst = last_left;						\
	    last_left = (Unsgn16 *)((Unsgn32)last_left + ras_linebytes);\
	    width = WIDTH;						\
	    do {  *dst = c; 						\
	    	  dst = (Unsgn16 *)((Unsgn32)dst + 16);			\
	    } while (width--);						\
	  }								\
	} else {							\
	  /* unwind loop for scanlines <= 48 pixels */			\
	  while (count--) {						\
	    dst = last_left;						\
	    last_left = (Unsgn16 *)((Unsgn32)last_left + ras_linebytes);\
	    switch (WIDTH) {						\
	      case 3: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 2: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 1: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);	\
	      case 0: *dst = c; break;					\
	    }								\
	  }								\
	}								\
    }

#else	/* ROP_DRAW */

#define	Fill_Special_Rectangle(ras,color,left,right)			\
    {									\
	FAST Unsgn16 *dst = (Unsgn16 *)((Unsgn32)left & (Unsgn32)~0xF);	\
             struct cg2fb   *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);	\
        FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
	FAST Unsgn16 c = (Unsgn16)(color) & (Unsgn16)0xff;		\
	FAST Sgn32	    width;					\
	FAST Sgn32	    WIDTH = ((Unsgn32)(right) >> 4)		\
					- ((Unsgn32)(left) >> 4);	\
	Unsgn16 left_mask, right_mask;					\
									\
	cg2_setropmode(cg,PWWPIX);					\
	c |= (c << 8);							\
	allrop->mrc_width = allrop->mrc_opcount = WIDTH;		\
	/* cache scanline boundry masks */				\
	allrop->mrc_mask1 = left_mask = cg2_lmask((left));		\
	allrop->mrc_mask2 = right_mask = cg2_rmask((right));		\
	if (WIDTH > 3) {						\
	    /* prewrite 1st 16 pels w/left boundry mask enforced */	\
	    *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);		\
	    /* disable preread for middle of scanline */		\
	    cg->status.word ^= CG2_TOGGLE_SRC_LD;			\
	    /* clear boundry masks for middle of scanline */		\
	    allrop->mrc_mask1 = 0;					\
	    allrop->mrc_mask2 = 0;					\
	    /* fill middle of scanline (i.e. all but last short word) */\
	    for(width = WIDTH; --width;					\
			dst = (Unsgn16 *)((Unsgn32)dst + 16)) *dst = c;	\
	    /* set opcount to 0 which forces right mask on next write */\
	    allrop->mrc_opcount = 0;					\
	    /* prepare to mask last short word; reset left mask */	\
	    allrop->mrc_mask1 = left_mask;				\
	    allrop->mrc_mask2 = right_mask;				\
	    /* enable preread for right boundry and next left boundry */\
	    cg->status.word ^= CG2_TOGGLE_SRC_LD; 			\
	    /* write last 16 pixels with right boundry mask enabled */	\
	    *dst = c;							\
	} else {							\
	    /* enter "no preread" block iff WIDTH > 0 */		\
	    if (WIDTH > 0) {						\
	      /* prewrite 1st 16 pels w/left boundry mask enforced */	\
	      *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);		\
	      if (WIDTH > 1) {						\
	        /* disable preread for middle of scanline */		\
	        cg->status.word ^= CG2_TOGGLE_SRC_LD;			\
	        /* clear boundry masks for middle of scanline */	\
	    	allrop->mrc_mask1 = 0;					\
	    	allrop->mrc_mask2 = 0;					\
	        /* fill middle of scanline (i.e. all but last short word) */\
	        switch (WIDTH) {					\
	          case  3: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);\
	          case  2: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);\
	        }							\
	        /* set opcount to 0 which forces right mask on next write */\
	        allrop->mrc_opcount = 0;				\
	        /* prepare to mask last short word; reset left mask */	\
	        allrop->mrc_mask1 = left_mask;				\
	        allrop->mrc_mask2 = right_mask;				\
	        /* enable preread for right boundry and next left boundry */\
	        cg->status.word ^= CG2_TOGGLE_SRC_LD; 			\
	      }								\
	    }								\
	    /* write last 16 pixels with right boundry mask enabled */	\
	    *dst = c;							\
	}								\
    }

#define	Fill_Rectangle(ras,color,left,right,height,bitmask,rop)		\
    {									\
	FAST Unsgn16 *dst;						\
             struct cg2fb   *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);	\
        FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
	FAST Unsgn16 *last_left = (Unsgn16 *) (left);			\
	FAST Unsgn16 c = (Unsgn16)(color) & (Unsgn16)0xff;		\
	FAST Sgn32	    width;					\
	FAST Sgn32 	    count = (height);				\
	FAST Sgn32	    ras_linebytes = (ras)->RAS_LINEBYTES;	\
	FAST Sgn32	    WIDTH = ((Unsgn32)(right) >> 4)		\
					- ((Unsgn32)(left) >> 4);	\
	Unsgn16 left_mask, right_mask;					\
									\
	cg2_setropmode(cg,PWWPIX);					\
	c |= (c << 8);							\
	allrop->mrc_width = allrop->mrc_opcount = WIDTH;		\
	/* cache scanline boundry masks */				\
	allrop->mrc_mask1 = left_mask = cg2_lmask((left));		\
	allrop->mrc_mask2 = right_mask = cg2_rmask((right));		\
	last_left = (Unsgn16 *)((Unsgn32)last_left & (Unsgn32)~0xF);	\
	if (WIDTH > 3) {						\
	  while (count--) {						\
	    dst = last_left;						\
	    last_left = (Unsgn16 *)((Unsgn32)last_left + ras_linebytes);\
	    /* prewrite 1st 16 pels w/left boundry mask enforced */	\
	    *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);		\
	    /* disable preread for middle of scanline */		\
	    cg->status.word ^= CG2_TOGGLE_SRC_LD;			\
	    /* clear boundry masks for middle of scanline */		\
	    allrop->mrc_mask1 = 0;					\
	    allrop->mrc_mask2 = 0;					\
	    /* fill middle of scanline (i.e. all but last short word) */\
	    for(width = WIDTH; --width;					\
			dst = (Unsgn16 *)((Unsgn32)dst + 16)) *dst = c;	\
	    /* set opcount to 0 which forces right mask on next write */\
	    allrop->mrc_opcount = 0;					\
	    /* prepare to mask last short word; reset left mask */	\
	    allrop->mrc_mask1 = left_mask;				\
	    allrop->mrc_mask2 = right_mask;				\
	    /* enable preread for right boundry and next left boundry */\
	    cg->status.word ^= CG2_TOGGLE_SRC_LD; 			\
	    /* write last 16 pixels with right boundry mask enabled */	\
	    *dst = c;							\
	  }								\
	} else {							\
	  while (count--) {						\
	    dst = last_left;						\
	    last_left = (Unsgn16 *)((Unsgn32)last_left + ras_linebytes);\
	    /* enter "no preread" block iff WIDTH > 0 */		\
	    if (WIDTH > 0) {						\
	      /* prewrite 1st 16 pels w/left boundry mask enforced */	\
	      *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);		\
	      if (WIDTH > 1) {						\
	        /* disable preread for middle of scanline */		\
	        cg->status.word ^= CG2_TOGGLE_SRC_LD;			\
	        /* clear boundry masks for middle of scanline */	\
	    	allrop->mrc_mask1 = 0;					\
	    	allrop->mrc_mask2 = 0;					\
	        /* fill middle of scanline (i.e. all but last short word) */\
	        switch (WIDTH) {					\
	          case  3: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);\
	          case  2: *dst = c; dst = (Unsgn16 *)((Unsgn32)dst + 16);\
	        }							\
	        /* set opcount to 0 which forces right mask on next write */\
	        allrop->mrc_opcount = 0;				\
	        /* prepare to mask last short word; reset left mask */	\
	        allrop->mrc_mask1 = left_mask;				\
	        allrop->mrc_mask2 = right_mask;				\
	        /* enable preread for right boundry and next left boundry */\
	        cg->status.word ^= CG2_TOGGLE_SRC_LD; 			\
	      }								\
	    }								\
	    /* write last 16 pixels with right boundry mask enabled */	\
	    *dst = c;							\
	  }								\
	}								\
    }

#endif	/* ROP_GENERIC */

/****
 *
 *	Copy_Rectangle(RAS,SOURCE,DLF,DRT,HEIGHT,SLB,DLB,LR_DIR)
 *
 *	Copy a rectangular raster region from one area of memory/cg2
 *	to another area of memory/cg2.
 *
 *	Macro parameter decyphering:
 *
 *	RAS == destination raster of copy data.
 *	SOURCE == pointer to source data region being copied.
 * 	DLF == pointer to left end of copy destination.
 * 	DRT == pointer to right end of copy destination.
 *	HEIGHT == # of scanlines in region to be copied.
 *	SLB == # of bytes per source scanline (read "source line bytes").
 *	DLB == # of bytes per dest. scanline (read destination line bytes").
 *	LR_DIR == left to right copying direction.
 *
 *	* Arbitrary copying directions are required for correct 
 *	handling of overlapping source and destination data areas
 *	(e.g. top to bottom, bottom to top, left to right, right to left).
 *
 *	Method:
 *
 *	Due to data access alignment restrictions of the sun4/SPARC
 *	and the performance advantages of accessing aligned data on
 *	the 68020, this copy macro attempts to operate on short word 
 *	aligned data whenever possible. Doing so allows us to minimize
 *	access to the source raster, which assumed to be in VME memory, 
 *	while taking advantage of the two adjacent pixel output 
 *	capability of the rop chips. Complications arrise, however, 
 *	when the source and/or destination data pointers are not short 
 *	word aligned. Two pointers, each of which may or may not be 
 *	properly aligned, give us four possible cases: source and 
 *	destination both aligned, source and destination both not 
 *	aligned, source aligned and destination not aligned and source
 *	not aligned and destination aligned. With a little manipulation 
 *	we can coerce the first two cases into one and the second two
 *	cases into one.
 *
 *	Cases 1 & 2: 
 *
 *	If the source and destination pointers are both short
 *	word aligned we begin copying pixel pairs from the source to 
 *	the destination. If the source and destination pointers are both
 *	not aligned then we simply prewrite one pixel and incement
 *	the source and destination pointers, effectively forcing short 
 *	word alignment.
 *
 *	Cases 2 & 3:
 *
 *	Here we have the cases where only one of the source or 
 *	destination pointers is not aligned. You will notice that 
 *	attempting to align one will unalign the other. Hence we
 *	favor aligning the destination as the SPARC requires access
 *	to the CG2/3 to always be short word aligned. We also want
 *	the two adjacent pixel output to happen as a word write and
 *	not two byte writes. Therefore, if the destination is aligned 
 *	and the source is not we read two individual bytes from the 
 *	source and construct a short word on the fly before writing 
 *	it to the aligned destination. If, on the other hand, the 
 *	source is aligned and the destination is not, we simply prewrite 
 *	one pixel and increment the source and destination pointers. 
 *	This alignes the destination and unaligns the source setting 
 *	us up for the forementioned situation.
 *
 *	Notes: 
 *
 *	This macro is optimized for copying between cg2 and memory
 *	rasters for either combination of source and destination.
 *
 *	Use of (Unsgn32) casts on pointers to facilitate pointer
 *	arithmetic may not be portable to systems where unsigned
 *	int and general pointer types are not of the same size.
 * 
 *	Local Variables:
 *
 *	src == Unsgn8 pointer to source raster data.
 *	nxtsrc == pointer to next scanline of source raster data.
 *	dst == Unsgn8 pointer to desination raster data.
 *	nxtdst == pointer to next scanline of destination raster data.
 *	w == FAST working copy of width.
 *	h == FAST working copy of HEIGHT.
 *	Width == # of pixels per scanline segment to copy.
 *	align == cache variabler for alignment status of src/dst data.
 *	cg == pointer to cg2 ropio address space and control registers.
 *	allprime == point to cg2 pseudo fifo priming register.
 * 
 ****/

#define	DUMMY	Width	

#define	Copy_Rectangle(RAS,SRC,DLF,DRT,HEIGHT,LR_DIR) 			\
 do {									\
	FAST Unsgn16	*src = (Unsgn16 *) (SRC);			\
	FAST Unsgn16	*nxtsrc = src; 					\
	FAST Unsgn16	*dst; 						\
 	FAST Unsgn16	*nxtdst;					\
	FAST Unsgn32	w;						\
	FAST Unsgn32	h = (HEIGHT);					\
	FAST Unsgn32	Width;						\
	     Unsgn32	width = ((Unsgn32)(DRT) - (Unsgn32)(DLF) + 1);	\
	FAST Unsgn32	align;						\
	Unsgn16 	*allprime = 					\
		&cg->ropcontrol[CG2_ALLROP].prime.ropregs.mrc_source1;	\
									\
	if (LR_DIR) {							\
	  dst = nxtdst = (Unsgn16 *) (DLF);				\
	  while (h--) {							\
	    Width = width;						\
	    align = (((Unsgn32)dst & 1) && ((Unsgn32)src & 1));		\
	    if (align || !(((Unsgn32)dst & 1) || ((Unsgn32)src & 1))) {	\
	      if (align) {						\
		--Width; 						\
	        *allprime = (Unsgn16) 					\
		  (*(Unsgn8 *)src << 8) | *((Unsgn8 *)src)++;		\
		*((Unsgn8 *)dst)++ = (Unsgn8) DUMMY;			\
	      } 							\
	      if (Width > 0) *allprime = *src++;			\
	      for (w = 2; w < Width; w += 2) *dst++ = *src++;		\
	      if (w == Width)	 					\
		*dst = (Unsgn16) DUMMY;					\
	      else if (Width > 0) 					\
		*(Unsgn8 *)dst = (Unsgn8) DUMMY;			\
	    } else { 							\
	      if ((align = ((Unsgn32)dst & 1))) {			\
		--Width; 						\
		*allprime = (Unsgn16)					\
		  (*(Unsgn8 *)src << 8) | *((Unsgn8 *)src)++;    	\
                *((Unsgn8 *)dst)++ = (Unsgn8) DUMMY;			\
              }								\
	      if (Width > 0) {						\
		*allprime = (Unsgn16) 					\
		  (*(Unsgn8 *)src << 8) | *(((Unsgn8 *)src)+1);		\
		  ++src;						\
	      }								\
	      for (w = 2; w < Width; w += 2, ++src) 			\
		*dst++ = (Unsgn16)(*(Unsgn8 *)src<<8)|*(((Unsgn8 *)src)+1);\
	      if (w == Width)	 					\
		*dst = (Unsgn16) DUMMY;					\
	      else if (Width > 0) 					\
		*(Unsgn8 *)dst = (Unsgn8) DUMMY;			\
	    } 								\
	    nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;	\
	    nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;	\
	  }								\
	} else { 							\
	  dst = nxtdst = (Unsgn16 *) (DRT);				\
	  while (h--) {							\
	    Width = width;						\
	    align = !(((Unsgn32)dst & 1) || ((Unsgn32)src & 1));	\
	    if (align || (((Unsgn32)dst & 1) && ((Unsgn32)src & 1))) {	\
	      if (align) {						\
		--Width;						\
	        *allprime = (Unsgn16) 					\
	   	(*(Unsgn8 *)src << 8) | *(Unsgn8 *)src;			\
		*(Unsgn8 *)dst = (Unsgn8) DUMMY;			\
		--dst;							\
		--src;							\
	      } else {							\
		--(Unsgn8 *)dst;					\
		--(Unsgn8 *)src;					\
	      }								\
	      if (Width > 0) *allprime = *src--;			\
	      for (w = 2; w < Width; w += 2) *dst-- = *src--;		\
	      if (w == Width) 						\
	        *dst = (Unsgn16) DUMMY;					\
	      else if (Width > 0) 					\
		*(((Unsgn8 *)dst)+1) = (Unsgn8) DUMMY;			\
	    } else {							\
	      if ((align = !((Unsgn32)dst & 1))) {			\
		--Width;						\
		*allprime = (Unsgn16) 					\
		*(Unsgn8 *)src | (*(Unsgn8 *)src << 8);			\
                *(Unsgn8 *)dst = (Unsgn8) DUMMY;                        \
		--(Unsgn8 *)src;					\
		--dst;							\
              } else --(Unsgn8 *)dst;					\
	        if (Width > 0) {					\
		  *allprime = (Unsgn16) 				\
		    (*(Unsgn8 *)src | (*(((Unsgn8 *)src)-1) << 8));	\
	          --src;						\
	        }							\
	        for (w = 2; w < Width; w += 2, --src)			\
		  *dst-- = (Unsgn16)					\
		    (*(Unsgn8 *)src | (*(((Unsgn8 *)src)-1) << 8));	\
	        if (w == Width)	 					\
		  *dst = (Unsgn16) DUMMY;				\
	        else if (Width > 0) 					\
		  *(((Unsgn8 *)dst)+1) = (Unsgn8) DUMMY;		\
	    } 								\
	    nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;	\
	    nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;	\
	  }								\
	}								\
    } while(0)

/****
 *
 *	This version of cg2 copy rectangle is optimized to copy when 
 *	the source and destination rasters both reside on the same cg2.
 *	It copies by operating in parallel word mode and moves 16 8-bit 
 *	pixels on each short word read-modify-write cycle.
 *
 *	Parameter decyphering:
 *
 *	RAS == destination raster of copy data.
 *	SOURCE == pointer to source data region being copied.
 * 	DLF == pointer to left end of copy destination.
 * 	DRT == pointer to right end of copy destination.
 *	HEIGHT == # of scanlines in region to be copied.
 *	LR_DIR == left to right copying direction.
 *	DLX == dest left boundry x coordinate.
 *	DRX == dest right boundry x coordinate.
 *	SX == src starting x coordinate.
 *
 *	* The extra params are needed to compute scanline boundry masks
 *	and shift alignment values. This is because the destination 
 *	left/right pointers have been stripped down to short word 
 *	aligned values and hence have lost the pixel offset within 
 *	the short word they point to. Each of these values logically
 *	AND'ed with 0xf gives the bit offset of the first source/dest
 *	pixel within the corresponding short word pointer.
 *
 *	Method: The basic concept is a simple memory rectangle to memory 
 *	rectangle copy where each 16 bit read-modify-write cycle copies 
 *	16 adjacent short word aligned pixels. Because of the scanline 
 *	boundry masks, non-short-word aligned scanlines will be copied 
 *	correctly if and only if the offset of the first source pixel 
 *	within the short word pointed to by the source pointer is the 
 *	same as the offset of the first destination pixel. That is, the 
 *	extra pixels of the source match exactly the number of pixels that 
 *	will be masked off because of the destination pixels offset within 
 *	its containing short word. This "offset" is called the "skew" in 
 *	rop chip terminology and will be called skew herein. The sticky 
 *	part comes in when the source skew is not the same as 
 *	the destination skew. The solution to this problem is to use the 
 *	rop chip shift register combined with fifo priming to force the 
 *	skews to match (see Rasterop chip Preliminary data sheet part 
 *	#16160 and the cg2 programmers reference manual). 
 *
 *	For example, suppose we are copying left to right top to bottom and 
 *	the destination skew is greater than the source skew. What this is 
 *	tells us is, the source has S>0 bits of garbage from bit 15 to bit 
 *	((15-S)+1). The destination, because of is skew from the nearest short 
 *	word boundry, tells us it needs D>0 bits of garbage in bits 15 through 
 *	((15-D)+1) because that's how many bits its skew will cause it to mask.
 *	Hence we must somehow add (D-S) bits of garbage to the source without 
 *	loosing significant data. In this case we do so by NOT priming the 
 *	source fifo so that we can add (D-S) of its garbage bits to the left 
 *	side of the first source datum. Setting the rop chip shift register
 *	to (0x100 | (D-S)) causes the 16 garbage bits in fifo source1 to
 *	be moved into fifo source2 and the datum word to source1 on the next
 *	ropio space write access. Then 16 contiguous bits are extracted 
 *	from the 32 bit combination of fifo source2 and source1 starting (D-S) 
 *	bits from the right end of the fifo (bit 0 of fifo source1). This
 *	has the effect of adding (D-S) garbage bits to the left end of the 
 *	source datum. The resulting 16 bits are extracted from the 8 fifo 
 *	registers and are written in parallel into the frame buffer. Because 
 *	we shifted right (D-S) pixels, (D-S) valid data bits from bit 0 to 
 *	bit ((D-S)-1) still remain in fifo source1 registers. Because of the 
 *	source1 to source2 data movement, however, the shift will pick these 
 *	bits up as the (D-S) high bits of the next 16 bits written. 
 *
 * 	The prime/shift manipulation of the source data is similar for 
 *	the other cases (i.e. source skew > dest skew and right to left 
 *	data copying) and can be learned from the macro below.
 *
 *	src == Unsgn8 pointer to source raster data.
 *	nxtsrc == pointer to next scanline of source raster data.
 *	dst == Unsgn8 pointer to desination raster data.
 *	nxtdst == pointer to next scanline of destination raster data.
 *	slb, dlb == source/destination line bytes per scanline.
 *	w == FAST working copy of width.
 *	h == FAST working copy of HEIGHT.
 *	Width == # of pixels per scanline segment to copy.
 *	cg == pointer to cg2 ropio address space and control registers.
 *	allrop == point to cg2 pseudo all rop register.
 *	allprime == point to cg2 pseudo fifo priming register.
 *	sskew, dskew == source & dest pixel skew values within
 *			their respective short word pointers.
 *
 ****/

#define	Copy_Rect_Fast(RAS,SRC,DLF,DRT,DLX,DRX,SX,HGT,LRDIR) 		\
   do {									\
	FAST Unsgn16	*src = (Unsgn16 *) (SRC), 			\
			*nxtsrc = src, 					\
			*dst, *nxtdst;					\
	FAST Unsgn32 	w,						\
			h = (HGT),					\
			Width = (Unsgn16 *)(DRT) - (Unsgn16 *)(DLF);	\
	Unsgn16		*allprime = 					\
		&cg->ropcontrol[CG2_ALLROP].prime.ropregs.mrc_source1;	\
	Unsgn32		sskew, dskew;					\
									\
	cg2_setropmode(cg,PWRWRD);					\
	allrop->mrc_width = allrop->mrc_opcount = Width;		\
	if (LRDIR) {							\
	  dst = nxtdst = (Unsgn16 *)(DLF);				\
	  dskew = (Unsgn32)(DLX) & 0xf;					\
	  sskew = (Unsgn32)(SX) & 0xf;					\
	  allrop->mrc_mask1 = 						\
	    cg2_lmask((DLX));						\
	  allrop->mrc_mask2 = 						\
	    cg2_rmask((DRX));						\
	  allrop->mrc_shift = 0x100;					\
	  if (dskew > sskew) {						\
	    allrop->mrc_shift |= (Unsgn16) (dskew - sskew);		\
	    ++Width;							\
	    while (h--) {						\
	      w = Width; 						\
	      while (w--) *dst++ = *src++;				\
	      nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;\
	      nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;\
	    }								\
	  } else {							\
	    if (dskew < sskew) 						\
	      allrop->mrc_shift |= (Unsgn16)(dskew + (16 - sskew));	\
	    while (h--) {						\
	      w = *src++; /* prime using w as dummy */			\
	      w = Width; 						\
	      while (w--) *dst++ = *src++;				\
	      *dst = *src;						\
	      nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;\
	      nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;\
	    }								\
	  }								\
	} else { 							\
	  dst = nxtdst = (Unsgn16 *)(DRT);				\
	  dskew = 0xf - ((Unsgn32)(DRX) & 0xf);				\
	  sskew = 0xf - ((Unsgn32)(SX)  & 0xf);				\
	  allrop->mrc_mask1 = cg2_rmask((DRX));				\
	  allrop->mrc_mask2 = cg2_lmask((DLX));				\
	  allrop->mrc_shift = 0;					\
	  if (dskew > sskew) {						\
	    allrop->mrc_shift |= (Unsgn16)(16 - (dskew - sskew));	\
	    ++Width;							\
	    while (h--) {						\
	      w = Width; 						\
	      while (w--) *dst-- = *src--;				\
	      nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;\
	      nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;\
	    }								\
	  } else {							\
	    if (dskew < sskew) 						\
	      allrop->mrc_shift |= (Unsgn16)(sskew - dskew);		\
	    while (h--) {						\
	      w = *src--; /* prime using w as dummy */			\
	      w = Width; 						\
	      while (w--) *dst-- = *src--;				\
	      *dst = *src;						\
	      nxtsrc = (Unsgn16 *)((Unsgn32)nxtsrc + slb); src = nxtsrc;\
	      nxtdst = (Unsgn16 *)((Unsgn32)nxtdst + dlb); dst = nxtdst;\
	    }								\
	  }								\
	}								\
    } while(0)

#endif	_RAS_ROP
