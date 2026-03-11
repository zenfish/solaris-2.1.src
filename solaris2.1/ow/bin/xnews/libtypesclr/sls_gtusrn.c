#pragma ident "@(#)sls_gtusrn.c	1.2 92/07/16 LIBTYPESCLR SMI"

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


#include <stdio.h>		/* for NULL */
#include <pwd.h>		/* for get_user_name */
#include <string.h>
#include <unistd.h>

char	*
sls_get_user_name(void)
{
	/* login names are 8 characters long */
	static	char	buf[10];
	struct	passwd	*passwd;
	
        passwd = getpwuid(geteuid());
        if(passwd == NULL) {
        	return((char *) NULL);
        }
        strcpy(buf, passwd->pw_name);
        return(buf);
}
