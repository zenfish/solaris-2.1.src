#ifndef	_RPC_MGR_H
#define	_RPC_MGR_H

#ident "@(#)rpc_mgr.h	1.14 91/04/25 Copyright 1989, 1990, 1991 Sun Microsystems, Inc."

#include "common.h"
#include <rpc/rpc.h>
#include <X11/Xlib.h>
#include <doc/rpc_clnt.h>

// Forward class declarations
class	VIEWMGR;

class	RPC_MGR {
private:

	Display	       *display;
	Atom		viewerTypeAtom;
	Atom		viewerPortAtom;
	BOOL		initDone;
	VIEWMGR	       *viewMgr;

	STATUS		ExecuteLink(STRING & link);
	static void	HandleRequest(struct svc_req *, SVCXPRT *);

public:
	RPC_MGR(VIEWMGR *mgrArg);
	~RPC_MGR();

	STATUS		Init(ViewerType	type,
			     STRING    &name);
};

#endif	/* _RPC_MGR_H_ */
