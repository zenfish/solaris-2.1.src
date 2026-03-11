/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PlManager.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

 
#include "xgli/PlManager.h"
#include "xgli/utils.h"

// for memcpy call below 
#include <memory.h>

#ifdef _SOLARIS1
extern "C" char * realloc(char *, unsigned int); 
#else
#include <stdlib.h> 
#endif

 
/*
 * The purpose of the Point List Manager data structure is to allow the re-use
 * of the memory used to store point lists. The data structure keeps track of
 * how much memory is actually being used. E.g. A point list may only have 20
 * points in it but the actual amount of memory allocated is for 50 points.
 *
 * We keep track of how many point lists are allocated (the field 
 * num_alloced_pls) and how many points in each list are allocated (the field
 * alloced_pts_in_pl[i] indicates how many points have been allocated for
 * pll.pt_lists[i]).
 *
 * In the diagram below, the captial letters (L, M, N, O) represent how much
 * memory is allocated and the lower case letters (l, m, n, o) represetn how
 * much is currently being used.
 * 
 *  plm {
 *      pll {
 *          num_pt_lists = l
 *                          +-------------+
 *          pt_lists------->| num_pts = m |   +-------+-------+-------+-------+
 *      }                   | pts---------+-->| pt[0] | pt[1] | ....  | pt[M] |
 *                          |  ...        |   +-------+-------+-------+-------+
 *                          +-------------+                                    
 *                          | num_pts = n |   +-------+-------+-------+
 *                          | pts---------+-->| pt[0] | ....  | pt[N] |
 *                          |  ...        |   +-------+-------+-------+
 *                          +-------------+                                    
 *                          | num_pts = o |   +-------+-------+-------+-------+
 *                          | pts---------+-->| pt[0] | pt[1] | ....  | pt[O] |
 *                          |  ...        |   +-------+-------+-------+-------+
 *                          +-------------+                                    
 *
 *                             +----+
 *      alloced_pts_in_pl----->| M  |
 *                             +----+
 *			       | N  |
 *			       +----+
 *			       | O  |
 *			       +----+
 *     num_alloced_pls = L
 *  }
 *
 * Note: The application using this utility package is responsible for updating
 *       the number of points and number of point_list fields in the "pll"
 *       structure.
 *
 * Note on Bounding Boxes: The PLM will allocate a bounding box for the whole
 *	point list list and for each of the point lists. However, it is up
 *	to the application to get the allocate bbox and set up the pointers.
 * 
 */



Xgl_usgn32
xgl_util_compute_size_of_pt(Xgl_pt_type	    pt_type)
{
    switch (pt_type) {
    case XGL_PT_I2D:
	return (sizeof(Xgl_pt_i2d));
    case XGL_PT_COLOR_I2D:
	return (sizeof(Xgl_pt_color_i2d));
    case XGL_PT_FLAG_I2D:
	return (sizeof(Xgl_pt_flag_i2d));
    case XGL_PT_I2H:
	return (sizeof(Xgl_pt_i2h));
    case XGL_PT_F2D:
	return (sizeof(Xgl_pt_f2d));
    case XGL_PT_COLOR_F2D:
	return (sizeof(Xgl_pt_color_f2d));
    case XGL_PT_FLAG_F2D:
	return (sizeof(Xgl_pt_flag_f2d));
    case XGL_PT_F2H:
	return (sizeof(Xgl_pt_f2h));
    case XGL_PT_F3D:
	return (sizeof(Xgl_pt_f3d));
    case XGL_PT_COLOR_F3D:
	return (sizeof(Xgl_pt_color_f3d));
    case XGL_PT_NORMAL_F3D:
	return (sizeof(Xgl_pt_normal_f3d));
    case XGL_PT_COLOR_NORMAL_F3D:
	return (sizeof(Xgl_pt_color_normal_f3d));
    case XGL_PT_FLAG_F3D:
	return (sizeof(Xgl_pt_flag_f3d));
    case XGL_PT_COLOR_FLAG_F3D:
	return (sizeof(Xgl_pt_color_flag_f3d));
    case XGL_PT_NORMAL_FLAG_F3D:
	return (sizeof(Xgl_pt_normal_flag_f3d));
    case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	return (sizeof(Xgl_pt_color_normal_flag_f3d));
    case XGL_PT_F3H:
	return (sizeof(Xgl_pt_f3h));
    default:
	printf("plm: unknown point type\n");
    }
}



