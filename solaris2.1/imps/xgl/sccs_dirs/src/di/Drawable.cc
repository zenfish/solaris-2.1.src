/*

 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Drawable.cc	1.47	92/10/23 SMI"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef	_SOLARIS1
#include <sun/fbio.h>
#else
#include <unistd.h>
#include <sys/fbio.h>
#endif

#include "xgli/Drawable.h"
#include "xgli/DrawableFb.h"
#include "xgli/DrawableXlib.h"
#include "xgli/DrawableClient.h"
#include "xgli/DrawableMem.h"
#include "xgli/DrawableSvr.h"
#include "xgli/DrawableRtn.h"
#include "xgli/GlobalState.h"
#include "xgli/XServer.h"
#include "xgli/RasterWin.h"
#include "xgli/utils.h"


//
// Constructors
//

XglDrawable::XglDrawable(XglDevice *dev)
{
    TRACE("XglDrawable::XglDrawable");

    lockType = DR_LK_NONE ;
    drawclass = DRW_WIN_RAS ;
    type = XGL_WIN_NONE ;
    device = dev ;
    clipFlag = TRUE ;
    wsClipList.num_irects = 0 ;
    wsClipList.rects = NULL ;
    userClipList.num_irects = 0 ;
    userClipList.rects = NULL ;
    mergeClipList.num_irects = 0 ;
    mergeClipList.rects = NULL ;
    clipsrc = DR_CL_NONE ;
    clipStatus = DRW_OBSCURED ;
    windowDepth = 0;
    CursorRopFunc = NULL ;
}


//
// Destructor
//

XglDrawable::~XglDrawable()
{
    TRACE("XglDrawable::~XglDrawable");

    XGLI_DELETE_ARRAY(wsClipList.rects);
    XGLI_DELETE_ARRAY(mergeClipList.rects);
}


//
//  Internal Functions
//


#define TOKEN_EOF	1
#define TOKEN_INVALID	2
#define TOKEN_NUMBER	3
#define TOKEN_NAME	4

int
XglDrawable::getToken(FILE* infile, char* string, int* currentline)
{
    char letter;

    while (1) {
	letter= getc(infile);

	if (letter=='#') {
		// skip over comments , comment goes to end of line
	    do {
		letter=getc(infile);
	    } while ((letter!='\n') && (letter != EOF));
	    if (letter==EOF)
		return TOKEN_EOF;

		// increment the line number
	    (*currentline)++;

	} else if (letter==EOF) {
	    return TOKEN_EOF;

	} else if (isspace(letter)) {
		// skip over white space
		// note any carriage returns
	    if (letter=='\n')
		(*currentline)++;

	} else if (isdigit(letter)) {
		// parse a number (storing the number in string)
	    do {
		*string++ = letter;
	    } while (isdigit(letter=getc(infile)));
	    ungetc(letter,infile);
	    *string= NULL;
	    return TOKEN_NUMBER;

	} else if (isalpha(letter)) {
		// parse a name (storing the name in string)
	    do {
		*string++ = letter;
	    } while (isalnum(letter=getc(infile)));
	    ungetc(letter,infile);
	    *string= NULL;
	    return TOKEN_NAME;

	} else {
		// invalid character in stream
	    return TOKEN_INVALID;
	}
    }
}

// 
// const int
// RealTypeToPipeName(char* file_name, int real_type, char* pipe_name)
//
// file_name - the name of the configuration file
// real_type - the integer frame buffer type
// pipe_name - a space for the pipeline name to be stored for returning
//
// RETURN:  -2 = file not found
//          -1 = no pipeline for type requested
//           0 = pipeline was available
//          >0 = error in the file at this line number
//
//
const int
XglDrawable::realTypeToPipeName(char* file_name, int real_type, char* pipe_name) const
{
    FILE*	infile;
    int		current_line = 1;
    char	real_type_string[100];
    char	pipe_name_string[100];

		// open the file
    infile = fopen(file_name,"r");
    if (!infile)
	return(-2);	// file not found

    while (1) {
	switch (getToken(infile, real_type_string, &current_line)) {
	  case TOKEN_EOF:
#ifdef XGL_DBG
	    fprintf(stderr,"Type is not in configuration file\n");
#endif
	    fclose(infile);
	    return(-1);
	  case TOKEN_INVALID:
#ifdef XGL_DBG
	    fprintf(stderr,"Lexical error in configuration file\n");
#endif
	    fclose(infile);
	    return current_line;
	  case TOKEN_NAME:
#ifdef XGL_DBG
	    fprintf(stderr,"Syntax error in configuration file (expected number token)\n");
#endif
	    fclose(infile);
	    return current_line;
	  case TOKEN_NUMBER:
	    switch (getToken(infile, pipe_name_string, &current_line)) {
	      case TOKEN_INVALID:
#ifdef XGL_DBG
		fprintf(stderr,"Lexical error in configuration file\n");
#endif
		fclose(infile);
		return current_line;
	      case TOKEN_NUMBER:
#ifdef XGL_DBG
		fprintf(stderr,"Syntax error in configuration file (expected name token)\n");
#endif
		fclose(infile);
		return current_line;
	      case TOKEN_EOF:
#ifdef XGL_DBG
		fprintf(stderr,"Unexpected EOF in configuration file\n");
#endif
		fclose(infile);
		return current_line;
	      case TOKEN_NAME:
		if (atoi(real_type_string)==real_type) {
		    strcpy(pipe_name, pipe_name_string);
		    fclose(infile);
		    return(0);
		}
		break;
	    }
	}
    }
}


// Return the character string name for the driver for this framebuffer.
// Note that this function is here because it's common (i.e. many different
// graphics access packages use it), not because it's general.
// Subclasses that determine pipeline type by means other than examining
// the FBIOGTYPE of the framebuffer need to redefine this function.
 
const char*
XglDrawable::matchFbModule(int fb_type) const
{
    char*               path_name;
    static char         pipe_name[64];  // TODO: how to avoid to hard-code 64
    char                str_buffer[256];
    const char*         xgl_home;
    Xgl_boolean         quit = FALSE;
    int			status;
 
    xgl_home = XglGlobalState::getXglHome();
 
	// specify path to xgl.modules
    path_name = new char[strlen(xgl_home)+sizeof("/lib/xgl.modules")+1];
    sprintf (path_name, "%s/lib/xgl.modules", xgl_home);
 
	//
	// call routine to convert from fbio type number to pipeline name
	// by reading xgl.modules file
	//
	// RETURN from realTypeToPipeName
	//		-2 = xgl.modules file not found
	// 		-1 = no pipeline for type requested
	//		 0 = pipeline was available
	//		>0 = error in the file at this line number
	//
    status = realTypeToPipeName (path_name, fb_type, pipe_name);

#ifdef XGL_DBG
    printf ("XglDrawable::matchFbModule\n\tpath_name=%s,\n\tfb_type=%d, pipe_name=%s, status=%d\n", path_name, fb_type, pipe_name, status);
#endif
 
	//
	// check return value from realTypeToPipeName
	// if status == 0, then we have a valid pipeline name
	//

    switch (status) {
      case 0:
	break;				// SUCCESS!!!

      case -2:
#ifdef XGL_DBG
	// TODO: Error processing
	fprintf (stderr, "\tError: Can't open xgl.modules.\n");
#endif
	strcpy(pipe_name, "none");
	break;

      case -1:
#ifdef XGL_DBG
	// TODO: Error processing
	fprintf (stderr, "\tError: No pipeline name in xgl.modules for FB type = %d\n", fb_type);
#endif
	strcpy(pipe_name, "none");
	break;

      default:
	if (status > 0) {
#ifdef XGL_DBG
	// TODO: Error processing
	fprintf (stderr, "\tError: xgl.modules file bad at line number = %d\n", status);
#endif
	} else {
#ifdef XGL_DBG
	// TODO: Error processing
	fprintf (stderr, "\tError: Unknown error while parsing xgl.modules\n");
#endif
	}
	strcpy(pipe_name, "none");
	break;
    }
    return (pipe_name);
}


const char *
XglDrawable::getPipeName() const
{
    int                 type ;
    struct fbtype       Fbtype ;
    struct fbgattr      Gattr ;

    if( ioctl(devFd, FBIOGATTR, &Gattr) != -1 )
        type = Gattr.real_type ;
    else if( ioctl(devFd, FBIOGTYPE, &Fbtype) != -1 )
        type = Fbtype.fb_type ;
    else
        // TODO: error processing: ioctl failed to give fb type
        return "none" ;

    return matchFbModule(type);
}


// Fills in the incoming data with the stored descriptor used
// at creation time. 

void XglDrawable::getDescriptor(void *) const
{
}


// Determine if DGA is possible on this window.  This may require
// creating an entire DGA context and then destroying it.
// TODO: do this without actually creating a DGA context.
// TODO: nuke this entirely.

Xgl_boolean XglDrawable::possible(Xgl_obj_desc*, XglDevice *)
{
	return TRUE ;		// always possible in this superclass
}


//
// Creation of a Drawable: Process the protocol initialization
// Note: all the relevant information in the "desc" will be saved
//       in the Drawable class and retrievable upon request
//
// TODO: 1) add Pex protocol 2) add the device itself for cgm and memory raster
//

XglDrawable * XglDrawable::grabWindow(Xgl_obj_desc* desc, XglDevice* dev)
{
    XglDrawable*       drawable;

    if (!desc)  return XglDrawableMem::grabWindow(NULL, dev);

    switch(desc->win_ras.type & XGL_WIN_MASK) {
        case XGL_WIN_X:
        {
            // TODO: THIS IS ONLY TEMPORARY!!  
            //       THIS SHOULD BE REMOVED EVENTUALLY!!
            char* test_so = getenv("XGLDPTESTSO");
            if (test_so) {
                if (strstr(test_so,"xlib")) {  // force to use xlib
                    TRACE("Creating XglDrawableXlib based on your XGLDPTESTSO!");
                    drawable = XglDrawableXlib::grabWindow(desc, dev) ;
                    break;
                }
            }

	    // Server mode?
	    if( XglXServer::isXServerMode() ) {
		drawable = XglDrawableSvr::grabWindow(desc, dev) ;
	    }
	    else
	    {
		// Try to make a DGA connection.
		if (!(desc->win_ras.type & XGL_WIN_X_PROTO_XLIB)) {
		    drawable = XglDrawableClient::grabWindow(desc, dev) ;
		}

		// Go to Xlib if DGA not required
		if( drawable == NULL &&
		    !(desc->win_ras.type & XGL_WIN_X_PROTO_DGA)) {
		    drawable = XglDrawableXlib::grabWindow(desc, dev) ;
		}
	    }
	    break ;
        }

        case XGL_WIN_BACKING_STORE:	// this is a backing store device
        {
            // already grabRetainedWindow() in XglRasterWin::createBkStore()
            drawable = ((XglDrawableClient*)((XglDevice*)desc->win_ras.desc)->getDrawable())->getDrawableRtn();
            break;
        }

        case XGL_WIN_SCREEN_RAS:
            drawable = XglDrawableFb::grabWindow(desc, dev) ;
	    break ;

        case XGL_WIN_OTHER:
            // cute hook: the descriptor contains a pointer to the
	    // drawable function to call.
	    {
                Xgl_other_window	*descriptor ;
                XglDrawable		*(*func)(Xgl_obj_desc *) ;

                descriptor = (Xgl_other_window *) desc->win_ras.desc ;
                func = (XglDrawable*(*)(Xgl_obj_desc *))descriptor->drawable_func;
                drawable = func(desc) ;
	    }
	    break ;

        default:
	    drawable = NULL ;
	    break ;
    }

    return drawable;
}


// Ungrab the window.  Return FALSE on error.  There shouldn't be an
// error, but anything can happen.

Xgl_boolean
XglDrawable::unGrabWindow()
{
	delete this ;
	return TRUE ;
}


// Test to see if this Drawable object is the one described.
// Always return FALSE for the superclass, since we don't know what
// to test

Xgl_boolean
XglDrawable::matchDesc(Xgl_obj_desc*)
{
	return FALSE ;
}


// Return character device name.  This is not a copy operation, it
// simply returns the string from the drawable object.

const char *
XglDrawable::getDeviceName() const
{
	return NULL ;
}


int
XglDrawable::getDevFd() const
{
	return devFd ;
}

void
XglDrawable::setCursorRopFunc(void(*func)(XglDevice*, int,int,
	int, int, int, int, caddr_t, caddr_t), caddr_t client)
{
	CursorRopFunc = func ;
	CursorRopClient = client ;
}

Xgl_boolean
XglDrawable::grabRetainedWindow()
{
	return FALSE ;		// always fails in superclass
}

Xgl_boolean
XglDrawable::unGrabRetainedWindow()
{
	return FALSE ;		// always fails in superclass
}


Xgl_boolean
XglDrawable::grabWids(int)
{
	return FALSE ;		// always fails in superclass
}

void
XglDrawable::getWid(int &nwid, int &start_wid, int &cur_wid) const
{
	nwid = start_wid = cur_wid = 0 ;
}

Xgl_boolean
XglDrawable::grabFCS(int)
{
	return FALSE ;		// always fails in superclass
}

Xgl_boolean
XglDrawable::grabZbuf(int)
{
	return FALSE ;		// always fails in superclass
}

Xgl_boolean
XglDrawable::grabStereo(int)
{
	return FALSE ;		// always fails in superclass
}



Xgl_boolean
XglDrawable::grabBuffers(int)
{
	return FALSE ;		// always fails in superclass
}


Xgl_boolean
XglDrawable::unGrabBuffers()
{
	return TRUE ;
}


void
XglDrawable::setWriteBuffer(int, int (*)(), caddr_t)
{
}

void
XglDrawable::setReadBuffer(int, int (*)(), caddr_t)
{
}

void
XglDrawable::setDisplayBuffer(int, int (*)(), caddr_t)
{
}

int
XglDrawable::dbDisplayComplete(int)
{
	return TRUE ;
}

void
XglDrawable::dbDisplayWait()
{
}

u_int
XglDrawable::dbGetWid()
{
	return 0 ;
}


// Return depth of window.  This really should be done through the
// device pipeline, but for simple cases this works.  Default method
// is via ioctl.  Xwindows-based drawables will get this from the
// window system.

Xgl_sgn32
XglDrawable::getWindowDepth()
{
	struct fbtype	Fbtype ;
	struct fbgattr	Gattr ;

	if( ioctl(devFd, FBIOGATTR, &Gattr) != -1 )
	  windowDepth = Gattr.fbtype.fb_depth ;
	else if( ioctl(devFd, FBIOGTYPE, &Fbtype) != -1 )
	  windowDepth = Fbtype.fb_depth ;
	else
	  windowDepth = 8 ;	// should never reach this spot
        return windowDepth;
}


Xgl_color_type XglDrawable::getRealColorType()
{
    switch (getWindowDepth())
    {
        case 8:
            return XGL_COLOR_INDEX;
        case 24:
        case 32:
            return XGL_COLOR_RGB;
        default:
            // TODO: what other cases ???
            return XGL_COLOR_INDEX;
    }
}


#ifdef	COMMENT
// Return size of the window's cliplist.
// This function only returns valid results within a lock.

Xgl_sgn32
XglDrawable::getWsClipListCount() const		// TODO: make this inline?
{
	return wsClipList.num_irects ;
}

// Return the window's cliplist.
// This function only returns valid results within a lock.
// This is not a copy operation, a pointer is returned.

const Xgl_irect_list&
XglDrawable::getWsClipList() const
{
	return wsClipList ;
}


// Return the merged cliplist.  Compute this from the user's cliplist and
// the window's cliplist.  For now, just return the wsClipList.
// This function only returns valid results within a lock.
// This is not a copy operation, a pointer is returned.

Xgl_sgn32
XglDrawable::getMergeClipListCount()		// TODO: make this inline?
{
	if( clipsrc == DR_CL_NONE )		// generated merged cliplist
	  createMergeClipList() ;
	return mergeClipList.num_irects ;
}

const Xgl_irect_list&
XglDrawable::getMergeClipList()
{
	if( clipsrc == DR_CL_NONE )		// generated merged cliplist
	  createMergeClipList() ;
	return mergeClipList ;
}


// Return the user's cliplist.

Xgl_sgn32
XglDrawable::getUserClipListCount() const	// TODO: make this inline?
{
	return userClipList.num_irects ;
}

const Xgl_irect_list&
XglDrawable::getUserClipList() const		// TODO: what if it's NULL?
{
	return userClipList ;
}
#endif	/* COMMENT */


