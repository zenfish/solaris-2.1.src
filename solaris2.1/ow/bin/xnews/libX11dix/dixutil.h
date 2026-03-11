/*
 * WARNING: this file will be going away... soon.
 *	    use <X11server/dixutil.h> instead.
 *	-jackson
 ************************************************
 *
 * misc macros for handling request validation
 *
 * @(#)dixutil.h 24.1 90/08/06
 */

#define SAME_SCREENS(a, b) (\
    (a.pScreen == b.pScreen))

#define LEGAL_NEW_RESOURCE(id,client)\
    if (!LegalNewID(id,client)) \
    {\
        client->errorValue = id;\
        return(BadIDChoice);\
    }

#define LOOKUP_DRAWABLE(did, client)\
    ((did != INVALID && client->lastDrawableID == did) ? \
     client->lastDrawable : LookupDrawable(did, client))

#define VERIFY_GC(pGC, rid, client)\
    if (rid != INVALID && client->lastGCID == rid)\
    {\
        pGC = client->lastGC;\
    }\
    else\
    {\
	pGC = REFLookupIDByType(rid, RT_GC);\
        if (is_ref_zero(pGC))\
        {\
	    client->errorValue = rid;\
	    return (BadGC);\
        }\
    }

/* Note the check for INVALID - this is required to keep dumb users and
 * nasty validation suites from killing us by tossing in the INVALID ID
 *
 * there may be a more efficient way to handle this (probably by putting 
 * it in Xlib), but putting it elsewhere in the macro requires checks 
 * in several places, and better (it seems) an extra two conditionals than
 * lots of duplicate code.
 */
#define VALIDATE_DRAWABLE_AND_GC(drawID, pDraw, pGC, client)\
    if (drawID == INVALID)	{\
	client->errorValue = drawID;\
	return (BadDrawable);\
    }\
    if (stuff->gc == INVALID)	{\
	client->errorValue = stuff->gc;\
	return (BadGC);\
    }\
    if ((client->lastDrawableID != drawID) || (client->lastGCID != stuff->gc))\
    {\
        if (client->lastDrawableID != drawID)\
	{\
    	    pDraw = REFLookupIDByClass(drawID, RC_DRAWABLE);\
    	    if (is_ref_zero(pDraw))\
	    {\
	        client->errorValue = drawID; \
                return (BadDrawable);\
	    }\
	    if ((xcs_type(pDraw) == DRAWABLE_WINDOW) || \
		(xcs_type(pDraw) == DRAWABLE_PIXMAP))\
    	    {\
	        client->lastDrawable = pDraw;\
	        client->lastDrawableID = drawID;\
	    }\
            else\
	    {\
	        client->errorValue = drawID;\
                return (BadDrawable);\
	    }\
        }\
        else\
	    pDraw = client->lastDrawable;\
        if (client->lastGCID != stuff->gc)\
	{\
	    pGC = REFLookupIDByType(stuff->gc, RT_GC);\
            if (is_ref_zero(pGC))\
            {\
	        client->errorValue = stuff->gc;\
	        return (BadGC);\
            }\
            client->lastGC = pGC;\
            client->lastGCID = stuff->gc;\
        }\
        else\
            pGC = client->lastGC;\
        if ((((GC *)entity_addr(pGC))->depth != cs_depth(pDraw))\
	  || ((((GC *)entity_addr(pGC))->pScreen) != cs_screeninfo(pDraw)))\
	{\
            client->errorValue = stuff->gc;\
	    client->lastGCID = INVALID;\
            client->lastGC = NULLREF;\
	    return (BadMatch);\
         }\
    }\
    else\
    {\
        pGC = client->lastGC;\
        pDraw = client->lastDrawable;\
    }

