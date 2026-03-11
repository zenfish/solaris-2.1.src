/*
 * overscan.h
 *
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#define	DFLT_OSCAN_SHRINK	11	/* percent */
#define	OSCAN_PROPNAME		"overscan"

typedef	struct	{ int rLeft, rTop, rWidth, rHeight } sizeRect;

#ifdef	OVERSCANINIT
int		oscan_size = 0;		/* Percent of screen to shrink */
sizeRect	oscan_rect = { -1, -1, -1, -1 };
#else
extern	int		oscan_size;
extern	sizeRect	oscan_rect;
#endif
