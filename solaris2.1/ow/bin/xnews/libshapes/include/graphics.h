#ident "@(#)graphics.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * GRAPHICS.H - Shapes header
 * This header is the main header for USER SHAPES programs.
 * It includes definitions for all Shapes objects.
 */

#ifndef	_GRAPHICS

#ifndef	SH_USER
#define	SH_USER
#endif
#ifndef	WINDOWGRABBER
#define	WINDOWGRABBER
#endif

#undef SCREEN	/* conflicts with Xview */

#include "sh_main.h"
#include "sh_SHAPE.h"		/* SHAPE class */
#include "sh_CTX.h"		/* CONTEXT class */
#include "sh_RAS.h"		/* RASTER class */
#include "sh_CURSOR.h"		/* CURSOR class */
#include "sh_PATH.h"		/* PATH class */
#include "sh_TRANS.h"		/* TRANSFORM class */
#include "sh_CMAP.h"		/* CMAP class */
#include "sh_PAT.h"		/* PATTERN class */
#include "sh_glyph.h"		/* GLYPH objects */
#include "sh_class.h"		/* CLASS handler */
#include "sh_draw.h"		/* Drawing macros */
#include "sh_mpg.h"		/* Multiple planegroup */
/*
 * Window-based raster types
 */
#define RAS_SUNWINDOWS sh_RAS_SUNWINDOWS
#define RAS_XVIEW sh_RAS_XVIEW
#define RAS_X11	sh_RAS_X11
#define RAS_NEWS sh_RAS_NEWS
extern	RASTER	sh_RAS_SUNWINDOWS();
extern	RASTER	sh_RAS_X11();
extern	RASTER	sh_RAS_NEWS();
extern	RASTER	sh_RAS_XVIEW();

#undef SCREEN	/* conflicts with Xview */

#define	_GRAPHICS
#endif	/* _GRAPHICS */
