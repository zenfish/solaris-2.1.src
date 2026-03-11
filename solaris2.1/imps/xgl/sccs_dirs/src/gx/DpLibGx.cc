/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibGx.cc	1.24	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Drawable.h"
#include "xgli/Device.h"
#include "DpLibGx.h"
#include "DpMgrGx.h"
#include "DpDevGx.h"
#include "GxAddrs.h"
#include "GxRegs.h"

#include <fcntl.h> // for open()
#include <sys/types.h> // for mmap()
#include <sys/mman.h>  // for mmap()
#include <string.h> // for strcpy() 

#ifdef _SOLARIS1

#include <sys/ioctl.h> // for ioctl()
#include <sun/fbio.h>  // for ioctl()

//#ifdef XGL_CC21 //SC2.0.1 compiler
#define FBIOGXINFO	_IOR('F', 39, struct GxInfo)
//#else
//#define FBIOGXINFO	_IOR(F, 39, struct GxInfo)
//#endif
// for getpagesize
extern "C" int getpagesize();

#else  // otherwise SVR4 (__SVR4__)

#include <sysent.h>	// for SRV4 equivalent of getpagesize()
#include <unistd.h>    // for ioctl()
#include <sys/fbio.h> // for ioctl()

#endif

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


//
// Interface routine called after pipeline loading
//

XglPipeLib* xgl_create_PipeLib()
{
    TRACE("xgl_create_PipeLib() - XglDpLibGx");

    return new XglDpLibGx;
}


XglDpLibGx::~XglDpLibGx()
{
    TRACE("XglDpLibGx::~XglDpLibGx");
}


