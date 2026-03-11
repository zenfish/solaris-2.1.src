/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Normal.cc	1.18	92/10/23 SMI"	/* SOURCE	*/

#include <math.h>
#include "xgli/PrimData.h"
#include "xgli/Utils3d.h"

#define	XGLI_TLIST_FLAG_USE_GEOM_NORMAL	0x100
#define XGLI_TLIST_FLAG_CW		0x200
#define XGLI_TLIST_FLAG_CCW		0x400
#define XGLI_TLIST_FLAG_CW_MASK		0x700

/*
 *************************************************************************
 * utils3d.c
 *
 * This file contains routines used for 3d primitves.
 *
 * Routines contained in this file:
 *		CHECK_FOR_COLINEARITY (macro)
 *		XgliUtComputeFn - computes facet normals for 3d primitives
 *              XgliUtCalc3dTriOrientation - calculates the orientation of a
 *			triangle (CW or CCW).
 *		XgliUtGetZCompFunc -- returns a function which does
 *					   the given comparison method.
 *
 *************************************************************************
 */

// TODO: Check if this many tests are required for
// colinearity
#define CHECK_FOR_COLINEARITY                                                 \
         colinear = 0;                                                        \
         if (vx1 != 0.0) {                                                    \
             if (vx2 != 0.0) {                                                \
                 lambda_x = vx1 / vx2;                                        \
             } else {                                                         \
                 lambda_x = XGLI_INFINITY();                                  \
             }                                                                \
             use_x = TRUE;                                                    \
         }                                                                    \
         else {                                                               \
             if (vx2 != 0.0) {                                                \
                 lambda_x = 0.0;                                              \
                 use_x = TRUE;                                                \
             } else {                                                         \
                 use_x = FALSE;                                               \
             }                                                                \
         }                                                                    \
         if (vy1 != 0.0) {                                                    \
             if (vy2 != 0.0) {                                                \
                 lambda_y = vy1 / vy2;                                        \
             } else {                                                         \
                 lambda_y = XGLI_INFINITY();                                  \
             }                                                                \
             use_y = TRUE;                                                    \
         }                                                                    \
         else {                                                               \
             if (vy2 != 0.0) {                                                \
                 lambda_y = 0.0;                                              \
                 use_y = TRUE;                                                \
             } else {                                                         \
                 use_y = FALSE;                                               \
             }                                                                \
         }                                                                    \
         if (vz1 != 0.0) {                                                    \
             if (vz2 != 0.0) {                                                \
                 lambda_z = vz1 / vz2;                                        \
             } else {                                                         \
                 lambda_z = XGLI_INFINITY();                                  \
             }                                                                \
             use_z = TRUE;                                                    \
         }                                                                    \
         else {                                                               \
             if (vz2 != 0.0) {                                                \
                 lambda_z = 0.0;                                              \
                 use_z = TRUE;                                                \
             } else {                                                         \
                 use_z = FALSE;                                               \
             }                                                                \
         }                                                                    \
         if (use_x && use_y && use_z )                                        \
            colinear = (lambda_x == lambda_y && lambda_x == lambda_z);        \
         else if (!use_x && use_y && use_z)                                   \
            colinear = (lambda_y == lambda_z);                                \
         else if (!use_y && use_x && use_z)                                   \
             colinear = (lambda_x == lambda_z);                               \
         else if (!use_z && use_x && use_y)                                   \
             colinear = (lambda_x == lambda_y);                               \
         else                                                                 \
             colinear = 1;


#define COMPUTE_FACET_NORMAL                                                 \
            lambda_x = (vy1 * vz2 - vy2 * vz1);                              \
            lambda_y = (vx2 * vz1 - vx1 * vz2);                              \
            lambda_z = (vx1 * vy2 - vx2 * vy1);

//
// This utility computes the facet normal and returns the normals
// in the user allocated space passed by the argument facet_normal
// for surfaces other than quadmesh the row_dim and col_dim
// are ignored. The utility provides the option for normalizing. 
// The api_data from XglPrimData is used in normal computation
//
// The size to be allocated:
//      msp  = num_pt_lists * sizeof (Xgl_pt_f3d)
//      tstrip = (pl[0].num_pts - 2) * sizeof (Xgl_pt_f3d)
//      qmesh   = (row_dim - 1) * (col_dim - 1) * sizeof (Xgl_pt_f3d)
int XgliUtComputeFn(Xgl_operator    op, 
                    Xgl_geom_normal geom_normal_format,
                    Xgl_boolean     normalize,
                    Xgl_usgn32      row_dim,
                    Xgl_usgn32      col_dim,
                    Xgli_api_data*  api_data,
                    Xgl_pt_f3d*     facet_normal)
{

    switch(op) {
        case XGL_OP_XGL_MULTI_SIMPLE_POLYGON:
            XgliUtComputeMspFn(geom_normal_format, normalize, api_data, facet_normal);
            break;
        case XGL_OP_XGL_TRIANGLE_STRIP:
            XgliUtComputeTstripFn(geom_normal_format, normalize, api_data, 
                                  facet_normal);
            break;
        case XGL_OP_XGL_QUADRILATERAL_MESH:
	    XgliUtComputeQuadMeshFn(geom_normal_format, normalize,
	    row_dim, col_dim, api_data, facet_normal);
        case XGL_OP_XGL_POLYGON:
            XgliUtComputePolygonFn(geom_normal_format, normalize, api_data, facet_normal);
            break;
        default:
             return 0;      
    }
    return 1;
}

