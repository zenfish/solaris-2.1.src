#ifndef lint
static char     sccsid[] = "@(#)confirm.c 1.1 86/06/09 Copyr 1985 Sun Micro";
#endif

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

#include	<xview/notice.h>
#include	<xview/xview.h>

#include	"snapshot.h"

/*
 * Request confirmation from the user.
 */
confirm(s)
        char *s;
{
	Event	ie;
	int	status;

	status = notice_prompt(snapshot_frame, &ie, 
			NOTICE_MESSAGE_STRINGS, s, 0,
			NOTICE_BUTTON_YES, "Continue",
			NOTICE_BUTTON_NO, "Cancel",
			0);

	switch (status) {

	case	NOTICE_YES:
				return(TRUE);
				break;

	default:
				return(FALSE);
				break;
	}
}

