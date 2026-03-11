/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/


#include "xgli/Context3d.h"
#include "xgli/Raster.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PixRectMemAllocated.h"
#include "SwpCtx3dDef.h"
#include "xgli/Utils3d.h"

static Xgl_pt_i2d origin;  // defaults to 0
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
// XglSwpCtx3dDef::li1Accumulate:
//
//   Function: Accumulate the rectangle (rect) from the draw buffer
//   to the accumulation buffer starting at pos. If copy_buf is not
//   XGL_BUFFER_SEL_NONE, the accumulated area is also copied to rect
//   in copy_buf. If rect is NULL, it is assumed to be the entire raster.
//   If pos is NULL, it is assumed to be (0,0).  If either rect or pos
//   are out of bounds, they are both clipped accordingly.
//
//   Assumptions: Accumulation buffers must be either 32- or 48-bits.
//   indexed colors are not supported. LI3 device pipe copy functions
//   must support XGL_BUFFER_SEL_DRAW as well as any other selector
//   that may be used for copy_buf.
//
//   Comments: If the weight for a buffer is zero, that buffer is not
//   read. If the source weight is 0.0 and the destination (accumulation)
//   weight is 1.0, the accumulation and copy-back steps are omitted
//   (the copy to copy_buf is still accomplished, though). There is
//   no substantial optimization for source_weight = 1.0 and destination
//   weight = 0.0; time will tell if this optimization is needed.
//

XglSwpCtx3dDef::li1Accumulate(Xgl_bounds_i2d*  rect,
                           Xgl_pt_i2d*      pos,
                           float            src_wt,
                           float            dst_wt,
                           Xgl_buffer_sel   copy_buf,
                           Xgl_boolean      do_retained)
{

   // First, we see if we have any business doing anything at all...
   Xgl_buffer_sel acc_sel = ctx->getAccumOpDest();
   if (acc_sel == XGL_BUFFER_SEL_NONE) return 1;

   // ...let me rephrase the question...
   // TODO: Should this be done here or in DI?
   Xgl_obj_type obj_type = itfMgr->getDevice()->getObjType();
   if (obj_type != XGL_WIN_RAS && obj_type != XGL_MEM_RAS) return 1;

   XglRaster* ras = (XglRaster *)(itfMgr->getDevice());

   Xgl_sgn32 raster_width  = ras->getWidth();
   Xgl_sgn32 raster_height = ras->getHeight();

   // NULL pos and NULL rect should be taken care of in DI
   Xgl_bounds_i2d source = *rect;
   Xgl_pt_i2d acc_pos = *pos;

   // Now, we have to make sure that the user hasn't specified a source
   // outside the raster. If so, we clip x...
   Xgl_sgn32 i = XGLI_MIN(source.xmin,acc_pos.x);
   if ( i<0 ) { source.xmin -= i; acc_pos.x -= i; }
   Xgl_sgn32 width = source.xmax-source.xmin+1;
   i = XGLI_MAX(source.xmin,acc_pos.x)+width-raster_width;
   if ( i>0 ) { width -= i; source.xmax -= i; }

   // ...and y.
   i = XGLI_MIN(source.ymin,acc_pos.y);
   if ( i<0 ) { source.ymin -= i; acc_pos.y -= i; }
   Xgl_sgn32 height = source.ymax-source.ymin+1;
   i = XGLI_MAX(source.ymin,acc_pos.y)+height-raster_height;
   if ( i>0 ) { height -= i; source.ymax -= i; }

   // The dust has settled, but now is there anything to do?
   if ( width<=0 || height<=0 ) return 1;

   // Well, looks like we'll actually have to do work. We'll need to
   // create a couple of buffers: one for the source (draw) buffer and
   // one for the accumulation buffer.
   XglPixRectMemAllocated draw_buf, accum_buf;

   // Allocate memory to copy from draw buffer
   draw_buf.reallocate(width, height, 32);
   if ( src_wt!=0.0 )
     itfMgr->li3CopyFromDpBuffer(&source, &origin, XGL_BUFFER_SEL_DRAW,
                                  &draw_buf, do_retained);

   Xgl_bounds_i2d target;
   target.xmin = acc_pos.x; target.xmax = acc_pos.x + width - 1;
   target.ymin = acc_pos.y; target.ymax = acc_pos.y + height - 1;

   // Get Depth of the accum buffer and allocate memory to copy from the
   // accum buffer
   Xgl_usgn32 depth;
   if (acc_sel != XGL_BUFFER_SEL_ACCUM)
       depth = 32;
   else
       depth = ras->getAccumBufferDepth()==XGL_ACCUM_DEPTH_1X? 32:48;
   accum_buf.reallocate(width, height, depth);
   if (dst_wt!=0.0 )
      itfMgr->li3CopyFromDpBuffer(&target, &origin, acc_sel, &accum_buf, 
                                  do_retained);
 
   Xgl_bounds_i2d base_rect;
   base_rect.xmin = 0; base_rect.xmax = width - 1;
   base_rect.ymin = 0; base_rect.ymax = height - 1;
 
   // accumulate
   if ( src_wt != 0.0 || dst_wt != 1.0 )
   {  XgliUtAccumulate(&draw_buf,&base_rect,src_wt,dst_wt,&accum_buf,&origin); 
      // Copy back to the accumulation buffer
      itfMgr->li3CopyToDpBuffer(&base_rect, &acc_pos, acc_sel, &accum_buf,
                                do_retained);
   }
 
   // Copy to the copy buffer if there is one
   if (copy_buf !=  XGL_BUFFER_SEL_NONE)
   {  Xgl_pt_i2d dst_pos;
      dst_pos.x = source.xmin;
      dst_pos.y = source.ymin;
      if ( depth==48 )
      {  XgliUtPixRect48to32(&draw_buf,&base_rect,&accum_buf,&origin);
         itfMgr->li3CopyToDpBuffer(&base_rect, &dst_pos, copy_buf,  &draw_buf);
      }
      else
      {  itfMgr->li3CopyToDpBuffer(&base_rect, &dst_pos, copy_buf, &accum_buf,
                                   do_retained);
      }
   }
   // Thats all, folks
   draw_buf.deallocate();
   accum_buf.deallocate();
   return 1;
}