//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
//
// The size to be allocated:
//      msp  = num_pt_lists * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeMspFn(Xgl_geom_normal     geom_normal_format, 
                       Xgl_boolean        normalize,
                       Xgli_api_data*     api_data,
                       Xgl_pt_f3d*        facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              num_pts;
    Xgl_usgn32              displcmnt;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *S, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              float_size;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_pt_type             pt_type;



    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    point_data   = &(api_data->point_data);
    total_facets = point_data->num_pt_lists;
    pl           = point_data->pt_lists;
    float_size   = sizeof(float);
    pt_type      = pl[0].pt_type;
    pt_size      = (point_data->pt_size)/4;


   /*
    *   A ---- B
    *   |       \  
    *   |       / C
    *   E______/D
    *
    *   First pt AB X AC
    *   Last pt  ED X EC
    */

    for(i_facet = 0; i_facet < total_facets; i_facet++) {
        /* get the point list and the first point */
        A = &(pl[i_facet].pts.f3d->x);
        num_pts = pl[i_facet].num_pts;

        /* pt offset is dependent on num_data values */
        if (pt_type & XGL__DAT) {
            pt_size +=  ((pl[i_facet].num_data_values - 1) * float_size)/4;
        }

     
        /* Find the size to index by based on the geom format */
        if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
            /* calculate the xyz offset */
            displcmnt = pt_size;
        }
        else {
            /* calculate the xyz offset */
            displcmnt = -pt_size;
            A += (num_pts - 1) * pt_size;            
        }

        /* Get the second pt and the last possible point */
        B = A + displcmnt;
        S = A + num_pts * displcmnt;

        /* Find the second non-identical point */
        do {
            vx1 = *B - *A;
            vy1 = *(B + 1) - *(A + 1);
            vz1 = *(B + 2) - *(A + 2);
            identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);
            B += displcmnt;
            if (B == S)
                break;
        } while (identical);

        /* Get the third pt */
        C = B;

        /* Get pt 2 */
        B -= displcmnt;

        /* Find the third non-colinear point */
        do {
            if (C == S)
                break;
            vx2 = *C - *A;
            vy2 = *(C + 1) - *(A + 1);
            vz2 = *(C + 2) - *(A + 2);
            CHECK_FOR_COLINEARITY
            C += displcmnt;
       } while (colinear);

       C -= displcmnt;
       if (identical || colinear) {
           (facet_normal + i_facet)->x = 1.0;
           (facet_normal + i_facet)->y = 0.0;
           (facet_normal + i_facet)->z = 0.0;
           continue;
       }
       /* Compute the facet normal */
       COMPUTE_FACET_NORMAL
       if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                
           (facet_normal + i_facet)->x = lambda_x/norm;
           (facet_normal + i_facet)->y = lambda_y/norm;
           (facet_normal + i_facet)->z = lambda_z/norm;
        }
        else {
           (facet_normal + i_facet)->x = lambda_x;
           (facet_normal + i_facet)->y = lambda_y;
           (facet_normal + i_facet)->z = lambda_z;
        }
    }
    return 1;
}


//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
//
// The size to be allocated:
//      poly  = sizeof (Xgl_pt_f3d)
// The first non-degenerate boundary of the polygon is used in the normal
// computation
//
//
int XgliUtComputePolygonFn(Xgl_geom_normal    geom_normal_format, 
                           Xgl_boolean        normalize,
                           Xgli_api_data*     api_data,
                           Xgl_pt_f3d*        facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              num_pts;
    Xgl_usgn32              displcmnt;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *S, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              float_size;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_pt_type             pt_type;
    Xgl_boolean             computed = FALSE;



    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    point_data   = &(api_data->point_data);
    total_facets = point_data->num_pt_lists;
    pl           = point_data->pt_lists;
    float_size   = sizeof(float);
    pt_type      = pl[0].pt_type;
    pt_size      = (point_data->pt_size)/4;


   /*
    *   A ---- B
    *   |       \  
    *   |       / C
    *   E______/D
    *
    *   First pt AB X AC
    *   Last pt  ED X EC
    */

    for(i_facet = 0; i_facet < total_facets; i_facet++) {
        /* get the point list and the first point */
        A = &(pl[i_facet].pts.f3d->x);
        num_pts = pl[i_facet].num_pts;

        /* pt offset is dependent on num_data values */
        if (pt_type & XGL__DAT) {
            pt_size +=  ((pl[i_facet].num_data_values - 1) * float_size)/4;
        }

     
        /* Find the size to index by based on the geom format */
        if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
            /* calculate the xyz offset */
            displcmnt = pt_size;
        }
        else {
            /* calculate the xyz offset */
            displcmnt = -pt_size;
            A += (num_pts - 1) * pt_size;            
        }

        /* Get the second pt and the last possible point */
        B = A + displcmnt;
        S = A + num_pts * displcmnt;

        /* Find the second non-identical point */
        do {
            vx1 = *B - *A;
            vy1 = *(B + 1) - *(A + 1);
            vz1 = *(B + 2) - *(A + 2);
            identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);
            B += displcmnt;
            if (B == S)
                break;
        } while (identical);

        /* Get the third pt */
        C = B;

        /* Get pt 2 */
        B -= displcmnt;

        /* Find the third non-colinear point */
        do {
            if (C == S)
                break;
            vx2 = *C - *A;
            vy2 = *(C + 1) - *(A + 1);
            vz2 = *(C + 2) - *(A + 2);
            CHECK_FOR_COLINEARITY
            C += displcmnt;
       } while (colinear);

       C -= displcmnt;
       if (identical || colinear) {
           (facet_normal + i_facet)->x = 1.0;
           (facet_normal + i_facet)->y = 0.0;
           (facet_normal + i_facet)->z = 0.0;
           continue;
       }
       /* Compute the facet normal */
       COMPUTE_FACET_NORMAL

       computed = TRUE;
       if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                
           facet_normal->x = lambda_x/norm;
           facet_normal->y = lambda_y/norm;
           facet_normal->z = lambda_z/norm;
        }
        else {
           facet_normal->x = lambda_x;
           facet_normal->y = lambda_y;
           facet_normal->z = lambda_z;
        }
        // quit after computing the normal from the first
        // non-degenerate polygon boundary
        break; 
    }
    if (!computed) {
        facet_normal->x = 0.0;
        facet_normal->y = 0.0;
        facet_normal->z = 1.0;
    }        
    return 1;
}


