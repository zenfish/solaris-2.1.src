/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _DISP_ENV_H
#define _DISP_ENV_H

#pragma	ident	"@(#)disp_env.h	1.1	92/07/11 SMI"

/* 
 * prototype definitions for routines in disp_env.c
 */

char * get_auth_path(void);
/*
 * Use this routine to fetch the value that should be
 * passed on to the next display process.
 */

void env_init(int * argcp, char * argv[]);
/*
 * Use this routine to pass arbitrary environment values
 * from one display process to another without having
 * the "framework" do it for us.  Call this routine 
 * in main(), after setlocale() and before xv_init().  
 */

#endif	/* _DISP_ENV_H */
