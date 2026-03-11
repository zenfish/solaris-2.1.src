/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)PgonClass.cc 1.11 92/10/23 SMI"    /* 2.0:di/pgon_class.c */


/*
 ***********************************************************************
 *
 * Filename:    PgonClass.cc
 *
 * Purpose:     Contains routines to classify individual 2D and
 *              3D polygons.  Mainly used to check if a polygon
 *              can be rendered using a tri-star.
 *
 ***********************************************************************
 */

#include <math.h>
#include "xgl/xgl.h"
#include "xgli/utils.h"
#include "xgli/PrimData.h"
#include "xgli/PgonClass.h"

// THRESHOLD - if the pgon has more points than this it is
//  probably too big for classification to be of value
#define THRESHOLD 100

// Forward declarations for funcions used by this module
static Xgli_polygon_class XgliUtClassifyPgonI2d(Xgli_api_point_data*);
static Xgli_polygon_class XgliUtClassifyPgonF2d(Xgli_api_point_data*);
static Xgli_polygon_class XgliUtClassifyPgonF3d(Xgli_api_point_data*, Xgl_pt_f3d*);


/*
 *----------------------------------------------------------------------
 *
 * XgliUtClassifyPgon 
 * 
 *      This function initiates the classification of a polygon. 
 *      The number of points and number of point lists are looked at
 *      to determine if further checking should be performed.
 * 
 * Parameters:
 *      point_data  - pointer to the polygon's Xgli_api_point_data structure
 * 		      containing geometry info
 *
 *	facets - pointer to the polygon's facet normal,  Xgl_pt_f3d.
 *
 *
 * Return Value: 
 *      Xgli_polygon_class - the classification of the polygon. 
 * 
 *----------------------------------------------------------------------
 */

Xgli_polygon_class XgliUtClassifyPgon(Xgli_api_point_data* point_data, //geometry data
				     Xgl_pt_f3d* facet) //ptr to pgon facet (ignored if 2d)
{
    Xgli_polygon_class pgon_class;

    if (point_data->num_pt_lists  == 1) {
        switch (point_data->pt_lists[0].num_pts) {
            case 0:
            case 1:
            case 2:
                return XGL_PGON_DEGENERATE;

            case 3:
                return XGL_PGON_SIDES_ARE_3 | XGL_PGON_TRISTAR |
                    XGL_PGON_CONV_ONEBOUND;

            case 4:
                pgon_class = XGL_PGON_SIDES_ARE_4;
                // TODO: Have a faster classification routine for 4 sides?
                break;

            default:
                // Heuristic trivial reject: could be made device dependent
                if (point_data->pt_lists[0].num_pts > THRESHOLD)
                    return XGL_PGON_COMPLEX;
                pgon_class = XGL_PGON_SIDES_UNSPECIFIED;
                break;
        }

        if ((point_data->pt_type & XGL_D_3) == XGL_D_3) {

            return (pgon_class | XgliUtClassifyPgonF3d(point_data, facet));
        } else { // 2D

            if ((point_data->pt_type & (XGL_FLT|XGL_DBL)) == XGL_INT)
                return (pgon_class | XgliUtClassifyPgonI2d(point_data));
            else
                return (pgon_class | XgliUtClassifyPgonF2d(point_data));
       }
    } else {
    // TODO: return NSI vs COMPLEX ?
    return XGL_PGON_COMPLEX;
    }
}


/*
 *----------------------------------------------------------------------
 *
 * XgliUtClassifyMsp
 * 
 *      This function initiates the classification of a set of Multi-simple polygons 
 *      The number of points and number of point lists are looked at
 *      to determine if further checking should be performed.
 * 
 * Parameters:
 *      point_data  - pointer to the polygon's Xgli_api_point_data structure
 * 		      containing geometry info
 *
 *	facets - pointer to an array of Xgl_pt_f3d facet normals, 1 per pgon
 *
 *	pgon_class - an allocated array of length point_data->num_pt_lists that
 *		     the function will load with the classification of each msp
 * 		     described in point_data. The array does not have to be initialized
 *   		     and can be longer than required (excess elements are unchanged)
 *
 * Return Value: 
 *      returns 0 on success, -1 on failure (eg null arguments)
 * 
 *----------------------------------------------------------------------
 */

