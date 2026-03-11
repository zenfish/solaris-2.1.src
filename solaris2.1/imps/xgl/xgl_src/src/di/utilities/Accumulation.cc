/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/


#include "xgli/Utils3d.h"
#include "xgli/PixRectMem.h"

/************************* Accumulate Utilities *************************/
//
// XgliUtAccumulate:
//
//   Function: accumulate from the source buffer to the destination buffer.
//   rect and src_wt apply to the source buffer (src_buf). pos and dst_wt
//   apply to the destination buffer (dst_buf).
//
//   Assumptions: src_buf is a 32-bit pixrect. dst_buf is either a 32-bit
//   or 48-bit pixrect. rect and dst_pos must refer to regions within
//   the pixrects.
//
//   Comments: If both weights are in the range [0..1], and if accumulation
//   cannot cause overflow, then fixed point integer accumulation is used. In
//   those (hopefully rare) cases where these conditions are not satisfied,
//   floating point accumulation is used.
//   
#define accum(type,d,s,limit)\
        ( (sum=(d)*dst_wt+(s)*src_wt)<=0? 0 : sum>=limit? limit : (type)sum )

void XgliUtAccumulate(const XglPixRectMem*  src_buf,
                      const Xgl_bounds_i2d* rect,
                      float                 src_wt,
                      float                 dst_wt,
                      XglPixRectMem*        dst_buf,
                      const Xgl_pt_i2d*     dst_pos)
{  // get address and pitch for the source raster
   Xgl_usgn8  *s_base, *d_base;
   Xgl_usgn32 s_pitch, d_pitch;
   Xgl_usgn32 x, y;

   s_base = (Xgl_usgn8 *)src_buf->getMemoryAddress(rect->xmin,rect->ymin);
   s_pitch = src_buf->getLineBytes();

   d_base = (Xgl_usgn8 *)dst_buf->getMemoryAddress(dst_pos->x,dst_pos->y);
   d_pitch = dst_buf->getLineBytes();

   // is the destination buffer a 48-bit creature?
   if ( dst_buf->getDepth() == 48 )
   {  if (src_wt<0.0 || src_wt>1.0 || dst_wt<0.0 || dst_wt>1.0)
      {  hard_48:
         src_wt *= 256.0; // accum buffer is already *256, now they're even
         for (y=rect->ymin; y<=rect->ymax; ++y)
         {  Xgl_usgn32 *s = (Xgl_usgn32 *)s_base;
            Xgl_usgn16 *d = (Xgl_usgn16 *)d_base;
            for (x = rect->xmin; x <= rect->xmax; x++, s++, d+=3)
            {  register Xgl_usgn32 sw = *s;
               register float sum;
               d[0] = accum(Xgl_usgn16, d[0], sw >> 16 & 0xff, 0xffff);
               d[1] = accum(Xgl_usgn16, d[1], sw >>  8 & 0xff, 0xffff);
               d[2] = accum(Xgl_usgn16, d[2], sw       & 0xff, 0xffff);
            }
            s_base += s_pitch;
            d_base += d_pitch;
         }
      }
      else
      {  Xgl_usgn32 src = Xgl_usgn32(src_wt*0x1000000 + 0.5);
         Xgl_usgn32 dst = Xgl_usgn32(dst_wt*0x10000 + 0.5);
         if ( src+0x101*dst > 0x1010101 ) goto hard_48;
         for (y=rect->ymin; y<=rect->ymax; ++y)
         {  Xgl_usgn32 *s = (Xgl_usgn32 *)s_base;
            Xgl_usgn16 *d = (Xgl_usgn16 *)d_base;
            for (x = rect->xmin; x <= rect->xmax; x++, s++, d+=3)
            {  register Xgl_usgn32 sw = *s;
               d[0] = Xgl_usgn16(d[0] * dst + (sw>>16 & 0xff) * src >> 16);
               d[1] = Xgl_usgn16(d[1] * dst + (sw>> 8 & 0xff) * src >> 16);
               d[2] = Xgl_usgn16(d[2] * dst + (sw     & 0xff) * src >> 16);
            }
            s_base += s_pitch;
            d_base += d_pitch;
         }
      }
   }
   else
   {  if (src_wt<0.0 || src_wt>1.0 || dst_wt<0.0 || dst_wt>1.0)
      {  hard_32:
         for (y=rect->ymin; y<=rect->ymax; ++y)
         {  Xgl_usgn32 *s = (Xgl_usgn32 *)s_base;
            Xgl_usgn32 *d = (Xgl_usgn32 *)d_base;
            for (x = rect->xmin; x <= rect->xmax; x++, s++, d++)
            {  register Xgl_usgn32 sw = *s, dw = *d;
               register float sum;
               *d = accum(Xgl_usgn32, dw     & 0xff, sw     & 0xff, 0xff)
                  | accum(Xgl_usgn32, dw>> 8 & 0xff, sw>> 8 & 0xff, 0xff)<<8
                  | accum(Xgl_usgn32, dw>>16 & 0xff, sw>>16 & 0xff, 0xff)<<16;
            }
            s_base += s_pitch;
            d_base += d_pitch;
         }
      }
      else
      {  Xgl_usgn32 src = Xgl_usgn32(src_wt*0x1000000 + 0.5);
         Xgl_usgn32 dst = Xgl_usgn32(dst_wt*0x1000000 + 0.5);
         if ( src+dst > 0x1010101 ) goto hard_32;
         for (y=rect->ymin; y<=rect->ymax; ++y)
         {  Xgl_usgn32 *s = (Xgl_usgn32 *)s_base;
            Xgl_usgn32 *d = (Xgl_usgn32 *)d_base;
            for (x = rect->xmin; x <= rect->xmax; x++, s++, d++)
            {  register Xgl_usgn32 sw = *s, dw = *d;
               *d = (sw     & 0xff)*src + (dw     & 0xff)*dst >> 24
                  | (sw>> 8 & 0xff)*src + (dw>> 8 & 0xff)*dst >> 16 & 0xff00
                  | (sw>>16 & 0xff)*src + (dw>>16 & 0xff)*dst >>  8 & 0xff0000;
            }
            s_base += s_pitch;
            d_base += d_pitch;
         }
      }
   }
}

