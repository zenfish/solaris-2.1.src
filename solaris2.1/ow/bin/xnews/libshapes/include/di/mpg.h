#ident "@(#)mpg.h	1.5 92/02/26 LIBSHAPES/INCLUDE/DI SMI"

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


#define MPG_MAX_ARGS	4   /* Maximum number of arguments per PG per list */

/*  Note: Since planegroups are bit encoded MPG_MAX_PLANEGROUPS 
 *  cannot be changed arbitrarily
 */
typedef unsigned int MPG_PLANEGROUPS;
#define MPG_MAX_PLANEGROUPS 32 /* Maximum number of planegroups per device */
#define MPG_BIT_ENCODED(i) ( 1 << (i) )
#define MPG_SUBSET(a,b) ((a)==((a)&(b)))
#define MPG_INTERSECT(a,b) ((a)&(b))
#define MPG_SUBTRACT(a,b) ((a)&(~(b)))
/* a planegroup can either be a distinct physical planegroup or a virtual
 * planegroup. A distinct physical planegroup is a group of planes that
 * can be accessed without effecting other distinct physical planegroups.
 * a Virtual planegroup is accessed like a physical planegroup, but may
 * have a "side-effect" of writing values into other planegroups.
 */
struct mpg_info
{
    MPG_PLANEGROUPS mpg_all_planes;	    /* all the planes that are used */
					    /* by this type of window */
    MPG_PLANEGROUPS mpg_drawing_planes;	    /* Above and any other */
					    /* "drawable" planes (Z, etc) */
    MPG_PLANEGROUPS mpg_clipping_planes;    /* Above and any planes that need */
					    /* to be set for clipping */
    MPG_PLANEGROUPS mpg_drawing_planegroup; /* The current planegroup for */
					    /* drawing */
    struct mpg_planesnode *mpg_list;	    /* list of all planegroups and */
					    /* how they need to be prepared */
};

enum mpg_plane_types {
    MPG_UNKNOWN=0,
    MPG_DRAWABLE,	/* Plane group drawable (first is the real one) */
    MPG_CLIPPING,	/* Plane group controls clipping on drawable */
    MPG_ENABLE,		/* Plane group is an enable plane */
    MPG_COMPOSITE	/* Composite plane group */
};

enum mpg_ops {
    MPG_NOP=0,
    MPG_FILL,	/* Fill with contant value: used for both move and repair */
    MPG_FILL_WID /* Fill with the wid value: used for both move and repair */
};

/* Each type of window has a list of planegroups that it need to repair/move
 * It is reqired that the device specify each individual planegroup and
 * it's repair planegroup. In addition, if there are "composite" planegroups
 * they can be used to repair multiple planegroups simultaneously
 */

/* List that can be keyed off of "physyical planegroups" */

struct mpg_planesnode
{
    int	   mpg_phys_planes;		/* the list of actual planegroups we */
					/* are operating on */
    enum mpg_plane_types mpg_pgtype;	/* type of planegroup */
    enum   mpg_ops mpg_op;		/* The operation we use to */
					/*  repair/move */
    MPG_PLANEGROUPS   mpg_pg;		/* The (virtual) planegroup to */
					/* operate upon */
    int	   mpg_args[MPG_MAX_ARGS];	/* Optional arguments */
    struct mpg_planesnode *mpg_next;
};

enum mpg_prep_type {
    MPG_PREP_ALL=0,		/* Prepare area for both clip and visible */
    MPG_PREP_VIS_ONLY,  /* Prepare for visibility only */
    MPG_PREP_CLIP_ONLY  /* Prepare for clippping only */
};


