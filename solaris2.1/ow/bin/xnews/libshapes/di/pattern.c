#ident "@(#)pattern.c	23.8 92/01/27 LIBSHAPES/DI SMI"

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
 *	@@@@    @@@  @@@@@  @@@@@  @@@@@  @@@@   @   @
 *	@   @  @   @   @      @    @      @   @  @@  @
 *	@@@@   @@@@@   @      @    @@@@   @@@@   @ @ @
 *	@      @   @   @      @    @      @  @   @  @@
 *	@      @   @   @      @    @@@@@  @   @  @   @
 *
 *	PATTERN manipulation routines
 *
 ****/
#include "di/shapes.h"
#include "sh_PAT.h"

/****
 *
 * Create_Pat(type, data)
 * Temp_Pat(type, data)
 * Create a PATTERN object. These are macro calls to Create_Obj/Temp_Obj.
 *
 * Init_Obj(pat, type, data)
 * Create line pattern object. The TYPE of the pattern may be:
 *   PAT_RANGE, PAT_RANGE_FLOAT
 *	PATTERN is a floating point array of ranges, telling how many units
 *	are on and off along the vector. A negative word terminates.
 *   PAT_RANGE_FRACT
 *	PATTERN is a fract point array of ranges, telling how many units
 *	are on and off along the vector. A negative word terminates.
 *
 * returns:
 *   Object ID of pattern
 *   NULL if no pattern can be created
 *
 * notes:
 * Init_Obj on a PATTERN object always calls the generic
 * PATTERN initialization routine in this module - init_pat.
 * Patterns are maintained internally as fract; if you pass
 * PAT_RANGE_FLOAT it is immediately converted to PAT_RANGE_FRACT.
 *
 ****/
static PATTERN
init_pat(pat, type, data)
/*    --needs--			 */
	PATTERN	pat;		/* pattern object */
	PAT_type type;		/* pattern type */
	float	*data;		/* -> pattern data */
{
/*    --uses--			 */
FAST	Unsgn16	s;
FAST 	float   *flptr;
FAST 	fract   *frptr;
#ifndef SH_NO_SMC
	pat->PAT_BIT_DATA = 0;
	pat->PAT_BIT_LENGTH = 0;
	pat->pat_bit_alloc_length = 0;
#endif /*SH_NO_SMC*/
	if ((type != PAT_RANGE) && 
	    (type != PAT_RANGE_FLOAT) && 
	    (type != PAT_RANGE_FRACT)) 
	  {
	   Destroy_Obj(pat);
	   Error_Internal(SH_PAT_BAD_TYPE,
		"Create_Pat: Illegal pattern type or data.");
	   return (NULL);
	  }
	pat->PAT_OFFSET = 0;
	pat->PAT_SIZE = 0;
	pat->PAT_TYPE = PAT_RANGE_FRACT;
	if (data == NULL)
	  {
	   pat->PAT_DATA[0] = fracti(-1);
	   return (pat);
	  }
/*
 * Determine pattern size
 */
	s = 0;
	switch (type)
	  {
	   case PAT_RANGE:
           flptr = (float *) data;
	   while (*flptr++ >= 0) ++s;
	   pat->PAT_SIZE = s++;
	   s *= sizeof(float);
	   break;

	   case PAT_RANGE_FRACT:
           frptr = (fract *) data;
           while (*frptr++ >= 0) ++s; 
	   pat->PAT_SIZE = s++;
           s *= sizeof(fract); 
	   break;
	  }
/*
 * resize data area
 */
	if (!(pat = (PATTERN) Size_Obj(pat, sizeof(struct class_PAT) + s)))
	  {
	   Error_Internal(SH_PAT_CREATE,
		"Create_Pat: Cannot create pattern.");
	   Destroy_Obj(pat);
	   return (NULL);
	  }
/*
 * copy data (convert to fract if necessary)
 */
	switch (type)
	  {
	   case PAT_RANGE:
	   frptr = (fract *) pat->PAT_DATA;
	   while (*data >= 0)
	     {
	      *frptr++ = fractf(*data);
	      data++;
	     }
	   *frptr = fracti(*data);
	   break;

	   case PAT_RANGE_FRACT:
	   xnewscopy(pat->PAT_DATA, data, s);
	   break;
	  }
	return (pat);
}

/****
 *
 * Get_Pat(pat, attr)
 * Valid attribute types are currently:
 *	PAT_TYPE	pattern type (always PAT_RANGE_FRACT)
 *	PAT_OFFSET	pattern offset
 *
 * returns:
 *   Object ID of pattern
 *   NULL if no pattern can be created
 *
 ****/
