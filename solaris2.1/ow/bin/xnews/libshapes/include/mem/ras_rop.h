/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 * @(#)ras_rop.h 23.1 90/03/22 Copyright 1988 Sun Micro
 */

/*
 *	mem_ras_rop.h
 *
 *	This file contains macros that fill raster shape rectangles.
 */

#include "rop_all.h"


#ifndef	BIT_PLANE

#ifdef	i386

#ifndef	ROP_DRAW

/*
 * Mem_Fill_Raster_1(mrs)
 *
 *	    Fills 1 bit deep destination region.  Optimized for 1 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= pointer to final integer on dest scanline
 *		src_pxls	= source color
 */

#define Mem_Fill_Raster_1(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	*dst_lft,*dst_rht;					\
FAST	Unsgn32	src_pxls = (mrsp->fgnd_color) ? ~0 : 0;			\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
FAST	Unsgn32	lft_mask, rht_mask;					\
FAST	Unsgn32	recalc_dst_masks = mrsp->recalc_dst_masks;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);	\
	    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);	\
									\
	    if (recalc_dst_masks)					\
	    {								\
		--recalc_dst_masks;					\
	    	lft_mask = -((Unsgn8) mrsp->dst_lft_mask		\
			<< (((Unsgn32) mrsp->dst_lft_adr & 3L) << 3));	\
		rht_mask = (Unsgn32) mrsp->dst_rht_mask			\
			<< (((Unsgn32) mrsp->dst_rht_adr & 3L) << 3);	\
		rht_mask |= (rht_mask - 1);				\
	    }								\
	    if (dst_lft == dst_rht)					\
	    {								\
	        Set_Word(src_pxls,dst_lft,(lft_mask & rht_mask),mrsp->rop);\
	    }								\
	    else							\
	    {								\
	        Set_Word(src_pxls,dst_lft,lft_mask,mrsp->rop);		\
	        while (++dst_lft < dst_rht)				\
	        {							\
		    Set_Word_Fast(src_pxls,dst_lft,mrsp->rop);		\
	        }							\
	        Set_Word(src_pxls,dst_lft,rht_mask,mrsp->rop);		\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	    mrsp->dst_rht_adr += mrsp->dst_linebytes;			\
	}  								\
} 

#else	/* ROP_DRAW */

/*
 * Mem_Fill_Raster_1(mrs)
 *
 *	    Fills 1 bit deep destination region.  Optimized for 1 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= pointer to final integer on dest scanline
 */