XglPlManager::XglPlManager()
{
    pll.pt_lists = NULL;
    pll.num_pt_lists = 0;
    pll.bbox = NULL;
    pl_bboxes = NULL;
    alloced_pts_in_pl = NULL;
    num_alloced_pls = 0;
    pt_type = XGL_PT_F3D;
    size_of_pt = xgl_util_compute_size_of_pt(XGL_PT_F3D);
}




void
XglPlManager::free_lists()
{
    register	int	i;

    for (i = 0; i < num_alloced_pls; i++) {
	if (alloced_pts_in_pl[i] > 0) {
	    XGLI_DELETE_ARRAY(pll.pt_lists[i].pts.f3d);
	    pll.pt_lists[i].pts.f3d = NULL;
	}
	 alloced_pts_in_pl[i] = 0;
    }

    if (num_alloced_pls > 0) {
	XGLI_DELETE_ARRAY(pll.pt_lists);
	XGLI_DELETE_ARRAY(alloced_pts_in_pl);
	XGLI_DELETE_ARRAY(pl_bboxes);
	num_alloced_pls = 0;
    }
}

XglPlManager::~XglPlManager()
{
    free_lists();
}

void
XglPlManager::reset(Xgl_pt_type new_pt_type)
{
    register	int	i;
    
    if (new_pt_type == pt_type) {
	for (i = 0; i < num_alloced_pls; i++) {
	    pll.pt_lists[i].num_pts = 0;
	}
    }
    else {
	if (num_alloced_pls > 0 ) {
	    for (i = 0; i < num_alloced_pls; i++) {
		if (alloced_pts_in_pl[i] > 0) {
                    XGLI_DELETE_ARRAY(pll.pt_lists[i].pts.f3d);
		}
		alloced_pts_in_pl[i] = 0;
		pll.pt_lists[i].pt_type = new_pt_type;
		pll.pt_lists[i].num_pts = 0;
		pll.pt_lists[i].bbox = NULL;
	    }
	}
	pt_type = new_pt_type;
	size_of_pt = xgl_util_compute_size_of_pt(pt_type);
    }
}