XglDpMgr*
XglDpLibGx::getDpMgr(Xgl_obj_type, XglDrawable* drawable)
{
	int	fd ;

	// I can only create one type of device, so I don't care about
	// Xgl_obj_type.

	// TODO: Add in multiple frame buffer handling

	const char*	fbname = drawable->getDeviceName() ;
	for(XglDpMgrGx* ptr = dpMgr; ptr != NULL; ptr = ptr->next)
	{
	  if( strcmp(ptr->fbname, fbname) == 0 )
	    return ptr ;
	}


	// Not found, create a new one, and link into list.

	ptr = new XglDpMgrGx;
	ptr->next = dpMgr ;
	dpMgr = ptr ;
    
	dpMgr->fbname = strdup(fbname) ;
	fd = drawable->getDevFd();
	if(fd == -1) { 
	    XGLI_ERROR((XglSysState*)NULL, 
		       XGL_ERROR_NONRECOVERABLE,
		       XGL_ERROR_RESOURCE,
		       "gx-3",
		       XGL_WIN_RAS, NULL, NULL); 
	    return NULL;
	}
	TRACE("device opened");

	// Mmap in gx registers and frame buffer:
	// note: "offset" field is used for cases where map addresses
	// are not a multiple of pagesize().  This does not happen for
	// any computer Sun currently makes, but who knows what the
	// future may bring.
	// TODO: this isn't entirely correct, because we'll be unmapping
	// "offset" too few bytes from each mapping, which will result in
	// an address-space leak.  Really need to save the offsets to
	// do this correctly.

	caddr_t gx_hardware; //pointer to memory-mapped gx hardware

	Xgl_sgn32 pagesize;	/* system mmap page size */
	Xgl_sgn32 pageoffset;	/* offset of physaddr from page bdry */
	Xgl_sgn32 physaddr;	/* adjusted physaddr */

#ifdef _SOLARIS1
	pagesize = getpagesize() ;
#else
	pagesize = sysconf(_SC_PAGESIZE);
#endif

	pageoffset = CG6_VADDR_FBCTEC & (pagesize-1) ;
	physaddr = CG6_VADDR_FBCTEC - pageoffset ;
	gx_hardware = mmap((caddr_t)0, (size_t)(CG6_FBCTEC_SZ+pageoffset),
		PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, physaddr) ;
	if(gx_hardware == (caddr_t)-1) {
	    XGLI_ERROR((XglSysState*)NULL, 
		       XGL_ERROR_NONRECOVERABLE,
		       XGL_ERROR_RESOURCE,
		       "gx-4",
		       XGL_WIN_RAS, NULL, NULL); 
	    return NULL;
	}
	TRACE("Gx hardware mapped");

	dpMgr->fbc = (GxAddr)(gx_hardware + pageoffset);
	dpMgr->tec = (GxAddr)(gx_hardware + pageoffset + CG6_TEC_POFF);
	TRACE("Gx registers mapped");

	//fbc contains address of GX config info
	dpMgr->gxConfig = (Xgl_usgn32 *)dpMgr->fbc; //points to config reg


	struct fbtype  fbtype ;
	struct fbgattr fbgattr ;
	GxInfo gxinfo;

	//Figure out what hardware configuration you have
	if(ioctl(fd, FBIOGXINFO, &gxinfo) != -1) { // shouldn't fail
	    dpMgr->fbWid = gxinfo.accessible_width;
	    dpMgr->fbHt = gxinfo.accessible_height;
	    dpMgr->linebytes = gxinfo.line_bytes;
	    // TODO: what's the right way to find out how much to map in?
	    if(gxinfo.hdb_capable) {
		dpMgr->hwDbuf = TRUE;
		dpMgr->fbSize = 8 * MegaByte;
	    } else {
		dpMgr->hwDbuf = FALSE;
		dpMgr->fbSize = MegaByte;
	    }
	}
	else if( ioctl(fd, FBIOGATTR, &fbgattr) != -1) {
	    dpMgr->linebytes = dpMgr->fbWid = fbgattr.fbtype.fb_width ;
	    dpMgr->fbHt = fbgattr.fbtype.fb_height ;
	    dpMgr->hwDbuf = FALSE ;
	    dpMgr->fbSize = dpMgr->linebytes*dpMgr->fbHt ;
	}
	else if( ioctl(fd, FBIOGTYPE, &fbtype) != -1) {
	    dpMgr->linebytes = dpMgr->fbWid = fbtype.fb_width ;
	    dpMgr->fbHt = fbtype.fb_height ;
	    dpMgr->hwDbuf = FALSE ;
	    dpMgr->fbSize = dpMgr->linebytes*dpMgr->fbHt ;
	}
	else {			// all ioctl's failed.  Should never happen.
	    static int xresolutions[] = {1024,1152,1280,1600} ;
	    static int yresolutions[] = {1024,900,1024,1280} ;

	    // Find the dimensions of the frame buffer

	    dpMgr->fbWid = xresolutions[(*dpMgr->gxConfig >> 11) & 0x3] ;
	    dpMgr->fbHt = yresolutions[(*dpMgr->gxConfig >> 11) & 0x3];
	    dpMgr->linebytes = dpMgr->fbWid ;
	    dpMgr->hwDbuf = FALSE ;
	    dpMgr->fbSize = dpMgr->linebytes * dpMgr->fbHt ; //get fb size
	}

	TRACE("Frame buffer Resolution and Size computed");


	pageoffset = CG6_VADDR_COLOR & (pagesize-1) ;
	physaddr = CG6_VADDR_COLOR - pageoffset ;
	gx_hardware = mmap((caddr_t)0, (size_t)(dpMgr->fbSize+pageoffset),
		PROT_READ | PROT_WRITE, MAP_SHARED, fd, physaddr) ;
	if(gx_hardware == (caddr_t)-1) {
	    XGLI_ERROR((XglSysState*)NULL,
		       XGL_ERROR_NONRECOVERABLE,
		       XGL_ERROR_RESOURCE,
		       "gx-5",
		       XGL_WIN_RAS, NULL, NULL);
	    munmap((caddr_t)dpMgr->fbc, GX_BLOCK); //unmap fbc
	    return NULL;
	}

	dpMgr->frameBuf = (Xgl_usgn8 *) (gx_hardware + pageoffset) ;
	dpMgr->frameBuf0 = dpMgr->frameBuf + RwOffsetFb0;
	dpMgr->frameBuf1 = dpMgr->frameBuf + RwOffsetFb1;
	dpMgr->dbFrameBuf = dpMgr->frameBuf; //if !dbuffed dbFrameBuf==frameBuf

	TRACE("Frame buffer mapped in");

	//Initialize frame buffer pixrect for Li3 3d support
	//TODO: should change during double buffering
	dpMgr->fbPixRect.reassign(dpMgr->frameBuf, 
				  dpMgr->fbWid, dpMgr->fbHt,
				  8, dpMgr->linebytes);

	//should this gx reset stuff be a member function? TODO
	
	dpMgr->waitforidle(); //Gx must be idle before loading these regs
	MiscReg misc ;

	misc.value = dpMgr->fbc[L_FBC_MISC];

	//same for all Gxs
	misc.gx.l_fbc_misc_data = L_FBC_MISC_DATA_COLOR8 ;
	misc.gx.l_fbc_misc_draw = L_FBC_MISC_DRAW_RENDER ;

	dpMgr->fbc[L_FBC_MISC] = misc.value ;

	//Class variables themselves are set in DpMgr constructor

	dpMgr->fbc[L_FBC_FCOLOR] = 0;
	dpMgr->fbc[L_FBC_BCOLOR] = 0;
	dpMgr->fbc[L_FBC_PLANEMASK] = 0;

	//Set up rasterop caching
	dpMgr->fbc[L_FBC_RASTEROP] =
	    L_FBC_ROP_PLANES_REG | //use planemask
	    L_FBC_ROP_PIXMASK_ONES | //set pixel mask to all ones
	    L_FBC_ROP_PAT_ONES | //set pattern mask to all ones
	    L_FBC_ROP_PGON_OVERLAP | //polygons can overlap
	    CG6_ROP_MAP(XGL_ROP_COPY); //compute the new rop value


	dpMgr->tec[L_TEC_CLIPCHECK] = L_TEC_CLIP_ENABLE;
//	    L_TEC_CLIP_XMIN | //x and y view planes are always clipped
//	    L_TEC_CLIP_XMAX | //in xgl, 2d or 3d.
//	    L_TEC_CLIP_YMIN |
//	    L_TEC_CLIP_YMAX;
	    

	if(dpMgr->hwDbuf) {
	    TRACE("GX+ front and back buffers determined");
	    dpMgr->frontBuf = (dpMgr->fbc[L_FHC_CONFIG] >> 9) & 0x1;
	}

	TRACE("GX initialized");

	return dpMgr;
}

