#ident "@(#)sls_icscm.c	1.2 91/07/06 LIBFOLIO SMI"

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  


#include <ctype.h>

sls_ic_strncmp(s1, s2, len)
	char	*s1;
	char	*s2;
	int	len;
{
	for(;*s1 && *s2 && len; s1++, s2++, len--) {
		if(*s1 == *s2)
			continue;
		if(islower(*s1) && isupper(*s2) && (toupper(*s1) == *s2))
			continue;
		if(islower(*s2) && isupper(*s1) && (toupper(*s2) == *s1))
			continue;
		break;
	}
	if(len)
		return(-1);
	else
		return(0);
}