int XgliUtClassifyMsp(Xgli_api_point_data* point_data, //geometry data
		     Xgl_pt_f3d* facets, //list of facets (ignored if 2d)
		     Xgli_polygon_class* pgon_class) //allocated array to load
{
    Xgl_boolean skip;
    if(!point_data || !pgon_class) { //if point_data or pgon_class is null, signal error
	//TODO: add error processing here
	fprintf(stderr,"XgliUtClassifyMsp; null arguments\n");
	return -1; //quit
    }
    Xgl_pt_list* start_pt_lists = point_data->pt_lists; //save start of point lists
    for(int i = 0; i < point_data->num_pt_lists;i++,
	point_data->pt_lists++,	pgon_class++) { //for each pt list
	skip = FALSE; //continue processing polygon
        switch (point_data->pt_lists->num_pts) {
            case 0:
            case 1:
            case 2:
                *pgon_class = XGL_PGON_DEGENERATE;
		skip = TRUE; //done processing this polygon
		break;
            case 3:
                *pgon_class =  XGL_PGON_SIDES_ARE_3 | XGL_PGON_TRISTAR |
                                 XGL_PGON_CONV_ONEBOUND;
		skip = TRUE; //done processing this polygon
		break;
            case 4:
                *pgon_class = XGL_PGON_SIDES_ARE_4;
                // TODO: Have a faster classification routine for 4 sides?
                break;
            default:
                // Heuristic trivial reject: could be made device dependent
                if (point_data->pt_lists->num_pts > THRESHOLD) {
                    *pgon_class = XGL_PGON_COMPLEX;
		    skip = TRUE; //done processing this polygon
		} else {
		    *pgon_class = XGL_PGON_SIDES_UNSPECIFIED;
		}
                break;
	    }
	if(skip) continue; //done processing this polygon

        if ((point_data->pt_type & XGL_D_3) == XGL_D_3) {
	    if(!facets) {
		//TODO: add error processing
		fprintf(stderr,"XgliUtClassifyMsp(): received null facet list for 3d data\n");
		return -1;
	    }
            *pgon_class |= XgliUtClassifyPgonF3d(point_data, facets++);
        } else { // 2D
            if ((point_data->pt_type & (XGL_FLT|XGL_DBL)) == XGL_INT)
                *pgon_class |= XgliUtClassifyPgonI2d(point_data);
            else
                *pgon_class |= XgliUtClassifyPgonF2d(point_data);
	}
    }
    point_data->pt_lists = start_pt_lists; //restore point list pointer
    return 0; //successful completion
}


//
// 2D Classification Routines
//

/*
 *----------------------------------------------------------------------
 *
 * XgliUtClassifyPgonI2d
 *
 *      This function classifies a 2D integer polygon that has at
 *      least four vertices but less than THRESHOLD vertices.
 *
 * Parameters:
 *      api_data    - pointer to the polygon's Xgli_api_data (from PrimData)
 *
 * Return Value:
 *      Xgli_polygon_class - the classification of the polygon.
 *
 *----------------------------------------------------------------------
 */
static
Xgli_polygon_class XgliUtClassifyPgonI2d(Xgli_api_point_data* point_data)
{
    float            cross_ref;
    Xgl_pt_i2d*      first;
    Xgl_pt_i2d*      next;
    Xgl_pt_i2d*      last;
    Xgl_pt_i2d       v1, v2;
    Xgl_usgn32       point_size;

    point_size = point_data->pt_size;

    //
    // Compare "virtual z component" of cross products of
    //     vector (0)-(i-2) and vector (0)-(i-1)
    //     and
    //     vector (0)-(i-1) and vector (0)-(i),
    //   
    // If they are of the same sign (same direction)
    //     continue to the next vector
    // else
    //     not a "triangle-star"able polygon
    //
    
    first = (Xgl_pt_i2d*)(point_data->pt_lists->pts.i2d +
				point_data->geom_offset);
    next  = (Xgl_pt_i2d*)((char*)first + point_size);
    last  = (Xgl_pt_i2d*)((char*)first + point_size * 
        point_data->pt_lists->num_pts);

    // Find 1st non-null vector
    for (; next != last;
        next = (Xgl_pt_i2d*) ((char*) next + point_size)) {
        if (next->x != first->x || next->y != first->y) {
            v1.x = (float) (next->x - first->x);
            v1.y = (float) (next->y - first->y);
            break;
        }
    }

    if (next == last)
        return XGL_PGON_DEGENERATE;

    // Find 1st non-null cross product of 2 successive vectors
    for (next = (Xgl_pt_i2d *) ((char *) next + point_size);
         next != last;
         next = (Xgl_pt_i2d *) ((char *) next + point_size)) {

        v2.x = (float) (next->x - first->x);
        v2.y = (float) (next->y - first->y);
        cross_ref = v1.x * v2.y - v1.y * v2.x;
        v1 = v2;
        if (cross_ref != 0)
        break;
    }

    if (next == last)
        return XGL_PGON_DEGENERATE;

    // Verify that the polygon is starable
    for (next = (Xgl_pt_i2d *) ((char *) next + point_size);
     next != last;
     next = (Xgl_pt_i2d *) ((char *) next + point_size)) {

        v2.y = (float) (next->y - first->y);
        v2.x = (float) (next->x - first->x);
        if ( (v1.x * v2.y - v1.y * v2.x) * cross_ref < 0)
            return XGL_PGON_COMPLEX;
        v1 = v2;
    }

    return XGL_PGON_TRISTAR;
}

