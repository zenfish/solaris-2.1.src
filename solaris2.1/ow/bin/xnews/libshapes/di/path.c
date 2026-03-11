#ident "@(#)path.c	23.16 91/11/14 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@@  @   @
 *	@   @  @   @    @    @   @
 *	@@@@   @@@@@    @    @@@@@
 *	@      @   @    @    @   @
 *	@      @   @    @    @   @
 *
 *	PATH Object Operators
 *
 ****/
#include <fcntl.h>
#include "di/shapes.h"
#include "sh_TRANS.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_SHAPE.h"
#include "sh_draw.h"
#include "di/shape.h"
#include "di/fb_ctx.h"
#include "di/fb_trans.h"
#include "di/path.h"
#include "di/pt_uns.h"

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#undef fracti
#define fracti(x) (x)
#define Real float
#else
#define Real fract
#endif

/*
 * DESTROY_DATA - destroy path data area
 */
#define	DESTROY_DATA(p) {		\
	Destroy_Obj((p)->path_data);	\
	(p)->path_cur = 0;		\
	(p)->path_end = 0;		\
	(p)->path_data = NULL; }
/*
 * CREATE_DATA - create path data area.
 */
#ifndef	ADD_OOM_CHECKS
#define CREATE_DATA(path, size) \
	if (path->path_data = New_Obj(CLASS_PATH_DATA, size))	\
	   Use_Obj(path->path_data)
#else
#define CREATE_DATA(path, size) \
	{ if (path->path_data = New_Obj(CLASS_PATH_DATA, size))	\
	   Use_Obj(path->path_data); \
	  else \
    	   return(NULL); }
#endif	ADD_OOM_CHECKS

/*
 * INIT_DATA - intialize path data pointer.
 */
#define INIT_DATA(path) \
	path->path_cur = 0;				\
	assert(Get_Obj(path->path_data, OBJ_SIZE));	\
	path->path_end =				\
		(Get_Obj(path->path_data, OBJ_SIZE) / sizeof(PATH_POINT)) - 1

	Unsgn8	sh_path_dbg;
	PATH_POINT sh_p;

/*****
 *
 *  SOME GENERAL COMMENTS ON HOW PATHS ARE COPIED
 *
 *	In order to put off physically copying a path as long
 *	as possible, Shapes  doesn't actually copy
 * 	a path's data, it just points the latest copy
 *	of a path towards  data that many paths can share. 
 *	The paths that share data are organized into a parent-child
 *	list, where the parent is the source of
 *	a copy and the child is the destination.
 *	The lowest level child is free
 *	to add new points and new transforms 
 *	without concern for the other paths, since the 
 *	parent paths know that their data is good only up to
 *	the point where the copy occured (parent_path->path_cur). 
 *	[An important exception to the above is Transform_Path().
 *	In this function, the child is split off from
 *	its parents before the transforms occur.]
 *
 *	A parent path is frozen.
 *	Frozen paths use the object extension mechanisms
 *	to change  the meanings of 
 *	Update_Path(), Transform_Path(), Attach_Path(), and
 *	most importantly, Extend_Path().  If you look at
 *	extend_frozen_path(), you will see that it creates
 *	a new data area for a frozen path when one
 *	appends new data to it. 
 *
 ****/
#define	UPD_PATH_PTR(P) \
	if (P->path_ctx)	\
	   P->path_cur = (P->path_ctx)->ctx_buf_ptr - (P->path_ctx)->ctx_buf_top

/****
 *
 * UNLINK_PATH(path)
 * Remove the given path from the copy list for it's data area
 *
 ****/
#define	UNLINK_PATH(path) {					\
	if (path->path_parent)					\
	   path->path_parent->path_child = path->path_child;	\
	if (path->path_child)					\
	   path->path_child->path_parent = path->path_parent;	\
	path->path_child = NULL;				\
	path->path_parent = NULL;				\
}

/****
 *
 * UPD_CTX_PTRS(path)
 * Restore context pointers of current path
 *
 ****/
#define	UPD_CTX_PTRS(path, ctx) (			\
	   ctx->ctx_buf_top = Get_Path(path, path_start),	\
	   ctx->ctx_buf_ptr = path->path_cur + ctx->ctx_buf_top, \
	   ctx->ctx_buf_end = path->path_end + ctx->ctx_buf_top )

/****
 *
 * FREEZE_CTX_PTRS(path, ctx)
 * Freeze context pointers of current path. Forces all pointers
 * to reference the same global data location. When a path item
 * is added, it is put in this location and Extend_Path is
 * immediately called to create a path data area and store the
 * newly added item into it.
 *
 ****/
#define	FREEZE_CTX_PTRS(path, ctx) { \
	   ctx->ctx_buf_top = &sh_p - path->path_cur; \
	   ctx->ctx_buf_ptr = &sh_p; ctx->ctx_buf_end = &sh_p; }

/****
 *
 * Create_Path(type, root)
 * Creates, initializes and references a PATH object.
 *
 * Temp_Path(type, root)
 * Creates and initializes a PATH object.
 *
 * returns:
 *   PATH object ID or NULL on error.
 *
 * notes:
 * The implementation of a PATH object depends on the RASTER
 * it is associated with. After creating the path, we change
 * the OBJ_CLASS_TYPE field of the PATH to be the same as it's
 * root raster. If that raster does not use the generic PATH
 * implementation (the one in this module), a non-generic PATH
 * initialization routine will be invoked by Init_Obj.
 * Otherwise, Init_Obj invokes the init_path routine in this module.
 *
 * Because OBJ_CLASS_TYPE must be set, Create_Path/Temp_Path
 * cannot be macro calls to the generic object creation routines
 * Create_Obj/Temp_Obj.
 *
 * For path type PATH_PRIVATE, the path data area is maintained by
 * the user. The initial address of this data area and the initial
 * value of the PATH_DATA attribute are given by the "root" argument.
 *
 ****/
