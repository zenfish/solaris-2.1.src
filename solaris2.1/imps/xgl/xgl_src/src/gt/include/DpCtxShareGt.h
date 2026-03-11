
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtxShareGt.h 1.4 92/10/23"

#ifndef _DPCTXSHAREGT_H
#define _DPCTXSHAREGT_H

class XglSysState;
class XglStrokeGroup;

typedef void (XglDpCtxShareGt::*ColCvt)(const Xgl_color *src, Hk_rgb *dst);
typedef void (XglDpCtxShareGt::*PointPoster)(const Xgl_pt_list *p);

class XglDpCtxShareGt {

public:
	XglSysState *sysSt;
	XglDpMgrGt  *hardware;
    XglDpDevGt  *dpDev;
	XglContext  *ctx;
	unsigned    id;
    ColorMode   colorMode;
	float 		*idx2Float;
	Xgl_usgn32 	updateStatus;

	XglDpCtxShareGt(XglDpDevGt *dev, XglContext *context);
	~XglDpCtxShareGt();

	int newFrame(void);
	int getPixel(Xgl_pt_i2d*, Xgl_color*l, Xgl_boolean*);
	int setPixel(Xgl_pt_i2d*, Xgl_color*);
	int setPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*);
	int setMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);

	void resetIdx2Float();

	ColCvt colCvt;
	void ccIdx8 (const Xgl_color*, Hk_rgb*);
	void ccIdx24 (const Xgl_color*, Hk_rgb*);
	void ccRgb8 (const Xgl_color*, Hk_rgb*);
	void ccRgb24 (const Xgl_color*, Hk_rgb*);

	Xgl_pt_type lastPointType;
	void setPostPtFunc(const Xgl_pt_type pType);
	PointPoster postPts;
	void posti2d  (const Xgl_pt_list *p);
	void postFi2d (const Xgl_pt_list *p);
	void postCi2d (const Xgl_pt_list *p);
	void posti2h  (const Xgl_pt_list *p);
	void postf2d  (const Xgl_pt_list *p);
	void postFf2d (const Xgl_pt_list *p);
	void postCf2d (const Xgl_pt_list *p);
	void postf2h  (const Xgl_pt_list *p);
	void postd2d  (const Xgl_pt_list *p);
	void postFd2d (const Xgl_pt_list *p);
	void postCd2d (const Xgl_pt_list *p);
	void postd2h  (const Xgl_pt_list *p);

	void handleChanges(
     	Xgl_usgn32 grp,  
     	Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke,
     	void (XglDpCtxShareGt::*hdlFunc)(Xgl_usgn32,
			const XglStrokeGroup*));

	void handleGeneralChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);

	void handleLineChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleSTextChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleATextChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleCurveChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleNurbsCurveChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleMarkerChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleEdgeChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handlePickChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleRasterChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleSurfFrontChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleSurfGeneralChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);
	void handleArcChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup *curStroke);

};

#endif  // _DPCTXSHAREGT_H