//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts - 2) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeTstripFn(Xgl_geom_normal geom_normal_format, 
                          Xgl_boolean     normalize,
                          Xgli_api_data*  api_data,
                          Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              displcmnt;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;


    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    point_data   = &(api_data->point_data);
    pl           = point_data->pt_lists;
    total_facets = pl[0].num_pts - 2;
    pt_size      = (point_data->pt_size)/4;
    if (pl[0].pt_type & XGL__DAT) {
        pt_size      +=  ((pl[0].num_data_values - 1) * sizeof(float))/4;
    }


    /* get the point list and the first point */
    A = &(pl[0].pts.f3d->x);
     
    /* Find the size to index by based on the geom format */
    if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
       /* calculate the xyz offset */
       displcmnt = pt_size;
    }
    else {
        /* calculate the xyz offset */
        displcmnt = -pt_size;
        A += 2 * pt_size;            
    }
   /*
    *   A 
    *   | \       
    *   |  \      
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    for (i_facet = 0; i_facet < total_facets; i_facet++, A += pt_size) {
        /* Get the second pt and the third point */
        B = A + displcmnt;
        C = B + displcmnt;

        /* Find if they are identical */
        vx1 = *B - *A;
        vy1 = *(B + 1) - *(A + 1);
        vz1 = *(B + 2) - *(A + 2);
        identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

        /* Find if they are collinear */
        vx2 = *C - *A;
        vy2 = *(C + 1) - *(A + 1);
        vz2 = *(C + 2) - *(A + 2);
        CHECK_FOR_COLINEARITY
        if (identical || colinear) {
            (facet_normal + i_facet)->x = 1.0;
            (facet_normal + i_facet)->y = 0.0;
            (facet_normal + i_facet)->z = 0.0;
            continue;
        }

        /* Compute the facet normal */
        COMPUTE_FACET_NORMAL

        /* If normalize is true */
        if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                

           /* Invert the facet normal for alternate facets */
           if (i_facet % 2)
               norm = -norm;

           (facet_normal + i_facet)->x = lambda_x/norm;
           (facet_normal + i_facet)->y = lambda_y/norm;
           (facet_normal + i_facet)->z = lambda_z/norm;
        }
        else {
            /* Invert the facet normal for alternate facets */
            if (i_facet % 2) {
                (facet_normal + i_facet)->x = -lambda_x;
                (facet_normal + i_facet)->y = -lambda_y;
                (facet_normal + i_facet)->z = -lambda_z;
            }
            else {
                (facet_normal + i_facet)->x = lambda_x;
                (facet_normal + i_facet)->y = lambda_y;
                (facet_normal + i_facet)->z = lambda_z;
            }
        }
    }
    return 1;
}



//
// The utility computes the normal from a point list provided by as
// an argument and returns the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts - 2) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeTstripFnPl(Xgl_geom_normal geom_normal_format, 
                            Xgl_boolean     normalize,
                            Xgli_point_list* ipl,
                            Xgl_tlist_flags tlist_flags,
                            Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              displcmnt;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_pt_f3d              *geom;
    Xgl_usgn32              geom_step;


    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    total_facets = ipl->current_num_points - 2;
    geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    if ((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
		XGLI_TLIST_FLAG_USE_GEOM_NORMAL) { 
	/* Find the size to index by based on the geom format */
	if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
	    /* calculate the xyz offset */
	    displcmnt = geom_step;
	}
	else {
	    /* calculate the xyz offset */
	    displcmnt = -geom_step;
	    XGLI_INCR(geom, Xgl_pt_f3d*, (2 * geom_step));
	}
    } else if ((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
		XGLI_TLIST_FLAG_CCW) {
	displcmnt = -geom_step;	// just like LAST_POINTS
	XGLI_INCR(geom, Xgl_pt_f3d*, (2 * geom_step));
    } else {		// XGLI_TLIST_FLAG_CW
	displcmnt = geom_step;	// just like FIRST_POINTS
    }

   /*
    *   A 
    *   | \       
    *   |  \      
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    for (i_facet = 0; i_facet < total_facets; i_facet++) {

        /* get the first point */
        A = (float*) geom;

        /* Get the second pt and the third point */
        B = (float*) XGLI_OFFSET(geom, displcmnt);
        C = (float*) XGLI_OFFSET(geom, (2 * displcmnt));

        /* Find if they are identical */
        vx1 = *B - *A;
        vy1 = *(B + 1) - *(A + 1);
        vz1 = *(B + 2) - *(A + 2);
        identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

        /* Find if they are collinear */
        vx2 = *C - *A;
        vy2 = *(C + 1) - *(A + 1);
        vz2 = *(C + 2) - *(A + 2);
        CHECK_FOR_COLINEARITY
        if (identical || colinear) {
            (facet_normal + i_facet)->x = 1.0;
            (facet_normal + i_facet)->y = 0.0;
            (facet_normal + i_facet)->z = 0.0;
            continue;
        }

        /* Compute the facet normal */
        COMPUTE_FACET_NORMAL

        /* If normalize is true */
        if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                

           /* Invert the facet normal for alternate facets */
           if (i_facet % 2)
               norm = -norm;

           (facet_normal + i_facet)->x = lambda_x/norm;
           (facet_normal + i_facet)->y = lambda_y/norm;
           (facet_normal + i_facet)->z = lambda_z/norm;
        }
        else {
            /* Invert the facet normal for alternate facets */
            if (i_facet % 2) {
                (facet_normal + i_facet)->x = -lambda_x;
                (facet_normal + i_facet)->y = -lambda_y;
                (facet_normal + i_facet)->z = -lambda_z;
            }
            else {
                (facet_normal + i_facet)->x = lambda_x;
                (facet_normal + i_facet)->y = lambda_y;
                (facet_normal + i_facet)->z = lambda_z;
            }
        }
        XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }
    return 1;
}