#define	Mem_Fill_Raster_1(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	*dst_lft,*dst_save,*dst_rht;				\
FAST	Unsgn32	src_pxls = (mrsp->fgnd_color) ? ~0 : 0;			\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
FAST	Unsgn32	lft_mask, rht_mask;					\
FAST	Sgn32	count, save_count;					\
FAST	Unsgn32	dst_linebytes = mrsp->dst_linebytes;			\
									\
	if (dst_linebytes & 3)						\
	{								\
	    if (src_pxls)						\
	    {								\
		while (--n >= 0)					\
		{							\
		    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);\
		    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);\
		    count = ((Unsgn32)dst_rht - (Unsgn32)dst_lft) >> 2;	\
		    lft_mask = -((Unsgn8) mrsp->dst_lft_mask		\
			    << (((Unsgn32) mrsp->dst_lft_adr & 3L) << 3));\
		    rht_mask = (Unsgn32) mrsp->dst_rht_mask		\
			    << (((Unsgn32) mrsp->dst_rht_adr & 3L) << 3);\
		    rht_mask |= (rht_mask - 1);				\
		    if (!count)						\
		    {							\
			*dst_lft |= (lft_mask & rht_mask);		\
		    }							\
		    else						\
		    {							\
			*dst_lft++ |= lft_mask;				\
			while (--count)					\
			{						\
			    *dst_lft++ = src_pxls;			\
			}						\
			*dst_lft |= rht_mask;				\
		    }							\
		    mrsp->dst_lft_adr += mrsp->dst_linebytes;		\
		    mrsp->dst_rht_adr += mrsp->dst_linebytes;		\
		}  							\
	    }								\
	    else	/* !src_pxls */					\
	    {								\
		while (--n >= 0)					\
		{							\
		    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);\
		    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);\
		    count = ((Unsgn32)dst_rht - (Unsgn32)dst_lft) >> 2;	\
		    lft_mask = -((Unsgn8) mrsp->dst_lft_mask		\
			    << (((Unsgn32) mrsp->dst_lft_adr & 3L) << 3));\
		    rht_mask = (Unsgn32) mrsp->dst_rht_mask		\
			    << (((Unsgn32) mrsp->dst_rht_adr & 3L) << 3);\
		    rht_mask |= (rht_mask - 1);				\
		    if (!count)						\
		    {							\
			*dst_lft &= ~(lft_mask & rht_mask);		\
		    }							\
		    else						\
		    {							\
			*dst_lft++ &= ~lft_mask;			\
			while (--count)					\
			{						\
			    *dst_lft++ = src_pxls;			\
			}						\
			*dst_lft &= ~rht_mask;				\
		    }							\
		    mrsp->dst_lft_adr += mrsp->dst_linebytes;		\
		    mrsp->dst_rht_adr += mrsp->dst_linebytes;		\
		}  							\
	    }								\
	}								\
	else	/* linebytes is divisible by 4 */			\
	{								\
	    dst_linebytes >>= 2;					\
	    dst_lft=dst_save=(Unsgn32 *)((Unsgn32) mrsp->dst_lft_adr & ~3L);\
	    count = save_count = ((Unsgn32) mrsp->dst_rht_adr >> 2)	\
				    - ((Unsgn32) dst_lft >> 2);		\
	    lft_mask = -((Unsgn8) mrsp->dst_lft_mask			\
			    << (((Unsgn32) mrsp->dst_lft_adr & 3L) << 3));\
	    rht_mask = (Unsgn32) mrsp->dst_rht_mask			\
			    << (((Unsgn32) mrsp->dst_rht_adr & 3L) << 3);\
	    rht_mask |= (rht_mask - 1);					\
	    if (src_pxls)						\
	    {								\
		if (!count)						\
		{							\
		    lft_mask &= rht_mask;				\
		    while (--n >= 0)					\
		    {							\
			*dst_lft |= lft_mask;				\
			dst_lft=(Unsgn32 *)(Unsgn32) dst_lft + dst_linebytes;\
		    }							\
		}							\
		else							\
		{							\
		    while (--n >= 0)					\
		    {							\
			*dst_lft++ |= lft_mask;				\
			while (--count)	*dst_lft++ = src_pxls;		\
			*dst_lft |= rht_mask;				\
			dst_lft = dst_save = (Unsgn32 *)		\
				(Unsgn32) dst_save + dst_linebytes;	\
			count = save_count;				\
		    }							\
		}  							\
	    }								\
	    else	/* !src_pxls */					\
	    {								\
		if (!count)						\
		{							\
		    lft_mask = ~(lft_mask & rht_mask);			\
		    while (--n >= 0)					\
		    {							\
			*dst_lft &= lft_mask;				\
			dst_lft=(Unsgn32 *)(Unsgn32)dst_lft + dst_linebytes;\
		    }							\
		}							\
		else							\
		{							\
		    lft_mask = ~lft_mask;				\
		    rht_mask = ~rht_mask;				\
		    while (--n >= 0)					\
		    {							\
			*dst_lft++ &= lft_mask;				\
			while (--count)	*dst_lft++ = src_pxls;		\
			*dst_lft &= rht_mask;				\
			dst_lft = dst_save = (Unsgn32 *)		\
				(Unsgn32) dst_save + dst_linebytes;	\
			count = save_count;				\
		    }							\
		}  							\
	    }								\
	}								\
}

#endif	/* ROP_DRAW */

#else	/* i386 */

#ifndef	ROP_DRAW

/*
 * Mem_Fill_Raster_1(mrs)
 *
 *	    Fills 1 bit deep destination region.  Optimized for 1 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= pointer to final integer on dest scanline
 *		src_pxls	= source color
 */

#define Mem_Fill_Raster_1(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	*dst_lft,*dst_rht;					\
FAST	Unsgn32	src_pxls = (mrsp->fgnd_color) ? ~0 : 0;			\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
FAST	Unsgn32	lft_mask, rht_mask;					\
FAST	Unsgn32	recalc_dst_masks = mrsp->recalc_dst_masks;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);	\
	    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);	\
									\
	    if (recalc_dst_masks)					\
	    {								\
		--recalc_dst_masks;					\
	    	lft_mask = (Unsgn8) mrsp->dst_lft_mask			\
			<< ((3 - ((Unsgn32) mrsp->dst_lft_adr & 3L)) << 3);\
		lft_mask |= (lft_mask - 1);				\
		rht_mask = -((Unsgn32) mrsp->dst_rht_mask		\
			<< ((3 - ((Unsgn32) mrsp->dst_rht_adr & 3L)) << 3));\
	    }								\
	    if (dst_lft == dst_rht)					\
	    {								\
	        Set_Word(src_pxls,dst_lft,(lft_mask & rht_mask),mrsp->rop);\
	    }								\
	    else							\
	    {								\
	        Set_Word(src_pxls,dst_lft,lft_mask,mrsp->rop);		\
	        while (++dst_lft < dst_rht)				\
	        {							\
		    Set_Word_Fast(src_pxls,dst_lft,mrsp->rop);		\
	        }							\
	        Set_Word(src_pxls,dst_lft,rht_mask,mrsp->rop);		\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	    mrsp->dst_rht_adr += mrsp->dst_linebytes;			\
	}  								\
} 

