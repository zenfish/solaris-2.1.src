/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GXCACHEDDATA_H
#define _XGLI_GXCACHEDDATA_H

#pragma ident	"@(#)GxCachedData.h	1.5	92/10/23 SMI"	/* SOURCE	*/

typedef struct { 
	void		(*rect_fast)(); 
	void		(*rect_general)();
	void		(*quad_fast)();
	void		(*quad_general)();
	void		(*msp2d_tri_fast)();
	void		(*msp2d_tri_general)();
	void		(*msp2d_quad_fast)();
	void		(*msp2d_quad_general)();
	void		(*msp3d_tri_fast_cm)();
	void		(*msp3d_tri_fast_nocm)();
	void		(*msp3d_tri_general)();
	void		(*msp3d_quad_fast_cm)();
	void		(*msp3d_quad_fast_nocm)();
	void		(*msp3d_quad_general)();
	void		(*qm_fast_fbc)();
	void		(*qm_fast_cm)();
	void		(*qm_fast_nocm)();
	void		(*qm_general)();
	void		(*ts_fast_fbc)();
	void		(*ts_fast_cm)();
	void		(*ts_fast_nocm)();
	void		(*ts_general)();
} Xgli_a_functs;    
 
#define XGLI_AFUN(x)	cached_data->a_fun.x

/* This structure stores the cached information that is used to shortcut
   operations in the hardware pipeline. The data here is shared among all
   primitives. */
typedef struct {
	/* the validity of ctx_inst and ctx_info depend solely on
	   the incarnation of the ctx object. Incarnation is specified by
	   the object id */
	Xgl_sgn32		clipmask;

	/* this stores a whole slew of flags */
	Xgl_usgn32		action_flags;

#define	CG6_FLAGS_DO_XFORM	0x1	/* ctx.do_xform */
#define	CG6_FLAGS_IS_NOT_INT	0x2	/* pt_type & XGL_DBL != XGL_INT */
#define	CG6_FLAGS_IS_HOMOG	0x4	/* pt_type & XGL__HOM */
#define	CG6_FLAGS_IS_HOLLOW	0x8	/* ctx.fill_style == HOLLOW */
#define	CG6_FLAGS_DO_CLIP	0x10	/* n_cliprect != 1 */
#define	CG6_FLAGS_DO_EDGES	0x20	/* ctx.surf_edge_flag */
#define	CG6_FLAGS_DO_EDGES_ONLY	0x40	/* ctx.fill_style == EMPTY or HOLLOW */
#define	CG6_FLAGS_DO_MAPPER	0x80	/* mapper != NULL */
#define	CG6_FLAGS_DO_EDGE_FLAGS	0x100	/* doing edges & flag pt type */
#define	CG6_FLAGS_IS_COLOR_PT	0x200	/* is color pt type */
#define	CG6_FLAGS_DO_I2H	0x400	/* must use i2h to map colors */
#define	CG6_FLAGS_DO_EDGE_COLOR	0x800	/* doing edges & color pt type & 
					   right op */
#define	CG6_FLAGS_IS_NOT_POLY	0x1000	/* primitive op is not a poly op */
#define	CG6_FLAGS_DO_QUAD_RECTS	0x2000	/* 2d rects must be drawn as quads */
#define	CG6_FLAGS_IS_FLAG_PT	0x4000	/* is flag pt type */
#define	CG6_FLAGS_DO_PATTERNED	0x8000	/* draw a thin patterned line */
#define	CG6_FLAGS_DO_ALTPAT	0x10000	/* draw an alt-patterned thin line */

#define	CG6_FLAGS_DO_TEC	0x3	/* do_xform | not int pt type */
#define	CG6_FLAGS_DO_KEEP_ROP	0x1040	/* not poly | doing edges only */

	Xgl_usgn32		trans_flags;

#define	CG6_FLAGS_PARAL_XFORM	0x0	/* Parallel transform in the TEC */
#define	CG6_FLAGS_GENE_XFORM	0x1	/* General transform in the TEC */
#define	CG6_FLAGS_4X3_XFORM	0x2	/* 4X3 transform in the TEC */

	/* the offset is the one for the stored pt_type. This is independent
	   of anything else */
	Xgl_pt_type		pt_type;	/*INIT*/
	Xgl_sgn32		pt_size;
	Xgl_sgn32		flag_offset;
	Xgl_sgn32		color_offset;
	Xgl_sgn32		normal_offset;
	Xgl_sgn32		pt_class;

	/* tec/fbc autoindex regs to use depending on pt type and op */
	Xgl_sgn32		* point_x;
	Xgl_sgn32		* line_x;
	Xgl_sgn32		* rect_x;
	Xgl_sgn32		* tri_x;
	Xgl_sgn32		* quad_x;

	/* the validity of this is based on the clip id for the current
	   raster object. This is affected if ras_obj_id changes  */
	Xgl_sgn32		clip_id;
	Xgl_irect		* cliprect;	/*INIT*/
	Xgl_sgn32		size_of_cliprect;/* bytes for rect array */
	Xgl_sgn32		n_cliprect;
	Xgl_sgn32		clip_action;	/* one of: */

#define	CG6_DO_HW	1			/* execute the h/w pipeline */
#define	CG6_DO_SW	2			/* go to s/w */
#define	CG6_DO_RETURN	3			/* nothing to do, return */

	Xgl_sgn32		sf_color;	/* surf front color */
	Xgl_sgn32		e_color;	/* edge color */
	Xgl_sgn32		ea_color;	/* edge alt color */
	Xgl_sgn32		l_color;	/* line color */
	Xgl_sgn32		la_color;	/* line alt color */
	Xgl_sgn32		t_color;	/* text color */
	Xgl_sgn32		m_color;	/* marker color */
	Xgl_usgn32		sf_pat[8];	/* surf front pattern */
	Xgl_usgn32		sb_pat[8];	/* surf back pattern */
	Xgl_sgn32		pat_loaded;	/* a combination of: */

#define CG6_PAT_LOADED_INIT	0x80000000
#define CG6_NO_PAT	0
#define CG6_PAT		1
#define CG6_SBACK	0
#define CG6_SFRONT	2


	Xgl_operator		last_prim_op;	/* INIT*/
						/* last primitive performed */

	Xgl_sgn32		p_rop;		/* rop to use for polygons */
	Xgl_sgn32		c_rop;		/* rop to use for circles */
	Xgl_sgn32		e_rop;		/* rop to use for poly edges */
	Xgl_sgn32		l_rop;		/* rop to use for polylines */

	Xgl_sgn32		lpat_pattern;	/* Low-order 16 bits store
						   the bits that determine
						   the line pattern; 1 =
						   draw, 0 = don't */
	Xgl_sgn32		lpat_offset;	/* signed offset in above
						   to start drawing at */

	/* the following maintain a copy of the data that is stored in the
	   FBC to avoid unnecessary loads. */
	Xgl_sgn32		rop;		/* INIT */
	Xgl_sgn32		bg_index;	/* INIT */

	/* this maintains a copy of the data actually in the TEC */
	Xgl_sgn32		clipcheck;	/* INIT */

} Cg6_cached_data;


#endif  /* _XGLI_GXCACHEDDATA_H */
