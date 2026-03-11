/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpMgrCfb.cc	1.14	92/10/23 SMI"	/* SOURCE	*/


 
#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "DpMgrCfb.h" 
#include "DpDevCfb.h"
#include "xgli/DrawableXlib.h"
#include <X11/Xlib.h>
class XglDpDev;


#include <errno.h>
#include <sysent.h>

#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>

#include <sys/file.h>
#include <sys/mman.h>

#ifdef _SOLARIS1

#include <sun/fbio.h>
#include <sundev/cg6reg.h>
#include <sundev/cg8reg.h>

#ifdef PAGESIZE
#undef PAGESIZE
#endif

#define PAGESIZE	(getpagesize())

#else

#include <sys/fbio.h>
#include <sys/unistd.h>
#include <sys/cg6reg.h>

// Bug in 5.1 (mars) alpha 3.0:  <sys/ramdac.h> includes <sys/pixrect.h
// which doesn't exist.
// So don't #include <sys/cg8reg.h>
// which include <sys/ramdac.h>.
// we only use the CG8_VADDR_FB, so just define that:
#define CG8_VADDR_FB 0

#define PAGESIZE	(sysconf(_SC_PAGESIZE))

#endif

#define CLR_PLANES      2       /* cg4 color planes */
#define xglroundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))
#ifndef SHORT_PRODUCT
#ifdef sun
#define SHORT_PRODUCT(a, b)     ((short)(a) * (short)(b))
#else                        
#define SHORT_PRODUCT(a, b)     ((a) * (b))
#endif
#endif

/*
 * Each line (row) of the pixrect is padded to be a multiple
 * of this many bits
 */
#define SHORT_ALIGNMENT(w, d) \
        ( ((SHORT_PRODUCT(w, d) + (16-1)) >> 3) &~ 1)

const int MegaByte = 0x100000;

class XglRasterWin;

static char fb_name_8[] = "Sun:color-8";
static char fb_name_24[] = "Sun:color-24";

XglDpMgrCfb::XglDpMgrCfb(int fb_fd)
{
    struct  fbgattr	fb_gattr;
    Xgl_sgn32 		pagesize;	/* system mmap page size */
    Xgl_sgn32 		pageoffset;	/* offset of physaddr from page bdry */
    Xgl_sgn32 		physaddr;	/* adjusted physaddr */
    Xgl_usgn32		linebytes;	/* # bytes from one scan line to next */
    Xgl_usgn32		bytes;
    Xgl_usgn32		fb_width;
    Xgl_usgn32		fb_height;
    Xgl_usgn8*		fb_addr;
    Xgl_usgn32		offset_to_plane_group;
    
    pagesize = PAGESIZE;
    
    if (ioctl(fb_fd, FBIOGATTR, &fb_gattr) == -1) {
	// TODO error
	perror("XglDpMgrCfb::XglDpMgrCfb ioctl<1> failed");
	return;
    }
    switch (fb_gattr.real_type) {

      case FBTYPE_SUN3COLOR:	/* is 6; 8-bit, no overlay */
	fb_width    = fb_gattr.fbtype.fb_width;
	fb_height   = fb_gattr.fbtype.fb_height;
	bytes    = xglroundup(((fb_width + 1) & ~1) * fb_height, pagesize);
	physaddr   = CLR_PLANES *
	    xglroundup((((fb_width + 15) >> 3) &~ 1) * fb_height, pagesize);

	linebytes = fb_width;
	offset_to_plane_group = 0;
	fb_depth = 8;
	// printf("Is a CG4.\n");
	break;
	
      case FBTYPE_SUNFAST_COLOR:	/* is 12; GX family treat as dumb FB */
	// code lifted from gx/DpLibGx.cc
	struct fbtype  	fbtype ;
	struct fbgattr	fbgattr ;
	struct cg6_info	gxinfo;

	//Figure out what hardware configuration you have
	if(ioctl(fb_fd, FBIOGXINFO, &gxinfo) != -1) { // shouldn't fail
	    fb_width = gxinfo.accessible_width;
	    fb_height = gxinfo.accessible_height;
	    linebytes = gxinfo.line_bytes;
	    if(gxinfo.hdb_capable) {
		bytes = gxinfo.vmsize * 2 * MegaByte;
	    } else {
		bytes = gxinfo.vmsize * MegaByte;
	    }
	}
	else if( ioctl(fb_fd, FBIOGATTR, &fbgattr) != -1) {
	    linebytes = fb_width = fbgattr.fbtype.fb_width ;
	    fb_height = fbgattr.fbtype.fb_height ;
	    bytes = linebytes * fb_height;
	}
	else if( ioctl(fb_fd, FBIOGTYPE, &fbtype) != -1) {
	    linebytes = fb_width = fbtype.fb_width ;
	    fb_height = fbtype.fb_height ;
	    bytes = linebytes * fb_height;
	}
	
	pageoffset = CG6_VADDR_COLOR & (pagesize-1) ;
	physaddr = CG6_VADDR_COLOR - pageoffset ;
	bytes += pageoffset;
	offset_to_plane_group = 0;
	fb_depth = 8;
	// printf("IS a GX\n");
	break;

      case FBTYPE_MEMCOLOR:	/* cg8 dumb 24-bit w/ 1-bit overlay */
	Xgl_usgn32	ovlsize;
	
        fb_width    = fb_gattr.fbtype.fb_width;
	fb_height   = fb_gattr.fbtype.fb_height;

	ovlsize = xglroundup (SHORT_ALIGNMENT (fb_width, 1) *fb_height,
			   pagesize);
	bytes = ovlsize + ovlsize;
	offset_to_plane_group = bytes;
	bytes += xglroundup (SHORT_ALIGNMENT (fb_width, 32) * fb_height,
			  pagesize);
	physaddr  = CG8_VADDR_FB;

	linebytes = fb_width * 4;
	fb_depth = 32;
	// printf("Is a CG8.\n");

	break;
      default:
	// TODO error shouldn't get here
	;
    }	

    fb_addr = (Xgl_usgn8* ) mmap((caddr_t)0, (size_t)bytes,
				 PROT_READ | PROT_WRITE, MAP_SHARED,
				 fb_fd, physaddr);
    
    if(fb_addr == (Xgl_usgn8*)-1) {
	// TODO
	perror("XglDpMgrCfb::XglDpMgrCfb : mmap");
	return;
    }
    else {
	fb_addr += offset_to_plane_group;
	fbPixRect.reassign(fb_addr, fb_width, fb_height, fb_depth, linebytes);
    }
    
    

}

