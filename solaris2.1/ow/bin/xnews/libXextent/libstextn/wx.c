#ident "@(#)wx.c	24.26 91/10/15 SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#ifdef WINDOWGRABBER
/*
 *-----------------------------------------------------------------------
 *	
 * This file implements the shareable portion of the SUN_DGA extension
 *
 *-----------------------------------------------------------------------
 */

#define NEED_REPLIES
#define NEED_EVENTS
#include <string.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/Xprotostr.h>

#include <Xext/wx.h>
#include <X11server/misc.h>
#include <X11server/dix.h>
#include <X11server/dixutil.h>
#include <X11server/dixstruct.h>
#include <Core/core.h>
#include <X11server/extnsionst.h>
#include <cscript/cs_cmap.h>
#include <X11server/resource.h>

typedef struct cmap_grab_record {
	struct cmap_grab_record *next;
	XID			grab_id;
	XID			cmap_id;
	int			flag;
	ClientPtr		client;
	} CMAP_GRAB_RECORD;

CMAP_GRAB_RECORD *cmap_grab_list;
static RESTYPE cmap_grab_restype;

extern	char *sh_shared_retained_path;

int  WxReqCode;

#define BadCmapCookie		0
/*-
 *-----------------------------------------------------------------------
 * Actual window grabber code
 *-----------------------------------------------------------------------
 */
static void
wxWriteSwappedReply(pClient, size, pRep)
     ClientPtr		pClient;
     int		size;
     xGenericReply	*pRep;
{
  int n;

  swaps(&pRep->sequenceNumber, n);
  swapl(&pRep->data00, n);

  (void)WriteToClient(pClient, size, (char *) pRep);
}

static int
ProcGrabWindow(client,new)
     register ClientPtr client;
     int		new ;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = cs_wingrab_grab(pDraw,new);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcUnGrabWindow(client,new)
     register ClientPtr client;
     int		new ;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }

  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = cs_wingrab_ungrab(pDraw,new);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}