//
//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts - 2) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeTstarFn(Xgl_geom_normal geom_normal_format,
                          Xgl_boolean     normalize,
                          Xgli_api_data*  api_data,
                          Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;
 
    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }
 
    point_data   = &(api_data->point_data);
    pl           = point_data->pt_lists;
    total_facets = pl[0].num_pts - 2;
    pt_size      = (point_data->pt_size)/4;
    if (pl[0].pt_type & XGL__DAT) {
        pt_size      +=  ((pl[0].num_data_values - 1) * sizeof(float))/4;
    }
 
    /* get the point list and the first point */
    A = &(pl[0].pts.f3d->x);
     
   /*
    *   A
    *   | \
    *   |  \
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
	C = A + pt_size;
	for (i_facet = 0; i_facet < total_facets; i_facet++) {
            /* Get the second pt and the third point */
            B = C;
            C += pt_size;

	    /* Find if they are identical */
	    vx1 = *B - *A;
	    vy1 = *(B + 1) - *(A + 1);
	    vz1 = *(B + 2) - *(A + 2);
	    identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

	    /* Find if they are collinear */
	    vx2 = *C - *A;
	    vy2 = *(C + 1) - *(A + 1);
	    vz2 = *(C + 2) - *(A + 2);
	    CHECK_FOR_COLINEARITY
	    if (identical || colinear) {
		(facet_normal + i_facet)->x = 1.0;
		(facet_normal + i_facet)->y = 0.0;
		(facet_normal + i_facet)->z = 0.0;
		continue;
	    }
 
	    /* Compute the facet normal */
	    COMPUTE_FACET_NORMAL
 
	    /* If normalize is true */
	    if (normalize) {
		norm = (float)sqrt((double)(lambda_x * lambda_x +
		lambda_y * lambda_y + lambda_z * lambda_z));
 
		(facet_normal + i_facet)->x = lambda_x/norm;
		(facet_normal + i_facet)->y = lambda_y/norm;
		(facet_normal + i_facet)->z = lambda_z/norm;
	    }
	    else {
		(facet_normal + i_facet)->x = lambda_x;
		(facet_normal + i_facet)->y = lambda_y;
		(facet_normal + i_facet)->z = lambda_z;
	    }
	}
    }
    else {	// LAST_POINTS
	C = A;
        A += pt_size;
	for (i_facet = 0; i_facet < total_facets; i_facet++) {
	    /* Get the second pt and the third point */
	    B = A;
	    A += pt_size;

	    /* Find if they are identical */
	    vx1 = *B - *A;
	    vy1 = *(B + 1) - *(A + 1);
	    vz1 = *(B + 2) - *(A + 2);
	    identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

	    /* Find if they are collinear */
	    vx2 = *C - *A;
	    vy2 = *(C + 1) - *(A + 1);
	    vz2 = *(C + 2) - *(A + 2);
	    CHECK_FOR_COLINEARITY
	    if (identical || colinear) {
		(facet_normal + i_facet)->x = 1.0;
		(facet_normal + i_facet)->y = 0.0;
		(facet_normal + i_facet)->z = 0.0;
		continue;
	    }
 
	    /* Compute the facet normal */
	    COMPUTE_FACET_NORMAL
 
	    /* If normalize is true */
	    if (normalize) {
		norm = (float)sqrt((double)(lambda_x * lambda_x +
		lambda_y * lambda_y + lambda_z * lambda_z));
 
		(facet_normal + i_facet)->x = lambda_x/norm;
		(facet_normal + i_facet)->y = lambda_y/norm;
		(facet_normal + i_facet)->z = lambda_z/norm;
	    }
	    else {
		(facet_normal + i_facet)->x = lambda_x;
		(facet_normal + i_facet)->y = lambda_y;
		(facet_normal + i_facet)->z = lambda_z;
	    }
	}
    }
    return 1;
}
 


