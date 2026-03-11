#ident "@(#)X11.c	24.31 92/01/29 LIBX11SERVER SMI"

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


/*
 * X11.c - X11 stubs.
 * Interfaces taken directly from the MIT X11 Sample Server,
 * with the internals replaced.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <fcntl.h>

#include <palloc/palloc.h>
#include <cscript/cscript.h>
#include <NeWS/PostScript.h>
#include <nucleus/account.h>

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/os.h>
#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/opaque.h>
#include <cscript/servermd.h>
#include <X11server/input.h>
#include <Xau/Xauth.h>
#define UNDEF_EXTERN
#include <X11server/scrnintstr.h>
#undef UNDEF_EXTERN
#include <X11server/miscstruct.h>

/* For stdcmap_prop_create */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <sys/socket.h>
#include <netinet/in.h>

extern void 	InitExtensions();
extern int 	DlInitExtensions();
extern void 	QueryMinMaxKeyCodes();
extern void 	DefineInitialRootWindow();
extern void 	InitProcVectors();
extern void 	InitEvents();
extern void 	CreateGCperDepthArray();
extern ClientPtr NewClient();
extern int	X11();
extern char	*dnet_ntoa();
extern struct object *find_package();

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

extern char *getenv();

extern REF WindowTable[];

extern int (* ProcVector[256]) ();
extern int (* SwappedProcVector[256]) ();

xConnSetupPrefix connSetupPrefix;
char *ConnectionInfo;
char whichByteIsFirst;

int connBlockScreenStart;
int FromXDM;
unsigned char *minfree;

ClientPtr clients[MAXCLIENTS];

/* ClientPtr ConnectionTranslation[MAXCLIENTS];
*/

int isItTimeToYield;

extern int nextFreeClientID;


/*
** Creates a Standard Colormap property 'XA_RGB_DEFAULT_MAP' on the root 
** window of the given screen which describes NeWS color cube in the
** StaticColor colormap.
*/

static void
stdcmap_prop_create (screen)
SCREENINFO 	screen;

{
	int			error;
	XStandardColormap	contents;
	register COLORMAP	cmap;
	REF			rootcv;

	/* 
	** Create property only for screens with an 8-bit color visual.
        **
	** REMINDDDJ: we may eventually want to advertise the contents of
	** the 4-bit StaticColor colormap as well.
	*/
	cmap = staticmaps_get_default(screen, 8);
	if (!cmap || cmap->class != StaticColor)
		return;

        /* ensure there is a color cube attached to this colormap */
        if (is_ref_zero(cs_cmap_colcube_ref(cmap)))
            return;

        /* get description of cube */        
	if (!cs_colcube_get_X11_description(cs_cmap_colcube_ref(cmap), &contents))
	    return;

	/* prepare rest of property fields */
	contents.colormap	= cmap->mid;
	contents.visualid	= cs_visual_vid(cmap->pVisual);
	contents.killid		= 0; /* never try to free these colors */	

	/* create property on the root window of the screen */	
	rootcv = screen->canvases;
	if (!change_property(rootcv, XA_RGB_DEFAULT_MAP, XA_RGB_COLOR_MAP,
		32, PropModeReplace, sizeof(XStandardColormap)>>2, 
		(char *) &contents, &error))
			osi_server_shutdown(SHUTDOWN_ABORT,"change_property(XA_RGB_DEFAULT_MAP) failed", "X11.c:stdcmap_prop_create()");
}


#define SVENV_PROP_NAME	"_SUN_SUNVIEW_ENV"

/* Helper function used by svenv_init */
static void
svenv_propcreate (cv, data, length)
REF	cv;
char	*data;
int	length;

{
	Atom	name_atom;
	int	error;

	/* intern atom for propery name */
    	name_atom = MakeAtom(SVENV_PROP_NAME, strlen(SVENV_PROP_NAME), 1);

	/* create property */
	if (!change_property(cv, name_atom, XA_STRING, 8, 
		 	     PropModeReplace, length, data, &error))
		osi_server_shutdown(SHUTDOWN_ABORT, "change_property(SVENV_PROP_NAME) failed", "X11.c:svenv_propcreate()");
}


/*
** Initialize the Sunview environment property on the root canvas of
** this screen.  Information from this property will be used by svenv(1)
** to set up the client environment.
**
** A property is only created if the screen supports Sunview binary 
** compatibility.
**
** Note: it is necessary to side-effect the server's environment as
** well so that programs run with 'runprogram' will work. 
**
** REMINDDDJ: Programs run with 'runprogram' won't work on other than the 
** last configured screen unless they run svenv(1).
*/

