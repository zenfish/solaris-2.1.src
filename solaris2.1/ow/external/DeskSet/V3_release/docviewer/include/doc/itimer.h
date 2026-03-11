#ifndef	_ITIMER_H
#define	_ITIMER_H

#ident "@(#)itimer.h	1.3 91/08/12 Copyright 1989 Sun Microsystems, Inc."


#include <doc/common.h>
#include <xview/notify.h>


class	ITIMER {

    private:

	CBDATA		timeout_cb;
	static	int	TimeOutEvent(Notify_client client_data, int which);


    public:

	ITIMER();
	~ITIMER()	{ }

	void		TimeOut(int secs, int usecs, CALLBACK, caddr_t);
	void		TimeOut(int secs, CALLBACK cb, caddr_t arg)
				{ TimeOut(secs, 0, cb, arg); }

};

#endif	_ITIMER_H
