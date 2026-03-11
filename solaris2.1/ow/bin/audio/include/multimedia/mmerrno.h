/* @(#)mmerrno.h 2.18 89/08/31 Copyright 1988 Sun Microsystems	 */

#ifndef _nmw_mm_errno_h
#define _nmw_mm_errno_h

#include "c_varieties.h"

/* define multi-media file error codes */
#define EMM_UNIXERR		-1
#define EMM_NOENT		-2
#define	EMM_SETTYPE		-3
#define EMM_BADF		-4
#define EMM_INIT		-5
#define EMM_EXIST		-6
#define EMM_CORRUPT		-7
#define EMM_MVDATA		-8
#define EMM_PROPCREATE		-9
#define EMM_EXTENT		-10
#define EMM_BADVERS		-11
#define EMM_REF			-12
#define EMM_SPIPE		-13
#define EMM_CREATE		-14
#define EMM_NONAME		-15
#define EMM_BADTYPE		-16
#define EMM_BADSUBTYPE		-17
#define EMM_OPEN		-18
#define EMM_BADPROP		-19
#define EMM_INTERNAL		-20
#define EMM_BADREF		-21
#define EMM_CRPTREF		-22
#define EMM_PROPVAL		-23
#define EMM_ALIGN		-24
#define EMM_NODATA		-25
#define EMM_REFFILE		-26
#define EMM_DATAFILE		-27
#define EMM_INCONSIST		-28
#define EMM_BADEXT		-29
#define EMM_BADREQ		-30
#define EMM_BADSHDR		-31
#define EMM_EOF			-32
#define EMM_PROPCORRUPT		-33

/* define special error functions */
#ifdef __cplusplus
typedef int (*Mm_user_err_func)(int, char *);
#else
typedef int (*Mm_user_err_func)();
#endif
#define MM_ERR_FUNC_NUM		-1
#define MM_WARN_FUNC_NUM	-2
#define MM_ABORT_FUNC_NUM	-3
#define MM_ERR_FUNC		(Mm_user_err_func)(MM_ERR_FUNC_NUM)
#define MM_WARN_FUNC		(Mm_user_err_func)(MM_WARN_FUNC_NUM)
#define MM_ABORT_FUNC		(Mm_user_err_func)(MM_ABORT_FUNC_NUM)

/* Global variables */
extern char **mm_errlist;
extern int mm_nerr;

#ifndef __cplusplus
EXTERN_FUNCTION( void	perror, (char *s));
#endif
/* mm_fperror requires FILE */
#include <stdio.h>
/* XXX - shouldn't need to conditionally include this, but varargs.h
 * doesn't have header guards!
 */
#ifndef va_start
#include <varargs.h>
#endif
/* mm_perror(int errno, char *format, . . .) */
EXTERN_FUNCTION( void	mm_perror, (va_tdcl(int)));
/* mm_fperror(FILE *fp, int errno, char *format, . . .) */
EXTERN_FUNCTION( void	mm_fperror, (va_tdcl(FILE *)));
EXTERN_FUNCTION( char	*mm_geterrstring, (int errno));
/* _mm_call_errfunc(Mm_user_err_func, int errno, char *format, . . .) */
EXTERN_FUNCTION( int	_mm_call_errfunc, (va_tdcl(Mm_user_err_func)));

#endif /* ! _nmw_mm_errno_h */
