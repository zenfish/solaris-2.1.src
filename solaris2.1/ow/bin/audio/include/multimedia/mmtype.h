/*      @(#)mmtype.h 1.12 89/08/21 Copyright 1988 Sun Microsystems	*/

#ifndef _nmw_mmtype_h
#define _nmw_mmtype_h

/*
 * mmtype.h - This header file defines the Multi-Media type information.
 *
 */


/*
 * The multi-media file types.  Do not change the order of the elements
 * in the enumeration!
 */
typedef enum {
	MM_INTERNAL_FT = 0,	/* Reserved for internal MM usage only */
	MM_REF_FT = 1,		/* Reference files (no data allowed) */
	MM_IMAGE_FT = 2,	/* Image files */
	MM_AUDIO_FT = 3,	/* Audio files */
	MM_DATA_FT = 4,		/* Generic Data - no assumptions made! */
} Mm_major_filetype;

/*
 * A Multi-Media file has a type that is split into two pieces for ease
 * of administration and for "scoping".  Within each "major" filetype
 * the minor filetypes are unique.
 */
typedef struct {
	Mm_major_filetype	mm_major_filetype;
	int			mm_minor_filetype;
} Mm_filetype;

#endif /*!_nmw_mmtype_h*/
