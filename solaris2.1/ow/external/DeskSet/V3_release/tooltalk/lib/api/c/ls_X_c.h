/*
 * ls_X_c.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * LinkService 2.0 API C language headers, for functions that are specific
 * to clients interfacing with Xlib (or another X toolkit.)
 * Currently there are no such functions.
 *  Works for Sun C, ANSI C, and C++.
 */
#ifndef _ls_X_c_h
#define _ls_X_c_h

#if defined(__STDC__) 
/* ANSI C */
#	define _LS_CONST const
#	define _LS_EXTERN_FUNC(type,name,list) type name list
#elif defined(__cplusplus)
/* C++ 2.0 or later*/
#	define _LS_CONST const
#	define _LS_EXTERN_FUNC(type,name,list) extern "C" { type name list; }
#elif defined(_EXTERN_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list) extern LVAL x/**/name ()
#elif defined(_NAMES_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list)name
#elif defined(_XSCHEME_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list)type; name; list
#else
/* Sun C (K&R C, almost) */
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list) type name()
#endif

#if !defined(_EXTERN_) && !defined(_NAMES_) && !defined(_XSCHEME_)
#ifndef _XENUMS_
#include <X11/Xlib.h>

#endif /* _XENUMS_ */
#endif /* !defined(_EXTERN_) && !defined(_NAMES_) && !defined(_XSCHEME_)*/


#undef _LS_EXTERN_FUNC
#undef _LS_CONST
#endif
