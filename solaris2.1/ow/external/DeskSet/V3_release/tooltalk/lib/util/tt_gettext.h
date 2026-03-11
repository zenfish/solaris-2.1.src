/*
 *
 * tt_gettext.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#if !defined(_TT_GETTEXT_H)
#define _TT_GETTEXT_H

/*
 * Where are these supposed to come from in Zeus?
 */
#if defined(SVR4)
#define	MAXLOCALE	8
#define	MAXLOCALENAME   14
#define	MAXDOMAIN	255
#define	MAXFMTS		32
#define	LOCALE_DIR	"/usr/share/lib/locale/"
#define	PRIVATE_LOCALE_DIR	"/etc/locale/"
#endif /* SVR4 */

extern char * _tt_gettext(const char *msgid);

#endif
