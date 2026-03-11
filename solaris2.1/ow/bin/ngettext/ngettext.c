/*
 * This file is a product of SunSoft, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * SunSoft, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

/* ---------------------------------------------------------------------------
 * This file contains a NeWS message localization daemon.
 *
 * This daemon maintains a nearly stateless connection with an object in
 * the server.  Once both have been initialized, the daemon simply waits
 * for requests from the server.
 *
 * There are three server requests:
 *
 * 	Sync		<no parameters>			<Syncronous>
 * 			This is effectively a no-op, but it allows the
 * 			server side to ensure that the server has processed
 * 			all pending requests.
 *
 * 	RequestDomain	locale  textdomain		<Asyncronous>
 * 			The client side is interested in messaging for
 * 			the given locale::textdomain combination.  If
 * 			this server can provide it, ngt_provide() should
 * 			be called to let the server know.
 *
 * 	GetText		data  locale  textdomain	<Syncronous>
 * 			Translate the data according to the given locale
 * 			and textdomain; and return the translated value.
 */


#ident "@(#)ngettext.c	1.6 92/05/06 SMI"

static const char *ident[] = {
"@(#) Copyright (c) 1991, SunSoft, Inc. All Rights Reserved.\n", 
"Sun considers its source code as an unpublished, proprietary\n",
"trade secret, and it is available only under strict license\n",
"provisions.  This copyright notice is placed here only to protect\n",
"Sun in the event the source is deemed a published work.  Dissassembly,\n",
"decompilation, or other means of reducing the object code to human\n",
"readable form is prohibited by the license agreement under which\n",
"this code is provided to the user or company in possession of this copy.\n",
"\n",
"RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the \n",
"Government is subject to restrictions as set forth in subparagraph \n",
"(c)(1)(ii) of the Rights in Technical Data and Computer Software \n",
"clause at DFARS 52.227-7013 and in similar clauses in the FAR and \n",
"NASA FAR Supplement.\n",
} ;

#include	<stdio.h>
#include	<sys/types.h>
#include	<stdlib.h>
#include	<limits.h>
#include	<string.h>
#include	<alloca.h>
#include	<malloc.h>
#include	<syslog.h>

#if !defined (PATH_MAX)
#   define PATH_MAX	_POSIX_PATH_MAX
#endif

#if 0
    /*
     * The definition of textdomain() in libintl.h is wrong in the
     * jup_alpha4 release...
     */
#   if defined(SVR4)
#	include	<libintl.h>
#   endif
#endif

#include	<locale.h>
#include	<wire/wire.h>
#include	"funcs.h"

#if !defined(SVR4)
    extern char	*gettext	(const char *msgtag) ;
    extern char	*textdomain	(const char *domainname) ;
#endif


/*
 * These should be defined in either <libintl.h> or <locale.h> !!
 * The numbers below were taken from the SunOS 4.1.1 version of <locale.h>.
 */
#if !defined (MAXMSGSTR)
#   define	MAXMSGSTR	255
#endif

#if !defined (MAXDOMAIN)
#   define	MAXDOMAIN	255
#endif

#if !defined (MAXLOCALENAME)
#   define	MAXLOCALENAME	14
#endif

#if !defined(TRUE)
#	define TRUE	(0 == 0)
#endif

#if !defined(FALSE)
#	define FALSE	(0 != 0)
#endif


/*
 * A couple of useful typedefs.
 */

typedef char	*String;
typedef String	stringArray[];

/*
 * textdomain for this program
*/

static char mytextdomain[] = "ngettext";

/*
 * Keep arrays of locale and domain names, indexed by tokens sent
 * back up from the server.
 */

static const	  localeChunk = 10;	/* How many to allocate */
static const	  domainChunk = 10;	/* How many to allocate */

static stringArray	*locales = NULL;
static stringArray	*domains = NULL;

static u_short	 maxLocale  = 0;	/* Total allocated */
static u_short	 nextLocale = 0;	/* Next available index */
static u_short	 maxDomain  = 0;	/* Total allocated */
static u_short	 nextDomain = 0;	/* Next available index */

/*
 * Keep most recent locale/domain settings to optimize out unnecessary
 * setlocale() and textdomain() calls.
 */

int   lastLocale = -1;
int   lastDomain = -1;


/*
 * The tags used to trigger callbacks from the server.
 * 
 * The only reason that these need to be global is to allow shared callbacks
 * to test them.
 */

static int		gettext_tag;
static int		requestdomain_tag;
static int              bindtextdomain_tag;
static int		sync_tag;


/* ---------------------------------------------------------------------------
 * Given a string, an array, and an index limit; return the index of the
 * string in the array.  If not found, return limit.
 * (Note: the limit element is never referenced, so it needn't be valid.)
 */

