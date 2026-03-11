#ident "@(#)hk_fb_regs.h 1.5 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _HK_FB_REGS_
#define _HK_FB_REGS_

/*
 * This file is temporarily in the Shapes source hierarchy
 * it is a new system file which has not been released yet
 */

/*
 ****************************************************************
 *
 * hk_fb_regs.h
 *
 *	Definitions for Frame Buffer registers located in the Pixel
 *	Formatter and the Pixel Processor chips.
 *
 * NOTE: All names start with HK and the section they reference.
 *	 All register names are abbreviations using the first letters
 *	 of the words making up the register names.  When adding names,
 *	 please follow these guidelines.
 *
 *  6-Jul-89 Scott R. Nelson	Initial version.
 *  7-Jul-89 Scott R. Nelson	Added the rest of the addresses.
 * 11-Jul-89 Scott R. Nelson	Changed blend constants.
 * 11-Jul-89 Kevin C. Rushforth	Commented out variable declarations --
 *				They don't belong in this file.
 * 12-Jul-89 Scott R. Nelson	Totally remove the variables.
 *				Update addresses to more closely match hardware.
 * 19-Jul-89 Scott R. Nelson	Add X, Y offsets for byte and mono modes.
 * 26-Jul-89 Scott R. Nelson	Changes requested from the code review.
 * 22-Aug-89 Kevin C. Rushforth	Added PBM semaphores.
 * 27-Sep-89 Scott R. Nelson	Added block move/fill and WID clipping.
 * 23-Oct-89 Scott R. Nelson	"Temporary" test file with new addresses.
 * 18-Nov-89 Scott R. Nelson	Straighten up the address space.
 * 22-Dec-89 Scott R. Nelson	Addresses updated to match Hawk Address
 *				Maps Rev. 0.7 (25-Nov-89).
 * 16-Feb-90 Ranjit Oberoi	Add light pen related addresses.
 * 12-Mar-90 Scott R. Nelson	Add rendering pipe addresses.
 * 20-Apr-90 Scott R. Nelson	Adjustments to CLUT, BS and 12-bit mode.
 * 16-Jul-90 Ranjit Oberoi	Defined bit positions in SU, EW and
 *				SI Control and Status registers.
 * 20-Aug-90 Kevin C. Rushforth	Changed addresses/bits for WLUT/CLUT shadow
 * 20-Aug-90 Scott R. Nelson	Added FBO addresses to keep diagnostics happy.
 * 18-Sep-90 Scott R. Nelson	Added constants for plane group shift on
 *				block copy and fill commands.
 * 25-Oct-90 Kevin C. Rushforth	Updated blend program timing values.
 *
 ****************************************************************
 */



/*
 ****************************************************************
 *
 * All addresses defined in this file have the bits in the position
 * they would occupy if they were on the pixel bus (byte address).
 * FB control space addresses will need some high-order bits ORed in.
 *
 * Addresses for the Moonshine+ bus have a different set of high-order
 * bits that must be ORed in.
 *
 * Addresses for the local bus are word addresses, so must be shifted
 * down by two bits and don't have the extra high-order bits.
 *
 * Addresses sent into the Rendering Pipeline by the Front End processor
 * are also shifted down two bits to squeeze them into a limited number
 * of bits.  These addresses are shifted back up by the Span Interpolator.
 *
 ****************************************************************
 */



/* Constants for working with the frame buffer data */

/* Local bus to pixel bus shift */
#define HKPBM_LB_TO_PB_SHIFT	2	/* Shift down by 2 from local bus */

/* Rendering Pipeline to pixel bus shift */
#define HKPBM_RP_TO_PB_SHIFT	2	/* Shift down by 2 through the RP */


/* Macro to convert a frame buffer address to be sent through the RP */
#define HKFB_ADDR(a) (((HKBA_FB_CONTROL | (a)) >> HKPBM_RP_TO_PB_SHIFT) \
	| HKSU_PASS_TO_FB | HKEW_PASS_TO_FB)

/* Macro to compute Local Bus addresses from byte addresses */
#define HKLB_ADDR(a) (a >> 2)

/* Bit fields */

/* X, Y address bits */
#define HKPP_X_SHIFT		2
#define HKPP_X_MASK		0x00001FFC
#define HKPP_Y_SHIFT		13
#define HKPP_Y_MASK		0x00FFE000
/* X, Y address bits for byte mode access */
#define HKPP_X_BYTE_SHIFT	0
#define HKPP_X_BYTE_MASK	0x000007FF
#define HKPP_Y_BYTE_SHIFT	11
#define HKPP_Y_BYTE_MASK	0x003FF800
#define HKPP_BYTE_SHIFT		2	/* To get into regular address fields */
/* X, Y address bits for monochrome mode access */
#define HKPP_X_MONO_NEG_SHIFT	3	/* >> */
#define HKPP_X_MONO_MASK	0x000000FF
#define HKPP_Y_MONO_SHIFT	8	/* << */
#define HKPP_Y_MONO_MASK	0x0007FF00
#define HKPP_MONO_SHIFT		5	/* To get into regular address fields */

/* R, G, B, and alpha offsets.  All are 8 bits */
#define HKPP_RED_MASK		0x000000FF
#define HKPP_RED_SHIFT		0
#define HKPP_GREEN_MASK		0x0000FF00
#define HKPP_GREEN_SHIFT	8
#define HKPP_BLUE_MASK		0x00FF0000
#define HKPP_BLUE_SHIFT		16
#define HKPP_ALPHA_MASK		0xFF000000
#define HKPP_ALPHA_SHIFT	24
#define HKPP_RGBA_MASK		0xFF		/* After shift, use this mask */

/* 12-bit indexed offsets */
#define HKPP_12LOW_MASK		0x00000FFF
#define HKPP_12LOW_SHIFT	0
#define HKPP_12HIGH_MASK	0x00FFF000
#define HKPP_12HIGH_SHIFT	12
#define HKPP_INDEXED_MASK	0x00000FFF