// Set size of user's cliplist.  Called by raster->setRectNum()

void
XglDrawable::setRectNum(Xgl_usgn32 n)
{
    userClipList.num_irects = n ;
    clipFlag = TRUE ;

    if( clipsrc == DR_CL_MERGED ) {
        XGLI_DELETE_ARRAY(mergeClipList.rects);
    }
    clipsrc = DR_CL_NONE ;
}


// Set user's cliplist.  Called by raster->setRectList().  This is not a
// copy operation; we just cache the pointer.

void
XglDrawable::setRectList(Xgl_irect rect_list[])
{
    userClipList.rects = rect_list ;
    clipFlag = TRUE ;

    if( clipsrc == DR_CL_MERGED ) {
        XGLI_DELETE_ARRAY(mergeClipList.rects);
    }
    clipsrc = DR_CL_NONE ;
}


// Grab a colormap.  Return FALSE on error.  This would mean that all
// colormap updates need to be done through the protocol.

Xgl_boolean
grabColor(Display*, Colormap)
{
    // TODO: grab colormap
    return FALSE ;
}


// Ungrab a colormap.  Return FALSE on error.  There shouldn't be an
// error, but anything can happen.

Xgl_boolean
unGrabColor(Display*, Colormap)
{
    // TODO: ungrab colormap
    return FALSE ;	// shouldn't have called me
}


