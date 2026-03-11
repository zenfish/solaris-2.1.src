#ident "@(#)rop_all.h	23.3 91/07/07 LIBSHAPES/INCLUDE/MEM SMI"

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
 * Title:       rop_all.h - shapes rop macro internal file.
 *
 * Prologue:    ROP and plane enable macros for direct pixel manipulation.
 */

#ifndef	_SH_ROP_ALL

#define Clear_Word(src,dst,wmask)					\
        *(dst) &= ~(wmask)
#define Nor_Word(src,dst,wmask)                                     	\
        *(dst) = (~((src) | *(dst)) & (wmask)) | (*(dst) & ~(wmask))
#define Erase_Word(src,dst,wmask)                                	\
        *(dst) &= ~((src) & (wmask))
#define Draw_Inverted_Word(src,dst,wmask)                           	\
        *(dst) = (~(src) & (wmask)) | (*(dst) & ~(wmask))
#define Erase_Reversed_Word(src,dst,wmask)                        	\
        *(dst) = ((src) & (*(dst) ^ (wmask))) | (~(wmask) & *(dst))
#define Invert_Word(src,dst,wmask)                                 	\
        *(dst) ^= (wmask)
#define Xor_Word(src,dst,wmask)                                  	\
        *(dst) ^= ((src) & (wmask))
#define Nand_Word(src,dst,wmask)                                    	\
	*(dst) = (*(dst) ^ (wmask)) | (~(src) & *(dst))
#define And_Word(src,dst,wmask)                                     	\
        *(dst) &= ((src) | ~(wmask))
#define Equivalent_Word(src,dst,wmask)                              	\
        *(dst) ^= (~(src) & (wmask))
#define No_Op_Word(src,dst,wmask)
        /* no operation: do nothing */
#define Paint_Inverted_Word(src,dst,wmask)                          	\
        *(dst) |= (~(src) & (wmask))
#define Draw_Word(src,dst,wmask)                                    	\
        *(dst) = (((src) & (wmask)) | (*(dst) & ~(wmask)))
#define Paint_Reversed_Word(src,dst,wmask)                          	\
        *(dst) = ((*(dst)^(wmask)) | ((src) & *(dst)))
#define Paint_Word(src,dst,wmask)                                   	\
        *(dst) |= ((src) & (wmask))
#define Set_All_Word_Bits(src,dst,wmask)                         	\
        *(dst) |= (wmask)
 
#define Clear_Word_Fast(src,dst)                                    	\
        *(dst) = 0
#define Nor_Word_Fast(src,dst)                                    	\
        *(dst) = ~((src) | *(dst))
#define Erase_Word_Fast(src,dst)                                	\
        *(dst) &= ~(src)
#define Draw_Inverted_Word_Fast(src,dst)                          	\
        *(dst) = ~(src)
#define Erase_Reversed_Word_Fast(src,dst)                           	\
        *(dst) = ((src) & ~(*(dst)))
#define Invert_Word_Fast(src,dst)                                   	\
        *(dst) = ~(*(dst))
#define Xor_Word_Fast(src,dst)                                  	\
        *(dst) ^= src
#define Nand_Word_Fast(src,dst)                                     	\
        *(dst) = ~((src) & (*(dst)))
#define And_Word_Fast(src,dst)                                      	\
        *(dst) &= (src)
#define Equivalent_Word_Fast(src,dst)                               	\
        *(dst) ^= ~(src)
#define No_Op_Word_Fast(src,dst)
        /* no operation: do nothing */
#define Paint_Inverted_Word_Fast(src,dst)                           	\
        *(dst) = (~(src) | *(dst))
#define Draw_Word_Fast(src,dst)                                     	\
        *(dst) = src
#define Paint_Reversed_Word_Fast(src,dst)                           	\
        *(dst) = ((src) | ~(*(dst)))
#define Paint_Word_Fast(src,dst)                                    	\
        *(dst) |= src
#define Set_All_Word_Bits_Fast(src,dst)                           	\
        *(dst) = -1

#ifdef	ROP_DRAW
#define Set_Word(src,dst,wmask,rop)					\
	Draw_Word(src,dst,wmask)
#define Set_Word_Fast(src,dst,rop)					\
        Draw_Word_Fast(src,dst)
#endif	/* ROP_DRAW */


#ifndef	BIT_PLANE	

/* 	8/32 bit frame buffer Set_Pixel (source, destination, plane mask, rop) 
 * 	operates on a pixel using the current CTX_ROP to blend.
 * 	Note that rops are sensitive to the raster plane enable mask. Hence 
 *	there are two copies of the macros, one for each degree of sensitivity.
 
 */

#define	Clear_Pixel(src,dst,bitmask)					\
	*(dst) = 0
#define	Nor_Pixel(src,dst,bitmask)					\
	*(dst) = ~((src) | *(dst))	 
