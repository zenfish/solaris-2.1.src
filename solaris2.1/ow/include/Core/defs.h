/*
 * @(#)defs.h 24.2 91/06/21 SMI
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * General definitions used at all levels of the system.
 */

#ifndef	_defs_h
#define _defs_h

#include <server/server.h>
#include <NeWS/psio.h>

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

#define BACKSLASH '\\'

/*
 * Unix system call error number.
 */
extern int errno;		

/*
 * True iff PostScript should print out various tidbits about what
 * is currently going on in the system.  Used for debugging.
 */
extern int verbose;	

/*
 * 1 + highest interesting fd
 */
extern int maximum_fd;

/*
 * Incremented by vfract primitives whenever an operation overflows
 * a fract value.
 */
extern short fract_overflows;

#ifdef DEBUG

#define ASSERT_FAILED	     1
#define ASSERT_WARNINGIF     2
#define ASSERT_ERRORIF	     3
#define ASSERT_BADARG	     4

#ifdef __STDC__
#define warningif(x) \
	(void)assert_cont(ASSERT_WARNINGIF,(int)(!(x)),#x,__FILE__,__LINE__)
#define errorif(x) \
	(void)assert_abort(ASSERT_ERRORIF, (int)(!(x)),#x,__FILE__,__LINE__)
#define badarg(x) \
	(void)assert_abort(ASSERT_BADARG,  (int)(!(x)),#x,__FILE__,__LINE__)
#define assert(x) \
	(void)assert_abort(ASSERT_FAILED,     (int)(x),#x,__FILE__,__LINE__)
#else  /* __STDC__ */
#define warningif(x) \
	(void)assert_cont(ASSERT_WARNINGIF,(int)(!(x)),"x",__FILE__,__LINE__)
#define errorif(x) \
	(void)assert_abort(ASSERT_ERRORIF, (int)(!(x)),"x",__FILE__,__LINE__)
#define badarg(x) \
	(void)assert_abort(ASSERT_BADARG,  (int)(!(x)),"x",__FILE__,__LINE__)
#define assert(x) \
	(void)assert_abort(ASSERT_FAILED,     (int)(x),"x",__FILE__,__LINE__)
#endif /* __STDC__ */

#else  /* DEBUG */

#define assert(x)    (0)
#define warningif(x) (0)
#define errorif(x)   (0)
#define badarg(x)    (0)

#endif /* DEBUG */

#endif	/* #ifndef _defs_h */

