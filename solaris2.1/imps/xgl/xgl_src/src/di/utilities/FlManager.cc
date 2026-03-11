/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)FlManager.cc	1.2	92/10/23 SMI"	/* SOURCE	*/


/*
 * From Xgl 2.0 :Copyright (c) 1990 by Sun Microsystems, Inc.
 */


#include "xgli/FlManager.h"
#include "xgli/utils.h"

// TODO need includes for malloc

// for memcpy call below 
#include <memory.h>

#ifdef _SOLARIS1
extern "C" char * realloc(char *, unsigned int); 
#else
#include <stdlib.h> 
#endif

 
/*
 * Utilities for managing a list of facet lists; see ut_pl.c for more details.
 */
 






XglFlManager::XglFlManager()
{
    fll.facet_lists = NULL;
    fll.num_facet_lists = 0;
    alloced_facets_in_fl = NULL;
    num_alloced_fls = 0;
    facet_type = XGL_FACET_COLOR;
    size_of_facet = xgli_util_compute_size_of_facet(facet_type);
}

Xgl_usgn32
xgli_util_compute_size_of_facet(Xgl_facet_type	    facet_type)
{
    switch (facet_type) {
    case XGL_FACET_NONE:
	return (0);
    case XGL_FACET_COLOR:
	return (sizeof(Xgl_color_facet));
    case XGL_FACET_NORMAL:
	return (sizeof(Xgl_normal_facet));
    case XGL_FACET_COLOR_NORMAL:
	return (sizeof(Xgl_color_normal_facet));
    default:
	printf("flm: unknown facet type\n");
    }
}


void
XglFlManager::free_lists()
{
    register	int	i;

    for (i = 0; i < num_alloced_fls; i++) {
	if (alloced_facets_in_fl[i] > 0) {
	    XGLI_FREE(fll.facet_lists[i].facets.color_facets);
	}
    }
    if (num_alloced_fls > 0) {
	XGLI_FREE(fll.facet_lists);
	XGLI_FREE(alloced_facets_in_fl);
    }
    fll.facet_lists = NULL;
    fll.num_facet_lists = 0;
    alloced_facets_in_fl = NULL;
    num_alloced_fls = 0;
}


XglFlManager::~XglFlManager()
{
    free_lists();
}

void
XglFlManager::reset(Xgl_facet_type    new_facet_type)
{
    register	int	i;
    
    if (new_facet_type == facet_type) {
	for (i = 0; i < num_alloced_fls; i++) {
	    fll.facet_lists[i].num_facets = 0;
	}
    }
    else {
	if (num_alloced_fls > 0 ) {
	    for (i = 0; i < num_alloced_fls; i++) {
		XGLI_FREE(fll.facet_lists[i].facets.color_facets);
		alloced_facets_in_fl[i] = 0;
		fll.facet_lists[i].facet_type = new_facet_type;
		fll.facet_lists[i].num_facets = 0;
	    }
	}
	facet_type = new_facet_type;
	size_of_facet = xgli_util_compute_size_of_facet(facet_type);
    }
}