/*
 *----------------------------------------------------------------------
 *
 * XgliUtClassifyPgonF2d
 *
 *      This function classifies a 2D float polygon that has at
 *      least four vertices but less than THRESHOLD vertices.
 *
 * Parameters:
 *      api_data    - pointer to the polygon's Xgli_api_data (from PrimData)
 *
 * Return Value:
 *      Xgli_polygon_class - the classification of the polygon.
 *
 *----------------------------------------------------------------------
 */
static
Xgli_polygon_class XgliUtClassifyPgonF2d(Xgli_api_point_data* point_data)
{
    float            cross_ref;
    Xgl_pt_f2d*      first;
    Xgl_pt_f2d*      next;
    Xgl_pt_f2d*      last;
    Xgl_pt_f2d       v1, v2;
    Xgl_usgn32       point_size;

    point_size = point_data->pt_size;

    //
    // Compare "virtual z component" of cross products of
    //     vector (0)-(i-2) and vector (0)-(i-1)
    //     and
    //     vector (0)-(i-1) and vector (0)-(i),
    //   
    // If they are of the same sign (same direction)
    //     continue to the next vector
    // else
    //     not a "triangle-star"able polygon
    //

    first = (Xgl_pt_f2d*)(point_data->pt_lists->pts.f2d +
				point_data->geom_offset);
    next  = (Xgl_pt_f2d*)((char*)first + point_size);
    last  = (Xgl_pt_f2d*)((char*)first + point_size * 
        point_data->pt_lists->num_pts);

    // Find 1st non-null vector
    for (; next != last;
        next = (Xgl_pt_f2d*) ((char*) next + point_size)) {
        if (next->x != first->x || next->y != first->y) {
            v1.x = next->x - first->x;
            v1.y = next->y - first->y;
            break;
        }
    }

    if (next == last)
        return XGL_PGON_DEGENERATE;

    // Find 1st non-null cross product of 2 successive vectors
    for (next = (Xgl_pt_f2d *) ((char *) next + point_size);
         next != last;
         next = (Xgl_pt_f2d *) ((char *) next + point_size)) {

        v2.x = (float) (next->x - first->x);
        v2.y = (float) (next->y - first->y);
        cross_ref = v1.x * v2.y - v1.y * v2.x;
        v1 = v2;
        if (cross_ref != 0)
        break;
    }

    if (next == last)
        return XGL_PGON_DEGENERATE;

    // Verify that the polygon is starable
    for (next = (Xgl_pt_f2d *) ((char *) next + point_size);
         next != last;
         next = (Xgl_pt_f2d *) ((char *) next + point_size)) {

        v2.y = next->y - first->y;
        v2.x = next->x - first->x;
        if ( (v1.x * v2.y - v1.y * v2.x) * cross_ref < 0)
            return XGL_PGON_COMPLEX;
        v1 = v2;
    }

    return XGL_PGON_TRISTAR;
}

//
// 3D Classification Routines
//

// Projection Planes
#define XY_PROJECT (int) 0
#define YZ_PROJECT (int) 1
#define ZX_PROJECT (int) 2

/*
 *----------------------------------------------------------------------
 *
 * XgliUtClassifyPgonF3d
 *
 *      This function classifies a 3D float polygon that has at
 *      least four vertices but less than THRESHOLD vertices.
 *
 * Parameters:
 *      api_data    - pointer to the polygon's Xgli_api_data (from PrimData)
 *      pgon_normal - pointer to the polygon's facet normal
 *
 * Return Value:
 *      Xgli_polygon_class - the classification of the polygon.
 *
 *----------------------------------------------------------------------
 */
