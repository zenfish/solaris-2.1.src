#ifndef	_VIEWMGR_H_
#define	_VIEWMGR_H_

#ident "@(#)viewmgr.h	1.46 10 May 1991 Copyright 1989 Sun Microsystems, Inc."

#include "rpc_mgr.h"
#include "viewer.h"

// A few defines

#ifndef MAXPATHLEN
#define MAXPATHLEN	1024
#endif

// Struct Defintions


// Forward declarations.
class	RPC_MGR;
class	VIEWER;

class	VIEWMGR {

    private:
	STRING		dvPath;		// DV_PATH env variable string
	BOOL		inEventLoop;
	RPC_MGR	       *rpcMgr;		// Manage RPC messages
	VIEWER	       *viewer;		// Generic viewer C++ object
	ViewerType	viewerType;	// The type of viewer

	// Private Functions
    public:
	VIEWMGR(ViewerType);
	~VIEWMGR();

	void	EnterEventLoop();
	void	Exit();

	// Viewer related method
	VIEWER *GetViewer()	{ return(viewer); }

	// Document related methods
	STATUS	LoadDocument(STRING    &docid, 
			     STRING    &name,
			     STRING    &path);

	void	Start();
};

#endif	_VIEWMGR_H_