//
//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts - 2) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeTstarFnPl(Xgl_geom_normal geom_normal_format,
                           Xgl_boolean     normalize,
                           Xgli_point_list* ipl,
                           Xgl_tlist_flags tlist_flags,
                           Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_pt_f3d              *geom;
    Xgl_usgn32              geom_step;
 

    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }
 
    total_facets = ipl->current_num_points - 2;
    geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;
 
    /* get the first point */
    A = (float*) geom;

   /*
    *   A
    *   | \
    *   |  \
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    if ((((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
                XGLI_TLIST_FLAG_USE_GEOM_NORMAL) &&
		(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS)) ||
	  ((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
                XGLI_TLIST_FLAG_CW)) {
        XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
        C = (float*) geom;
	for (i_facet = 0; i_facet < total_facets; i_facet++) {
            /* Get the second pt and the third point */
            B = C;
            XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
            C = (float*) geom;

	    /* Find if they are identical */
	    vx1 = *B - *A;
	    vy1 = *(B + 1) - *(A + 1);
	    vz1 = *(B + 2) - *(A + 2);
	    identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

	    /* Find if they are collinear */
	    vx2 = *C - *A;
	    vy2 = *(C + 1) - *(A + 1);
	    vz2 = *(C + 2) - *(A + 2);
	    CHECK_FOR_COLINEARITY
	    if (identical || colinear) {
		(facet_normal + i_facet)->x = 1.0;
		(facet_normal + i_facet)->y = 0.0;
		(facet_normal + i_facet)->z = 0.0;
		continue;
	    }
 
	    /* Compute the facet normal */
	    COMPUTE_FACET_NORMAL
 
	    /* If normalize is true */
	    if (normalize) {
		norm = (float)sqrt((double)(lambda_x * lambda_x +
		lambda_y * lambda_y + lambda_z * lambda_z));
 
		(facet_normal + i_facet)->x = lambda_x/norm;
		(facet_normal + i_facet)->y = lambda_y/norm;
		(facet_normal + i_facet)->z = lambda_z/norm;
	    }
	    else {
		(facet_normal + i_facet)->x = lambda_x;
		(facet_normal + i_facet)->y = lambda_y;
		(facet_normal + i_facet)->z = lambda_z;
	    }
	}
    }
    else {	// LAST_POINTS
	C = A;
        XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
        A = (float*) geom;
	for (i_facet = 0; i_facet < total_facets; i_facet++) {
	    /* Get the second pt and the third point */
	    B = A;
            XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
            A = (float*) geom;

	    /* Find if they are identical */
	    vx1 = *B - *A;
	    vy1 = *(B + 1) - *(A + 1);
	    vz1 = *(B + 2) - *(A + 2);
	    identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

	    /* Find if they are collinear */
	    vx2 = *C - *A;
	    vy2 = *(C + 1) - *(A + 1);
	    vz2 = *(C + 2) - *(A + 2);
	    CHECK_FOR_COLINEARITY
	    if (identical || colinear) {
		(facet_normal + i_facet)->x = 1.0;
		(facet_normal + i_facet)->y = 0.0;
		(facet_normal + i_facet)->z = 0.0;
		continue;
	    }
 
	    /* Compute the facet normal */
	    COMPUTE_FACET_NORMAL
 
	    /* If normalize is true */
	    if (normalize) {
		norm = (float)sqrt((double)(lambda_x * lambda_x +
		lambda_y * lambda_y + lambda_z * lambda_z));
 
		(facet_normal + i_facet)->x = lambda_x/norm;
		(facet_normal + i_facet)->y = lambda_y/norm;
		(facet_normal + i_facet)->z = lambda_z/norm;
	    }
	    else {
		(facet_normal + i_facet)->x = lambda_x;
		(facet_normal + i_facet)->y = lambda_y;
		(facet_normal + i_facet)->z = lambda_z;
	    }
	}
    }
    return 1;
}
 


//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts / 3) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeIndepTriFn(Xgl_geom_normal geom_normal_format, 
                            Xgl_boolean     normalize,
                            Xgli_api_data*  api_data,
                            Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              displcmnt;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_usgn32              three_points;


    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    point_data   = &(api_data->point_data);
    pl           = point_data->pt_lists;
    total_facets = pl[0].num_pts / 3;
    pt_size      = (point_data->pt_size)/4;
    if (pl[0].pt_type & XGL__DAT) {
        pt_size      +=  ((pl[0].num_data_values - 1) * sizeof(float))/4;
    }


    /* get the point list and the first point */
    A = &(pl[0].pts.f3d->x);
     
    /* Find the size to index by based on the geom format */
    if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
        /* calculate the xyz offset */
        displcmnt = pt_size;
    }
    else {
        /* calculate the xyz offset */
        displcmnt = -pt_size;
        A += 2 * pt_size;            
    }
   /*
    *   A 
    *   | \       
    *   |  \      
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    three_points = 3 * pt_size;
    for (i_facet = 0; i_facet < total_facets; i_facet++, A += three_points) {
        /* Get the second pt and the third point */
        B = A + displcmnt;
        C = B + displcmnt;

        /* Find if they are identical */
        vx1 = *B - *A;
        vy1 = *(B + 1) - *(A + 1);
        vz1 = *(B + 2) - *(A + 2);
        identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

        /* Find if they are collinear */
        vx2 = *C - *A;
        vy2 = *(C + 1) - *(A + 1);
        vz2 = *(C + 2) - *(A + 2);
        CHECK_FOR_COLINEARITY
        if (identical || colinear) {
            (facet_normal + i_facet)->x = 1.0;
            (facet_normal + i_facet)->y = 0.0;
            (facet_normal + i_facet)->z = 0.0;
            continue;
        }

        /* Compute the facet normal */
        COMPUTE_FACET_NORMAL

        /* If normalize is true */
        if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                

           /* Invert the facet normal for alternate facets */
           if (i_facet % 2)
               norm = -norm;

           (facet_normal + i_facet)->x = lambda_x/norm;
           (facet_normal + i_facet)->y = lambda_y/norm;
           (facet_normal + i_facet)->z = lambda_z/norm;
        }
        else {
            /* Invert the facet normal for alternate facets */
            if (i_facet % 2) {
                (facet_normal + i_facet)->x = -lambda_x;
                (facet_normal + i_facet)->y = -lambda_y;
                (facet_normal + i_facet)->z = -lambda_z;
            }
            else {
                (facet_normal + i_facet)->x = lambda_x;
                (facet_normal + i_facet)->y = lambda_y;
                (facet_normal + i_facet)->z = lambda_z;
            }
        }
    }
    return 1;
}