PATH
sh_Create_Path(type, root)
	int	type;
	OBJID	root;
{
FAST    PATH	path;

        if (!(path = (PATH) New_Obj(CLASS_PATH, 0)))
	   return (NULL);	/* OOM OK */
	if (type != PATH_PRIVATE && root)
	   Set_Obj(path, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	if (path = (PATH) Init_Obj(path, type, root))
	   Use_Obj(path);
	return (path);	/* OOM OK - Returns NULL from INit... */
}

PATH
sh_Temp_Path(type, root)
	int	type;
	OBJID	root;
{
FAST    PATH	path;

        if (!(path = (PATH) New_Obj(CLASS_PATH, 0)))
	   return (NULL); /* OOM OK */
	if (type != PATH_PRIVATE && root)
	   Set_Obj(path, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	return ((PATH) Init_Obj(path, type, root)); /* OOM OK - Returns NULL
						       from Init... */
}

/****
 *
 * Init_Obj(path, type, root)
 * Initialize path. No geometry or area (path is empty).
 *
 * returns:
 *   PATH object (successful creation/initialization
 *   NULL on error
 *
 ****/
static PATH
init_path(path, type, root)
FAST	PATH	path;
	PATH_type type;
	OBJID	root;
{	
	memset(path, 0, sizeof(struct class_PATH));
	switch (path->PATH_TYPE = type)
	  {
	   case PATH_IMMEDIATE:
	   path->path_disp |= PATH_DISP_IMM;
	   break;

	   case PATH_PRIVATE:
	   path->path_data = root;
	   path->path_flags = PATH_HAS_CLOSE;
	   Set_Obj(path, OBJ_CLASS_ID, CLASS_PPATH);
	   break;
	  }
	return (path);
}

/****
 *
 * Clear_Path(path, how)
 *   PATH_INIT			Initialize path, make data area
 *   PATH_RESET 		Remove path geometry.
 *
 * notes:
 *   If the path has no data area (path_data), one is created.
 *   Any existing path data area is neither destroyed nor resized..
 *   The path pointers are set so that the path is empty.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
clear_path(path, how)
FAST	PATH	path;	/* INP path object to replace */
	Unsgn8	how;	 /* INP RESET or INIT */
{
/*    --uses--			 */
FAST	CONTEXT	ctx;
FAST	PATH	parent;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Clear_Path(0x%x, %d)\n", path, how);
#endif
#ifndef	ADD_OOM_CHECKS
	if (!(how & (PATH_RESET | PATH_INIT))) return;
#else
	if (!(how & (PATH_RESET | PATH_INIT))) return(1);
#endif	ADD_OOM_CHECKS
/*
 * PATH_RESET Remove path geometry
 * The path has no data area. We point all internal pointers at
 * an external POINT structure, sh_p so that path construction will
 * always attempt to extend the path.
 */
	if (how & PATH_RESET)
	  {
	   if (path->path_parent || path->path_child)
	      uncopy_path(path);
	   DESTROY_DATA(path);
	   path->path_flags = 0;
	   path->path_penofs = path->path_mark = 0;
	   path->path_rendered = path->path_analysis = 0;
	   if (ctx = path->path_ctx)
	      FREEZE_CTX_PTRS(path, ctx);
#ifndef	ADD_OOM_CHECKS
	   return;
#else
	   return(1);
#endif	ADD_OOM_CHECKS
	  }
/*
 * PATH_INIT Reset path geometry, do not remove.
 * If path is a copy, unlink it from copy list and remove data area.
 * This will force allocation of a new data area below.
 */
	   if (path->path_parent || path->path_child)
	     {
	      uncopy_path(path);
	      DESTROY_DATA(path);
	     }
/*
 * If there is no data area, one is created.
 * We always leave enough room in the path for an extra POINT.
 * If the data area creation was not successful, we point the
 * context at a temporary POINT structure.
 */
	   path->path_flags = 0;
	   path->path_penofs = path->path_mark = 0;
	   path->path_rendered = path->path_analysis = 0;
	   if (!(path->path_data)) CREATE_DATA(path, PATH_INIT_SIZE); /* Can run OOM */
	   ctx = path->path_ctx;
	   if (path->path_data)
	     {
	      INIT_DATA(path);
	      if (ctx) UPD_CTX_PTRS(path, ctx);
	     }
	   else if (ctx) FREEZE_CTX_PTRS(path, ctx);
#ifdef	ADD_OOM_CHECKS
    return(1);
#endif	ADD_OOM_CHECKS
}

/****
 *
 * Destroy_Path(pathobj)
 * Destroy a PATH object. (Removes references to path data area
 * and path shape). If the path has a parent in the copy list,
 * do not free data area (parent will use it).
 *
 ****/
static void
destroy_path(path)
/*    --needs--		 */
FAST	PATH	path;
{
FAST	PATH	parent;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Destroy_Path(0x%x)\n", path);
#endif
	path->path_ctx = NULL;
	clear_path(path, PATH_RESET);	/* OOM OK - Assume data present */
}

/****
 *
 * Extend_Path(path, resize)
 * Extend a PATH object by RESIZE bytes. The path data area may be
 * replaced by another, larger object and the path pointers may be
 * relocated to the new data area.
 * If the path is the current path of any context, the local context
 * path pointers are updated.
 *
 * If the path has no data area (geometry has been removed),
 * one is allocated. The current pointer is set to the end pointer.
 * It is assumed that Extend_Path is called AFTER the
 * item has been added and that the path always has room for the
 * largest item (a POINT structure).
 *
 * returns:
 *   -> next available position in path
 *   NULL on error
 *
 ****/
static PATH_POINT *
extend_path(path, resize)
/*    --needs--		 */
FAST	PATH	path;	/* INP path object to extend */
	Unsgn32	resize;	/* INP amount to resize (in bytes) */
{
/*    --calls--			 */
extern	OBJID	extend_data();	/* extend data area */

/*    --uses--			 */
FAST	CONTEXT	ctx;

/*
 * If there is no geometry area, create one.
 * Leave enough room in the path for an extra POINT.
 * The POINT to be added to the path is stored in sh_p and
 * is copied to the new data area.
 * If a new geometry area cannot be create (allocation error)
 * leave the context pointing to sh_p (as it was).
 */
#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Extend_Path(0x%x, resize = 0x%x)\n", path, resize);
#endif
	assert(!PathFrozen(path));
	assert(resize);
	ctx = path->path_ctx;
	if (!path->path_data)			/* no geometry area? */
	  {
	   path->path_penofs = path->path_mark = 0;
	   if (resize < PATH_INIT_SIZE) resize = PATH_INIT_SIZE;
	   CREATE_DATA(path, resize);		/* create geometry area */
	   if (!(path->path_data))		/* allocation error? */
	      return (NULL);
	   INIT_DATA(path);			/* initialize path ptrs */
	   if (ctx)				/* append item to path */
	     {
	      FAST int n;			/* # items added (0 or 1) */

	      n = ctx->ctx_buf_ptr - &sh_p;	/* how many elements added */
	      UPD_CTX_PTRS(path, ctx);		/* ctx ptrs -> new data area */
	      *(ctx->ctx_buf_ptr) = sh_p;	/* copy item to path */
	      ctx->ctx_buf_ptr += n;		/* advance ctx ptrs */
	     }
	   return (path->path_cur + Get_Path(path, path_start));
	  }
/*
 * Geometry area exists. Extend it and update pointers.
 */
	UPD_PATH_PTR(path);
	extend_data(path, resize);
	if (ctx) UPD_CTX_PTRS(path, ctx);
       {
	FAST	PATH	parent = path;

	while (parent = parent->path_parent)
	   parent->path_data = path->path_data;
       }
	return (path->path_cur + Get_Path(path, path_start));
}


/****
 *
 * Overlap_Path(path1, path2)
 * Determine if the two paths overlap.
 *
 * returns:
 *   0 = paths do not overlap.
 *   1 = path overlap.
 *	
 ****/
static int
overlap_path(path1, path2)
	PATH	path1, path2;
{
/*    --uses--			 */
FAST	SHAPE	shape;
	POINT_2D *p11, *p12, *p21, *p22;

#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Overlap_Path(0x%x, 0x%x)\n", path1, path2);
#endif
	if (path1 == path2) return (1);
	assert(Get_Obj(path2, OBJ_BASE) == CLASS_PATH);
/*
 * Derive the bounding boxes and see if they overlap.
 */
	Bound_Path(path1, p11, p12);
	p12->x += p11->x;
	p12->y += p12->y;
	Bound_Path(path2, p21, p22);
	p22->x += p21->x;
	p22->y += p22->y;
	if ((p12->x <= p21->x) || (p22->x <= p11->x))
	   return (0);
	if ((p12->y <= p21->y) || (p22->y <= p11->y))
	   return (0);
        return (1);
}

/****
 *
 * Get_Path(path, attr)
 * Inquire PATH object attribute.
 *
 *   PATH_TYPE	(PATH_type) type of path
 *   PATH_SIZE	(int) number of bytes in path geometry
 *
 ****/
static OBJID
get_path(path, attr)
/*    --uses--			 */
FAST	PATH	path;		/* path to inquire */
	PATH_attr attr;		/* attribute to look for */
{
/*    --calls--			 */
local	void	pathbbox();	/* calculate path bounding box from geometry */

/*    --uses--			 */
FAST	SHAPE	shape;
FAST	Unsgn8	status;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Get_Path(0x%x, %d)\n", path, attr);
#endif
	switch (attr)
       {
	case	PATH_TYPE: return ((OBJID) path->PATH_TYPE);
/*
 * PATH_SIZE - number of elements in the path
 */
	case    PATH_SIZE:
	UPD_PATH_PTR(path);
	return ((OBJID) path->path_cur);
       }
}
 
/****
 *
 * Set_Path(path, attr)
 * Set PATH object attribute.
 *
 ****/
static OBJID
set_path(path, attr, val)
/*    --uses--			 */
FAST	PATH	path;		/* path to inquire */
	PATH_attr attr;		/* attribute to look for */
	int	val;
{
/*    --uses--			 */

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Set_Path(0x%x, %d, %d)\n", path, attr, val);
#endif
	if (attr == PATH_SIZE)
	   return (Extend_Path(path, val * sizeof(PATH_POINT))); /* OOM OK */
}
 


/****
 *
 * Bound_Path(path, org, dim)
 * Calculates the path bounding box from path geometry and
 * set org, dim arguments. If the path is empty,
 * its bounding box has (0,0) dimensions.
 * The bounding rectangle arithmetic is done internally using fract
 * arithmetic.  If the path geometry exceeds the range of fract,
 * incorrect results may be returned.
 *
 * Return:
 *     0 = path is empty.  Bounding box is not computed.
 *    Non-zero value to indicate bounding box is valid.
 ****/
static
bound_path(path, org, dim)
/*    --needs--		 */
FAST	PATH	path;	/* path whose bounding box we need */
	POINT   *org;
	POINT   *dim;
{
/*    --calls--			 */
local	void	compress_moves();/* compress sequences of MOVExxx */

/*    --uses--			 */
FAST	PATH_POINT *pptr, *end;
FAST	Real	xmin, ymin, xmax, ymax;
FAST	CONTEXT	ctx;
	POINT_2D pen, last_move;
	int use_last_move=0, bbox_empty = 1;

	Point_2D(org, 0, 0);
	Point_2D(dim, 0, 0);
	if (ctx = path->path_ctx) Update_Path(path, ctx);
	if (Path_Empty(path)) return 0;
	xmax = fracti(SH_XMIN); ymax = fracti(SH_YMIN);
	xmin = fracti(SH_XMAX); ymin = fracti(SH_YMAX);
	Point_2D(&pen, 0, 0);
	if (path->path_penofs < path->path_cur) {
	    compress_moves(path);
	    path->path_penofs = path->path_cur;
	}
	pptr = Get_Path(path, path_start);
	end = pptr + path->path_cur;
	--pptr;
	while (++pptr < end) switch (pptr->b.t)
	  {
#ifndef NEWSHAPE
	   case PT_MOVE_B2D:	/* absolute fract */
	   pen.x = pptr->b.x;
	   pen.y = pptr->b.y;
	   goto compress_moves;

	   case PT_MOVEREL_B2D:	/* relative fract */
	   pen.x += pptr->b.x;
	   pen.y += pptr->b.y;
	   goto compress_moves;

	   case PT_CURVE_B2H:
	   pen.x = pptr->b.x;
	   pen.y = pptr->b.y;
	   ++pptr;		/* skip W */
	   goto bbox;

	   case PT_LINE_B2D:
	   case PT_CURVE_B2D:
	   pen.x = pptr->b.x;
	   pen.y = pptr->b.y;
	   goto bbox;

	   case PT_LINEREL_B2D:
	   pen.x += pptr->b.x;
	   pen.y += pptr->b.y;
	   goto bbox;
#endif /* NEWSHAPE */

	   case PT_MOVE_F2D:	/* absolute float */
	   pen.x = fractf(pptr->f.x);
	   pen.y = fractf(pptr->f.y);
	   goto compress_moves;

	   case PT_MOVEREL_F2D:	/* relative float */
	   pen.x += fractf(pptr->f.x);
	   pen.y += fractf(pptr->f.y);
compress_moves:
	   last_move = pen;
	   use_last_move = 1;
	   break;

	   case PT_CURVE_F2H:
	   pen.x = fractf(pptr->f.x);
	   pen.y = fractf(pptr->f.y);
	   ++pptr;		/* skip W */
	   goto bbox;

	   case PT_LINE_F2D:
	   case PT_CURVE_F2D:
	   pen.x = fractf(pptr->f.x);
	   pen.y = fractf(pptr->f.y);
	   goto bbox;

	   case PT_LINEREL_F2D:
	   pen.x += fractf(pptr->f.x);
	   pen.y += fractf(pptr->f.y);
bbox:
	   if (use_last_move) {
	       if (xmin > last_move.x) xmin = last_move.x;
	       if (ymin > last_move.y) ymin = last_move.y;
	       if (xmax < last_move.x) xmax = last_move.x;
	       if (ymax < last_move.y) ymax = last_move.y;
	       use_last_move = 0;
	   }
	   if (xmin > pen.x) xmin = pen.x;
	   if (ymin > pen.y) ymin = pen.y;
	   if (xmax < pen.x) xmax = pen.x;
	   if (ymax < pen.y) ymax = pen.y;
	   bbox_empty = 0;
	   break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   case PATH_CURVE:
	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   printf("Bound_Path: bad opcode 0X%X\n", Path_Item_Type(pptr));
	  }
	if (bbox_empty) {
	    xmin = xmax = pen.x;
	    ymin = ymax = pen.y;
	}
	Point_2D(org, xmin, ymin);
	Point_2D(dim, xmax - xmin, ymax - ymin);
#ifdef	DEBUG
	if (sh_path_dbg)
#ifndef NEWSHAPE
	   eprintf("pathbbox(0x%x, (%d,%d) (%d,%d))\n",
#else
	   eprintf("pathbbox(0x%x, (%f,%f) (%f,%f))\n",
#endif /* NEWSHAPE */
		   xmin, ymin, xmax - xmin, ymax - ymin);
#endif
	return 1;
}

static readfile_path() {}
static writefile_path() {}


#ifdef	DEBUG
/****
 *
 * Print_Path(path)
 * Print contents of path.
 *
 ****/
static void
print_path(path)
/*    --needs--			 */
FAST	PATH	path;
{
/*    --uses--			 */
FAST	PATH_POINT *pptr;
FAST	PATH_POINT *end;
FAST	char	*s;

	if (!path->path_data || Path_Empty(path))
	  {
	   printf("Print_Path: path is empty\n");
	   return;
	  }
	pptr = Get_Path(path, path_start) - 1;
	end = pptr + path->path_cur;
	assert(pptr <= end);
	while (++pptr <= end) switch (pptr->b.t)
	  {
#ifndef NEWSHAPE 
	   case	PT_LINE_B2D:		/* line absolute int 2D */
	   s = "PT_LINE_B2D";
	   goto i2d;

	   case	PT_LINEREL_B2D:		/* line relative int 2D */
	   s = "PT_LINEREL_B2D";
	   goto i2d;

	   case	PT_MOVE_B2D:		/* move absolute int 2D */
	   s = "PT_MOVE_B2D";
	   goto i2d;

	   case	PT_MOVEREL_B2D:		/* move relative int 2D */
	   s = "PT_MOVEREL_B2D";
	   goto i2d;

	   case PT_CURVE_B2D:		/* curve int 2D */
	   s = "PT_CURVE_B2D";

i2d:	   if (pptr->b.dd && path->path_analysis) printf("0%X:", pptr->b.dd);
	   printf("%s\t(%f, %f)\n", s,
		floatfr(pptr->b.x), floatfr(pptr->b.y));
	   break;

	   case PT_CURVE_B2H:		/* curve int 2H */
	   s = "PT_CURVE_B2H";

	   if (pptr->b.dd && path->path_analysis) printf("0%X:", pptr->b.dd);
	   printf("%s\t(%f, %f, ,%f)\n", s,
		floatfr(pptr->b.x), floatfr(pptr->b.y), floatfr((pptr+1)->b.x));
	   ++pptr;
	   break;
#endif /* NEWSHAPE */

	   case	PT_LINE_F2D:		/* line absolute flt 2D */
	   s = "PT_LINE_F2D";
	   goto f2d;

	   case	PT_LINEREL_F2D:		/* line relative flt 2D */
	   s = "PT_LINEREL_F2D";
	   goto f2d;

	   case	PT_MOVE_F2D:		/* move absolute flt 2D */
	   s = "PT_MOVE_F2D";
	   goto f2d;

	   case	PT_MOVEREL_F2D:		/* move relative flt 2D */
	   s = "PT_MOVEREL_F2D";
	   goto f2d;

	   case PT_CURVE_F2D:		/* curve flt 2D */
	   s = "PT_CURVE_F2D";

f2d:	   if (pptr->f.dd && path->path_analysis) printf("0%X:", pptr->f.dd);
	   printf("%s\t(%f, %f)\n", s, pptr->f.x, pptr->f.y);
	   break;

	   case PT_CURVE_F2H:		/* curve flt 2H */
	   s = "PT_CURVE_F2H";

	   if (pptr->f.dd && path->path_analysis) printf("0%X:", pptr->f.dd);
	   printf("%s\t(%f, %f, ,%f)\n", s, pptr->f.x, pptr->f.y, (pptr+1)->f.x);
	   ++pptr;
	   break;

	   case PATH_CURVE:
           if ( ((PATH_ITEM_CURVE *) pptr)->form == PATH_CURVE_BEZIER) 
               printf("Curve Type: PATH_CURVE_BEZIER; Order: %d\n",
                ((PATH_ITEM_CURVE *) pptr)->order);
           else
               printf("PATH_CURVE_BSPLINE\n"); 
           break;

	   case PATH_CLOSE:
	   printf("CLOSE\n");
	   break;

	   case PATH_CLOSE_SUB:
	   printf("CLOSE_SUB\n");
	   break;

           case COL_RGB:
           case COL_HSV:
           case COL_INDEX:
	   sh_Print_Color(pptr);
	   break;

	   default:
	   printf("Illegal opcode %d\n", Path_Item_Type(pptr));
	   return;
	  }
	if (pptr->b.t == PATH_END) printf("PATH_END\n");
}

#else	/* DEBUG */
static void print_path() {}
#endif

/****
 *
 * Transform_Path(pathobj, trans/ctx)
 * Transform all points of a PATH object by the given TRANSFORM or
 * CONTEXT object. If a CONTEXT is supplied, the rendering pipeline
 * of that context is used as the transformation to apply (ctx_trans_render).
 * If the path has no geometry but has a SHAPE, the translation factors
 * of the transform are applied to the SHAPE.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
transform_path(path, trans)
/*    --needs--			 */
FAST	PATH	path;
FAST	TRANSFORM trans;
{
/*    --uses--			 */
FAST	CONTEXT	ctx;
	
#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Transform_Path(0x%x, 0x%x)\n", path, trans);
#endif
	assert(trans);
/*
 * If a CONTEXT is passed instead of a TRANSFORM, use the current
 * rendering pipeline as the transformation.
 */
/*
 * If the path has a parent, it is the lowest level child path.
 * We will need to make a copy of its data and then cut it off
 * from the list above it.
 */
	if (ctx = path->path_ctx) Update_Path(path, ctx);
	if (!Path_Empty(path))
	  {
	   if (path->path_parent)		/* is it a copy? */
	     {
	      FAST OBJID   data = path->path_data;
		
	      if (!(data = Copy_Obj(data, Get_Obj(data, OBJ_SIZE))))
#ifndef	ADD_OOM_CHECKS
	         return;
#else
	         return(NULL);
#endif	ADD_OOM_CHECKS
	      uncopy_path(path);
	      Assign_Obj(&(path->path_data), data);
	      if (ctx) UPD_CTX_PTRS(path, ctx);
	     }
	   Path_Transform(trans, path, 0);
	   path->path_rendered = path->path_analysis = 0;
	  }
#ifdef	ADD_OOM_CHECKS
    return(1);
#endif	ADD_OOM_CHECKS
}


/****
 *
 * Read_Path(path, pathreader, what)
 * Set up PATHREADER object for path readback. The items area
 * actually read by the Next_Path operator.
 *
 *   what = PATH_READ_ALL read all path items
 *	    PATH_READ_POINTS only read POINT items (not color, close)
 *	    PATH_READ_ABORT abort readback in progress
 *
 * returns:
 *   NULL on error or (PATHREADER *) initialized as follows:
 *   prd_func	-> Next_Path readback function
 *   prd_path	= PATH object to read back from (copy of original path)
 *
 ****/
static PATH_ITEM *
next_path_bad(pr)
/*    --needs--			 */
FAST	PATHREADER *pr;		/* INP -> path reader */
{
#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Next_Path(pr = 0x%x, BAD)\n", pr);
#endif
	return (NULL);
}

static PATH_ITEM *
next_path_all(pr)
/*    --needs--			 */
FAST	PATHREADER *pr;		/* INP -> path reader */
{
/*    --uses--			 */
static	POINT	p;
FAST	PATH_POINT *pptr; 

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Next_Path(pr = 0x%x, ALL)\n", pr);
#endif
	if (!pr->prd_path.path_data) return (NULL);
	if (pr->prd_path.path_cur >= pr->prd_path.path_end)
	  {
	   Clear_Path(&(pr->prd_path), PATH_RESET);
	   return (NULL);
	  }
	pptr = Get_Path(&(pr->prd_path), path_start) + pr->prd_path.path_cur;
	assert(Path_Item_Type(pptr) < (unsigned short)PATH_END);
/*
 * Copy path item, advance path item pointer
 */
	*((PATH_POINT *) &p) = *pptr++;
	((PATH_POINT *) &p)->b.dd = 0;
	++(pr->prd_path.path_cur);
/*
 * Normal coordinates represented as a single PATH_POINT.
 * Rational curve control points are represented as 2 PATH_POINTs.
 * The first contains the coordinate data (X,Y) or (X,Y,Z).
 * The second contains the W coordinate (in it's X component).
 */
	if (pptr->b.t == PT_W)
	  {
#ifndef NEWSHAPE
	   p.b.w = pptr->b.x;
#else
	   p.f.w = pptr->f.x;
#endif
	   (pr->prd_path.path_cur)++;
	  }
	return ((PATH_ITEM *) &p);
}

static PATH_ITEM *
next_path_points(pr)
/*    --needs--			 */
FAST	PATHREADER *pr;		/* INP -> path reader */
{
/*    --uses--			 */
static	POINT	p;
FAST	PATH_POINT *pptr;
FAST	PATH_POINT *end;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Next_Path(pr = 0x%x, POINTS)\n", pr);
#endif
	if (!pr->prd_path.path_data) return (NULL);
	pptr = Get_Path(&(pr->prd_path), path_start) + pr->prd_path.path_cur;
	end = Get_Path(&(pr->prd_path), path_start) + pr->prd_path.path_end;
	while (pptr < end)
	  {
/*
 * Skip colors, closure, curve info. Only coordinates returned.
 */
	   if (pptr->b.t >= (unsigned short)PT_OP_MAX)
	     {
	      ++(pr->prd_path.path_cur);
	      ++pptr;
	      continue;
	     }
/*
 * Normal coordinates represented as a single PATH_POINT.
 * Rational curve control points are represented as 2 PATH_POINTs.
 * The first contains the coordinate data (X,Y) or (X,Y,Z).
 * The second contains the W coordinate (in it's X component).
 */
	   assert(Path_Item_Type(pptr) < (unsigned short)PT_OP_MAX);
	   *((PATH_POINT *) &p) = *pptr++;
	   ((PATH_POINT *) &p)->b.dd = 0;
	   (pr->prd_path.path_cur)++;
	   if (pptr->b.t == PT_W)
	     {
#ifndef NEWSHAPE
	      p.b.w = pptr->b.x;
#else
	      p.f.w = pptr->f.x;
#endif
	      (pr->prd_path.path_cur)++;
	     }
	   return ((PATH_ITEM *) &p);
	  }
	Clear_Path(&(pr->prd_path), PATH_RESET); /* OOM OK - Returning NULL anyway */
	return (NULL);
}

static
read_path(path, pr, what)
/*    --needs--			 */
FAST	PATH	path;	/* INP path to read */
FAST	PATHREADER *pr;	/* INP path readback handle */
	Unsgn8	what;	/* INP what to read from path */
{
/*    --calls--			 */
local	PATH	copy_path();	/* make copy of path data */
	int	penofs;		/* path_penofs save area */

#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Read_Path(0x%x, pr = 0x%x, what = %d)\n", path, pr, what);
#endif
	switch (what & ~PATH_READ_COMPRESS)	/* what to read */
       {
	default:
	case PATH_READ_ABORT:			/* abort readback */
	if (pr->prd_path.path_data &&
	    (pr->prd_obj.obj_class.id == CLASS_PATH))
	   Clear_Path(&(pr->prd_path), PATH_RESET); /* OOM OK - Assume data present */
	return;

	case PATH_READ_ALL:			/* read all items */
	pr->prd_func = next_path_all;
	pr->prd_path.path_cur = 0;
	break;

	case PATH_READ_POINTS:			/* read only points */
	pr->prd_func = next_path_points;
	break;
       }
	pr->prd_obj.obj_class.type = 0;		/* initialize reader */
	pr->prd_path.path_data = NULL;
	pr->prd_path.path_ctx = NULL;
	pr->prd_path.path_parent = NULL;
	pr->prd_path.path_child = NULL;
	Set_Obj(&(pr->prd_path), OBJ_CLASS_ID, CLASS_PATH);
	if (!path->path_child)			/* path not frozen? */
	   UPD_PATH_PTR(path);			/* update from context */
	penofs = path->path_penofs;
	if (!(what & PATH_READ_COMPRESS))	/* don't compress moves? */
	   path->path_penofs = path->path_cur;	/* suppress compress */
	if (Path_Empty(path) ||			/* path empty? */
	    !copy_path(path, &(pr->prd_path)))	/* OOM OK - path checked off */
	  {
	   path->path_penofs = penofs;		/* restore path_penofs */
	   pr->prd_func = next_path_bad;	/* don't allow read */
	  }
	path->path_penofs = penofs;		/* restore path_penofs */
	pr->prd_path.path_end = pr->prd_path.path_cur;
	pr->prd_path.path_cur = 0;
}

/****
 *
 * Attach_Path(path, ctx)
 * Attach a path to a context, set CTX_PATH attribute
 *
 * 1) If we were already attached to a path, detach from it
 *    Apply path construct transform to pending points
 *    Update path pointer from context pointer
 *    Disassociate path from context
 * 2) Attach new path
 *    Verify the new value represents a PATH
 *    Make user path the current path
 *    Set context pointers from path pointers
 *
 ****/
static PATH
attach_path(newpath, ctx)
/*    --needs--			 */
FAST	CONTEXT	ctx;
FAST	PATH	newpath;
{
/*    --uses--			 */
FAST	PATH	path;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Attach_Path(0x%x, ctx = 0x%x)\n", path, ctx);
#endif
	assert(ctx);
	assert(Get_Obj(ctx, OBJ_BASE) == CLASS_CTX);
	path = Get_Context(ctx, CTX_PATH);
	if (path == newpath) return ((PATH) newpath);
	if (Get_Obj(newpath, OBJ_BASE) != CLASS_PATH)
	  {
	   Error_Context(ctx, SH_CTX_PATH_ATTACH,
		"Set_Context: CTX_PATH not a PATH object.");
	   return (NULL);
	  }
	if (newpath->path_ctx)			/* context already has path? */
	  {
	   Error_Context(ctx, SH_CTX_PATH_USED,
		"Set_Context: Path already in use by another CONTEXT.");
	   return (NULL);
	  }
	if (path) path->path_ctx = NULL;	/* unlink old path */
	Assign_Obj(&(ctx->CTX_PATH), newpath);	/* link path to context */
	newpath->path_ctx = ctx;		/* link context to path */
	if (newpath->path_data)			/* path has geometry? */
	   UPD_CTX_PTRS(newpath, ctx);
	else FREEZE_CTX_PTRS(newpath, ctx);	/* no? point to temp area */
	return ((PATH) newpath);
}

/****
 *
 * (PATH) Copy_Path(src, dst)
 * Makes a copy of source path and stores in destination. Any previous
 * geometry of the destination is discarded.
 *
 * NOTE: This function changes the contents of the path!
 * Geometry is preserved but redundant MOVE and MOVEREL operations
 * may be squeezed out.
 *
 * returns:
 *   PATH object or NULL on error
 *
 * notes:
 * Copy_Path does not really make a copy of the data area of the
 * path. It makes a new path header which references the existing
 * data area. The new path is put into a FROZEN state. If it
 * is the current path of a context, the context pointers are set
 * so that Extend_Path will be called if the user tries to add
 * anything to the path. (In this case, a real copy will be made
 * and the two paths will no longer reference the same data area.)
 * A FROZEN path gets a special set of operators which validate
 * it's data area pointers against those of the lowest-level child
 * copy any time the path is accessed. The child copy may be freely
 * extended and will use the same data area if possible.
 *
 ****/
PATH
copy_path(src, dst)
/*    --needs--		 */
FAST	PATH	src;	/* path to copy from */
FAST	PATH	dst;	/* path to copy to */
{
/*    --calls--			 */
local	void	compress_moves();/* compress sequences of MOVExxx */

/*    --uses--			 */
FAST	OBJID	data;
FAST	CONTEXT	ctx;

#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Copy_Path(src = 0x%x, dst = 0x%x)\n", src, dst);
#endif
	if (dst == src) return (dst);
	if (ctx = src->path_ctx)
	   Update_Path(src, ctx);
	if (dst)
	  {
	   assert(Get_Obj(dst, OBJ_BASE) == CLASS_PATH);
#ifndef	ADD_OOM_CHECKS
	   Clear_Path(dst, PATH_RESET);
#else
	   { if (!Clear_Path(dst, PATH_RESET)) return(NULL); }
#endif	ADD_OOM_CHECKS
	  }
	else if (dst = (PATH) New_Obj(CLASS_PATH, 0))
	  {
	   Use_Obj(dst);
	   memset(dst, 0, Get_Obj(dst, OBJ_SIZE));
	  }
	else return (NULL);	/* OOM OK */
/*
 * If the source path is empty, clear destination and return.
 * If the current path is already in the copy list,
 * Make a new copy of the data area. The new path will be
 * distinct. It will not share data with existing copies.
 */
	if (Path_Empty(src)) return (dst);
	if (src->path_penofs < src->path_cur)
	  {
	   compress_moves(src);
	   src->path_penofs = src->path_cur;
	  }
	dst->path_cur = src->path_cur;
	dst->path_end = src->path_end;
	dst->path_mark = src->path_mark;
	dst->path_penofs = src->path_penofs;
	dst->path_flags = src->path_flags;
	dst->path_rendered = src->path_rendered;
	dst->path_analysis = src->path_analysis;
	data = src->path_data;
/*
 * Freeze the destination path.
 * Set context pointers (if any) to reference a known global point.
 * The current and end are the same to force path extension on
 * any draw operation. The FROZEN path operators are used.
 *
 * If the source is already frozen, it will already have a child and the
 * destination will have to be frozen, too. In this case, we link
 * the destination path into the copy list between the source and its child.
 */
	if (dst->path_data = data)
	  {
	   if (ctx) FREEZE_CTX_PTRS(dst, ctx);
	   Set_Obj(src, OBJ_CLASS_ID, CLASS_FPATH);
	   src->path_disp |= PATH_DISP_FROZ;
	   if (dst->path_child = src->path_child)
	     {
	      src->path_child->path_parent = dst;
	      Set_Obj(dst, OBJ_CLASS_ID, CLASS_FPATH);
	      dst->path_disp |= PATH_DISP_FROZ;
	      if (dst->path_ctx) FREEZE_CTX_PTRS(dst, dst->path_ctx);
	     }
	   if (dst->path_ctx) UPD_CTX_PTRS(dst, dst->path_ctx);
	   src->path_child = dst;
	   dst->path_parent = src;
	  }
	return (dst);
}

/****
 *
 * Clone_Path(srcpath, dstctx)
 * Clone the current path of a context, copying it to another context.
 * Assumptions:
 *   1) source path is NOT frozen.
 *   2) source path is the current path of a context.
 *   3) destination context does not have a current path.
 *	(CTX_PATH may be clobbered indiscriminately without
 *	 checking reference counts).
 *
 * Notes:
 * This routine is used internally by Copy_Context only. To clone a
 * path in a general manner, use Copy_Path.
 *
 ****/
static PATH
clone_path(srcpath, dstctx)
/*    --needs--			 */
FAST	PATH	srcpath;	/* path to clone from */
FAST	CONTEXT	dstctx;		/* destination context for new path */
{
/*    --uses--			 */
FAST	PATH	dstpath;	/* clone of source path */
FAST	CONTEXT	srcctx;		/* context of source path */
/*    --calls--			*/
local   void    compress_moves();       /* compress sequences of MOVExxx */


	srcctx = srcpath->path_ctx;
	assert(srcctx);
	assert(!PathFrozen(srcpath));
/*
 * If the context of the source path indicates the path is empty,
 * create a completely new (empty) path which just contains the
 * source area
 */
	if (Get_Context(srcctx, CTX_EMPTY))
#ifndef	ADD_OOM_CHECKS
	   dstpath = Create_Path(PATH_GENERIC, NULL);
#else
	   { if (!(dstpath = Create_Path(PATH_GENERIC, NULL))) return(NULL); }
#endif	ADD_OOM_CHECKS
/*
 * Make sure untransformed coordinates in the source path are
 * updated before copy and compress sequences of consecutive moves.
 */
	else
	  {
	   Update_Path(srcpath, srcctx);
	   if (srcpath->path_penofs < srcpath->path_cur)
	     {
	      compress_moves(srcpath);
	      srcpath->path_penofs = srcpath->path_cur;
	     }
/*
 * Copy the source path header. If memory cannot be allocated,
 * freeze the context and return NULL to indicate a copy was
 * not made.
 */
	   if (!(dstpath = (PATH) Copy_Obj(srcpath, 0)))
	     {
	      FREEZE_CTX_PTRS(dstpath, dstctx);
	      return (NULL);	/* OOM OK */
	     }
/*
 * Reference the path header and the source path shape.
 * Freeze the source path - only the destination path will be
 * allowed to dynamically grow.
 */
	   Use_Obj(dstpath);
	   Set_Obj(srcpath, OBJ_CLASS_ID, CLASS_FPATH);
	   srcpath->path_disp |= PATH_DISP_FROZ;
	   FREEZE_CTX_PTRS(srcpath, srcctx);
/*
 * Link the destination path into the path copy list between
 * the source path and its parent.
 */
	   srcpath->path_child = dstpath;
	   dstpath->path_parent = srcpath;
	  }
/*
 * Make the destination path the current path of the given context,
 * updating the destination context pointers appropriately.
 */
	dstctx->CTX_PATH = dstpath;
	dstpath->path_ctx = dstctx;
	if (dstpath->path_data && !dstpath->path_child)
	   UPD_CTX_PTRS(dstpath, dstctx);
	else FREEZE_CTX_PTRS(dstpath, dstctx);
	return (dstpath);
}

/****
 *
 * Pen_Path(pathobj, p)
 * Scans the path and returns the absolute position of the last
 * coordinate in "p".
 *
 * NOTE: This function changes the contents of the path!
 * Geometry is preserved but redundant MOVE and MOVEREL operations
 * may be squeezed out.
 *
 * returns:
 *   0 = last point is untransformed
 *   1 = last point is transformed
 *   -1 = error (path empty)
 *
 ****/
static int
pen_path(path, p)
/*    --needs--		 */
FAST	PATH	path;	/* INP path to read */
	POINT	*p;	/* INP point location */
{
/*    --calls--				 */
local	POINT	*sh_path_abs();		/* find absolute */

/*    --uses--				 */
FAST	PATH_POINT *pen;		/* computed path pen */
FAST	PATH_POINT *start;		/* start of path */

	assert(path->path_ctx);
	UPD_PATH_PTR(path);
	if (Path_Empty(path)) return (-1);
	assert(path->path_cur >= path->path_mark);
	assert(path->path_mark >= path->path_penofs);
/*
 * If the last point in the path is absolute, return it.
 * Otherwise, scan backwards thru the untransformed points to see
 * if an absolute can be found. Return 0 to indicate the
 * path pen is not transformed.
 */
	if (path->path_mark < path->path_cur)	/* untransformed points? */
	  {
	   start = Get_Path(path, path_start);
	   pen = start + path->path_cur - 1;
	   if (TypeAbs(pen->b.t))
	     {
	      *p = *(POINT *)pen;
	      return (0);
	     }
	   if (sh_path_abs(start + path->path_mark, pen, p))
	      return (0);
	  }
/*
 * No absolute untransformed points. Transform the path and
 * return the transformed path pen.
 */
	path->path_rendered = path->path_analysis = 0;
	return (RasterPen_Path(path, p));
}

/****
 *
 * RasterPen_Path(path, p)
 * Scans the path and returns the absolute position of last
 * coordinate in "p". All points in the path will be transformed
 * and the point returned is in raster coordinates.
 *
 * NOTE: This function changes the contents of the path!
 * Geometry is preserved but redundant MOVE and MOVEREL operations
 * may be squeezed out.
 *
 * returns:
 *   1 = last point is found
 *   -1 = error (path empty)
 *
 ****/
static int
rasterpen_path(path, p)
/*    --needs--		 */
FAST	PATH	path;	/* INP path to read */
	POINT	*p;	/* INP point location */
{
/*    --calls--				 */
local	void	compress_moves();	/* compress sequences of MOVExxx */
local	POINT	*sh_path_abs();		/* find absolute pen position */

/*    --uses--				 */
FAST	PATH_POINT *pen;		/* end of path */
FAST	CONTEXT	   ctx;

	assert(path->path_ctx);
#ifdef	DEBUG
	if (sh_path_dbg) eprintf("RasterPen_Path(0x%x)\n", path);
#endif
	if (ctx = path->path_ctx) Update_Path(path, ctx);
	assert(path->path_cur >= path->path_mark);
	assert(path->path_mark >= path->path_penofs);
	pen = Get_Path(path, path_start) + path->path_penofs;
/*
 * Fast check to see if we can use the last computed path pen.
 * If there is only one point added after the pen and it is
 * a move, it can be compressed with a previous move absolute.
 * This case is not detected in a frozen path because nothing
 * can be added after the pen without unfreezing. We optimize
 * this case because it is used in X11/NeWS text display.
 */
	switch (path->path_cur - path->path_penofs)
	  {
	   case 0:				/* path is empty */
	   if (Path_Empty(path)) return (-1);
	   --pen;				/* last point */

	   case 1:				/* only one point */
	   if (TypeAbs(pen->b.t))		/* is it absolute? */
	      *p = *(POINT *) pen;
	   else sh_path_abs(Get_Path(path, path_start), pen, p);
	   return (1);

	   case 2:				/* one point past pen */
#ifndef NEWSHAPE
	   if (pen->b.t != PT_MOVE_B2D) break;	/* not move abs? */
	   if ((pen + 1)->b.t == PT_MOVE_B2D)	/* compress absolutes? */
	     {
	      pen->b.x = (pen + 1)->b.x;	/* shuffle the move up */
	      pen->b.y = (pen + 1)->b.y;
	     }
	   else if ((pen + 1)->b.t == PT_MOVEREL_B2D)
	     {
	      pen->b.x += (pen + 1)->b.x;	/* add in the relative */
	      pen->b.y += (pen + 1)->b.y;
	     }
#else
	   if (pen->f.t != PT_MOVE_F2D) break;	/* not move abs? */
	   if ((pen + 1)->f.t == PT_MOVE_F2D)	/* compress absolutes? */
	     {
	      pen->f.x = (pen + 1)->f.x;	/* shuffle the move up */
	      pen->f.y = (pen + 1)->f.y;
	     }
	   else if ((pen + 1)->f.t == PT_MOVEREL_F2D)
	     {
	      pen->f.x += (pen + 1)->f.x;	/* add in the relative */
	      pen->f.y += (pen + 1)->f.y;
	     }
#endif /* NEWSHAPE */
	   else break;
	   path->path_mark = --(path->path_cur);/* for Update_Path */
	   if (path->path_ctx)			/* fix context ptrs, too */
	      path->path_ctx->ctx_buf_ptr =
		path->path_ctx->ctx_buf_top + path->path_cur;
	   *p = *(POINT *) pen;
	   return (1);
	  }
/*
 * Apply the path construction transform and compress sequences of
 * MOVE_xxx and MOVEREL_xxx operations. compress_moves remembers
 * where it left off (path_penofs) so only the additional path items
 * added since the last call are processed
 */
	compress_moves(path);
	if (path->path_cur > path->path_penofs)
	   path->path_penofs = path->path_cur - 1;
/*
 * Fast check to see if there was only one uncompressed point in the
 * path and that it is absolute. This point will be copied as the path pen.
 */
	pen = Get_Path(path, path_start) + path->path_cur - 1;
	if (TypeAbs(pen->b.t))
	  {
	   *p = *(POINT *) pen;
	   return (1);
	  }
/*
 * Last path item is not absolute coordinate. We search backwards
 * looking for the last absolute and compute the absolute pen position
 * relative to that coordinate.
 */
	sh_path_abs(Get_Path(path, path_start), pen, p);
	return (1);
}

/****
 *
 * compress_moves(path)
 * Compresses sequences of MOVE_xxx and MOVEREL_xxx within the path.
 * The path is assumed to have been transformed so the coordinates
 * are all representable in terms of fracts.
 *
 * returns:
 *   Updates path_cur, path_mark to the new end of the path
 *   If current path, updates context pointers accordingly
 *
 * Notes:
 * This routine changes the original source path!
 * Sequences of move operations are compressed.
 * It is called whenever the path pen is read or when the path
 * is copied.
 *
 * Treatment of path items is as follows:
 *   COL_xxx, PATH_CLOSE, PT_VTX_NORM, PT_AREA_NORM
 *		ignored
 *   PT_LINE_xxx, PT_CURVE_xxx, PT_LINEREL_xxx, PT_CURVEREL_xxx
 *		left alone
 *   PT_MOVE_xxx, PT_MOVEREL_xxx
 *		sequences of move/moverel are replaced in the path by a
 *		single move which becomes the current pen position
 *
 * This routine is the only place that actually examines path_penofs.
 * It is cleared when the contents of a path are replaced,
 * but it is only examined and updated during move compression.
 *
 * Although compress_moves uses path_penofs as input (to determine
 * how far back to scan), it does not change its value upon return.
 * It is left to the caller to update path_penofs. This is because
 * compress_moves is called in several different situations which
 * require path_penofs to be set differently. If called when copying
 * a path, path_penofs is set past the end of the path so that 
 * additional moves will not be compressed into the last move,
 * possibly causing the shared data area to be modified incorrectly.
 * When called from pen readback routines, path_penofs is set to allow
 * compression into the last move by subsequent compress_moves calls.
 * 
 ****/
#define	NO_MOVE	(-1)

extern void
compress_moves(path)
	PATH	   path;	/* path header */
{
/*    --uses--			 */
FAST	PATH_POINT *src;	/* starting point */
FAST	PATH_POINT *end;	/* ending point */
FAST	PATH_POINT *dst;	/* destination */
FAST	Sgn8	movflg = NO_MOVE;

	src = Get_Path(path, path_start) - 1;
	end = src + path->path_cur;
	src += path->path_penofs;
	dst = src + 1;
	End_Path(path);
	FOREVER
       {
	switch ((++src)->b.t)
	  {
#ifndef NEWSHAPE
	   case PT_MOVE_B2D:
	   if (movflg >= 0) --dst;
	   movflg = PT_MOVE_B2D;
	   break;

	   case PT_MOVEREL_B2D:
	   if (movflg == PT_MOVE_B2D)
	     {
	      (--dst)->b.x += src->b.x;
	      (dst++)->b.y += src->b.y;
	      continue;
	     }
	   movflg = PT_MOVE_B2D;
	   break;

	   case PT_LINEREL_B2D:
	   movflg = NO_MOVE;
	   break;

	   case PT_CURVE_B2H:
#endif /* NEWSHAPE */
	   case PT_CURVE_F2H:
	   *dst++ = *src++;

	   case PT_LINE_F2D:
	   case PT_CURVE_F2D:
#ifndef NEWSHAPE
	   case PT_LINE_B2D:
	   case PT_CURVE_B2D:
#endif /* NEWSHAPE */
	   movflg = NO_MOVE;
	   break;

	   case PT_LINEREL_F2D:
	   movflg = NO_MOVE;
	   break;

	   case PT_MOVE_F2D:
	   if (movflg >= 0) --dst;
	   movflg = PT_MOVE_F2D;
	   break;

	   case PT_MOVEREL_F2D:
	   if (movflg == PT_MOVE_F2D)
	     {
	      (--dst)->f.x += src->f.x;
	      (dst++)->f.y += src->f.y;
	      continue;
	     }
	   movflg = PT_MOVE_F2D;
	   break;

           case COL_INDEX:
           case COL_RGB:
           case COL_HSV:
	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   break;

	   case PATH_END:
	   path->path_rendered = path->path_analysis = 0;
	   dst->b.t = PATH_END;			/* add end opcode */
	   path->path_mark = path->path_cur =	/* update path ptrs */
		dst - Get_Path(path, path_start);
	   if (path->path_ctx)			/* update ctx ptrs */
	      path->path_ctx->ctx_buf_ptr =
		path->path_ctx->ctx_buf_top + path->path_cur;
	   return;
	  }
	*dst++ = *src;
       }
}

/****
 *
 * sh_path_abs(start, pptr, pen)
 * Finds the absolute representation of the path item references by PPTR.
 * If PPTR does not reference an absolute coordinate, we scan backwards
 * starting at PPTR, keeping track of the relative offset from PPTR.
 * When an absolute coordinate is found, it is added to the relative
 * offset and this point is returned in PEN.
 *
 * returns:
 *   -> POINT containing absolute coordinate
 *   NULL if no absolutes found
 *   pen -> absolute coordinate or relative offset (if no absolutes)
 *	(POINT_BxD *) -> pen in fract
 *	(POINT_FxD *) -> pen in float
 *
 * Notes:
 * This routine does not change the original source path.
 * It scans backwards in the path, looking for an absolute coordinate.
 * The path is assumed to be UNTRANSFORMED so the coordinates are in
 * user space and cannot necessarily be converted to fract without
 * overflow/underflow.
 *
 * Sequences of relative fract coordinates are used to compute a
 * relative offset maintained in fract. When an absolute fract is
 * found, this relative offset is added to it and the absolute returned.
 * This also works for an absolute float coordinate (the fract relative
 * offset is convert to float and then added to the absolute float).
 *
 * Similarly, sequences of relative float coordinates are used to compute a
 * relative offset maintained in float. If an absolute float is found,
 * the offset is added. If an absolute fract is found, it is coerced
 * to float and added to the float offset.
 *
 * If no absolute coordinates are found, NULL is returned. The relative
 * offset has been accumulated in the user's pen.
 *
 ****/
POINT *
sh_path_abs(start, pptr, pen)
/*    --needs--			 */
	PATH_POINT *start;	/* INP where to start looking */
FAST	PATH_POINT *pptr;	/* INP where to stop looking */
FAST	POINT	   *pen;	/* INP -> where to store pen */
{
/*    --uses--			 */
FAST	PATH_POINT *end = pptr;	/* current path pointer */
#ifndef NEWSHAPE
FAST	Unsgn8	isflt = 0;
#else
FAST	Unsgn8	isflt = 1;
#endif /* NEWSHAPE */

	Point_2D(pen, 0, 0);
	++pptr;
	while (pptr > start)
	  {
	   switch ((--pptr)->b.t)
	     {
              case COL_INDEX:
              case COL_RGB:
              case COL_HSV:
	      case PATH_CURVE:
	      break;
/*
 * Path closure.
 * Skip backwards in the path until we find a MOVE. That is the
 * pen position for PATH_CLOSE, PATH_CLOSE_SUB.
 */
	      case PATH_CLOSE:
	      case PATH_CLOSE_SUB:
	      while ((Point_Op(--pptr) != PT_MOVE) &&
	             (Point_Op(pptr) != PT_MOVEREL))
	         if (pptr <= start)
		    return (pen);
	      ++pptr;
	      break;
/*
 * Absolute fract coordinate.
 * If the relative offset is fract, just add it to the absolute.
 * If it is float, convert the absolute fract coordinate to float
 * and then add them together.
 */
#ifndef NEWSHAPE
	      case PT_MOVE_B2D:
	      case PT_LINE_B2D:
	      case PT_CURVE_B2D:
	      case PT_CURVE_B2H:
	      if (isflt)		/* floating relative offset? */
		{
	         pen->f.x += floatfr(pptr->b.x);
	         pen->f.y += floatfr(pptr->b.y);
		}
	      else			/* fract relative offset */
		{
	         pen->b.x += pptr->b.x;
	         pen->b.y += pptr->b.y;
		}
	      return (pen);

	      case PT_W:		/* W component */
	      pen->b.w = pptr->b.x;
	      break;
#else
	      case PT_W:		/* W component */
	      pen->f.w = pptr->f.x;
	      break;
#endif /* NEWSHAPE */
/*
 * Absolute float coordinate.
 * If the relative offset is float, just add it to the absolute.
 * If it is fract, convert the relative fract offset to float
 * and then add them together.
 */
	      case PT_MOVE_F2D:
	      case PT_LINE_F2D:
	      case PT_CURVE_F2D:
	      case PT_CURVE_F2H:
	      if (isflt)		/* float relative offset */
		{
	         pen->f.x += pptr->f.x;
	         pen->f.y += pptr->f.y;
		}
	      else			/* fract relative offset */
		{
	         pen->b.x += fractf(pptr->f.x);
	         pen->b.y += fractf(pptr->f.y);
		}
	      return (pen);

/*
 * Fract relative offset.
 * If the relative offset is float, convert to float before adding
 */
#ifndef NEWSHAPE 
	      case PT_MOVEREL_B2D:
	      case PT_LINEREL_B2D:
	      if (isflt)		/* float relative offset */
		{
	         pen->f.x += floatfr(pptr->b.x);
	         pen->f.y += floatfr(pptr->b.y);
		}
	      else			/* fract relative offset */
		{
	         pen->b.x += pptr->b.x;
	         pen->b.y += pptr->b.y;
		}
	      break;
#endif /* NEWSHAPE */
/*
 * Float relative offset.
 * If the relative offset is fract, convert to fract before adding
 */
	      case PT_MOVEREL_F2D:
	      case PT_LINEREL_F2D:
	      if (isflt)		/* float relative offset */
		{
	         pen->f.x += pptr->f.x;
	         pen->f.y += pptr->f.y;
		}
	      else			/* fract relative offset */
		{
	         pen->f.t |= PT_FLT2D;
	         isflt = 1;
	         pen->f.x = floatfr(pen->b.x) + pptr->f.x;
	         pen->f.y = floatfr(pen->b.y) + pptr->f.y;
		}
	      break;
	     }
	  }
/*
 * No absolute coordinates found
 */
	return (NULL);
}

/****
 *
 * Path Operator Function Dispatch
 *
 ****/
extern	SHAPE	sh_fb_Apply_Path();
static	OBJID	nullfunc() {}

	CLASS_OPER   sh_Ops_Path[PATH_OPERS] = {
        (CLASS_OPER)	destroy_path,
        (CLASS_OPER)	init_path,
        		get_path,
			set_path,
        (CLASS_OPER)	print_path,
        (CLASS_OPER)	clear_path,
	(CLASS_OPER)	transform_path,
        (CLASS_OPER)	read_path,
	(CLASS_OPER)	copy_path,
	(CLASS_OPER)	overlap_path,
	(CLASS_OPER)	attach_path,
	(CLASS_OPER)	extend_path,
        (CLASS_OPER)	readfile_path,
        (CLASS_OPER)	writefile_path,
        (CLASS_OPER)	pen_path,
        (CLASS_OPER)	rasterpen_path,
        (CLASS_OPER)	sh_fb_Apply_Path,
        (CLASS_OPER)	clone_path,
	(CLASS_OPER)	bound_path,
};

/****
 *
 * Extend_Path(path, resize)
 * Extends a FROZEN path object. The path data area is copied into another,
 * larger data area and the path pointers are relocated.
 *
 * returns:
 *   -> next available position in path
 *   NULL on error
 *
 * notes:
 * Because the draw operators all copy data into the path BEFORE
 * trying to extend it, we may have a data point in sh_p. (This is
 * where the context pointers of a frozen path point to). This
 * data item must be copied into the data area of the new path (at the top).
 * The current pointer of the context has already been incremented (past
 * sh_fp). The path pointer into the new data area must be adjusted
 * accordingly.
 *
 ****/
static PATH_POINT *
extend_frozen_path(path, resize)
/*    --needs--		 */
FAST	PATH	path;	/* INP path object to replace */
	Unsgn32	resize;	/* INP amount to resize (in bytes) */
{
#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Extend_Path[copy](0x%x, resize = 0x%x)\n", path, resize);
#endif
/*
 * Find lowest level child and copy contents of its data area
 * into a new data area. This is associated with the current path.
 * If the child had no data area or a copy cannot be allocated,
 * something is terribly wrong (we return error).
 */
	assert(PathFrozen(path));
       {
	FAST OBJID data;

	assert(path->path_data);
	data = path->path_data;
	if (!data ||
	    !(data = Copy_Obj(data, Get_Obj(data, OBJ_SIZE) + resize)))
	   return (NULL);	/* OOM OK */
	path->path_data = data;
	Use_Obj(data);
       }
/*
 * Adjust context pointers to reference proper location in new data area
 */
       {
	FAST	CONTEXT	ctx;
	FAST	int	n;

	if (ctx = path->path_ctx)
	  {
	   assert(Get_Obj(ctx, OBJ_BASE) == CLASS_CTX);
	   n = ctx->ctx_buf_ptr - &sh_p;
	   assert(n <= 1);
	   UPD_CTX_PTRS(path, ctx);
	   if (resize)
	     {
	      *(ctx->ctx_buf_ptr) = sh_p;
	      ctx->ctx_buf_ptr += n;
	     }
	  }
       }
/*
 * Remove the path from the copy list and "unfreeze" it,
 * giving it a normal set of path operations
 */
	UNLINK_PATH(path);
	Set_Obj(path, OBJ_CLASS_ID, CLASS_PATH);
	path->path_disp &= ~PATH_DISP_FROZ;
	return (Get_Path(path, path_start) + path->path_cur);
}

/****
 *
 * Clone_Path(srcpath, dstctx)
 * Clone the current path of a context, copying it to another context.
 * Assumptions:
 *   1) source path is frozen, a copy has been derived.
 *   2) source path is the current path of a context.
 *   3) destination context does not have a current path.
 *	(CTX_PATH may be clobbered indiscriminately without
 *	 checking reference counts).
 *
 * Notes:
 * This routine is used internally by Copy_Context only. To clone a
 * path in a general manner, use Copy_Path.
 *
 ****/
static PATH
clone_frozen_path(srcpath, dstctx)
/*    --needs--			 */
FAST	PATH	srcpath;	/* path to clone from */
FAST	CONTEXT	dstctx;		/* destination context for new path */
{
/*    --uses--			 */
FAST	PATH	dstpath;	/* clone of source path */
FAST	CONTEXT	srcctx;		/* context of source path */

	assert(PathFrozen(srcpath));
	srcctx = srcpath->path_ctx;
	assert(srcctx);
	assert(!Get_Context(srcctx, CTX_EMPTY));
	assert(srcpath->path_data);
/*
 * Copy the source path header. If memory cannot be allocated,
 * freeze the context and return NULL to indicate a copy was
 * not made.
 */
	if (!(dstpath = (PATH) Copy_Obj(srcpath, 0)))
	  {
	   FREEZE_CTX_PTRS(dstpath, dstctx);
	   return (NULL);	/* OOM OK */
	  }
/*
 * Reference the path header and the source path shape.
 * The source path is frozen; freeze the destination path also.
 */
	Use_Obj(dstpath);
	srcpath->path_child->path_parent = dstpath;
	Set_Obj(dstpath, OBJ_CLASS_ID, CLASS_FPATH);
	dstpath->path_disp |= PATH_DISP_FROZ;
/*
 * Link the destination path into the path copy list between
 * the source path and its parent. Make the destination path
 * the current path of the given context, freezing the context
 * pointers (destination is a frozen path).
 */
	srcpath->path_child = dstpath;
	dstpath->path_parent = srcpath;
	dstctx->CTX_PATH = dstpath;
	dstpath->path_ctx = dstctx;
	FREEZE_CTX_PTRS(dstpath, dstctx);
	return (dstpath);
}

/****
 *
 * Transform_Path(pathobj, trans)
 * Transforms the contents of a FROZEN path by a transform.
 *
 * notes:
 * We first call Extend_Path to unfreeze the path, making a distinct
 * copy that can be transformed independently of other copies.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
transform_frozen_path(path, trans)
/*    --needs--			 */
FAST	PATH	path;
	TRANSFORM	trans;
{
	assert(PathFrozen(path));
	if (Extend_Path(path, 0))	/* OOM OK */
	   Transform_Path(path, trans);
#ifdef	ADD_OOM_CHECKS
	else
	  return(0);
	return(1);
#endif	ADD_OOM_CHECKS  
}

/****
 *
 * Attach_Path(path, ctx)
 * Attach a FROZEN path to a context. The path remains frozen
 * until the context is requested to extend it.
 *
 ****/
static void
attach_frozen_path(path, ctx)
/*    --needs--			 */
FAST	PATH	path;
FAST	CONTEXT	ctx;
{
	assert(PathFrozen(path));
	attach_path(path, ctx);
	FREEZE_CTX_PTRS(path, ctx);
}

/****
 *
 * RasterPen_Path(path, p)
 * Scans the path and returns the absolute position of last
 * coordinate in "p".
 *
 * NOTE:
 * Redundant moves were compressed when the path was frozen.
 *
 * returns:
 *   1 = last point is found
 *
 ****/
static int
rasterpen_frozen_path(path, p)
/*    --needs--		 */
FAST	PATH	path;	/* INP path to read */
	POINT	*p;	/* INP point location */
{
/*    --calls--				 */
local	POINT	*sh_path_abs();		/* find absolute pen position */

/*    --uses--				 */
FAST	PATH_POINT *pen;		/* end of path */
FAST	PATH_POINT *start;		/* start of path */

	assert(path->path_ctx);
	assert(PathFrozen(path));
	assert(path->path_cur >= path->path_mark);
	assert(path->path_mark >= path->path_penofs);
#ifdef	DEBUG
	if (sh_path_dbg) eprintf("RasterPen_Path(0x%x)\n", path);
#endif
	if (path->path_cur > path->path_penofs)
	   path->path_penofs = path->path_cur - 1;
/*
 * Fast check to see if there was only one untransformed point in the
 * path and that it is absolute. This point will be copied as the path pen.
 */
	pen = Get_Path(path, path_start) + path->path_cur - 1;
	if (TypeAbs(pen->b.t))
	  {
	   *p = *(POINT *)pen;
	   return (1);
	  }
/*
 * Last path item is not absolute coordinate. We search backwards
 * looking for the last absolute and compute the absolute pen position
 * relative to that coordinate.
 */
	sh_path_abs(Get_Path(path, path_start), pen, p);
	return (1);
}

	CLASS_OPER   sh_Ops_Fpath[PATH_OPERS] = {
        (CLASS_OPER)	destroy_path,
        (CLASS_OPER)	init_path,
        		get_path,
			set_path,
        (CLASS_OPER)	print_path,
        (CLASS_OPER)	clear_path,
	(CLASS_OPER)	transform_frozen_path,
        (CLASS_OPER)	read_path,
	(CLASS_OPER)	copy_path,
	(CLASS_OPER)	overlap_path,
	(CLASS_OPER)	attach_frozen_path,

	(CLASS_OPER)	extend_frozen_path,
        (CLASS_OPER)	readfile_path,
        (CLASS_OPER)	writefile_path,
        (CLASS_OPER)	pen_path,
        (CLASS_OPER)	rasterpen_frozen_path,
        (CLASS_OPER)	sh_fb_Apply_Path,
        (CLASS_OPER)	clone_frozen_path,
        (CLASS_OPER)	bound_path,
};

/****
 *
 * Clear_Path(path, what)
 * Clear a private path. 
 *   PATH_INIT		Initialize path for use with macros
 *   PATH_RESET		Initialize path for direct access
 *
 * notes:
 * A private path (PATH_PRIVATE) has a data area maintained by
 * the caller. Any request to remove it is completely ignored.
 * A private path cannot have an area. It does, however, have path
 * pointers and these are set so that the path is empty.
 *
 * PATH_INIT - initialization for use with macros. In this case,
 * the path is initialized so you can call the Draw macros and
 * add data to it as the current path.
 *
 * PATH_RESET - initialization for direct access. In this case,
 * the user populates the path data area externally and does not
 * use the macros. The path pointers are set to mark the path as
 * "full". Shapes will not extend or transform the path if you use
 * it this way and cannot depend on any information about the path
 * which the macros may pass on because they are not called.
 * We always set the flag PATH_HAS_CLOSE because the user is
 * filling in the data area so we can't assume anything about
 * the path. (Closure is the general case - Having the PATH_HAS_CLOSE
 * bit OFF is an optimization).
 *
 * YOU CANNOT MIX DIRECT ACCESS AND MACRO USAGE. Clear_Path MUST be
 * called to select one mode or the other.
 *
 ****/
static void
clear_private_path(path, how)
FAST	PATH	path;	/* INP path object to replace */
	Unsgn8	how;	/* INP INIT or RESET */
{
/*    --uses--			 */
FAST	CONTEXT	ctx;
FAST	PATH	parent;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Clear_Path(0x%x)\n", path);
#endif
	assert(PathPrivate(path));
	if (!how) return;
/*
 * Select direct access. User will do path construction.
 * Set PATH_HAS_CLOSE to indicate general case.
 */
	if (how & PATH_RESET)
	  {
	   path->path_flags = PATH_HAS_CLOSE;
	   path->path_cur = path->path_mark = path->path_end;
	  }
/*
 * Select macro method. Draw macros will do path construction.
 */
	else
	  {
	   path->path_flags = 0;
	   path->path_cur = path->path_mark = 0;
	  }
	path->path_rendered = path->path_analysis = path->path_penofs = 0;
/*
 * Update context pointers from new path pointers
 */
	if (ctx = path->path_ctx)
	  {
	   if (path->path_data) UPD_CTX_PTRS(path, ctx);
	   else FREEZE_CTX_PTRS(path, ctx);
	  }
}

/****
 *
 * Extend_Path(path, resize)
 * Extend a private PATH object. The data area of a private
 * path is managed by the caller - we cannot extend it.
 * Instead we make sure that, if we exceed the size of a private
 * path, the last item in the path is overwritten.
 *
 * returns:
 *   -> next available position in path
 *   NULL on error
 *
 ****/
static PATH_POINT *
extend_private_path(path, resize)
/*    --needs--		 */
FAST	PATH	path;	/* INP path object to extend */
	Unsgn32	resize;	/* INP amount to resize (in bytes) */
{
/*    --uses--			 */
FAST	CONTEXT	ctx;

#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Extend_Path(0x%x, resize = 0x%x)\n", path, resize);
#endif
	assert(PathPrivate(path));
	assert(path->path_cur <= path->path_mark);
	if (!path->path_data) return (NULL);
	ctx = path->path_ctx;
	path->path_cur = path->path_mark = path->path_end;
	if (ctx) UPD_CTX_PTRS(path, ctx);
	return (path->path_cur + Get_Path(path, path_start));
}

/****
 *
 * Set_Path(path, attr)
 * Set private PATH object attribute.
 *
 * PATH_DATA	address of path data area.
 * PATH_SIZE	number of entries in path data area.
 *
 * notes:
 * Changing either of these attributes automatically
 * selects "direct access" mode. To use the path construction
 * macros, call Clear_Path.
 *
 ****/
static OBJID
set_private_path(path, attr, val)
/*    --uses--			 */
FAST	PATH	path;		/* path to inquire */
	PATH_attr attr;		/* attribute to look for */
	int	val;
{
FAST	CONTEXT	ctx;

#ifdef	DEBUG
	if (sh_path_dbg) eprintf("Set_Path(0x%x, %d, %d)\n", path, attr, val);
#endif
	assert(PathPrivate(path));
	ctx = path->path_ctx;
	switch (attr)
	  {
	   case PATH_DATA:
	   path->path_data = (PATH_POINT *) val;
	   break;

	   case PATH_SIZE:
	   if (val <= 0)
	     {
	      path->path_cur = path->path_mark = path->path_end = 0;
	      if (ctx) FREEZE_CTX_PTRS(path, ctx);
	      return;
	     }
	   path->path_end = val - 1;
	   break;

	   default: return;
	  }
	path->path_cur = path->path_mark = path->path_end;
	path->path_flags = PATH_HAS_CLOSE;
	if (ctx)
	  {
	   if (path->path_data) UPD_CTX_PTRS(path, ctx);
	   else FREEZE_CTX_PTRS(path, ctx);
	  }
}
 
/****
 *
 * Read_Path(path, pathreader, what)
 * Private paths cannot be read by Read_Path.
 *
 * returns:
 *   NULL on error or (PATHREADER *) initialized as follows:
 *
 ****/
static
read_private_path(path, pr, what)
/*    --needs--			 */
	PATH	path;	/* INP path to read */
	PATHREADER *pr;	/* INP path readback handle */
	Unsgn8	what;	/* INP what to read from path */
{
#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Read_Path(0x%x, pr = 0x%x, what = %d)\n", path, pr, what);
#endif
	assert(PathPrivate(path));
	pr->prd_func = next_path_bad;
}

/****
 *
 * (PATH) Copy_Path(src, dst)
 * Copy private path into destination. If the destination is also
 * a private path, just copy the data area pointer. If not, the
 * copy operation is invalid and will fail.
 *
 * returns:
 *   PATH object or NULL on error
 *
 ****/
PATH
copy_private_path(src, dst)
/*    --needs--		 */
FAST	PATH	src;	/* path to copy from */
FAST	PATH	dst;	/* path to copy to */
{
/*    --uses--			 */
FAST	CONTEXT	ctx;

#ifdef	DEBUG
	if (sh_path_dbg)
	   eprintf("Copy_Path(src = 0x%x, dst = 0x%x)\n", src, dst);
#endif
	assert(PathPrivate(src));
	assert(src->path_cur <= src->path_mark);
	if (dst == src) return (dst);
	if (!dst && !(dst = (PATH) New_Obj(CLASS_PPATH, 0)))
	   return (NULL);	/* OOM OK */
	dst->path_cur = src->path_cur;
	dst->path_end = src->path_end;
	dst->path_mark = src->path_mark;
	dst->path_flags = src->path_flags;
	dst->path_penofs = 0;
	dst->path_rendered = 0;
	dst->path_analysis = 0;
	dst->path_data = src->path_data;
	if (ctx = dst->path_ctx)
	  {
	   if (dst->path_data) UPD_CTX_PTRS(dst, ctx);
	   else FREEZE_CTX_PTRS(dst, ctx);
	  }
	return (dst);
}

/****
 *
 * Clone_Path(srcpath, dstctx)
 * Clone the current path of a context, copying it to another context.
 * Assumptions:
 *   1) source path is private.
 *   2) source path is the current path of a context.
 *   3) destination context does not have a current path.
 *	(CTX_PATH may be clobbered indiscriminately without
 *	 checking reference counts).
 *
 * Notes:
 * This routine is used internally by Copy_Context only. To clone a
 * path in a general manner, use Copy_Path.
 *
 ****/
static PATH
clone_private_path(srcpath, dstctx)
/*    --needs--			 */
FAST	PATH	srcpath;	/* path to clone from */
FAST	CONTEXT	dstctx;		/* destination context for new path */
{
/*    --uses--			 */
FAST	PATH	dstpath;	/* clone of source path */
FAST	CONTEXT	srcctx;		/* context of source path */

	srcctx = srcpath->path_ctx;
	assert(srcctx);
	assert(PathPrivate(srcpath));
	assert(srcpath->path_cur <= srcpath->path_mark);
/*
 * Copy the source path header. If memory cannot be allocated,
 * freeze the context and return NULL to indicate a copy was
 * not made.
 */
	if (!(dstpath = (PATH) Copy_Obj(srcpath, 0)))
	  {
	   FREEZE_CTX_PTRS(dstpath, dstctx);
	   return (NULL);	/* OOM OK */
	  }
	Use_Obj(dstpath);
/*
 * Make the destination path the current path of the given context,
 * updating the destination context pointers appropriately.
 */
	dstctx->CTX_PATH = dstpath;
	dstpath->path_ctx = dstctx;
	if (dstpath->path_data)
	   UPD_CTX_PTRS(dstpath, dstctx);
	else FREEZE_CTX_PTRS(dstpath, dstctx);
	return (dstpath);
}

/****
 *
 * Pen_Path(pathobj, p)
 * The pen position cannot be read from a private path.
 *
 ****/
static int
pen_private_path() { return (-1); }

/****
 *
 * Private Path Operator Function Dispatch
 *
 ****/
	CLASS_OPER   sh_Ops_Ppath[PATH_OPERS] = {
        (CLASS_OPER)	nullfunc,	/* destroy */
        (CLASS_OPER)	NULL,		/* init */
        		NULL,		/* get */
			set_private_path,
        (CLASS_OPER)	NULL,		/* print */
        (CLASS_OPER)	clear_private_path,
	(CLASS_OPER)	NULL,		/* transform */
        (CLASS_OPER)	read_private_path,
	(CLASS_OPER)	copy_private_path,
	(CLASS_OPER)	NULL,		/* overlap */
	(CLASS_OPER)	NULL,		/* attach */

	(CLASS_OPER)	extend_private_path,
        (CLASS_OPER)	NULL,		/* readfile */
        (CLASS_OPER)	NULL,		/* writefile */
        (CLASS_OPER)	pen_private_path,
        (CLASS_OPER)	pen_private_path,
        (CLASS_OPER)	NULL,		/* apply */
        (CLASS_OPER)	clone_private_path,
        (CLASS_OPER)	NULL,
};

/****
 *
 * uncopy_path(path)
 * Remove the given path from the copy list.
 * If it's parent becomes the lowest level child, thaw it.
 * If the path had a child or it's parent becomes the lowest
 * level child, its geometry area is cleared. Otherwise, it
 * retains the original geometry (which is no longer shared).
 *
 ****/
static
uncopy_path(path)
/*    --needs--			 */
FAST	PATH	path;
{
/*    --uses--			 */
FAST	PATH	parent;

	assert(path->path_parent != path->path_child);
	if (parent = path->path_parent)
	  {
	   assert(Get_Obj(parent, OBJ_BASE) == CLASS_PATH);
	   if (!(parent->path_child = path->path_child))
	     {
	      if (parent->path_ctx)
		 UPD_CTX_PTRS(parent, parent->path_ctx);
	      Set_Obj(parent, OBJ_CLASS_ID, CLASS_PATH);
	      parent->path_disp &= ~PATH_DISP_FROZ;
	     }
	   else path->path_child->path_parent = parent;
	  }
	else if (PathFrozen(path))
	  {
	   assert(Get_Obj(path->path_child, OBJ_BASE) == CLASS_PATH);
	   Set_Obj(path, OBJ_CLASS_ID, CLASS_PATH);
	   path->path_disp &= ~PATH_DISP_FROZ;
	   path->path_child->path_parent = NULL;
	  }
	path->path_data = NULL;
	path->path_child = NULL;
	path->path_parent = NULL;
	Set_Obj(path, OBJ_CLASS_ID, CLASS_PATH);
	path->path_disp &= ~PATH_DISP_FROZ;
}

/****
 *
 * extend_data(path, resize)
 * Extend path data by RESIZE bytes. The data area may be
 * replaced by another, larger object and the list pointers may be
 * relocated to the new data area.
 *
 * If the path has no data area, it cannot be extended.
 * The current pointer is set to the end pointer.
 *
 * returns:
 *   -> next available position in list (based on path_cur)
 *   old list pointer (no extension) upon error
 *
 ****/
static OBJID
extend_data(path, resize)
/*    --needs--			 */
FAST	PATH	path;
	Unsgn32	resize;		/* INP amount to resize (in bytes) */
{
FAST	OBJID	data;
FAST	int	s;

	if (!(data = path->path_data))
	  {
	   path->path_cur = path->path_end;
	   return (NULL);
	  }
	s = Get_Obj(data, OBJ_SIZE);
#ifdef	DEBUG
	if (sh_dbg > 1)
	   eprintf("extend_data(0x%x)\n\tOLD size 0x%x\tstart 0x%x\tend 0x%x\n",
		  path, s, data, path->path_end);
#endif	

/*
 * Since path_end is not always updated to the end
 * of the object, we may already have unused memory
 * allocated.  This condition occurs when a the
 * bottom level child path is extended.
 */
	if (resize >= (s - path->path_end * sizeof(PATH_POINT)))
	  {
	   s = s / 2;
	   if (s < resize) s = resize;
	   if (!(data = Extend_Obj(data, s))) return (NULL);
	   path->path_data = data;
	  }
	path->path_end = (Get_Obj(data, OBJ_SIZE) / sizeof(PATH_POINT)) - 1;
#ifdef	DEBUG
	if (sh_dbg > 1)
	   eprintf("\tNEW size 0x%x\tstart 0x%x\tend 0x%x\n",
		  Get_Obj(data, OBJ_SIZE), path->path_data, path->path_end);
#endif
	return (path->path_data);
}


/****
 *
 * Path Traversal Function Table
 *
 * Since we do not support render time transforms, each pipeline
 * has only one path traversal function.
 *
 ****/
extern	PATH_POINT *sh_fb_vec_pipe_b2d();
extern	PATH_POINT *sh_fb_hol_pipe_b2d();
extern	PATH_POINT *sh_fb_area_pipe_b2d();

        PATH_POINT      *((*sh_fb_path_fun[])()) = {
	sh_fb_vec_pipe_b2d, 	/* vector */
	sh_fb_area_pipe_b2d,	/* area */
	sh_fb_hol_pipe_b2d, 	/* hollow */
	};
