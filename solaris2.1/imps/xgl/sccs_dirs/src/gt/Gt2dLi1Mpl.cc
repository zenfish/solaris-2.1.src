

// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)Gt2dLi1Mpl.cc 1.4 92/10/15"

#include <xgl/xgl.h>
#include <xgli/PrimData.h>
#include <xgli/StrokeGroup.h>
#include <xgli/Context2d.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx2dGt.h" 
#include "GtUtils.h" 
#include "GtCode.h" 

#ifndef _SOLARIS1
#	include <memory.h>
#endif

//
// Device-pipelines Dependent LI1 Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//

#define Threshold	16

#define PointSize(typ)	((typ) & XGL__CLR ? \
	sizeof (Hk_rgb_vertex) : sizeof (Hk_vertex))

#define PointHSize(typ)	((typ) & XGL__CLR ? \
	sizeof (Hk_rgb_vertex_h) : sizeof (Hk_vertex_h))


int XglDpCtx2dGt::li1MultiPolyline(XglPrimData* pd)
{
    INTRACE("XglDpCtx2dGt::li1MultiPolyline");

	Xgl_usgn32 chBits;
    XglContext2d *ctx2d = (XglContext2d*)(XglDpCtxShareGt::ctx);
    const XglStrokeGroup *curStroke = ctx2d->getCurrentStroke();

    handleChanges (LineGroup, udTable.getLineGroup(),
        curStroke, &XglDpCtxShareGt::handleLineChanges);
    udTable.clearLineGroup (chBits);

    handleChanges (GeneralGroup, udTable.getGeneralGroup(),
        curStroke, &XglDpCtxShareGt::handleGeneralChanges);
    udTable.clearGeneralGroup (chBits);

    handleViewChanges ();

    hardware->curCtxID = id;


    Xgli_api_data *api_data = pd->getApiData();
    Xgli_api_point_data *p = &api_data->point_data;
    Xgl_pt_list *q = p->pt_lists, flagList;
	StreamState state;
	Xgl_usgn32 n;

	// init state
	state.append = FALSE;

    for (int i = 0; i < p->num_pt_lists; i++, q++) {
		if (q->num_pts > 0xFFFF) {
			// TODO:
			continue;
		}
		if (q->pt_type & XGL__FLG) {
			flagList = *q;
			state.pts = &flagList;
			n = q->num_pts;
			while (n = nextFlagSegment (&flagList, n))
				streamPoints (&state);
		}
		else {
			state.pts = q;
			streamPoints (&state);
		}
	}
	hardware->concludePrim (TRUE);
    OUTRACE("XglDpCtx2dGt::li1MultiPolyline Done");
    return TRUE;
}

Xgl_usgn32
XglDpCtx2dGt::nextFlagSegment (Xgl_pt_list *pl, Xgl_usgn32 nPts)
{
	// advance ptr to 1st flag - 1 vertex
	for (Xgl_pt_ptr_union p = pl->pts; nPts; nPts--) {
		if (pl->pt_type == XGL_PT_FLAG_I2D) {
			if ((p.flag_i2d + 1)->flag)
				break;
			p.flag_i2d++;
		}
		else if (pl->pt_type == XGL_PT_FLAG_F2D) {
			if ((p.flag_f2d + 1)->flag)
				break;
			p.flag_f2d++;
		}
		else if (pl->pt_type == XGL_PT_FLAG_D2D) {
			if ((p.flag_d2d + 1)->flag)
				break;
			p.flag_d2d++;
		}
	}
	pl->pts = p;
	// advance ptr to 1st ~flag - 1 vertex
	for (Xgl_usgn32 count = 0; nPts; nPts--, count++) {
		if (pl->pt_type == XGL_PT_FLAG_I2D) {
			if (!(p.flag_i2d + 1)->flag)
				break;
			p.flag_i2d++;
		}
		else if (pl->pt_type == XGL_PT_FLAG_F2D) {
			if (!(p.flag_f2d + 1)->flag)
				break;
			p.flag_f2d++;
		}
		else if (pl->pt_type == XGL_PT_FLAG_D2D) {
			if (!(p.flag_d2d + 1)->flag)
				break;
			p.flag_d2d++;
		}
	}
	// set numpts
	pl->num_pts = count;
	// return decremented nPts
	return nPts;
}

void
XglDpCtx2dGt::streamPoints (StreamState *s)
{
	Xgl_usgn32 need, format;

  for (;;) {
	if (!(s->append)) {
		if (s->pts->num_pts < Threshold) {
			need = s->pts->num_pts * PointHSize (s->pts->pt_type);
			need += 3; // 2: format, 1 opcode
			s->wrap = hardware->assureContigSpace (need);
			format = s->pts->pt_type & XGL__CLR ?
				HK_LINE_H_XYZ_RGB : HK_LINE_H_XYZ;
		    UpdateState (line_geom_format, HK_LINE_GEOM_FORMAT, format);
			s->prevFormat = format;
			s->opLoc = hardware->postOpCode (XGLI_DLX_OP_POLYLINE
				| s->pts->num_pts, DontCare);
			pointsH(s->pts);
			s->cumPts = s->pts->num_pts;
			s->append = TRUE;
			break;
		}
		else {
			need = s->pts->num_pts * PointSize (s->pts->pt_type) + 1;
			s->wrap = hardware->assureContigSpace (need);
			format = s->pts->pt_type & XGL__CLR ?
				HK_LINE_XYZ_RGB : HK_LINE_XYZ;
		    UpdateState (line_geom_format, HK_LINE_GEOM_FORMAT, format);
			s->opLoc = hardware->postOpCode (XGLI_DLX_OP_POLYLINE
				| s->pts->num_pts, DontCare);
			postPoints (s->pts);
			break;
		}
	}
	else { // Append points if possible
		// if cum pts + #pts < threshold && same pt format
		if ((s->cumPts + s->pts->num_pts) < Threshold) {
			format = s->pts->pt_type & XGL__CLR ? 
                   HK_LINE_H_XYZ_RGB : HK_LINE_H_XYZ;
			if (format != s->prevFormat) {
				*(s->opLoc) |= s->cumPts;
				s->append = FALSE;
				continue;
			}
			need = s->pts->num_pts * (PointSize (s->pts->pt_type) + 1);
			s->wrap = hardware->assureContigSpace (need);
			if (s->wrap) {
				*(s->opLoc) |= s->cumPts;
				s->append = FALSE;
				continue;
			}
			pointsH (s->pts);
			s->cumPts += s->pts->num_pts;
			*(s->opLoc) = XGLI_DLX_OP_POLYLINE | s->cumPts;
		}
		else {
			*(s->opLoc) = XGLI_DLX_OP_POLYLINE | s->cumPts;
			s->append = FALSE;
		}
	}
  }
}

