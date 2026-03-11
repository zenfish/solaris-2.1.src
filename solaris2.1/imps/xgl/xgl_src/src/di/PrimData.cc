/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PrimData.cc 1.28	92/10/23 SMI"

#include <stddef.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/PrimData.h"


//
//  Initialize a level with the API point and facet lists.  This invloves
//	going through all the point lists and setting up base ptrs, and
//	step-sizes for each.  Normally 	the level will always be level-0.
//	Levels greater than 0 can be initialized with newLevel.
//

///////////////////////////////////////////////
// TODO: this has to be moved to a better place
//       (it is also used in the swp tlist/tstrip code)
//
#define XGLI_TLIST_FLAG_USE_GEOM_NORMAL 0x100
///////////////////////////////////////////////


#define INIT_PTR(dp, sp, size) { \
    (dp).base_ptr = (dp).current_ptr = (void*)(sp);	\
    (dp).step_size = (size);	\
}


void XglLevel::initLevel(Xgl_usgn32       num_pl,
			 Xgl_pt_list*     pl,
			 Xgl_facet_list*  fl)
{
    Xgli_point_list    *ipl;
    void*               start;
    int                 dim, size, pt_type;
    int                 color_offset, normal_offset,
			flag_offset, data_offset;

    initialized = TRUE;

    //
    //  Is there enough memory already allocated for this? If so, then use
    //  it.  If not, then malloc some more.
    //
    if (num_pl > allocated) {
	if (allocated) {
	    free((char*) pointLists);
	}
	pointLists = (Xgli_point_list*)
		     malloc((unsigned int) (num_pl * sizeof(Xgli_point_list)));
	allocated = num_pl;
    }

    ipl = pointLists;
    numPointLists = num_pl;
    ipl->pt_type = pl->pt_type;

    //
    //  Set up all the pointers/steps for each point list.
    //

    pt_type = (int) pl->pt_type;
    dim = pt_type & 0x03;
    if (pt_type & XGL__HOM)
	dim++;

    if (pt_type & XGL_FLT)
        size = dim*sizeof(float);
    else if (pt_type & XGL_DBL)
        size = dim*sizeof(double);
    else
        size = dim*sizeof(int);

    if (pt_type & XGL__CLR) {
	color_offset = size;
	size += sizeof(Xgl_color);
    }

    if (pt_type & XGL__NOR) {
	normal_offset = size;
	size += sizeof(Xgl_pt_f3d);
    }

    if (pt_type & XGL__FLG) {
	flag_offset = size;
	size += sizeof(Xgl_usgn32);
    }

    // Since number of data values may vary on a per point list basis ..
    if (pt_type & XGL__DAT) {
	data_offset = size;
	while (num_pl--) {
	    ipl->pt_type = pt_type;
	    ipl->current_num_points = ipl->orig_num_points = pl->num_pts;
	    start = (void*) pl->pts.f3d;
            size += (int) (pl->num_data_values* sizeof(float));

	    ipl->geom_ptr.base_ptr = start;
	    ipl->geom_ptr.step_size = size;
	    ipl->color_ptr.base_ptr = (void*) XGLI_OFFSET(start, color_offset);
	    ipl->color_ptr.step_size = size;
	    ipl->normal_ptr.base_ptr = (void*) XGLI_OFFSET(start, normal_offset);
	    ipl->normal_ptr.step_size = size;
	    ipl->flag_ptr.base_ptr = (void*) XGLI_OFFSET(start, flag_offset);
	    ipl->flag_ptr.step_size = size;
	    ipl->data_ptr.base_ptr = (void*) XGLI_OFFSET(start, data_offset);
	    ipl->data_ptr.step_size = size;
	    ipl++; pl++;
	}
    }
    else {    
	while (num_pl--) {
	    ipl->pt_type = pt_type;
	    ipl->current_num_points = ipl->orig_num_points = pl->num_pts;
	    start = (void*) pl->pts.f3d;
	    ipl->geom_ptr.base_ptr = start;
	    ipl->geom_ptr.step_size = size;
	    ipl->color_ptr.base_ptr = (void*) XGLI_OFFSET(start, color_offset);
	    ipl->color_ptr.step_size = size;
	    ipl->normal_ptr.base_ptr = (void*) XGLI_OFFSET(start, normal_offset);
	    ipl->normal_ptr.step_size = size;
	    ipl->flag_ptr.base_ptr = (void*) XGLI_OFFSET(start, flag_offset);
	    ipl->flag_ptr.step_size = size;
	    ipl->data_ptr.base_ptr = (void*) XGLI_OFFSET(start, data_offset);
	    ipl->data_ptr.step_size = size;
	    ipl++; pl++;
	}
    }

    //
    //  Now repeat for the facet list
    //
    facetList.facet_type = fl->facet_type;
    switch(fl->facet_type) {
      case XGL_FACET_NONE:
	break;
      case XGL_FACET_COLOR:
	INIT_PTR(facetList.color_ptr,
		&fl->facets.color_facets[0].color, sizeof(Xgl_color_facet));
	break;
      case XGL_FACET_NORMAL:
	INIT_PTR(facetList.normal_ptr,
		&fl->facets.normal_facets[0].normal, sizeof(Xgl_normal_facet));
	break;
      case XGL_FACET_COLOR_NORMAL:
	INIT_PTR(facetList.color_ptr,
		&fl->facets.color_normal_facets[0].color,
		 sizeof(Xgl_color_normal_facet));
	INIT_PTR(facetList.normal_ptr,
		&fl->facets.color_normal_facets[0].normal,
		 sizeof(Xgl_color_normal_facet));
	break;
    }
}


