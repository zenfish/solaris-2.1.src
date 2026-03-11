/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2PgonRend.cc	1.14	92/10/23 SMI"

#include "xgli/Utils3d.h"
#include "xgli/Device.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/Li3Structs3d.h"
#include "SwpCtx3dDef.h"
#include "Swp3dLi2PgonRend.h"

static Xgl_boolean
insertEdgeInET(EdgeTable*, EdgeTableEntry*, Xgl_sgn32, ScanLineListBlock**,
	int*);

static Xgl_boolean
createETandAET(Xgl_usgn32, const Xgli_point_list*, Xgli_color_interp_mode,
    float, EdgeTable*, EdgeTableEntry*, EdgeTableEntry*, ScanLineListBlock*);

static void
loadAET(EdgeTableEntry*, EdgeTableEntry*);

static void
computeWAET(EdgeTableEntry*);

static int
insertionSort(EdgeTableEntry*);

static void
freeStorage(ScanLineListBlock*);

/*
 *----------------------------------------------------------------------
 *
 * XglSwpCtx3dDef::renderGeneralPolygon
 *
 *	This routine renders general polygons...
 *
 * Return Value:
 *	0 = Failure
 *	1 = Success
 *
 *----------------------------------------------------------------------
 */

int
XglSwpCtx3dDef::renderGeneralPolygon(
    Xgl_usgn32			num_pt_lists,	// number of boundaries
    const Xgli_point_list*	in_pt_list,	// Input point lists
    const Xgl_color*		facet_color,	// Overriding facet color
    Xgl_boolean			do_retained)	// flag for itfMgr
{
    Xgl_usgn32			i;		// Loop counter
    Xgl_usgn32			num_edges;	// num_edges for all boundaries
    Xgli_span_list_3d*		sl = &spanList;
    const Xgli_point_list*	pl;		// Point lists (with colors)
    float                      z_offset = 0.0;
    TRACE("XglSwpCtx3dDef::renderGeneralPolygon");


    // Make one pass through the point lists to add up the number of edges
    num_edges = 0;
    for (i = 0, pl = in_pt_list; i < num_pt_lists; i++, pl++) {
        Xgl_usgn32	num_pts = pl->current_num_points;

	if (num_pts >= 3)
	    num_edges += num_pts;

#define WORK_AROUND_THE_COLOR_BUG
#ifdef WORK_AROUND_THE_COLOR_BUG
// TODO: remove this when the "color" bug is fixed (either in LI1 or
// in the color selector code)

	if (facet_color == NULL && pl->color_ptr.base_ptr == NULL) {
	    TRACE("No facet or vertex colors -- using front surface color");

	    facet_color = &ctx->getSurfFrontColor();
	}
#endif WORK_AROUND_THE_COLOR_BUG
    }

    // Calculate the z offset if the dcOffset attribute is set.
    if (ctx->getSurfDcOffset() && (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER)){
        float  zval;
        for (i = 0, pl = in_pt_list; i < num_pt_lists; i++, pl++) {
            XgliUtComputeZTolerance(pl,&zval);
            if (zval > z_offset)  z_offset = zval;         
        }
    }


    register EdgeTableEntry *pAET;	// the Active Edge Table
    register Xgl_sgn32 y;		// the current scanline
    register Xgl_usgn32 nPts = 0;	// number of pts in buffer
    register EdgeTableEntry *pWETE;	// Winding Edge Table
    register ScanLineList *pSLL;	// Current ScanLineList
    EdgeTableEntry *pPrevAET;		// previous AET entry
    EdgeTable ET;			// Edge Table header node
    EdgeTableEntry AET;			// Active ET header node
    EdgeTableEntry *pETEs;		// Edge Table Entries buff
    ScanLineListBlock SLLBlock;		// header for ScanLineList
    Xgli_color_interp_mode cmode;	// Mode of color interpolation
    Xgl_boolean picked;			// TODO: what do we do with this?
    int fixWAET = 0;

    // If no facet_color, then we need to interpolate the vertex colors
    if (facet_color) {
	cmode = XGLI_SWP_CMODE_NONE;
    }
    else {
	Xgl_color_type ctype = ctx->getDevice()->getColorType();

	if (ctype == XGL_COLOR_RGB)
	    cmode = XGLI_SWP_CMODE_RGB;
	else
	    cmode = XGLI_SWP_CMODE_INDEX;
    }

    if(!(pETEs = new EdgeTableEntry[num_edges]))
	return 0;

    if (!createETandAET(num_pt_lists, in_pt_list, cmode, z_offset,
	    &ET, &AET, pETEs, &SLLBlock))
    {
	delete [] pETEs;
	return 0;
    }
    pSLL = ET.scanlines.next;

    // Initialize number of spans
    sl->num_spans = 0;

    if (ctx->getSurfInteriorRule() == XGL_EVEN_ODD)
    {
        /*
         *  for each scanline
         */
        for (y = ET.ymin; y <= ET.ymax; y++)
        {
            /*
             *  Add a new edge to the active edge table when we
             *  get to the next edge.
             */
            if (pSLL && y == pSLL->scanline)
            {
                loadAET(&AET, pSLL->edgelist);
                pSLL = pSLL->next;
            }
            pPrevAET = &AET;
            pAET = AET.next;

            /*
             *  for each active edge
             */
            while (pAET)
            {
		// TODO: ensure that y >= 0
		COMPUTE_SPAN(y, pAET->dda, pAET->next->dda,
			sl->spans[sl->num_spans]);

		if (sl->spans[sl->num_spans].num_x > 0)
		    sl->num_spans++;

		if (sl->num_spans == SWP_MAX_SPAN) {
		    itfMgr->li3MultiSpan(sl, facet_color, &picked, do_retained);
		    sl->num_spans = 0;
		}

                EVALUATEEDGEEVENODD(pAET, pPrevAET, y)
                EVALUATEEDGEEVENODD(pAET, pPrevAET, y);
            }
            insertionSort(&AET);
        }
    }
    else      /* default to WindingNumber */
    {
        /*
         *  for each scanline
         */
        for (y = ET.ymin; y <= ET.ymax; y++)
        {
            /*
             *  Add a new edge to the active edge table when we
             *  get to the next edge.
             */
            if (pSLL && y == pSLL->scanline)
            {
                loadAET(&AET, pSLL->edgelist);
                computeWAET(&AET);
                pSLL = pSLL->next;
            }
            pPrevAET = &AET;
            pAET = AET.next;
            pWETE = pAET;

            /*
             *  for each active edge
             */
            while (pAET)
            {
                /*
                 *  if the next edge in the active edge table is
                 *  also the next edge in the winding active edge
                 *  table.
                 */
                if (pWETE == pAET)
                {
		    // TODO: ensure that y >= 0
		    COMPUTE_SPAN(y, pAET->dda, pAET->nextWETE->dda,
			    sl->spans[sl->num_spans]);

		    if (sl->spans[sl->num_spans].num_x > 0)
			sl->num_spans++;

		    if (sl->num_spans == SWP_MAX_SPAN) {
			itfMgr->li3MultiSpan(sl, facet_color, &picked, 
                                             do_retained);
			sl->num_spans = 0;
		    }

                    pWETE = pWETE->nextWETE;
                    while (pWETE != pAET)
                        EVALUATEEDGEWINDING(pAET, pPrevAET, y, fixWAET);
                    pWETE = pWETE->nextWETE;
                }
                EVALUATEEDGEWINDING(pAET, pPrevAET, y, fixWAET);
            }

            /*
             *  reevaluate the Winding active edge table if we
             *  just had to resort it or if we just exited an edge.
             */
            if (insertionSort(&AET) || fixWAET)
            {
                computeWAET(&AET);
                fixWAET = 0;
            }
        }
    }

    if (sl->num_spans > 0) {
	itfMgr->li3MultiSpan(sl, facet_color, &picked, do_retained);
	sl->num_spans = 0;
    }

    delete [] pETEs;
    freeStorage(SLLBlock.next);

    return 1;			// Success
}



