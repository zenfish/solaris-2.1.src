/* @(#)mmimage.h 2.11 89/10/02 Copyright 1988 Sun Microsystems	 */

#ifndef	_nmw_mmimage_h
#define	_nmw_mmimage_h

#include "c_varieties.h"


/*
 * The header struct for images.  All images have this data.
 * 
 * Fields:
 *	width:	Width of the image in pixels.
 *	height:	Height of the image.
 *	depth:	Depth of the image -- number of bits per pixel.
 *	x_ratio, y_ratio:	Aspect ratio of the raster image.
 */

typedef struct {
	unsigned short  width;	/* width of image */
	unsigned short  height;	/* height of image */
	unsigned short  depth;	/* depth of image in bits */
	unsigned long	size;	/* the size of the image in bytes */
	unsigned short  x_ratio, y_ratio;	/* aspect ratio of pixels */
} Img_basic_subhdr;

/*
 * Grayscale Images:
 *  
 *	Grayscale images all contain the basic image subheader
 *  	as well as a grayscale model and compression type.
 */
typedef enum {
	MM_IM_MDL_GRY,		/* Grayscale */
	MM_IM_MDL_BIN,		/* Binary */
} Img_gray_model;

typedef enum {
	MM_IM_CMP_NONE,		/* No compression */
	MM_IM_CMP_DCT,		/* Discrete Cosine Transform */
	MM_IM_CMP_MH,		/* Group 3 - Modified Huffman  */
	MM_IM_CMP_MR,		/* Group 3 - Modified READ  */
	MM_IM_CMP_MMR,		/* Group 4 - Modified Modified READ  */
	MM_IM_CMP_RL,		/* Std. Run Length */
	MM_IM_CMP_RS,		/* Reed Solomon */
} Img_gray_compress;

typedef struct {
	Img_basic_subhdr	basic_info;	/* all the standard image info */
	Img_gray_model		gray_model;
	Img_gray_compress	gray_compress;
} Img_gray_subhdr;

/*
 * Grayscale images with LUTs 
 *
 *	LUT images have all the grayscale image information and a look-up
 *	table.
 *
 *	table_offset:	The offset of the first entry of this image
 *				table in some "master" image table.
 *	table_size:	The size of this clut in bytes.
 */

typedef struct {
	Img_gray_subhdr		gray_info;	/* all the standard gray info */
	unsigned short		table_offset;
	unsigned long		table_size;
} Img_lut_subhdr;

/*
 * Binary images
 *
 *	Binary images have all the grayscale image information and a dither
 *	pattern.
 */
typedef enum {
	MM_IM_DITH_2x2,		/* 2x2 dither pattern */ 
	MM_IM_DITH_4x4,		/* 4x4 dither pattern */ 
 	MM_IM_DITH_5x5,		/* 5x5 dither pattern */ 
	MM_IM_DITH_6x6,		/* 6x6 dither pattern */ 
	MM_IM_DITH_8x8,		/* 8x8 dither pattern */
	MM_IM_DITH_4x4S,	/* 4x4 spiral dither pattern */
} Img_gray_dither;

typedef struct {
	Img_gray_subhdr		gray_info;	/* all the standard gray info */
	Img_gray_dither		dither_pattern;  /* dither pattern */
} Img_binary_subhdr;

/* 
 * RGB Images: 
 *
 * 	RGB images have all the normal image information and 
 *	"color model" information to tell how the image is encoded.  
 */
 
/*
 * There are many color models in use; these are some of the common
 * models.
 */

typedef enum {
	MM_IM_MDL_RGB,		/* Red, Green, Blue */
	MM_IM_MDL_HSB,		/* Hue, Saturation, Brightness */
	MM_IM_MDL_CIE,		/* International standard */
	MM_IM_MDL_CMY,		/* Cyan, Magenta, Yellow */
	MM_IM_MDL_RGBA,	/* RGB with Alpha (transparency) */
} Img_rgb_model;

typedef struct {
	Img_basic_subhdr	basic_info;	/* all the standard image info */
	Img_rgb_model		rgb_model;
} Img_rgb_subhdr;

/*
 * CLUT Images:
 *
 *	CLUT images have all the RGB image information and a color look-up
 *	table.
 *
 *	table_offset:	The offset of the first entry of this image
 *				table in some "master" image table.
 *	table_size:	The size of this clut in bytes.
 */

