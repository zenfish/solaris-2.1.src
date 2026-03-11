/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PLMANAGER_H
#define _XGLI_PLMANAGER_H

#pragma ident	"@(#)PlManager.h	1.6	92/10/23 SMI"	/* SOURCE	*/



/*
 * Routines for managing a point list. A PLM is a structure which will manage
 * a list of point lists and the number of points in a point list.
 */


#include <stdio.h>
#include "xgl/xgl.h"

class XglPlManager {
  private:
    Xgl_pt_list_list	pll;		/* point_list list */
    Xgl_usgn32	    *alloced_pts_in_pl;	/* array of # of allocaed pts 
					 * per point_list */
    Xgl_usgn32	    num_alloced_pls;	/* number of alloced point lists */
    Xgl_pt_type	    pt_type;		/* type of points */
    Xgl_usgn32	    size_of_pt;		/* size of a point of type pt_type */
    Xgl_bbox	    bbox;		/* bounding box for whole pll */
    Xgl_bbox	    *pl_bboxes;		/* array of bboxes for each pl */

  public:
    XglPlManager();
    ~XglPlManager();
    
    void		free_lists();
    void		reset(Xgl_pt_type 	new_pt_type);	    /* new point type */
    
    /* asks plm to allocate N point lists; returns 1 if OK; else 0*/
    Xgl_usgn32		need_n_pt_lists(Xgl_usgn32  n_pt_lists
					);

    /* Asks plm for N points in the given point list; returns 1 if OK, else 0 */
    Xgl_usgn32 		need_n_pts(Xgl_usgn32  pt_list,	    /* index of point list
							     * for the new points
							     */
				   Xgl_usgn32  n_pts	    /* number of points to allocate */
				   );

    Xgl_pt_list*	get_nth_pl(Xgl_usgn32 pt_list);


    Xgl_bbox*		get_nth_bbox(Xgl_usgn32 pt_list);


    Xgl_bbox*		get_pll_bbox();


    Xgl_pt_list_list*	get_pll();



    /* copies the given list of point lists into a PLM; returns 1 if OK, else 0 */
    Xgl_usgn32		copy_pt_lists(Xgl_bbox   *bbox,	    /* bbox for all point lists */
				      Xgl_usgn32  n_pt_lists,	    /* number of point lists  */
				      Xgl_pt_list *pt_lists	    /* pointer to point lists */
				      );

    /* sets the PLM to use (point to) the give point lists; 
     * freeing the PLM will free the data;
     * returns 1 if OK, else 0 
     */
    Xgl_usgn32		use_pt_lists(Xgl_bbox   *bbox,	    /* bbox for all point lists */
				     Xgl_usgn32  n_pt_lists,	    /* number of point lists  */
				     Xgl_pt_list *pt_lists	    /* pointer to point lists */
    );

	

    Xgl_usgn32		append_pt_lists(Xgl_pt_list    *pt_lists,
					Xgl_usgn32      n_pt_lists,
					Xgl_boolean     restart	
					);   

    /*append and *reorder* (rotate around) the pt_lists*/
    Xgl_usgn32 	       append_pt_lists_offset(Xgl_pt_list	*pt_lists,
					      Xgl_usgn32      n_pt_lists,
					      Xgl_usgn32      offset,
					      Xgl_boolean     restart
					      );

    
};


typedef void*	Xgli_plm;
 


//******************************************************
//
//    function prototypes for routines in PlManager.cc
//
//
//******************************************************

extern Xgl_usgn32
xgl_util_compute_size_of_pt(
     Xgl_pt_type	    pt_type
);


/* Allocates a plm structure for the given point type */
inline Xgli_plm xgli_util_pl_mgr_init(Xgl_pt_type pt_type)
{
    XglPlManager* plm = new XglPlManager();
    plm->reset(pt_type);
    return (Xgli_plm) plm;
}

/* Frees the plm structure and all of its point lists */
inline	void
    xgli_util_pl_mgr_free(Xgli_plm     plm)
{    delete (XglPlManager*)plm; }
    
inline void xgli_util_pl_mgr_free_lists(Xgli_plm	    plm)
{ ((XglPlManager*)plm)->free_lists(); }