void
svenv_init (screen)
SCREENINFO	screen;

{
	char	*propdata;
	int	length;

	/* Does this screen support SV bin compat?  If not, do nothing */
	if (!osi_svenv_get(screen, &propdata, &length))
		osi_server_shutdown(SHUTDOWN_ABORT, "cannot get Sunview environment information", "X11.c:svenv_init()");
	if (!propdata)
		return;

	/* create property */
	svenv_propcreate(screen->canvases, propdata, length);

	/* side-effect server environment */
	osi_svenv_setserver(propdata);

	free(propdata);
}



#define PERDEPTHCMAPS_PROP_NAME	"_SUN_PER_DEPTH_CMAPS"


/*
** Create a property on the root window which advertises the min and max
** numbers of installed colormaps for each depth supported by the screen.
*/

void
perdepthcmaps_init (screen)
SCREENINFO	screen;

{
    Atom		name_atom;
    PerDepthCmaps	*stuff;
    DepthMinMaxCmaps	*dmmc;
    int			length, i;
    DEPTH		pDepth;
    int			error;
    
    length = sizeof(PerDepthCmaps) + (screen->numDepths-1) * sizeof(DepthMinMaxCmaps);
    if (!(stuff = (PerDepthCmaps *)ALLOCATE_LOCAL(length)))
	osi_server_shutdown(SHUTDOWN_ABORT, "out of ALLOCATE_LOCAL memory","X11.c:perdepthcmaps_init()");
    
    /* transfer info from screen */
    stuff->numDepths = screen->numDepths;
    for (i = 0, dmmc = stuff->dmmc, pDepth = screen->allowedDepths; 
	 i < screen->numDepths; 
	 i++, dmmc++, pDepth++) {
        dmmc->depth = pDepth->depth;
        dmmc->minInstalledMaps = pDepth->minInstalledCmaps;
        dmmc->maxInstalledMaps = pDepth->maxInstalledCmaps;
    }

    /* intern atom for propery name */
    name_atom = MakeAtom(PERDEPTHCMAPS_PROP_NAME, strlen(PERDEPTHCMAPS_PROP_NAME), 1);

    /* create property */
    if (!change_property(screen->canvases, name_atom, XA_INTEGER, 32, PropModeReplace, 
			 (length>>2), (char *) stuff, &error))
	osi_server_shutdown(SHUTDOWN_ABORT, "change_property(PERDEPTHCMAPS_PROP_NAME) failed", "X11.c:perdepthcmaps_init()");

    DEALLOCATE_LOCAL(stuff);
}



/*
 * InitX11
 * Initialize the X11 data structures.  In particular, take an array of 
 * objects, which are assumed to be canvas objects, and forge the ScreenInfo 
 * array from them.
 */
InitX11(numcanvases, cvarray)
int 		numcanvases;
struct object 	*cvarray;
{
    register int 	i;
    register struct object *cvobj;
    REF 	cv;
    void x_destroy_screen();

    if (!ConnectionInfo) {
	int indian = 1;

	whichByteIsFirst = (*(char *) &indian) ? 'l' : 'B';

	minfree = (unsigned char *)0;

	InitProcVectors();
#ifdef WINDOWGRABBER
	WxExtensionInit();
#endif WINDOWGRABBER    
#ifndef USE_DYNAMIC_LOADING
	ShmExtensionInit();
#endif  USE_DYNAMIC_LOADING
	InitExtensions();
        DlInitExtensions();
	InitEvents();

	/* Perform any operating system dependent initializations you'd like */
	OsInit();			/* currently just sets ColorDict up */

	if (!SetDefaultFont(defaultTextFont)) {
	    osi_server_message(MESSAGE_ERROR,"Could not open default font '%s'",
		   defaultTextFont);
	    osi_server_shutdown(SHUTDOWN_FATAL, "No fonts", "X11.c:InitX11()");
	}

	cvobj = corpus_of(getref(cvarray))->corpus.array.objects +
		cvarray->value.subarray.start;

	for (i=0; i<numcanvases; i++) {
		int screen_num;

		cv = getref(cvobj + i);		/* get REF to canvas */
		screen_num = cs_screeninfo(cv)->myNum;

		CreateGCperDepthArray(screen_num);
		CreateDefaultStipple(screen_num);

		cs_screeninfo(cv)->backingStoreSupport = Always;
		cs_screeninfo(cv)->saveUnderSupport = xTrue;

	        CreateRootWindow(screen_num);
		stdcmap_prop_create(cs_screeninfo(cv));
		svenv_init(cs_screeninfo(cv));
		perdepthcmaps_init(cs_screeninfo(cv));
	}

	DefineInitialRootWindow(WindowTable[0]);
	CreateConnectionBlock();
	InitKeyboardProperties();
/* REMIND
	we should turn off non-blocking I/O on standard input
	for SYSV as well
*/
#ifndef SYSV
	/* just to make dbx happy */
	{
	    int         fflags;
	    fflags = fcntl(0, F_GETFL, 0);
	    if (fflags > -1) {
		fflags &= ~FNDELAY;
		fcntl(0, F_SETFL, fflags);
	    }
	}
#endif
    }
}



