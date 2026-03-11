#pragma ident "@(#)sls_msg.c	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <stdio.h>
#ifdef SYSV
	#include <sys/systeminfo.h>
#endif
#include "npmess.h"
#include "nplicense.h"

char *
sls_message(char *product, char *unique_id)
{
	char	host[32];
	char	*strchr();
	static char buf[1024];

#ifdef SYSV
	sysinfo(SI_HOSTNAME, host, sizeof(host));
#else
	gethostname(host, sizeof(host));
#endif
	buf[0] = '\0';
	switch(sls_errno) {
	case SLS_PASSWORD_OK:
		/* do nothing */
		break;
	case SLS_CAN_NOT_OPEN_PASSWORD_FILE:
		/* sprintf(buf, "There is no '%s' file on machine '%s'.\n", */
		sprintf(buf, getmessage(LICENCE_NOFILE),
       "license", host);
		break;
	case SLS_PASSWORD_CORRUPTED:
		/* sprintf(buf, "The password for %s on machine '%s' (%s) is invalid.\n", */
		sprintf(buf, getmessage(LICENCE_PASSWD_MACHINE),
			product, host, unique_id, getmessage(LICENCE_INVALID));
		break;
	case SLS_PASSWORD_EXPIRED:
		sprintf(buf, "The password for %s on machine '%s' (%s) has expired.\n",
				product, host, unique_id);
		break;
	case SLS_PASSWORD_NOT_FOUND:
		/* sprintf(buf, "There is no password for %s on machine '%s' (%s).\n", */
		sprintf(buf, getmessage(LICENCE_NO_PASSWD),
				product, host, unique_id);
		break;

	case SLS_VERSION_NOT_SUPPORTED:
		/* sprintf(buf, "Panic:  an unsupported software license support version was specified by %s.\n", */
		sprintf(buf, getmessage(LICENCE_PANIC),
			product);
		/* sprintf(strchr(buf, '\0'), "Please report to Sun support.\n"); */
		sprintf(strchr(buf, '\0'), getmessage(LICENCE_REPORT));
		break;
	default:
		/* sprintf(buf, "Unexpected software license support error %d for %s/%s.\n", */
		sprintf(buf, getmessage(LICENCE_ERROR),
					sls_errno, product, unique_id);
		/* sprintf(strchr(buf, '\0'), "Please report to Sun support.\n"); */
		sprintf(strchr(buf, '\0'), getmessage(LICENCE_REPORT));
		break;
	}
	return(buf);
}