#else	/* ROP_DRAW */

/*
 * Mem_Fill_Raster_1(mrs)
 *
 *	    Fills 1 bit deep destination region.  Optimized for 1 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= pointer to final integer on dest scanline
 */

#define	Mem_Fill_Raster_1(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	*dst_lft,*dst_save,*dst_rht;				\
FAST	Unsgn32	src_pxls = (mrsp->fgnd_color) ? ~0 : 0;			\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
FAST	Unsgn32	lft_mask, rht_mask;					\
FAST	Sgn32	count, save_count;					\
FAST	Unsgn32	dst_linebytes = mrsp->dst_linebytes;			\
									\
	if (dst_linebytes & 3)						\
	{								\
	    if (src_pxls)						\
	    {								\
		while (--n >= 0)					\
		{							\
		    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);\
		    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);\
		    count = ((Unsgn32)dst_rht - (Unsgn32)dst_lft) >> 2;	\
		    lft_mask = (Unsgn8) mrsp->dst_lft_mask		\
			    << ((3-((Unsgn32)mrsp->dst_lft_adr&3L)) << 3);\
		    lft_mask |= (lft_mask - 1);				\
		    rht_mask = -((Unsgn32) mrsp->dst_rht_mask		\
			    << ((3-((Unsgn32)mrsp->dst_rht_adr&3L)) << 3));\
		    if (!count)						\
		    {							\
			*dst_lft |= (lft_mask & rht_mask);		\
		    }							\
		    else						\
		    {							\
			*dst_lft++ |= lft_mask;				\
			while (--count)					\
			{						\
			    *dst_lft++ = src_pxls;			\
			}						\
			*dst_lft |= rht_mask;				\
		    }							\
		    mrsp->dst_lft_adr += mrsp->dst_linebytes;		\
		    mrsp->dst_rht_adr += mrsp->dst_linebytes;		\
		}  							\
	    }								\
	    else	/* !src_pxls */					\
	    {								\
		while (--n >= 0)					\
		{							\
		    dst_lft = (Unsgn32 *) ((Unsgn32) mrsp->dst_lft_adr & ~3L);\
		    dst_rht = (Unsgn32 *) ((Unsgn32) mrsp->dst_rht_adr & ~3L);\
		    count = ((Unsgn32)dst_rht - (Unsgn32)dst_lft) >> 2;	\
		    lft_mask = (Unsgn8) mrsp->dst_lft_mask		\
			    << ((3 - ((Unsgn32) mrsp->dst_lft_adr & 3L)) << 3);\
		    lft_mask |= (lft_mask - 1);				\
		    rht_mask = -((Unsgn32) mrsp->dst_rht_mask		\
			    << ((3-((Unsgn32)mrsp->dst_rht_adr&3L))<<3));\
		    if (!count)						\
		    {							\
			*dst_lft &= ~(lft_mask & rht_mask);		\
		    }							\
		    else						\
		    {							\
			*dst_lft++ &= ~lft_mask;			\
			while (--count)					\
			{						\
			    *dst_lft++ = src_pxls;			\
			}						\
			*dst_lft &= ~rht_mask;				\
		    }							\
		    mrsp->dst_lft_adr += mrsp->dst_linebytes;		\
		    mrsp->dst_rht_adr += mrsp->dst_linebytes;		\
		}  							\
	    }								\
	}								\
	else	/* linebytes is divisible by 4 */			\
	{								\
	    dst_linebytes >>= 2;					\
	    dst_lft = dst_save = (Unsgn32 *)((Unsgn32)mrsp->dst_lft_adr&~3L);\
	    count = save_count = ((Unsgn32) mrsp->dst_rht_adr >> 2)	\
				    - ((Unsgn32) dst_lft >> 2);		\
	    lft_mask = (Unsgn8) mrsp->dst_lft_mask			\
		    << ((3 - ((Unsgn32) mrsp->dst_lft_adr & 3L)) << 3);	\
	    lft_mask |= (lft_mask - 1);					\
	    rht_mask = -((Unsgn32) mrsp->dst_rht_mask			\
		    << ((3 - ((Unsgn32) mrsp->dst_rht_adr & 3L)) << 3));\
	    if (src_pxls)						\
	    {								\
		if (!count)						\
		{							\
		    lft_mask &= rht_mask;				\
		    while (--n >= 0)					\
		    {							\
			*dst_lft |= lft_mask;				\
			dst_lft = (Unsgn32 *)(Unsgn32)dst_lft+dst_linebytes;\
		    }							\
		}							\
		else							\
		{							\
		    while (--n >= 0)					\
		    {							\
			*dst_lft++ |= lft_mask;				\
			while (--count)	*dst_lft++ = src_pxls;		\
			*dst_lft |= rht_mask;				\
			dst_lft = dst_save = (Unsgn32 *)		\
				(Unsgn32) dst_save + dst_linebytes;	\
			count = save_count;				\
		    }							\
		}  							\
	    }								\
	    else	/* !src_pxls */					\
	    {								\
		if (!count)						\
		{							\
		    lft_mask = ~(lft_mask & rht_mask);			\
		    while (--n >= 0)					\
		    {							\
			*dst_lft &= lft_mask;				\
			dst_lft = (Unsgn32 *)(Unsgn32)dst_lft+dst_linebytes;\
		    }							\
		}							\
		else							\
		{							\
		    lft_mask = ~lft_mask;				\
		    rht_mask = ~rht_mask;				\
		    while (--n >= 0)					\
		    {							\
			*dst_lft++ &= lft_mask;				\
			while (--count)	*dst_lft++ = src_pxls;		\
			*dst_lft &= rht_mask;				\
			dst_lft = dst_save = (Unsgn32 *)		\
				(Unsgn32) dst_save + dst_linebytes;	\
			count = save_count;				\
		    }							\
		}  							\
	    }								\
	}								\
}

