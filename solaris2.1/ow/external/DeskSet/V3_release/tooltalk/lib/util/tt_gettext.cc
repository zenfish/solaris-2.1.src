/*
 *
 * tt_gettext.cc
 *
 * Copyright (c) 1988, 1990 by Sun Microsystems, Inc.
 *
 */

#if defined(sun) && defined(SYSV)
#	include <libintl.h>
#else
// Can't find the header files for the internationalization compatibility
// libs
#ifndef NO_I18N
extern "C" {
	char *bindtextdomain(const char *, const char *);
	char *dgettext(const char *, const char *);
}	
#endif /* NO_I18N */
#endif // sun && SYSV

#include <stdlib.h>
#include "util/tt_string.h"
#include "util/tt_gettext.h"


/*
 * This routine wraps around the code to set the domain and cal
 * dgettext, so we don't have to replicate this logic all over
 * the place.
 */
char *
_tt_gettext(const char *msgid)
{
#ifdef NO_I18N
	return (char *)msgid;
#else
	static char tt_err_domain[] = "Sun_ToolTalk";
	static int bindtextdomain_done = 0;

	if (!bindtextdomain_done) {
		char *envvar;
		_Tt_string path;

		// When running under NSE (development), find
		// the catalogs under $TOOLTALKHOME/locale.
		// When running normally, as part of Open Windows,
		// find the catalogs under $OPENWINHOME/lib/locale.
		// Otherwise try /usr/openwin/lib/locale, the standard
		// location, as a last resort.

		if(envvar = getenv("TOOLTALKHOME")) {
			path = envvar;
			path = path.cat("/locale");
		} else if (envvar = getenv("OPENWINHOME")) {
			path = envvar;
			path = path.cat("/lib/locale");
		} else {
			path = "/usr/openwin/lib/locale";
		}
		bindtextdomain(tt_err_domain, path);
		bindtextdomain_done = 1;
	}
	return dgettext(tt_err_domain,msgid);
#endif /* NO_I18N */
}	
