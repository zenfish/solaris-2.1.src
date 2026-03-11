
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpDevGt.h 1.13 92/10/23"

#ifndef _DPDEVGT_H
#define _DPDEVGT_H

#include "xgli/DpDevWinRas.h"
#include "hk_public.h"

class XglDevice;
class XglDpMgrGt;
class XglRasterWin;
class XglSysState;
class XglDpCtx2d;
class XglDpCtx3d;
class XglContext2d;
class XglContext3d;
class XglCmap;


/* Planegroup ID's used in the Hawk specific portion of
 * the double buffer information structure DBINFO.
 * (cribbed from PHIGS' hws_xwin.c)
 */
 
#define GT_RED_A        0  /* Red buffer A */
#define GT_RED_B        1  /* Red buffer B */
#define GT_GREEN_A      2  /* Green buffer A */
#define GT_GREEN_B      3  /* Green buffer B */
#define GT_BLUE_A       4  /* Blue buffer A */
#define GT_BLUE_B       5  /* Blue buffer B */
#define GT_OVL_A        6  /* Overlay buffer A */
#define GT_OVL_B        7  /* Overlay buffer B */
#define GT_IMAGE_A      8  /* Image buffer A */
#define GT_IMAGE_B      9  /* Image buffer B */
 
#define GT_MAX_BUF 8    /* up to 8 8 bit indexed buffers available */
#define GT_MAX_BUF_32 2 /* 2 32 bit direct color buffers available */
#define GT_MAX_FCS 4    /* up to 4 sets of fast clear planes */
 
typedef struct wx_gt {
        char    gt_buf_pg[GT_MAX_BUF];  /* planegroup id for each buffer */
        char    gt_nfcs;                /* number fast clear sets allocated */
        char    gt_fcs[GT_MAX_FCS];     /* ids of fast clear sets allocated */
        char    gt_buf_fcs[GT_MAX_BUF]; /* fcs to use for each buffer */
        union {
            unsigned int  c_32[GT_MAX_BUF_32];
            unsigned char c_8[GT_MAX_BUF];
        } gt_fc_col;
} WX_GT;

#define DGA_GT(_dgawin) ((WX_GT *) (dga_win_dbinfop(_dgawin)->device_info))



class XglDpDevGt : public XglDpDevWinRas {

    friend XglDpMgrGt;
    friend XglDpCtx2dGt;
    friend XglDpCtx3dGt;
	friend XglDpCtxShareGt;

private:

    XglDpMgrGt    *hardware; //pointer to XglDpMgrGt class
    XglSysState   *sysSt;    //pointer to system state, for error handling
	XglRasterWin  *ras;		 //pointer to device
    const class XglDrawable*drawable;
    int		   winFd;
    int		   wid;	//window ID of this window
    WX_GT	   wx_gt;	//OpenWindows Extensions for GT

    XglCmap       *cMap;     //color map
    void          setCmap(XglCmap*);
    XglDpDevGt(XglDevice*, XglDpMgrGt*); // Constructor
    ~XglDpDevGt(void);             // Destructor

    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
	int copyBuffer(XglContext3d*,Xgl_bounds_i2d*,Xgl_pt_i2d*);
	int copyBuffer(XglContext2d*,Xgl_bounds_i2d*,Xgl_pt_i2d*);
	Xgl_accum_depth getAccumBufferDepth(void);
	void  setSwZBuffer(XglPixRectMem*);
    void  setSwAccumBuffer(XglPixRectMem*);
    void  syncRtnDevice(XglRasterWin*);	
	XglPixRectMem*  getSwZBuffer();
    XglPixRectMem*  getSwAccumBuffer();

    XglDpCtx3d* createDpCtx(XglContext3d*);
    XglDpCtx2d* createDpCtx(XglContext2d*);
    void reactToChanges(void);

    void activateDev(void);
};


#endif  // _DPDEVGT_H
