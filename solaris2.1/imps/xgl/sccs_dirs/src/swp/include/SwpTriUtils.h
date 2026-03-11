/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPTRIUTILS_H
#define _XGLI_SWPTRIUTILS_H

#pragma ident	"@(#)SwpTriUtils.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#define COLORS_ALLOCATED        1
#define iflags                  orig_num_points

//
//  Useful macros for copying pointers around with/out offsets.
//

#define XGLI_INCR_BASE(p, n)		\
		XGLI_INCR((p).base_ptr, void*, (n)*(p).step_size)
#define XGLI_OFFSET_BASE(p, n)		\
		XGLI_OFFSET((p).base_ptr, (p).step_size*(n));
#define XGLI_COPY_BASE(p1, p2, n)	\
		(p1).base_ptr = (void*) XGLI_OFFSET_BASE((p2), n);

#define XGLI_BUMP_PL_PTRS(pl, n)  {	\
    XGLI_INCR_BASE((pl).geom_ptr, n);	\
    XGLI_INCR_BASE((pl).color_ptr, n);	\
    XGLI_INCR_BASE((pl).normal_ptr, n);	\
    XGLI_INCR_BASE((pl).flag_ptr, n);	\
}
 
#define XGLI_BUMP_FL_PTRS(fl, n)  {	\
    XGLI_INCR_BASE((fl).color_ptr, n);	\
    XGLI_INCR_BASE((fl).normal_ptr, n);	\
}
 
#define XGLI_BUMP_PTRS(pl, fl, n)  {	\
    XGLI_BUMP_PL_PTRS((pl), (n));	\
    XGLI_BUMP_FL_PTRS((fl), (n));	\
}
 
#define XGLI_OFFSET_COPY_PTR(p0, p1, n)	\
    (p0).base_ptr = XGLI_OFFSET((p1).base_ptr, (n)*(p1).step_size);	\
    (p0).step_size = (p1).step_size;
 
#define XGLI_COPY_INCR_PTRS(t0, t1, n) {				\
    XGLI_OFFSET_COPY_PTR(t0->pl.geom_ptr, t1->pl.geom_ptr, n);		\
    XGLI_OFFSET_COPY_PTR(t0->pl.color_ptr, t1->pl.color_ptr, n);	\
    XGLI_OFFSET_COPY_PTR(t0->pl.normal_ptr, t1->pl.normal_ptr, n);	\
    XGLI_OFFSET_COPY_PTR(t0->pl.flag_ptr, t1->pl.flag_ptr, n);		\
    XGLI_OFFSET_COPY_PTR(t0->fl.color_ptr, t1->fl.color_ptr, n);	\
}
 
#define XGLI_OFFSET_COPY_PTRS(pl0, fl0, pl1, fl1, n) { \
    XGLI_OFFSET_COPY_PTR((pl0).geom_ptr, (pl1).geom_ptr, n);    \
    XGLI_OFFSET_COPY_PTR((pl0).color_ptr, (pl1).color_ptr, n);  \
    XGLI_OFFSET_COPY_PTR((pl0).normal_ptr, (pl1).normal_ptr, n);        \
    XGLI_OFFSET_COPY_PTR((pl0).flag_ptr, (pl1).flag_ptr, n);    \
    XGLI_OFFSET_COPY_PTR((fl0).color_ptr, (fl1).color_ptr, n);  \
    XGLI_OFFSET_COPY_PTR((fl0).normal_ptr, (fl1).normal_ptr, n);        \
}
 
#define XGLI_COPY_PTR(p1, p2, n) {			\
    p1.base_ptr = (void*) XGLI_OFFSET_BASE(p2, n);	\
    p1.step_size = p2.step_size;			\
}

#define XGLI_SAVE_PTRS(dest_pl, src_pl) {		\
    (dest_pl)->geom_ptr   = (src_pl)->geom_ptr;		\
    (dest_pl)->color_ptr  = (src_pl)->color_ptr;	\
    (dest_pl)->normal_ptr = (src_pl)->normal_ptr;	\
    (dest_pl)->flag_ptr   = (src_pl)->flag_ptr;		\
    (dest_pl)->pt_type    = (src_pl)->pt_type;		\
}
 
#define XGLI_DO_LIGHTING(s)     \
    ((s)->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||   \
     (s)->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX)

//
//  struct to hold culling/distinguishing information.  Each front/back
//  (culled/kept) sub-strip is defined by this structure.
//
struct Xgli_swp_tri_info {
    Xgli_point_list		pl;
    Xgli_facet_list		fl;
    const Xgli_surf_attr_3d*	surf;
};

struct Xgli_swp_dist_info {
    Xgl_usgn32			start;
    Xgl_usgn32			num;
    const Xgli_surf_attr_3d*	surf;
};

#endif  /* _XGLI_SWPTRIUTILS_H */
