#ident "@(#)sh_PATH.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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


/*
 * PATH.H - PATH object information
 */

/* based on rev 5.49 */
#ifndef	_SH_CLASS_PATH

/*
 * PATH attributes.
 */
typedef enum
  {
   PATH_TYPE,		/* type of path */
   PATH_SIZE,		/* path size */
   PATH_DATA,		/* path data area */
  } PATH_attr;

/*
 * PATH types
 */
#define	PATH_GENERIC	0
#define	PATH_IMMEDIATE	1
#define	PATH_PRIVATE	2

/*
 * Path dispatch info (path_disp)
 * This field is combined with ctx_pipe_type to determine
 * how to render a path. These bits may not overlap ctx_pipe_type.
 *
 * 8 7 6 5 4 3 2 1 0
 * ----- ----- --- -
 *   |     |    |  |_ CTX_RENDER
 *   |     |    |____ FB_PIPE_xxx
 *   |     |_________ PATH_DISP_xxx
 *   |_______________ not used
 */
#define	PATH_DISP_IMM	8
#define	PATH_DISP_FROZ	16
#define	PATH_DISP_CUR	32

typedef Unsgn8 PATH_type;

/*
 * Clear_Path arguments
 */
#define	PATH_INIT	1	/* Reset geometry, make path data */
#define PATH_RESET	2	/* Remove geometry, free path data */

/*
 * Path file information
 */
#define	PATH_FILE_NAME	0	/* file name specified */
#define	PATH_FILE_FD	1	/* file descriptor specified */
#define	PATH_FILE_NOCLOSE 2	/* don't close file */

/*
 * Read_Path information
 *
 * PATH_ITEM		generic path item
 * PATH_ITEM_TYPE	type of path item (any opcode)
 * PATHREADER		path readback handle
 *
 * Path_Item_Type(pi)	returns opcode (PATH_ITEM_TYPE) of path item
 * Path_Item_Point(pi)	returns 1 if path item is point, else 0
 */
#define	PATH_READ_POINTS 0	/* read all opcodes */
#define	PATH_READ_ALL	1	/* read only points */
#define	PATH_READ_AREA	2	/* read path area */
#define	PATH_READ_ABORT	3	/* abort path readback */
#define	PATH_READ_COMPRESS 4	/* compress moves before readback */

typedef struct { Unsgn32 t; } PATH_ITEM_TYPE;

/*
 * Apply_Path arguments
 * CTX_APPLY_MODEL	apply model transform
 * CTX_APPLY_VIEW	apply view transform
 * CTX_APPLY_VDC	apply vdc transform
 * CTX_APPLY_CLIP	apply view clip (clip to view volume)
 * CTX_APPLY_LINE_STYLE	apply line pattern (dash the path)
 * CTX_APPLY_LINE_SIZE	apply line size (widen the path)
 * CTX_APPLY_FLATNESS	apply flatness (flatten the path)
 */
#define	CTX_APPLY_LINE_STYLE	0x20
#define	CTX_APPLY_LINE_SIZE	0x40
#define	CTX_APPLY_FLATNESS	0x80

/*
 * Curve forms
 */
typedef enum
  {
   PATH_CURVE_BEZIER,		/* Bezier curves */
   PATH_CURVE_BSPLINE,		/* B-spline curves */
  } PATH_curve_form;

#define	PATH_CURVE_MAX_ORDER	4
#ifdef	LITTLEENDIAN
typedef struct
  {
   unsigned short  t, dd;
   PATH_curve_form form : 8;
   unsigned char   order;
  } PATH_ITEM_CURVE;

#else	/* LITTLEENDIAN */
typedef struct
  {
   unsigned short  dd, t;
   PATH_curve_form form : 8;
   unsigned char   order;
  } PATH_ITEM_CURVE;

#endif	/* LITTLEENDIAN */

/*
 * PATH flags
 */
#define	PATH_HAS_CLOSE	2
#define	PATH_HAS_FLOAT	PT_FLT2D
#define PATH_PROTECTED	8
#define PATH_HAS_ARCS	16

typedef union
  {
   PATH_ITEM_TYPE type;
   COLOR 	  color;
   POINT 	  point;
   short	  rect;
   PATH_ITEM_CURVE curve;
  } PATH_ITEM;

#define	Path_Item_Type(pi) (((PATH_POINT *) (pi))->b.t)
#define	Path_Item_Point(pi) (Path_Item_Type(pi) < PT_OP_MAX)

/*
 * External PATH operators.
 *
 * Next_Path((PATHREADER *) pr)		read next path item
 *
 * PATH Create_Path()			create a PATH object
 * Destroy_Path(path)			destroy a path
 * Get_Path(path, attr)			get path attribute
 * Set_Path(path, attr, val)		set path attribute
 * Clear_Path(path, how)		remove all elements from the path
 * Transform_Path(path, trans)		transform path
 * Read_Path(path, pr, how)		setup for path readback
 * Display_Path(path, ctx)		display path in context
 * Copy_Path(src, dst)			make copy of path
 * Overlap_Path(path1, path2)		determine if paths overlap
 * ReadFile_Path(path, file, opt)	read path from file
 * WriteFile_Path(path, file, opt)	write path into file
 *
 * Print_Path(path)			print path elements
 * Extend_Path(path, size)		extend path data area
 * Update_Path(path, ctx)		update untransformed path points
 * Attach_Path(path, ctx)		attach path to coontext
 * Pen_Path(path, point)		return last pen position untransformed
 * RasterPen_Path(path, point)		return last pen position transformed
 * Bound_Path(path, org, dim)		Retuns the bounding rectangle of a path
 */