static u_short
ngt_StrSearch (const char *str, stringArray array, const int limit)
{
    int		i;
    
    
    for  ( i = 0 ;
	  (i < limit)  &&  (strcmp(str, array[i]) != 0) ;
	  i++ ) ;

    return (i) ;
}	/* ngt_StrSearch */



/* ---------------------------------------------------------------------------
 * Malloc with an error message if it doesn't work.
 */

static void *
ngt_Malloc (const size_t size, const char *msg)
{
    void	*ptr;

    ptr = malloc (size) ;
    if  (ptr == NULL)	perror (msg) ;
    return (ptr) ;
}	/* ngt_Malloc */


/* ---------------------------------------------------------------------------
 * Realloc with an error message if it doesn't work.
 * (Returns original ptr if realloc fails.)
 */

static void *
ngt_Realloc (void *ptr, const size_t size, const char *msg)
{
    void	*newPtr;

    newPtr = realloc (ptr, size) ;
    if  ((newPtr == NULL) || (newPtr == ptr)) {
	perror (msg) ;
	return (ptr) ;
    } {
	return (newPtr) ;
    }
}	/* ngt_Realloc */


/* ---------------------------------------------------------------------------
 * Callback function to handle a sync request from the server.
 * 
 * This should probably be in the wire service library...
 *
 * 	object  =>  -
 */

static void *
ngt_sync_handler (int tag, caddr_t data)
{
    ngt_return_void(wire_ReadInt());
}	/* ngt_sync_handler */


/* ---------------------------------------------------------------------------
 * Callback function to translate a string.
 *
 *	string  locale  domain  =>  string'
 */

static void *
ngt_gettext_handler(int tag, caddr_t data)
{
    int	        clientObject;
    u_long      mergedIndex;
    u_short     localeIndex;
    u_short     domainIndex;
    char	*text;
    char	*tmp;
 
    clientObject = wire_ReadInt();
    text = (char *)alloca( ps_itemlength(wire_PSinput(wire_Current())) + 1);   
    text = wire_ReadString(text);
    mergedIndex = wire_ReadInt();
    localeIndex = mergedIndex >> 16 ;
    domainIndex = mergedIndex & 0xffff ;

    if (lastLocale != localeIndex)
    {
        tmp = setlocale (LC_MESSAGES, (*locales)[localeIndex]);
        if (strcmp (tmp, (*locales)[localeIndex]) == 0)
        {
            lastLocale = localeIndex;
        } else {
	    lastLocale = -1 ;
	}
    }

    if (lastDomain != domainIndex)
    {
        tmp = textdomain((*domains)[domainIndex]);
	if (strcmp (tmp, (*domains)[domainIndex]) == 0)
	{
	    lastDomain = domainIndex;
	} else {
	    lastDomain = -1;
	}
    }
    ngt_set_string(gettext(text), clientObject);
}	/* ngt_gettext_handler */

/* ---------------------------------------------------------------------------
 * Callback function to bind a text domain.
 *
 *	path domain  => -
 */

static void *
ngt_bindtextdomain_handler (int tag, caddr_t data)
{
    int	       clientObject;
    char       *path, *domain;
 
    clientObject = wire_ReadInt();
    path = (char *)alloca(ps_itemlength(wire_PSinput(wire_Current())) + 1);   
    path =  wire_ReadString(path);
    domain = (char *)alloca(ps_itemlength(wire_PSinput(wire_Current())) + 1);
    domain = wire_ReadString(domain);
    bindtextdomain(domain,path);
/*    ngt_return_void(clientObject); */
}	/* ngt_bindtextdomain_handler */


/* ---------------------------------------------------------------------------
 * Test the existance of the given locale and domain; and if they
 * exist, tell the server side that we can provide translation for them
 */

