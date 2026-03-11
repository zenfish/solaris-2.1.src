#ident "@(#)m1Cmap.c	23.7 91/07/07 LIBSHAPES/DD SMI"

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


/****
 *
 *	 @@@   @   @   @@@   @@@@
 *	@      @@ @@  @   @  @   @
 *	@      @ @ @  @@@@@  @@@@
 *	@      @   @  @   @  @
 *	 @@@   @   @  @   @  @
 *
 *	CMAP Object Operators
 *
 ****/
#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "di/cmap.h"


/****
 *
 * apply_cmap_ind_1(rasobj, col)
 *
 ****/
static
apply_cmap_ind_1(cmap, col)	/* 1 bit FB with software color map */
/*    --needs--			 */
	CMAP	cmap;
FAST	COLOR	*col;
{
	 return Get_Col_Index(col);
}

/****
 *
 * Init_Cmap(cmap)
 * Initialize depth 1 color map.
 *
 * returns:
 *   Object ID of CMAP
 *   NULL upon error
 *
 ****/
/*ARGSUSED*/
static CMAP
init_cmap1(cmap,root,input)
	CMAP	cmap;
    	OBJID	root;
	COL_type input;
{
	cmap->cmap_depth = 2;
	cmap->cmap_apply_func = apply_cmap_ind_1;
	return (cmap);
}

/****
 *
 * functions for depth 1 CMAP operations
 *
 ****/
	CLASS_OPER sh_Ops_Cmap1[] = {
(CLASS_OPER)	NULL,		/* destroy */
(CLASS_OPER)	init_cmap1,	
(CLASS_OPER)	NULL,		/* get */
(CLASS_OPER)	NULL,		/* set */
(CLASS_OPER)	NULL,		/* print */
(CLASS_OPER)	NULL,		/* install */
(CLASS_OPER)	NULL,		/* remove */
(CLASS_OPER)	NULL,
(CLASS_OPER)	NULL,
};