void
NotImplemented()
{
    osi_server_shutdown(SHUTDOWN_ABORT, "Function not implemented", "X11.c:NotImplemented()");
}


/*****************
 * CloseDownConnection
 *****************/

CloseDownConnection(client)
    register ClientPtr client;
{
    register int cid = client->index;

    assert(client->index >= 1 && client->index < MAXCLIENTS);
    assert(clients[client->index] != NullClient);

    FreeClientResources(client);

    clients[cid] = NullClient;

    if (cid < nextFreeClientID)
        nextFreeClientID = cid;			/* Next free clients slot */

    while (!clients[currentMaxClients-1])
        currentMaxClients--;

    pfree((char *) client);
    MA_destroy(interpreter_family, x_client, sizeof(ClientRec));
}


extern int padlength[];

CreateConnectionBlock()
{
    xConnSetup 		setup;
    xWindowRoot 	root;
    xDepth		depth;
    xVisualType 	xvisual;
    xPixmapFormat 	format;
    int i, j, k,
        		lenofblock=0,
        		sizesofar = 0;
    char 		*pBuf;
    PIXMAPFORMAT 	formats;
    DISPLAYINFO		display;
    extern SCREENINFO	cs_get_screen_from_myNum();


    /* Leave off the ridBase and ridMask, these must be sent with 
       connection */


    setup.release = VENDOR_VERSION_X11;

    /*
     * per-server image and bitmap parameters are defined in Xmd.h
     */
    display = cs_displayinfo();
    setup.imageByteOrder = display->imageByteOrder;
    setup.bitmapScanlineUnit  = display->bitmapScanlineUnit;
    setup.bitmapScanlinePad = display->bitmapScanlinePad;
    setup.bitmapBitOrder = display->bitmapBitOrder;
    setup.numRoots = display->numScreens;
    setup.numFormats = display->numPixmapFormats;
    setup.motionBufferSize = MOTIONBUFFERSIZE;
    setup.nbytesVendor = strlen(VENDOR_STRING); 
    setup.maxRequestSize = MaxRequestSize();

    QueryMinMaxKeyCodes(&setup.minKeyCode, &setup.maxKeyCode);
    lenofblock = sizeof(xConnSetup) + 
            ((setup.nbytesVendor + 3) & ~3) +
	    (setup.numFormats * sizeof(xPixmapFormat)) +
            (setup.numRoots * sizeof(xWindowRoot));
    ConnectionInfo = (char *) palloc(server_pool, lenofblock);

    xnewscopy((char *)ConnectionInfo, (char *)&setup, sizeof(xConnSetup));
    sizesofar = sizeof(xConnSetup);
    pBuf = ConnectionInfo + sizeof(xConnSetup);

    xnewscopy(pBuf, VENDOR_STRING, (int) setup.nbytesVendor);
    sizesofar += setup.nbytesVendor;
    pBuf += setup.nbytesVendor;
    i = padlength[setup.nbytesVendor & 3];
    if (i)
    {
        char pad[4];
        xnewscopy(pBuf, pad, i);
        pBuf += i;
	sizesofar += i;
    }    

    formats = display->formats;
    for (i=0; i < (int)setup.numFormats; i++)
    {
	format.depth = cs_pxmapfmt_depth(&formats[i]);
	format.bitsPerPixel = cs_pxmapfmt_bitsPerPixel(&formats[i]);
	format.scanLinePad = cs_pxmapfmt_scanlinePad(&formats[i]);
	xnewscopy(pBuf, (char *)&format, sizeof(xPixmapFormat));
	pBuf += sizeof(xPixmapFormat);
	sizesofar += sizeof(xPixmapFormat);
    }

    connBlockScreenStart = sizesofar;
    for (i=0; i < (int)setup.numRoots; i++) 
    {
	VISUAL		*visuals, pVisual;
	DEPTH		pDepth;
	int		numdepths;

	SCREENINFO	screen;
	screen = cs_get_screen_from_myNum(i);
        root.windowId         = xcs_wid(WindowTable[i]);
        root.defaultColormap  = screen->defaultmap->mid;
        root.whitePixel       = screen->whitePixel;
	root.blackPixel       = screen->blackPixel;
        root.currentInputMask = 0;    /* filled in when sent */
        root.pixWidth 	      = screen->width;
        root.pixHeight 	      = screen->height;
        root.mmWidth 	      = screen->mmWidth;
	root.mmHeight 	      = screen->mmHeight;
        root.minInstalledMaps = screen->minInstalledCmaps;
        root.maxInstalledMaps = screen->maxInstalledCmaps; 
        root.backingStore = screen->backingStoreSupport;
        root.saveUnders = screen->saveUnderSupport;
        root.rootVisualID = cs_visual_vid(screen->pRootVisual);	
        root.rootDepth = screen->rootDepth;
	root.nDepths = screen->numDepths;
        xnewscopy(pBuf, (char *)&root, sizeof(xWindowRoot));
	sizesofar += sizeof(xWindowRoot);
        pBuf += sizeof(xWindowRoot);
	numdepths = screen->numDepths;
	pDepth = screen->allowedDepths;

	for(j = 0; j < numdepths; j++, pDepth++)
	{
	    lenofblock += sizeof(xDepth) + 
		    (cs_depth_numVids(pDepth) * sizeof(xVisualType));
	    ConnectionInfo = (char *) prealloc(ConnectionInfo, lenofblock);
            pBuf = ConnectionInfo + sizesofar;            
	    depth.depth    = cs_depth_depth(pDepth);
	    depth.nVisuals = cs_depth_numVids(pDepth);
	    xnewscopy(pBuf, (char *)&depth, sizeof(xDepth));
	    pBuf += sizeof(xDepth);
	    sizesofar += sizeof(xDepth);
	    visuals = cs_depth_vids(pDepth);
	    for(k = 0; k < (int)depth.nVisuals; k++)
	    {
		pVisual = visuals[k];
		xvisual.visualID 	= cs_visual_vid(pVisual);
		xvisual.class 		= cs_visual_class(pVisual);
		xvisual.bitsPerRGB      = cs_visual_bitsPerRGBValue(pVisual);
		xvisual.colormapEntries = cs_visual_ColormapEntries(pVisual);
		xvisual.redMask 	= cs_visual_redMask(pVisual);
		xvisual.greenMask 	= cs_visual_greenMask(pVisual);
		xvisual.blueMask 	= cs_visual_blueMask(pVisual);
		xnewscopy(pBuf, (char *)&xvisual, sizeof(xVisualType));
		pBuf += sizeof(xVisualType);
	        sizesofar += sizeof(xVisualType);
	    }
	}
    }
    connSetupPrefix.success = xTrue;
    connSetupPrefix.length = lenofblock/4;
    connSetupPrefix.majorVersion = X_PROTOCOL;
    connSetupPrefix.minorVersion = X_PROTOCOL_REVISION;
}