/* Bits of Z stored in the frame buffer */
#define HKPP_Z_MASK		0x00FFFFFF

/* Window planes stored in the frame buffer */
#define HKPP_WINDOW_MASK	0x000F0FFF
#define HKPP_WINDOW_WID_MASK	0x000003FF	/* Window ID */
#define HKPP_WINDOW_WID_SHIFT	0
#define HKPP_WINDOW_CE_MASK	0x00000400	/* Cursor enable */
#define HKPP_WINDOW_CE_SHIFT	10
#define HKPP_WINDOW_CD_MASK	0x00000800	/* Cursor data */
#define HKPP_WINDOW_CD_SHIFT	11
#define HKPP_WINDOW_FC_MASK	0x000F0000	/* Fast clear */
#define HKPP_WINDOW_FC_SHIFT	16


/* Register address bits that are used by the hardware */
#define HKPP_REG_MASK		0x003FFFFC	/* (Pixel bus address bits) */



/*
 *==============================================================
 *
 * Addresses from the host and the front end processor.
 *
 *	These bit patterns should be ORed with all frame buffer
 *	control or frame buffer memory accesses.
 *
 *==============================================================
 */

/* OR in these bits when addressing frame buffer control from the host */
#define HKFB_CTRL_HOST_ADDR_SPACE	0x30000000

/* OR in these bits when addressing frame buffer memory from the host */
#define HKFB_MEM_HOST_ADDR_SPACE	0x31000000

/* OR in these bits when addressing frame buffer control from the FE */
#define HKFB_CTRL_FE_ADDR_SPACE	0x00000000	/* Before the shift :-) */

/* OR in these bits when addressing frame buffer memory from the FE */
#define HKFB_MEM_FE_ADDR_SPACE	0x01000000	/* Before the shift */



/*
 *==============================================================
 *
 * Pixel bus addresses for the main data areas
 *
 *	These bits get ORed into the word from one of the three
 *	address space registers.  HKBA_ forms are the pixel bus
 *	address values.  HKAS_ forms are the equivalent values
 *	as they would be stored in an address space register.
 *
 *==============================================================
 */

#define HKBA_MASK		0x07000000	/* Main bits for decoding */
#define HKBA_MONO_CURSOR_MASK	0x00F80000	/* Control region sub-bits */
#define HKBA_BYTE_IMAGE_MASK	0x00C00000	/* "" */

/* To pixel formatter */
#define HKBA_STENCIL_IMAGE	0x00000000
#define HKBA_STENCIL_DEPTH	0x01000000
#define HKBA_STENCIL_WID	0x02000000

/* To pixel processor and pixel formatter control, byte and mono access */
#define HKBA_FB_CONTROL		0x03000000	/* Other bits get exact space */

/* To pixel processor */
#define HKBA_PIXEL_IMAGE	0x04000000
#define HKBA_PIXEL_DEPTH	0x05000000
#define HKBA_PIXEL_WINDOW	0x06000000
#define HKBA_PIXEL_IMAGE_DEPTH	0x07000000


#define HKAS_STENCIL_IMAGE	0x00000000	/* Stencil image */
#define HKAS_STENCIL_DEPTH	0x00000001	/* Stencil depth */
#define HKAS_STENCIL_WINDOW	0x00000002	/* Stencil window */
#define HKAS_CURSOR_BYTE	0x00000003	/* Cursor, image-byte */
#define HKAS_IMAGE		0x00000004	/* Pixel image */
#define HKAS_DEPTH		0x00000005	/* Pixel depth */
#define HKAS_WINDOW		0x00000006	/* Pixel window */
#define HKAS_IMAGE_DEPTH	0x00000007	/* Pixel image/depth */
#define HKAS_SHIFT		24		/* Convert to pixel bus addr. */




/* ------------------------------------------------------------ */
/* Bus address divisions within the frame buffer control region */
/* ------------------------------------------------------------ */

#define HKBA_CONTROL_MASK	0x00F00000	/* Frame buffer address bits */

#define HKBA_PBM_RPCS		0x00000000	/* RP control space */

#define HKBA_PF_CFDA		0x00100000	/* Copy/fill dest. address */

#define HKBA_FBI		0x00200000	/* FB input control registers */

#define HKBA_PP			0x00200000	/* Pixel processor registers */
#define HKBA_PP_MASK		0x00FFF800

#define HKBA_PBM_RPWO		0x00200800	/* RP write-only registers */
#define HKBA_PBM_RPWO_MASK	0x00FFFC00

#define HKBA_PF			0x00200C00	/* Regular PF registers */
#define HKBA_PF_MASK		0x00FFFC00

#define HKBA_FBO		0x00300000	/* FB output control regs. */

/* Offsets into the cursor/byte region */
#define HKBA_MONO_CURSOR_DATA	0x00000000
#define HKBA_MONO_CURSOR_ENA	0x00080000
#define HKBA_BYTE_IMAGE		0x00400000	/* 34 - 37 */



/*
 *==============================================================
 *
 * Control register address base addresses.
 *
 * All registers appear in ascending address order with all bit
 * definitions following.  No attempt has been made to distinguish
 * between state set 0 and state set 1 registers here.
 *
 * Prefixes and what it means:
 * HKPBM	It is part of the pixel bus multiplexer
 * HKPF		It is in the pixel formatter.
 * HKPP		It is in the pixel processor.
 * HKFBO	Frame buffer output.
 * HKFE, HKSU, HKEW, HKSI RP control space.
 *
 *==============================================================
 */


/* Flush register (SIMULATOR ONLY - SIMULATOR ONLY - SIMULATOR ONLY) */
#define HKPBM_FLUSH_ADDR	0x0001FFFC	/* (Overlaps boot PROM) */
/* Any write causes the FB to flush */


