/*	Copyright 1991 Sun Microsystems Inc. */

#ident	"@(#)pkglocale.h	1.2	92/07/14 SMI"

#include <locale.h>

#ifdef __STDC__
const char *pkggettext(const char *);
#else
char *pkggettext();
#endif