//
//  Return the data for the specified level - if the level hasn't been
//  initialized, then do so.
//
XglLevel* XglPrimData::getLevelData(Xgl_usgn32  lnum)
{
    XglLevel  *lp = &levelData[lnum];

    if (! lp->initialized) {
	lp->initLevel(apiData.point_data.num_pt_lists,
		      apiData.point_data.pt_lists,
		      apiData.facet_data.facet_list);
    }
    return(&levelData[lnum]);
}


//
//  Shorthand for getting the current level #, then using that to call
//  the previous method.
//

XglLevel* XglPrimData::getCurrentLevelData()
{
    return(getLevelData(currentLevel));
}


//
//  Initializer for XglLevel - just set the allocated value to 0, so that
//  we call malloc the first time and zero out the flags variable.
//

XglLevel::XglLevel()
{
    allocated = 0;
    renderFlags = 0;
}


//
//  Set the total_pts field in the API data structure.  We don't want to
//  do this automatically, since this is wasteful for ports that don't
//  need it.
//

void XglPrimData::setTotalApiPts(Xgl_usgn32     num_pl,
					Xgl_pt_list   *pl)
{
    int    n = 0;

    while(num_pl--)
	n += (int) (pl++)->num_pts;

    apiData.point_data.total_pts = n;
}


//
//  Create a new level.  This involves bumping the currentLevel number, and
//  (optionally) copying all the data from the previous level.  If the new
//  level already has some memory allocated for it (for point lists) then an
//  attempt is made to use it.
//

void XglPrimData::newLevel(Xgl_boolean  flag)
{
    XglLevel         *nl, *ol;
    Xgli_point_list  *old_pl, *new_pl;
    Xgl_usgn32        npl;

    ol = &levelData[currentLevel];
    currentLevel++;
    nl = &levelData[currentLevel];

    //
    //  If the copy flag is set, and there's real data to copy, then
    //  copy all the pointers from the old level to the new one.
    //
    if (flag && ol->initialized) {

        //
        //  See if there's any space for the new point list already
        //  allocated.
        //
        if (nl->allocated < ol->numPointLists) {
            if (nl->allocated)
	        free((char*) nl->pointLists);
            nl->pointLists = (Xgli_point_list*) malloc(
	        (unsigned int) ol->numPointLists * sizeof(Xgli_point_list)
            );
            nl->allocated = ol->numPointLists;
        }
        npl = nl->numPointLists = ol->numPointLists;

	//
	//  Copy the point list values - a fresh copy is needed so that we
	//  can modify it if we wish without damaging the previous level.
	//
        new_pl = nl->pointLists;
        old_pl = ol->pointLists;

        while (npl--)
            *new_pl++ = *old_pl++;

	nl->facetList = ol->facetList;
	nl->initialized = TRUE;
    }
}



//
//  Define a null facet list to use if the facet pointer is NULL
//
static  Xgl_facet_list null_facet = { XGL_FACET_NONE };

//
//  setApiData:
//	Initialize a bare-bones structure containing just the API pointers,
//	and offsets for each field.
//