#define MAXINT 0x7fffffff
#define MININT -MAXINT

/*
 *     InsertEdgeInET
 *
 *     Insert the given edge into the edge table.
 *     First we must find the correct bucket in the
 *     Edge table, then find the right slot in the
 *     bucket.  Finally, we can insert it.
 *
 */

static Xgl_boolean
insertEdgeInET(
    EdgeTable* ET,
    EdgeTableEntry* ETE,
    Xgl_sgn32 scanline,
    ScanLineListBlock** SLLBlock,
    int* iSLLBlock)
{
    register EdgeTableEntry *start, *prev;
    register ScanLineList *pSLL, *pPrevSLL;
    ScanLineListBlock *tmpSLLBlock;

    /*
     * find the right bucket to put the edge into
     */
    pPrevSLL = &ET->scanlines;
    pSLL = pPrevSLL->next;
    while (pSLL && (pSLL->scanline < scanline))
    {
        pPrevSLL = pSLL;
        pSLL = pSLL->next;
    }

    /*
     * reassign pSLL (pointer to ScanLineList) if necessary
     */
    if ((!pSLL) || (pSLL->scanline > scanline))
    {
        if (*iSLLBlock > SLLSPERBLOCK-1)
        {
            tmpSLLBlock = new ScanLineListBlock;
	    if (!tmpSLLBlock)
		return FALSE;
            (*SLLBlock)->next = tmpSLLBlock;
            tmpSLLBlock->next = NULL;
            *SLLBlock = tmpSLLBlock;
            *iSLLBlock = 0;
        }
        pSLL = &((*SLLBlock)->SLLs[(*iSLLBlock)++]);

        pSLL->next = pPrevSLL->next;
        pSLL->edgelist = NULL;
        pPrevSLL->next = pSLL;
    }
    pSLL->scanline = scanline;

    /*
     * now insert the edge in the right bucket
     */
    prev = NULL;
    start = pSLL->edgelist;
    while (start && (start->dda.x < ETE->dda.x))
    {
        prev = start;
        start = start->next;
    }
    ETE->next = start;

    if (prev)
        prev->next = ETE;
    else
        pSLL->edgelist = ETE;
    return TRUE;
}


