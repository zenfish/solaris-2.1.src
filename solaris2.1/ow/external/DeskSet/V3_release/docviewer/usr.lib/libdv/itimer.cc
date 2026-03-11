#ident "@(#)itimer.cc	1.6 91/08/26 Copyright 1989 Sun Microsystems, Inc."


#include <doc/itimer.h>
#include <xview/xview.h>




ITIMER::ITIMER()
{
	DbgFunc("ITIMER::ITIMER\n");

	timeout_cb.proc = NULL;
	timeout_cb.arg  = NULL;
}

/*
 * Setup interval timer.
 * Generates timer event after specified number of seconds,
 * and calls TimerEvent to handle the event.
 */
void
ITIMER::TimeOut(int secs, int usecs, CALLBACK callback, caddr_t arg)
{
	struct itimerval	itimer;


	DbgFunc("ITIMER::TimeOut: " << secs << "." << usecs << endl);


	/*
	 * Set timeout value.
	 */
	itimer.it_value.tv_sec  = secs;
	itimer.it_value.tv_usec = usecs;

	/*
	 * Set interval value to zero so that timer
	 * will automatically expire after its first invocation.
	 */
	itimer.it_interval.tv_sec  = 0;
	itimer.it_interval.tv_usec = 0;

	timeout_cb.proc = callback;
	timeout_cb.arg  = arg;

	(void) notify_set_itimer_func((Notify_client)this,
				      (Notify_func) &ITIMER::TimeOutEvent,
				      ITIMER_REAL, &itimer, NULL);
}

int
ITIMER::TimeOutEvent(Notify_client client_data, int /* which */)
{
ITIMER	*pointer_to_this;


	DbgFunc("ITIMER::TimeOutEvent\n");

	pointer_to_this = (ITIMER *) client_data;
	/*
	 * Call itimer event callback.
	 */
	if (pointer_to_this->timeout_cb.proc)
		(*pointer_to_this->timeout_cb.proc)
					(pointer_to_this->timeout_cb.arg);

	return((int)NOTIFY_DONE);
}