#define Erase_Pixel(src,dst,bitmask)					\
	*(dst) &= ~(src)
#define	Draw_Inverted_Pixel(src,dst,bitmask)				\
	*(dst) = ~(src) 
#define Erase_Reversed_Pixel(src,dst,bitmask)                           \
	*(dst) = ((src) & ~(*(dst))) 
#define Invert_Pixel(src,dst,bitmask)                             	\
	*(dst) = ~(*(dst)) 
#define Xor_Pixel(src,dst,bitmask)					\
	*(dst) ^= src
#define Nand_Pixel(src,dst,bitmask)                             	\
	*(dst) = ~((src) & (*(dst))) 
#define And_Pixel(src,dst,bitmask)                             		\
	*(dst) &= (src) 
#define Equivalent_Pixel(src,dst,bitmask)                             	\
	*(dst) ^= ~(src) 
#define No_Op_Pixel(src,dst,bitmask)
	/* no operation: do nothing */
#define Paint_Inverted_Pixel(src,dst,bitmask)				\
	*(dst) = (~(src) | *(dst)) 
#define Draw_Pixel(src,dst,bitmask)					\
	*(dst) = src
#define Paint_Reversed_Pixel(src,dst,bitmask)				\
	*(dst) = ((src) | ~(*(dst))) 
#define Paint_Pixel(src,dst,bitmask)					\
	*(dst) |= src
#define Set_All_Pixel_Planes(src,dst,bitmask)				\
	*(dst) = -1 

#ifdef	ROP_DRAW
#define Set_Pixel(src,dst,bitmask,rop)					\
	Draw_Pixel(src,dst,bitmask)
#endif	/* ROP_DRAW */


#define	Clear_Masked_Pixel(src,dst,bitmask)				\
	*(dst) &= ~(bitmask)
#define	Nor_Masked_Pixel(src,dst,bitmask)				\
	*(dst) = (~((src) | *(dst)) & (bitmask)) | (*(dst) & ~(bitmask))
#define Erase_Masked_Pixel(src,dst,bitmask)				\
	*(dst) &= ~((src) & (bitmask))
#define	Draw_Inverted_Masked_Pixel(src,dst,bitmask)			\
	*(dst) = (~(src) & (bitmask)) | (*(dst) & ~(bitmask))
#define Erase_Reversed_Masked_Pixel(src,dst,bitmask)                  	\
	*(dst) = ((src) & (*(dst) ^ (bitmask))) | (~(bitmask) & *(dst))
#define Invert_Masked_Pixel(src,dst,bitmask)                            \
	*(dst) ^= (bitmask)
#define Xor_Masked_Pixel(src,dst,bitmask)				\
	*(dst) ^= ((src) & (bitmask))
#define Nand_Masked_Pixel(src,dst,bitmask)                             	\
	*(dst) = (*(dst) ^ (bitmask)) | (~(src) & *(dst))
#define And_Masked_Pixel(src,dst,bitmask)                             	\
	*(dst) &= ((src) | ~(bitmask))
#define Equivalent_Masked_Pixel(src,dst,bitmask)                   	\
	*(dst) ^= (~(src) & (bitmask))
#define No_Op_Masked_Pixel(src,dst,bitmask)
	/* no operation: do nothing */
#define Paint_Inverted_Masked_Pixel(src,dst,bitmask)			\
	*(dst) |= (~(src) & (bitmask))	
#define Draw_Masked_Pixel(src,dst,bitmask)				\
	*(dst) = (((src) & (bitmask)) | (*(dst) & ~(bitmask)))
#define Paint_Reversed_Masked_Pixel(src,dst,bitmask)			\
	*(dst) = ((*(dst)^(bitmask)) | ((src) & *(dst)))
#define Paint_Masked_Pixel(src,dst,bitmask)				\
	*(dst) |= ((src) & (bitmask))
#define Set_All_Masked_Pixel_Planes(src,dst,bitmask)			\
	*(dst) |= (bitmask)

#ifdef	ROP_DRAW
#define Set_Masked_Pixel(src,dst,bitmask,rop)				\
	Draw_Masked_Pixel(src,dst,bitmask)
#endif	/* ROP_DRAW */

#ifdef	ROP_GENERIC