RejectClient(pClient, reason, swapped)
    ClientPtr	pClient;
    char 	*reason;
    int 	swapped;
{
    xConnSetupPrefix prefix;

    if(reason) {
	prefix.success = xFalse;
	prefix.lengthReason = strlen(reason);
	prefix.length = ((int)prefix.lengthReason + 3) >> 2;
	prefix.majorVersion = X_PROTOCOL;
	prefix.minorVersion = X_PROTOCOL_REVISION;
	if(swapped) {
	    int	n;

	    swaps(&prefix.majorVersion, n);
	    swaps(&prefix.minorVersion, n);
	    swaps(&prefix.length, n);
	}

	WriteToClient(pClient, sizeof(xConnSetupPrefix),
			 (unsigned char *)&prefix);
	WriteToClient(pClient, (int)prefix.lengthReason, 
			(unsigned char *)reason);
    }
}




int
AddHost (client, family, length, pAddr)
    ClientPtr           client;
    int                 family;
    int                 length;        /* of bytes in pAddr */
    pointer             pAddr;
{
    struct object obj;
    char *hostname;
    char inetaddr[120];    /* < MAXNETNAMELEN + 1 */
    struct object * ClassAuthorization, *NeWSPackage;
    struct object * HostRegistry;
#ifdef SUN_SECURE_RPC
    struct object * NetRegistry;
#endif
    struct object   true_obj;
    struct object familyname;
    register DICT *dict;
    extern char *get_hostname();
    unsigned char b1,b2;
    int dniaddr;

    /*
     * Only accept network address families that we understand.
     */
    switch (family) {
    case FamilyInternet:
        familyname = new_name_from_str("FamilyInternet");
        break;

#if defined(DNETCONN) || defined(DNETSVR4)
    case FamilyDECnet:
        familyname = new_name_from_str("FamilyDECnet");
        break;
#endif
 
#ifdef SUN_SECURE_RPC
    case FamilySunSecureRPC:
        familyname = new_name_from_str("FamilySunSecureRPC");
        break;
#endif
 
    default:
        client->errorValue = family;
        return BadValue;
    }
       
    /*
     * Lookup up HostRegistry in ClassAuthorization.
     */
    NeWSPackage = find_package(new_name_from_str("NeWS"), 3, 0);
    safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
    ClassAuthorization =
	FindObjectInDict(new_name_from_str("ClassAuthorization"),
	dict_of(*NeWSPackage));
    safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");
    HostRegistry =
	FindObjectInDict(new_name_from_str("HostRegistry"),
	dict_of(*ClassAuthorization));
    safe_lookup(HostRegistry, "HostRegistry", "ClassAuthorization");
    set_boolean_object(&true_obj, TRUE);
    dict = dict_of(*HostRegistry);
#ifdef SUN_SECURE_RPC
    NetRegistry =
      FindObjectInDict(new_name_from_str("NetuserRegistry"),
		       dict_of(*ClassAuthorization));
    safe_lookup(NetRegistry, "NetuserRegistry", "ClassAuthorization");
#endif SUN_SECURE_RPC

#ifdef DNETCONN
    if (family == FamilyDECnet) 
      strcpy(inetaddr, dnet_ntoa(pAddr));
    else
#endif
#ifdef DNETSVR4
    if (family == FamilyDECnet)
      sprintf(inetaddr,"%d",*(u_short *)pAddr);
    else
#endif
#ifdef SUN_SECURE_RPC
      if (family == FamilySunSecureRPC) {
	xnewscopy(inetaddr, pAddr, length);
	inetaddr[length] = '\0';
	if (FromXDM) {
	  /* Set effective and real userid of this xnews process from the 
	   * netname passed to us. 
	   */
	  uid_t currentuid=getuid();
	  int uidp, gidp, gidlenp, gidlistp,i;
	  char netname[80];
	  
	  strcpy(netname, inetaddr);
	  netname2user(netname, &uidp, &gidp, &gidlenp, &gidlistp);
	  if (uidp != currentuid) {
	    setuid(uidp);
	    setgid(gidp);
	    FromXDM=0;
	  }
	}
	dict = dict_of(*NetRegistry);
	define_object_in_dictionary(new_name_from_str("EnableSunSecureRPC?"),
				    true_obj, 
				    dict_of(*ClassAuthorization), (ENTITY *)0);
      }
    else
#endif SUN_SECURE_RPC
      strcpy(inetaddr, inet_ntoa(*(struct in_addr *)pAddr));

    define_object_in_dictionary(new_name_from_str(inetaddr), true_obj,
                                dict, (ENTITY *)0);

    return Success;
}

