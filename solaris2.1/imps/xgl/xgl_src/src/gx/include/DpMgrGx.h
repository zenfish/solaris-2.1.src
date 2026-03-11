/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPMGRGX_H
#define _XGLI_DPMGRGX_H

#pragma ident	"@(#)DpMgrGx.h	1.32	92/10/23 SMI"	/* SOURCE	*/

// XglDpMgrGx object.  There is one of these per physical device.  This
// object is created by the XglDpLibGx object.  This object holds all
// of the device-specific information such as FBC/TEC/FB mappings and
// so on.


#include "xgli/DpMgr.h"
#include "xgli/PixRectMemAssigned.h"
#include "GxCachedData.h"
#include "DpDevGx.h" //for inline render buffer
#include "GxRegs.h" //for inline draw(), blit(), waitforidle()
#include "GxMac.h" //for inline setFcolor, setPlanemask, set*Rop

//Macros until braindead C++ compiler inlines this stuff
//assume status is an int*. fbc points to fbc registers (GxAddr)
#define XGLI_GX_DRAW(fbc,status) \
     if((*status = (int)fbc[L_FBC_DRAWSTATUS]) < 0) \
         while(*status & L_FBC_FULL) *status = (int)fbc[L_FBC_DRAWSTATUS]; \

#define XGLI_GX_BLIT(fbc,status) \
     if((*status = (int)fbc[L_FBC_BLITSTATUS]) < 0) \
         while(*status & L_FBC_FULL) *status = (int)fbc[L_FBC_DRAWSTATUS]; \
     

// FBC rasterop values indexed by XGL rasterop

static const Xgl_usgn32 OPAQUE_ROP =
  L_FBC_ROP_PLANES_REG |
  L_FBC_ROP_PIXMASK_ONES |
  L_FBC_ROP_PAT_ONES |
  L_FBC_ROP_PGON_OVERLAP;

static const Xgl_usgn32 STIPPLE_ROP =
  L_FBC_ROP_PLANES_REG |
  L_FBC_ROP_PIXMASK_ONES |
  L_FBC_ROP_PAT_REG |
  L_FBC_ROP_PGON_OVERLAP;

//TODO: comments describing this
static const Xgl_usgn32 GxOpaqueRops[16] = {
  OPAQUE_ROP | 0<<12 | 0<<8 | 0<<6 | 0<<2,
  OPAQUE_ROP | 0<<12 | 0<<8 | 1<<6 | 1<<2,
  OPAQUE_ROP | 0<<12 | 0<<8 | 2<<6 | 2<<2,
  OPAQUE_ROP | 0<<12 | 0<<8 | 3<<6 | 3<<2,
  OPAQUE_ROP | 4<<12 | 4<<8 | 0<<6 | 0<<2,
  OPAQUE_ROP | 4<<12 | 4<<8 | 1<<6 | 1<<2,
  OPAQUE_ROP | 4<<12 | 4<<8 | 2<<6 | 2<<2,
  OPAQUE_ROP | 4<<12 | 4<<8 | 3<<6 | 3<<2,
  OPAQUE_ROP | 8<<12 | 8<<8 | 0<<6 | 0<<2,
  OPAQUE_ROP | 8<<12 | 8<<8 | 1<<6 | 1<<2,
  OPAQUE_ROP | 8<<12 | 8<<8 | 2<<6 | 2<<2,
  OPAQUE_ROP | 8<<12 | 8<<8 | 3<<6 | 3<<2,
  OPAQUE_ROP | 0xc<<12 | 0xc<<8 | 0<<6 | 0<<2,
  OPAQUE_ROP | 0xc<<12 | 0xc<<8 | 1<<6 | 1<<2,
  OPAQUE_ROP | 0xc<<12 | 0xc<<8 | 2<<6 | 2<<2,
  OPAQUE_ROP | 0xc<<12 | 0xc<<8 | 3<<6 | 3<<2,
} ;