#define	Set_Masked_Pixel(src,dst,bitmask,rop)				\
    {									\
	switch (rop) {							\
	  case CTX_ROP_CLEAR:						\
		Clear_Masked_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_NOR:						\
		Nor_Masked_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_ERASE:						\
		Erase_Masked_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_DRAW_INVERTED:					\
		Draw_Inverted_Masked_Pixel(src,dst,bitmask); break;	\
	  case CTX_ROP_ERASE_REVERSED:					\
		Erase_Reversed_Masked_Pixel(src,dst,bitmask); break;	\
	  case CTX_ROP_INVERT:						\
                Invert_Masked_Pixel(src,dst,bitmask); break;         	\
	  case CTX_ROP_XOR:						\
		Xor_Masked_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_NAND:						\
                Nand_Masked_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_AND:						\
                And_Masked_Pixel(src,dst,bitmask); break;           	\
	  case CTX_ROP_EQUIVALENT:					\
                Equivalent_Masked_Pixel(src,dst,bitmask); break;     	\
	  case CTX_ROP_NO_OP:						\
                No_Op_Masked_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_PAINT_INVERTED:					\
                Paint_Inverted_Masked_Pixel(src,dst,bitmask); break;  	\
	  case CTX_ROP_DRAW:						\
                Draw_Masked_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_PAINT_REVERSED:					\
                Paint_Reversed_Masked_Pixel(src,dst,bitmask); break; 	\
	  case CTX_ROP_PAINT:						\
                Paint_Masked_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_SET:						\
		Set_All_Masked_Pixel_Planes(src,dst,bitmask); break;	\
	  default:							\
     		break;							\
	}								\
    }

#endif	/* ROP_GENERIC */

#endif	/* BIT_PLANE */

#ifdef	BIT_PLANE

#define	Clear_Pixel(src,dst,bitmask)					\
	*(dst) &= ~(bitmask)
#define	Nor_Pixel(src,dst,bitmask)					\
	*(dst) = (~((src) | *(dst)) & (bitmask)) | (*(dst) & ~(bitmask))
#define Erase_Pixel(src,dst,bitmask)					\
	*(dst) &= ~((src) & (bitmask))
#define	Draw_Inverted_Pixel(src,dst,bitmask)				\
	*(dst) = (~(src) & (bitmask)) | (*(dst) & ~(bitmask))
#define Erase_Reversed_Pixel(src,dst,bitmask)                           \
	*(dst) = ((src) & (*(dst) ^ (bitmask))) | (~(bitmask) & *(dst))
#define Invert_Pixel(src,dst,bitmask)                             	\
	*(dst) ^= (bitmask)
#define Xor_Pixel(src,dst,bitmask)					\
	*(dst) ^= ((src) & (bitmask))
#define Nand_Pixel(src,dst,bitmask)                             	\
	*(dst) = (*(dst) ^ (bitmask)) | (~(src) & *(dst))
#define And_Pixel(src,dst,bitmask)                             		\
	*(dst) &= ((src) | ~(bitmask))
#define Equivalent_Pixel(src,dst,bitmask)                             	\
	*(dst) ^= (~(src) & (bitmask))
#define No_Op_Pixel(src,dst,bitmask)
	/* no operation: do nothing */
#define Paint_Inverted_Pixel(src,dst,bitmask)				\
	*(dst) |= (~(src) & (bitmask))	
#define Draw_Pixel(src,dst,bitmask)					\
	*(dst) = (((src) & (bitmask)) | (*(dst) & ~(bitmask)))
#define Paint_Reversed_Pixel(src,dst,bitmask)				\
	*(dst) = ((*(dst)^(bitmask)) | ((src) & *(dst)))
#define Paint_Pixel(src,dst,bitmask)					\
	*(dst) |= ((src) & (bitmask))
#define Set_All_Pixel_Planes(src,dst,bitmask)				\
	*(dst) |= (bitmask)

#ifdef	ROP_DRAW
#define Set_Pixel(src,dst,bitmask,rop)					\
	Draw_Pixel(src,dst,bitmask)
#endif	/* ROP_DRAW */


#endif	/* BIT_PLANE */


#ifdef	ROP_GENERIC

#define	Set_Word(src,dst,bitmask,rop)					\
    {									\
	switch (rop) {							\
	  case CTX_ROP_CLEAR:						\
		Clear_Word(src,dst,bitmask); break;			\
	  case CTX_ROP_NOR:						\
		Nor_Word(src,dst,bitmask); break;			\
	  case CTX_ROP_ERASE:						\
		Erase_Word(src,dst,bitmask); break;			\
	  case CTX_ROP_DRAW_INVERTED:					\
		Draw_Inverted_Word(src,dst,bitmask); break;		\
	  case CTX_ROP_ERASE_REVERSED:					\
		Erase_Reversed_Word(src,dst,bitmask); break;		\
	  case CTX_ROP_INVERT:						\
                Invert_Word(src,dst,bitmask); break;                	\
	  case CTX_ROP_XOR:						\
		Xor_Word(src,dst,bitmask); break;			\
	  case CTX_ROP_NAND:						\
                Nand_Word(src,dst,bitmask); break;                	\
	  case CTX_ROP_AND:						\
                And_Word(src,dst,bitmask); break;                	\
	  case CTX_ROP_EQUIVALENT:					\
                Equivalent_Word(src,dst,bitmask); break;             	\
	  case CTX_ROP_NO_OP:						\
                No_Op_Word(src,dst,bitmask); break;                	\
	  case CTX_ROP_PAINT_INVERTED:					\
                Paint_Inverted_Word(src,dst,bitmask); break;          	\
	  case CTX_ROP_DRAW:						\
                Draw_Word(src,dst,bitmask); break;          		\
	  case CTX_ROP_PAINT_REVERSED:					\
                Paint_Reversed_Word(src,dst,bitmask); break;          	\
	  case CTX_ROP_PAINT:						\
                Paint_Word(src,dst,bitmask); break;          		\
	  case CTX_ROP_SET:						\
		Set_All_Word_Bits(src,dst,bitmask); break;		\
	  default:							\
     		break;							\
	}								\
    }