#endif	/* ROP_DRAW */

#endif	/* i386 */


/*
 * Mem_Fill_Raster_8(mrs)
 *
 *	    Fills 8 bit deep destination region.  Optimized for 8 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft_adr	= current destination address pointer 
 *		dst_count	= destination pixel count
 *		fg_clr		= source color
 */
#if defined i386 && defined ROP_DRAW && !defined BIT_PLANE
#define Mem_Fill_Raster_8(mrs)                                          \
/*      --needs--               */                                      \
{                                                                       \
FAST    SH_MEM_RAS_SETUP *mrsp = &mrs;                                  \
        Unsgn32   mask;							\
FAST    Unsgn8  *dst_rht_adr;                                           \
FAST    Unsgn8  *dst_lft_adr;                                           \
FAST    Unsgn32   fg_clr = mrsp->fgnd_color;				\
FAST    Sgn16   n = mrsp->dst_last_y - mrsp->dst_frst_y;                \
                                                                        \
        while (--n >= 0)                                                \
          {                                                             \
            dst_lft_adr = (Unsgn8 *) mrsp->dst_lft_adr;                 \
            dst_rht_adr = dst_lft_adr + mrsp->dst_width;                \
                                                                        \
            Fill_Scanline_i386_8_stos(dst_lft_adr,dst_rht_adr,fg_clr);  \
                                                                        \
            mrsp->dst_lft_adr += mrsp->dst_linebytes;                   \
        }                                                               \
}

#else	/* defined i386 && defined ROP_DRAW && !defined BIT_PLANE */

#define Mem_Fill_Raster_8(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
	Unsgn32	mask;							\
FAST	Sgn32	dst_count;						\
FAST	Unsgn8	*dst_lft_adr;						\
FAST	Unsgn32	fg_clr = mrsp->fgnd_color;				\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft_adr = (Unsgn8 *) mrsp->dst_lft_adr;			\
	    dst_count = mrsp->dst_width;				\
									\
	    while (((Unsgn32)dst_lft_adr & 3L) && (dst_count > 0))	\
	    {								\
	        Set_Pixel((Unsgn8)fg_clr,dst_lft_adr,(Unsgn8)mask,mrsp->rop);\
	        dst_lft_adr++;						\
		--dst_count;						\
	    }								\
	    while (dst_count > 3)					\
	    {								\
	        Set_Pixel(fg_clr,((Unsgn32 *)dst_lft_adr),mask,mrsp->rop);\
	        dst_lft_adr = (Unsgn8 *) ((Unsgn32) dst_lft_adr + 4);	\
		dst_count -= 4;						\
	    }								\
	    while (--dst_count >= 0)					\
	    {								\
	        Set_Pixel((Unsgn8)fg_clr,dst_lft_adr,(Unsgn8)mask,mrsp->rop);\
	        dst_lft_adr++;						\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	}      								\
}

