#ident "@(#)mpg.c	1.8 91/07/07 LIBSHAPES/DI SMI"  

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



/* This code manipulates data within a raster object's MPG structure. */

#include "di/mpg.h"
#include <stdio.h>


/* Insert specified planegroup into a MPG "mpg_info" structure */

mpg_insert_planegroup(pg_info, planegroup, pg_type, phys_planes, pg_op, arg)
    struct mpg_info *pg_info;	
    int planegroup;	/* the planegroup that we are operating on */
    enum mpg_plane_types pg_type;	/* its type */
    int phys_planes;	/* If virtual what planes it covers(bit encoded) */
    int pg_op;		/* The operation to prepare our plane (FILL, NOP) */
    int arg;		/* What value to use for above */
{
    struct mpg_planesnode *new_pgnode;
    extern struct mpg_planesnode *mpg_alloc();

#ifdef DEBUG
    switch (pg_type) {
	case MPG_DRAWABLE:
	case MPG_CLIPPING:
	case MPG_ENABLE:
	case MPG_COMPOSITE:
	case MPG_UNKNOWN:
		break;
	default:
	    fprintf(stderr, "mpg_insert_planegroup: invalid type.\n");
	    return(-1);
    }
    if (planegroup > 31 && !phys_planes) {
	fprintf(stderr, "mpg_insert_planegroup: invalid planegroup\n");
	    return(-1);
    }
#endif DEBUG

    if (!(new_pgnode = mpg_alloc())) {
	return(-1);	/* OOM OK */
    }
    new_pgnode->mpg_pg = planegroup;
    new_pgnode->mpg_pgtype = pg_type;
    new_pgnode->mpg_op = pg_op;
    new_pgnode->mpg_args[0] = arg;
    if (phys_planes == 0) {
	/* caller doesn't have to encode bit planes if pg is simple */
	phys_planes = MPG_BIT_ENCODED(planegroup);
    }
    new_pgnode->mpg_phys_planes = phys_planes;
    switch (pg_type) {
	case MPG_DRAWABLE:
	    pg_info->mpg_drawing_planegroup = planegroup;	    
	    pg_info->mpg_drawing_planes |= phys_planes;
	    /* drop through */
	case MPG_CLIPPING:
	    pg_info->mpg_clipping_planes |= phys_planes;
	    /* drop through */
	case MPG_ENABLE:
	    pg_info->mpg_all_planes |= phys_planes;
	    break;
	default:
	    break;
    }
    /* now insert node into list */
    new_pgnode->mpg_next = pg_info->mpg_list;
    pg_info->mpg_list = new_pgnode;
    return(0);
}


/* Delete specified planegroup from a MPG "mpg_info" structure */

mpg_delete_planegroup(pg_info, planegroup, phys_planes)
    struct mpg_info *pg_info;	
    unsigned int planegroup;
    unsigned int phys_planes;
{
    struct mpg_planesnode *prev_plane, *current_plane;

#ifdef DEBUG
    if (planegroup > 31 && !phys_planes) {
	fprintf(stderr, 
		"mpg_delete_planegroup: invalid planegroup, %d\n", planegroup);
	return(-1);
    }
#endif DEBUG

    if (phys_planes == 0) {
	/* caller doesn't have to encode bit planes if pg is simple */
	phys_planes = MPG_BIT_ENCODED(planegroup);
    }

    pg_info->mpg_drawing_planes &= ~phys_planes;
    pg_info->mpg_clipping_planes &= ~phys_planes;
    pg_info->mpg_all_planes &= ~phys_planes;

    /* now delete node from list */

    current_plane = pg_info->mpg_list;
    prev_plane = NULL;

    while (current_plane) {
	if (current_plane->mpg_phys_planes == phys_planes) {

	    if (prev_plane)
	        prev_plane->mpg_next = current_plane->mpg_next;
	    else
		pg_info->mpg_list = current_plane->mpg_next;

    	    free(current_plane);
	    return(0);
	}
	prev_plane = current_plane;
	current_plane = current_plane->mpg_next;
    }

#ifdef DEBUG
    fprintf(stderr, "mpg_delete_planegroup: plane %d not found\n", planegroup);
#endif

    return(-1);
}


/* return a copy of the supplied mpg_info structure */

struct mpg_info*
mpg_info_copy(info)
	struct mpg_info *info;
{
	extern struct mpg_planesnode *mpg_alloc();
	struct mpg_info *copy;
	struct mpg_planesnode  *orig_node, *new_node, *prev_node;


	/* copy the main structure */

#ifndef	ADD_OOM_CHECKS
	copy = (struct mpg_info*) malloc(sizeof(struct mpg_info));
#else
	if (!(copy = (struct mpg_info*) malloc(sizeof(struct mpg_info))))
	  return(NULL);
#endif	ADD_OOM_CHECKS
	*copy = *info;


	/* Now copy the links */

	orig_node = info->mpg_list; 
	prev_node = NULL;

	while (orig_node) {
#ifndef	ADD_OOM_CHECKS
	    new_node = mpg_alloc(); 
#else
	    if (!(new_node = mpg_alloc())) return(NULL);
#endif	ADD_OOM_CHECKS
	    *new_node = *orig_node;

	    if (!prev_node)
		copy->mpg_list = new_node;
	    else
	        prev_node->mpg_next = new_node;
		
	    orig_node = orig_node->mpg_next;
	    prev_node = new_node;
	}

	return(copy);
}


/* free the supplied mpg_info structure */

void
mpg_info_free(info)
	struct mpg_info *info;
{
	struct mpg_planesnode  *cur_node, *prev_node;


	/* Free the linked plane nodes */

	cur_node = info->mpg_list; 

	while (cur_node) {
	    prev_node = cur_node;
	    cur_node = prev_node->mpg_next;
	    free(prev_node);
	}


	/* Free the main structure */

	free(info);
}


struct mpg_planesnode
*mpg_alloc()
{
    return (struct mpg_planesnode *)malloc(sizeof(struct mpg_planesnode));
    /* OOM OK - Returns NULL from malloc */
}


struct mpg_planesnode
*mpg_next_planegroup(physplanes, current_plane)
    int *physplanes;
    struct mpg_planesnode *current_plane;
{
    if (!current_plane) return (current_plane);
    /* look for a planegroup that covers a subset of the planegroups */
    while (current_plane &&
	    !MPG_SUBSET(current_plane->mpg_phys_planes, *physplanes)) {
	current_plane = current_plane->mpg_next;
    }
    if (current_plane) {
	/* found some planes that intersect */
	/* subtract them out */
	*physplanes &= ~current_plane->mpg_phys_planes;
    }
    return(current_plane);
}
