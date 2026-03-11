#ifndef	_IDTAB_H
#define	_IDTAB_H

#ident "@(#)idtab.h	1.1 90/11/07 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/database.h>


class	IDTAB : public DATABASE {

    private:

	int	IdGen();
	int	counter;


    public:

	IDTAB(STRING &path) : DATABASE(path)	{ }
	~IDTAB()				{ }

	/*
	 * Open id table.
	 * Open parameters are 'flags, mode' as per the open(2) system call.
	 */
	STATUS	Open(int flags, int mode = 0);

	int	AddKey(STRING &key);
	int	LookupId(STRING &key);
};

#endif	_IDTAB_H
