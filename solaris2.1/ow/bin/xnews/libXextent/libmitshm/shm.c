#ident "@(#)shm.c	1.18 92/09/01 LIBMITSHM SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */



/************************************************************
Copyright 1989 by The Massachusetts Institute of Technology

Permission to use, copy, modify, and distribute this
software and its documentation for any purpose and without
fee is hereby granted, provided that the above copyright
no- tice appear in all copies and that both that copyright
no- tice and this permission notice appear in supporting
docu- mentation, and that the name of MIT not be used in
advertising or publicity pertaining to distribution of the
software without specific prior written permission.
M.I.T. makes no representation about the suitability of
this software for any purpose. It is provided "as is"
without any express or implied warranty.

********************************************************/


/* $XConsortium: shm.c,v 1.6 89/12/02 16:13:57 rws Exp $ */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#define NEED_REPLIES
#define NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/misc.h>
#include <X11server/os.h>
#include <X11server/dixstruct.h>
#include <cscript/cs_cmapst.h>
#include <X11server/resource.h>
#include <X11server/scrnintstr.h>
#include <X11server/windowstr.h>
#include <X11server/pixmapstr.h>
#include <X11server/gcstruct.h>
#include <X11server/extnsionst.h>
#include <X11server/xcsmacros.h>
#include <cscript/servermd.h>
#define _XSHM_SERVER_
#include <X11server/shmstr.h>
#include <X11server/dixutil.h>

typedef struct _ShmDesc {
    struct _ShmDesc *next;
    int shmid;
    int refcnt;
    char *addr;
    Bool writable;
    unsigned long size;
} ShmDescRec, *ShmDescPtr;




char *shmat();
static void miShmPutImage(), fbShmPutImage();
static REF fbShmCreatePixmap(), my_createpixmap();

static unsigned char ShmReqCode;
static int ShmCompletionCode;
static int BadShmSegCode;
static RESTYPE ShmSegType, ShmPixType;
static ShmDescPtr Shmsegs;
static Bool sharedPixmaps;
static ShmFuncsPtr shmFuncs[MAXSCREENS];
static ShmFuncs miFuncs = {my_createpixmap, miShmPutImage};
static ShmFuncs fbFuncs = {fbShmCreatePixmap, fbShmPutImage};

struct pix_cache {
  int sw, sh, depth;
  REF pMap;
} ScratchPmap;

extern void (* EventSwapVector[]) ();
extern DisplayInfo displayInfo;

/* copy long from src to dst byteswapping on the way */
#define cpswapl(src, dst) \
                 ((char *)&(dst))[0] = ((char *) &(src))[3];\
                 ((char *)&(dst))[1] = ((char *) &(src))[2];\
                 ((char *)&(dst))[2] = ((char *) &(src))[1];\
                 ((char *)&(dst))[3] = ((char *) &(src))[0];

/* copy short from src to dst byteswapping on the way */
#define cpswaps(src, dst)\
                 ((char *) &(dst))[0] = ((char *) &(src))[1];\
                 ((char *) &(dst))[1] = ((char *) &(src))[0];

#define VERIFY_SHMSEG(shmseg,shmdesc,client) \
{ \
    shmdesc = (ShmDescPtr)LookupIDByType(shmseg, ShmSegType); \
    if (!shmdesc) \
    { \
	client->errorValue = shmseg; \
	return BadShmSegCode; \
    } \
}

#define VERIFY_SHMPTR(shmseg,offset,needwrite,shmdesc,client) \
{ \
    VERIFY_SHMSEG(shmseg, shmdesc, client); \
    if ((offset & 3) || (offset > shmdesc->size)) \
    { \
	client->errorValue = offset; \
	return BadValue; \
    } \
    if (needwrite && !shmdesc->writable) \
	return BadAccess; \
}

#define VERIFY_SHMSIZE(shmdesc,offset,len,client) \
{ \
    if ((offset + len) > shmdesc->size) \
    { \
	return BadAccess; \
    } \
}

