#ident "@(#)shapes.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * SHAPES.H - Shapes header
 * This header is the main header for USER programs. It includes
 * definitions for all Shapes objects.
 * 
 * Compile time flags:
 *
 *  SH_DRAW_FUNC implements the drawing operators using
 *      the main operator function table in the CONTEXT.
 *      This is slower than the default which defines them
 *      as macros, but allows the drawing operators to be overridden.
 */

#ifndef	_SHAPES
#include "sh_main.h"
#include "sh_class.h"		/* CLASS handler */
#include "sh_SHAPE.h"		/* SHAPE class */
#include "sh_CTX.h"		/* CONTEXT class */
#include "sh_RAS.h"		/* RASTER class */
#include "sh_CURSOR.h"		/* CURSOR class */
#include "sh_PATH.h"		/* PATH class */
#include "sh_TRANS.h"		/* TRANSFORM class */
#include "sh_CMAP.h"		/* CMAP class */
#include "sh_PAT.h"		/* PATTERN class */
#include "sh_HALFTN.h"		/* HALFTONE macros */
#include "sh_CT.h"		/* CT class */
#include "sh_glyph.h"		/* GLYPH objects */
#include "sh_draw.h"		/* Drawing macros */
#define	_SHAPES
#endif	/* _SHAPES */