static void
ngt_RequestDomain (const int	 clientObject,
		   const char	*localeName,
		   const char	*domainName)
{
    u_long	localeIndex;
    u_long	domainIndex;

    /*
     *	Convert the locale name into in index into the locales array.
     */

    localeIndex = ngt_StrSearch(localeName, *locales, nextLocale);

    if (localeIndex == nextLocale) {
	/*
	 *  add Locale to array.
	 */
	if  (nextLocale == maxLocale) {
	    stringArray	 *more;
	    int		 newMax = maxLocale + localeChunk ;

	    more = (stringArray *)
		ngt_Realloc (locales,
			       sizeof(String) * newMax,
			       "enlarging locales array") ;

	    if  (more != locales)	{
		maxLocale = newMax ;
		locales = more ;
	    }
	} else (void) setlocale(LC_MESSAGES, localeName) ;

	(*locales)[nextLocale] =
	    ngt_Malloc (strlen(localeName)+1, "Allocating string space");

	localeIndex = nextLocale;
	strcpy ((*locales)[nextLocale++], localeName) ;
    }

    /*
     *	Convert the domain name into an index into the domains array.
     */

    domainIndex = ngt_StrSearch(domainName, *domains, nextDomain);

    if  (domainIndex == nextDomain) {
	/*
	 * add Domain to array.
	 */
	if  (nextDomain == maxDomain) {
	    stringArray	 *more;
	    int		 newMax = maxDomain + domainChunk ;

	    more = (stringArray *)
		ngt_Realloc (domains,
			       sizeof(String) * newMax,
			       "enlarging domains array") ;

	    if  (more != domains)	{
		maxDomain = newMax ;
		domains = more ;
	    }
	}

	(*domains)[nextDomain] =
	    ngt_Malloc (strlen(domainName)+1, "Allocating string space");
        domainIndex = nextDomain;
	strcpy ((*domains)[nextDomain++], domainName) ;
    }

    ngt_provide (clientObject, localeName, domainName,
                  ((localeIndex << 16 ) | domainIndex));
}	/* ngt_RequestDomain() */


/* ---------------------------------------------------------------------------
 * Callback function used by the server to request messaging service
 * for a given locale and domain.
 *
 * TAG_RequestDomain:	locale  domain  =>  -
 */

static void *
ngt_requestdomain_handler(int tag, caddr_t data)
{
    char   *domainName;
    char   *localeName;
    int	   clientObject;

    clientObject = wire_ReadInt();

    localeName = (char *) alloca(ps_itemlength(wire_PSinput(wire_Current())) + 1);
    (void) wire_ReadString(localeName);
    
    domainName = (char *) alloca(ps_itemlength(wire_PSinput(wire_Current())) + 1);
    (void) wire_ReadString(domainName);

    (void) ngt_RequestDomain(clientObject,localeName,domainName);
}	/* ngt_setlocale_handler */


/* ---------------------------------------------------------------------------
 *	Initialize this library and create an instance of ClassGetText.
 * 	Returns token handle to GetText object.
 */

void
ngt_initialize(wire_Wire wire)
{
    int		clientObject ;
    int		scratchTag = wire_AllocateTags(1) ;
    boolean	scratchBool ;
    
#define	REGISTER_CALLBACK(tag, handler)			\
    wire_RegisterTag (tag = wire_AllocateTags(1),	\
		      (wire_Handler) handler,		\
		      NULL) ;

    /*
     * Allocate the locales and domains string caches.
     */

    maxLocale = 10;
    locales = (stringArray*) malloc (sizeof(String) * maxLocale) ;

    maxDomain = 50;
    domains = (stringArray*) malloc (sizeof(String) * maxDomain) ;
    
    /*
     * Ensure that our package has been loaded.
     */

    ngt_check_package(scratchTag, &scratchBool) ;
    if  (!scratchBool) ngt_define_package() ;
    ngt_load_package() ;

    /*
     * Allocate tags and register handlers
     */

    REGISTER_CALLBACK (gettext_tag,		ngt_gettext_handler);
    REGISTER_CALLBACK (requestdomain_tag,	ngt_requestdomain_handler);
    REGISTER_CALLBACK (bindtextdomain_tag,      ngt_bindtextdomain_handler);
    REGISTER_CALLBACK (sync_tag,		ngt_sync_handler);

    /*
     *	Create and initialize an instance of ClassGetText
     */
    ngt_new(gettext_tag,
	    requestdomain_tag,
            bindtextdomain_tag,
	    sync_tag,
	    clientObject = psio_getnexttoken(PostScript) ) ;

#undef REGISTER_CALLBACK

}	/* ngt_initialize */


/* ---------------------------------------------------------------------------
 *	The main program
 */

/* 
   redefine death so it doesn't print out the message when we
   exit openwindows
*/

void 
mydeath(wire_Wire w) {}

int
main (int argc, char **argv)
{
    wire_Wire  theWire;
    char       path[PATH_MAX];

    if  ((theWire = wire_Open(wire_Display()))  ==  wire_INVALID_WIRE)
    {
	wire_Perror("ni18n:");
	exit(1);
    }
    
    /*
     * Since we don't have a window, this is just to extract any display
     * specification and the locale for the process name and initialization
     * error messages. 
     */

    (void) wire_ParseArguments(argc, argv);

    strcpy (path, getenv("OPENWINHOME"));
    if (strlen(path) !=  0) {
        strcat (path, "/lib/locale");
        (void) bindtextdomain (mytextdomain, path);
    }

    wire_Problems(theWire, mydeath, NULL, NULL);

    textdomain (mytextdomain);
    ngt_set_processname (gettext("Message Localization Daemon "), getpid());
    ngt_initialize (theWire);
    wire_EnterNotifier();
    wire_Close(theWire);

}
