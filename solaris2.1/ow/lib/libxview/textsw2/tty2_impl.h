#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_impl.h 1.6 90/10/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	tty_int.h    -- internal declarations for the ttysw are herein.
 *
 *	(currently most all the stuff is in tty_ext.h for convenience).
 *
 *	Jim Becker	-- 11/20/89 	Sun Microsystems, Inc.
 */

#ifndef xview_tty_int_DEFINED
#define xview_tty_int_DEFINED

#include <xview_private/tty2_ext.h>
#include <xview_private/txt2_ctype.h>

/*	default sizes for the pty read/write buffers	*/
#define	DEF_PTY_W_BUFS	4
#define	DEF_PTY_R_BUFS	4
#define	DEF_PTY_W_SIZE	32
#define	DEF_PTY_R_SIZE	2048
#define	DEF_EXEC_CMD	"/bin/csh"

/*	errors are currently defined here		*/
#define	TTY_FIRST_ERROR		3000
#define	TTY_ERR_NO_MEMORY	(TTY_FIRST_ERROR+  1)
#define	TTY_ERR_NO_SLOTS	(TTY_FIRST_ERROR+  2)
#define	TTY_ERR_CANT_FORK	(TTY_FIRST_ERROR+  3)
#define	TTY_ERR_NO_FREE_BUF	(TTY_FIRST_ERROR+  4)
#define	TTY_ERR_PTY_READ	(TTY_FIRST_ERROR+  5)
#define	TTY_ERR_PTY_WRITE	(TTY_FIRST_ERROR+  6)
#define	TTY_ERR_PTY_EOF		(TTY_FIRST_ERROR+  7)

/*	errors that are understood by the slave process	*/
#define	TTY_ERR_IOCTL 		(TTY_FIRST_ERROR+100)
#define	TTY_ERR_BAD_MODE	(TTY_FIRST_ERROR+101)
#define	TTY_ERR_GET_PASSWD	(TTY_FIRST_ERROR+102)
#define	TTY_ERR_OPEN_CONTROL	(TTY_FIRST_ERROR+103)
#define	TTY_ERR_EXECVE		(TTY_FIRST_ERROR+104)
#define	TTY_ERR_OPEN_TTY	(TTY_FIRST_ERROR+105)
#define	TTY_ERR_DUP1		(TTY_FIRST_ERROR+106)
#define	TTY_ERR_DUP2		(TTY_FIRST_ERROR+107)

#endif xview_tty_int_DEFINED






