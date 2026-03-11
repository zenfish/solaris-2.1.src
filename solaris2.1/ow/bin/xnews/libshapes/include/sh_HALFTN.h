#ident "@(#)sh_HALFTN.h	1.3 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * HALFTN.h - HALFTONE object information
 */

#ifndef _SH_CLASS_HALFTN
#define _SH_CLASS_HALFTN

typedef Unsgn8 HALFTN_type;

/* Halftone attributes */
typedef enum
  {
   HALFTONE_WIDTH,
   HALFTONE_HEIGHT,
   HALFTONE_OFFSET,
   HALFTONE_THRESHOLD
  } HALFTN_attr;

/* Halftone operators */
#define HALFTN_OP_Destroy	0 
#define HALFTN_OP_Init		1
#define HALFTN_OPERS		2

#define HTCACHESIZE 4

struct HALFTN_cache {		/* Halftone pattern cache entry */
	RASTER      pattern;		/* A halftone pattern */
	int         grey;		/* The grey level it represents */
	int         lastused;		/* When it was last used */
};

/* Generic Halftone Object Data Structure
 * Overlays private data for all device implementations
 */
struct class_HALFTN
  {
    OBJ_KEY     halftn_key;
    int		w,h;		/* The size of this threshold array */
    int		offset;		/* threshold array length = w*h */
    unsigned char   *threshold;	/* The threshold array as a string */
	/* A cache of recently generated bitmaps for various grey values */
    struct HALFTN_cache htcache[HTCACHESIZE];	
  };

/*
 * HALFTONE operators.
 *
 * HALFTN Create_Halftone(htw, hth)		create HALFTONE object
 * HALFTN Set_Halftone(trans, attr, val)	set halftone attribute
 * Destroy_Halftone(ht)				destroy halftone object
 * Get_Halftone(ht, attr)			get halftone attribute
 * Print_Halftone(ht)				print info of halftone object
 */

#define	Create_Halftone		sh_Create_Halftone
#define	Destroy_Halftone(ht)	Destroy_Obj(ht)
extern HALFTN sh_Create_Halftone();

/*
 * Get_Halftone(ht, attr)
 * Set_Halftone(ht, attr, val)
 * Fast way to access halftone attributes.
 * This macro depends on the "attr" argument being a compile time constant.
*/

#define	Set_Halftone(t,a,v)	CAT(a,set)((HALFTN)(t),v)
#define HT_WIDTHset(t,v)	((t)->w=v)
#define HT_HEIGHTset(t,v)	((t)->h=v)
#define HT_OFFSETset(t,v)	((t)->offset=v)
#define HT_THRESHOLDset(t,v)	((t)->threshold=v)

#define	Get_Halftone(t,a)	CAT(a,get)((HALFTN)(t))
#define HT_WIDTHget(t)		((t)->w)
#define HT_HEIGHTget(t)		((t)->h)
#define HT_OFFSETget(t)		((t)->offset)
#define HT_THRESHOLDget(t)	((unsigned char *)(t)->threshold)

#endif  /* _SH_CLASS_HALFTN */