int
RemoveHost (client, family, length, pAddr)
    ClientPtr           client;
    int                 family;
    int                 length;        /* of bytes in pAddr */
    pointer             pAddr;
{
    struct object obj;
    char *hostname;
    char inetaddr[120];   /* < MAXNETNAMELEN + 1 */
    struct object * ClassAuthorization, *NeWSPackage;
    struct object * HostRegistry;
#ifdef SUN_SECURE_RPC
    struct object * NetRegistry;
#endif 
    struct object familyname;
    register DICT *dict;
    extern char *get_hostname();

    /*
     * Only accept netword address families that we understand.
     */
    switch (family) {
    case FamilyInternet:
        familyname = new_name_from_str("FamilyInternet");
        break;

#if defined DNETCONN || defined(DNETSVR4)
    case FamilyDECnet:
        familyname = new_name_from_str("FamilyDECnet");
        break;
#endif

#ifdef SUN_SECURE_RPC
    case FamilySunSecureRPC:
        familyname = new_name_from_str("FamilySunSecureRPC");
        break;
#endif

    default:
        client->errorValue = family;
        return BadValue;
    }
    NeWSPackage = find_package(new_name_from_str("NeWS"), 3, 0);
    safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
    ClassAuthorization =
	FindObjectInDict(new_name_from_str("ClassAuthorization"),
	dict_of(*NeWSPackage));
    safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");
    HostRegistry =
	FindObjectInDict(new_name_from_str("HostRegistry"),
	dict_of(*ClassAuthorization));
    safe_lookup(HostRegistry, "HostRegistry", "ClassAuthorization");
    dict = dict_of(*HostRegistry);
#ifdef SUN_SECURE_RPC
    NetRegistry =
      FindObjectInDict(new_name_from_str("NetuserRegistry"),
		       dict_of(*ClassAuthorization));
    safe_lookup(NetRegistry, "NetuserRegistry", "ClassAuthorization");
#endif SUN_SECURE_RPC

#ifdef DNETCONN
    if (family == FamilyDECnet)
      strcpy(inetaddr, dnet_ntoa(pAddr));
    else
#endif
#ifdef SUN_SECURE_RPC
      if (family == FamilySunSecureRPC) {
	xnewscopy(inetaddr, pAddr, length);
	inetaddr[length] = '\0';
	dict = dict_of(*NetRegistry);
      }
    else
#endif SUN_SECURE_RPC
      strcpy(inetaddr, inet_ntoa(*(struct in_addr *)pAddr));
    DeleteObjectFromDict(new_name_from_str(inetaddr),
                                  dict);

    return Success;
}