static
Xgli_polygon_class XgliUtClassifyPgonF3d(Xgli_api_point_data* point_data,
                                       Xgl_pt_f3d*    pgon_normal)
{
    int         projection_plane;
    float       cross_ref;
    Xgl_pt_f3d* first;
    Xgl_pt_f3d* next;
    Xgl_pt_f3d* last;
    Xgl_pt_f3d  v1, v2;
    Xgl_usgn32  point_size;

	point_size = point_data->pt_size;

    // Choose the closest projection plane
    if (fabs(pgon_normal->x) >= fabs(pgon_normal->y)) {
        if (fabs(pgon_normal->x) >= fabs(pgon_normal->z))
            projection_plane = YZ_PROJECT;
        else
            projection_plane = XY_PROJECT;
    }
    else {
        if (fabs(pgon_normal->y) >= fabs(pgon_normal->z))
            projection_plane = ZX_PROJECT;
        else
            projection_plane = XY_PROJECT;
    }

    // Compare the cross products of
    //      vector (0) - (i - 2) and vector (0) - (i - 1)
    //      and
    //      vector (0) - (i - 1) and vector (0) - (i),
    // according to the projection type.
    //
    // If they are the same sign (same direction)
    //      continue to the next vector
    // else
    //      not a "triangle-star"able polygon

    first = (Xgl_pt_f3d*)(point_data->pt_lists->pts.f3d +
				point_data->geom_offset);
    next  = (Xgl_pt_f3d*)((char*)first + point_size);
    last  = (Xgl_pt_f3d*)((char*)first + point_size *
        point_data->pt_lists->num_pts);

    switch (projection_plane) {

        case YZ_PROJECT:

            // Find 1st non-null vector
            for (; next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {
                if (next->y != first->y || next->z != first->z) {
                    v1.y = next->y - first->y;
                    v1.z = next->z - first->z;
                    break;
                }
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Find 1st non-null cross product of 2 successive vectors
            for (next = (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.y = next->y - first->y;
                v2.z = next->z - first->z;
                cross_ref = v1.y * v2.z - v1.z * v2.y;
                v1 = v2;
                if (cross_ref != 0)
                    break;
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Verify that the polygon is starable
            for (next =
                (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next =
                (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.y = next->y - first->y;
                v2.z = next->z - first->z;
                if ((v1.y * v2.z - v1.z * v2.y) * cross_ref < 0)
                    return XGL_PGON_COMPLEX;
                v1 = v2;
            }

            return XGL_PGON_TRISTAR;

        case ZX_PROJECT:

            // Find 1st non-null vector
            for (; next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {
                if (next->x != first->x || next->z != first->z) {
                    v1.x = next->x - first->x;
                    v1.z = next->z - first->z;
                    break;
                }
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Find 1st non-null cross product of 2 successive vectors
            for (next = (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.x = next->x - first->x;
                v2.z = next->z - first->z;
                cross_ref = v1.z * v2.x - v1.x * v2.z;
                v1 = v2;
                if (cross_ref != 0)
                    break;
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Verify that the polygon is starable
            for (next =
                (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next =
                (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.x = next->x - first->x;
                v2.z = next->z - first->z;
                if ((v1.z * v2.x - v1.x * v2.z) * cross_ref < 0)
                    return XGL_PGON_COMPLEX;
                v1 = v2;
            }

            return XGL_PGON_TRISTAR;

        case XY_PROJECT:

            // Find 1st non-null vector
            for (; next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {
                if (next->x != first->x || next->y != first->y) {
                    v1.x = next->x - first->x;
                    v1.y = next->y - first->y;
                    break;
                }
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Find 1st non-null cross product of 2 successive vectors
            for (next = (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next = (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.x = next->x - first->x;
                v2.y = next->y - first->y;
                cross_ref = v1.x * v2.y - v1.y * v2.x;
                v1 = v2;
                if (cross_ref != 0)
                    break;
            }

            if (next == last)
                return XGL_PGON_DEGENERATE;

            // Verify that the polygon is starable
            for (next =
                (Xgl_pt_f3d*) ((char*) next + point_size);
                next != last;
                next =
                (Xgl_pt_f3d*) ((char*) next + point_size)) {

                v2.y = next->y - first->y;
                v2.x = next->x - first->x;
                if ((v1.x * v2.y - v1.y * v2.x) * cross_ref < 0)
                    return XGL_PGON_COMPLEX;
                v1 = v2;
            }

            return XGL_PGON_TRISTAR;
    } // switch

    return XGL_POLYGON_COMPLEX;
}