//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated:
//      tstrip = (pl[0].num_pts / 3) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeIndepTriFnPl(Xgl_geom_normal geom_normal_format, 
                              Xgl_boolean     normalize,
                              Xgli_point_list* ipl,
                              Xgl_tlist_flags tlist_flags,
                              Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet;
    Xgl_usgn32              total_facets;
    Xgl_usgn32              displcmnt;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_pt_f3d              *geom;
    Xgl_usgn32              geom_step;


    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    total_facets = (ipl->current_num_points) / 3;
    geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    /* Find the size to index by based on the geom format */
    if ((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
		XGLI_TLIST_FLAG_USE_GEOM_NORMAL) { 
	/* Find the size to index by based on the geom format */
	if(geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
	    /* calculate the xyz offset */
	    displcmnt = geom_step;
	}
	else {
	    /* calculate the xyz offset */
	    displcmnt = -geom_step;
	    XGLI_INCR(geom, Xgl_pt_f3d*, (2 * geom_step));
	}
    } else if ((tlist_flags & XGLI_TLIST_FLAG_CW_MASK) ==
		XGLI_TLIST_FLAG_CCW) {
	displcmnt = -geom_step;	// just like LAST_POINTS
	XGLI_INCR(geom, Xgl_pt_f3d*, (2 * geom_step));
    } else {		// XGLI_TLIST_FLAG_CW
	displcmnt = geom_step;	// just like FIRST_POINTS
    }


   /*
    *   A 
    *   | \       
    *   |  \      
    *   C--- B
    *   First pt AB X AC
    *   Last pt  CB X CA
    */
    for (i_facet = 0; i_facet < total_facets; i_facet++) {
        /* get the first point */
        A = (float*) geom;
        /* Get the second pt and the third point */
        B = (float*) XGLI_OFFSET(geom, displcmnt);
        C = (float*) XGLI_OFFSET(geom, (2 * displcmnt));

        /* Find if they are identical */
        vx1 = *B - *A;
        vy1 = *(B + 1) - *(A + 1);
        vz1 = *(B + 2) - *(A + 2);
        identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

        /* Find if they are collinear */
        vx2 = *C - *A;
        vy2 = *(C + 1) - *(A + 1);
        vz2 = *(C + 2) - *(A + 2);
        CHECK_FOR_COLINEARITY
        if (identical || colinear) {
            (facet_normal + i_facet)->x = 1.0;
            (facet_normal + i_facet)->y = 0.0;
            (facet_normal + i_facet)->z = 0.0;
            continue;
        }

        /* Compute the facet normal */
        COMPUTE_FACET_NORMAL

        /* If normalize is true */
        if (normalize) {
           norm = (float)sqrt((double)(lambda_x * lambda_x +                
                  lambda_y * lambda_y + lambda_z * lambda_z));                

           /* Invert the facet normal for alternate facets */
           if (i_facet % 2)
               norm = -norm;

           (facet_normal + i_facet)->x = lambda_x/norm;
           (facet_normal + i_facet)->y = lambda_y/norm;
           (facet_normal + i_facet)->z = lambda_z/norm;
        }
        else {
            /* Invert the facet normal for alternate facets */
            if (i_facet % 2) {
                (facet_normal + i_facet)->x = -lambda_x;
                (facet_normal + i_facet)->y = -lambda_y;
                (facet_normal + i_facet)->z = -lambda_z;
            }
            else {
                (facet_normal + i_facet)->x = lambda_x;
                (facet_normal + i_facet)->y = lambda_y;
                (facet_normal + i_facet)->z = lambda_z;
            }
        }
        XGLI_INCR(geom, Xgl_pt_f3d*, (3 * geom_step));
    }
    return 1;
}