//TODO: comments describing this
static const Xgl_usgn32 GxStippleRops[16] = {
  STIPPLE_ROP | 0<<12 | 0<<8 | 0<<6 | 0<<2 | 0x2222,
  STIPPLE_ROP | 0<<12 | 0<<8 | 1<<6 | 1<<2 | 0x2222,
  STIPPLE_ROP | 0<<12 | 0<<8 | 2<<6 | 2<<2 | 0x2222,
  STIPPLE_ROP | 0<<12 | 0<<8 | 3<<6 | 3<<2 | 0x2222,
  STIPPLE_ROP | 4<<12 | 4<<8 | 0<<6 | 0<<2 | 0x2222,
  STIPPLE_ROP | 4<<12 | 4<<8 | 1<<6 | 1<<2 | 0x2222,
  STIPPLE_ROP | 4<<12 | 4<<8 | 2<<6 | 2<<2 | 0x2222,
  STIPPLE_ROP | 4<<12 | 4<<8 | 3<<6 | 3<<2 | 0x2222,
  STIPPLE_ROP | 8<<12 | 8<<8 | 0<<6 | 0<<2 | 0x2222,
  STIPPLE_ROP | 8<<12 | 8<<8 | 1<<6 | 1<<2 | 0x2222,
  STIPPLE_ROP | 8<<12 | 8<<8 | 2<<6 | 2<<2 | 0x2222,
  STIPPLE_ROP | 8<<12 | 8<<8 | 3<<6 | 3<<2 | 0x2222,
  STIPPLE_ROP | 0xc<<12 | 0xc<<8 | 0<<6 | 0<<2 | 0x2222,
  STIPPLE_ROP | 0xc<<12 | 0xc<<8 | 1<<6 | 1<<2 | 0x2222,
  STIPPLE_ROP | 0xc<<12 | 0xc<<8 | 2<<6 | 2<<2 | 0x2222,
  STIPPLE_ROP | 0xc<<12 | 0xc<<8 | 3<<6 | 3<<2 | 0x2222,
} ;

//TODO: comments describing this
static const Xgl_usgn32 GxOpaqueStippleRops[16] = {
  STIPPLE_ROP | 0<<12 | 0<<10 | 0<<8 | 0<<6 | 0<<2 | 0<<2 | 0,
  STIPPLE_ROP | 0<<12 | 0<<10 | 1<<8 | 1<<6 | 0<<2 | 1<<2 | 1,
  STIPPLE_ROP | 0<<12 | 0<<10 | 2<<8 | 2<<6 | 0<<2 | 2<<2 | 2,
  STIPPLE_ROP | 0<<12 | 0<<10 | 3<<8 | 3<<6 | 0<<2 | 3<<2 | 3,
  STIPPLE_ROP | 4<<12 | 4<<10 | 4<<8 | 0<<6 | 4<<2 | 0<<2 | 0,
  STIPPLE_ROP | 4<<12 | 4<<10 | 5<<8 | 1<<6 | 4<<2 | 1<<2 | 1,
  STIPPLE_ROP | 4<<12 | 4<<10 | 6<<8 | 2<<6 | 4<<2 | 2<<2 | 2,
  STIPPLE_ROP | 4<<12 | 4<<10 | 7<<8 | 3<<6 | 4<<2 | 3<<2 | 3,
  STIPPLE_ROP | 8<<12 | 8<<10 | 8<<8 | 0<<6 | 8<<2 | 0<<2 | 0,
  STIPPLE_ROP | 8<<12 | 8<<10 | 9<<8 | 1<<6 | 8<<2 | 1<<2 | 1,
  STIPPLE_ROP | 8<<12 | 8<<10 | 0xa<<8 | 2<<6 | 8<<2 | 2<<2 | 2,
  STIPPLE_ROP | 8<<12 | 8<<10 | 0xb<<8 | 3<<6 | 8<<2 | 3<<2 | 3,
  STIPPLE_ROP | 0xc<<12 | 0xc<<10 | 0xc<<8 | 0<<6 | 0xc<<2 | 0<<2 | 0,
  STIPPLE_ROP | 0xc<<12 | 0xc<<10 | 0xd<<8 | 1<<6 | 0xc<<2 | 1<<2 | 1,
  STIPPLE_ROP | 0xc<<12 | 0xc<<10 | 0xe<<8 | 2<<6 | 0xc<<2 | 2<<2 | 2,
  STIPPLE_ROP | 0xc<<12 | 0xc<<10 | 0xf<<8 | 3<<6 | 0xc<<2 | 3<<2 | 3,
} ;