static int
ProcGrabWids(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xOWGXReq);
  REQUEST_SIZE_MATCH(xOWGXReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

  rep.data00 = cs_grab_wids(pDraw,stuff->number_objects);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcGrabBuffers(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xOWGXReq);
  REQUEST_SIZE_MATCH(xOWGXReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

  rep.data00 = cs_grab_buffers(pDraw,stuff->number_objects);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcUnGrabBuffers(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xResourceReq);
  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

/*
** Tell server to release token ( if really grabbed by this client ).
*/
  rep.data00 = cs_ungrab_buffers(pDraw);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}


static int
ProcGrabFCS(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xOWGXReq);
  REQUEST_SIZE_MATCH(xOWGXReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

  rep.data00 = cs_grab_fcs(pDraw,stuff->number_objects);

  if (client->swapped) 
    wxWriteSwappedReply(client,rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcGrabZbuf(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xOWGXReq);
  REQUEST_SIZE_MATCH(xOWGXReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

  rep.data00 = cs_grab_zbuf(pDraw,stuff->number_objects);

  if (client->swapped) 
    wxWriteSwappedReply(client,rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcGrabStereo(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;

  REQUEST(xOWGXReq);
  REQUEST_SIZE_MATCH(xOWGXReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;

  rep.data00 = cs_grab_stereo(pDraw,stuff->number_objects);

  if (client->swapped) 
    wxWriteSwappedReply(client,rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcGrabColormap (client, new)
    register ClientPtr client;
    int			new;
{
  xGenericReply rep;
  COLORMAP pmap;
  REQUEST(xResourceReq);
  static int CmapGrabAddResource();

  REQUEST_SIZE_MATCH(xResourceReq);
  pmap = (COLORMAP) LookupIDByType(stuff->id, RT_COLORMAP);
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  if (pmap) {
	rep.data00 = cs_cmapgrab_grab(pmap, new);
	if (rep.data00 && (CmapGrabAddResource(client, stuff->id, new) != 0)) {
		cs_cmapgrab_release(pmap, new);
		rep.data00 = BadCmapCookie;
		}
	}
  else {
	rep.data00 = BadCmapCookie;
	}
  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}


int
ProcUnGrabColormap (client, new)
    register ClientPtr client;
    int			new;
{
  xGenericReply rep;
  COLORMAP pmap;
  REQUEST(xResourceReq);
  static int CmapGrabFreeResource();

  REQUEST_SIZE_MATCH(xResourceReq);
  pmap = (COLORMAP) LookupIDByType(stuff->id, RT_COLORMAP);

  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  if (pmap) {
	rep.data00 = cs_cmapgrab_release(pmap, new);
	if ((rep.data00 == 0) &&
	    (CmapGrabFreeResource(client, stuff->id, new) != 0)) {
		rep.data00 = -1;
		}
	}
  else {
	rep.data00 = -1;
	}
  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return client->noClientException;
}


static int
ProcGrabRetainedWindow(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = cs_sharedretained(pDraw, pDraw);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcUnGrabRetainedWindow(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }

  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = cs_sharedretained(pDraw, 0);

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}



static int
ProcGetRetainedPath(client)
     register ClientPtr client;
{
  xOWGXRtndPathReply rep;
  REF pDraw;
  REQUEST(xResourceReq);
  int n;

  REQUEST_SIZE_MATCH(xResourceReq);

  rep.type = X_Reply;
  rep.pad = 0;
  rep.sequenceNumber = client->sequence;
  rep.length = sizeof(xOWGXRtndPathReply) - sizeof(xReply);
  rep.path[0] = 0;
  if (sh_shared_retained_path)
    strcpy(rep.path, sh_shared_retained_path);  

  if (client->swapped) {
    swapl(&rep.length, n);
    swaps(&rep.sequenceNumber, n);
  }
  WriteToClient(client, sizeof(xOWGXRtndPathReply), (unsigned char *)&rep);
  return(client->noClientException);
}



static int
ProcDgaQueryVersion(client)
    register ClientPtr client;
{
    REQUEST(xDgaQueryVersionReq);
    xDgaQueryVersionReply rep;
    register int n;

    REQUEST_SIZE_MATCH(xDgaQueryVersionReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.majorVersion = SUN_DGA_MAJOR_VERSION;
    rep.minorVersion = SUN_DGA_MINOR_VERSION;
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swaps(&rep.majorVersion, n);
	swaps(&rep.minorVersion, n);
    }
    WriteToClient(client, sizeof(xDgaQueryVersionReply), (char *) &rep);
    return (client->noClientException);
}



static int
SProcDgaQueryVersion(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xDgaQueryVersionReq);

    swaps(&stuff->length, n);
    return ProcDgaQueryVersion(client);
}


static int
ProcGrabPixmap(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);
extern unsigned long sh_wg_shpx_client_id;

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }
  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = 0;
  sh_wg_shpx_client_id = (unsigned long) client;
  if (cs_sharedpixmap(pDraw, 1))
     rep.data00 = sh_wg_shpx_client_id;

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}

static int
ProcUnGrabPixmap(client)
     register ClientPtr client;
{
  xGenericReply rep;
  REF pDraw;
  REQUEST(xResourceReq);
extern unsigned long sh_wg_shpx_client_id;

  REQUEST_SIZE_MATCH(xResourceReq);
  pDraw = LOOKUP_DRAWABLE(stuff->id, client);
  if (is_ref_zero(pDraw)) {
    pDraw = LookupWindow(stuff->id, client);
    if (is_ref_zero(pDraw))
      return (BadDrawable);
  }

  rep.type = X_Reply;
  rep.length = 0;
  rep.sequenceNumber = client->sequence;
  rep.data00 = 0;
  sh_wg_shpx_client_id = (unsigned long) client;
  if (cs_sharedpixmap(pDraw, 0))
     rep.data00 = sh_wg_shpx_client_id;

  if (client->swapped) 
    wxWriteSwappedReply(client, sizeof(xGenericReply), &rep);
  else
    WriteToClient(client, sizeof(xGenericReply), (unsigned char *)&rep);
  return(client->noClientException);
}




/*-
 *-----------------------------------------------------------------------
 * ProcWxDispatch  --
 *	
 *     Dispatch for Wx 
 *
 *-----------------------------------------------------------------------
 */
int
ProcWxDispatch(client)
     register ClientPtr client;
{
  REQUEST(xResourceReq);

  switch( stuff->pad )
  {
    case X_WxGrab:
      return ProcGrabWindow(client,0);
    case X_WxGrab_New:
      return ProcGrabWindow(client,1);
    case X_WxUnGrab:
      return ProcUnGrabWindow(client,0);
    case X_WxUnGrab_New:
      return ProcUnGrabWindow(client,1);
    case X_WxGrabColormap:
      return ProcGrabColormap(client,0);
    case X_WxGrabColormapNew:
      return ProcGrabColormap(client,1);
    case X_WxUnGrabColormap:
      return ProcUnGrabColormap(client,0);
    case X_WxUnGrabColormapNew:
      return ProcUnGrabColormap(client,1);
    case X_WxGrabWids:
      return ProcGrabWids(client);
    case X_WxGrabFCS:
      return ProcGrabFCS(client);
    case X_WxGrabZbuf:
      return ProcGrabZbuf(client);
    case X_WxGrabStereo:
      return ProcGrabStereo(client);
    case X_WxGrabBuffers:
      return ProcGrabBuffers(client);
    case X_WxUnGrabBuffers:
      return ProcUnGrabBuffers(client);
    case X_WxGrabRetained:
      return ProcGrabRetainedWindow(client);
    case X_WxUnGrabRetained:
      return ProcUnGrabRetainedWindow(client);
    case X_WxGetRetainedPath:
      return ProcGetRetainedPath(client);
    case X_DgaQueryVersion:
      return ProcDgaQueryVersion(client);
    case X_WxGrabPixmap:
      return ProcGrabPixmap(client);
    case X_WxUnGrabPixmap:
      return ProcUnGrabPixmap(client);
    default:
      return(BadRequest);
  }
}

int
SProcWxDispatch(client)
     register ClientPtr client;
{
  REQUEST(xReq);
  register int n ;

  swaps(&stuff->length, n) ;
  switch( stuff->data )
  {
    case X_WxGrab:
    case X_WxGrab_New:
    case X_WxUnGrab:
    case X_WxUnGrab_New:
    case X_WxGrabColormap:
    case X_WxGrabColormapNew:
    case X_WxUnGrabColormap:
    case X_WxUnGrabColormapNew:
    case X_WxUnGrabBuffers:
    case X_WxGrabRetained:
    case X_WxUnGrabRetained:
    case X_WxGetRetainedPath:
    case X_WxGrabPixmap:
    case X_WxUnGrabPixmap:
    {
      REQUEST(xResourceReq);
      swapl(&stuff->id, n);
      break ;
    }
    case X_WxGrabFCS:
    case X_WxGrabZbuf:
    case X_WxGrabStereo:
    case X_WxGrabBuffers:
    case X_WxGrabWids:
    {
      REQUEST(xOWGXReq);
      swapl(&stuff->id, n) ;
      swapl(&stuff->number_objects, n) ;
      break ;
    }
    case X_DgaQueryVersion:
      return SProcDgaQueryVersion(client);
    default:
      return(BadRequest);
  }

  return (ProcWxDispatch (client));
}

static void
WxReset(){}


/* return 0 for success, nonzero for failure */
static int
CmapGrabAddResource(client, cmap_id, flag)
ClientPtr	client;
XID		cmap_id;
int		flag;
{
	CMAP_GRAB_RECORD	*recp;
	XID			fake_id;

	fake_id = FakeClientID(client->index);
	if (AddResource(fake_id, cmap_grab_restype, NULL) != TRUE)
		return -1;
	recp = (CMAP_GRAB_RECORD *) xalloc(sizeof(CMAP_GRAB_RECORD));
	if (recp == 0) {
		FreeResource(fake_id, cmap_grab_restype);
		return -1;
		}
	recp->next = cmap_grab_list;
	cmap_grab_list = recp;
	recp->grab_id = fake_id;
	recp->cmap_id = cmap_id;
	recp->flag = flag;
	recp->client = client;
	return 0;
}


/* return 0 for success, nonzero for failure */
static int
CmapGrabFreeResource(client, cmap_id, flag)
ClientPtr	client;
XID		cmap_id;
int		flag;
{
	CMAP_GRAB_RECORD	*recp, **prevp;

	prevp = &cmap_grab_list;
	recp = cmap_grab_list;
	while (recp) {
		if ((recp->cmap_id == cmap_id) && (recp->flag == flag) &&
		    (recp->client == client)) {
			FreeResource(recp->grab_id, cmap_grab_restype);
			*prevp = recp->next;
			xfree(recp);
			return 0;
			}
		prevp = &recp->next;
		recp = recp->next;
		}
	return -1;
}


/* return 0 for success, nonzero for failure */
static int
CmapGrabFreeClientResource(data, grab_id)
pointer     data;
XID         grab_id;
{
	CMAP_GRAB_RECORD	*recp, **prevp;
	COLORMAP		cmap;

	prevp = &cmap_grab_list;
	recp = cmap_grab_list;
	while (recp) {
		if (recp->grab_id == grab_id) {
  			cmap = (COLORMAP) LookupIDByType(recp->cmap_id,
			    RT_COLORMAP);
			if (cmap)
				cs_cmapgrab_release(cmap, recp->flag);
			*prevp = recp->next;
			xfree(recp);
			return 0;
			}
		prevp = &recp->next;
		recp = recp->next;
		}
	return -1;
}


/*-
 *-----------------------------------------------------------------------
 * Wx extension init
 *
 * Called from InitExtensions in server/dix/extension.c
 * we have no events or errors.
 *	
 *-----------------------------------------------------------------------
 */

void
WxExtensionInit()
{
  ExtensionEntry *extEntry;

  extEntry = AddExtension("SUN_DGA", 0, 0, ProcWxDispatch,
			  SProcWxDispatch, WxReset, StandardMinorOpcode);
  if (extEntry && AddExtensionAlias("SunWindowGrabber", extEntry) &&
    (cmap_grab_restype = CreateNewResourceType(CmapGrabFreeClientResource))) {
    WxReqCode = extEntry->base;
  } else {
    osi_server_shutdown(SHUTDOWN_FATAL,"AddExtension(SUN_DGA) failed",
					"wx.c:WxExtensionInit()");
  }
}          
#endif WINDOWGRABBER

