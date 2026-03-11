#pragma ident "@(#)sls_gthid.c	1.2 92/07/16 LIBTYPESCLR SMI"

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


#ifdef SYSV
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <stdio.h>
#include <stdlib.h>
#define	MAXHOSTIDLEN	SYS_NMLN
#else
#define	MAXHOSTIDLEN	33
#endif


/*******************************************************************************/

char	*
sls_get_host_id(void)
{
	static	char	buf[MAXHOSTIDLEN];
	
#ifdef SYSV
	(void)sysinfo(SI_HW_SERIAL, buf, MAXHOSTIDLEN);
#else
	(void)sprintf(buf, "%X", gethostid());
#endif
	return(buf);
}

/*******************************************************************************/
