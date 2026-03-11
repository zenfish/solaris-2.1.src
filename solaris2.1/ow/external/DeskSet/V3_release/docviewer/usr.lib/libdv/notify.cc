#ident "@(#)notify.cc	1.19 92/03/19 Copyright 1989 Sun Microsystems, Inc."


#include <stdarg.h>

/*
 * XXX - hack hack hack!
 * This is a trick to prevent cpp from including <varargs.h>.
 * The problem is that <stdarg.h> and <varargs.h>
 * have different definitions for the same varargs
 * macros.  We need the <stdargs.h> versions here,
 * but xview #includes the <varargs.h> versions.
 * So here we are.
 */
#define	_sys_varargs_h	//XXX hack, hack, hack!

#include <doc/notify.h>
#include <doc/itimer.h>
#include <xview/frame.h>
#include <xview/notice.h>
#ifdef SVR4
#include <locale.h>
#endif


NOTIFY::NOTIFY(Xv_opaque parent)
{
	DbgFunc("NOTIFY constructor\n");

	frame  = parent;
	itimer = NULL;
	busy_count = 0;

	xv_set((Frame)frame,
		FRAME_SHOW_HEADER,	TRUE,
		FRAME_SHOW_FOOTER,	TRUE,
		NULL);
}

NOTIFY::~NOTIFY()
{
	DbgFunc("NOTIFY destructor\n");
	xv_destroy_safe((Xv_opaque)frame);
	if (itimer)
		delete(itimer);
}

void
NOTIFY::Title(char *message ...)
{
	va_list	args;

	DbgFunc("NOTIFY::Title: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	xv_set((Frame)frame,
		FRAME_LABEL,	msgbuf,
		NULL);
}

void
NOTIFY::Mode(char *message ...)
{
	va_list	args;

	DbgFunc("NOTIFY::Mode: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	xv_set((Frame)frame,
		FRAME_LEFT_FOOTER, msgbuf,
		NULL);

	mode_message = msgbuf;
}

void
NOTIFY::StatusLine(char *message ...)
{
	va_list	args;

	DbgFunc("NOTIFY::StatusLine: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	xv_set((Frame)frame,
		FRAME_LEFT_FOOTER, msgbuf,
		NULL);

	/*
	 * Set a timer that will come back and replace the mode message
	 * after a few seconds.
	 */
	if (itimer == NULL  &&  (itimer = new ITIMER()) == NULL)
		return;

	itimer->TimeOut(NOTIFY_MESSAGE_TIMEOUT,
			(CALLBACK) &NOTIFY::MsgTimeOutEvent,
			(caddr_t)this);
}

void
NOTIFY::Warning(char *message ...)
{
	va_list	args;

	DbgFunc("NOTIFY::Warning: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	xv_set((Frame)frame,
		FRAME_LEFT_FOOTER, msgbuf,
		WIN_ALARM,
		NULL);

	/*
	 * Set a timer that will come back and replace the mode message
	 * after a few seconds.
	 */
	if (itimer == NULL  &&  (itimer = new ITIMER()) == NULL)
		return;

	itimer->TimeOut(NOTIFY_MESSAGE_TIMEOUT,
			(CALLBACK) &NOTIFY::MsgTimeOutEvent,
			(caddr_t)this);
}

void
NOTIFY::Alert(char *message ...)
{
	va_list	args;
	Event	event;

	DbgFunc("NOTIFY::Alert: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	notice_prompt((Frame)frame, &event,
			NOTICE_MESSAGE_STRINGS,
				msgbuf,
				NULL,
			NOTICE_BUTTON_YES,	gettext("Continue"),
			NULL,
		);
}

BOOL
NOTIFY::AlertPrompt(char *yes, char *no, char *message ...)
{
	va_list	args;
	Event	event;
	int	answer;

	DbgFunc("NOTIFY::AlertPrompt: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	answer = notice_prompt((Frame)frame, &event,
			NOTICE_MESSAGE_STRINGS,
				msgbuf,
				NULL,
			NOTICE_BUTTON_YES,	yes,
			NOTICE_BUTTON_NO,	no,
			NULL,
		);

	return(answer == NOTICE_YES ? BOOL_TRUE : BOOL_FALSE);
}

void
NOTIFY::Busy(char *message ...)
{
	va_list	args;

	DbgFunc("NOTIFY::Busy: " << message << endl);

	va_start(args, message);
	vsprintf(msgbuf, message, args);
	va_end(args);

	xv_set((Frame)frame,
		FRAME_BUSY,		TRUE,
		FRAME_LEFT_FOOTER,	msgbuf,
		NULL);

	++busy_count;
}

void
NOTIFY::Done()
{
	assert(busy_count > 0);
	DbgFunc("NOTIFY::Done\n");

	if (--busy_count > 0)
		return;

	xv_set((Frame)frame,
		FRAME_BUSY,		FALSE,
		FRAME_LEFT_FOOTER,	(char *)mode_message,
		NULL);
}

void
NOTIFY::MsgTimeOutEvent(caddr_t client_data)
{
NOTIFY	*pointer_to_this;


	DbgFunc("NOTIFY::MsgTimeOutEvent\n");

	pointer_to_this = (NOTIFY *) client_data;
	xv_set((Frame) pointer_to_this->frame,
		FRAME_LEFT_FOOTER,	(char *) pointer_to_this->mode_message,
		NULL);
}
