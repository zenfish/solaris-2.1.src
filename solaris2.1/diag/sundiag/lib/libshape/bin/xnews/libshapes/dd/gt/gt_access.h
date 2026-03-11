#ident "@(#)gt_access.h 1.5 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GT_ACCESS_H
#define _LIBSHAPES_DD_GT_GT_ACCESS_H

/****
 * Macros for accessing the DLX device.
 *	There are two versions
 *  	    1. For the Hawk device
 *	    2. For the Hawk simulator - (assumes pointers given are relative to
 *		a gt device mapped at 0 - see GT_CTRL_REGS()))
 ****/

#ifndef GT_SIM

/* Macros to access real gt device  */

/* Frame buffer access	*/

#define GT_FB_RD_32(addr)	(*((Unsgn32 *)addr))
#define GT_FB_ST_32(addr, val)	(*((Unsgn32 *)addr) = val)
#define GT_FB_RD_16(addr)	(*((Unsgn16 *)addr))
#define GT_FB_ST_16(addr, val)	(*((Unsgn16 *)addr) = val)
#define GT_FB_RD_8(addr)	(*((Unsgn8 *)addr))
#define GT_FB_ST_8(addr, val)	(*((Unsgn8 *)addr) = val)

/* Control Register access	*/
#define GT_RP_RD(gtreg)		(gtreg)
#define GT_RP_ST(gtreg, val)		(gtreg = val)
#define GT_FBI_GO_RD(gtreg)    	(gtreg)
#define GT_FBI_GO_ST(gtreg, val)	(gtreg = val)
#define GT_FBI_RD(gtreg)       	(gtreg)
#define GT_FBI_ST(gtreg, val)  	(gtreg = val)


#else	/* GT_SIM */

/*  Macros to access the Hawk simulator
 *
 * The simulator uses Physical addressses of the Hawk device
 * The gt driver presents us a different view. It maps in only those sections
 * that we need. The Dlx_device struct represents the view that the driver
 * presents 
 * The following constants are used to convert from structure offsets
 * to Physical Addresses for the simulator
 */

/*
 * The following are offsets which when added to the value of a
 * virtual pointer yield the physical address of an object on the gt device
 */
#define	PHYSICAL(off)		(HKFB_CTRL_HOST_ADDR_SPACE + off)

#define GT_SIM_FB_RAS_START ((Unsgn8 *)GT_FB_VOFFSET)
#define GT_SIM_FB_BACCESS_RAS_START ((Unsgn8 *)GT_FB_BACCESS_VOFFSET)

#define GT_FB_SIM_OFF 	(PHYSICAL(FB_OF) - GT_FB_VOFFSET)
#define GT_RP_SIM_OFF	(PHYSICAL(RP_HOST_CTRL_OF)- GT_RP_HOST_VOFFSET)
#define GT_FBI_GO_SIM_OFF (PHYSICAL(FBI_PFGO_OF) - GT_FBI_PFGO_VOFFSET)
#define GT_FBI_SIM_OFF	(PHYSICAL(FBI_REG_OF) - GT_FBI_REG_VOFFSET)

/* This macro computes the physical address of a word in the frame buffer
 * from a virtual pointer
 * NOTE: Assumes that Dlx_device structure pointer is equal to 0
 */
#define GT_SIM_OFF(addr,off) ((int)addr + off)

/* Macros to access the frame buffer */

/* In following macros we use depth code 1=8bit 3=32bit */
#define GT_FB_RD_VAR_DEPTH(addr,depth) ((depth)==3 ?	\
			GT_FB_RD_32(addr) : GT_FB_RD_8(addr))
#define GT_FB_ST_VAR_DEPTH(addr,val,depth) ( (depth)==3 ? 	\
			write_pbm(GT_SIM_OFF(addr, GT_FB_SIM_OFF),val) :  \
			write_pbm_8(GT_SIM_OFF(addr, GT_FB_SIM_OFF),val) )

#define GT_FB_RD_32(addr)	GT_RD(GT_SIM_OFF(addr, GT_FB_SIM_OFF))
#define GT_FB_ST_32(addr, val) GT_ST(GT_SIM_OFF(addr, GT_FB_SIM_OFF), val)
#define GT_FB_RD_16(addr)	GT_RD_16(GT_SIM_OFF(addr, GT_FB_SIM_OFF))
#define GT_FB_ST_16(addr, val) GT_ST_16(GT_SIM_OFF(addr, GT_FB_SIM_OFF),val)
#define GT_FB_RD_8(addr)	GT_RD_8(GT_SIM_OFF(addr, GT_FB_SIM_OFF))
#define GT_FB_ST_8(addr, val) 	GT_ST_8(GT_SIM_OFF(addr, GT_FB_SIM_OFF), val)

/* Macro to compute the simulator address of a register
 * Find offset in structure add the offset from above
 * NOTE: Assumes that the virtual address of the Dlx_device structure passed
 * to the macros is 0						
 */
#define GT_SIM_ADDR(field, off) ((int)(&field) + (off))

#define GT_RD(addr)       	read_pbm(addr)
#define GT_ST(addr, val)  	gt_store_32(addr, (Unsgn32) (val))

#define GT_RD_16(addr)       	read_pbm_16(addr)
#define GT_ST_16(addr, val)  	gt_store_16(addr, (Unsgn16) (val))

#define GT_RD_8(addr)       	read_pbm_8(addr)
#define GT_ST_8(addr, val)	gt_store_8(addr, (Unsgn8) (val))

#define GT_RP_RD(gtreg)      GT_RD(GT_SIM_ADDR(gtreg, GT_RP_SIM_OFF))
#define GT_RP_ST(gtreg, val) GT_ST(GT_SIM_ADDR(gtreg, GT_RP_SIM_OFF),val)

#define GT_FBI_GO_RD(gtreg)  GT_RD(GT_SIM_ADDR(gtreg), GT_FBI_GO_SIM_OFF)
#define GT_FBI_GO_ST(gtreg, val) GT_ST(GT_SIM_ADDR(gtreg,	\
					GT_FBI_GO_SIM_OFF),val)

#define GT_FBI_RD(gtreg)      GT_RD(GT_SIM_ADDR(gtreg, GT_FBI_SIM_OFF))
#define GT_FBI_ST(gtreg, val) GT_ST(GT_SIM_ADDR(gtreg, GT_FBI_SIM_OFF), \
									val)

#ifndef GT_DEBUG_SIM
#define gt_store_32(a,d) write_pbm(a,d)
#define gt_store_16(a,d) write_pbm_16(a,d)
#define gt_store_8(a,d)  write_pbm_8(a,d)
#else
extern void gt_store_32();
extern void gt_store_16();
extern void gt_store_8();
extern int gt_flush;
#endif

extern void write_pbm();
extern void write_pbm_16();
extern void write_pbm_8();
extern int read_pbm(); 
extern int read_pbm_16();
extern int read_pbm_8();

#endif	/* GT_SIM	 */

#endif  /* _LIBSHAPES_DD_GT_GT_ACCESS_H */