#define	PATH_OP_Destroy		0
#define	PATH_OP_Init		1
#define	PATH_OP_Get		2
#define	PATH_OP_Set		3
#define	PATH_OP_Print		4
#define	PATH_OP_Clear		5
#define	PATH_OP_Transform	6
#define	PATH_OP_Read		7
#define	PATH_OP_Copy		8
#define	PATH_OP_Overlap		9
#define	PATH_OP_Attach		10
#define	PATH_OP_Extend		11
#define	PATH_OP_ReadFile	12	
#define	PATH_OP_WriteFile	13
#define	PATH_OP_Pen		14
#define	PATH_OP_RasterPen	15
#define	PATH_OP_Apply		16
#define	PATH_OP_Clone		17
#define	PATH_OP_Bound		18
#define	PATH_OPERS		19

#define	Create_Path	sh_Create_Path
#define	Temp_Path	sh_Temp_Path
extern	PATH	sh_Create_Path();
extern	PATH	sh_Temp_Path();

#define	Destroy_Path(p)		Destroy_Obj(p)
#define	Next_Path(pr)		(*((pr)->prd_func))(pr)
#define	Clear_Path(p,h)		((int) GetOper_Obj(p, PATH_OP_Clear)(p, h))
#define	Transform_Path(p,t)	((PATH) GetOper_Obj(p, PATH_OP_Transform)(p,t))
#define	Read_Path(p,r,h)	((void) GetOper_Obj(p, PATH_OP_Read)(p,r,h))
#define	Copy_Path(p,d)		((PATH) GetOper_Obj(p, PATH_OP_Copy)(p,d))
#define	Clone_Path(p,d)		((PATH) GetOper_Obj(p, PATH_OP_Clone)(p,d))
#define	Bound_Path(p,o,d)	((PATH) GetOper_Obj(p, PATH_OP_Bound)(p,o,d))
#define	ReadFile_Path(p,f,o)	((PATH) GetOper_Obj(p, PATH_OP_ReadFile)(p,f,o))
#define	WriteFile_Path(p,f,o)	((PATH) GetOper_Obj(p, PATH_OP_WriteFile)(p,f,o))

#define	Print_Path(p)		((void) GetOper_Obj(p, PATH_OP_Print)(p))
#define	Extend_Path(p,s)	((PATH) GetOper_Obj(p, PATH_OP_Extend)(p,s))
#define	Attach_Path(p,c)	((PATH) GetOper_Obj(p, PATH_OP_Attach)(p,c))
#define	Overlap_Path(p1,p2)	((int) GetOper_Obj(p1, PATH_OP_Overlap)(p1,p2))
#define	Pen_Path(p,pen)		((int) GetOper_Obj(p, PATH_OP_Pen)(p,pen))
#define	RasterPen_Path(p,pen)	((int) GetOper_Obj(p, PATH_OP_RasterPen)(p,pen))
#define	Apply_Path(s,d,c,w)	((PATH) GetOper_Obj(s, PATH_OP_Apply)(s,d,c,w))

#define Protect_Path(p)		((p)->path_flags |= PATH_PROTECTED)
#define IsProtected_path(p)	((p)->path_flags & PATH_PROTECTED)

#define	Display_Path(p,c) Path_Raster((c)->CTX_RASTER, p, (c), CTX_RENDER)


/****
 *
 * Update_Path(path, ctx)
 * Transform the non-transformed contents of current path by
 * path construction transform.
 *
 ****/
#define	Update_Path(p,c) { int temp;				\
	if ((p->path_cur = c->ctx_buf_ptr - c->ctx_buf_top) && 	\
	    (p->path_cur > p->path_mark))			\
	  {							\
	   temp = p->path_mark;					\
	   Path_Transform(c->ctx_ctm, p, temp),			\
	   p->path_mark = p->path_cur;				\
	  } }



struct class_PATH
  {
#include "sh_PATH.ah"
  };

typedef struct
  {
   PATH_ITEM	*(*prd_func)();	/* readback function */
   struct obj_hdr prd_obj;	/* path object header */
   struct class_PATH prd_path;	/* path we are reading back */
  } PATHREADER;

/*
 * Get_Path(path, attr)
 * Fast way to access path attributes.
 * This macro depends on the "attr" argument being a compile time constant.
 */
#ifndef	SH_MONITOR

#define	Get_Path(p,a)	CAT(a,get)((PATH)(p))
#define	R_Get_Path(p,a)	CAT(a,get)((PATH)(p))

#else	/* SH_MONITOR */

#define	Get_Path(p,a)	CAT(a,get)((PATH)sh_Monitor_Get_Path(p))
#define	R_Get_Path(p,a)	CAT(a,get)((PATH)sh_Monitor_Get_Path(p))

#endif	/* SH_MONITOR */

#define PATH_TYPEget(p)	((p)->PATH_TYPE)
#define PATH_EMPTYget(p) (R_Get_Path(p, PATH_SIZE) == 0)
#define PATH_SIZEget(p) ((int) GetOper_Obj(p, PATH_OP_Get)(p, PATH_SIZE))

/* Set_Path is not yet a real operator */

#ifndef	SH_MONITOR

#define	Set_Path(p,a,v)	CAT(a,set)(p,v)

#else	/* SH_MONITOR */

#define	Set_Path(p,a,v)	CAT(a,set)((PATH)sh_Monitor_Set_Path(p),v)

#endif	/* SH_MONITOR */

#define	path_markset(p,v) (p->path_mark = v)
#define	PATH_SIZEset(p,v) \
	((p->path_end < v) && Extend_Path(p, v * sizeof(PATH_POINT)))

extern	SHAPE	sh_empty_shape;

#define	_SH_CLASS_PATH
#endif	/* _SH_CLASS_PATH */