//Offsets to Read and Write Buffer 0 and R/W Buffer 1 for dbuffed Gx+
const Xgl_usgn32 RwOffsetFb0 = 0x400000;
const Xgl_usgn32 RwOffsetFb1 = 0x600000;

class XglDevice;
class XglDpDev;
class XglTransform;
class XglPipeCtx;
class XglDpCtxGx;

typedef struct { // info obtained from FBIOGXINFO
    Xgl_usgn16 accessible_width;  // accessable bytes in scanline
    Xgl_usgn16 accessible_height; // number of accessable scanlines
    Xgl_usgn16 line_bytes;  // number of bytes/scanline(may != accessable_width)
    Xgl_usgn16 hdb_capable; // has hardware double buffering capability
    Xgl_usgn16 vmsize;     // MB of video memory (2, 4, etc.)
    Xgl_usgn16 pad0;       // future expansion
    Xgl_usgn32 pad1;       // future expansion
} GxInfo;


#ifdef XGL_CC21 //This typedef to eliminate tiresome volatile warning messages
typedef Xgl_usgn32 *GxAddr; //Variable is an address to mem-mapped gx h/w
#else //otherwise, it should be fixed
typedef volatile Xgl_usgn32 *GxAddr; //Variable is an address to mem-mapped gx h/w
#endif

const int MegaByte = 0x100000; // 1 Megabyte
const int GX_OFFSET = 0x1000; // offset for gx (?)
const int GX_BLOCK = 0x2000; //size of gx address space to mmap
const int GX_PBASE = 0x70000000; //base of gx address space

// derived constants
const int GX_PADDR_FBC = GX_PBASE; //parameterize this TODO
const int GX_PADDR_TEC = GX_PBASE + GX_OFFSET; //parameterize this TODO
const int GX_PADDR_DFB = GX_PBASE + 11 * GX_OFFSET; //parameterize this TODO

// Hardware configuration information is stored here and the registers
// (FBC & TEC) and frame buffer are mmapped in when an inquire or create
// happens. Further inquires and creates simply look up already stored
// info. A destroy unmmaps, but leaves the data intact. A state flag keeps
// track of what has happened so far.

class XglDpMgrGx : public XglDpMgr {
    friend XglDpLibGx;
public:
#ifdef XGL_INTERNAL
  ////////////////////////
  // Internal Functions //
  ////////////////////////

    Xgl_boolean	getHwDbuf() {return hwDbuf;}
    Xgl_boolean getIsLsc() {return isLsc;}
    GxAddr	getFbc(){return fbc;}
    GxAddr	getTec(){return tec;}
    Xgl_usgn8*	getFrameBuf(){return frameBuf;}
    Xgl_usgn32 	getFrontBuf(){return frontBuf;} //which buffer is front (for dbuf)
    Xgl_sgn32	getFbWid() {return fbWid;}
    Xgl_sgn32	getFbHt() {return fbHt;}
    Xgl_sgn32	getLinebytes() {return linebytes;}

      // wait for Gx to become idle by spinning on status register
    void	waitforidle();	// TODO: inline
      // read draw status and return < 0 if failed
    int		draw();		// TODO: inline
      // read blit status and return < 0 if failed
    int		blit();		// TODO: inline
    GxAddr	fbc; // frame buffer controller registers
    GxAddr	tec; // transformation engine registers
    Xgl_usgn8	*frameBuf; // dumb frame buffer base address
    Xgl_usgn8	*dbFrameBuf; //double buffer current frame buffer address
    Xgl_usgn8	*frameBuf0; //base address to double buffer 0 (frameBuf + 0x400000)
    Xgl_usgn8	*frameBuf1; //base address to double buffer 1 (frameBuf + 0x600000)
    XglPixRectMem* getFbPixRect() {return &fbPixRect;} //return frame buffer PixRect
    XglDpMgrGx(); //constructor; basic initialization in here
    ~XglDpMgrGx();

    //Set and get a pointer to last drawable used; this is so
    //we can use clipChanged() correctly. (clipChanged() only works
    //on a given drawable/device matching. Rendering to more than 1
    //device requires tracking the last drawable you looked at.
    XglDrawable* getLastDrawable() {return lastDrawable;}
    void	 setLastDrawable(XglDrawable* draw) {lastDrawable = draw;}

