#ident "@(#)ras.h	23.3 91/07/07 LIBSHAPES_DD_CG2 SMI"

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
 * macros for accessing and operating on the cg2/3/5.
 *
 */

#ifndef	_SH_RAS_CG2

/***
 * cg2 generic modifies the cg2 dispatch index to locate
 * generic rop rendering functions in dispatch table(s).
 ***/
#define	CG2_GENERIC	2

/***
 * CG2_TOGGLE_SRC_LD (cg2 toggle source load), when xor'ed with
 * CG2_Ctrl_Reg(ras)->status.word, toggles the bit that determines
 * when the cg2 source register(s) is loaded. When bit 5 of "word" is
 * cleared cg2 loads on a ropio address space read, when its set 
 * cg2 loads on a ropio address space write.
 ***/
#define	CG2_TOGGLE_SRC_LD (2<<3) 

/***
 *  Shapes raster op to cg2 op translation vectors, located in ras_cg2.c,
 *  translate shapes rops to cg2 data transfer modes and to cg2
 *  raster operations, respectively.
 ***/
extern	Unsgn8	sh_ROP_to_CG2_PIX_MODE[];
extern	Unsgn8	sh_ROP_to_CG2_FUNC[];

/*** 
 *  Compute address of cg2 ctrl registers relative to the staring of the
 *  raster as mapped into our virtual address space by sunfb_open().
 ***/
#define	CG2_Ctrl_Reg(cg_start) \
	((struct cg2fb *)((Sgn8 *)(cg_start) + sizeof(union byteplane)))

/***
 *  Set the cg2 raster op mode register pointed to by "cg" to "mode".
 ***/
#define	cg2_setropmode(cg,mode)	(cg)->status.reg.ropmode=(mode)

/***
 *  prime ropc's source 1 register.
 ***/
#define	cg2_primesrc1(cg,ropc,val)				\
	(cg)->ropcontrol[(ropc)].prime.ropregs.mrc_source1 =	\
	((val)|((val)<<8))

/***
 *  Initialize cg2 ctrl registers for setting single pixels or
 *  filling scanlines. The per plane mask (ppmask) must be set 
 *  first for proper priming of source registers. Two macros
 *  are provided because each primative (pixel or scanline) 
 *  requires a different amount of initialization.
 *
 *  Notes: 
 *
 *  - The "do{}while(0)" is a hack that prevents syntax errors 
 *    when these macros are used as a compound statement.
 *  - We assume that apply_cmap() is invoked after executing one of
 *    these macros so that the cg2 source register will be primed.
 ***/
#define	Init_CG2_for_Pixels(ras, attrs)					\
    do {								\
      FAST struct cg2fb  *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);		\
      FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
									\
      cg->ppmask.reg = (Unsgn8) ((attrs)->plane_enable & 255);		\
      cg2_setropmode(cg,sh_ROP_to_CG2_PIX_MODE[(Sgn32)(attrs)->rop]);	\
      cg2_setfunction(cg,CG2_ALLROP,sh_ROP_to_CG2_FUNC[(Sgn32)(attrs)->rop]);\
      cg2_setpattern(cg,CG2_ALLROP,0);					\
      cg2_primesrc1(cg,CG2_ALLROP,(attrs)->col);			\
      allrop->mrc_mask1 = allrop->mrc_mask2 = 				\
      allrop->mrc_width = allrop->mrc_opcount = 0;			\
      allrop->mrc_shift = 0x100;					\
    } while(0)

#define	Init_CG2_for_Scanlines(ras, attrs)				\
    do {								\
      FAST struct cg2fb  *cg = CG2_Ctrl_Reg((ras)->RAS_DATA);		\
      FAST struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;\
									\
      cg->ppmask.reg = (Unsgn8) ((attrs)->plane_enable & 255);		\
      cg2_setfunction(cg,CG2_ALLROP,sh_ROP_to_CG2_FUNC[(Sgn32)(attrs)->rop]);\
      cg2_setpattern(cg,CG2_ALLROP,0);					\
      cg2_primesrc1(cg,CG2_ALLROP,(attrs)->col);			\
      allrop->mrc_shift = 0x100;					\
    } while(0)

/***
 *  cg2_{l,r}mask macros compute the left and right scanline 
 *  boundry masks based on the left and right starting addresses.
 ***/
extern	Unsgn16		sh_cg2_lmask[], sh_cg2_rmask[];
#define	cg2_lmask(left)	  (sh_cg2_lmask[(Unsgn32)(left)&(Unsgn32)0xf])
#define	cg2_rmask(right)  (sh_cg2_rmask[(Unsgn32)(right)&(Unsgn32)0xf])

#define	_SH_RAS_CG2
#endif	/* _SH_RAS_CG2 */