#define	Set_Word_Fast(src,dst,rop)					\
    {									\
	switch (rop) {							\
	  case CTX_ROP_CLEAR:						\
		Clear_Word_Fast(src,dst); break;			\
	  case CTX_ROP_NOR:						\
		Nor_Word_Fast(src,dst); break;				\
	  case CTX_ROP_ERASE:						\
		Erase_Word_Fast(src,dst); break;			\
	  case CTX_ROP_DRAW_INVERTED:					\
		Draw_Inverted_Word_Fast(src,dst); break;		\
	  case CTX_ROP_ERASE_REVERSED:					\
		Erase_Reversed_Word_Fast(src,dst); break;		\
	  case CTX_ROP_INVERT:						\
                Invert_Word_Fast(src,dst); break;                	\
	  case CTX_ROP_XOR:						\
		Xor_Word_Fast(src,dst); break;				\
	  case CTX_ROP_NAND:						\
                Nand_Word_Fast(src,dst); break;                		\
	  case CTX_ROP_AND:						\
                And_Word_Fast(src,dst); break;                		\
	  case CTX_ROP_EQUIVALENT:					\
                Equivalent_Word_Fast(src,dst); break;             	\
	  case CTX_ROP_NO_OP:						\
                No_Op_Word_Fast(src,dst); break;                	\
	  case CTX_ROP_PAINT_INVERTED:					\
                Paint_Inverted_Word_Fast(src,dst); break;          	\
	  case CTX_ROP_DRAW:						\
                Draw_Word_Fast(src,dst); break;          		\
	  case CTX_ROP_PAINT_REVERSED:					\
                Paint_Reversed_Word_Fast(src,dst); break;          	\
	  case CTX_ROP_PAINT:						\
                Paint_Word_Fast(src,dst); break;          		\
	  case CTX_ROP_SET:						\
		Set_All_Word_Bits_Fast(src,dst); break;			\
	  default:							\
     		break;							\
	}								\
    }


#define	Set_Pixel(src,dst,bitmask,rop)					\
    {									\
	switch (rop) {							\
	  case CTX_ROP_CLEAR:						\
		Clear_Pixel(src,dst,bitmask); break;			\
	  case CTX_ROP_NOR:						\
		Nor_Pixel(src,dst,bitmask); break;			\
	  case CTX_ROP_ERASE:						\
		Erase_Pixel(src,dst,bitmask); break;			\
	  case CTX_ROP_DRAW_INVERTED:					\
		Draw_Inverted_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_ERASE_REVERSED:					\
		Erase_Reversed_Pixel(src,dst,bitmask); break;		\
	  case CTX_ROP_INVERT:						\
                Invert_Pixel(src,dst,bitmask); break;                	\
	  case CTX_ROP_XOR:						\
		Xor_Pixel(src,dst,bitmask); break;			\
	  case CTX_ROP_NAND:						\
                Nand_Pixel(src,dst,bitmask); break;                	\
	  case CTX_ROP_AND:						\
                And_Pixel(src,dst,bitmask); break;                	\
	  case CTX_ROP_EQUIVALENT:					\
                Equivalent_Pixel(src,dst,bitmask); break;             	\
	  case CTX_ROP_NO_OP:						\
                No_Op_Pixel(src,dst,bitmask); break;                	\
	  case CTX_ROP_PAINT_INVERTED:					\
                Paint_Inverted_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_DRAW:						\
                Draw_Pixel(src,dst,bitmask); break;          		\
	  case CTX_ROP_PAINT_REVERSED:					\
                Paint_Reversed_Pixel(src,dst,bitmask); break;          	\
	  case CTX_ROP_PAINT:						\
                Paint_Pixel(src,dst,bitmask); break;          		\
	  case CTX_ROP_SET:						\
		Set_All_Pixel_Planes(src,dst,bitmask); break;		\
	  default:							\
     		break;							\
	}								\
    }

#endif	/* ROP_GENERIC */

#define	_SH_ROP_ALL
#endif	/* _SH_ROP_ALL */
