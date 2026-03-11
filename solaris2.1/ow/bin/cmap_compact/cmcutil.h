/* @(#)cmcutil.h 1.4 90/11/16 */

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

/*
** Definitions shared between several Workspace Color operations
*/

#ifndef CMCUTIL_INCLUDE
#define CMCUTIL_INCLUDE

/*
** Symbols
*/

#define COUNT_PROP_NAME		"XA_COMPACTED_COLORS_COUNT"
#define RETAIN_PROP_NAME	"XA_COMPACTED_COLORS_XID"

/* 
** Note: if you change these, you must also change it in 
** server/cscript/cs_cmap.c.
*/
#define COMPACTED_COLORS_FILE	".owcolors"
#define CMC_MAGIC		0xb0f0
#define CMC_VERSION		0



/*
** Macros
*/

#define WHITE(c)\
	((c)->red == (c)->green && \
	 (c)->red == (c)->blue  && \
	 (c)->red == 0xffff)

#define BLACK(c)\
	((c)->red == (c)->green && \
	 (c)->red == (c)->blue  && \
	 (c)->red == 0x0)

/*
** Types
*/

typedef unsigned long Pixel;


/*
** External Functions
*/

extern void		setprogram();
extern void		fatal_error();
extern Display		*open_display();
extern int		dynamic_indexed_default_visual();
extern char		*comp_colors_filename();
extern int		cmc_write();
extern int		cmc_read();
extern void		cmc_header_write();
extern void		cmc_header_test();
extern void		resource_preserve();
extern void		resource_discard();
extern void		prop_update();

#endif !CMCUTIL_INCLUDE