    //Set and get a pointer to last dpCtx used. This allows us to
    //update attributes properly
    XglDpCtxGx* getLastDpCtx() {return lastDpCtx;}
    void        setLastDpCtx(XglDpCtxGx* ldpctx) {lastDpCtx = ldpctx;}

    void setBuffs(Xgl_usgn32 buf){buffs = buf;} //set current buffers drawn
    Xgl_usgn32	getBuffs() {return buffs;} //get current buffers drawn

    //The followin is used for h/w dbuffering on Gx+.
    //The Gx+ uses *copy* to dbuff, so a buffer is destroyed
    //when it is switched. 


    //Functions used to update Gx registers (lazy update)

    inline void restoreGxStatus(Xgl_usgn32); //restore after exception
    inline void setRawRop(Xgl_usgn32); //update Gx raster-op
    inline void setLineRop(Xgl_rop_mode); //update Gx raster-op
    inline void setSurfRop(Xgl_rop_mode); //update Gx raster-op
    inline void setBlitRop(Xgl_rop_mode); //update Gx raster-op
    inline void setOpaqueRop(Xgl_rop_mode); //Opaque Rop (?)
    inline void setStippleRop(Xgl_rop_mode); //Stipple Rop
    inline void setOStippleRop(Xgl_rop_mode); //Opaque Stipple Rop
    inline void setPlaneMask(Xgl_usgn32); //update Gx plane mask
    inline void setFcolor(Xgl_usgn32); //update Gx foreground color
    inline void setBcolor(Xgl_usgn32); //update Gx background color
    inline void setRenderMode(Xgl_render_mode, XglDpDevGx*); //render buffer
    inline void setZclip(Xgl_clip_planes, Xgl_usgn32&); //3d only function

#endif /* XGL_INTERNAL */

private:
    XglDpMgrGx	*next ;

    //Li3 3d PixRect support
    XglPixRectMemAssigned	fbPixRect; //gx frame buffer PixRect

    //Current state of Gx; used for lazy update of hardware
    Xgl_usgn32 planemask; //current planemask in GX
    Xgl_usgn32 rasterop; //current rop loaded in GX (xgl form)
    Xgl_usgn32 fcolor; //current foreground color in GX
    Xgl_usgn32 bcolor; //current background color in GX
    Xgl_usgn32 buffs; //buffers to write to (Gx hardware numbers 0,1,2,3)
    Xgl_clip_planes teczclip; //state of hardware z clipping in TEC

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpDev* createDpDev(XglDevice*, Xgl_obj_desc* bkstore = NULL);
    virtual void inquire(XglDrawable*, Xgl_inquire*);

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
//    virtual XglDpDev* createDpDev(XglDevice*);

    //Xgl-2.0 leftovers
    Cg6_cached_data cached_data; //temp struct; will 3.0ify it latter TODO
    //do we need a base address for unmapping?

    Xgl_boolean isLsc; //is this a single chip Gx? (different misc reg format)
    Xgl_sgn32 fbWid; //width of frame buffer
    Xgl_sgn32 linebytes; //# bytes in a hor line ( > width if dbl buffed)
    Xgl_sgn32 fbHt;  // height of frame buffer
    Xgl_usgn32 fbSize; // size of dumb frame buffer
    Xgl_usgn32 *gxConfig; // type of gx we're connected to

    Xgl_boolean hwDbuf; // can we do hardware doublebuffering? 
    XglDrawable* lastDrawable; //last drawable we used
    XglDpCtxGx*  lastDpCtx; //last DpCtx we used

    Xgl_usgn32	frontBuf; //buffer always displayed by Gx+ (set by W/S)
    char	*fbname ;

    void print();
};

//Inline functions here

//Non-lazy update of z clipping planes. Should be called by each
//3d primitive that uses the TEC