Xgl_usgn32
XglFlManager::need_n_facet_lists(Xgl_usgn32	    n_facet_lists)
{
    register	int	i;
    
    if (n_facet_lists > num_alloced_fls) {

	if (alloced_facets_in_fl)
	    (void)free((char *)alloced_facets_in_fl);
	alloced_facets_in_fl = (Xgl_usgn32 *) 
		malloc((unsigned)(sizeof(Xgl_usgn32) * n_facet_lists));
	if (alloced_facets_in_fl == NULL) {
	    // TODO error reprot
	    // xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}

	if (fll.facet_lists)
	    (void)free((char *)fll.facet_lists);
	fll.facet_lists = (Xgl_facet_list *)
	   	malloc((unsigned)(sizeof(Xgl_facet_list) * n_facet_lists));
	if (fll.facet_lists == NULL) {
	    // TODO error report
	    // xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}
	
	fll.num_facet_lists = n_facet_lists;
	num_alloced_fls = n_facet_lists;

        for (i = 0; i < n_facet_lists; i++) {
	    fll.facet_lists[i].num_facets = 0;
	    fll.facet_lists[i].facets.color_facets = NULL;
	    fll.facet_lists[i].facet_type = facet_type;
	    alloced_facets_in_fl[i] = 0;
	}
    }
    else
	fll.num_facet_lists = n_facet_lists;


    return(1);
}



Xgl_usgn32
XglFlManager::need_n_facets(Xgl_usgn32	    facet_list,
			    Xgl_usgn32	    n_facets
			    )
{
    register	Xgl_facet_list	*fl;
    
    if (alloced_facets_in_fl[facet_list] < n_facets) {
	fl = &(fll.facet_lists[facet_list]);

	if (fl->facets.color_facets)
	    (void)free((char *)fl->facets.color_facets);
	fl->facets.color_facets = (Xgl_color_facet *) 
					malloc((unsigned)
					       (n_facets * size_of_facet));
	if (fl->facets.color_facets == NULL) {
	    //TODO error report
	    // xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}
	alloced_facets_in_fl[facet_list] = n_facets;
    }

    fll.facet_lists[facet_list].num_facets = n_facets;
    
    return(1);
}

Xgl_facet_list *
XglFlManager::get_nth_fl(Xgl_usgn32	    facet_list)
{
    return (&(fll.facet_lists[facet_list]));
}


Xgl_facet_list_list*
XglFlManager::get_fll()
{
    return (&(fll));
}



Xgl_usgn32
XglFlManager::copy_facet_lists(Xgl_usgn32   	n_facet_lists,
			       Xgl_facet_list*	facet_lists)
{
    register	Xgl_facet_list	*dest_fl;
    register	Xgl_facet_list	*src_fl;
    register	int		i;
    register	Xgl_usgn32	status;
    
    if (n_facet_lists <= 0) {
	fll.num_facet_lists = 0;
	return (1);
    }

    /* reset facet type to that of in-coming data */
    reset(facet_lists[0].facet_type);
    
    status = need_n_facet_lists(n_facet_lists);
    if (status == 0)
	return(0);

	
    src_fl = facet_lists;
    for (i = 0; i < n_facet_lists; i++) {
	status = need_n_facets(i, src_fl->num_facets);
	if (status == 0)
	    return(0);
	dest_fl = get_nth_fl(i);
	(void) memcpy((char *)dest_fl->facets.color_facets, 
		      (char *)src_fl->facets.color_facets, 
		      (unsigned)(size_of_facet * src_fl->num_facets));
	dest_fl->num_facets = src_fl->num_facets;
	src_fl++;
    }
    return(1);
}




Xgl_usgn32
XglFlManager::duplicate_facet_to_list(Xgl_usgn32     n_facets,
				      Xgl_facet      *facet,
				      Xgl_facet_type  facet_type)
{
    register	Xgl_facet_list	*dest_fl;
    register	Xgl_usgn32	 status;
    register    int              i;
    register    char            *dest_facet;
    
    if (n_facets <= 0) {
	fll.num_facet_lists = 0;
	return (1);
    }
    else
      fll.num_facet_lists = 1;

    /* reset facet type to that of in-coming data */
    reset(facet_type);

    if (facet_type == XGL_FACET_NONE)
      return(1);
    
    status = need_n_facet_lists(1);
    if (status == 0)
	return(0);

    status = need_n_facets(0, n_facets);
    if (status == 0)
      return(0);
    dest_fl = get_nth_fl(0);

    dest_facet = (char *) dest_fl->facets.color_facets;

    for (i = 0; i < n_facets; i++)
      {
	(void) memcpy((char *)dest_facet,
		      (char *)&facet->color_facet, 
		      (unsigned)(size_of_facet));

	dest_facet += size_of_facet;
      }

    dest_fl->num_facets = n_facets;

    return(1);
}



Xgl_usgn32
XglFlManager::use_facet_lists(Xgl_usgn32	    n_facet_lists,
			      Xgl_facet_list	    *facet_lists)
{
    register	int		i;
    
    free_lists();

    fll.num_facet_lists = n_facet_lists;
    fll.facet_lists = facet_lists;

    num_alloced_fls = n_facet_lists;
    alloced_facets_in_fl = (Xgl_usgn32 *) 
	   malloc((unsigned)(sizeof(Xgl_usgn32) * n_facet_lists));
    if (alloced_facets_in_fl == NULL) {
	//TODO error report
	// xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	return (0);
    }
    
    for (i = 0; i < n_facet_lists; i++) {
	alloced_facets_in_fl[i] = facet_lists[i].num_facets;
    }

    facet_type = facet_lists[0].facet_type;
    
    return(1);
}
    



Xgl_usgn32
XglFlManager::append_facet_to_list(Xgl_usgn32       n_facets,
				   Xgl_facet_list  *facet)
{
  register   Xgl_usgn32           facet_num;
  register   Xgl_usgn32           facet_size = size_of_facet;
  register   Xgl_facet_list      *facet_list;

  if (num_alloced_fls != 1)
      need_n_facet_lists(1);

  facet_list = get_nth_fl (0);
  facet_num = facet_list->num_facets;

  if (!facet_num)
    {
      if (!need_n_facets(0, n_facets))
	return (0);
    }
  else
    {
      if (!(facet_list->facets.color_facets = (Xgl_color_facet *)
	  realloc ((char*)facet_list->facets.color_facets,
		   (unsigned)
		   (facet_size * (facet_list->num_facets + n_facets)))))
	{
	    //TODO Error report
	  //xgli_sys_error_report (XGL_ERR_NUM (-1), (char *) NULL);
	  return (0);
	}

      facet_list->num_facets += n_facets;

      alloced_facets_in_fl[0] = facet_list->num_facets;
    }

  while (n_facets--)
    memcpy (((char *) facet_list->facets.color_facets) +
	   (facet_size * facet_num++), (char *) facet->facets.color_facets,
	    (unsigned)facet_size);

  return (1);
}



