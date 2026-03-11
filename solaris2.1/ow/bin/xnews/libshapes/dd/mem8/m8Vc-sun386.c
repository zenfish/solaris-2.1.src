#ifndef lint
static char sccsid[] = "@(#)m8Vc-sun386.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif
/****
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *    @    @  @@@@@@   @@@@          @@@   @   @  @   @  @@@@    @@@@    @@@@
 *    @    @  @       @    @        @      @   @  @@  @      @  @    @  @   
 *    @    @  @@@@@   @       @@@@@  @@@   @   @  @ @ @  @@@     @@@@   @@@@@
 *     @  @   @       @    @            @  @   @  @  @@      @  @    @  @    @
 *      @@    @@@@@@   @@@@          @@@    @@@   @   @  @@@@    @@@@    @@@@
 *
 *    Render a "zero width" vector clipped to the current clip path.
 *    This routine is specifically for the i386.
 *
 ****/
#ifdef REF
#include <ref/config.h>
#endif

#include <sys/types.h>
#include "shapes.h"
#include <di/shapes.h>
#include <di/fb_ctx.h>
#include <di/fb_render.h>

#include "mem/vec_typ.h"

#define CLIP_LEFT       0x08
#define CLIP_RIGHT      0x04
#define CLIP_TOP        0x02
#define CLIP_BOTTOM     0x01

#define TRIVIAL_ACCEPT  1
#define DO_CLIP         2

sh_386_fb_Vect(ras, p)
     RASTER      ras;
     POINT_B2D  *p;
{
  FAST int err;
  FAST int erra;
  FAST int errb;
  int count;
  BRES_CB cb;
  int notlast = (Get_Context(FB_ctx, CTX_LINE_CAP) == CTX_CAP_NOTLAST);
  int X1, Y1, X2, Y2, saveX, saveY, flip, dx, dy, left, lineiny, c1, c2, rc;
  
  X1 = lfloorfr(FB_pen.x) - ras->ras_base.x;            /* currentpoint */
  Y1 = lfloorfr(FB_pen.y) - ras->ras_base.y;
  X2 = lfloorfr(p->x);                /* lineto */
  Y2 = lfloorfr(p->y);
  FB_pen.x = fracti(X2);              /* move currentpoint */
  FB_pen.y = fracti(Y2);
  X2 -= ras->ras_base.x;
  Y2 -= ras->ras_base.y;
  
  if (flip = (Y1 > Y2)) {
    swap_coord(X1, X2, left);
    swap_coord(Y1, Y2, left);
  }
  
  saveX = X1;                         /* save unclipped start of line */
  saveY = Y1;
  {
    FAST ENTRY *sptr = Get_Shape(Get_Raster(ras, ras_clip_shape), shape_data);
    short x0, y0, x1, y1;
    while ((y0 = *sptr++) != Y_EOL) {
      y1 = *sptr++;
      while ((x0 = *sptr++) != X_EOL) {
	x1 = *sptr++;
	X1 = saveX;
	Y1 = saveY;
	cb.xmin = x0 - X1;
	cb.ymin = y0 - Y1;
	cb.xmax = x1 - X1 - 1;
	cb.ymax = y1 - Y1 - 1;
	
	if ((cb.xmin > cb.xmax) || (cb.ymin > cb.ymax))
	  continue;           /* trivial reject */
	
	dy = Y2 - Y1;
	dx = X2 - X1;
	
	/* check X1 against right and left */
	if (0 < cb.xmin)        /* X1 < x0 */
	  c1 = CLIP_LEFT;
	else if (0 > cb.xmax)   /* X1 >= x1 */
	  c1 = CLIP_RIGHT;
	else
	  c1 = 0;
	/* check Y1 against top and bottom */
	if (0 < cb.ymin)        /* Y1 < y0 */
	  c1 |= CLIP_TOP;
	else if (0 > cb.ymax)   /* Y1 >= y1 */
	  c1 |= CLIP_BOTTOM;
	
	/* check X2 against left and right */
	if (dx < cb.xmin)       /* X2 < x0 */
	  c2 = CLIP_LEFT;
	else if (dx > cb.xmax)  /* X2 >= x1 */
	  c2 = CLIP_RIGHT;
	else
	  c2 = 0;
	
	/* check Y2 against top and bottom */
	if (dy < cb.ymin)       /* Y2 < y0 */
	  c2 |= CLIP_TOP;
	else if (dy > cb.ymax)  /* Y2 >= y1 */
	  c2 |= CLIP_BOTTOM;
	if(c1 == 0 && c2 == 0) 
	  rc = TRIVIAL_ACCEPT;
	else if (c1 & c2)
	  continue;           /* trivial reject */
	else rc = DO_CLIP;
	
	if (left = (dx < 0))
	  dx = -dx;
	
	if (lineiny = (dy > dx)) {
	  count = dy + 1;
	  erra = dx << 1;
	  errb = dy << 1;
	  err = -dy;
	  if (left)
	    err--;
	}
	else {
	  count = dx + 1;
	  erra = dy << 1;
	  errb = dx << 1;
	  err = -dx;
	}
	
	if (c1 | c2) {
	  cb.oct = (left) ? ((lineiny) ? 3 : 4) : ((lineiny) ? 2 : 1);
	  if(rc == DO_CLIP) {
	    cb.dx = dx;
	    cb.dy = dy;
	    if (sh_clip_vec2d(&cb) == VECTOR_REJECT)
	      continue;
	    count = cb.count;
	    err = cb.err;
	    X1 += cb.x1;
	    Y1 += cb.y1;
	  }
	  else
	    cb.del_tail = cb.del_head = 0;
	}
	{
	  FAST unsigned char *pix;
	  
	  pix = ras->RAS_DATA + (short) ras->RAS_LINEBYTES*(short)
	    Y1 + X1;
	  if (notlast) {
	    if (flip) {
	      if (!cb.del_head) {
		count--;
		if (lineiny == 0) {
		  if (left == 0)
		    ++pix;
		  else
		    --pix;
		}
		else
		  pix += ras->RAS_LINEBYTES;
		if (erra != 0)
		  if ((err += erra) >= 0) {
		    err -= errb;
		    if (lineiny == 0)
		      pix += ras->RAS_LINEBYTES;
		    else
		      if (left == 0)
			++pix;
		      else
			--pix;
		  }
	      }
	    }
	    else {
	      if (!cb.del_tail)
		count--;
	    }
	    if (count <= 0)
	      continue;
	  }
	  --count;
	  vectcompile_8(pix, FB_col, FB_rop, err, erra, errb, ras->RAS_LINEBYTES,
			left, lineiny, count, (FB_disp & FB_DRAW_PLANES) ?
			(int)((FB_plane_enable | FB_plane_enable <<8)
			      |(FB_plane_enable | FB_plane_enable <<8) <<16) : 0xFFFFFFFF);
	}
      }
    }
  }
  return(0);
}