inline void XglDpMgrGx::setZclip(Xgl_clip_planes zclip, Xgl_usgn32& cplanes)
{
    register Xgl_usgn32 clip; //for loading TEC

    zclip &= (XGL_CLIP_ZMIN | XGL_CLIP_ZMAX); //only care about z planes

    if(zclip != teczclip) { //update only if they differ
	//get current clip mask (with z part masked out)
	clip = (tec[L_TEC_CLIPCHECK] & ~(L_TEC_CLIP_ZMIN | L_TEC_CLIP_ZMAX));
	clip |= (zclip & XGL_CLIP_ZMIN) ? 
	    L_TEC_CLIP_ZMIN : 0; //load zmin if it's set
	clip |= (zclip & XGL_CLIP_ZMAX) ? 
	    L_TEC_CLIP_ZMAX : 0; //load zmax if it's set
	tec[L_TEC_CLIPCHECK] = clip; //load new z values
	cplanes = clip; //cache the result
	teczclip = zclip; //update cached values
    }
}

inline void XglDpMgrGx::waitforidle()
{
    while(fbc[L_FBC_STATUS] & L_FBC_BUSY);
}

//update draw buffer
inline void XglDpMgrGx::setRenderMode(Xgl_render_mode mode, XglDpDevGx* dpdev)
{
    if(mode != XGL_RENDER_NONE) { //if XGL_RENDER_NONE, don't do anything
	if(dpdev->getDbufWin() > 1) { //if double buffered
	    register Xgl_usgn32 front = getFrontBuf();
	    register Xgl_usgn32 back = (front == 0) ? 1 : 0;
	    MiscReg misc; //get misc register value
	    misc.value = fbc[L_FBC_MISC];
	    switch(mode) {
	    case XGL_RENDER_DISPLAY_BUFFER: //render to "front" buffer
		if(front != getBuffs()) { //if not already doing so
		    switch(front) {
		    case 0: //front is 0
			misc.gx_lsc.l_fbc_misc_bwrite0 = 
			    L_FBC_MISC_BWRITE0_ENABLE;
			misc.gx_lsc.l_fbc_misc_bwrite1 =
			    L_FBC_MISC_BWRITE1_DISABLE;
			break;
		    case 1: //front is 1
			misc.gx_lsc.l_fbc_misc_bwrite0 =
			    L_FBC_MISC_BWRITE1_ENABLE;
			misc.gx_lsc.l_fbc_misc_bwrite1 =
			    L_FBC_MISC_BWRITE0_DISABLE;
			break;
		    }
		    setBuffs(front); //save latest state
		}
		break;
	    case XGL_RENDER_DRAW_BUFFER:
		if(back != getBuffs()) {
		    switch(back) {
		    case 0: //back is 0
			misc.gx_lsc.l_fbc_misc_bwrite0 =
			    L_FBC_MISC_BWRITE0_ENABLE;
			misc.gx_lsc.l_fbc_misc_bwrite1 =
			    L_FBC_MISC_BWRITE1_DISABLE;
			break;
		    case 1: //back is 1
			misc.gx_lsc.l_fbc_misc_bwrite0 = 
			    L_FBC_MISC_BWRITE1_ENABLE;
			misc.gx_lsc.l_fbc_misc_bwrite1 = 
			    L_FBC_MISC_BWRITE0_DISABLE;
			break;
		    }
		    setBuffs(back); //save latest state
		}
		break;
	    case (XGL_RENDER_DISPLAY_BUFFER | XGL_RENDER_DRAW_BUFFER):
		if(getBuffs() != 3) {
		    misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_ENABLE;
		    misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_ENABLE;
		    setBuffs(3); //save latest state
		}
		break;
	    }
	    waitforidle();
	    fbc[L_FBC_MISC] = misc.value;
	}
    }
}

//Inline functions here


//Restore Fbc and Tec to usable condition after a TEC exception
inline void XglDpMgrGx::restoreGxStatus(Xgl_usgn32 tec_clip)
{
    TRACE("XglDpMgrGx::restoreGxStatus");
    tec[L_TEC_CLIPCHECK] = tec_clip;
    fbc[L_FBC_CLIPCHECK] = 0;
    if(fbc[L_FBC_STATUS] & L_FBC_ACC_OVERFLOW) {
	waitforidle();
	fbc[L_FBC_STATUS] = L_FBC_ACC_CLEAR;
    }
    fbc[L_FBC_FCOLOR] = fcolor;
}

//Update Gx foreground color if it differs from color needed.
//Inline, and fbc given, so it happens fast
inline void XglDpMgrGx::setFcolor(Xgl_usgn32 color)
{
    TRACE("XglDpMgrGx::setFcolor");
    if(color != fcolor) {
	fbc[L_FBC_FCOLOR] = color;
	fcolor = color;
    } //otherwise, do nothing
}