void
ShmExtensionInit()
{
    ExtensionEntry *extEntry, *AddExtension();
    extern int ProcShmDispatch(), SProcShmDispatch();
    extern int ShmDetachSegment();
    extern void ShmResetProc(), SShmCompletionEvent();
    int i;

    sharedPixmaps = xTrue;
    for (i = 0; i < displayInfo.numScreens; i++)
    {
	if (!shmFuncs[i])
	    shmFuncs[i] = &miFuncs;
	if (!shmFuncs[i]->CreatePixmap)
	    sharedPixmaps = xFalse;
    }

    ShmSegType = CreateNewResourceType(ShmDetachSegment);
    ShmPixType = CreateNewResourceType(ShmDetachSegment);

    if (extEntry = AddExtension(SHMNAME, ShmNumberEvents, ShmNumberErrors,
				ProcShmDispatch, SProcShmDispatch,
				ShmResetProc, StandardMinorOpcode) )
    {
	ShmReqCode = (unsigned char)extEntry->base;
	ShmCompletionCode = extEntry->eventBase;
	BadShmSegCode = extEntry->errorBase;
	EventSwapVector[ShmCompletionCode] = SShmCompletionEvent;
    }
}

/*ARGSUSED*/
static void
ShmResetProc (extEntry)
ExtensionEntry	*extEntry;
{
    int i;

    for (i = 0; i < MAXSCREENS; i++)
	shmFuncs[i] = (ShmFuncsPtr)NULL;
}

void
ShmRegisterFuncs(pScreen, funcs)
    SCREENINFO pScreen;
    ShmFuncsPtr funcs;
{
    shmFuncs[pScreen->myNum] = funcs;
}

void
ShmRegisterFbFuncs(pScreen)
    SCREENINFO pScreen;
{
    shmFuncs[pScreen->myNum] = &fbFuncs;
}

