/*
 * @(#)cs_transform.h 24.5 91/10/15 CSCRIPT SMI
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * cs_transform.h - Transform stuff.
 */

#ifndef _cs_transform_h_
#define _cs_transform_h_

#include <Core/core.h>

void cs_setdefaultmatrix();
void cs_settransfer();
void cs_concat();
void cs_concatmatrix();

extern TRANSFORM cv_ScratchFloatTransform;
extern TRANSFORM cv_ScratchFloatTransform1;
extern TRANSFORM cv_ScratchFloatTransform2;
extern POINT_F2D flscratchpoint;

#define RADIANS(d) (((double)(d)) *					\
       .017453292519943295769236907684886127134428718885417254560971914401710091146)

/*
 * cv_initmatrix (gc) -- initialize the CTM
 *
 *   Initialize the CTM of `gc'.  If the context refers to a
 *   canvas, then take the matrix from the default canvas transform.
 *   Otherwise, assume the identity transform.
 *   NOTE that canvas_get_transform() expects a pointer to an
 *   orphan canvas because that's where the transform information is.
 */
#define cv_initmatrix(gc) {  					   	\
    OCANVAS init_cv;					   		\
    init_cv = (OCANVAS) entity_addr(gc_get_canvas(gc));		   	\
    if (init_cv != (OCANVAS)0)				   	   	\
   	Write_3x2_Transform(gc_get_transform(gc),			\
			    canvas_get_transform(init_cv));		\
    else  							   	\
	Identity_Transform (gc_get_transform(gc));  		   	\
}

/*
 * cs_translate(gc, dx, dy)
 *   Concatenate a translation of (`dx', `dy') to the CTM of `gc'.
 */

#define cv_translate(t, dx, dy) {  					\
    Translate_Transform((t), Point_F2D(&flscratchpoint, (dx), (dy)));	\
}

#define cs_translate(gc, dx, dy) 					\
    	cv_translate(gc_get_transform((GRAPHICS_CONTEXT)		\
			(entity_addr(gc))), (dx), (dy))
/*
 * cs_scale(gc, sx, sy)
 *   Concatenate a translation of (`dx', `dy') to the CTM of `gc'.
 */
#define cv_scale(t, dx, dy) {  					\
    Scale_Transform((t), Point_F2D(&flscratchpoint, (dx), (dy)));	\
}

#define cs_scale(gc, sx, sy) 						\
    	cv_scale(gc_get_transform((GRAPHICS_CONTEXT)(entity_addr(gc))),\
				(sx), (sy))
/*
 * cs_rotate (gc, angle)
 *   Concatenate a rotation transformation of `angle' degrees to the
 *   CTM of `gc'. 
 */
#define cv_rotate(t, angle) {  					\
    Rotate_Transform(t,							\
    TRANS_AXIS_Z | TRANS_ANGLE_DEGREES | TRANS_ANGLE_FRACT, fractf(angle)); \
}
#define cs_rotate(gc, angle) 						\
    	cv_rotate(gc_get_transform((GRAPHICS_CONTEXT)(entity_addr(gc))), \
		angle)

/*
 * cs_currentmatrix (gc, matrix)
 *
 *   Copy the CTM of `gc' to `matrix'
 */
#define cs_currentmatrix(gc, matrix)					\
   Read_3x2_Transform (gc_get_transform((GRAPHICS_CONTEXT)(entity_addr(gc))), \
	(matrix))

/*
 * cs_setmatrix (gc, matrix)
 *
 *   Set the CTM of `gc' to `matrix'
 */
#define cs_setmatrix(gc, matrix) 					\
    	(void) Write_3x2_Transform (					\
	 gc_get_transform((GRAPHICS_CONTEXT)(entity_addr(gc))), (matrix))

/* 
 * --- forward transforms --- 
 */

#define cv_transform(transform, X, Y, xt, yt) {  			\
    	Point_F2D (&flscratchpoint, (double)(X), (double)(Y));  	\
    	Point_Transform (transform, &flscratchpoint);  			\
    	*(xt) = flscratchpoint.x;  					\
    	*(yt) = flscratchpoint.y;  					\
}

#define cs_fltransform(gc, x, y, xt, yt)				\
    	cv_transform (gc_get_transform((GRAPHICS_CONTEXT)		\
		(entity_addr(gc))), (x), (y), (xt), (yt))

/* --- Inverse transforms --- */

/* cv_itransform() was moved to libcscript/transform.c */
extern int cv_itransform();

/*
 * cs_flitransform (gc, x, y, xt, yt)
 *
 *   Apply the inverse of gc's CTM to the point (x, y) and put the
 *   result in (xt, yt).
 */

#define cs_flitransform(gc, x, y, xt, yt) 				\
    	cv_itransform (gc_get_transform((GRAPHICS_CONTEXT)		\
		(entity_addr(gc))), (x), (y), (xt), (yt))


/* 
 * --- Delta transforms --- 
 */

/*
 * cs_fldtransform (gc, x, y, xt, yt)
 *
 * Apply all but the translation components of gc's CTM to the point
 * (x, y) and put the result in (xt, yt).
 */

#define cv_dtransform(transform, X, Y, xt, yt) {  			\
	flscratchpoint.t = PT_MOVEREL_F2D,				\
	flscratchpoint.x = (double) (X),				\
	flscratchpoint.y = (double) (Y);				\
    	Point_Transform (transform, &flscratchpoint);  			\
    	*(xt) = flscratchpoint.x;  					\
    	*(yt) = flscratchpoint.y;  					\
}

#define cs_fldtransform(gc, x, y, xt, yt) 				\
    	cv_dtransform (gc_get_transform((GRAPHICS_CONTEXT)		\
		(entity_addr(gc))), (x), (y), (xt), (yt))

/* 
 * --- Inverse delta transforms --- 
 */
/*
 * cs_flidtransform (gc, x, y, xt, yt)
 *
 *   Apply all but the translation components of gc's CTM to the point
 *   (x, y) and put the result in (xt, yt).
 */

#define cv_idtransform(transform, X, Y, xt, yt) {  			\
	flscratchpoint.t = PT_MOVEREL_F2D,				\
	flscratchpoint.x = (double) (X),				\
	flscratchpoint.y = (double) (Y);				\
    	InversePoint_Transform (transform, &flscratchpoint);  		\
    	*(xt) = flscratchpoint.x;  					\
    	*(yt) = flscratchpoint.y;  					\
}

#define cs_flidtransform(gc, x, y, xt, yt) 				\
    	cv_idtransform (gc_get_transform((GRAPHICS_CONTEXT)		\
		(entity_addr(gc))), (x), (y), (xt), (yt))

/*
 * These transform float points to float points.
 */

#define cs_mtransform(matrix, x, y, xt, yt) {				\
    	Write_3x2_Transform( cv_ScratchFloatTransform, (matrix));	\
    	cv_transform( cv_ScratchFloatTransform, (x), (y), (xt), (yt));  \
}

#define cs_mdtransform(matrix, x, y, xt, yt){				\
    	Write_3x2_Transform( cv_ScratchFloatTransform, (matrix));	\
    	cv_dtransform(cv_ScratchFloatTransform, (x), (y), (xt), (yt));  \
}
/* cs_mitransform() was moved to libcscript/transform.c */
extern int cs_mitransform();

#define cs_midtransform(matrix, x, y, xt, yt) {  			\
    	Write_3x2_Transform( cv_ScratchFloatTransform, (matrix));	\
    	cv_idtransform(cv_ScratchFloatTransform, (x), (y), (xt), (yt)); \
}

#endif /* _cs_transform_h_ */
