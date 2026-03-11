#ifndef lint
static  char sccsid[] = "@(#)abi.c 1.5 91/04/11 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*	abi.c	*/

#include <stdio.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <xview/xview.h>
#include <xview/seln.h>
typedef int (*ROUTINE)();
static ROUTINE Load_proc;

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */

static Notify_value
catch_signal()			/* Catch requests to load files */
{
	char buf[2046];
	Seln_holder holder;
	Seln_request *sbuf;

	/* Fileview places filename on shelf */ 

	holder = seln_inquire(SELN_PRIMARY);
	if (holder.state == SELN_NONE)
		fprintf(stderr, "No selection\n");
	else
	{
		sbuf = seln_ask(&holder, SELN_REQ_CONTENTS_ASCII, 0, 0);
		(void)cm_strcpy(buf, sbuf->data+sizeof(Seln_attribute));
		Load_proc(buf);
	}

	return(NOTIFY_DONE);
}


extern void
fv_init(frame, fn)
	Frame frame;		/* Baseframe */
	ROUTINE fn;		/* Call back procedure */
{
	Load_proc = fn;
	notify_set_signal_func(frame, catch_signal, SIGIO, NOTIFY_SYNC);
}
