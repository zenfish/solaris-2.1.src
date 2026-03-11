/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ATOOL_I18N_H
#define	_MULTIMEDIA_ATOOL_I18N_H

#ident	"@(#)atool_i18n.h	1.6	91/07/18 SMI"

#include <c_varieties.h>

/* in case it ain't defined yet ... */
EXTERN_FUNCTION( char *dgettext, (char*, char*) );

#ifndef  OWV2
#define DGET(atool_labels, str)           (char *) dgettext(atool_labels, str) 
#else /* !OWV2 */
#define DGET(atool_labels, str)           str 
#endif /* !OWV2 */

/* shortcut */
#define MGET(str)			DGET("atool_labels", str)

#endif /* !_MULTIMEDIA_ATOOL_I18N_H */
