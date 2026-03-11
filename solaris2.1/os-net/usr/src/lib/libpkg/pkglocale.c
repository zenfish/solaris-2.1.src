/*	Copyright 1991 Sun Microsystems Inc. */

#ident	"@(#)pkglocale.c	1.2	92/07/14 SMI"

#include "pkglocale.h"

#ifdef SUNOS41
char *
pkggettext(string)
	char	*string;
#else
const char *
pkggettext(const char *string)
#endif
{
#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN	"SYS_TEST"
#endif
	return( dgettext(TEXT_DOMAIN, string));
}