/*
 *     CreateEdgeTable
 *
 *     This routine creates the edge table for
 *     scan converting polygons.
 *     The Edge Table (ET) looks like:
 *
 *    EdgeTable
 *     --------
 *    |  ymax  |        ScanLineLists
 *    |scanline|-->------------>-------------->...
 *     --------   |scanline|   |scanline|
 *                |edgelist|   |edgelist|
 *                ---------    ---------
 *                    |             |
 *                    |             |
 *                    V             V
 *              list of ETEs   list of ETEs
 *
 *     where ETE is an EdgeTableEntry data structure,
 *     and there is one ScanLineList per scanline at
 *     which an edge is initially entered.
 *
 */

static Xgl_boolean
createETandAET(
    Xgl_usgn32 num_pt_lists,
    const Xgli_point_list* ptl,
    Xgli_color_interp_mode cmode,
    float                  z_offset,
    EdgeTable* ET,
    EdgeTableEntry* AET,
    EdgeTableEntry* pETEs,
    ScanLineListBlock* pSLLBlock)
{
    register Xgl_pt_f3d *top, *bottom;
    register Xgl_pt_f3d *PrevPt, *CurrPt;
    register Xgl_color *top_color, *bottom_color;
    register Xgl_color *PrevColor, *CurrColor;
    int iSLLBlock = 0;
    Xgl_usgn32 npt;

    /*
     *  initialize the Active Edge Table
     */
    AET->next = NULL;
    AET->back = NULL;
    AET->nextWETE = NULL;
    AET->dda.x = (double) MININT;

    /*
     *  initialize the Edge Table.
     */
    ET->scanlines.next = NULL;
    ET->ymax = MININT;
    ET->ymin = MAXINT;
    pSLLBlock->next = NULL;

    Xgl_usgn32 gstep;
    Xgl_usgn32 cstep;

    gstep = ptl->geom_ptr.step_size;
    if (cmode != XGLI_SWP_CMODE_NONE) {
	cstep = ptl->color_ptr.step_size;
    }
    else {
	PrevColor = CurrColor = NULL;
    }

    for(int i = 0; i < num_pt_lists; i++, ptl++) {

	if((npt = ptl->current_num_points) < 3) continue;

	PrevPt = (Xgl_pt_f3d*)((char*)(ptl->geom_ptr.base_ptr)+gstep*(npt-1));
        CurrPt = (Xgl_pt_f3d*)(ptl->geom_ptr.base_ptr);
	if (cmode != XGLI_SWP_CMODE_NONE) {
	    PrevColor = (Xgl_color*) ((char*) ptl->color_ptr.base_ptr +
		cstep * (npt - 1));
	    CurrColor = (Xgl_color*) ptl->color_ptr.base_ptr;
	}

    /*
     *  for each vertex in the array of points.
     *  In this loop we are dealing with two vertices at
     *  a time -- these make up one edge of the polygon.
     */
	for(int j = 0; j < npt; j++) {

        /*
         *  find out which point is above and which is below.
         */
	    Xgl_sgn32	curr_y, prev_y;
	    Xgl_sgn32	top_y, bottom_y;

            curr_y = XGLI_FLOOR_INT(CurrPt->y);
            prev_y = XGLI_FLOOR_INT(PrevPt->y);

            if (prev_y > curr_y)
            {
                bottom = PrevPt;
		top = CurrPt;
		bottom_color = PrevColor;
		top_color = CurrColor;
		bottom_y = prev_y;
		top_y = curr_y;
                pETEs->ClockWise = 0;
            }
            else
            {
                bottom = CurrPt;
		top = PrevPt;
		bottom_color = CurrColor;
		top_color = PrevColor;
		bottom_y = curr_y;
		top_y = prev_y;
                pETEs->ClockWise = 1;
            }

        /*
         * don't add horizontal edges to the Edge table.
         */
            if (bottom_y != top_y)
            {
                pETEs->ymax = bottom_y;

            /*
             *  initialize DDA edge algorithm
             */
		// Add 1 to top-most y value for proper sampling
                DDAINITPGONSTRUCT(top_y + 1, top, bottom, cmode, z_offset,
                    top_color, bottom_color, pETEs->dda);

                if (!insertEdgeInET(ET, pETEs, top_y + 1, &pSLLBlock,
			&iSLLBlock))
	        {
		    freeStorage(pSLLBlock->next);
		    return FALSE;
	        }

                ET->ymax = XGLI_MAX(ET->ymax, prev_y);
                ET->ymin = XGLI_MIN(ET->ymin, prev_y + 1);
                pETEs++;
            }

	    PrevPt = CurrPt;
	    XGLI_INCR(CurrPt, Xgl_pt_f3d*, gstep);
	    if (cmode != XGLI_SWP_CMODE_NONE) {
		PrevColor = CurrColor;
		XGLI_INCR(CurrColor, Xgl_color*, cstep);
	    }
	}
    }
    return TRUE;
}