static int
get_pat(pat, attr)
/*    --needs--                  */
        PATTERN  pat;
	PAT_attr attr;
{
	switch (attr)
       {
	case PAT_OFFSET:
	return ((int) pat->PAT_OFFSET);

	case PAT_TYPE: 
	return ((int) pat->PAT_TYPE);

	case PAT_SPACE:
	return ((int) pat->PAT_SPACE);

	default:
	Error_Internal(SH_PAT_ATTR, "Get_Pat: Illegal pattern attribute.");
       }
	return (0);
}

static void
set_pat(pat, attr, val)
/*    --needs--                  */
        PATTERN  pat;
	int	attr;
	float	val;
{
	switch (attr)
       {
	case PAT_OFFSET:
	pat->PAT_OFFSET = val;
	break;

	case PAT_SPACE:
	pat->PAT_SPACE = val;
	break;

	default:
	Error_Internal(SH_PAT_ATTR, "Set_Pat: Illegal pattern attribute.");
	break;
       }
}

/****
 *
 * Destroy_Pat(pat)
 * Destroy pattern and all storage associated with it.
 *
 ****/
static void destroy_pat() { return; }

/****
 *
 * Read_Pat(pat, data, opt)
 * Read the line pattern into a data area. OPT is one of
 * PAT_RANGE_FLOAT, PAT_RANGE_FRACT
 *
 * notes:
 * This routine assumes float and fract patterns occupy
 * the same amount of memory. The pattern is always maintained
 * in fract internally.
 *
 ****/
static void
read_pat(pat, data, opt)
/*    --needs--                  */
        PATTERN	 pat;
	Unsgn32	 *data;
	PAT_type opt;
{
FAST	float	*dst;
FAST	fract	*src;

	if (pat->PAT_TYPE == opt)
	  {
	   xnewscopy(data, pat->PAT_DATA, pat->PAT_SIZE * sizeof(float));
	   return;
	  }
	if (opt != PAT_RANGE_FLOAT) return;
	src = (fract *) pat->PAT_DATA;
	dst = (float *) data;
	while (*src >= 0)
	  {
	   *dst++ = floatfr(*src);
	   src++;
	  }
}

/****
 *
 * Write_Pat(pat, data, opt)
 * Write the line pattern from a data area. OPT is one of
 * PAT_RANGE_FLOAT, PAT_RANGE_FRACT
 *
 * notes:
 * This routine assumes float and fract patterns occupy
 * the same amount of memory. The pattern is always maintained
 * in fract internally.
 *
 ****/
static void
write_pat(pat, data, opt)
/*    --needs--                  */
        PATTERN	 pat;
	Unsgn32	 *data;
	PAT_type opt;
{
FAST	fract	*dst;
FAST	float	*src;
FAST	int	s;

#ifndef SH_NO_SMC
	pat->PAT_BIT_LENGTH = 0;
#endif /*SH_NO_SMC*/

	switch (opt)
	  {
	   case PAT_RANGE_FRACT:
	   xnewscopy(pat->PAT_DATA, data, pat->PAT_SIZE * sizeof(float));
	   break;

	   case PAT_RANGE_FLOAT:
	   dst = (fract *) pat->PAT_DATA;
	   src = (float *) data;
	   s = pat->PAT_SIZE;
	   while (--s >= 0)
	     {
	      *dst++ = fractf(*src);
	      if (*src++ <= 0) break;
	     }
	   break;
	  }
}

/****
 *
 * Copy_Pat(src, dst)
 * Creates (if required) and copies a pattern.
 *
 ****/
static PATTERN
copy_pat(src, dst)
/*    --needs--                  */
        PATTERN	 src, dst;
{
	if (src == dst) return (dst);
	if (dst)
	  {
	   int size;
	   assert(Get_Obj(dst, OBJ_BASE) == CLASS_PAT);
	   size = Get_Obj(src, OBJ_SIZE);
	   dst = Size_Obj(dst, size);
	   xnewscopy(dst, src, size);
	  }
	else 
	  {
	   if ((dst = (PATTERN) Copy_Obj(src, 0)) == (PATTERN)NULL)
	     return NULL; /* OOM OK */
	   /* Ensure that new pattern doesn't inherit immortality */
	   ((struct obj_hdr *)dst - 1)->obj_flags &= ~OBJ_NOKILL;
	  }
	return (dst);
}

#ifdef	DEBUG
/****
 *
 * Print_Pat(pat)
 * Print pattern.
 *
 ****/
static void
print_pat(pat)
/*    --needs--			 */
FAST	PATTERN	pat;		/* bitmap to destroy */
{
/*    --uses--			 */
FAST	float	*sptr;
FAST	Unsgn16	i;

	printf(" PAT_OFFSET: %d\tPAT_SIZE: %d\t",
		Get_Pat(pat, PAT_OFFSET), Get_Pat(pat, PAT_SIZE));
	switch (Get_Pat(pat, PAT_TYPE))
	  {
	   case PAT_RANGE: printf("PAT_RANGE:\t"); break;

	   default:
	   Error_Internal(SH_PAT_BAD_TYPE,
		"Print_Pat: Illegal pattern type.");
	   return;
	  }
	i = 0;
	sptr = (float *) Get_Pat(pat, PAT_DATA);
	while (*sptr)
	  {
	   if (++i >= 8)
	     {
	      printf("\n\t");
	      i = 0;
	     }
	   printf(" %8f", *sptr++);
	  }
	printf("\n");
}