static int
ProcShmQueryVersion(client)
    register ClientPtr client;
{
    REQUEST(xShmQueryVersionReq);
    xShmQueryVersionReply rep;
    register int n;

    REQUEST_SIZE_MATCH(xShmQueryVersionReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.sharedPixmaps = sharedPixmaps;
    rep.majorVersion = SHM_MAJOR_VERSION;
    rep.minorVersion = SHM_MINOR_VERSION;
    rep.uid = geteuid();
    rep.gid = getegid();
    if (client->swapped) {
    	swaps(&rep.sequenceNumber, n);
    	swapl(&rep.length, n);
	swaps(&rep.majorVersion, n);
	swaps(&rep.minorVersion, n);
	swaps(&rep.uid, n);
	swaps(&rep.gid, n);
    }
    WriteToClient(client, sizeof(xShmQueryVersionReply), (char *)&rep);
    return (client->noClientException);
}

static int
ProcShmAttach(client)
    register ClientPtr client;
{
    struct shmid_ds buf;
    ShmDescPtr shmdesc;
    REQUEST(xShmAttachReq);

    REQUEST_SIZE_MATCH(xShmAttachReq);
    LEGAL_NEW_RESOURCE(stuff->shmseg, client);
    if ((stuff->readOnly != xTrue) && (stuff->readOnly != xFalse))
    {
	client->errorValue = stuff->readOnly;
        return(BadValue);
    }
    for (shmdesc = Shmsegs;
	 shmdesc && (shmdesc->shmid != stuff->shmid);
	 shmdesc = shmdesc->next)
	;
    if (shmdesc)
    {
	if (!stuff->readOnly && !shmdesc->writable)
	    return BadAccess;
	shmdesc->refcnt++;
    }
    else
    {
	shmdesc = (ShmDescPtr) xalloc(sizeof(ShmDescRec));
	if (!shmdesc)
	    return BadAlloc;
	shmdesc->addr = shmat(stuff->shmid, 0,
			      stuff->readOnly ? SHM_RDONLY : 0);
	if ((shmdesc->addr == ((char *)-1)) ||
	    shmctl(stuff->shmid, IPC_STAT, &buf))
	{
	    xfree(shmdesc);
	    return BadAccess;
	}
	shmdesc->shmid = stuff->shmid;
	shmdesc->refcnt = 1;
	shmdesc->writable = !stuff->readOnly;
	shmdesc->size = buf.shm_segsz;
	shmdesc->next = Shmsegs;
	Shmsegs = shmdesc;
    }

    if (!AddResource(stuff->shmseg, ShmSegType, (pointer)shmdesc))
	return BadAlloc;

    return(client->noClientException);
}

/*ARGSUSED*/
static int
ShmDetachSegment(shmdesc, shmseg)
    ShmDescPtr shmdesc;
    ShmSeg shmseg;
{
    ShmDescPtr *prev;

    if (--shmdesc->refcnt)
	return TRUE;
    shmdt(shmdesc->addr);
    for (prev = &Shmsegs; *prev != shmdesc; prev = &(*prev)->next)
	;
    *prev = shmdesc->next;
    xfree(shmdesc);
    /* BUG FIXED: ShmDetachSegment fell out the bottom without returning anything */
    return FALSE;
}

static int
ProcShmDetach(client)
    register ClientPtr client;
{
    ShmDescPtr shmdesc;
    REQUEST(xShmDetachReq);

    REQUEST_SIZE_MATCH(xShmDetachReq);
    VERIFY_SHMSEG(stuff->shmseg, shmdesc, client);
    ShmDetachSegment(shmdesc, stuff->shmseg);
    FreeResource(stuff->shmseg, 1);  
    return(client->noClientException);
}

static REF
create_empty_orphan_canvas (depth, visDepth, width, height, screen)
  int depth;
  int width, height;
  SCREENINFO screen;
{
    extern void cv_init_canvas_transform(); 

    REF	    cvref;
    OCANVAS cv;			/* The new canvas. */

    /* Allocate a new canvas. */

    cvref = pnew(NO_POOL, orphan_canvas_type, 0);
    cv = ocanvas_of(cvref);

    /* Fill in canvas attributes.  */

    /* Build a rectangular shape for the canvas. */

    Static_Shape(&cv->outerclip, SHAPE_FIXSIZE, 0);
    Box_Shape(&cv->outerclip, 0,0,width, height);

    cv_init_canvas_transform(canvas_get_transform(cv), width, height);
    canvas_set_width (cv, width);
    canvas_set_height (cv, height);
    canvas_set_depth (cv, depth);
    canvas_set_visDepth(cv, visDepth);

    canvas_set_retainedpart (cv, NULL);
    canvas_set_retainedclipnotempty(cv, 1);

#ifdef SHARECANVAS
    canvas_set_shared(cv, 0);
#endif

    /*
    ** Set colormap and visual based on whether this is a displayed
    ** screen or the orphan screen.
    **
    ** The NULL signifies that we wish to use the default colormap
    ** for that depth.  This will never fail.
    */
    cv->colormap = NULL;
    (void) (*screen->AttachCanvas)(cv, screen, NULL);

    return(cvref);
}

static REF
my_createpixmap(pScreen, w, h, depth, visDepth, data)
SCREENINFO     pScreen;
int         w,
  h,
  depth,	/* raster depth */
  visDepth;	/* visual depth */
char *data;
{
  REF         pMap;
  REF         pGC;
  GRAPHICS_CONTEXT	gcont;
  CONTEXT	ctx;
  REF cvref;			/* The handle to the new canvas. */
  RASTER raster;		/* A new raster. */
  COORD_2D coord;

    /* Get a raster for the canvas. */

  raster = Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA);

    /* Set the raster's size, checking for VMerror after it is done. */
  Set_Raster(raster, RAS_DATA, (char *) data);
  (void) Get_Error(); /* clear any error state. */
  Set_Raster(raster, RAS_DIM, Coord_2D(&coord, w, h));
  Set_Raster(raster, RAS_DEPTH, depth);
  if (Get_Error()) {
	Destroy_Raster(raster);
	return NULLREF;
  }


    /* Make the canvas. */

  pMap = create_empty_orphan_canvas(depth, visDepth, w, h, pScreen);
  if (is_ref_zero(pMap)) {
	Destroy_Raster(raster);
	return NULLREF; /* fix for bug 1046048 */
  }

    /* Attach the raster to the canvas */

  canvas_set_retainedpart(ocanvas_of(pMap), raster);

  pGC = GetScratchGC(visDepth, pScreen);
  xcs_setdrawableonly(pGC, gcont, ctx, pMap);

  FreeScratchGC(pGC);
  
  return pMap;
}

