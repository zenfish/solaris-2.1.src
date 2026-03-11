/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1Polygon.cc	1.35	92/10/08 SMI"	/* SOURCE	*/

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)Gx2dLi1Tstrip.cc	1.4	92/05/12 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/PrimData.h" //for edges
#include "DpCtx2dGx.h" 

int XglDpCtx2dGx::li1Polygon(XglPrimData* pd)
{

    TRACE("XglDpCtx2dGx::li1Polygon");

    Xgli_api_data* apiData = pd->getApiData(); //pointer to api data

    if(apiData->point_data.num_pt_lists == 1)
	return li1MultiSimplePolygon(pd);
    else
	return 0;
}