//
// The utility computes the normal from the api_data provided by
// XglPrimData and return the computed normals in the user allocated
// space.
// The size to be allocated is:
//      qmesh   = (row_dim - 1) * (col_dim - 1) * sizeof (Xgl_pt_f3d)
//
int XgliUtComputeQuadMeshFn(Xgl_geom_normal geom_normal_format, 
                            Xgl_boolean     normalize,
                            Xgl_usgn32      row_dim,
                            Xgl_usgn32      col_dim,
                            Xgli_api_data*  api_data,
                            Xgl_pt_f3d*     facet_normal)
{
    int                     i_facet, j_facet;
    Xgl_usgn32              total_facets;
    Xgl_pt_list*            pl;
    Xgl_boolean             identical, colinear;
    float                   *A, *B, *D, *C;
    float                   vx1, vy1, vz1;
    float                   vx2, vy2, vz2;
    float                   norm;
    float                   lambda_x, lambda_y, lambda_z;
    Xgli_api_point_data*    point_data;
    Xgl_usgn32              pt_size;
    Xgl_boolean             use_x, use_y, use_z;
    Xgl_usgn32              row_displ, col_displ;
    Xgl_pt_f3d*             tmp_facet_normal;



    if (facet_normal == (Xgl_pt_f3d*) NULL) {
        return 0;
    }

    point_data   = &(api_data->point_data);
    pl           = point_data->pt_lists;
    pt_size      = (point_data->pt_size)/4;
    if (pl[0].pt_type & XGL__DAT) {
        pt_size      += ((pl[0].num_data_values - 1) * sizeof(float))/4;
    }

    /* get the point list and the first point */
    A = &(pl[0].pts.f3d->x);

    if (geom_normal_format == XGL_GEOM_NORMAL_FIRST_POINTS) {
        row_displ = pt_size * col_dim;
        col_displ = pt_size;
    } else {
        row_displ = -pt_size * col_dim;
        col_displ = pt_size;
        A += col_dim * pt_size;
    }


    /* Decr the col and row dim by 1 to determine the total facets */
    row_dim--;
    col_dim--;
    total_facets = row_dim * col_dim;



    tmp_facet_normal = facet_normal;
   /*
    *   A -------C
    *   |        |
    *   |        |
    *   D--------B
    * first pts normal = AB x DC
    * last pts  normal = DC x AB
    */

    for (i_facet = 0; i_facet < row_dim; i_facet++, A += pt_size) {
        for (j_facet = 0; j_facet < col_dim; j_facet++, A += pt_size) {
            B = A + row_displ + pt_size;
            C = A + col_displ;
            D = A + row_displ;

            /* Get the vector AB */
            vx1 = *B - *A;
            vy1 = *(B + 1) - *(A + 1);
            vz1 = *(B + 2) - *(A + 2);
            identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);

            /* Get the vector DC */
            vx2 = *C - *D;
            vy2 = *(C + 1) - *(D + 1);
            vz2 = *(C + 2) - *(D + 2);
            CHECK_FOR_COLINEARITY

            if (identical || colinear) {
                tmp_facet_normal->x = 1.0;
                tmp_facet_normal->y = 0.0;
                tmp_facet_normal->z = 0.0;
                tmp_facet_normal++;
                continue;
            }
            /* Compute the facet normal */
            COMPUTE_FACET_NORMAL
            if (normalize) {
                norm = (float)sqrt((double)(lambda_x * lambda_x + 
                  lambda_y * lambda_y + lambda_z * lambda_z));                
                tmp_facet_normal->x = lambda_x / norm;
                tmp_facet_normal->y = lambda_y / norm;
                tmp_facet_normal->z = lambda_z / norm;
            }
            else {
               tmp_facet_normal->x = lambda_x;
               tmp_facet_normal->y = lambda_y;
               tmp_facet_normal->z = lambda_z;
            }
            tmp_facet_normal++;
        }
    }
    return 1;
}



// TODO: Handle data is facet list
// The size to be allocated by the user is 
// num_facets * sizeof (Xgl_pt_f3d)
int  XgliUtComputeFnReverse(Xgli_api_data* api_data, 
                            Xgl_usgn32     num_facets,
                            Xgl_pt_f3d*    fn)
{
    float*                 flist;
    Xgli_api_facet_data*   facet_data;
    Xgl_usgn32             flist_offset;
    Xgl_usgn32             i_f;


    if (fn == (Xgl_pt_f3d*) NULL) {
        return 0;
    }
    facet_data = &(api_data->facet_data);
    flist      = (float*)(facet_data->facet_list->facets.normal_facets + facet_data->normal_offset);
    flist_offset = (facet_data->facet_size)/4;
    for (i_f = 0; i_f < num_facets; i_f++) {
        (fn+i_f)->x = -*(flist);
        (fn+i_f)->y = -*(flist + 1);
        (fn+i_f)->z = -*(flist + 2);
        flist += flist_offset;
    }
    return 1;
}

//
// The size to be allocated by the user is
// tot_num_pts * sizeof (Xgl_pt_f3d)
// where tot_num_pts is initially zero. 
//               foreach i (num_pt_list)
//                   tot_num_pts += pl[i].num_pts
//
int XgliUtComputeVnReverse(Xgli_api_data*   api_data,
                           Xgl_pt_f3d*      vn)
{
    Xgl_usgn32             i, j;
    Xgl_pt_f3d*            vn_ptr;
    Xgl_pt_list*           pl;
    Xgli_api_point_data*   point_data;
    Xgl_usgn32             num_pt_lists;
    Xgl_usgn32             pt_size;
    Xgl_usgn32             num_pts;
    Xgl_pt_normal_f3d*     user_vn;        

    if (vn == (Xgl_pt_f3d*) NULL) 
        return 0;

    point_data   = &(api_data->point_data);
    num_pt_lists = point_data->num_pt_lists;
    pl           = point_data->pt_lists;
    pt_size      = point_data->pt_size;

    vn_ptr = vn;

    for (i = 0; i < num_pt_lists; i++) {
        num_pts = pl[i].num_pts;
        user_vn = pl[i].pts.normal_f3d;
        for (j = 0; j < num_pts; j++, vn_ptr++) {
            vn_ptr->x = (float) -user_vn[j].normal.x;
            vn_ptr->y = (float) -user_vn[j].normal.y;
            vn_ptr->z = (float) -user_vn[j].normal.z;
        }
    }
    return 1;
}


/*
 * XgliUtCalc3dTriOrientation
 *
 *    Provide the orientation for a start vertex.
 *    The orientation is clockwise if the facet normal
 *    and the triangle's normal are going the same way.
 *
 *    Cost for this calculation
 *    Assume cost of 4 cyle per add and 5 cycles per mult.
 *        adds:   2 + 2*3 + 3 = 11 * 4 --> 44
 *        mults:  3 + 2*0 + 6 =  9 * 5 --> 45
 *                                         89 total
 * 
 * 
 */
#define DOT_PRODUCT(dot, v1, v2) \
        { dot = (v1).x * (v2).x + (v1).y * (v2).y + (v1).z * (v2).z; }
 
#define SUBTRACT_VECTOR(r, v1, v2) \
    { r.x = (v2)->x - (v1)->x; r.y = (v2)->y - (v1)->y; r.z = (v2)->z - (v1)->z; }
 