/* Setup processor control and status register */
#define HKSU_CS_ADDR	0x00080000
#define HKSU_CS_MASK	0xffff7fff	/* For the defined bits */
#define HKSU_CS_DSP0_RUN 0x00000001	/* Set DSP0 to run */
#define HKSU_CS_DSP1_RUN 0x00000002     /* Set DSP1 to run */
#define HKSU_CS_DSP2_RUN 0x00000004     /* Set DSP2 to run */
#define HKSU_CS_DSP0_ISE 0x00000040     /* Input sync error */
#define HKSU_CS_DSP1_ISE 0x00000080     /* Input sync error */ 
#define HKSU_CS_DSP2_ISE 0x00000100     /* Input sync error */
#define HKSU_CS_ISEIE	0x00000200	/* Input sync error interrupt enable */
#define HKSU_CS_INF	0x00002000	/* Input not full */
#define HKSU_CS_IFIE    0x00004000      /* Input full interrupt enable */

/* Edge walker control and status register */
#define HKEW_CS_ADDR	0x00080010
#define HKEW_CS_MASK	0x40000fff	/* For the defined bits */
#define HKEW_CS_ACCEPTING_DATA 0x00000020
#define HKEW_CS_ISE     0x00000040      /* Input sync error */
#define HKEW_CS_ISEIE	0x40000000	/* Input sync error interrupt enable */

/* Span interpolator control and status register 1 */
#define HKSI_CS1_ADDR	0x00080014
#define HKSI_CS1_MASK	0x7fffffdf	/* For the defined bits */
#define HKSI_CS1_ISE    0x00000040      /* Input sync error */
#define HKSI_CS1_ISEIE	0x40000000	/* Input sync error interrupt enable */
#define HKSI_CS1_ACCEPTING_DATA 0x00000020

/* Span interpolator control and status register 2 */
#define HKSI_CS2_ADDR	0x00080018
#define HKSI_CS2_MASK	0x00000fff	/* For the defined bits */
#define HKSI_CS2_ENABLE_FILTERS 0x00000800

/* Front End Frame Buffer Address Space */
#define HKPBM_FEFBAS_ADDR	0x0008001C
#define HKPBM_FEFBAS_MASK	0x00000007
/* Bit patterns are HKAS_ definitions */

/* Front End control and status register for PBM */
#define HKPBM_FECS_ADDR		0x00080020
#define HKPBM_FECS_WRITE_MASK	0x00002895
#define HKPBM_FECS_AFBSS	0x00000001	/* Accelerator FB state set */
#define HKPBM_FECS_VR		0x00000002	/* Vertical retrace */
#define HKPBM_FECS_VRIE		0x00000004	/* VR interrupt enable */
#define HKPBM_FECS_RPST		0x00000008	/* RP stalled */
#define HKPBM_FECS_FESRP	0x00000010	/* FE stalling RP */
#define HKPBM_FECS_PBNB		0x00000020	/* Pixel bus NOT busy */
#define HKPBM_FECS_PFB		0x00000040	/* Pixel formatter busy */
#define HKPBM_FECS_SILE		0x00000080	/* SI loopback enable */
#define HKPBM_FECS_SILR		0x00000100	/* SI loopback ready */
#define HKPBM_FECS_PP		0x00000200	/* Pick pending */
#define HKPBM_FECS_PH		0x00000400	/* Pick hit */
#define HKPBM_FECS_PHIE		0x00000800	/* Pick hit interrupt enable */
#define HKPBM_FECS_RPS		0x00001000	/* RP semaphore */
#define HKPBM_FECS_RPSIE	0x00002000	/* RP sem. interrupt enable */
#define HKPBM_FECS_RPOG		0x00004000	/* RP overlay from green */
#define HKPBM_FECS_HSRWI	0x00008000	/* LB HSR waiting for image */

/* Clear pick hit (any write clears this bit) */
#define HKPBM_CPH_ADDR		0x00080024

/* Clear RP semaphore in CSR (any write from FEP on LB clears this bit) */
#define HKPBM_CRPS_ADDR		0x00080028

/* Pick ID read registers (node #, element #, sub-element #, user pick ID) */
/* Note: Different read and write addresses for these registers */
#define HKPBM_PID_3_RD_ADDR	0x00080030
#define HKPBM_PID_2_RD_ADDR	0x00080034
#define HKPBM_PID_1_RD_ADDR	0x00080038
#define HKPBM_PID_0_RD_ADDR	0x0008003C


/* Host Frame Buffer Address Space */
#define HKPBM_HFBAS_ADDR	0x00090000
#define HKPBM_HFBAS_MASK	0x00000007
/* Bit patterns are HKAS_ definitions */

/* Host control and status register for PBM */
#define HKPBM_HCS_ADDR		0x00090004
#define HKPBM_HCS_WRITE_MASK	0x00000011	/* Writable bits in register */
#define HKPBM_HCS_HFBSS		0x00000001	/* Host FB state set */
#define HKPBM_HCS_VR		0x00000002	/* Vertical retrace */
#define HKPBM_HCS_RPST		0x00000008	/* RP stalled */
#define HKPBM_HCS_HSRP		0x00000010	/* Host stalling RP */
#define HKPBM_HCS_PBNB		0x00000020	/* Pixel bus NOT busy */
#define HKPBM_HCS_PFB		0x00000040	/* Pixel formatter busy */


/* Copy destination address register */
#define HKPF_CDA_ADDR		0x00100000	/* Copy destination */
#define HKPF_CDA_MASK		0x00FFFFFF
#define HKPF_CDA_PG_MASK	0x00C00000	/* Plane group */
#define HKPF_CDA_PG_SHIFT	22
#define HKPF_CDA_PG_IMAGE	0x00000000
#define HKPF_CDA_PG_DEPTH	0x00400000
#define HKPF_CDA_PG_WINDOW	0x00800000
#define HKPF_CDA_PG_IMAGE_DEPTH 0x00C00000
#define HKPF_CDA_Y_MASK		0x003FF800
#define HKPF_CDA_X_MASK		0x000007FF
#define HKPF_CDA_XY_MASK	0x003FFFFF
#define HKPF_CDA_Y_SHIFT	11
#define HKPF_CDA_X_SHIFT	0

