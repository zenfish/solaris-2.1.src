#ifndef _GEN_LINK_H
#define	_GEN_LINK_H

#ident "@(#)gen_link.h	1.16 91/04/30 Copyright 1989 Sun Microsystems, Inc."

#include "common.h"
#include <doc/dvlink.h>

/*
 * Forward class declarations.
 */
class	VIEWMGR;


class GENERIC_LINK {

    private:

	VIEWMGR	       *viewMgr;

	STRING		currDocDir;
	DVLINK		dvlink;

	/*
	 * Resolve object link to a regular document link.
	 */
	STRING		objectid;
	int		object_pgoffset;
	STRING		objectpath;

	STATUS		ResolveObjectLink();
	BOOL		is_object_link;
	BOOL		IsObjectLink()		{ return(is_object_link); }

	BOOL		is_valid;
	BOOL		IsValid()		{ return(is_valid); }

	void		GetCurrDocPath();

    public:

	GENERIC_LINK(VIEWMGR *, char *cookie);
	~GENERIC_LINK();

	STATUS		ExecuteLink();
	void		SetCookie(char *c);
};

#endif	_GEN_LINK_H
