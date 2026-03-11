/* @(#)nms_errno.h 1.1 91/06/13  Copyright 1988 Sun Microsystems       */

#ifndef _nms_errno_h
#define _nms_errno_h

/*
 * %M
 *
 * Description:
 *
 * This module holds the libnms error codes and associated macros.
 */
#include "../include/nms_c_varieties.h"

/* define multi-media file error codes */
#define ENMS_SUCCESS		0
#define ENMS_UNIXERR		-1
#define ENMS_TIMEOUT		-2
#define ENMS_DIALTONE		-3
#define ENMS_ERRTONE		-4
#define ENMS_BUSYTONE		-5
#define ENMS_CPTIMEOUT		-6
#define ENMS_HANGUP		-7
#define ENMS_CPEXIT		-8
#define ENMS_NOANSWER		-9
#define ENMS_CBKERR		-10
#define ENMS_INSERR		-11
#define ENMS_PRMERR		-12
#define	ENMS_BKOERR		-13
#define	ENMS_BSWERR		-14
#define	ENMS_FOVERR		-15
#define	ENMS_BRQERR		-16
#define	ENMS_EQOERR		-17
#define	ENMS_CQOERR		-18
#define	ENMS_READTO		-19
#define ENMS_CLOSED		-20
#define	ENMS_QFULL		-21
#define	ENMS_BXERR		-22
#define	ENMS_TIMERR		-23
#define	ENMS_LEVERR		-24
#define	ENMS_DLPRERR		-25
#define	ENMS_CPPRMERR		-26
#define ENMS_DLTIMERR		-27
#define	ENMS_DLFRMOV		-28
#define	ENMS_DLCMDERR		-29
#define	ENMS_DLLVLERR		-30
#define	ENMS_RECNOFRMS		-31
#define	ENMS_PLYNOFRMS		-32
#define	ENMS_VTIMERR		-33
#define	ENMS_VFRMOV		-35
#define	ENMS_VCMDERR		-36
#define	ENMS_VLVLERR		-37

/*
 * The TYPERR(E) macro is used for the error number argument of 
 * nms_perror() and nms_fperror() in order to allow these to report
 * the standard UNIX error messages when these occur in the library
 * routines: e.g.
 *
 * #include "nms_errno.h"
 * extern int errno;
 *
 *	if ((err = foofunc(arg)) < 0)
 *		nms_perror(TYPERR(err), "Oops!");
 */
#define	TYPERR(E)	(E == ENMS_UNIXERR ? errno : E)

/* Global variables */
extern char **nms_errlist;
extern int nms_nerr;

/* nms_fperror requires FILE */
#include <stdio.h>

/* XXX - shouldn't need to conditionally include this, but varargs.h
 * doesn't have header guards!
 */
#ifndef va_start
#include <varargs.h>
#endif

/* nms_perror(int errno, char *format, . . .) */
EXTERN_FUNCTION( void	nms_perror, (va_tdcl(int)));
/* nms_fperror(FILE *fp, int errno, char *format, . . .) */
EXTERN_FUNCTION( void	nms_fperror, (va_tdcl(FILE *)));
/* nms_geterrstring( int nms_errno) */
EXTERN_FUNCTION( char	*nms_geterrstring, (int errno));
/* nms_err_evt( int evt ) */
EXTERN_FUNCTION( int nms_err_evt, (int evt));
#endif /* ! _nms_errno_h */
