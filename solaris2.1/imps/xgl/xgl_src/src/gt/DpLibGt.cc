
//      Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpLibGt.cc 1.7 92/10/23"

#include "DpLibGt.h"
#include "DpMgrGt.h"
#include "GtUtils.h"

#ifdef XGL_DBG
int traceOn = 0;
int dbgLevel = 0;
#	ifndef _SOLARIS1
extern "C" sleep(int);
#	endif // _SOLARIS1
extern "C" getpid();
static loop = 1;
#endif // XGL_DBG

class XglDrawable;

// Interface routine called after pipeline loading

XglPipeLib* xgl_create_PipeLib()
{
#ifdef XGL_DBG
    // Must initialize tracing before we use it.
    char *trace_ptr = getenv("XGL_GT_TRACE"); // 0 == no tracing
    int   trace_val = 0;	// or atoi of env. var. value
    if (trace_ptr)
	trace_val = (int)strtol(trace_ptr,(char**)NULL, 0);
    TRACE_INIT(trace_val);
#endif // XGL_DBG

    INTRACE("xgl_create_PipeLib() - XglDpLibGt");

#ifdef XGL_DBG
    if (getenv("XGL_GT_LOOP")) {
	fprintf(stderr,"Entering infinite loop:\n");
	fprintf(stderr,"debug program with pid %d\n", getpid());
	fprintf(stderr,"set loop=0\n");
	while(loop)
	    sleep (1);
    }
#endif // XGL_DBG

    XglPipeLib *p = new XglDpLibGt;

    OUTRACE("xgl_create_PipeLib() - XglDpLibGt Done");
    return p;
}

XglDpMgr* XglDpLibGt::getDpMgr(Xgl_obj_type, XglDrawable*)
{
    // I can only create one type of device, so I don't care about
    // Xgl_obj_type.

    INTRACE("XglDpLibGt::getDpMgr");
    if (!dpMgr)
        dpMgr = new XglDpMgrGt;
    OUTRACE("XglDpLibGt::getDpMgr Done");
    return dpMgr;
}

XglDpLibGt::XglDpLibGt()
{
    INTRACE("XglDpLibGt::XglDpLibGt");
    dpMgr = NULL;
    OUTRACE("XglDpLibGt::XglDpLibGt Done");
}

XglDpLibGt::~XglDpLibGt()
{
    INTRACE("XglDpLibGt::~XglDpLibGt");
    OUTRACE("XglDpLibGt::~XglDpLibGt Done");
}
