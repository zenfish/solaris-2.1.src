#ident "@(#)sh_color.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * COLOR.H - Shapes COLOR structures and macros
 * This file depends on sh_point.h for sh_path_op
 */

#ifndef	_SH_COLOR

/*
 * COLOR object
 * A color object can represent a color map index or it can
 * be broken up into a type and RGB or HSV components.
 * The type will be COL_INDEX if it is a color map index and
 * COL_RGB or COL_HSV to indicate an RGB or HSV format.
 * The first part of all COLOR structures (the dd and t fields)
 * match the PATH_ITEM_TYPE definition in sh_PATH.h so that all
 * path items have a common header.
 *
 * The contents of the COLOR, COLOR_RGB, COLOR_HSV and
 * COLOR_INDEX structures are NOT PUBLIC! The user should only
 * access them via the macros because they may be different
 * for different devices!
 *
 * COLOR *Color_Index((COLOR *) c, n)
 * Initialize a color object from an integer index
 * to be of type COLOR_INDEX
 *
 * COLOR *Color_RGB((COLOR *) c, r, g, b)
 * Initialize a color object from its RGB components
 * to be of type COLOR_RGB
 *
 * COLOR *Color_HSV((COLOR *) c, h, s, v)
 * Initialize a color object from its HSV components
 * to be of type COLOR_HSV
 *
 * COL_type Color_Type((COLOR *) c)
 * Returns the type of the color object
 *
 * Get_Col_Index((COLOR *) c, n)
 * Assigns the index associated with the color object to N.
 * N must be an lref and C must reference a COL_INDEX type.
 *
 * Get_Col_RGB((COLOR *) c, r, g, b)
 * Assigns the RGB components associated with the color object
 * to R, G, B. R,G,B must be a lrefs and C must reference
 * a COL_RGB type. The values returned will be float 0. - 1.
 *
 * Get_Col_HSV((COLOR *) c, h, s, v)
 * Assigns the HSV components associated with the color object
 * to H, S, V. H,S,V must be a lrefs and C must reference
 * a COL_HSV type. The values returned will be float 0. - 1.
 *
 */
typedef short COL_type;

typedef  struct
  {
#ifdef  LITTLEENDIAN
   COL_type       t;
   unsigned short dd;
#else   /* LITTLEENDIAN */
   unsigned short dd;
   COL_type	  t;
#endif  /* LITTLEENDIAN */
   unsigned char  a, b, g, r;
  } COLOR_RGB;

typedef  struct
  {
#ifdef  LITTLEENDIAN
   COL_type       t;
   unsigned short dd;
#else   /* LITTLEENDIAN */
   unsigned short dd;
   COL_type	  t;
#endif  /* LITTLEENDIAN */
   unsigned char  a, v, s, h;
  } COLOR_HSV;

typedef  struct
  {
#ifdef  LITTLEENDIAN
   COL_type       t;
   unsigned short dd;
#else   /* LITTLEENDIAN */
   unsigned short dd;
   COL_type	  t;
#endif  /* LITTLEENDIAN */
   unsigned long  i;
  } COLOR_INDEX;

typedef union
  {
   COLOR_RGB c_rgb;
   COLOR_HSV c_hsv;
   COLOR_INDEX c_index;
  } COLOR;

#define	Color_Type(C) (((COLOR *) (C))->c_rgb.t)
#define	Color_Index(C, n) (((COLOR *) (C))->c_rgb.t = COL_INDEX,\
		((COLOR *) (C))->c_index.i = (n), C)
#define	Color_RGB(C, R, G, B) (((COLOR *) (C))->c_rgb.t = COL_RGB,\
		((COLOR *) (C))->c_rgb.a = 0,\
		((COLOR *) (C))->c_rgb.r = (R) * 255,\
		((COLOR *) (C))->c_rgb.g = (G) * 255,\
		((COLOR *) (C))->c_rgb.b = (B) * 255, C)
