/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Raster.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PixRectMemAllocated.h"
#include "SwpCtx3dDef.h"

/*
 * The source code contained in this file is Proprietary and
 * Confidential as defined in paragraph 1.19 of the license
 * and development agreement executed between Sun Microsystems, Inc.
 * and Evans & Sutherland on 1/23/92
 *
 * Copyright (c) 1992 by Evans & Sutherland Computer Corporation.
 * All rights reserved.
 *
 * Evans and Sutherland Computer Corporation grants Sun Microsystems
 * Computer Corporation the rights to use, modify and distribute this
 * code as per development agreement on 1/23/92.
 */
/*****************************************************************************
  EVANS & SUTHERLAND PROVIDES THIS SOFTWARE AS-IS AND WITH ALL FAULTS, AND
  DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, IN NO EVENT SHALL
   EVANS & SUTHERLAND BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL
    DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
   PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS
   ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF
                               THIS SOFTWARE.
*****************************************************************************/

// Revision History:
//
//     Date       Programmer                     Description
//   =========  =====================  =====================================
//   04 Sep 92  Fon Brown, E&S         Original Version

//
// XglSwpCtx3dDef::li1ClearAccumulation:
//
//   Function: Sets he entire buffer specified by XGL_3D_CTX_ACCUM_OP_DEST
//   to the specified color.
//
//   Assumptions: The accumulation buffer must be BBGGRR or XBGR. Indexed
//   color is not supported.
//
//   Comments:  XBGR pixels are accessed as words. BBGGRR pixels are
//   normally accessed as arrays of 3 "Xgl_usgn16"s, but in this case,
//   we take advantage of the fact that the sparc is big-endian and
//   store the BBGGRR pixels a word at a time as well.
//


static Xgl_pt_i2d origin;  // defaults to 0

#define clamp(type,x,scale) (x<=0.0? 0 : x>=1.0? scale : (type)(x*scale))

XglSwpCtx3dDef::li1ClearAccumulation(Xgl_color *value, 
                                        Xgl_boolean do_retained)
{
   // First, we see if we have any business doing anything at all...
   Xgl_buffer_sel acc_sel = ctx->getAccumOpDest();
   if (acc_sel == XGL_BUFFER_SEL_NONE) return 1;

   // ...let me rephrase the question...
   Xgl_obj_type obj_type = itfMgr->getDevice()->getObjType();
   if ( obj_type != XGL_WIN_RAS && obj_type != XGL_MEM_RAS) return 1;

   // Ok, now, how big is this raster?
   XglRaster *ras = (XglRaster *)(itfMgr->getDevice());
   Xgl_usgn32 width  = ras->getWidth();
   Xgl_usgn32 height = ras->getHeight();
   Xgl_usgn32 depth;
   if (acc_sel != XGL_BUFFER_SEL_ACCUM)
       depth = 32;
   else
       depth = ras->getAccumBufferDepth()==XGL_ACCUM_DEPTH_1X? 32:48;

   // allocate a buffer the proper size (we'll clear it and copy it)
   XglPixRectMemAllocated the_buf;
   the_buf.reallocate(width, height, depth);
   Xgl_usgn32 pitch = the_buf.getLineBytes();
   Xgl_usgn8 *base = (Xgl_usgn8 *)the_buf.getMemoryAddress(0,0);

   // ok, fill it in...
   Xgl_usgn32 x, y;
   if ( depth==48 )
   {  Xgl_usgn32 r = clamp(Xgl_usgn16,value->rgb.r,0xff00);
      Xgl_usgn32 g = clamp(Xgl_usgn16,value->rgb.g,0xff00);
      Xgl_usgn32 b = clamp(Xgl_usgn16,value->rgb.b,0xff00);
      Xgl_usgn32 bg = (b<<16)+g, rb = (r<<16)+b, gr = (g<<16)+r;
      for (y=0; y<height; ++y)
      {  register Xgl_usgn32 *p = (Xgl_usgn32 *)base;
         for (x=width; x>1; x-=2, p+=3) { p[0] = bg; p[1] = rb; p[2] = gr; }
         if (x>0) { *p++ = bg; *(Xgl_usgn16 *)p = (Xgl_usgn16)r; }
         base += pitch;
      }
   }
   else
   {  Xgl_usgn32 pixel = clamp(Xgl_usgn8,value->rgb.r,0xff)
                       +(clamp(Xgl_usgn8,value->rgb.g,0xff)<<8)
                       +(clamp(Xgl_usgn8,value->rgb.b,0xff)<<16);
      for (y=0; y<height; ++y)
      {  register Xgl_usgn32 *p = (Xgl_usgn32 *)base;
         for (x=width; x>0; x--) *p++ = pixel;
         base += pitch;
      }
   }

   // Copy this (newly cleared) buffer back to the accumulation buffer
   Xgl_bounds_i2d rect;
   rect.xmin = 0; rect.xmax = width-1;
   rect.ymin = 0; rect.ymax = height-1;
   itfMgr->li3CopyToDpBuffer(&rect,  &origin, acc_sel, &the_buf, do_retained);
   the_buf.deallocate();
   return 1;
}
