/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBS_H
#define _XGLI_NURBS_H

#pragma ident	"@(#)Nurbs.h	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/NurbsData.h"

class XglContext;
class XglViewGrp3dItf;
class XglNuSurfGcache;
class XglNuCurveGcache;

class XglSwpNurbs {
  public:
	XglSwpNurbs(XglContext* ctx, void*, Xgl_boolean);
	~XglSwpNurbs(){};

	XglNuSurfGcache* setUsrData(XglNurbsSurfData*, Xgl_gcache_nurbs_mode,
				    Xgl_boolean);
	XglNuCurveGcache* setUsrData(XglNurbsCurveData*, Xgl_gcache_nurbs_mode,
				     Xgl_boolean);
	void tesselateSurf();
	void tesselateCurv();
	void displayGcacheCurve(void*);
	void displayGcacheSurf(void*);
	static void destroyGcacheCurve(void*);
	static void destroyGcacheSurf(void*);

  private: 
	XglNuSurfGcache* piecepatch;
        XglNuCurveGcache* piecespan;
	static Xgl_boolean initialized;
};


#endif  /* _XGLI_NURBS_H */
