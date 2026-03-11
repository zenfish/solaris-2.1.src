#ident "@(#)dashes.c	24.9 91/07/06 LIBCSCRIPT SMI"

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


/* dashing ... */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cs_context.h>
#include "cv_common.h"
#include <palloc/qalloc.h>
#include <cscript/cscript.h>

/*
 * cs_createdefaultdash() -- create the default X11 GC's dash pattern,
 * i.e, the list [4,4]
*/

PATTERN DefaultDash;

int
cs_createdefaultdash()
{
  fract arr[3];

  if (DefaultDash == (PATTERN)NULL) {
    arr[0] = arr[1] = fracti(4);
    arr[2] = fracti(-1);
  
    if ((DefaultDash = Create_Pat(PAT_RANGE_FRACT, arr)) == (PATTERN) NULL)
      return 0;
    Set_Pat(DefaultDash, PAT_SPACE, PAT_SPACE_DEVICE);
    Set_Pat(DefaultDash, PAT_OFFSET, (double)0);
    /* -------s are forever */
    Set_Obj((OBJID)DefaultDash, OBJ_FLAGS, OBJ_NOKILL);
#ifdef DEBUG
    {
    int use;
    use = Get_Obj((OBJID)DefaultDash, OBJ_USE);
    }
#endif
  }
  return 1;
}

/*
 * cs_setdefaultdash() -- sets the DefaultDash in the gc
*/
void
cs_setdefaultdash(gc)
  REF gc;
{
  register CONTEXT ctx;

  ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));
  Set_Context(ctx, CTX_LINE_PATTERN, DefaultDash);
}

/*
 * cs_isdefaultdash(gc) -- returns 1 if the gc's dash pattern is
 * DefaultDash, else 0
*/
int
cs_isdefaultdash(gc)
  REF gc;
{
  register CONTEXT ctx;

  ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));
  if (Get_Context(ctx, CTX_LINE_PATTERN) != DefaultDash)
    return 0;
  return 1;
}

/*
 * cs_setdash() -- called to set the dash pattern in an X11 gc
*/
int
cs_setdash(gc, dash)
  REF gc;
  unsigned char dash;
{
  register CONTEXT ctx;
  register PATTERN pattern;
  fract arr[3];

  ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));
  arr[0] = arr[1] = fracti((int)dash);
  arr[2] = fracti(-1);
  if ((pattern = Temp_Pat(PAT_RANGE_FRACT, arr)) == (PATTERN) NULL)
    return 0;
  Set_Pat(pattern, PAT_SPACE, PAT_SPACE_DEVICE);

  Set_Context(ctx, CTX_LINE_PATTERN, pattern);
  return 1;
}


/*
 * cs_setdashpattern() -- define a dash pattern for a gc.
 *
 * A length of zero removes the dash pattern.
 * Remember, dashing is not enabled until cs_setlinestyle() is called.
 */
void
cs_setdashpattern (gc, arr, length, patspace)
    REF gc;
    register float* arr;
    register int length;
    int patspace;
{
    register CONTEXT ctx;

    ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

    if (length <= 0)
	Set_Context (ctx, CTX_LINE_PATTERN, NULL);
    else {
	register PATTERN pattern;
	fract* data = (fract*) qalloc ((length + 1) * sizeof (fract));
	fract* dataptr;

	errorif (data == NULL);

	dataptr = data;
	while (--length >= 0) {
	    /*
	     * The data structure stores as fracts.  This should
	     * be cleaned up when all the defracting occurs.
	     */
	    *dataptr++ = fractf(*arr);
	    arr++;
	}

	*dataptr = fracti(-1);

	pattern = Temp_Pat (PAT_RANGE_FRACT, data);
	errorif (pattern == NULL);

	Set_Context (ctx, CTX_LINE_PATTERN, pattern);

	if (patspace == CS_PATSPACE_USER)
	    Set_Pat(pattern, PAT_SPACE, PAT_SPACE_USER);
	else
	    Set_Pat(pattern, PAT_SPACE, PAT_SPACE_DEVICE);

	qfree ((char*) data);
    }
}

/*
 * cs_setdashoffset() -- set the offset for a dash pattern.
 * this routine makes a copy of the pattern if there is
 * more than one reference to it.
 */

void
cs_setdashoffset (gc, offset)
    REF gc;
    register double offset;
{
    register PATTERN pattern;
    int use;
    register CONTEXT ctx;
    register double currentoffset;

    ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));
    pattern = Get_Context(ctx, CTX_LINE_PATTERN);
    if ((pattern != (PATTERN)NULL) && 
       ((currentoffset = Get_Pat(pattern, PAT_OFFSET)) != offset)) {
      use = Get_Obj((OBJID)pattern, OBJ_USE);
      if ((pattern==DefaultDash) || (use>2)) { /* Make a copy of the pattern */
	register PATTERN newpat;
	newpat = Copy_Pat(pattern, (PATTERN)NULL);
	errorif(newpat == NULL);
	Set_Pat (newpat, PAT_OFFSET, offset);
	Set_Context (ctx, CTX_LINE_PATTERN, newpat);
      }
      else {
	  Set_Pat (pattern, PAT_OFFSET, offset);
      }
    }
}

/*
 * cs_currentdashlength() -- return the number of elements in the dash
 * 			     pattern array.
 *
 * Returns 0 if there is no dash pattern array.
 */

int
cs_currentdashlength (gc)
    REF gc;
{
    register PATTERN pattern;

    pattern = Get_Context(gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc))), 
				CTX_LINE_PATTERN);

    if (pattern == NULL)
	return 0;
    else {
	return (Get_Pat(pattern, PAT_SIZE));
    }
}

/*
 * cs_currentdashoffset() -- return the offset of the dash pattern
 *
 * Returns 0 if there is no dash pattern.
 */

double
cs_currentdashoffset (gc)
    REF gc;
{
    register PATTERN pattern;

    pattern = Get_Context(gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc))), 
					CTX_LINE_PATTERN);

    if (pattern == NULL)
	return 0;
    else
	return ((float) Get_Pat (pattern, PAT_OFFSET));
}


/*
 * cs_currentdashpattern() -- retrieves the dash pattern array.
 *
 * arr should be an array of n floats, where n =
 * cs_currentdashlength(gc).
 */

void
cs_currentdashpattern (gc, arr)
    REF gc;
    register float* arr;
{
    register PATTERN pattern;

    pattern = Get_Context(gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc))), 
					CTX_LINE_PATTERN);

    if (pattern != NULL) {
	/*
	 * The pattern is stored internally as fracts.
	 * This call causes automatic conversion to float to occur.
	 */
	Read_Pat(pattern, arr, PAT_RANGE_FLOAT);
    }
}