/* Resets a plm to the give point type */
inline	void
    xgli_util_pl_mgr_reset(
	Xgli_plm    plm,	    /* plm to reset */
 	Xgl_pt_type new_pt_type	    /* new point type */
    )
{ ((XglPlManager*)plm)->reset(new_pt_type); }

/* asks plm to allocate N point lists; returns 1 if OK; else 0*/
inline	Xgl_usgn32
    xgli_util_pl_mgr_need_n_pt_lists(
 	Xgli_plm    plm,	  
	Xgl_usgn32  n_pt_lists	    /* number of point lists to allocate */
    )
{ return ((XglPlManager*)plm)->need_n_pt_lists(n_pt_lists); }

/* Asks plm for N points in the given point list; returns 1 if OK, else 0 */
inline	Xgl_usgn32
    xgli_util_pl_mgr_need_n_pts(
	Xgli_plm    plm,	  
	Xgl_usgn32  pt_list,	    /* index of point list for the new points*/
	Xgl_usgn32  n_pts	    /* number of points to allocate */
    )
{ return ((XglPlManager*)plm)->need_n_pts(pt_list, n_pts); }

inline Xgl_pt_list *
xgli_util_pl_mgr_nth_pl(Xgli_plm plm, Xgl_usgn32 pt_list)
{ return  ((XglPlManager*)plm)->get_nth_pl(pt_list); }


inline Xgl_bbox *
xgli_util_pl_mgr_nth_bbox(Xgli_plm plm, Xgl_usgn32 pt_list)
{ return ((XglPlManager*)plm)->get_nth_bbox(pt_list); }


inline Xgl_bbox *
xgli_util_pl_mgr_pll_bbox(Xgli_plm	    plm)
{ return ((XglPlManager*)plm)->get_pll_bbox(); }


inline Xgl_pt_list_list *
xgli_util_pl_mgr_pll(Xgli_plm	    plm)
{ return ((XglPlManager*)plm)->get_pll(); }



/* copies the given list of point lists into a PLM; returns 1 if OK, else 0 */
inline	Xgl_usgn32
    xgli_util_pl_mgr_copy_pt_lists(
	Xgli_plm    plm,	  
	Xgl_bbox   *bbox,	    /* bbox for all point lists */
	Xgl_usgn32  n_pt_lists,	    /* number of point lists  */
	Xgl_pt_list *pt_lists	    /* pointer to point lists */
    )
{ return ((XglPlManager*)plm)->copy_pt_lists(bbox, n_pt_lists, pt_lists); }

/* sets the PLM to use (point to) the give point lists; 
 * freeing the PLM will free the data;
 * returns 1 if OK, else 0 
 */
inline	Xgl_usgn32
    xgli_util_pl_mgr_use_pt_lists(
	Xgli_plm    plm,	  
	Xgl_bbox   *bbox,	    /* bbox for all point lists */
	Xgl_usgn32  n_pt_lists,	    /* number of point lists  */
	Xgl_pt_list *pt_lists	    /* pointer to point lists */
    )
{ return ((XglPlManager*)plm)->use_pt_lists(bbox, n_pt_lists, pt_lists); }

	

inline Xgl_usgn32
xgli_util_pl_mgr_append_pt_lists(
     Xgli_plm    plm,
     Xgl_pt_list    *pt_lists,
     Xgl_usgn32      n_pt_lists,
     Xgl_boolean     restart
)   
{ return ((XglPlManager*)plm)->append_pt_lists(pt_lists, n_pt_lists, restart); }

/*append and *reorder* (rotate around) the pt_lists*/
inline Xgl_usgn32
xgli_util_pl_mgr_append_pt_lists_offset(
     Xgli_plm        plm,
     Xgl_pt_list    *pt_lists,
     Xgl_usgn32      n_pt_lists,
     Xgl_usgn32      offset,
     Xgl_boolean     restart
)
{ return ((XglPlManager*)plm)->append_pt_lists_offset(pt_lists, n_pt_lists, offset, restart); }








#endif  /* _XGLI_PLMANAGER_H */
