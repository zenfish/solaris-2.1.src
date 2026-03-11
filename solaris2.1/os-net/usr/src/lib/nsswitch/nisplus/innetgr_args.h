/*
 *	innetgr_args.h
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)innetgr_args.h	1.3	92/07/14 SMI"

/* 
 * innetgr_args.h:
 *
 *	Definitions for arguments to __multi_innetgr(), used by the frontend
 *	(in libc) and by the backends.
 *
 *	Having three copies of this file is bad idea, but we'll live with
 *	it for now.
 */

typedef unsigned	__innetgr_argc;	/* 0 means wildcard */
typedef char **		__innetgr_argv;	/* Pointer to vector of char *;	   */
					/* vector and char[]s are readonly */
typedef struct {
	__innetgr_argc	argc;
	__innetgr_argv	argv;
} __innetgr_arg;

typedef struct {
	__innetgr_arg	groups;
	__innetgr_arg	hosts;
	__innetgr_arg	users;
	__innetgr_arg	domains;
	int		safety;		/* Check we're using the same struct */
} __innetgr_args;

#define	__INNETGR_SAFETY 42