/* Fill destination address register */
/* Note: COPY_LEFT must be 0 in copy/fill direction register! */
#define HKPF_FDA_ADDR		0x00100004	/* Fill source */
#define HKPF_FDA_MASK		0x00FFFFFF
#define HKPF_FDA_PG_MASK	0x00C00000	/* Plane group */
#define HKPF_FDA_PG_SHIFT	22
#define HKPF_FDA_PG_IMAGE	0x00000000
#define HKPF_FDA_PG_DEPTH	0x00400000
#define HKPF_FDA_PG_WINDOW	0x00800000
#define HKPF_FDA_PG_IMAGE_DEPTH	0x00C00000
#define HKPF_FDA_Y_MASK		0x003FF800
#define HKPF_FDA_X_MASK		0x000007FF
#define HKPF_FDA_XY_MASK	0x003FFFFF
#define HKPF_FDA_Y_SHIFT	11
#define HKPF_FDA_X_SHIFT	0


/* View clip registers */
#define HKPP_VCX_ADDR		0x0020008C
#define HKPP_VCX_MASK		0x07FF07FF	/* Mask, then shift */
#define HKPP_VCY_ADDR		0x00200094
#define HKPP_VCY_MASK		0x07FF07FF
#define HKPP_VCXY_MASK		0x000007FF
#define HKPP_VCX_LEFT_SHIFT	16
#define HKPP_VCX_RIGHT_SHIFT	0
#define HKPP_VCY_TOP_SHIFT	16
#define HKPP_VCY_BOTTOM_SHIFT	0

/* Pick aperture registers */
#define HKPP_PAX_ADDR		0x00200098	/* X left and right */
#define HKPP_PAX_MASK		0x07FF07FF
#define HKPP_PAY_ADDR		0x002000A4	/* Y top and bottom */
#define HKPP_PAY_MASK		0x07FF07FF
#define HKPP_PAF_ADDR		0x002000A8	/* Front */
#define HKPP_PAB_ADDR		0x002000B0	/* Back */
#define HKPP_PAXY_MASK		0x000007FF
#define HKPP_PAX_LEFT_SHIFT	16
#define HKPP_PAX_RIGHT_SHIFT	0
#define HKPP_PAY_TOP_SHIFT	16
#define HKPP_PAY_BOTTOM_SHIFT	0
#define HKPP_PAZ_MASK		0x00FFFFFF	/* Front or back */

/* Pick control register */
#define HKPP_PC_ADDR		0x002000C4
#define HKPP_PC_MASK		0x00000007
#define HKPP_PC_PICK_ENA	0x00000004
#define HKPP_PC_PICK_WHL_RENDER 0x00000002
#define HKPP_PC_PICK_3D_APER	0x00000001

/* Frame buffer width register */
#define HKPP_FBW_ADDR		0x002000C8
#define HKPP_FBW_MASK		0x00000003
#define HKPP_FBW_1280		0x00000000	/* 1280 (x 1024) */
#define HKPP_FBW_1920		0x00000001	/* 1920 (x 1035) */
#define HKPP_FBW_960		0x00000002	/* 960 (x 680) */
#define HKPP_FBW_960STEREO	0x00000003	/* 960 (x 680) Stereo */

/* Interleave test register (diagnostic: not fully defined) */
#define HKPP_IT_ADDR		0x002000E0
#define HKPP_IT_MASK		0x0000000F
#define HKPP_IT_BANK_ID		0x00000007
#define HKPP_IT_TEST_ENABLE	0x00000008


/* Screen door transparency enable */
#define HKPP_SDTE_ADDR		0x00200100
#define HKPP_SDTE_MASK		0x00000001
#define HKPP_SDTE_ENA		0x00000001	/* Use screen door pattern */

/* Screen door transparency matrix (Note start address not on even boundary) */
#define HKPP_SDTM_ADDR		0x00200104	/* 20 registers +0x04 apart */
#define HKPP_SDTM_ADDR_MASK	0x0000007C
#define HKPP_SDTM_MASK		0x0000FFFF
#define HKPP_SDTM_COLUMNS	20	/* Width of screen door transp matrix */
#define HKPP_SDTM_BITS		16	/* Number of bits for sdtm word */


/* Buffer select register */
#define HKPP_BS_ADDR		0x00200204
#define HKPP_BS_MASK		0x0000003F
#define HKPP_BS_WRITE_A		0x00000001	/* Write buffer A */
#define HKPP_BS_WRITE_B		0x00000002	/* (Both may be on) */
#define HKPP_BS_READ_A		0x00000000	/* Read buffer A */
#define HKPP_BS_READ_B		0x00000004	/* (Only one may selected for read) */

/* Stereo control */
#define HKPP_SC_ADDR		0x00200208
#define HKPP_SC_MASK		0x00000003
#define HKPP_SC_MONO		0x00000000	/* 0 = mono */
#define HKPP_SC_STEREO		0x00000001	/* 1 = 24-bit stereo */
#define HKPP_SC_LEFT		0x00000000	/* Access left half */
#define HKPP_SC_RIGHT		0x00000002	/* Access right half */

/* Fast clear control register */
#define HKPP_FCC_ADDR		0x00200210
#define HKPP_FCC_MASK		0x00000003
#define HKPP_FCC_NORMAL		0x00000000
#define HKPP_FCC_INITIALIZE	0x00000002
#define HKPP_FCC_FILL		0x00000003

/* Linear address readback (diagnostic: not fully defined) */
#define HKPP_LAR_ADDR		0x00200220