/*
 *     loadAET
 *
 *     This routine moves EdgeTableEntries from the
 *     EdgeTable into the Active Edge Table,
 *     leaving them sorted by smaller x coordinate.
 *
 */

static void
loadAET(
    EdgeTableEntry* AET,
    EdgeTableEntry* ETEs)
{
    register EdgeTableEntry *pPrevAET;
    register EdgeTableEntry *tmp;

    pPrevAET = AET;
    AET = AET->next;
    while (ETEs)
    {
        while (AET && (AET->dda.x < ETEs->dda.x))
        {
            pPrevAET = AET;
            AET = AET->next;
        }
        tmp = ETEs->next;
        ETEs->next = AET;
        if (AET)
            AET->back = ETEs;
        ETEs->back = pPrevAET;
        pPrevAET->next = ETEs;
        pPrevAET = ETEs;

        ETEs = tmp;
    }
}


/*
 *     computeWAET
 *
 *     This routine links the AET by the
 *     nextWETE (winding EdgeTableEntry) link for
 *     use by the winding number rule.  The final
 *     Active Edge Table (AET) might look something
 *     like:
 *
 *     AET
 *     ----------  ---------   ---------
 *     |ymax    |  |ymax    |  |ymax    |
 *     | ...    |  |...     |  |...     |
 *     |next    |->|next    |->|next    |->...
 *     |nextWETE|  |nextWETE|  |nextWETE|
 *     ---------   ---------   ^--------
 *         |                   |       |
 *         V------------------->       V---> ...
 *
 */
static void
computeWAET(EdgeTableEntry* AET)
{
    register EdgeTableEntry *pWETE;
    register int inside = 1;
    register int isInside = 0;

    AET->nextWETE = NULL;
    pWETE = AET;
    AET = AET->next;
    while (AET)
    {
        if (AET->ClockWise)
            isInside++;
        else
            isInside--;

        if ((!inside && !isInside) ||
            ( inside &&  isInside))
        {
            pWETE->nextWETE = AET;
            pWETE = AET;
            inside = !inside;
        }
        AET = AET->next;
    }
    pWETE->nextWETE = NULL;
}


/*
 *     InsertionSort
 *
 *     Just a simple insertion sort using
 *     pointers and back pointers to sort the Active
 *     Edge Table.
 *
 */

static int
insertionSort(EdgeTableEntry* AET)
{
    register EdgeTableEntry *pETEchase;
    register EdgeTableEntry *pETEinsert;
    register EdgeTableEntry *pETEchaseBackTMP;
    register int changed = 0;

    AET = AET->next;
    while (AET)
    {
        pETEinsert = AET;
        pETEchase = AET;
        while (pETEchase->back->dda.x > AET->dda.x)
            pETEchase = pETEchase->back;

        AET = AET->next;
        if (pETEchase != pETEinsert)
        {
            pETEchaseBackTMP = pETEchase->back;
            pETEinsert->back->next = AET;
            if (AET)
                AET->back = pETEinsert->back;
            pETEinsert->next = pETEchase;
            pETEchase->back->next = pETEinsert;
            pETEchase->back = pETEinsert;
            pETEinsert->back = pETEchaseBackTMP;
            changed = 1;
        }
    }
    return(changed);
}


/*
 *     Clean up our act.
 */
static void
freeStorage(ScanLineListBlock* pSLLBlock)
{
    register ScanLineListBlock   *tmpSLLBlock;

    while (pSLLBlock)
    {
        tmpSLLBlock = pSLLBlock->next;
        delete pSLLBlock;
        pSLLBlock = tmpSLLBlock;
    }
}