typedef struct {
	Img_rgb_subhdr		rgb_info;	/* all the standard rgb info */
	unsigned short		table_offset;
	unsigned long		table_size;
} Img_clut_subhdr;

/*
 * RL Images:
 *
 *	RL (Run Length encoded) images have the same format
 *	as CLUT images.  The actual data is compressed, however.
 */
typedef Img_clut_subhdr Img_rl_subhdr;

/*
 * YUV Images:
 *
 * 	YUV images have all the normal image information and
 *	"color model" information to tell how the image is encoded.
 */
 

typedef enum {
	MM_IM_MDL_YUV,		/* Luminance and chrominance */
	MM_IM_MDL_YIQ,		/* more Luminance and chrominance */
} Img_yuv_model;

typedef struct {
	Img_basic_subhdr	basic_info;	/* all the standard image info */
	Img_yuv_model		yuv_model;
} Img_yuv_subhdr;

/*
 * DYUV Images:
 *
 *	DYUV images have all the YUV image information and an initial
 *	YUV table.
 *
 *	table_size:	The size of the YUV initial table in bytes.
 */

typedef struct {
	Img_yuv_subhdr		yuv_info;	/* all the standard yuv info */
	unsigned long		table_size;
} Img_dyuv_subhdr;


typedef struct {
	unsigned	subtype;
	union {
	    Img_basic_subhdr	basic;
	    Img_rgb_subhdr	rgb;
	    Img_clut_subhdr	clut;
	    Img_rl_subhdr	rl;
	    Img_yuv_subhdr	yuv;
	    Img_dyuv_subhdr	dyuv;
	}		subhdr;
} Img_subhdr;

#define img_basic_subhdr	subhdr.basic
#define img_rgb_subhdr		subhdr.rgb
#define img_clut_subhdr		subhdr.clut
#define img_rl_subhdr		subhdr.rl
#define img_yuv_subhdr		subhdr.yuv
#define img_dyuv_subhdr		subhdr.dyuv

/*
 * Define the various image subtypes:
 */
#define IMG_BASIC_FT		0
#define IMG_RGB_FT		1
#define IMG_CLUT_FT		2
#define IMG_RL_FT		3
#define IMG_YUV_FT		4
#define IMG_DYUV_FT		5
#define IMG_MAX_FT		5

/*
 * Define the versions
 */
#define IMG_VERS	1
#define IMG_RGB_VERS	1
#define IMG_CLUT_VERS	1
#define IMG_RL_VERS	1
#define IMG_YUV_VERS	1
#define IMG_DYUV_VERS	1

EXTERN_FUNCTION (int img_print,		(FILE *, MM_FILE *));
EXTERN_FUNCTION (int img_is_kind_of,	(Mm_filetype, unsigned));
#ifndef IMG_INTERNAL
EXTERN_FUNCTION (int _img_vers_get_subhdr,	(MM_FILE *, Img_subhdr *,
	unsigned, DOTDOTDOT));
EXTERN_FUNCTION (int _img_vers_set_subhdr,	(MM_FILE *, Img_subhdr *,
	unsigned, DOTDOTDOT));
#endif

/* Get or set an image subhdr given a Img_subhdr struct pointer.
 * Look at fp to determine the correct type.
 * By using the macros, the user doesn't need to worry about the
 * version numbers - they are added by the macro automatically.
 */

#define _ALL_IMG_VERS IMG_MAX_FT, IMG_VERS, IMG_RGB_VERS, IMG_CLUT_VERS, \
		IMG_RL_VERS, IMG_YUV_VERS, IMG_DYUV_VERS
#define img_get_subhdr(fp, p) _img_vers_get_subhdr(fp, p, _ALL_IMG_VERS)
#define img_set_subhdr(fp, p) _img_vers_set_subhdr(fp, p, _ALL_IMG_VERS)

#define img_is_kind_of_image(type)	img_is_kind_of(type, IMG_BASIC_FT)
#define img_is_kind_of_rgb(type)	img_is_kind_of(type, IMG_RGB_FT)
#define img_is_kind_of_clut(type)	img_is_kind_of(type, IMG_CLUT_FT)
#define img_is_kind_of_rl(type)		img_is_kind_of(type, IMG_RL_FT)
#define img_is_kind_of_yuv(type)	img_is_kind_of(type, IMG_YUV_FT)
#define img_is_kind_of_dyuv(type)	img_is_kind_of(type, IMG_DYUV_FT)


#endif	_nmw_mmimage_h
