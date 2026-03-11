/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_H
#define _XGLI_DRAWABLE_H

#pragma ident	"@(#)Drawable.h	1.42	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/DbgObject.h"
#include "xgli/PixRectMem.h"
#include "xgli/PixRectMemAllocated.h"

// HACK.  Xlibint.h will want to redefined bcopy() under 4.x.  This is
// arguably a bug in Xlibint.h since defining bcopy() is not its job, but
// that's life.
// Also X uses SYSV and not _SOLARIS[12]

#ifdef _SOLARIS1
#define	bcopy	bcopy
#else
#define SYSV
#endif

#include <X11/Xlibint.h>
#include "dga.h"

#ifdef _SOLARIS1
#undef	bcopy
#endif

	// flag indicates what kind of locking this drawable wants
typedef	enum {
	  DR_LK_NONE = 0,		// no locking needed
	  DR_LK_FUNC = 1,		// call winlock_f()
	  DR_LK_MACRO = 2,		// WIN_LOCK macro can handle it.
	} DrawableLockType ;

	// flag indicates where a computed cliplist comes from.
typedef	enum {
	  DR_CL_NONE = 0,		// cliplist is not yet defined
	  DR_CL_WS = 1,			// cliplist is window system clip
	  DR_CL_USER = 2,		// cliplist is user cliplist
	  DR_CL_MERGED = 3,		// cliplist is merged
	} DrawableClipSrc ;

	// TODO: get rid of this in the future as the distinction between
	// these fades.
typedef	enum {
	  DRW_WIN_RAS,
	  DRW_MEM_RAS,
	  DRW_CGM,
          DRW_RTN
	} Xgli_DrawClass ;

typedef enum {
	  DRW_EXPOSED,		// drawable is fully exposed
	  DRW_CLIPPED,		// drawable is partially clipped
	  DRW_OBSCURED,		// drawable is completely obscured
	} Xgli_ClipStat ;

//	This is the DGA superclass; meant to be subclassed.
//	This class is also used by Xlib connections.  The Xlib device
//	pipeline knows that locking is not necessary.  Clipping is
//	done to the user's cliplist or not at all.

class XglDevice ;

class XglDrawable : public XglDbgObject {
  protected:
    XglDrawable(XglDevice *);
    virtual ~XglDrawable();
  public:
    DrawableLockType	getLockType() const {return lockType;}
    Xgli_DrawClass	getClass() const {return drawclass;} // what kind it is
    Xgl_window_type	getType() const {return type;}	// what kind it is
    XglDevice		*getDevice() const {return device ;}
    Xgl_color_type      getRealColorType();
    virtual const char*	getPipeName() const ;
    static int		getToken(FILE*, char*, int*) ;
    const int		realTypeToPipeName(char*, int, char*) const ;			
    virtual void	getDescriptor(void *var) const;

    static Xgl_boolean	possible(Xgl_obj_desc*, XglDevice *) ;
    static XglDrawable*	grabWindow(Xgl_obj_desc*, XglDevice*);
    virtual Xgl_boolean	unGrabWindow();
    virtual Xgl_boolean	matchDesc(Xgl_obj_desc *) ;

    virtual const char*	getDeviceName() const;
    virtual int		getDevFd() const;

    virtual Xgl_boolean	grabRetainedWindow();
    virtual Xgl_boolean	unGrabRetainedWindow();
//  virtual void	getRetainedPath(Xgl_obj_desc*);

    virtual Xgl_boolean	grabWids(int nwids);
    virtual void	getWid(int &nwid, int &start_wid, int &cur_wid) const ;

    virtual Xgl_boolean	grabFCS(int nfcs);

    virtual Xgl_boolean	grabZbuf(int nzbuftype);

    virtual Xgl_boolean	grabStereo(int st_mode);

    virtual Xgl_boolean	grabBuffers(int nbuffers);
    virtual Xgl_boolean	unGrabBuffers();
    virtual void	setWriteBuffer(int buffer, int(*writefunc)(),caddr_t) ;
    virtual void	setReadBuffer(int buffer, int(*readfunc)(),caddr_t) ;
    virtual void	setDisplayBuffer(int buffer, int(*visfunc)(),caddr_t) ;
    virtual int		dbDisplayComplete(int) ;
    virtual void	dbDisplayWait() ;
    virtual u_int	dbGetWid() ;


    // TODO: these should all be special-cased for the known Drawable types
    // (Client, Server, FB)
    void		winLock()   { if(lockType != DR_LK_NONE) winLock_f();}
    void		winUnLock() { if(lockType != DR_LK_NONE) winUnLock_f();}
    Xgl_boolean		clipChanged()
			  {Xgl_boolean rval = clipFlag ;
			   clipFlag = FALSE ;
			   return rval ;}

    virtual void	resize() ;
    virtual void	windowUpdate() ;
    virtual void	setCursorRopFunc(void(*)(XglDevice*, int x,int y,
				int w, int h, int d, int lb, caddr_t memptr,
				caddr_t client), caddr_t client) ;

//  virtual Xgl_sgn32	getClipId() const { return clipId;}

    Xgl_sgn32		getWindowWidth() const { return windowWidth;}
    Xgl_sgn32		getWindowHeight() const { return windowHeight;}
    Xgl_sgn32		getWindowX() const { return windowX;}
    Xgl_sgn32		getWindowY() const { return windowY;}
    virtual Xgl_sgn32	getWindowDepth();

    Xgl_sgn32		getWsClipListCount() const
				{return wsClipList.num_irects;}
    const Xgl_irect_list& getWsClipList() const
				{return wsClipList;}

    Xgl_sgn32		getUserClipListCount() const
				{return userClipList.num_irects;}
    const Xgl_irect_list& getUserClipList() const
				{return userClipList;}

