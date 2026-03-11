/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)MaskAndRop.cc 1.11     92/10/23 SMI"             


#include <stdio.h>
#include <math.h>
#include "xgl/xgl.h"
#include "xgli/utils.h"



/*
 * From XGL 2.0 rut_rops.c :
 *  		Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * Rop and planemask operations combined into one routine
 */

/* Call sequence: src_pix, dest_pix, dest_plane_mask */
static Xgl_usgn32 mask_n_rop_clear(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_nor(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_and_inverted(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_copy_inverted(Xgl_usgn32, Xgl_usgn32,Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_and_reversed(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_invert(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_xor(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_nand(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_and(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_equiv(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_noop(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_or_inverted(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_copy(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_or_reversed(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_or(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);
static Xgl_usgn32 mask_n_rop_set(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);

void
XgliUtGetMaskAndRopFunc(Xgl_rop_mode     rop,
                        Xgl_usgn32 (**func)(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32)
		)
{
  switch (rop) {
    case XGL_ROP_CLR:
      *func = mask_n_rop_clear;
      break;
      
    case XGL_ROP_NOR:
      *func = mask_n_rop_nor;
      break;
      
    case XGL_ROP_AND_INVERTED:
      *func = mask_n_rop_and_inverted;
      break;
      
    case XGL_ROP_COPY_INVERTED:
      *func = mask_n_rop_copy_inverted;
      break;
      
    case XGL_ROP_AND_REVERSE:
      *func = mask_n_rop_and_reversed;
      break;
      
    case XGL_ROP_INVERT:
      *func = mask_n_rop_invert;
      break;
      
    case XGL_ROP_XOR:
      *func = mask_n_rop_xor;
      break;
      
    case XGL_ROP_NAND:
      *func = mask_n_rop_nand;
      break;
      
    case XGL_ROP_AND:
      *func = mask_n_rop_and;
      break;
      
    case XGL_ROP_EQUIV:
      *func = mask_n_rop_equiv;
      break;
      
    case XGL_ROP_NOOP:
      *func = mask_n_rop_noop;
      break;
      
    case XGL_ROP_OR_INVERTED:
      *func = mask_n_rop_or_inverted;
      break;
      
    case XGL_ROP_COPY:
      *func = mask_n_rop_copy;
      break;
      
    case XGL_ROP_OR_REVERSE:
      *func = mask_n_rop_or_reversed;
      break;
      
    case XGL_ROP_OR:
      *func = mask_n_rop_or;
      break;
      
    case XGL_ROP_SET:
      *func = mask_n_rop_set;
      break;
  }
  return;
}

/*
 * Rop and Plane maskfunctions
 *
 */

static Xgl_usgn32
mask_n_rop_clear(Xgl_usgn32        ,                  /*source pixel */
		 Xgl_usgn32	  dpix,                  /*destination pixel address */
		 Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* sets the bits in the enabled planes to zero */
    return (~dpln & dpix);
}
 
static Xgl_usgn32
mask_n_rop_and(Xgl_usgn32        spix,                  /*source pixel */
	       Xgl_usgn32        dpix,                  /*destination pixel address */
	       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise anding on source and destination */
    return ((~dpln & dpix) | (dpln & dpix & spix));
}
 
static Xgl_usgn32
mask_n_rop_and_reversed(Xgl_usgn32        spix,                  /*source pixel */
			Xgl_usgn32        dpix,                  /*destination pixel address */
			Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise anding on source and 1s complement of destination */
    return ((~dpln & dpix) | (~dpix & spix & dpln));
}
 
 
static Xgl_usgn32
mask_n_rop_copy(Xgl_usgn32        spix,                  /*source pixel */
		Xgl_usgn32        dpix,                  /*destination pixel address */
		Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* write source to destination */
    return ( (~dpln & dpix) | (spix & dpln) );
}
 
static Xgl_usgn32
mask_n_rop_and_inverted(Xgl_usgn32        spix,                  /*source pixel */
			Xgl_usgn32        dpix,                  /*destination pixel address */
			Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise anding on 1s complement of source and destination */
    return ((~dpln & dpix) | (~spix & dpln & dpix));
}

static Xgl_usgn32
mask_n_rop_noop(Xgl_usgn32       ,                  /*source pixel */
		Xgl_usgn32       dpix,                  /*destination pixel address */
		Xgl_usgn32       )                   /*destination planemask */
{
    /* write dest to destination */
    return (dpix);
}

static Xgl_usgn32
mask_n_rop_xor(Xgl_usgn32        spix,                  /*source pixel */
	       Xgl_usgn32        dpix,                  /*destination pixel address */
	       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise xor on  source and destination */
    return ((~dpln & dpix) | ((spix ^ dpix) & dpln) );
}

static Xgl_usgn32
mask_n_rop_or(Xgl_usgn32        spix,                  /*source pixel */
	      Xgl_usgn32        dpix,                  /*destination pixel address */
	      Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise or on  source and destination */
    return ((~dpln & dpix) | ((spix | dpix) & dpln) );
}


static Xgl_usgn32
mask_n_rop_nor(Xgl_usgn32        spix,                  /*source pixel */
	       Xgl_usgn32        dpix,                  /*destination pixel address */
	       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise nor on  source and destination */
    return ((~dpln & dpix) | ((~(spix | dpix)) & dpln));
}

static Xgl_usgn32
mask_n_rop_equiv(Xgl_usgn32        spix,                  /*source pixel */
		 Xgl_usgn32        dpix,                  /*destination pixel address */
		 Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise equivalence on  source and destination */
    return ((~dpln & dpix) | ((~(spix ^ dpix)) & dpln) );
}

static Xgl_usgn32
mask_n_rop_invert(Xgl_usgn32       ,                  /*source pixel */
		  Xgl_usgn32        dpix,                  /*destination pixel address */
		  Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise not on destination */
    return ((~dpln & dpix) | (~dpix & dpln));
}

static Xgl_usgn32
mask_n_rop_or_reversed(Xgl_usgn32        spix,                  /*source pixel */
		       Xgl_usgn32        dpix,                  /*destination pixel address */
		       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise or of source and not of destination */
    return ((~dpln & dpix) | ((spix | ~dpix) & dpln));
}

static Xgl_usgn32
mask_n_rop_copy_inverted(Xgl_usgn32        spix,                  /*source pixel */
			 Xgl_usgn32        dpix,                  /*destination pixel address */
			 Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* write not of src on destination */
    return ((~dpln & dpix) | (~spix & dpln));
}

static Xgl_usgn32
mask_n_rop_or_inverted(Xgl_usgn32        spix,                  /*source pixel */
		       Xgl_usgn32        dpix,                  /*destination pixel address */
		       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise or of not source and destination */
    return ((~dpln & dpix) | ((~spix | dpix) & dpln));
}

static Xgl_usgn32
mask_n_rop_nand(Xgl_usgn32        spix,                  /*source pixel */
		Xgl_usgn32        dpix,                  /*destination pixel address */
		Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* bitwise not of source and destination */
    return ((~dpln & dpix)|(~(spix & dpix) & dpln));
}

static Xgl_usgn32
mask_n_rop_set(Xgl_usgn32        ,                  /*source pixel */
	       Xgl_usgn32        dpix,                  /*destination pixel address */
	       Xgl_usgn32       dpln)                   /*destination planemask */
{
    /* set bits in destination */
    return ((~dpln & dpix)|(0xffffffff & dpln));
}