Xgl_usgn32
XglPlManager::need_n_pt_lists(Xgl_usgn32 n_pt_lists)
{
    register	int	i;
    
    if (n_pt_lists > num_alloced_pls) {

	if (alloced_pts_in_pl)
	    XGLI_DELETE_ARRAY(alloced_pts_in_pl);

	alloced_pts_in_pl = new Xgl_usgn32[n_pt_lists];

	if (alloced_pts_in_pl == NULL) {
	    // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}

	if (pl_bboxes) XGLI_DELETE_ARRAY(pl_bboxes);
	pl_bboxes = new Xgl_bbox[n_pt_lists];
	if (pl_bboxes == NULL) {
	    // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}

	if (pll.pt_lists)
	    XGLI_DELETE_ARRAY (pll.pt_lists);
	pll.pt_lists = new Xgl_pt_list[n_pt_lists];

	if (pll.pt_lists == NULL) {
	    // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}
	
	pll.num_pt_lists = n_pt_lists;
	num_alloced_pls = n_pt_lists;

        for (i = 0; i < n_pt_lists; i++) {
	    pll.pt_lists[i].num_pts = 0;
	    pll.pt_lists[i].bbox = NULL;
	    pll.pt_lists[i].pts.f3d = NULL;
	    pll.pt_lists[i].pt_type = pt_type;
	    alloced_pts_in_pl[i] = 0;
	}
    }
    else
	pll.num_pt_lists = n_pt_lists;

    return(1);
}

Xgl_usgn32
XglPlManager::need_n_pts(
			    Xgl_usgn32 pt_list, 
			    Xgl_usgn32 n_pts)
{
    register	Xgl_pt_list	*pl;
    
    if (alloced_pts_in_pl[pt_list] < n_pts) {
	pl = &(pll.pt_lists[pt_list]);

	if (pl->pts.f3d) XGLI_DELETE_ARRAY(pl->pts.f3d);

	// are these really always floats? (no)
	// old pl->pts.f3d = (Xgl_pt_f3d *) malloc(n_pts * size_of_pt);
	// this works when chars are a single byte
	pl->pts.f3d = (Xgl_pt_f3d *)  new char[n_pts * size_of_pt];

	if (pl->pts.f3d == NULL) {
	    // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	    return (0);
	}
	alloced_pts_in_pl[pt_list] = n_pts;
    }
    
    pll.pt_lists[pt_list].num_pts = n_pts;
    
    return(1);
}

Xgl_pt_list *
XglPlManager::get_nth_pl(Xgl_usgn32 pt_list)
{
    return (&(pll.pt_lists[pt_list]));
}


Xgl_bbox *
XglPlManager::get_nth_bbox(Xgl_usgn32 pt_list)
{
    return (&(pl_bboxes[pt_list]));
}


Xgl_bbox *
XglPlManager::get_pll_bbox()
{
    return (&(bbox));
}



Xgl_pt_list_list *
XglPlManager::get_pll()
{
    return (&(pll));
}



Xgl_usgn32
XglPlManager::copy_pt_lists(Xgl_bbox	    *pll_bbox,
			    Xgl_usgn32	    n_pt_lists,
			    Xgl_pt_list	    *pt_lists)
{
    register	Xgl_pt_list	*dest_pl;
    register	Xgl_pt_list	*src_pl;
    register	int		i;
    register	Xgl_usgn32	status;
    
    if (n_pt_lists <= 0) {
	pll.num_pt_lists = 0;
	return (1);
    }

    /* reset point type to that of in-coming data */
    reset(pt_lists[0].pt_type);
    
    status = need_n_pt_lists(n_pt_lists);
    if (status == 0)
	return(0);

    if (pll_bbox) {
	pll.bbox = &(bbox);
	*(pll.bbox) = *pll_bbox;
    }
	
    src_pl = pt_lists;
    for (i = 0; i < n_pt_lists; i++) {
	status = need_n_pts(i, src_pl->num_pts);
	if (status == 0)
	    return(0);
	dest_pl = get_nth_pl(i);
	(void) memcpy((char *)dest_pl->pts.f3d, 
		      (char *)src_pl->pts.f3d, 
		      (unsigned) (size_of_pt * src_pl->num_pts));
	dest_pl->num_pts = src_pl->num_pts;
	if (src_pl->bbox) {
	    dest_pl->bbox = &(pl_bboxes[i]);
	    *(dest_pl->bbox) = *(src_pl->bbox);
	}
	else
	    dest_pl->bbox = NULL;
	src_pl++;
    }
    return(1);
}
    

Xgl_usgn32
XglPlManager::use_pt_lists(
			   Xgl_bbox	    *pll_bbox,
			   Xgl_usgn32	    n_pt_lists,
			   Xgl_pt_list	    *pt_lists)
{
//    register	Xgl_pt_list	*dest_pl;
//    register	Xgl_pt_list	*src_pl;
    register	int		i;
//    register	Xgl_usgn32	status;
    
    free_lists();

    pll.num_pt_lists = n_pt_lists;
    pll.pt_lists = pt_lists;
    if (pll_bbox) {
	pll.bbox = &(bbox);
	*(pll.bbox) = *pll_bbox;
    }
    else
	pll.bbox = NULL;

    num_alloced_pls = n_pt_lists;
    alloced_pts_in_pl = new Xgl_usgn32[n_pt_lists];

    if (alloced_pts_in_pl == NULL) {
	// TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	return (0);
    }
    
    for (i = 0; i < n_pt_lists; i++) {
	alloced_pts_in_pl[i] = pt_lists[i].num_pts;
    }

    pl_bboxes = new Xgl_bbox[n_pt_lists];

    if (pl_bboxes == NULL) {
	// TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
	return (0);
    }

    pt_type = pt_lists[0].pt_type;
    
    return(1);
}
    


Xgl_usgn32
XglPlManager::append_pt_lists(
			      Xgl_pt_list    *pt_lists,
			      Xgl_usgn32      n_pt_lists,
			      Xgl_boolean     restart)   /*TRUE when the list is to be restarted*/
{
  register    Xgl_pt_list    *pl;
  register    Xgl_bbox       *bbox;
  register    Xgl_usgn32      pl_num;
  register    Xgl_boolean     null_bbox;
  register    Xgl_usgn32      i;

  null_bbox = !(pt_lists->bbox);

  if (restart)
    {
      pl_num = 0;

      free_lists ();
      num_alloced_pls = 0;
      if (!need_n_pt_lists( n_pt_lists))
	return (0);
    }
  else
    {
      pl_num = num_alloced_pls;

      if (!(alloced_pts_in_pl = (Xgl_usgn32 *)
	    realloc ((char *)alloced_pts_in_pl,
		     (unsigned) ((pl_num + n_pt_lists) * sizeof (Xgl_usgn32)))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}
      else
	for (i = 0; i < n_pt_lists; i++)
	  alloced_pts_in_pl[pl_num + i] = (Xgl_usgn32) 0;

      if (!(pll.pt_lists = (Xgl_pt_list *)
	    realloc ((char *)pll.pt_lists,
		     (unsigned) ((pl_num + n_pt_lists) * sizeof (Xgl_pt_list)))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}
      else
	for (i = 0; i < n_pt_lists; i++)
	  pll.pt_lists[pl_num + i].pts.f3d = NULL;

      if (!(pl_bboxes = (Xgl_bbox *)
	    realloc ((char *)pl_bboxes, 
		     (unsigned) (sizeof (Xgl_bbox) * pl_num + n_pt_lists))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}

      num_alloced_pls += n_pt_lists;
      pll.num_pt_lists += n_pt_lists;
    }


  while (n_pt_lists--)
    {
      if (!need_n_pts(pl_num, pt_lists->num_pts))
	return (0);

      pl = get_nth_pl(pl_num);
      bbox = get_nth_bbox(pl_num);

      (void) memcpy ((char *) pl->pts.f3d,
		     (char *) pt_lists->pts.f3d,
		     (unsigned) (size_of_pt * pt_lists->num_pts));

      if (null_bbox)
	pl->bbox = NULL;
      else
	{
	  pl->bbox = bbox;
	  *pl->bbox = *pt_lists->bbox;
	}

      pl->pt_type = pt_type;

      pl_num++;
      pt_lists++;
    }

  return (1);
}

/*append and *reorder* (rotate around) the pt_lists*/
Xgl_usgn32
XglPlManager::append_pt_lists_offset(
				     Xgl_pt_list    *pt_lists,
				     Xgl_usgn32      n_pt_lists,
				     Xgl_usgn32      offset,
				     
				     /*TRUE when the list is to be "restarted" */
				     Xgl_boolean     restart) 
{
  register    Xgl_pt_list    *pl;
  register    Xgl_bbox       *bbox;
  register    Xgl_usgn32      pl_num;
  register    Xgl_boolean     null_bbox;
  register    Xgl_usgn32      i;
	      Xgl_usgn32      offsetb, offsetb1;

  null_bbox = !(pt_lists->bbox);

  if (restart)
    {
      pl_num = 0;

      free_lists();
      num_alloced_pls = 0;
      if (!need_n_pt_lists(n_pt_lists))
	return (0);
    }
  else
    {
      pl_num = num_alloced_pls;

      if (!(alloced_pts_in_pl = (Xgl_usgn32 *)
	    realloc ((char *)alloced_pts_in_pl,
		     (unsigned) ((pl_num + n_pt_lists) * sizeof (Xgl_usgn32)))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}
      else
	for (i = 0; i < n_pt_lists; i++)
	  alloced_pts_in_pl[pl_num + i] = (Xgl_usgn32) 0;

      if (!(pll.pt_lists = (Xgl_pt_list *)
	    realloc ((char *)pll.pt_lists,
		     (unsigned) ((pl_num + n_pt_lists) * sizeof (Xgl_pt_list)))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}
      else
	for (i = 0; i < n_pt_lists; i++)
	  pll.pt_lists[pl_num + i].pts.f3d = NULL;

      if (!(pl_bboxes = (Xgl_bbox *)
	    realloc ((char *)pl_bboxes, 
		     (unsigned) (sizeof (Xgl_bbox) * pl_num + n_pt_lists))))
	{
	  // TODO xgli_sys_error_report (XGL_ERR_NUM(-1), (char *) NULL);
	  return (0);
	}

      num_alloced_pls += n_pt_lists;
      pll.num_pt_lists += n_pt_lists;
    }


  offsetb = offset * size_of_pt;	/*offset in bytes*/
  offsetb1 = (pt_lists->num_pts - offset) * size_of_pt; 
					/*remaining bytes*/
  

  while (n_pt_lists--)
    {
      if (!need_n_pts (pl_num, pt_lists->num_pts))
	return (0);

      pl = get_nth_pl(pl_num);
      bbox = get_nth_bbox(pl_num);

      (void) memcpy ((char *) pl->pts.f3d,
		     (char *) pt_lists->pts.f3d + offsetb,
		     (unsigned) offsetb1);

      if(offset != 0)
          (void) memcpy((char *)pl->pts.f3d + offsetb1,
		     (char *) pt_lists->pts.f3d,
		     (unsigned) offsetb); 

      if (null_bbox)
	pl->bbox = NULL;
      else
	{
	  pl->bbox = bbox;
	  *pl->bbox = *pt_lists->bbox;
	}

      pl->pt_type = pt_type;

      pl_num++;
      pt_lists++;
    }

  return (1);
}