#define CROSS_PROD(r, v1, v2) \
        { r.x = (v1).y * (v2).z - (v2).y * (v1).z; \
          r.y = (v1).z * (v2).x - (v2).z * (v1).x; \
          r.z = (v1).x * (v2).y - (v2).x * (v1).y; }
 
int XgliUtCalc3dTriOrientation(Xgl_pt_f3d* v1, Xgl_pt_f3d* v2, Xgl_pt_f3d* v3,
	Xgl_pt_f3d* fn)
{
    Xgl_pt_f3d gn, v1v2, v1v3;
    float result;
    
    SUBTRACT_VECTOR(v1v2, v1, v2)
    SUBTRACT_VECTOR(v1v3, v1, v3)
    CROSS_PROD(gn, v1v2, v1v3)
    /* DOT_PRODUCT */
    result = fn->x*gn.x + fn->y*gn.y + fn->z*gn.z;
 
    if (result > 0.0)
	return(XGLI_PGON_ORIENT_CCW);
    else
	return(XGLI_PGON_ORIENT_CW);
 
} /* XgliUtCalc3dTriOrientation */





// Z Comparison function


#define XGLI_ZCOMP_FUNC(FUNC, OP)       	\
                                                \
static Xgl_boolean				\
FUNC (Xgl_usgn32 new_z, Xgl_usgn32 cur_z)	\
{    return ( new_z OP cur_z); }


XGLI_ZCOMP_FUNC(xgli_z_comp_less_than, <)
XGLI_ZCOMP_FUNC(xgli_z_comp_less_than_or_equal, <=)
XGLI_ZCOMP_FUNC(xgli_z_comp_equal, ==)
XGLI_ZCOMP_FUNC(xgli_z_comp_not_equal, !=)
XGLI_ZCOMP_FUNC(xgli_z_comp_greater_than, >)
XGLI_ZCOMP_FUNC(xgli_z_comp_greater_than_or_equal, >=)

static Xgl_boolean
xgli_z_comp_never(Xgl_usgn32, Xgl_usgn32)
{ return FALSE; }

static Xgl_boolean
xgli_z_comp_always(Xgl_usgn32, Xgl_usgn32)
{ return TRUE; }



void
XgliUtGetZCompFunc(Xgl_z_comp_method	method,
                   Xgl_boolean          (**func)(Xgl_usgn32, Xgl_usgn32))

{

    switch (method) {
      case XGL_Z_COMP_LESS_THAN:
	*func = xgli_z_comp_less_than;
	break;
	
      case XGL_Z_COMP_LESS_THAN_OR_EQUAL:
	*func = xgli_z_comp_less_than_or_equal;
	break;
	
      case XGL_Z_COMP_EQUAL:
	*func = xgli_z_comp_equal;
	break;
	
      case XGL_Z_COMP_GREATER_THAN:
	*func = xgli_z_comp_greater_than;
	break;
	
      case XGL_Z_COMP_GREATER_THAN_OR_EQUAL:
	*func = xgli_z_comp_greater_than_or_equal;
	break;
	
      case XGL_Z_COMP_NOT_EQUAL:
	*func = xgli_z_comp_not_equal;
	break;
	
      case XGL_Z_COMP_NEVER:
	*func = xgli_z_comp_never;
	break;
	
      case XGL_Z_COMP_ALWAYS:
	*func = xgli_z_comp_always;
	break;
	
    }
}

#ifndef XGLI_DEFAULT_MAX_Z_DEPTH
#define XGLI_DEFAULT_MAX_Z_DEPTH  ((1<<24)-1)
#endif /* XGLI_DEFAULT_MAX_Z_DEPTH */

void XgliUtComputeZTolerance(const Xgli_point_list* pl, float* z_offset)
{
    Xgl_usgn32       numpts = pl->current_num_points;
    Xgl_usgn32       geom_step;
    Xgl_pt_f3d*      cur_geom_ptr;
    Xgl_pt_f3d*      prev_geom_ptr;

    //
    // We guess at an appropriate z_offset by dividing the
    // delta_z by the an easy estimate of the length
    // of the line. This approximates the distance between
    // the real line and the Bresenham line. 
    // 
    float zmin = XGLI_DEFAULT_MAX_Z_DEPTH;
    float zmax = 0.0;
    float val = 1.5/2.0;
    prev_geom_ptr = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;
    geom_step = pl->geom_ptr.step_size;
    cur_geom_ptr = (Xgl_pt_f3d*)XGLI_OFFSET(prev_geom_ptr, geom_step);
    for (Xgl_usgn32 i = 1; i < numpts; i++) {
        float delta_x, delta_y, delta_z;
        delta_x = cur_geom_ptr->x - prev_geom_ptr->x;
        delta_x = XGLI_FABS(delta_x);

        delta_y = cur_geom_ptr->y - prev_geom_ptr->y; 
        delta_y = XGLI_FABS(delta_y);

        delta_z = cur_geom_ptr->z - prev_geom_ptr->z; 
        delta_z = XGLI_FABS(delta_z);

        delta_x = XGLI_MIN(delta_x, delta_y);
        delta_x = XGLI_MAX(delta_x,1.0);

        delta_z /= delta_x;

        if (delta_z > zmax) zmax = delta_z;
        if (delta_z < zmin) zmin = delta_z;
       
        prev_geom_ptr = cur_geom_ptr;
        XGLI_INCR(cur_geom_ptr, Xgl_pt_f3d*, geom_step);    
    }
    *z_offset = (zmin + zmax) * val;
}
