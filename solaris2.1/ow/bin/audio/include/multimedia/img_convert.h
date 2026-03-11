/*      @(#)img_convert.h 1.3 89/04/18 Copyr 1988 Sun Microsystems, Inc */

#ifndef _nmw_image_convert_h
#define _nmw_image_convert_h
/*
 *  Name:	img_convert.h
 *  Description:
 *	  Image conversion header file. Contains definitions that pertain
 *  to converting images of one type to images of another type.
 *
 */
/*
 *  Image type definitions
 */
#define RT_YUV 		1001		
#define RT_QUAD_YUV 	1002
#define RT_DYUV 	1003
#define RT_DYUV_ONE	1004
#define RT_555 		1005 
#define RT_888 		1006
#define RT_RUNL		1007
/*  Byte Definitions */
#define	RGB_DEPTH	24	/* 24 bit (3byte) RGB storage */
#define	RGB555_DEPTH	16	/* 16 bit (2byte) RGB555 storage */
#define	CLUT8_DEPTH	8	/* 8  bit (1byte) CLUT8 storage */

/*  
 *  Data Encoding Definitions 
 */
/*  RGB555/RGB888 */
#define	R_SHFT		0x07	/* nmbr of bits to shift red data */
#define	G_SHFT		0x02	/* nmbr of bits to shift green data */
#define	B_SHFT		0x03	/* nmbr of bits to shift blue data  */
#define	MSB_5BITS	0xF8	/* MSB value of top 5 bits out of 8 bit */
#define	LSB_5BITS	0x1F	/* value of bottom 5 bits out of 8 bit */
#define	HI_4BITS	0xF0	/* top 4 bits of a byte */
#define	LO_4BITS	0x0F	/* bottom 4 bits of a byte */
#define	LO_BITS		0x07	/* low 7 bits */
#define	RED_ROUND	0x400	/* number to add for rounding */
#define	GRN_ROUND	0x20	/* number to add for rounding */
#define	BLU_ROUND	0x01	/* number to add for rounding */
#define	ROUND_VALUE	0x03	/* half of LO_BITS */

/* CLUT */
#define	FS_DITH_SUNMAP	0	/* Floyd-Stienberg dither, SUN colormap */
#define	MEDIAN_CUT 	1	/* Median Cut algorithm */

/* DYUV */
#define	E_TLEN		0x100	/* length of DYUV encoding table */
#define	D_TLEN		0x10	/* length of DYUV decoding table */
#define	LUM_BLACK	0x10	/* luminance value representing black */
#define	LUM_WHITE	0xEB	/* luminance value representing white */
#define	CHROM_BLACK	0x10	/* chrominance value representing black */
#define	CHROM_WHITE	0xF0	/* chrominance value representing white */

#define Y_START_VAL	0x10	/* y starting value - one value per image */
#define U_START_VAL	0x80	/* u starting value - one value per image */
#define V_START_VAL	0x80	/* v starting value - one value per image */
#define	ONE_YUV_START	0	/* one DYUV start value per image */
#define	MULT_YUV_START	1	/* mulitple DYUV start values per image */

/*  Run Length */
#define	RL7_SINGLE	0x7F	/* Value encoded if RL7 single data detected */
#define	RL3_SINGLE	0x03	/* Value encoded if RL3 single data detected */
#define	RL_MAX_NUMBER	0xFF	/* Value of maximum run number */
#define	RL_RUN		0x80	/* Value encoded if data run is detected */
#define	RL_EOL		0x0	/* Value encoded for end of line indicator */

/*
 *  Macro Definitions
 */
#define	MASK_VAL(pixel,bitmask)	( (pixel) & bitmask ) 
#define	RGB555_VAL(r,g,b)	\
	( ( (MASK_VAL((r >> 3),LSB_5BITS)) << 0x0A) |	\
	  ( (MASK_VAL((g >> 3),LSB_5BITS)) << 0x05) |	\
	  ( MASK_VAL((b >> 3),LSB_5BITS))		\
	)
#define	RGB2RED(pixel) 		( (pixel >> R_SHFT) & MSB_5BITS ) 
#define	RGB2GRN(pixel) 		( (pixel >> G_SHFT) & MSB_5BITS ) 
#define	RGB2BLU(pixel) 		( (pixel << B_SHFT) & MSB_5BITS ) 


/*
 *  Structure definitions 
 */
struct rgb_pixel {
    unsigned char r, g, b;
};				/* 1 pixel= 3 8bit r, g, b values */

struct yuv_pixel {
    unsigned char y, v, u;
};				/* 1 pixel= 3 8bit y, u, v values */
struct yuv_value {
    int		  y, v, u;
};				/* DYUV endoded pixel values */

#endif 	/* !_nmw_image_convert_h */
