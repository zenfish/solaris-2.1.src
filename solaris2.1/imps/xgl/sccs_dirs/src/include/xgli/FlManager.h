/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_FLMANAGER_H
#define _XGLI_FLMANAGER_H

#pragma ident	"@(#)FlManager.h	1.2	92/10/23 SMI"	/* SOURCE	*/

/*	From XGL2.0 : @(#)ut.h 1.9 91/08/12 SMI	*/


#include <stdio.h>
#include "xgl/xgl.h"

class XglFlManager  {
  private:
    Xgl_facet_list_list	fll;		/* facet_list list */
    Xgl_usgn32	    *alloced_facets_in_fl; /* array of # of allocaed facets 
					 * per facet_list */
    Xgl_usgn32	    num_alloced_fls;	/* number of alloced facet lists */
    Xgl_facet_type  facet_type;		/* type of facets */
    Xgl_usgn32	    size_of_facet;	/* size of facet of type facet_type */

  public:
    XglFlManager();
    ~XglFlManager();

    void	free_lists();
    
    /* Resets a flm to the give facet type */
    void    	reset(Xgl_facet_type new_facet_type);

    /* asks flm to allocate N facet lists; returns 1 if OK; else 0*/
    Xgl_usgn32	need_n_facet_lists(Xgl_usgn32 );

    /* Asks flm for N facets in the given facet list;returns 1 if OK, else 0 */
    Xgl_usgn32	need_n_facets(Xgl_usgn32  fl,	/* index of facet
						   list for the new facets */
			      Xgl_usgn32  n_face   /* number of facets to
						      allocate */
			      );

    /* copies the given list of facet lists into a FLM;
       returns 1 if OK, else 0 */
    Xgl_usgn32	copy_facet_lists(
				 Xgl_usgn32  n_facet_lists, /* number of
							       facet lists  */
				 Xgl_facet_list *facet_lists  /* facet lists */
				 );

    /* sets the FLM to use (facet to) the give facet lists; 
     * freeing the FLM will free the data;
     * returns 1 if OK, else 0 
     */
    Xgl_usgn32	use_facet_lists(
				Xgl_usgn32  n_facet_lists, /* number of
							      facet lists  */
				Xgl_facet_list *facet_lists/* faceter to
							      facet lists */
				);

	
    /* Returns a pointer to the Nth facet list */
    Xgl_facet_list*	get_nth_fl(
				   Xgl_usgn32 fli  /* index of facet
						      list to return */
				   );

    /* Returns the facet list list */
    Xgl_facet_list_list*	get_fll();
    Xgl_usgn32			append_facet_to_list(Xgl_usgn32       n_facets,
						     Xgl_facet_list  *facet);
    Xgl_usgn32			duplicate_facet_to_list(Xgl_usgn32 n_facets,
							Xgl_facet  *facet,
							Xgl_facet_type
							        facet_type);
    
};

extern Xgl_usgn32  xgli_util_compute_size_of_facet(Xgl_facet_type);

typedef void* Xgli_flm;
#ifdef IS_THIS_REALLY_NEEDED

/* Allocates a flm structure for the given facet type */
inline	Xgli_flm
    xgli_util_fl_mgr_init(
 	Xgl_facet_type facet_type	    /* facet type of the flm */
    )
{
    XglFlManger* flm = new XglFlManager(facet_type);
    return (void*)flm;
}

/* Frees the flm structure and all of its facet lists */
inline	void
    xgli_util_fl_mgr_free(
	Xgli_flm     flm	    /* flm to free */
    )
{    delete (XglFlManger*)flm; }

/* Resets a flm to the give facet type */
inline	void
    xgli_util_fl_mgr_reset(
	Xgli_flm    flm,	    /* flm to reset */
 	Xgl_facet_type new_facet_type	    /* new facet type */
    );

/* asks flm to allocate N facet lists; returns 1 if OK; else 0*/
inline	Xgl_usgn32
    xgli_util_fl_mgr_need_n_facet_lists(
 	Xgli_flm    flm,	    /* flm */
	Xgl_usgn32  n_facet_lists	    /* number of facet lists to allocate */
    );

/* Asks flm for N facets in the given facet list; returns 1 if OK, else 0 */
inline	Xgl_usgn32
    xgli_util_fl_mgr_need_n_facets(
	Xgli_flm    flm,	    /* flm */
	Xgl_usgn32  facet_list,	    /* index of facet list for the new facets */
	Xgl_usgn32  n_facets	    /* number of facets to allocate */
    );

/* copies the given list of facet lists into a PLM; returns 1 if OK, else 0 */
inline	Xgl_usgn32
    xgli_util_fl_mgr_copy_facet_lists(
	Xgli_flm    flm,	    /* flm */
	Xgl_usgn32  n_facet_lists,	    /* number of facet lists  */
	Xgl_facet_list *facet_lists	    /* faceter to facet lists */
    );

/* sets the PLM to use (facet to) the give facet lists; 
 * freeing the PLM will free the data;
 * returns 1 if OK, else 0 
 */
inline	Xgl_usgn32
    xgli_util_fl_mgr_use_facet_lists(
	Xgli_flm    flm,	    /* flm */
	Xgl_usgn32  n_facet_lists,	    /* number of facet lists  */
	Xgl_facet_list *facet_lists	    /* faceter to facet lists */
    );

	
/* Returns a pointer to the Nth facet list */
inline	Xgl_facet_list * 
    xgli_util_fl_mgr_nth_fl(
    Xgli_flm	    flm,	    /* flm */
    Xgl_usgn32	    facet_list	    /* index of facet list to return */
    );

/* Returns the facet list list */
inline	Xgl_facet_list_list * 
    xgli_util_fl_mgr_fll(
    Xgli_flm	    flm	    /* flm */
    );
#endif /* IS_THIS_REALLY_NEEDED */
    

#endif  /* _XGLI_FLMANAGER_H */
