
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTXPEX_H
#define _DPCTXPEX_H

#pragma ident	"@(#)DpCtxPex.h 1.5     92/10/23 SMI"

#include <X11/PEX5/PEXlib.h>
//#include "PEXlib.h"
#include "xgl/xgl.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"

class XglRasterWin;

// These are used by XglDpCtxPex::pexPrimSupport to determine if a given
// primitive is supported by the PEX server given the current state of 
// the XGL context. The flags for each primitive are defined in 
// UpdateTableMasks.h. (though I may need to define my own later...)
typedef enum {
    XGLI_PEX_LINE_SUPPORT,
    XGLI_PEX_MARKER_SUPPORT,
    XGLI_PEX_PGON_SUPPORT,
    XGLI_PEX_TEXT_SUPPORT,
    XGLI_PEX_ATEXT_SUPPORT,
    XGLI_PEX_NURB_CURVE_SUPPORT,
    XGLI_PEX_NURB_SURFACE_SUPPORT,
    XGLI_PEX_NUM_PRIM_SUPPORT 
} XglPexPrimSupport;

class XglDpCtxPex {
protected:
    XglDpCtxPex(XglContext*, XglRasterWin*);
    ~XglDpCtxPex();

    // Cached object handles
    XglContext*         baseCtx;       // cached Context, can be 2D or 3D
    XglRasterWin*       device;        // TODO: Do we need to cache this?
    GC                  gc;            // xlib graphics context

    // X window descriptor information
    Display*            display;       // pointer to X display
    int                 screen;        // X screen number
    Drawable            window;        // X window or drawable from server
    Visual*             visual;        // X Visual info
    Drawable*           pDrawBuf;      // pointer to DpDev's draw buffer
    Drawable*           pDisplayBuf;   // pointer to DpDev's draw buffer

    // PEX info
    PEXPipelineContext	pc;		// PEX Pipeline Context XID
    PEXRenderer		renderer;	// PEX renderer XID
    int			rdrState;	// current PEX renderer state

private:
    // is primitive supported on PEX server in current XGL context?
    Xgl_usgn16		pexPrimSupport[XGLI_PEX_NUM_PRIM_SUPPORT];


    // functions
protected:
    int		beginRendering();	// sets rendering state to PEXRendering

    // PEX support flags, used to quickly determine if a given primitive is
    // supported on the PEX server given the current XGL context. 
    // Thus, the DP can simply do:
    // 		if (pexSupportsPrim[XGLI_PEX_LINE_SUPPORT]) {
    //			// send data to server
    //		} else return 0; 	// render in software pipeline
    //
    // Note that the DP must update these flags if the xgl context changes.
    //
    void	setPexSupportFlags(XglPexPrimSupport prim) 
			{pexPrimSupport[prim] = 0xff;}
    void 	clrPexSupportFlag(XglPexPrimSupport prim, Xgl_usgn16 flag) 
			{pexPrimSupport[prim] &= ~flag;}
    void 	setPexSupportFlag(XglPexPrimSupport prim, Xgl_usgn16 flag) 
			{pexPrimSupport[prim] |= flag;}
    Xgl_usgn16	pexSupportsPrim(XglPexPrimSupport prim) 
			{return (pexPrimSupport[prim]==0xff);}

private:
    initPEXResources();		// creates PC et. al. with default values

};



#endif  /* _DPCTXPEX_H */
