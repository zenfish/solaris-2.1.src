#ident "@(#)viewmgr.cc	1.89 25 Aug 1992 Copyright 1989, 1990, 1991 Sun Microsystems, Inc."

//XXX DO NOT INCLUDE ANY OF THE FILES IN doc BELOW ANY FILES IN xview
#include "common.h"
#include <xview/xview.h>
#include <xview/defaults.h>
#include "viewer.h"
#include "psviewer.h"
#include "viewmgr.h"

#ifdef OW_I18N
#include <sys/stat.h>

#define JFP_HELPPATH1		"$OPENWINHOME/lib/locale/"
#define JFP_HELPPATH2		"/help"

char	jfp_helppath[MAXPATHLEN];
#endif

extern "C" {
	extern  void    ds_expand_pathname(char *, char *);
};

#define	DEFAULT_IVPATH		":/vol/answerbook"

VIEWMGR::VIEWMGR(ViewerType	viewerTypeArg)
{
	STRING	helppath;

#ifdef OW_I18N
	struct	stat	statbuf;
	char	*jfp_displang;
#endif

	// Initialize some object data
	inEventLoop	= BOOL_FALSE;
	rpcMgr		= NULL;
	viewer		= NULL;
	viewerType	= viewerTypeArg;

	DbgFunc("VIEWMGR::VIEWMGR: entered" << endl);
	DbgLow("VIEWMGR::VIEWMGR: creating path object" << endl);

#ifdef OW_I18N
	jfp_displang = defaults_get_string("displayLang", "displayLang", "C");

	ds_expand_pathname(JFP_HELPPATH1, jfp_helppath);
	strcat(jfp_helppath, jfp_displang);
	strcat(jfp_helppath, JFP_HELPPATH2);

	if (viewerType == HELPVIEWER) {
	    if (stat(jfp_helppath, &statbuf) < 0) {
		DbgMed("VIEWMGR::VIEWMGR: "
		    << "no data in " << jfp_helppath
		    << " ... using HELPPATH\n");
		if ((helppath = getenv("HELPPATH")) != NULL_STRING) {
		    DbgMed("VIEWMGR::VIEWMGR: "
			<< "no HELPPATH ... using default"
			<< endl);
		    dvPath += helppath;
		}
	    } else {
		dvPath = jfp_helppath;
	    }
	}
#else
	if (viewerType == HELPVIEWER) {
		char localePath[MAXPATHLEN];
		char *lang	= (char *) xv_get(xv_default_server,
						  XV_LC_DISPLAY_LANG);

		// Get the locale directory associated with this
		// display language and prepend to helppath
		//
		ds_expand_pathname("$OPENWINHOME/lib/locale/", localePath);
		dvPath = localePath;
		dvPath += lang;
		dvPath += "/help:";

		if ((helppath = getenv("HELPPATH")) != NULL_STRING) {
			DbgMed("VIEWMGR::VIEWMGR: "
			       << "no HELPPATH ... using default"
			       << endl);
			dvPath += helppath;
		}
	}
#endif
	else {
		if ((dvPath = getenv("DVPATH")) == NULL_STRING) {
			DbgMed("VIEWMGR::VIEWMGR: "
			       << "no DVPATH ... using default"
			       << endl);
			dvPath = DEFAULT_IVPATH;
		}
	}

	DbgLow("VIEWMGR::VIEWMGR: creating RPC_MGR" << endl);
	if ((rpcMgr = new RPC_MGR(this))  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	}

	DbgLow("VIEWMGR::VIEWMGR: initializing RPC_MGR" << endl);
	if (rpcMgr->Init(viewerType, NULL_STRING) != STATUS_OK) {
		console.Message(gettext("can't initialize RPC"));
		exit(1);
	}

	DbgLow("VIEWMGR::VIEWMGR: creating ps viewer" << endl);
	if ((viewer = new PSVIEWER(viewerType, this))  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	}
}

void
VIEWMGR::Exit()
{
	assert(viewer != NULL);
	DbgLow("VIEWMGR::Exit" << endl);

	viewer->Exit(BOOL_TRUE);
}

STATUS
VIEWMGR::LoadDocument(STRING &docid, STRING &filename, STRING &pathlist)
{
	STRING	paths = (pathlist == NULL_STRING ? dvPath : pathlist);


	assert(viewer != NULL);
	DbgFunc("VIEWMGR::LoadDocument:"
		<< " id="	<< docid
		<< " file="	<< filename
		<< " path="	<< paths
		<< endl);

	return(viewer->LoadDocument(docid, filename, paths));
}

void
VIEWMGR::Start()
{
	assert(viewer != NULL);
	DbgFunc("VIEWMGR::Start: entered" << endl);

	inEventLoop = BOOL_TRUE;
	viewer->EnterEventLoop();
	inEventLoop = BOOL_FALSE;
}
	
VIEWMGR::~VIEWMGR()
{
	DbgLow("VIEWMGR::~VIEWMGR" << endl);

	if (rpcMgr)
		delete(rpcMgr);
	if (viewer)
		delete(viewer);
}