#else	/* DEBUG */
static void print_pat() {}
#endif

#if	0
/****
 *
 * Convert_Pat(pat, type)
 * Converts a pattern from one type to another.
 *
 * returns:
 *   PATTERN = new pattern or NULL if couldn't be converted
 *
 * notes:
 * Currently, Convert_Pat can only convert from PAT_MASK to PAT_RANGE
 *
 ****/
static PATTERN
convert_pat(pat, type)
/*    --needs--			 */
FAST	PATTERN	pat;
	PAT_type type;
{
/*    --calls--			 */
local	OBJID	sh_pat_range();	/* convert mask to range format */

	if (pat->PAT_TYPE == type) return (pat);
	if ((pat->PAT_TYPE == PAT_MASK) &&
	    (type == PAT_RANGE))
	  {
	   OBJID newobj;

	   if (!(newobj = sh_pat_range(pat + 2))) goto bad;	/* OOM OK */
	   pat = Create_Pat(PAT_RANGE, newobj);
	   Destroy_Obj(newobj);
	  }
	else
	  {
bad:	   Error_Internal(SH_PAT_CONVERT,
		"Set_Pat: Could not change pattern type.");
	   return (NULL);
	  }
	return (pat);
}

/*****
 *
 * sh_pat_range(maskdata)
 * Converts a bit mask pattern to a pattern range.
 *
 * The first word of the bit mask pattern specifies the size of the
 * pattern data area (in words). The second word gives how many units
 * a single bit represents in the mask words that follow. Each set
 * bit specifies the pen should be down for the next N pixels.
 * Each clear bit specifies pen up (no draw).
 *
 * The range pattern data is a null-terminated array of int.
 * Each entry gives the length of the next segment along the vector.
 * The first entry is pen down, the second entry is pen up,
 * third is pen down, etc.
 *
 * returns:
 *   object ID of the list containing the resulting pattern data
 *
 ****/
#define	PENDOWN	0x80000000

static OBJID
sh_pat_range(maskdata)
/*    --needs--                  */
FAST	int     *maskdata;	/* pattern mask */
{
/*    --uses--                   */
FAST    int	*pat;		/* pattern range object */
FAST    int     i;		/* bit counter */
FAST    int	mask;		/* current mask word */
FAST    int     length;		/* current segment length */
FAST    int	penbit;		/* pen status bit */
FAST	int	units;		/* # units per mask bit */
FAST	int	size;		/* # words in pattern */
FAST	int	patofs;		/* offset into pattern */
FAST	int	patsize;	/* byte size of pattern */

	size = *maskdata++ - 2;			/* size of pattern */
	units = *maskdata++;			/* get units per bit */
	penbit = PENDOWN & *maskdata;		/* pen status of 1st bit */
	length = 0;
	pat = (int *) New_Obj(0, 4 * sizeof(int));	/* OOM OK */
	if (pat == NULL) return (NULL);
	patsize = 4 * sizeof(int);
	patofs = 0;
	while (--size >= 0)
	  {
	   mask = *maskdata++;			/* get next pattern word */
	   for (i = 1; i <= 16; ++i)		/* do 16 bits of the word */
	     {
	      if (penbit ^ (mask & PENDOWN))	/* pen status changed? */
	        {
	         penbit ^= PENDOWN;		/* flip state of pen */
		 if ((patsize -= sizeof(int)) <= 0)
		   {
		    if (!(pat = (int *) Extend_Obj(pat, 16 * sizeof(int))))
		       return (NULL);
		   }
		 pat[patofs++] = length;
	         length = units;		/* add N units to new seg */
	        }
	      else length += units;		/* add N units to this seg */
	      mask <<= 1;			/* get next pixel status */
	     }
	  }   
	pat[patofs++] = length;
	pat[patofs++] = 0;
	return ((OBJID) pat);
}
#endif

/*
 * pattern dispatch table
 */
	CLASS_OPER	sh_Ops_Pat[] = {
(CLASS_OPER)	destroy_pat,
(CLASS_OPER)	init_pat,
(CLASS_OPER)	get_pat,
(CLASS_OPER)	set_pat,
(CLASS_OPER)	print_pat,
(CLASS_OPER)	read_pat,
(CLASS_OPER)	write_pat,
(CLASS_OPER)	copy_pat,
(CLASS_OPER)	NULL,
(CLASS_OPER)	NULL
};
