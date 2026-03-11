#ident "@(#)docinfo.h	1.5 91/06/05 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include <xview/xview.h>

#ifndef SVR4
#include <xview/frame.h>
#endif

#include <xview/panel.h>


class	DOCINFO {
	
    private:

	Xv_opaque	parent;
	Frame		frame;
	Panel		panel;
	BOOL		inited;
	STATUS		Init();
	

    public:

	DOCINFO(Xv_opaque);
	~DOCINFO();

	STATUS	Show(STRING &docid, int page);
};