static void
miShmPutImage(dst, pGC, depth, format, w, h, sx, sy, sw, sh, dx, dy, data)
REF dst;
REF pGC;
unsigned char	depth;
int w, h, sx, sy, sw, sh, dx, dy;
unsigned char format;
unsigned char 	*data;
{
  int i, ras_depth;
  DEPTH pDepth;
  REF putGC;
  int tmp=11;

  putGC = GetScratchGC(cs_visual_depth(dst), cs_screeninfo(dst));

  if (is_ref_zero(putGC))
    return;

  if ( (is_ref_zero(ScratchPmap.pMap)) || 
      ( (ScratchPmap.depth != depth) ||
       (ScratchPmap.sw != sw) || 
       (ScratchPmap.sh != sh)) 
      ) {
    FreeResource(tmp, RT_NONE);

      if (depth != 1) {
         pDepth = cs_screeninfo(dst)->allowedDepths;
          for (i=0; i< cs_screeninfo(dst)->numDepths; i++, pDepth++)
	     if (cs_depth_depth(pDepth) == depth) {
	         ras_depth = pDepth->rasDepth;
	         break;
	     }
      }
      else
	  ras_depth = 1;

    ScratchPmap.pMap = xcs_createpixmap(cs_screeninfo(dst), sw, sh, ras_depth,
				       depth);
    if (is_ref_zero(ScratchPmap.pMap))
      {
	FreeScratchGC(putGC);
	return;
      }
    AddREFResource(tmp, RT_PIXMAP, ScratchPmap.pMap);
    ScratchPmap.sw = sw; ScratchPmap.sh = sh;
    ScratchPmap.depth = depth;
  }

  xcs_putimage(ScratchPmap.pMap, putGC, depth, -sx, -sy, w, h, 0,
		 (format == XYPixmap) ? XYPixmap : ZPixmap, data);

  FreeScratchGC(putGC);

  if (format == XYBitmap)
    xcs_copyplane(ScratchPmap.pMap, dst, pGC, 0, 0, sw, sh, dx, dy, 1L);
  else
    xcs_copyarea(ScratchPmap.pMap, dst, pGC, 0, 0, sw, sh, dx, dy);

}


static void
fbShmPutImage(dst, pGC, depth, format, w, h, sx, sy, sw, sh, dx, dy, data)
REF dst;
REF	pGC;
    int		depth, w, h, sx, sy, sw, sh, dx, dy;
    unsigned int format;
    char 	*data;
{
 int i, ras_depth=0;
 DEPTH pDepth;

    if ((format == ZPixmap) || (depth == 1)) {
      REF FakePixmap;

      if (depth != 1) {
         pDepth = cs_screeninfo(dst)->allowedDepths;
          for (i=0; i< cs_screeninfo(dst)->numDepths; i++, pDepth++)
	     if (cs_depth_depth(pDepth) == depth) {
	         ras_depth = pDepth->rasDepth;
	         break;
	     }
      }
      else
	  ras_depth = 1;

      FakePixmap = my_createpixmap(cs_screeninfo(dst), w, h, ras_depth, 
				   depth, data);
      if (format == XYBitmap)
	xcs_copyplane(FakePixmap, dst, pGC,
		      sx, sy, sw, sh, dx, dy, 1L);
      else
	xcs_copyarea(FakePixmap, dst, pGC,
		     sx, sy, sw, sh, dx, dy);
    }
    else
      miShmPutImage(dst, pGC, depth, format, w, h, sx, sy, sw, sh, dx, dy,
		    data);
}