/* Current window ID register */
#define HKPP_CWID_ADDR		0x00200400
#define HKPP_CWID_MASK		0x000003FF

/* Window ID control register */
#define HKPP_WIDC_ADDR		0x00200404
#define HKPP_WIDC_MASK		0x800003FF
#define HKPP_WIDC_REPLACE_WID	0x80000000	/* Enable WID replace mode */
#define HKPP_WIDC_WID_MASK	0x000003FF
/* A "1" means the bit is compared */

/* Window Background register */
#define HKPP_WBG_ADDR		0x00200408
/* No mask.  32 bits of alpha, blue, green and red. */

/* Constant Z source */
#define HKPP_CZS_ADDR		0x0020040C
#define HKPP_CZS_MASK		0x00FFFFFF

/* Z control */
#define HKPP_ZC_ADDR		0x00200410
#define HKPP_ZC_MASK		0x0000000F
#define HKPP_ZC_WID_EXT		0x00000001	/* WID extension clip enable */
#define HKPP_ZC_CONST_Z		0x00000002	/* Constant Z enable */
#define HKPP_ZC_WRITE_ENA	0x00000004	/* Z write enable */
#define HKPP_ZC_COMPARE		0x00000008	/* HSR enable (compare) */

/* Image write mask register */
#define HKPP_IWM_ADDR		0x00200414
/* No mask.  32 bits of alpha, blue, green and red. */

/* Window write mask register */
#define HKPP_WWM_ADDR		0x00200418
#define HKPP_WWM_MASK		0x00001FFF
#define HKPP_WWM_FC		0x00001000	/* Fast clear */
#define HKPP_WWM_CD		0x00000800	/* Cursor data */
#define HKPP_WWM_CE		0x00000400	/* Cursor enable */
#define HKPP_WWM_WID		0x000003FF	/* Window ID planes */

/* Byte mode channel select */
#define HKPP_BMCS_ADDR		0x0020041C
#define HKPP_BMCS_MASK		0x00000003
#define HKPP_BMCS_ALPHA_OV	0x00000000
#define HKPP_BMCS_BLUE		0x00000001
#define HKPP_BMCS_GREEN		0x00000002
#define HKPP_BMCS_RED		0x00000003

/* Byte mode write mask register */
#define HKPP_BMWM_ADDR		0x00200420
#define HKPP_BMWM_MASK		0x000000FF

/* ROP/Blend operation register */
#define HKPP_RBO_ADDR		0x00200424
#define HKPP_RBO_MASK_SS1	0x0000001F
#define HKPP_RBO_MASK_SS0	0x0000000F	/* Different for state set 0 */
#define HKPP_RBO_BLEND		0x00000010	/* Enable blending (not ROP) */
#define HKPP_RBO_ROP_MASK	0x0000000F
/* ROP definitions */
#define HKPP_ROP_ZERO		0x00
#define HKPP_ROP_NSRC_AND_NDST	0x01
#define HKPP_ROP_NSRC_AND_DST	0x02
#define HKPP_ROP_NSRC		0x03
#define HKPP_ROP_SRC_AND_NDST	0x04
#define HKPP_ROP_NDST		0x05
#define HKPP_ROP_SRC_XOR_DST	0x06
#define HKPP_ROP_NSRC_OR_NDST	0x07
#define HKPP_ROP_SRC_AND_DST	0x08
#define HKPP_ROP_NSRC_XOR_DST	0x09
#define HKPP_ROP_DST		0x0A
#define HKPP_ROP_NSRC_OR_DST	0x0B
#define HKPP_ROP_SRC		0x0C		/* Direct write */
#define HKPP_ROP_SRC_OR_NDST	0x0D
#define HKPP_ROP_SRC_OR_DST	0x0E
#define HKPP_ROP_ONE		0x0F

/* Color blend program register */
#define HKPP_CBP_ADDR		0x00200428
#define HKPP_CBP_MASK		0xBFFFFFFF
#define HKPP_CBP_UNITY_BLEND	0x80000000
/* Program is repeated three times */
#define HKPP_CBP_P1_SHIFT	0		/* Bit offsets for each pass */
#define HKPP_CBP_P2_SHIFT	10
#define HKPP_CBP_P3_SHIFT	20
#define HKPP_CBP_LOOP_MAX	3		/* Number of repetitions */
/* Blend input */
#define HKPP_CBP_BI_MASK	0x003
#define HKPP_CBP_BI_SRCC	0x000
#define HKPP_CBP_BI_SRCC_M_BG	0x001
#define HKPP_CBP_BI_DSTC	0x002
#define HKPP_CBP_BI_ACCC	0x003
/* Blend fraction */
#define HKPP_CBP_BF_MASK	0x03C
#define HKPP_CBP_BF_ONE	0x000
#define HKPP_CBP_BF_ONE_M_SRCC	0x004
#define HKPP_CBP_BF_ONE_M_SRCA	0x008
#define HKPP_CBP_BF_ONE_M_DSTC	0x00C
#define HKPP_CBP_BF_ONE_M_DSTA	0x010
#define HKPP_CBP_BF_ZERO	0x020
#define HKPP_CBP_BF_SRCC	0x024
#define HKPP_CBP_BF_SRCA	0x028
#define HKPP_CBP_BF_DSTC	0x02C
#define HKPP_CBP_BF_DSTA	0x030
/* Blend addend */
#define HKPP_CBP_BA_MASK	0x0C0
#define HKPP_CBP_BA_ZERO	0x000
#define HKPP_CBP_BA_DSTC	0x040
#define HKPP_CBP_BA_ACCC	0x080
#define HKPP_CBP_BA_BGC		0x0C0
/* Blend output/control (contains timing and continuation information) */
/* Pass 1 has different meanings than passes 2 and 3 (add 2 clocks) */
#define HKPP_CBP_BO_MASK	0x300
#define HKPP_CBP_BO_P1_4	0x000		/* Load acc after 4 clocks */
#define HKPP_CBP_BO_P1_5	0x100
#define HKPP_CBP_BO_P1_6	0x200
#define HKPP_CBP_BO_P1_7	0x300
#define HKPP_CBP_BO_DSTC	0x000		/* Don't make another pass */
#define HKPP_CBP_BO_ACCC3	0x100		/* Make another pass (3 clks) */
#define HKPP_CBP_BO_ACCC4	0x200
#define HKPP_CBP_BO_ACCC5	0x300

