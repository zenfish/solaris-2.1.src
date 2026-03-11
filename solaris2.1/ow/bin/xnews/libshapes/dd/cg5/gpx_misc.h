/*
 * @(#)gpx_misc.h	1.8 12/18/89	Copyright (c) 1988 Sun Microsystems, Inc.
 */
#ifndef _GPX_MISC
/***
 *
 * GPX_MISC.H - GPX miscellaneous definitions
 *
 ***/

#include "gpx.h"	/* included for all GPX defines	*/
#include <sh_class.h>	/* included for GET_KEY define	*/

extern  GPX             cg5_context;
extern  GPX_CUR		cg5_curs_context;
extern	RASTER		cg5_ras;
extern	CONTEXT		cg5_ctx;
extern  RND_FUNC        cg5_fill_shape[];
extern	RND_FUNC	fb_fill_shape[];
extern	RND_FUNC	fb_copy_fun[];

#define	INVALIDATE_CLIP_KEY(r)	if(r)r->ras_clip_key = GET_KEY();

#define GPX_VP_RASTER	0x0000	/* set GPX_VP_OFFSET to screen RASTER origin */
#define GPX_VP_SCREEN	0x0001	/* set GPX_VP_OFFSET to screen origin */
#define GPX_ROP		0x0002	/* set global pixel operation	*/
#define GPX_COL		0x0004	/* set global foreground color	*/
#define GPX_BCOL	0x0008	/* set global background color	*/
#define GPX_TX_ORIGIN	0x0010	/* set global texture origin	*/
#define GPX_FSTYLE	0x0020	/* set global fill style	*/
#define GPX_FRASTER	0x0040	/* set global fill texture	*/
#define GPX_PLANES	0x0080	/* set global bit planes	*/
#define GPX_ATTR_MASK	0x00fe	/* set all global attributes	*/

#define GPX_CURS_MAX_X  64      /* GPX microcode supports this size of */
#define GPX_CURS_MAX_Y  64      /* cursor */

#define GPX_CURS_ON     1       /* enable cursor drawing */
#define GPX_CURS_OFF    0       /* disable cursor drawing */

#define _GPX_MISC
#endif /* _GPX_MISC */
