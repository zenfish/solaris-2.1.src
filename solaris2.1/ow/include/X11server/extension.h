/*
 * @(#)extension.h 24.3 91/04/17
 */
/***********************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * extension.h - 
 */

#ifndef EXTENSION_H
#define EXTENSION_H 

/****************************************************************
 *  extension.h: static bindings for extending X protocol.  
 *
 *  Each protocol extension is encapsulated in the following record:
 *  
 *      typedef struct _extension_entry {
 *          char *name;                  
 *          int base;                   
 *          void (* InitProc)();          
 *          int (* MainProc)();          
 *      } EXTENSION_ENTRY;
 *  
 *  When Dispatch() gets a request type > 128, it calls
 *  XDispatchToExtension. This routine looks in the extension table for the
 *  the (MainProc) to call.  It gets one parameter, char *request (the
 *  string returned from ReadRequestFromClient).  MainProc() should return 
 *  a status flag to the disptacher.  In main(), the init procedure
 *  for each loaded extension is called.  
 *  
 *  Extension procedures to call when a GC is created and destroy are
 *  defined in gc.h (in the include directory)
 *  
 ****************************************************************/

#define GetGCAndDrawableAndValidate(gcID, pGC, drawID, pDraw, client)\
{\
REF	tmp;	\
    if ((client->lastDrawableID != drawID) || (client->lastGCID != gcID))\
    {\
	if (client->lastDrawableID != drawID)\
	{\
	    pDraw = (DrawablePtr)LookupIDByClass(drawID, RC_DRAWABLE);\
	    if (!pDraw)\
	    {\
		client->errorValue = drawID; \
		return (BadDrawable);\
	    }\
	    assign_ref(tmp, (ENTITY*)pDraw);\
	    if ((xcs_type(tmp) == DRAWABLE_WINDOW) || \
		(xcs_type(tmp) == DRAWABLE_PIXMAP))\
	    {\
		client->lastDrawable = tmp;\
		client->lastDrawableID = drawID;\
	    }\
	    else\
	    {\
		client->errorValue = drawID;\
		return (BadDrawable);\
	    }\
	}\
	else\
	    pDraw = (DrawablePtr)entity_addr(client->lastDrawable);\
	if (client->lastGCID != gcID)\
	{\
	    pGC = (GCPtr) LookupIDByType(gcID, RT_GC);\
	    if (!pGC)\
	    {\
		client->errorValue = gcID;\
		return (BadGC);\
	    }\
	    assign_ref(tmp, pGC);\
	    client->lastGC = tmp;\
	    client->lastGCID = gcID;\
	}\
	else\
	    pGC = (GCPtr) entity_addr(client->lastGC);\
	assign_ref(tmp, (ENTITY*)pDraw);\
	if ((pGC->depth != cs_visual_depth(tmp)) || \
	    (pGC->pScreen != cs_screene(tmp)))\
	{\
	    client->errorValue = gcID;\
	    client->lastGCID = 0;\
	    return (BadMatch);\
	 }\
    }\
    else\
    {\
	pGC = (GCPtr) entity_addr(client->lastGC);\
	pDraw = (DrawablePtr) entity_addr(client->lastDrawable);\
    }\
    ValidateGC(pDraw, pGC);\
}


extern pointer	LookupIDByClass();
extern pointer	LookupIDByType();
typedef pointer	DrawablePtr;
typedef pointer	PixmapPtr;
typedef pointer	CharInfoPtr;

#endif /* EXTENSION_H */
