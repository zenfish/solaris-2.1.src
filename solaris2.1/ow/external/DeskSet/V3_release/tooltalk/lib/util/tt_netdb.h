/*
 *
 * tt_netdb.h -- Prototypes missing/bad in some versions of netdb.h
 *	headers, so include this file instead of <netdb.h>
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 */

#ifndef _TT_NETDB_H
#define _TT_NETDB_H
/*
 * Temporary, 6/21/90:  C++ 2.1 alpha has non-identical definitions
 * for ruserok() in netdb.h and stdlib.h.  Following cpp hack 
 * effectively removes the def'n from netdb.h.  Once the C++
 * include files are fixed, the #define and #undef of ruserok should
 * go away.
 */
#define ruserok _Tt_unused_ruserok

/*
 * In SVR4 C++, these functions are prototyped incorrectly in netdb.h.
 * See bugs 1052664, 1051283.
 */
#if defined(SVR4)
#define gethostbyname		_Tt_unused_gethostbyname
#define gethostbyaddr		_Tt_unused_gethostbyaddr
#endif /* SVR4 */

#include <netdb.h>

#if defined(SVR4)
#undef gethostbyname
#undef gethostbyaddr

#if !defined(EXTERN_FUNCTION)
#include <c_varieties.h>
#endif /* !EXTERN_FUNCTION */

EXTERN_FUNCTION ( struct hostent *gethostbyname, (char *));
EXTERN_FUNCTION ( struct hostent *gethostbyaddr, (char *, int, int));
#endif /* SVR4 */

#undef ruserok

#endif /* _TT_NETDB_H */
