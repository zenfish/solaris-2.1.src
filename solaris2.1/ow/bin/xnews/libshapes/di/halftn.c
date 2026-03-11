#ident "@(#)halftn.c	1.8 91/07/07 LIBSHAPES/DI SMI"  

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
 *	@   @   @@@   @      @@@@@  @@@@@   @@@   @   @  @@@@@
 *	@   @  @   @  @      @        @    @   @  @@  @  @     
 *	@@@@@  @@@@@  @      @@@@     @    @   @  @ @ @  @@@@@   
 *	@   @  @   @  @      @        @    @   @  @  @@  @   
 *	@   @  @   @  @@@@@  @        @     @@@   @   @  @@@@@
 *
 *	HALFTONE - Object Operators
 *
 ****/
#include <math.h>
#include <varargs.h>
#include "di/shapes.h"
#include "sh_fract.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_HALFTN.h"
#ifdef	SH_USER
#include "sh_palloc.h"
#include "sh_memaccount.h"
#else	/* SH_USER */
#include <palloc/palloc.h>
#include <palloc/memaccount.h>
#endif	/* SH_USER */

static HALFTN init_halftone();

/****
 * Create_Path(dim, root)
 * Creates and initializes a HALFTN object.
 *
 * returns:
 *   HALFTN object ID or NULL on error.
 ****/
HALFTN
sh_Create_Halftone(dim, root)
	COORD_2D *dim;
	OBJID	root;
{
FAST    HALFTN	ht;

        if (ht = (HALFTN) New_Obj(CLASS_HALFTN, 0)) {
	    if (root)
		Set_Obj(ht, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	    init_halftone(ht, dim);
	    Use_Obj(ht);	    
	}
	return (ht);
}

/****
 *
 * init_halftone(ht, htw, hth)
 * Generic HALFTONE initialization routine.
 *
 * returns:
 *   HALFTN object handle (successful initialization)
 *   NULL (unsuccessful initialization)
 *
 ****/
static HALFTN
init_halftone(ht, dim)
/*    --needs--				 */
FAST	HALFTN	    ht;
FAST	COORD_2D    *dim;
{
    register int n;
    struct HALFTN_cache *htcache;

    ht->halftn_key = GET_KEY();
    ht->offset = 0;
    if (dim != NULL){
	ht->w = dim->x;
	ht->h = dim->y;
	ht->threshold = (unsigned char *) palloc(NULL, ht->w*ht->h);	
	MA_create(sh_shapes_family,22,ht->w*ht->h);
    } else {
	ht->w = ht->h = 0;
	ht->threshold = (unsigned char *)NULL;
    }
    htcache = ht->htcache;
    for (n=0; n <HTCACHESIZE; ++n) {
	    htcache->grey = -1;
	    htcache->lastused = 0;
	    htcache->pattern = 0;
	    ++htcache;
    }
    return (ht);
}

/****
 *
 * Destroy_Halftone(trans)
 * Destroys the given halftone object.
 * (Transform does not have any allocated data so do nothing.)
 *
 ****/
static void
destroy_halftone(ht) 
/*    --needs--			 */
FAST	HALFTN ht;		/* halftone objects */
{ 
    int i;
    if (ht->threshold) {
	MA_destroy(sh_shapes_family,22,ht->w*ht->h);
	pfree(ht->threshold);
    }
    ht->threshold = NULL;
    for (i=0; i<HTCACHESIZE; i++) {
	if (ht->htcache[i].pattern) {
	    Destroy_Raster(ht->htcache[i].pattern);	
	    ht->htcache[i].pattern = NULL;
	}
    }
}

CLASS_OPER sh_Ops_Halftone[HALFTN_OPERS] = {
	(CLASS_OPER)	destroy_halftone,
	(CLASS_OPER)	init_halftone,
};