//Update Gx background color if it differs from color needed.
//Inline, and fbc given, so it happens fast
inline void XglDpMgrGx::setBcolor(Xgl_usgn32 color)
{
    TRACE("XglDpMgrGx::setBcolor");
    if(color != bcolor) {
	waitforidle();
	fbc[L_FBC_BCOLOR] = color;
	bcolor = color;
    } //otherwise, do nothing
}

inline void XglDpMgrGx::setPlaneMask(Xgl_usgn32 mask)
{
    TRACE("XglDpMgrGx::setPlaneMask");
    if(mask != planemask) { //if mask is the same, do nothing
	waitforidle(); //must be idle before writing
	fbc[L_FBC_PLANEMASK] = mask;
	planemask = mask;
    }
}

//Set the Gx RASTEROP register to the appropriate operation
inline void XglDpMgrGx::setRawRop(Xgl_usgn32 raw_rop)
{
    TRACE("XglDpMgrGx::setRawRop");

    if(raw_rop != rasterop) { //if something changed
	rasterop = raw_rop; //update "previous" rop, for next call
	waitforidle();
	fbc[L_FBC_RASTEROP] = raw_rop;
    }
}

//Set the Gx RASTEROP register to the appropriate line render operation
inline void XglDpMgrGx::setLineRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setLineRop");

    register Xgl_usgn32 gxrop = 
	    L_FBC_ROP_PLANES_REG | //use planemask
	    L_FBC_ROP_PIXMASK_ONES | //set pixel mask to all ones
	    L_FBC_ROP_PAT_ONES | //set pattern mask to all ones
	    L_FBC_ROP_PGON_OVERLAP | //thin lines visible
	    CG6_ROP_MAP(newrop); //compute the new rop value for blit

    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop;
    }
}

//Set the Gx RASTEROP register to the appropriate surface render operation
inline void XglDpMgrGx::setSurfRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setSurfRop");

    register Xgl_usgn32 gxrop = 
	    L_FBC_ROP_PLANES_REG | //use planemask
	    L_FBC_ROP_PIXMASK_ONES | //set pixel mask to all ones
	    L_FBC_ROP_PAT_ONES | //set pattern mask to all ones
	    L_FBC_ROP_PGON_NON_OVER | //polygons aren't wrapped
	    CG6_ROP_MAP(newrop); //compute the new rop value

    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop;
    }
}

//Set the Gx RASTEROP register to the appropriate blit operation
inline void XglDpMgrGx::setBlitRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setBlitRop");

    register Xgl_usgn32 gxrop = 
	    L_FBC_ROP_PLANES_REG | //use planemask
	    L_FBC_ROP_PIXMASK_ONES | //set pixel mask to all ones
	    L_FBC_ROP_PAT_ONES | //set pattern mask to all ones
	    L_FBC_ROP_PGON_OVERLAP | //polygons can't overlap
	    CG6_ROP_MAP_ROP(newrop); //compute the new rop value for blit

    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop;
    }
}



//Set the Gx RASTEROP register to Stipple Rop
inline void XglDpMgrGx::setOpaqueRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setOpaqueRop");
    register Xgl_usgn32 gxrop = GxOpaqueRops[newrop];
    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop; //compute the new rop value
    }
}

//Set the Gx RASTEROP register to Stipple Rop
inline void XglDpMgrGx::setStippleRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setStippleRop");
    register Xgl_usgn32 gxrop = GxStippleRops[newrop];
    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop; //compute the new rop value
    }
}

//Set the Gx RASTEROP register to Opaque Stipple Rop
inline void XglDpMgrGx::setOStippleRop(Xgl_rop_mode newrop)
{
    TRACE("XglDpMgrGx::setOpaqueStippleRop");
    register Xgl_usgn32 gxrop = GxOpaqueStippleRops[newrop];
    if(gxrop != rasterop)
       { //if something changed
	rasterop = gxrop; //update "previous" rop, for next call

	waitforidle();
	fbc[L_FBC_RASTEROP] = gxrop;
    }
}




#endif  /* _XGLI_DPMGRGX_H */
