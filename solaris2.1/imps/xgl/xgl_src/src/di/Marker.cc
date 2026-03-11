/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Marker.cc	1.19	92/10/23 SMI"             

#include "xgli/Marker.h"
#include "xgli/PrimData.h"
#include "xgli/utils.h"
#include "xgli/SysState.h"


//
// Constructors
//

XglMarker::XglMarker(XglSysState* sys_state) : XglObject(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_MARKER;

    //
    // Initialize Marker specific attributes
    //

    //
    // Initialize Marker cached data
    //
    readOnly = FALSE;
}


//
// Destructor
//

XglMarker::~XglMarker()
{
    Xgli_api_data*    pl;

    pl = description.getApiData();
    if (pl->point_data.pt_type != (Xgl_pt_type) -1) {
	XGLI_DELETE_ARRAY(pl->point_data.pt_lists[0].pts.f2d);
	XGLI_DELETE_ARRAY(pl->point_data.pt_lists);
	pl->point_data.pt_type = (Xgl_pt_type) -1;
    }
}


  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

//
// Note: according to XGL API, the application will free the
// memory allocated in this function.
//

void XglMarker::getDescription(Xgl_pt_list_list*  pll) const
{
    const Xgli_api_data*  api_data = description.getConstApiData();
    const Xgli_api_point_data*  pd = &api_data->point_data;
    Xgl_usgn32            npl = pd->num_pt_lists;
    Xgl_pt_list*          dest_pl;
    Xgl_pt_list*          src_pl;
    Xgl_pt_f2d*           dest_pts;
    Xgl_pt_f2d*           src_pts;

    if (pd->total_pts) {

	//
	//  Fill in the user-supplied point-list-list structure.
	//
	pll->num_pt_lists = npl;
	pll->bbox = NULL;

	//
	//  Alloc space for the point lists.
	//
	if (! (dest_pl = new Xgl_pt_list[npl])) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_MARKER,NULL, NULL);
	    return;
	}
	pll->pt_lists = dest_pl;

	if (! (dest_pts = new Xgl_pt_f2d[pd->total_pts])) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_MARKER,NULL, NULL);
	    return;
	}

	//
	//  Now fill in the point list info from the PrimData description
	//  (which is still stored in pt_list format)
	//
	//  NB: Sun compilers let you copy structs of the same type directly.
	//      Other implementations might require field-by-field copy,
	//	however so we'll do it this way just to be safe.
	//
	src_pl = pd->pt_lists;
	while (npl--) {

	    Xgl_usgn32    npts;

	    dest_pl->pt_type = src_pl->pt_type;
	    dest_pl->num_pts = npts = src_pl->num_pts;
	    dest_pl->pts.f2d = dest_pts;

	    //
	    //  Now copy the points themselves.
	    //
	    src_pts = src_pl->pts.f2d;
	    while (npts--) {
		dest_pts->x = src_pts->x;
		dest_pts->y = src_pts->y;
		dest_pts++; src_pts++;
	    }

	    dest_pl++; src_pl++;
	}
    }
}


void XglMarker::setDescription(const Xgl_pt_list_list& pll)
{
    if (readOnly) {
        XGLI_DI_ERROR(sysState, "di-129", XGL_MARKER, 
		      "XGL_MARKER_DESCRIPTION", NULL);
        return;
    }

    if (pll.pt_lists != NULL) {

        Xgl_sgn32      total = 0;
        Xgl_sgn32      npl;
	Xgl_pt_list*   src_pl;
	Xgl_pt_list*   dest_pl;
	Xgl_pt_list*   base;
	Xgl_pt_f2d*    src_pts;
	Xgl_pt_f2d*    dest_pts;

        for (Xgl_sgn32 index=0; index<pll.num_pt_lists; index++) {
            // TODO: error reporting ; test that point type is the same
	    // for all point lists
            total += pll.pt_lists[index].num_pts;
        }

        if (total > XGLI_MARKER_MAX_POINTS) {
            // TODO: error processing was TODO in 2.0 ...
            return;
        }

	//
	//  Alloc space for a copy of the original marker description.
	//
	if (! (base = dest_pl = new Xgl_pt_list[pll.num_pt_lists])) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_MARKER, NULL, NULL);
	    return;
	}
	if (! (dest_pts = new Xgl_pt_f2d[total])) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_MARKER, NULL, NULL);
	    return;
	}

	//
	//  Copy the usr supplied points.
	//
	dest_pl[0].pt_type = XGL_PT_F2D;

	src_pl = pll.pt_lists;
	npl = pll.num_pt_lists;

	while (npl--) {

	    Xgl_usgn32    npts;

	    dest_pl->num_pts = npts = src_pl->num_pts;
	    dest_pl->pts.f2d = dest_pts;

	    //
	    //  Now copy the points themselves.
	    //
	    src_pts = src_pl->pts.f2d;
	    while (npts--) {
		dest_pts->x = src_pts->x;
		dest_pts->y = src_pts->y;
		dest_pts++; src_pts++;
	    }

	    dest_pl++; src_pl++;
	}

        // Set the description
	description.setApiData(pll.num_pt_lists, NULL, NULL, 
			       (Xgl_bbox*)NULL, base, (Xgl_facet_list*)NULL);
	description.setTotalApiPts(pll.num_pt_lists, base);

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
    else {
        XGLI_DI_ERROR(sysState, "di-102", XGL_MARKER, 
		      "XGL_MARKER_DESCRIPTION", NULL);
    }
}