/* Common color blend programs */

/* Antialias to constant background color */
#define HKCBP_AA_CONSTANT \
	(HKPP_CBP_BO_P1_5	/* Set up timing (this could change) */ \
	| HKPP_CBP_BI_SRCC_M_BG	/* Multiply the (source - background) */ \
	| HKPP_CBP_BF_SRCA	/* ... by source alpha, */ \
	| HKPP_CBP_BA_DSTC)	/* add the destination color */

/* Antialias to arbitrary background color */
#define HKCBP_AA_ARBITRARY \
	(HKPP_CBP_BO_P1_4	/* Set up timing (could change) */ \
	| HKPP_CBP_BI_SRCC	/* Multiply the source color */ \
	| HKPP_CBP_BF_SRCA	/* ... by source alpha, */ \
	| HKPP_CBP_BA_ZERO	/* (don't add anything) */ \
	| ((HKPP_CBP_BO_ACCC3	/* Cause 2nd pass (check timing) */ \
	| HKPP_CBP_BI_DSTC	/* Multiply the destination color */ \
	| HKPP_CBP_BF_ONE_M_SRCA /* ... by (1.0 - source alpha), */ \
	| HKPP_CBP_BA_ACCC)	/* add the acc color (source * alpha) */ \
	<< HKPP_CBP_P2_SHIFT))

/* Alpha blended transparency program (note similarity to arb. antialias) */
#define HKCBP_ALPHA_BLEND HKCBP_AA_ARBITRARY

/* Depth-cue to black */
#define HKCBP_DEPTH_CUE_BLACK \
	(HKPP_CBP_BO_P1_5	/* Set up timing (could change) */ \
	| HKPP_CBP_BI_SRCC	/* Multiply the source color */ \
	| HKPP_CBP_BF_SRCA	/* ... by source alpha, */ \
	| HKPP_CBP_BA_ZERO)	/* (don't add anything) */

/* Depth-cue to some color other than black (i.e. background) */
#define HKCBP_DEPTH_CUE_BG \
	(HKPP_CBP_BO_P1_5	/* Set up timing (could change) */ \
	| HKPP_CBP_BI_SRCC_M_BG	/* Multiply the (source - background) */ \
	| HKPP_CBP_BF_SRCA	/* ... by source alpha, */ \
	| HKPP_CBP_BA_BGC)	/* add the background color */

/* Alpha blend program register */
#define HKPP_ABP_ADDR		0x0020042C
/* Everything else here matches the color blend program */

/* Constant alpha source register */
#define HKPP_CAS_ADDR		0x00200430
#define HKPP_CAS_MASK		0x800000FF
#define HKPP_CAS_CA_ENA		0x80000000	/* Enable constant alpha */
#define HKPP_CAS_ALPHA		0x000000FF

/* Fast clear set register */
#define HKPP_FCS_ADDR		0x00200434
#define HKPP_FCS_MASK		0x00000007
#define HKPP_FCS_SET0		0x00000000
#define HKPP_FCS_SET1		0x00000001
#define HKPP_FCS_SET2		0x00000002
#define HKPP_FCS_SET3		0x00000003
#define HKPP_FCS_DISABLE	0x00000004


/* Overlay from alpha (any write (from RP only) sets the mode) */
#define HKPBM_OFA_ADDR		0x00200800

/* Overlay from green (any write (from RP only) sets the mode) */
#define HKPBM_OFG_ADDR		0x00200804

/* Pick ID registers for writing */
/* Note: A write to this address pushes the "front" value to the "back" */
/* To keep two values in one set, both must be sent every time. */
#define HKPBM_PID_0_1_WRT_ADDR	0x00200808
#define HKPBM_PID_2_3_WRT_ADDR	0x0020080C

/* Wait for vertical retrace start (any write (from RP only) sets the mode) */
#define HKPBM_WVRS_ADDR		0x00200810

/* Wait for vertical retrace end (any write (from RP only) sets the mode) */
#define HKPBM_WVRE_ADDR		0x00200814

/* Set RP semaphore in CSR (any write (from RP only) sets the mode) */
#define HKPBM_SRPS_ADDR		0x00200818

/* Wait for WLUT/CLUT post complete (any write from RP sets it) */
#define HKPBM_WPC_ADDR		0x0020081c	/* @@@@@ phony address */


/* Stencil mask */
#define HKPF_SM_ADDR		0x00200C00	/* All 32 bits */

/* Stencil foreground color */
#define HKPF_SFC_ADDR		0x00200C04	/* All 32 bits */

/* Stencil background color */
#define HKPF_SBC_ADDR		0x00200C08	/* All 32 bits */

/* Stencil transparency flag */
#define HKPF_STF_ADDR		0x00200C0C
#define HKPF_STF_MASK		0x00000001
#define HKPF_STF_TRANSPARENT	0x00000001	/* Transparent */
#define HKPF_STF_USE_BG		0x00000000	/* Use background color */

/* Copy/fill direction/size register */
#define HKPF_CFDS_ADDR		0x00200C10
#define HKPF_CFDS_MASK		0x803FFFFF
#define HKPF_CFDS_COPY_LEFT	0x80000000	/* Copy right to left */
#define HKPF_CFDS_COPY_HEIGHT_MASK 0x003FF800	/* Pixel count up and down */
#define HKPF_CFDS_COPY_WIDTH_MASK 0x000007FF	/* Pixel count across */
#define HKPF_CFDS_XY_MASK	0x003FFFFF
#define HKPF_CFDS_COPY_HEIGHT_SHIFT 11
#define HKPF_CFDS_COPY_WIDTH_SHIFT 0

