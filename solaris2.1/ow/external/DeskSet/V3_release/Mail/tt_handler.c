#ifdef lint
#ifdef sccs
static char sccsid[]="@(#)tt_handler.c	1.2 6/20/91 Copyright 1987-1991 Sun Microsystems, Inc.";
#endif   
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#ifdef	TOOLTALK_LOCK

#include <stdio.h>
#include <signal.h>
#include "desktop/tt_c.h"
#include "tooltalk.h"

static Handler_status
handle_tt_close (msg)
Tt_message msg;
{
	collrub (SIGHUP);
	ds_tt_done ();
	exit (1);

	/* never reach */
	return (HS_NO_REPLY);
}

mail_tt_init (app_name)
char *app_name;
{
	int	ecode;

	if (ecode = ds_tt_init (app_name) != 0)
		return (ecode);

	/* always include this operation */
	ds_tt_oper (DS_REQ_UNLOCK, handle_tt_close);
}
#endif	TOOLTALK_LOCK