//waitforidle() moved to include/DpMgrGx.h & inlined

int XglDpMgrGx::draw() 	// TODO: inline and/or macro
{
    Xgl_usgn32 status;
    if((status = fbc[L_FBC_DRAWSTATUS]) < 0) // if draw exception (top) bit set
	while(status & L_FBC_FULL) status = fbc[L_FBC_DRAWSTATUS];
    return(status); // return status (< 0 failed)
}

int XglDpMgrGx::blit()		// TODO: inline and/or macro
{
    Xgl_usgn32 status;
    if((status = fbc[L_FBC_BLITSTATUS]) < 0) //if blit exception (top) bit set
	while(status & L_FBC_FULL) status = fbc[L_FBC_BLITSTATUS];
    return(status); // return status (< 0 failed)
}

#ifdef XGL_DBG
void XglDpMgrGx::print()
{
   (void)fprintf(stderr,"Contents of XglDpMgrGx:\n");
   (void)fprintf(stderr,"fbc Registers Base Address: %x\n",(int)fbc);
   (void)fprintf(stderr,"tec Registers Base Address: %x\n",(int)tec);
   (void)fprintf(stderr,"Dumb Frame buffer Base Address: %x\n",(int)frameBuf);
   (void)fprintf(stderr,"Contents of Config register: %x\n",(int)*gxConfig);
}
#endif XGL_DBG