/* Copy source address registers */
#define HKPF_CSA_ADDR		0x00200C14	/* Copy source */
#define HKPF_CSA_MASK		0x00FFFFFF
#define HKPF_CSA_PG_MASK	0x00C00000	/* Plane group */
#define HKPF_CSA_PG_IMAGE	0x00000000
#define HKPF_CSA_PG_DEPTH	0x00400000
#define HKPF_CSA_PG_WINDOW	0x00800000
#define HKPF_CSA_PG_IMAGE_DEPTH	0x00C00000
#define HKPF_CSA_Y_MASK		0x003FF800
#define HKPF_CSA_X_MASK		0x000007FF
#define HKPF_CSA_XY_MASK	0x003FFFFF
#define HKPF_CSA_Y_SHIFT	11
#define HKPF_CSA_X_SHIFT	0
#define HKPF_CSA_PG_SHIFT	22


/* Frame Buffer Output section */

/* CLUT control and status register  */
#define HKFBO_CLUTCS_ADDR	0x00300000
#define HKFBO_CLUTCS_MASK	0x000000FF
#define HKFBO_CLUTCS_BUSY	0x00000080	/* Copy in progress */
#define HKFBO_CLUTCS_INTRLV_ENA	0x00000070
#define HKFBO_CLUTCS_IE_0	0x00000000	/* Only access interleave 0 */
#define HKFBO_CLUTCS_IE_1	0x00000010
#define HKFBO_CLUTCS_IE_2	0x00000020
#define HKFBO_CLUTCS_IE_3	0x00000030
#define HKFBO_CLUTCS_IE_4	0x00000040
#define HKFBO_CLUTCS_IE_ALL	0x00000050	/* Access all interleaves */
#define HKFBO_CLUTCS_UPPER_HALF	0x00000008	/* 12-bit CLUT */
#define HKFBO_CLUTCS_READ_TO_SHADOW 0x00000004
/* The following two bits can't be reset by writing a 0, only by completion */
#define HKFBO_CLUTCS_TRACE_REQ	0x00000002
#define HKFBO_CLUTCS_COPY_REQ	0x00000001	/* Copy requested */

#define HKFBO_CLUT_ADDR		0x00308000	/* Start of the CLUTs */
#define HKFBO_CLUT_ADDR_END	0x00310000	/* End of the CLUTs (+ 1) */
#define HKFBO_CLUT_MASK		0x00FFFFFF
#define HKFBO_CLUT_ENTRY_OFFSET	0x00000004	/* Offset to next entry */
#define HKFBO_CLUT_OFFSET	0x00000400	/* Offset to next CLUT */
#define HKFBO_CLUT_TC_OFFSET	0x00003800	/* Table 14, true color */
#define HKFBO_CLUT_FCBG_0_OFFSET 0x00003C00	/* Table 15, fast clear BG */
#define HKFBO_CLUT_FCBG_1_OFFSET 0x00003C04
#define HKFBO_CLUT_FCBG_2_OFFSET 0x00003C08
#define HKFBO_CLUT_FCBG_3_OFFSET 0x00003C0C
#define HKFBO_CLUT_12_BIT_OFFSET 0x00004000	/* The 12-bit table */
#define HKFBO_CLUT_TABLE_MAX	16		/* How many 8-bit tables */

/* WLUT control and status register */
#define HKFBO_WLUTCS_ADDR	0x00310000
#define HKFBO_WLUTCS_MASK	0x000000FB
#define HKFBO_WLUTCS_BUSY	0x00000080	/* Copy in progress */
#define HKFBO_WLUTCS_INTRLV_ENA	0x00000070
#define HKFBO_WLUTCS_IE_0	0x00000000	/* Only access interleave 0 */
#define HKFBO_WLUTCS_IE_1	0x00000010
#define HKFBO_WLUTCS_IE_2	0x00000020
#define HKFBO_WLUTCS_IE_3	0x00000030
#define HKFBO_WLUTCS_IE_4	0x00000040
#define HKFBO_WLUTCS_IE_ALL	0x00000050	/* Access all interleaves */
#define HKFBO_WLUTCS_READ_TO_SHADOW 0x00000004
/* The following two bits can't be reset by writing a 0, only by completion */
#define HKFBO_WLUTCS_TRACE_REQ	0x00000002
#define HKFBO_WLUTCS_COPY_REQ	0x00000001	/* Copy requested */

#define HKFBO_WLUT_0_ADDR	0x00318000	/* Main WLUT */
#define HKFBO_WLUT_0_ADDR_END	0x00319000	/* End of main WLUT (+ 1) */
#define HKFBO_WLUT_1_ADDR	0x00319000	/* Alternate for HDTV use */
#define HKFBO_WLUT_ENTRY_OFFSET	4		/* Offset to next entry */
#define HKFBO_WLUT_SIZE		1024		/* Number of WLUT entries */

/* Window lookup table entry bit definitions */
#define HKFBO_WLUT_MASK		0x00007FFF
#define HKFBO_WLUT_ALPHA_MODE	0x00006000	/* Alpha mode */
#define HKFBO_WLUT_INDEX_STEREO	0x00001000	/* Indexed stereo */
#define HKFBO_WLUT_FCS_SELECT	0x00000E00	/* Fast clear set select */
#define HKFBO_WLUT_FCS_SEL_SHIFT 9
#define HKFBO_WLUT_CLUT_SELECT	0x000001E0	/* CLUT select */
#define HKFBO_WLUT_CLUT_SEL_SHIFT 5
#define HKFBO_WLUT_OV_BUFFER	0x00000010	/* Overlay buffer (1 = B) */
#define HKFBO_WLUT_IMAGE_BUFFER	0x00000008	/* Image buffer (1 = B) */
#define HKFBO_WLUT_COLOR_MODE	0x00000007	/* Color mode field */
#define HKFBO_WLUT_CM_8OVERLAY	0x00000000	/* Color mode values */
#define HKFBO_WLUT_CM_8BLUE	0x00000001
#define HKFBO_WLUT_CM_8GREEN	0x00000002
#define HKFBO_WLUT_CM_8RED	0x00000003
#define HKFBO_WLUT_CM_12LOW	0x00000004
#define HKFBO_WLUT_CM_12HIGH	0x00000005
#define HKFBO_WLUT_CM_24BIT	0x00000006