static int
ProcShmPutImage(client)
    register ClientPtr client;
{

    REF pGC;
    REF pDraw;
    long length;
    ShmDescPtr shmdesc;
    REQUEST(xShmPutImageReq);

    REQUEST_SIZE_MATCH(xShmPutImageReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    VERIFY_SHMPTR(stuff->shmseg, stuff->offset, FALSE, shmdesc, client);
    if ((stuff->sendEvent != xTrue) && (stuff->sendEvent != xFalse)) {
	return BadValue;
    }
    if (stuff->format == XYBitmap) {
        if (stuff->depth != 1)
            return BadMatch;
        length = PixmapBytePad((int)stuff->totalWidth, 1);
    }
    else if (stuff->format == XYPixmap) {
        if (cs_visual_depth(pDraw) != stuff->depth)
            return BadMatch;
        length = PixmapBytePad((int)stuff->totalWidth, 1);
	length *= stuff->depth;
    }
    else if (stuff->format == ZPixmap) {
        if (cs_visual_depth(pDraw) != stuff->depth)
            return BadMatch;
        length = PixmapBytePad((int)stuff->totalWidth, stuff->depth);
    }
    else {
	client->errorValue = stuff->format;
        return BadValue;
    }
    VERIFY_SHMSIZE(shmdesc, stuff->offset, length * stuff->totalHeight,
		   client);
    if (stuff->srcX > stuff->totalWidth) {
	client->errorValue = stuff->srcX;
	return BadValue;
    }
    if (stuff->srcY > stuff->totalHeight) {
	client->errorValue = stuff->srcY;
	return BadValue;
    }
    if ((int)(stuff->srcX + stuff->srcWidth) > (int)stuff->totalWidth) {
	client->errorValue = stuff->srcWidth;
	return BadValue;
    }
    if ((int)(stuff->srcY + stuff->srcHeight) > (int)stuff->totalHeight) {
	client->errorValue = stuff->srcHeight;
	return BadValue;
    }


    if ( (
	  ((stuff->format == ZPixmap) && (stuff->srcX == 0)) ||
	  ( (stuff->format != ZPixmap) &&
	    ((int)stuff->srcX < (int)displayInfo.bitmapScanlinePad) &&
	    ( (stuff->format == XYBitmap) ||
	      ( (stuff->srcY == 0) &&
	        (stuff->srcHeight == stuff->totalHeight) ) 
	    ) 
	  )
	 ) &&
	( (stuff->srcX + stuff->srcWidth) == stuff->totalWidth )
	)
      xcs_putimage(pDraw, pGC, stuff->depth,
		   stuff->dstX, stuff->dstY,
		   stuff->totalWidth, stuff->srcHeight, 
		   stuff->srcX, stuff->format,
		   shmdesc->addr + stuff->offset +
		   (stuff->srcY * length));
    else
	(*shmFuncs[cs_screeninfo(pDraw)->myNum]->PutImage)(
			       pDraw, pGC, stuff->depth, stuff->format,
			       stuff->totalWidth, stuff->totalHeight,
			       stuff->srcX, stuff->srcY,
			       stuff->srcWidth, stuff->srcHeight,
			       stuff->dstX, stuff->dstY,
			       shmdesc->addr + stuff->offset);

    if (stuff->sendEvent)
    {
	xShmCompletionEvent ev;

	ev.type = ShmCompletionCode;
	ev.drawable = stuff->drawable;
	ev.sequenceNumber = client->sequence;
	ev.minorEvent = X_ShmPutImage;
	ev.majorEvent = ShmReqCode;
	ev.shmseg = stuff->shmseg;
	ev.offset = stuff->offset;
	WriteEventsToClient(client, 1, (xEvent *) &ev);
    }
     return (client->noClientException);
}

static int
ProcShmGetImage(client)
register ClientPtr client;
{

  REF pDraw;
  int height;
  long widthBytesLine, length;
  Mask plane;
  xShmGetImageReply xgi;
  int bw = 0;
  int depth, bitsPerPixel;
  ShmDescPtr shmdesc;

  REQUEST(xShmGetImageReq);

  height = stuff->height;
  REQUEST_SIZE_MATCH(xShmGetImageReq);
  if ((stuff->format != XYPixmap) && (stuff->format != ZPixmap)) {
      client->errorValue = stuff->format;
      return(BadValue);
  }
  pDraw = LOOKUP_DRAWABLE(stuff->drawable, client);
  if (is_ref_zero(pDraw)) {
      client->errorValue = stuff->drawable;
      return (BadDrawable);
  }
  VERIFY_SHMPTR(stuff->shmseg, stuff->offset, TRUE, shmdesc, client);
  if (xcs_type(pDraw) == DRAWABLE_WINDOW) {
      /*
      bw = xcs_x(pDraw)?xcs_borderwidth(pDraw):0;
      */
      bw = (int)(xcs_borderwidth(pDraw));
      if ( /* check for being viewable */
	 !(cs_viewable(pDraw)) ||
	   /* check for being on screen */
	 ((int)cs_xpos(pDraw) + bw) + stuff->x < 0 ||
	 ((int)cs_xpos(pDraw) + bw) + stuff->x + (int)stuff->width >
	     (int)cs_screeninfo(pDraw)->width ||
	 ((int)cs_ypos(pDraw) + bw) + stuff->y < 0 ||
	 ((int)cs_ypos(pDraw) + bw) + stuff->y + (int)stuff->height >
	     (int)cs_screeninfo(pDraw)->height ||
	     /* check for being inside of border */
	 stuff->x < -bw || 
	 stuff->x + (int)stuff->width + bw > (int)cs_width(pDraw) ||
	 stuff->y < -bw ||
	 stuff->y + height + bw > (int)cs_height(pDraw))
	   return(BadMatch);
      xgi.visual = cs_visual_vid(xcs_visual(pDraw));
  }
  else  {
      if (stuff->x < 0 ||
	  stuff->x+(int)stuff->width > (int)cs_width(pDraw) ||
	  stuff->y < 0 ||
	  stuff->y+(int)stuff->height > (int)cs_height(pDraw)
	  )
	return(BadMatch);
	xgi.visual = None;
  }
  
  xgi.type = X_Reply;
  xgi.sequenceNumber = client->sequence;
  depth = cs_visual_depth(pDraw);
  bitsPerPixel = cs_depth(pDraw);
  xgi.depth = depth;
  xgi.length = 0;

  plane = ((Mask)1) << (depth - 1);
  plane |= plane-1;
  if(stuff->format == ZPixmap) {
      widthBytesLine = PixmapBytePad((int)stuff->width, depth);
      length = widthBytesLine * height;
  }
  else {
      widthBytesLine = PixmapBytePad((int)stuff->width, 1);
      /* only planes asked for */
      length = widthBytesLine * height *
		Ones(stuff->planeMask & plane);
  }
  VERIFY_SHMSIZE(shmdesc, stuff->offset, length, client);
  xgi.size = length;

  /* overlays down */
  if (cs_get_screenpart(pDraw) && cs_ismapped(pDraw))
    cs_overlaysdown();


  if (length == 0) {
    /* nothing to do */
  }
  else if (stuff->format == ZPixmap) {
    unsigned char *rasdata;
    RASTER rast;
    /* Non-memory mapped framebuffers are expected to have a RAS_DATA
       value of NULL */
	if (cs_isroot(pDraw) && (bitsPerPixel%8==0) &&
	   (plane==(stuff->planeMask&plane)) &&
           ((rast = canvas_get_screenpart((RCANVAS)(entity_addr(pDraw)))) != NULL) &&
           ((rasdata = Get_Raster(rast, RAS_DATA)) != NULL)
	   ) {
           /* speed hack .. */

      unsigned char *p;
      int linebytes, sline;
      char *shmaddr  = shmdesc->addr + stuff->offset;

      /* since we cheat, we have to pull the cursor oursleves */
      cv_cursorout();

      /* Inform source framebuffer its about to be copied. */
      Dispatch_Raster(rast, 0, -1);
      linebytes = Get_Raster(rast, RAS_LINEBYTES);

      /* loop thru the data, and dump it a line at a time to the psio buffer */
      for (p = rasdata+(int)((stuff->x*(bitsPerPixel/8))+stuff->y*linebytes),
	   sline = 0;
	   sline < height; 
	   sline++, p += linebytes, shmaddr += widthBytesLine)	{
        xnewscopy(shmaddr, (char *)p, widthBytesLine);
      }
    }
    else { /* the slower way ... */
        REF Fakecv;
        REF pGC;
        GRAPHICS_CONTEXT gcont;
        CONTEXT ctx;

        Fakecv = cs_create_orphan_canvas(bitsPerPixel, depth,
		     stuff->width, height, cs_screeninfo(pDraw));
        pGC = GetScratchGC(depth, cs_screeninfo(Fakecv));
	/*
	 * cs_xcopyarea does not handle the case where the
	 * src drawable is retained *and* is obscured by an inferior, *and*
	 * subwindowMode is IncludeInferiors. In this case, the
	 * correct behavior would be to get the bits from the screen
	 * for the part of the image that's obscured by the inferior,
	 * and get the part of the image that's obscured by a noninferior
	 * from the backing-store. Since this is not implemented, the
	 * following if statement will effectively cause GetImage to  
	 * ClipByChildren in case the drawable is a window with BackingStore
	 * turned on.
	 */
	if (!canvas_get_retainedpart(ocanvas_of(pDraw)))
            cs_paintthrough(pGC);	/* Have to be able to get inferiors */
        cs_paintouter(pGC);		/* Get borders */
        xcs_setdrawableonly(pGC, gcont, ctx, pDraw);
        if (xcs_type(pDraw) == DRAWABLE_WINDOW)
	    cv_validate_clip(rcanvas_of(pDraw), gcont->drawthrough, 
			     gcont->paintouter, 0);
        stuff->x += bw;		/* adjust for borders */
        stuff->y += bw;
    
        (void) cs_xcopyarea(pGC, Fakecv, 0, 0, stuff->x,
		       stuff->y, (int)(stuff->x+stuff->width),
		       (int) (stuff->y+height), 0);
    
    /* Note that this only works for some Depths & scanlinePads */
    /* This will work for all Sun fbs known by 09/18/90. Future 
       fbs may have to REVISIT this code */
    
    /* REMINDMMP Does cs_read_from_canvas return 0s for masked out 
     planes ? it had better, we assume it does ! */
    
     /* Portability alert --- The depth below defaults to 8 for anything
      unknown !!!! Careful, now. Also, The scanlinePad is always 
      assumed to be RAS_ALIGN_32, whereas it should get the visual's
      scanlinePad, and set it accordingly ! */
    
	    cs_read_from_canvas(Fakecv,
	        ((bitsPerPixel == 1) ? RAS_DEPTH_1 : 
	         (bitsPerPixel == 32) ? RAS_DEPTH_32 : RAS_DEPTH_8) 
	         | RAS_ALIGN_32, (shmdesc->addr+stuff->offset),
		 stuff->planeMask);
    
	    decref(Fakecv);
	    FreeScratchGC(pGC);
    }
  }
  else { /* XYPixmap */
      /* Clear the bits, as we are going to OR in the real stuff */
      memset((shmdesc->addr+stuff->offset), 0, length);
      stuff->x += bw;		/* adjust for borders */
      stuff->y += bw;
      xcs_getXYimage (pDraw,
		    stuff->x,
		    stuff->y,
		    stuff->width, 
		    height,
		    stuff->planeMask,
		    (shmdesc->addr+stuff->offset));
  }
  
  if (client->swapped) {
	int n;
    	swaps(&xgi.sequenceNumber, n);
    	swapl(&xgi.length, n);
	swapl(&xgi.visual, n);
	swapl(&xgi.size, n);
  }
  WriteToClient(client, sizeof(xShmGetImageReply), (char *)&xgi);
  return(client->noClientException);
}

static REF
fbShmCreatePixmap (pScreen, width, height, depth, addr)
SCREENINFO	pScreen;
int		width;
int		height;
int		depth;
char	*addr;
{
  int i, ras_depth;
  DEPTH pDepth;
      if (depth != 1) {
         pDepth = pScreen->allowedDepths;
          for (i=0; i< pScreen->numDepths; i++, pDepth++)
	     if (cs_depth_depth(pDepth) == depth) {
	         ras_depth = pDepth->rasDepth;
	         break;
	     }
      }
      else
	  ras_depth = 1;

    return my_createpixmap(pScreen, width, height, ras_depth, depth, addr);
}


static int
ProcShmCreatePixmap(client)
    register ClientPtr client;
{

  REF pMap;
  REF pDraw;
  DEPTH pDepth;
  register int i;
  ShmDescPtr shmdesc;
  int ras_depth;
  REQUEST(xShmCreatePixmapReq);

  REQUEST_SIZE_MATCH(xShmCreatePixmapReq);
  client->errorValue = stuff->pid;
  if (!sharedPixmaps)
    return BadImplementation;
  LEGAL_NEW_RESOURCE(stuff->pid, client);
  pDraw = LOOKUP_DRAWABLE(stuff->drawable, client);
  if (is_ref_zero(pDraw)) 
    {        /* can be inputonly */
      pDraw = LookupWindow(stuff->drawable, client);
      if (is_ref_zero(pDraw))
	return (BadDrawable);
    }
  VERIFY_SHMPTR(stuff->shmseg, stuff->offset, TRUE, shmdesc, client);
  if (!stuff->width || !stuff->height)
    {
	client->errorValue = 0;
        return BadValue;
    }
    if (stuff->depth != 1) {
       pDepth = cs_screeninfo(pDraw)->allowedDepths;
        for (i=0; i< cs_screeninfo(pDraw)->numDepths; i++, pDepth++)
	   if (cs_depth_depth(pDepth) == stuff->depth) {
	       ras_depth = pDepth->rasDepth;
               goto CreatePmap;
	   }
	client->errorValue = stuff->depth;
        return BadValue;
    }
    else
	ras_depth = 1;

CreatePmap:

  VERIFY_SHMSIZE(shmdesc, stuff->offset,
		 PixmapBytePad((int)stuff->width, stuff->depth) * stuff->height,
		 client);
  pMap = my_createpixmap(cs_screeninfo(pDraw), stuff->width,
			  stuff->height, ras_depth, stuff->depth,
			  shmdesc->addr + stuff->offset);
  if (!is_ref_zero(pMap))
    {
      AddREFResource(stuff->pid, RT_PIXMAP, pMap);
      shmdesc->refcnt++;

      if (AddResource(stuff->pid, ShmPixType, (pointer)shmdesc))
	return(client->noClientException);
      FreeResource(stuff->pid, 1);

    }
  else
    return (BadAlloc);
}

static int
ProcShmDispatch (client)
    register ClientPtr	client;
{
    REQUEST(xReq);
    switch (stuff->data)
    {
    case X_ShmQueryVersion:
	return ProcShmQueryVersion(client);
    case X_ShmAttach:
	return ProcShmAttach(client);
    case X_ShmDetach:
	return ProcShmDetach(client);
    case X_ShmPutImage:
	return ProcShmPutImage(client);
    case X_ShmGetImage:
	return ProcShmGetImage(client);
    case X_ShmCreatePixmap:
	return ProcShmCreatePixmap(client);
    default:
	return BadRequest;
    }
}

static void
SShmCompletionEvent(from, to)
    xShmCompletionEvent *from, *to;
{
    to->type = from->type;
    cpswaps(from->sequenceNumber, to->sequenceNumber);
    cpswapl(from->drawable, to->drawable);
    cpswaps(from->minorEvent, to->minorEvent);
    to->majorEvent = from->majorEvent;
    cpswapl(from->shmseg, to->shmseg);
    cpswapl(from->offset, to->offset);
}

static int
SProcShmQueryVersion(client)
    register ClientPtr	client;
{
    register int n;
    REQUEST(xShmQueryVersionReq);

    swaps(&stuff->length, n);
    return ProcShmQueryVersion(client);
}

static int
SProcShmAttach(client)
    ClientPtr client;
{
    register int n;
    REQUEST(xShmAttachReq);
    swaps(&stuff->length, n);
    swapl(&stuff->shmseg, n);
    swapl(&stuff->shmid, n);
    return ProcShmAttach(client);
}

static int
SProcShmDetach(client)
    ClientPtr client;
{
    register int n;
    REQUEST(xShmDetachReq);
    swaps(&stuff->length, n);
    swapl(&stuff->shmseg, n);
    return ProcShmDetach(client);
}

static int
SProcShmPutImage(client)
    ClientPtr client;
{
    register int n;
    REQUEST(xShmPutImageReq);
    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    swapl(&stuff->gc, n);
    swaps(&stuff->totalWidth, n);
    swaps(&stuff->totalHeight, n);
    swaps(&stuff->srcX, n);
    swaps(&stuff->srcY, n);
    swaps(&stuff->srcWidth, n);
    swaps(&stuff->srcHeight, n);
    swaps(&stuff->dstX, n);
    swaps(&stuff->dstY, n);
    swapl(&stuff->shmseg, n);
    swapl(&stuff->offset, n);
    return ProcShmPutImage(client);
}

static int
SProcShmGetImage(client)
    ClientPtr client;
{
    register int n;
    REQUEST(xShmGetImageReq);
    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    swaps(&stuff->x, n);
    swaps(&stuff->y, n);
    swaps(&stuff->width, n);
    swaps(&stuff->height, n);
    swapl(&stuff->planeMask, n);
    swapl(&stuff->shmseg, n);
    swapl(&stuff->offset, n);
    return ProcShmGetImage(client);
}

static int
SProcShmCreatePixmap(client)
    ClientPtr client;
{
    register int n;
    REQUEST(xShmCreatePixmapReq);
    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    swaps(&stuff->width, n);
    swaps(&stuff->height, n);
    swapl(&stuff->shmseg, n);
    swapl(&stuff->offset, n);
    return ProcShmCreatePixmap(client);
}

static int
SProcShmDispatch (client)
    register ClientPtr	client;
{
    REQUEST(xReq);
    switch (stuff->data)
    {
    case X_ShmQueryVersion:
	return SProcShmQueryVersion(client);
    case X_ShmAttach:
	return SProcShmAttach(client);
    case X_ShmDetach:
	return SProcShmDetach(client);
    case X_ShmPutImage:
	return SProcShmPutImage(client);
    case X_ShmGetImage:
	return SProcShmGetImage(client);
    case X_ShmCreatePixmap:
	return SProcShmCreatePixmap(client);
    default:
	return BadRequest;
    }
}