#endif	/* defined i386 && defined ROP_DRAW && !defined BIT_PLANE */

/*
 * Mem_Fill_Raster_32(mrs)
 *
 *	    Fills 32 bit deep destination region.  Always fills from
 *	left to right.
 *
 *	Local variable definitions
 *		dst_lft_adr	= current destination address pointer 
 *		dst_count	= destination pixel count
 *		fg_clr		= source color
 */
#define Mem_Fill_Raster_32(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
	Unsgn32	mask;							\
FAST	Sgn32	dst_count;						\
FAST	Unsgn32	*dst_lft_adr;						\
FAST	Unsgn32	fg_clr = mrsp->fgnd_color;				\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft_adr = (Unsgn32 *) mrsp->dst_lft_adr;		\
									\
	    while (--dst_count >= 0)					\
	    {								\
		Set_Pixel(fg_clr,dst_lft_adr,mask,mrsp->rop);		\
		dst_lft_adr++;						\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	}      								\
}


#else	/* BIT_PLANE */


/*
 * Mem_Fill_Raster_1(mrs)
 *
 *	    Stub out this routine for BIT_PLANE case
 */

#define Mem_Fill_Raster_1(mrs)						\



/*
 * Mem_Fill_Raster_8(mrs)
 *
 *	    Fills 8 bit deep destination region.  Optimized for 8 bit deep
 *	pixels.  Always fills from left to right.  This routine operates on
 *	32 bits of the destination simultaneously and assures proper
 *	allignment for allignment sensitive architectures.
 *
 *	Local variable definitions
 *		dst_lft_adr	= current destination address pointer 
 *		dst_count	= destination pixel count
 *		fg_clr		= source color
 */
#define Mem_Fill_Raster_8(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	mask = mrsp->plane_mask;				\
FAST	Sgn32	dst_count;						\
FAST	Unsgn8	*dst_lft_adr;						\
FAST	Unsgn32	fg_clr = mrsp->fgnd_color;				\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft_adr = (Unsgn8 *) mrsp->dst_lft_adr;			\
	    dst_count = mrsp->dst_width;				\
									\
	    while (((Unsgn32)dst_lft_adr & 3L) && (dst_count > 0))	\
	    {								\
	        Set_Pixel((Unsgn8)fg_clr,dst_lft_adr,(Unsgn8)mask,mrsp->rop);\
	        dst_lft_adr++;						\
		--dst_count;						\
	    }								\
	    while (dst_count > 3)					\
	    {								\
	        Set_Pixel(fg_clr,((Unsgn32 *)dst_lft_adr),mask,mrsp->rop);\
	        dst_lft_adr = (Unsgn8 *) ((Unsgn32) dst_lft_adr + 4);	\
		dst_count -= 4;						\
	    }								\
	    while (--dst_count >= 0)					\
	    {								\
	        Set_Pixel((Unsgn8)fg_clr,dst_lft_adr,(Unsgn8)mask,mrsp->rop);\
	        dst_lft_adr++;						\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	}      								\
}


/*
 * Mem_Fill_Raster_32(mrs)
 *
 *	    Fills 32 bit deep destination region.  Always fills from
 *	left to right.
 *
 *	Local variable definitions
 *		dst_lft_adr	= current destination address pointer 
 *		dst_count	= destination pixel count
 *		fg_clr		= source color
 */
#define Mem_Fill_Raster_32(mrs)						\
/*	--needs--		*/					\
{									\
FAST	SH_MEM_RAS_SETUP *mrsp = &mrs;					\
FAST	Unsgn32	mask = mrsp->plane_mask;				\
FAST	Sgn32	dst_count;						\
FAST	Unsgn32	*dst_lft_adr;						\
FAST	Unsgn32	fg_clr = mrsp->fgnd_color;				\
FAST	Sgn16	n = mrsp->dst_last_y - mrsp->dst_frst_y;		\
									\
	while (--n >= 0)						\
	{								\
	    dst_lft_adr = (Unsgn32 *) mrsp->dst_lft_adr;		\
									\
	    while (--dst_count >= 0)					\
	    {								\
		Set_Pixel(fg_clr,dst_lft_adr,mask,mrsp->rop);		\
		dst_lft_adr++;						\
	    }								\
	    mrsp->dst_lft_adr += mrsp->dst_linebytes;			\
	}      								\
}

#endif	/* BIT_PLANE */
