
//    Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpMgrGt.h 1.13 92/10/23"

#ifndef _DPMGRGT_H
#define _DPMGRGT_H

#include <xgl/xgl.h>
#include <xgli/DpMgr.h>
#include <hk_public.h>
#include "GtUtils.h"

typedef enum {
    DontCare,
    OddWord,
    EvenWord
} Alignment;
 

class XglDevice;
class XglDpDev;
class XglDrawable;

class XglDpMgrGt : public XglDpMgr {

    friend XglDpLibGt;
    friend XglDpCtx2dGt;
    friend XglDpCtx3dGt;
	friend XglDpCtxShareGt;
    friend XglDpDevGt;

public:

    XglDpMgrGt (); // constructor
    ~XglDpMgrGt(); // destructor

private:

    GtInfo gtInfo;
    unsigned lastCtxID, curCtxID;

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    XglDpDev* createDpDev (XglDevice*, Xgl_obj_desc*);
    void      inquire(XglDrawable*, Xgl_inquire*);

    void      post (int, int, const int*, int);

	void      post (Xgl_usgn32 opCode, Xgl_usgn32 size,
        const Xgl_usgn32 *data, Xgl_boolean goFlag);

    void      post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_i2d *items, Xgl_boolean goFlag);
    void      post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_color_i2d *items, Xgl_boolean goFlag);
    void      post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_f2d *items, Xgl_boolean goFlag);
    void      post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_color_f2d *items, Xgl_boolean goFlag);

    void      post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_f3d *items, Xgl_boolean goFlag);
    void      post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_color_f3d *items, Xgl_boolean goFlag);
    void      post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
        const Xgl_pt_normal_f3d *items, Xgl_boolean goFlag);

	// generic functions

	// Waits (if necessary) till nWords space are available
	// Returns TRUE if wrapped arounf circular buffer, else FALSE
	Xgl_boolean assureContigSpace (Xgl_usgn32 nWords);

	// Posts opCode according to align. Returns display list ptr.
	Xgl_usgn32 *postOpCode (Xgl_usgn32 opCode, Alignment align);

	void postMove (Hk_vertex *v);
	void postMove (Hk_rgb_vertex *v);
	void postDraw (Hk_vertex *v);
	void postDraw (Hk_rgb_vertex *v);
	void postPoint (Hk_vertex *v);
	void postPoint (Hk_rgb_vertex *v);

	void post (Xgl_usgn32 nItems, double *items);

	// Call at the end of the primitive
	void concludePrim (Xgl_boolean mustFlush);

	// Call to synchronize gt with the host (say after picking)
	void synchronize (void);
};


#endif  // _DPMGRGT_H
