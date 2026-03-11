#ifndef	_WINFRAME_H
#define	_WINFRAME_H

#ident "@(#)winframe.h	1.29 91/02/19 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "xview.h"


/*
 *
 */
class	WINFRAME {

    private:

	Frame		frame;		// handle to XView base frame

	BOOL		is_inited;	// has Init() been called successfully?


    public:
	
	WINFRAME();
	~WINFRAME();

	STATUS		Init();
	BOOL		IsInited()	{ return(is_inited); }

	Xv_opaque	XvHandle()	{ return((Xv_opaque)frame); }
	STATUS		EnterEventLoop();
};

#endif	_WINFRAME_H