/*
 * Implementation of IgnoreClient and AttendClient in the MIT style
 */

static struct execution_environment **IgnoredClients = NULL;
static int numIgnoredClients = 0, sizeIgnoredClients = 0;


/*
 * IgnoreClient - stop processing requests from this client, until a
 * coresponding AttendClient is executed
 */
IgnoreClient(client)
    ClientPtr client;
{
    struct execution_environment *ee;

    ee = (struct execution_environment *) entity_addr(client->input_agent);

    /*
     * Don't allow this to be done to non-X11 clients
     */
    if (!ee->xcid)
	return;

    /*
     * Paranoia
     */
    if (ee->process_state == zombie_process
      || ee->process_state == dead_process)
	return;

    unhook_process(ee);
    ee->process_state = suspended_process;

    assert(numIgnoredClients <= sizeIgnoredClients);
    if (numIgnoredClients == sizeIgnoredClients) {
	if (numIgnoredClients == 0) {
	    IgnoredClients = (struct execution_environment **)
		palloc(X_server_pool, 5*sizeof(struct execution_environment *));
	    sizeIgnoredClients = 5;
	} else {
	    sizeIgnoredClients *= 2;
	    IgnoredClients = (struct execution_environment **)
		prealloc(IgnoredClients,
		    sizeIgnoredClients*sizeof(struct execution_environment *));
	}
    }
    IgnoredClients[numIgnoredClients++] = ee;
    return;
}

/*
 * AttendClient - start processing requests from this client again.
 */
AttendClient(client)
    ClientPtr client;
{
    struct execution_environment *ee;
    int i;

    ee = (struct execution_environment *) entity_addr(client->input_agent);

    for (i = 0; i < numIgnoredClients; i++) {
	if (IgnoredClients[i] == ee) {
	    for (; i < numIgnoredClients - 1; i++)
		IgnoredClients[i] = IgnoredClients[i + 1];
	    numIgnoredClients--;
	    break;
	}
    }

    if (ee->process_state == suspended_process) {
	ee->process_state = runnable_process;
	enqueue_runnable(ee, TRUE);
    }
    return;
}


int
IsIgnored(ee)
    struct execution_environment *ee;
{
    int i;

    for (i = 0; i < numIgnoredClients; i++) {
	if (IgnoredClients[i] == ee)
	    return True;
    }
    return False;
}



/*
** Called from apply_initialization() to create a client
** the server can use to allocate internal X11 resources.
*/

void
initialize_server_client ()

{
	serverClient = NewClient(X_server_pool, 0);
	InitClientResources(serverClient);
}