// XgliUtPixRect48to32:
//
//   Function: Copy a region of a 48-bit pixrect to a 32-bit pixrect.
//
//   Assumptions: src_buf must be a 48-bit pixrect. dst_buf must be a
//   32-bit pixrect.
//
//   The function is designed to
//   do the copy-back of the accumulation buffer to an image buffer
//   rect applies to the source buffer and pos to the destination buffer
// 
void XgliUtPixRect48to32(XglPixRectMem*        dst_buf,
                         const Xgl_bounds_i2d* rect,     // Applies to src_buf 
                         const XglPixRectMem*  src_buf,
                         const Xgl_pt_i2d*     pos)      // In the dst_buf
{  // get address and pitch for the source raster
   Xgl_usgn8  *s_base, *d_base;
   Xgl_usgn32 s_pitch, d_pitch;
   Xgl_sgn32  x, y;

   s_base = (Xgl_usgn8 *)src_buf->getMemoryAddress(rect->xmin,rect->ymin);
   s_pitch = src_buf->getLineBytes();

   d_base = (Xgl_usgn8 *)dst_buf->getMemoryAddress(pos->x,pos->y);
   d_pitch = dst_buf->getLineBytes();

   for (y=rect->ymin; y<=rect->ymax; ++y)
   {  Xgl_usgn16 *s = (Xgl_usgn16 *)s_base;
      Xgl_usgn32 *d = (Xgl_usgn32 *)d_base;
      for (x=rect->xmin; x<=rect->xmax; x++, d++, s+=3)
         *d = s[0]<<8 & 0xff0000 | s[1] & 0xff00 | s[2] >> 8;
      s_base += s_pitch;
      d_base += d_pitch;
   }
}