void XglPrimData::setApiData(Xgl_usgn32       num_pl,
			     Xgl_facet_flags  flags,
			     Xgl_tlist_flags  tlist_flags,
			     Xgl_bbox*        bbox,
			     Xgl_pt_list*     pl,
			     Xgl_facet_list*  fl)
{
    Xgli_api_point_data   *pd = &apiData.point_data;
    Xgli_api_facet_data   *fd = &apiData.facet_data;

    //
    //  Mandatory stuff - save the number of pt-lists, and a pointer to them.
    //
    apiData.flags = flags;
    if (tlist_flags == NULL)
	apiData.tlist_flags |= XGLI_TLIST_FLAG_USE_GEOM_NORMAL; 
    apiData.tlist_flags = tlist_flags;
    apiData.bbox = bbox;
    pd->num_pt_lists = num_pl;
    pd->pt_lists = pl;

    //
    //  Set the initialized flag to FALSE for level0
    //
    levelData[0].initialized = FALSE;
    currentLevel = 0;
    lnumSp = 0;

    //
    //  See if we need to update all the point offsets, etc.
    //
    if (pd->pt_type != pl->pt_type) {

        int    dim, size, pt_type = (int)pl->pt_type;

	pd->pt_type = pl->pt_type;

        dim = pt_type & 0x03;
        if (pt_type & XGL__HOM)
	    dim++;

        if (pt_type & XGL_FLT)
            size = dim*sizeof(float);
        else if (pt_type & XGL_DBL)
            size = dim*sizeof(double);
        else
            size = dim*sizeof(int);

	pd->geom_offset = 0;

        if (pt_type & XGL__CLR) {
	    pd->color_offset = size;
	    size += sizeof(Xgl_color);
        }

        if (pt_type & XGL__NOR) {
	    pd->normal_offset = size;
	    size += sizeof(Xgl_pt_f3d);
        }

        if (pt_type & XGL__FLG) {
	    pd->flag_offset = size;
	    size += sizeof(Xgl_usgn32);
        }

        if (pt_type & XGL__DAT) {
	    pd->data_offset = size;
	    size += sizeof(float);
        }
        pd->pt_size = size;
    }

    //
    //  Now work out the facet offsets
    //	(NULL facet is a bit of a pain, so handle separately)
    //
    if (! fl)
	fl = &null_facet;

    fd->facet_list = fl;

    if (fd->facet_type != fl->facet_type) {
	fd->facet_type = fl->facet_type;
	switch(fl->facet_type) {
	  case XGL_FACET_NONE:
	    fd->facet_size = 0;
	    break;
	  case XGL_FACET_COLOR:
	    fd->facet_size = sizeof(Xgl_color_facet);
	    fd->color_offset = offsetof(Xgl_color_facet, color);
	    break;
	  case XGL_FACET_NORMAL:
	    fd->facet_size = sizeof(Xgl_normal_facet);
	    fd->normal_offset = offsetof(Xgl_normal_facet, normal);
	    break;
	  case XGL_FACET_COLOR_NORMAL:
	    fd->facet_size = sizeof(Xgl_color_normal_facet);
	    fd->color_offset = offsetof(Xgl_color_normal_facet, color);
	    fd->normal_offset = offsetof(Xgl_color_normal_facet, normal);
	    break;
	}
    }
}


void XglPrimData::saveLevel()
{
    restoreFirst[lnumSp] = ! (levelData[currentLevel].initialized);
    savedLnum[lnumSp] = currentLevel;
    lnumSp++;
}


void XglPrimData::restoreLevel()
{
    Xgl_usgn32   i;
    Xgl_usgn32	 n = savedLnum[--lnumSp];

    for (i = currentLevel; i > n; i--) {
	levelData[i].initialized = FALSE;
	levelData[i].allocated   = FALSE;
    }
    if (restoreFirst[n]) {
	levelData[n].initialized = FALSE;
	levelData[n].allocated   = FALSE;
    }
    currentLevel = n;
}


XglPrimData::XglPrimData()
{
    //
    //  Set the "last used" API data type to something impossible to
    //  force the initialization to happen the first time. (-1 implies
    //  1D and 2D and 3D all at the same time)
    //
    apiData.point_data.pt_type = (Xgl_pt_type) -1;
    apiData.facet_data.facet_type = (Xgl_facet_type) -1;
    currentLevel = 0;
    levelData[currentLevel].initialized = FALSE;
    processFlags = 0;
    lnumSp = 0;
}


//
//  PrimData destructor - call free for each level that has malloc'ed data
//	 attached.
//

XglPrimData::~XglPrimData()
{
    int   i;

    for (i = 0; i < XGLI_MAX_LEVELS; i++) {
	if (levelData[i].allocated)
	    free((char*) levelData[i].pointLists);
    }
}
