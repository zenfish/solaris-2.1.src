#ifndef _COLL_LIST_H
#define _COLL_LIST_H

#ident "@(#)coll_list.h	1.2 19 Mar 1991 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "xview.h"

class COLL_LIST {

    private:

	CBDATA		load_cb;	// handler register for 'Load' event

	Frame		frame;
	Panel		panel;

	NOTIFY		*notify;
	Xv_opaque	load_button;
	Xv_opaque	c_list;
	COLLECTIONS	*my_collections;
	BOOL		is_inited;

	friend int	CollLoad (Panel_item, Event *);

    public:

	COLL_LIST();
	~COLL_LIST();

	STATUS	Init(Xv_opaque);
	BOOL	IsInited()			{ return(is_inited); }
	void	SetCollList(COLLECTIONS *, STRING	&);
	void	Show();

	void	RegisterEventProc(CALLBACK proc, caddr_t arg)
			{ load_cb.proc = proc; load_cb.arg = arg; }
};

#endif _COLL_LIST_H
