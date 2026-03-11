/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPCLIPUTILS_H
#define _XGLI_SWPCLIPUTILS_H

#pragma ident	"@(#)SwpClipUtils.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#define XGLI_CCODE              0x004   // bit 2 set means a clipped vertex
#define XGLI_CMASK              0x078
#define XGLI_EDGE_IS_INTERNAL   0x400

//
//  2d internal clip data structures
//

struct Xgli_2d_clip_pt {
    float       x;
    float       y;
    Xgl_usgn32  flag;
};

struct Xgli_2d_clip_pt_list {
    Xgl_usgn32           num_pts;
    Xgli_2d_clip_pt     *pts;
};

struct Xgli_2d_clip_ctx {
    Xgli_2d_clip_pt**   pointers_bucket_0;
    Xgli_2d_clip_pt**   pointers_bucket_1;
    Xgli_2d_clip_pt*    pts_bucket;
    Xgl_usgn32          pointers_bucket_0_max;
    Xgl_usgn32          pointers_bucket_1_max;
    Xgl_usgn32          pts_bucket_index;
    Xgl_usgn32          pts_bucket_max;
    Xgl_usgn32          mask;
    Xgl_usgn32          pt_type;
    float               plane[4];
};


//
//  3d internal clip data structures.
//

struct Xgli_3d_clip_pt {
    float       x;
    float       y;
    float       z;
    float       w;
    Xgl_color   color;
    Xgl_usgn32  flag;
};

struct Xgli_3d_clip_pt_list {
    Xgl_usgn32           num_pts;
    Xgli_3d_clip_pt     *pts;
};
 
struct Xgli_3d_clip_ctx {
    Xgli_3d_clip_pt**   pointers_bucket_0;
    Xgli_3d_clip_pt**   pointers_bucket_1;
    Xgli_3d_clip_pt*    pts_bucket;
    Xgl_usgn32          pointers_bucket_0_max;
    Xgl_usgn32          pointers_bucket_1_max;
    Xgl_usgn32          pts_bucket_index;
    Xgl_usgn32          pts_bucket_max;
    Xgl_usgn32          mask;
    Xgl_usgn32          pt_type;
    Xgl_boolean         rgb_color;
    float               plane[6];
};

#endif  /* _XGLI_SWPCLIPUTILS_H */
