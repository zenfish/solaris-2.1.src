/*
 * color table variables and access macros
 *
 * @(#) colortbl.h 24.2 90/10/22 CSCRIPT SMI
 */

#ifdef OBSOLETE

/*
** This file is now obsolete.
*/

extern unsigned char red_map[256];
extern unsigned char green_map[256];
extern unsigned char blue_map[256];
extern unsigned char red_inverse[256];
extern unsigned char green_inverse[256];
extern unsigned char blue_inverse[256];
extern unsigned char gray_inverse[256];
extern unsigned char gray_ramp[256];
extern unsigned char gray_ramp_inverse[256];
extern RASTER *graypattern_map[256];

/* RGB => gray level */
#define	NTSCgray(r,g,b)	((19595*(r)+38470*(g)+7471*(b))>>16)

/* Indexed RGB => pixel */
#define	CMAPindex(r, g, b)	((r) == (g) && (g) == (b) ? gray_inverse[r] \
		: red_inverse[r] + green_inverse[g] + blue_inverse[b])

/* Direct RGB => pixel */
#define	CMAPdirect(vis, r, g, b)\
	(((r) << (vis)->offsetRed)   | \
	 ((g) << (vis)->offsetGreen) | \
	 ((b) << (vis)->offsetBlue))

/* RGB => gray pixel */
#define	NTSCgraypixel(r,g,b)	(gray_ramp_inverse[NTSCgray(r,g,b)])

/* is the pixel 'black'? */
#define	is_black_pixel(pix)	(gray_ramp[pix] < 127)

/* is the pixel completely 'white'? */
#define is_white_tornado_pixel(pix)	(gray_ramp[pix] == 255)

/* use to index into gray pattern table */
#define	gray_pattern_index(pix)	(gray_ramp[pix])

#endif /*OBSOLETE*/