/* VAG Screen start address registers */
#define HKFBO_SSA0_ADDR		0x00320000	/* 2 registers +0x04 apart */
#define HKFBO_SSA1_ADDR		0x00320004
#define HKFBO_SSA_MASK		0x0003FFFF

/* VAG Screen linear offset register */
#define HKFBO_SLO_ADDR		0x00320008
#define HKFBO_SLO_MASK		0x0003FFFF

/* VAG diagnostic */
#define HKFBO_VAGD_ADDR		0x0032000C

/* Video mode register */
#define HKFBO_VM_ADDR		0x00320010
#define HKFBO_VM_MASK		0x000007FF
#define HKFBO_VM_VIDEO_ENA	0x00000001	/* 0 blanks the screen */
#define HKFBO_VM_SYNC_ENA	0x00000002	/* 0 kills monitor sync */
#define HKFBO_VM_SYNC_ON_VIDEO	0x00000004	/* 1 = yes */
#define HKFBO_VM_SETUP		0x00000008	/* Use black level from RAMDAC*/
#define HKFBO_VM_SCAN_MODE	0x00000030	/* Scan mode (mask) */
#define HKFBO_VM_SM_NORMAL	0x00000000	/* Scan modes */
#define HKFBO_VM_SM_INTERLACE	0x00000010
#define HKFBO_VM_SM_STEREO	0x00000020
#define HKFBO_VM_SM_HDTV	0x00000030
#define HKFBO_VM_PIXEL_CLOCK	0x000000C0	/* Clock prescale (mask) */
#define HKFBO_VM_PC_X1		0x00000000	/* Times 1, 2, 4, or 8 */
#define HKFBO_VM_PC_X2		0x00000040
#define HKFBO_VM_PC_X4		0x00000080
#define HKFBO_VM_PC_X8		0x000000C0
#define HKFBO_VM_SYNC_CLOCK	0x00000300	/* Ratio: sync to pixel clocks*/
#define HKFBO_VM_SC_1_5		0x00000000	/* 1/5, 2/5, etc. */
#define HKFBO_VM_SC_2_5		0x00000100
#define HKFBO_VM_SC_4_5		0x00000200
#define HKFBO_VM_SC_8_5		0x00000300
#define HKFBO_VM_REMOTE_SYNC	0x00000400	/* 1 = genlock */

/* Light pen control and status */
#define HKFBO_LPCSR_ADDR		0x00320040
#define HKFBO_LPCSR_MASK		0x0000003F
#define HKFBO_LPCSR_LIGHT_DETECTED	0x00000001
#define HKFBO_LPCSR_LIGHT_INT_ENA	0x00000002
#define HKFBO_LPCSR_SWITCH_DOWN		0x00000004
#define HKFBO_LPCSR_SWITCH_DOWN_IE	0x00000008
#define HKFBO_LPCSR_SWITCH_UP		0x00000010
#define HKFBO_LPCSR_SWITCH_UP_IE	0x00000020

/* Light pen X position */
#define HKFBO_LPX_ADDR			0x00310048
#define HKFBO_LPX_MASK			0x000007ff

/* Light pen Y position */
#define HKFBO_LPY_ADDR			0x0031004C
#define HKFBO_LPY_MASK			0x000007ff

/* Video Hsync on/off */
#define HKFBO_HSYN_ON_ADDR		0x00310060
#define HKFBO_HSYN_OFF_ADDR		0x00310064

/* Video sync horizontal program */
#define HKFBO_VSHP_ADDR			0x00310080

/* Video sync vertical program */
#define HKFBO_VSVP_ADDR			0x003100C0

/* VID Modes 0 and 1 */
#define HKFBO_VIDM0_ADDR		0x00320020
#define HKFBO_VIDM1_ADDR		0x00320024

/* Red RAMDAC Address, Gamma Palette, Control and Cursor Palette */
#define HKFBO_RRD_A_ADDR		0x00330000
#define HKFBO_RRD_GP_ADDR		0x00330004
#define HKFBO_RRD_C_ADDR		0x00330008
#define HKFBO_RRD_CP_ADDR		0x0033000C

/* Green RAMDAC Address, Gamma Palette, Control and Cursor Palette */
#define HKFBO_GRD_A_ADDR		0x00330010
#define HKFBO_GRD_GP_ADDR		0x00330014
#define HKFBO_GRD_C_ADDR		0x00330018
#define HKFBO_GRD_CP_ADDR		0x0033001C

/* Blue RAMDAC Address, Gamma Palette, Control and Cursor Palette */
#define HKFBO_BRD_A_ADDR		0x00330020
#define HKFBO_BRD_GP_ADDR		0x00330024
#define HKFBO_BRD_C_ADDR		0x00330028
#define HKFBO_BRD_CP_ADDR		0x0033002C

/* RGB RAMDAC Address, Gamma Palette, Control and Cursor Palette */
#define HKFBO_RGBRD_A_ADDR		0x00330030
#define HKFBO_RGBRD_GP_ADDR		0x00330034
#define HKFBO_RGBRD_C_ADDR		0x00330038
#define HKFBO_RGBRD_CP_ADDR		0x0033003C

#endif _HK_FB_REGS_
/* End of hk_fb_regs.h */