#define	Color_HSV(C, H, S, V) (((COLOR *) (C))->c_hsv.t = COL_HSV,\
		((COLOR *) (C))->c_rgb.a = 0,\
		((COLOR *) (C))->c_hsv.h = (H) * 255,\
		((COLOR *) (C))->c_hsv.s = (S) * 255,\
		((COLOR *) (C))->c_hsv.v = (V) * 255, C)

#define	Get_Col_Type(C) (((COLOR *) (C))->c_rgb.t)
#define	Get_Col_Index(C) (((COLOR *) (C))->c_index.i)
#define	Get_Col_RGB(C, R, G, B) (((R) = ((COLOR *) (C))->c_rgb.r / 255.), \
		((G) = ((COLOR *) (C))->c_rgb.g / 255.), \
		((B) = ((COLOR *) (C))->c_rgb.b / 255.))
#define	Get_Col_HSV(C, H, S, V) (((H) = ((COLOR *) (C))->c_hsv.h / 255.), \
		((S) = ((COLOR *) (C))->c_hsv.s / 255.), \
		((V) = ((COLOR *) (C))->c_hsv.v / 255.))


#define	Color_RGB_8bit(C, R, G, B) (((COLOR *) (C))->c_rgb.t = COL_RGB,\
		((COLOR *) (C))->c_rgb.a = 0,\
		((COLOR *) (C))->c_rgb.r = (R),\
		((COLOR *) (C))->c_rgb.g = (G),\
		((COLOR *) (C))->c_rgb.b = (B), C)

/*-
 * FROM JAG:
 * 
 * When converting to a grey value from RGB, equal weighting of the
 * primaries is NOT the right thing to do, unless the viewers of your
 * images are members of some species that has uniform response across
 * the visible spectrum, unlike homo sapiens.
 *
 * Humans see 1 watt of green light energy as being somewhat brighter than 1
 * watt of red, and very much brighter than 1 watt of blue.  The science of
 * colourimetry began to flourish in 1931, when the CIE standardized a
 * statistical entity called the "standard observer".  This includes a
 * standard spectral luminance response defined numerically as a function of
 * wavelength.  It is from this data that the factors which are used in
 * colour television are derived:  .587 for green, .299 for red, and
 * .114 for blue.
 *
 * The particular factors depend on the wavelengths or chromaticities
 * that you call red, green, and blue:  there is wide disparity in these
 * choices.  For computer graphics and television, the luminance factors
 * depend on the chromaticity coordinates of the phosphors of your CRT.
 * There are compromises in the choice of phosphor primaries, but it turns
 * out that the NTSC did a spectacularly good job of selecting primaries.
 * The luminance coefficients 0.299 for red, 0.114 for blue, and 0.587 for
 * green are unquestionably the best values to use, unless you know your
 * phoshphors intimately.
 *
 * In the interests of performance, NeWS approximates these three
 * coefficients as
 * 	for red:	19595/65536 = .2989959716
 * 	for green:	38470/65536 = .5870056152
 * 	for blue:	 7471/65536 = .1139984130
 *
 * These were chosen so that integer multiplies & shifts could be used, and
 * so that they add up to 1: 7471+38470+19595 = 65536
 *
 */

#define NTSC_RED_COEFF		19595
#define NTSC_GREEN_COEFF	38470
#define NTSC_BLUE_COEFF		7471
#define NTSC_SHIFT_COUNT	16
		
/* 8-bit RGB => gray level */
#define	NTSCgray(r,g,b)	((int)(NTSC_RED_COEFF * (r) + NTSC_GREEN_COEFF * (g) + \
				NTSC_BLUE_COEFF*(b))>>NTSC_SHIFT_COUNT)

/* Used in color -> monochrome conversion for cursors */
#define SH_COLOR_WHITE_THRESHOLD	128

#define	_SH_COLOR
#endif	/* _SH_COLOR */

