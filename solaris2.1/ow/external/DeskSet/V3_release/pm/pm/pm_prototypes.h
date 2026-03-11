/* @(#)pm_prototypes.h	1.3 17 Apr 1991 */

/* Define macros for declaring function prototypes. */

#ifndef _pm_prototypes_h
#define _pm_prototypes_h

#if defined(__STDC__)
#	define _PM_CONST const
#	define _PM_EXTERN(type,name,list) extern type name list
#elif defined(__cplusplus)
#	define _PM_CONST const
#	define _PM_EXTERN(type,name,list) extern "C" { type name list; }
#else
#	define _PM_CONST
#	define _PM_EXTERN(type,name,list) extern type name()
#endif

#endif /* _pm_prototypes_h */