XglDpMgrCfb::~XglDpMgrCfb()
{
    
}




XglDpDev* XglDpMgrCfb::createDpDev(XglDevice* dev, Xgl_obj_desc*)
{
    TRACE("XglDpMgrCfb::createDpDev");

    XglDpDevCfb*	cfb = new XglDpDevCfb(this, (XglRasterWin*)dev);
    return (XglDpDev*)cfb;
}

void
XglDpMgrCfb::inquire(XglDrawable* drawable, Xgl_inquire* inq_info)
{
    TRACE("XglDpMgrXlib::inquire");
 
    if(fb_depth == 8)
        inq_info->name = fb_name_8;
    else if(fb_depth == 32)
        inq_info->name = fb_name_24;
 
    Xgl_X_window        user_win;
    drawable->getDescriptor((void*)&user_win);
 
    Display*            display = (Display *)user_win.X_display;
    Window              window = (Window)user_win.X_window;
    XWindowAttributes   w_attr;
 
    // First get properties of root window
    XGetWindowAttributes(display, DefaultRootWindow(display), &w_attr);
 
    inq_info->dga_flag = FALSE;
    inq_info->width = w_attr.width;
    inq_info->height = w_attr.height;
    inq_info->pt_type.pt_dim_2d = FALSE;
    inq_info->pt_type.pt_dim_3d = FALSE;
    inq_info->pt_type.pt_type_int = FALSE;
    inq_info->pt_type.pt_type_float = FALSE;
    inq_info->pt_type.pt_type_double = FALSE;
    inq_info->hlhsr_mode = XGL_HLHSR_NONE;
    inq_info->picking = XGL_INQ_SOFTWARE;
    inq_info->double_buffer = XGL_INQ_HARDWARE;
    inq_info->depth_cueing = XGL_INQ_SOFTWARE;
    inq_info->lighting = XGL_INQ_SOFTWARE;
    inq_info->shading = XGL_INQ_SOFTWARE;
    inq_info->hlhsr = XGL_INQ_SOFTWARE;
    inq_info->antialiasing = XGL_INQ_SOFTWARE;
    inq_info->maximum_buffer = 1;
    inq_info->db_buffer_is_copy = FALSE;

    // Get properties of user window
    XGetWindowAttributes(display, window, &w_attr);
    inq_info->depth = w_attr.depth;
    switch(w_attr.visual->c_class) {
        case StaticGray:
        case GrayScale:
        case StaticColor:
        case PseudoColor:
            inq_info->color_type.index = TRUE;
            inq_info->color_type.rgb = FALSE;
            inq_info->indexed_color = XGL_INQ_SOFTWARE;
            inq_info->true_color = XGL_INQ_SOFTWARE;
            break;
        case TrueColor:
        case DirectColor:
            inq_info->color_type.index = FALSE;
            inq_info->color_type.rgb = TRUE;
            inq_info->indexed_color = XGL_INQ_SOFTWARE;
            inq_info->true_color = XGL_INQ_HARDWARE;
            break;
        default:
            // TODO - error messasges
            break;
    }
}
