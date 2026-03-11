#ident "@(#)path.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * PATH_INT.H - Internal Path Information
 *
 * Path elements
 * The elements of a path have several different formats, but they
 * are all the same size (size of the PATH_POINT structure).
 * Usually, they are typed points (POINT structures) that look like:
 *	int t, int/float x, y, z;
 * The first field is an integer type giving the drawing operation
 * and point type (PT_MOVE_B2D, PT_LINEREL_F2D, etc.) The next three
 * longwords give the point coordinates as integers or floats (depending
 * on the preceding type). Path elements can also be single opcodes,
 * such as PATH_CLOSE, or an opcode followed by data. In all cases,
 * the element is aligned to an integer boundary. 
 * 
 * Transformation of Coordinates
 * Coordinates are not transformed before they are added to the path.
 * When the current transform of the context associated with the path is
 * about to be changed, its old value is applied to the accumulated path
 * points before it is updated. Depending on the context type, accelerator
 * hardware may be used to do the matrix * point multiplication.
 */

#ifndef	_SH_PATH_INT

extern	PATH_POINT	sh_p;

/****
 *
 * Internal representation of the PATH object.
 *
 * The actual coordinate data of a path is stored in the path_data
 * object. If the initial allocation of space in the path data object
 * is not enough, this object is garbage collected and enlarged to
 * accomodate new points. The path_cur field references the last
 * item added to the path and the path_end field references the last
 * available location in the current path_data object. These are
 * offsets into the path data object (0 designates the first path item,
 * 1 designates the second, etc.). They are changed when points
 * are added or when the path is enlarged.
 *
 * If the path is associated with a context (is assigned to CTX_PATH),
 * the path_ctx field points to the CONTEXT object it belongs to.
 * At this time, the path_cur and path_end values are cached in the
 * context and updated when points are appended to the path. All path
 * operators must check to see if path_ctx references a CONTEXT and
 * copy the path data area pointers back from the context because they
 * may have changed. Note that the context versions are absolute pointers,
 * not offsets.
 *
 * The CTX_PIPELINE attribute of a context controls the transformation
 * of points as they are added to the path. The path_mark field records
 * the offset into the path the last time a transformation
 * was applied. If the path construct transformation changes, points
 * added since the last time path_mark was computed are transformed.
 *
 * The path_last field records the value of path_cur the last
 * time a SHAPE was computed for the path. Thus, Shapes can tell if the
 * current path area is out of date or not.
 *
 ****/

/*
 * Internal access macros
 */
#define path_ctxget(p)		((p)->path_ctx)
#define path_curget(p)		((p)->path_cur)
#define path_flagsget(p)	((p)->path_flags)
#define path_markget(p)		((p)->path_mark)
#define path_penofsget(p)	((p)->path_penofs)
#define path_startget(p)	((PATH_POINT *) ((p)->path_data))

#define	Path_Empty(p)		(Get_Path(p, path_cur) == 0)
#define	PathFrozen(p)		((p)->path_child)
#define	PathPrivate(p)		(Get_Obj(p, OBJ_CLASS_ID) == CLASS_PPATH)
#define	PathImmediate(p)	((p)->path_disp & PATH_DISP_IMM)
#define PathHasClose(p)		((p)->path_flags & PATH_HAS_CLOSE) 
#define PathHasAbs(p)		!(((p)->path_flags & PATH_NO_ABS))
#define PathHasFloat(p)		((p)->path_flags & PATH_HAS_FLOAT)
#define PathHasArcs(p)		((p)->path_flags & PATH_HAS_ARCS)

#define	End_Path(p) \
	(Path_Item_Type(Get_Path(p, path_start) +	\
			Get_Path(p, path_cur)) = PATH_END)

/*
 * Internal access macros for current path
 */
#define	End_Context(ctx)	(ctx->ctx_buf_ptr->b.t = PATH_END)
#define ctx_path_sizeget(ctx)	((ctx)->ctx_buf_ptr - (ctx)->ctx_buf_top)

/*
 * Internal constants
 *
 * Use a special path growth strategy.
 */


/* Initial size of a path's data area (space for 6 items) */

#define	PATH_INIT_SIZE	(7 * sizeof(PATH_POINT))

/* Paths should grow quickly until they reach the fast growth limit. */

#define PATH_FAST_GROWTH_LIMIT	(56 * sizeof(PATH_POINT))

#define PATH_FAST_GROWTH_MULT	1

#define PATH_SLOW_GROWTH_STEP	(32 * sizeof(PATH_POINT))

#define ExtendSize_Path(p) \
    (((p)->path_data == 0) ? PATH_INIT_SIZE : \
    	(Get_Obj((p)->path_data, OBJ_SIZE) < PATH_FAST_GROWTH_LIMIT) ? \
	    (Get_Obj((p)->path_data, OBJ_SIZE)) * PATH_FAST_GROWTH_MULT : \
     	    PATH_SLOW_GROWTH_STEP)



#define	_SH_PATH_INT
#endif	/* _SH_PATH_INT */