void
XglDrawable::winLock_f()
{
}


void
XglDrawable::winUnLock_f()
{
}


// Used to allow user programs to inform Drawable that the window
// has resized.  Needed by DrawableXlib class which has no other way
// of knowing.

void
XglDrawable::resize()
{
	clipFlag = TRUE ;
}


// Used to update window information if winLock() determines this
// needs to be done.

void
XglDrawable::windowUpdate() {}



inline	Xgl_sgn32	imin(Xgl_sgn32 i,Xgl_sgn32 j) {return i<j ? i : j;}
inline	Xgl_sgn32	imax(Xgl_sgn32 i,Xgl_sgn32 j) {return i>j ? i : j;}

void
XglDrawable::createMergeClipList()
{
	int		i,j ;
register Xgl_irect	*urect, *wrect ;
	const Xgl_irect_list &wclip = getWsClipList() ;
	const Xgl_irect_list &uclip = getUserClipList() ;

	// free old cliplists
	if( clipsrc == DR_CL_MERGED ) {
          XGLI_DELETE_ARRAY(mergeClipList.rects);
	}

	// First, if the user cliplist is NULL, just use the ws cliplist.
	// Else, if the ws cliplist is NULL, just use the user cliplist.

	if( uclip.num_irects == 0 )
	{
	  clipsrc = DR_CL_WS ;
	  mergeClipList = wclip ;
	}
	else if( wclip.num_irects == 0 )
	{
	  clipsrc = DR_CL_USER ;
	  mergeClipList = uclip ;
	}
	else {
	    // first, count the intersections.  I could sleaze and assume
	    // that the number of intersections is the the product of the
	    // number of rectangles in each cliplist, but this could be
	    // very large, so we'll do it right instead.

	    mergeClipList.num_irects = 0 ;
	    urect = uclip.rects ;

	    for(i=0; i<uclip.num_irects; ++i,++urect)
	    {
		wrect = wclip.rects ;
		for(j=0; j<wclip.num_irects; ++j,++wrect)
	        {
		    if( urect->xmin+windowX <= wrect->xmax &&
		       urect->xmax+windowX >= wrect->xmin &&
		       urect->ymin+windowY <= wrect->ymax &&
		       urect->ymax+windowY >= wrect->ymin )
			++mergeClipList.num_irects ;
		}
	    }

	    if( mergeClipList.num_irects > 0 )
	    {
		mergeClipList.rects = new Xgl_irect[mergeClipList.num_irects];

		// Now intersect it.

		register Xgl_irect	*mrect = mergeClipList.rects ;

		urect = uclip.rects ;
		for(i=0; i<uclip.num_irects; ++i,++urect)
	        {
		    wrect = wclip.rects ;
		    for(j=0; j<wclip.num_irects; ++j,++wrect)
		    {
			if( urect->xmin+windowX <= wrect->xmax &&
			   urect->xmax+windowX >= wrect->xmin &&
			   urect->ymin+windowY <= wrect->ymax &&
			   urect->ymax+windowY >= wrect->ymin )
			{
			    mrect->xmin=imax(urect->xmin+windowX,wrect->xmin);
			    mrect->xmax=imin(urect->xmax+windowX,wrect->xmax);
			    mrect->ymin=imax(urect->ymin+windowY,wrect->ymin);
			    mrect->ymax=imin(urect->ymax+windowY,wrect->ymax);
			    ++mrect;
			}
		    }
		}
	    }
	    XGLI_ASSERT( mergeClipList.num_irects > 0 ) ;
	    clipsrc = DR_CL_MERGED ;

	    // TODO: recombine rectangles to reduce size of cliplist.
	} // end merge operation


	// Now update mergeClipMask based upon new mergeClipList
	
	mergeClipMask.reallocate(windowWidth, windowHeight, 1);


	if (mergeClipList.num_irects > 0) {
	    const Xgl_irect* 	rect;
	    Xgl_usgn32		n_rect;

	    mergeClipMask.fillRectangle(0, windowWidth,
					0, windowHeight,
					0);
	    n_rect = mergeClipList.num_irects;
	    rect = mergeClipList.rects;
	    for(; n_rect--; rect++) {
		mergeClipMask.fillRectangle((rect->xmin - windowX),
				       (rect->xmax - windowX),
				       (rect->ymin - windowY),
				       (rect->ymax - windowY),
				       1);
	    }
	}
	else
	    mergeClipMask.fillRectangle(0, windowWidth,
					0, windowHeight,
					1);
}
