/*
 *	@(#)error.c 1.14 92/05/06 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <limits.h>
#include <locale.h>
#include <server/server.h>
#include <portable/portable.h>

#include <wire/wire.h>
#include "wire_private.h"

#if !defined(SVR4)
    extern char	*gettext	(const char *msgtag) ;
    extern char	*dgettext	(const char *textdomain, const char *msgtag) ;
    extern char	*textdomain	(const char *domainname) ;
#endif



char *
wire_ErrorString()
{
    switch (wire_Errno) {
    case  0:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "No current error!")) ;
	break ;
	
    case  1:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Unknown host")) ;
	break ;
	
    case  2:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "No server running on specified port")) ;
	break ;
	
    case  3:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Bad wire")) ;
	break ;
	
    case  4:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Connection died")) ;
	break ;
	
    case  5:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "No open wires")) ;
	break ;
	
    case  6:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Notify timed out")) ;
	break ;
	
    case  7:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Notify was interrupted")) ;
	break ;
	
    case  8:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Tag or token out of range")) ;
	break ;
	
    case  9:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Attempt to reserve already allocated tags or tokens")) ;
	break ;
	
    case 10:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "File already in use")) ;
	break ;
	
    case 11:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "No file handler")) ;
	break ;
	
    case 12:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "Connection refused")) ;
	break ;
	
    Default:
	return (dgettext (LIBWIRE_TEXTDOMAIN,
			  "wire_errno out or range!")) ;
    } 
}   /* wire_ErrorString() */

void
wire_Perror(char *s)
{
	if (s != NULL)
		(void) fprintf(stderr, "%s: ", s);
	(void) fprintf(stderr, "%s.\n", wire_ErrorString());
}