    virtual void	setRectNum(Xgl_usgn32) ;	// TODO: non virtual?
    virtual void	setRectList(Xgl_irect rect_list[]) ;

    Xgl_sgn32		getMergeClipListCount()
				{if( clipsrc == DR_CL_NONE )
				   createMergeClipList();
				 return mergeClipList.num_irects;}
    const Xgl_irect_list& getMergeClipList()
				{if( clipsrc == DR_CL_NONE )
                                     createMergeClipList();
				 return mergeClipList;}
    
    XglPixRectMem*	getMergeClipMask()
				   {
				       if (clipsrc == DR_CL_NONE)
					   createMergeClipList();
				       return &mergeClipMask;
				   }
    Xgli_ClipStat	getClipStat() {return clipStatus;}
    Xgl_boolean		windowIsObscured() {return clipStatus == DRW_OBSCURED;}
    Xgl_boolean		windowIsFullyExposed() {return clipStatus==DRW_EXPOSED;}
    Xgl_boolean		windowIsClipped() {return clipStatus == DRW_CLIPPED;}

//  virtual void	setCursorPosition(int x, int y);
//  virtual void	setCursorImageMemory(Dga_curs_memimage* memimgp);

    // Set the size of the raster -- this sets a flag saying the clip 
    // info has changed. For RasterMem, while there isn't any window 
    // clip list per se, this does allow us to comunicate changes from 
    // the RasterMem device to the DpCtx. And these changes are coelesed 
    // into 1 change notification rather than many notifications.
    // Then, the DpCtx can "lock" and see if anything has changed,
    //
    // windowDepth will not be reset if not passed in.

    void                setSize(Xgl_usgn32      width,
                                Xgl_usgn32      height,
                                Xgl_usgn32      depth=0)
                        {   
                            windowWidth = width;
                            windowHeight = height;
                            if (depth)
                                windowDepth = depth;
                            clipFlag = TRUE;
                        }


  protected:

    virtual void	winLock_f() ;		// lock cliplists
    virtual void	winUnLock_f() ;		// unlock cliplists

    // Internal function
#ifdef XGL_CORE
    const char*         matchFbModule(int) const;  // scan xgl.modules to get the pipe name
#endif

  //
  // Attributes
  //
    DrawableLockType	lockType ;	// optimize locking
    Xgli_DrawClass	drawclass ;
    Xgl_window_type	type ;
    XglDevice		*device ;
    int			devFd;		// device fd
//  Xgl_sgn32		clipId;		// last clip id(?).  TODO: nuke this?
    Xgli_ClipStat	clipStatus;	// clip status
    Xgl_boolean		clipFlag ;	// cliplist changed.
    Xgl_sgn32		windowX;	// copied from device
    Xgl_sgn32		windowY;	// copied from device
    Xgl_sgn32		windowWidth;	// copied from device
    Xgl_sgn32		windowHeight;	// copied from device
    Xgl_sgn32		windowDepth;	// initialized after the first getWindowDepth
    Xgl_irect_list	wsClipList;	// copied and translated from device
    Xgl_irect_list	userClipList;	// the user cliplist in the raster
    Xgl_irect_list	mergeClipList;	// intersection of wsClipList and user
					// cliplist from raster.
    XglPixRectMemAllocated mergeClipMask; // bitmap mask for merged clip list
    DrawableClipSrc	clipsrc;	// where the merged cliplist comes from
    void		createMergeClipList() ;
    void		(*CursorRopFunc)(XglDevice*, int x,int y,
				int w, int h, int d, int lb, caddr_t memptr,
				caddr_t client) ;
    caddr_t		CursorRopClient ;
};




//	COMMON SUBCLASSES
//
//	XglDrawableClient, XglDrawableXlib, XglDrawableFb are included
//	here so that the macros can reference them.


#ifdef	COMMENT
#include "xgli/DrawableFb.h"
#include "xgli/DrawableXlib.h"
#endif	/* COMMENT */
#include "xgli/DrawableClient.h"



//	MACRO DEFINITIONS


#define	WIN_LOCK(dr)				\
do {						\
	XGLI_ASSERT( dr != NULL ) ;		\
	if( dr->getLockType() != DR_LK_MACRO )	\
	  dr->winLock() ;			\
	else {					\
	  XGLI_ASSERT( dr->getClass() == DRW_WIN_RAS ) ; \
	  XGLI_ASSERT( dr->getType() == XGL_WIN_X ) ;	\
	  {						\
	    XglDrawableClient *drc = (XglDrawableClient *)dr ; 	\
	    Dga_window dw = drc->getDgaWindow();    \
	    DGA_WIN_LOCK( dw ) ; 	\
	    if( DGA_WIN_MODIF( dw ) )	\
	      drc->windowUpdate() ;			\
	  }					\
	}					\
} while(0)


#define	WIN_UNLOCK(dr)				\
do {						\
	XGLI_ASSERT( dr != NULL ) ;		\
	if( dr->getLockType() != DR_LK_MACRO )	\
	  dr->winUnLock() ;			\
	else {					\
	  XGLI_ASSERT( dr->getClass() == DRW_WIN_RAS ) ;	\
	  XGLI_ASSERT(	dr->getType() == XGL_WIN_X ||		\
			dr->getType() == XGL_WIN_SRVR ) ;	\
	  {							\
	    XglDrawableClient *drc = (XglDrawableClient *)dr ;	\
	    Dga_window dw = drc->getDgaWindow();    \
	    DGA_WIN_UNLOCK( dw ) ;		\
	  }					\
	}					\
} while(0)


#endif  /* _XGLI_DRAWABLE_H */
