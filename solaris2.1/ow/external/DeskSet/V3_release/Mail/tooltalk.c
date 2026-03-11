#ifdef lint
#ifdef sccs
static char sccsid[]="@(#)tooltalk.c	1.4 6/20/91 Copyright 1987-1991 Sun Microsystems, Inc.";
#endif   
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#ifdef	TOOLTALK_LOCK

/*
 * This file contains 4 extern functions to handle mail-tool-talk-message:
 *	ds_tt_init ()
 *	ds_tt_done ()
 *	ds_tt_oper ()
 *	ds_tt_lock ()
 */

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <sys/sockio.h>
#include "desktop/tt_c.h"
#include "tooltalk.h"

#ifndef	SUN_DESKSET
#define	SUN_DESKSET		"Sun_DeskSet_"
#endif	SUN_DESKSET

struct lock_obj {
	char		*l_path;
	int		l_count;
	Tt_pattern	l_pattern;
	struct lock_obj *l_next;
};

typedef	struct tt_ops {
	struct tt_ops	*tt_next;
	char		*tt_op;
	Handler_status	(*tt_func)();
} Op_tt;

static Op_tt	*DSttops;
static char	*DStt_sessid;
static int	DStt_fd;
static int	DSwidth;
static int	DSstackmark;

#ifndef	DEBUG
#define	CP(fmt)
#define	DP(fmt)
#else
#define	CP(fmt)			chkrc fmt
#define	DP(fmt)			pprintf fmt
#define	ERR_LAST_STRING		{ -1, NULL }
#define	ERR_STRING(x)		{ (int) x, "x" }

typedef	struct
{	int	ecode;
	char	*estring;
} TT_String;

TT_String TT_State[] = {
	ERR_STRING(TT_CREATED),
	ERR_STRING(TT_SENT),
	ERR_STRING(TT_HANDLED),
	ERR_STRING(TT_FAILED),
	ERR_STRING(TT_QUEUED),
	ERR_STRING(TT_STARTED),
	ERR_STRING(TT_REJECTED),
	ERR_LAST_STRING,
};

TT_String TT_Status[] = {
        ERR_STRING(TT_OK),
        ERR_STRING(TT_WRN_NOTFOUND),
	ERR_STRING(TT_WRN_STALE_OBJID),
        ERR_STRING(TT_WRN_STOPPED),
	ERR_STRING(TT_WRN_SAME_OBJID),
	ERR_STRING(TT_WRN_START_MESSAGE),
	ERR_STRING(TT_WRN_APPFIRST),
	ERR_STRING(TT_WRN_LAST),
        ERR_STRING(TT_ERR_CLASS),
        ERR_STRING(TT_ERR_DBAVAIL),
        ERR_STRING(TT_ERR_DBEXIST),
	ERR_STRING(TT_ERR_FILE),
	ERR_STRING(TT_ERR_INVALID),
        ERR_STRING(TT_ERR_LTYPE),
        ERR_STRING(TT_ERR_MODE),
	ERR_STRING(TT_ERR_AVAIL1),
        ERR_STRING(TT_ERR_NOMP),
        ERR_STRING(TT_ERR_NOTHANDLER),
        ERR_STRING(TT_ERR_NUM),
        ERR_STRING(TT_ERR_OBJID),
        ERR_STRING(TT_ERR_OP),
        ERR_STRING(TT_ERR_OTYPE),
        ERR_STRING(TT_ERR_ADDRESS),
        ERR_STRING(TT_ERR_PATH),
        ERR_STRING(TT_ERR_POINTER),
        ERR_STRING(TT_ERR_PROCID),
        ERR_STRING(TT_ERR_PROPLEN),
        ERR_STRING(TT_ERR_PROPNAME),
        ERR_STRING(TT_ERR_PTYPE),
        ERR_STRING(TT_ERR_DISPOSITION),
        ERR_STRING(TT_ERR_SCOPE),
        ERR_STRING(TT_ERR_SESSION),
        ERR_STRING(TT_ERR_VTYPE),
	ERR_STRING(TT_ERR_NO_VALUE),
	ERR_STRING(TT_ERR_BAD_PROPNAME),
	ERR_STRING(TT_ERR_BAD_INDEX),
	ERR_STRING(TT_ERR_INTERNAL),
	ERR_STRING(TT_ERR_READONLY),
	ERR_STRING(TT_ERR_NO_MATCH),
	ERR_STRING(TT_ERR_UNIMP),
	ERR_STRING(TT_ERR_APPFIRST),
	ERR_STRING(TT_ERR_LAST),
        ERR_STRING(TT_STATUS_LAST),
	ERR_LAST_STRING,
};

static void
chkrc (sl, rc, fmt, a, b, c, d, e, f)
TT_String *sl;
Tt_status rc;
char *fmt;
{
	TT_String *p_stat;

	printf ("%d: ", getpid());
	for (p_stat = sl; p_stat->estring != NULL; p_stat++)
	{
		if (p_stat->ecode == rc)
		{
			printf ("%s: ", p_stat->estring);
			printf (fmt, a, b, c, d, e, f);
			return;
		}
	}
	DP(("Unknown value: %d\n", rc));
}

static
pprintf (fmt, p1, p2, p3, p4)
char *fmt;
{
	printf ("%d: ", getpid());
	printf (fmt, p1, p2, p3, p4);
}
#endif	DEBUG

/* built-in handler to test if file is being in used */
static Handler_status
handle_tt_tlock (msg)
Tt_message msg;
{
	return (HS_REPLY);
}

static Handler_status
ds_handle_tt_op (msg)
Tt_message msg;
{
	register char	*op;
	register Op_tt	*ops;

	op = tt_message_op (msg);
	if (op == NULL)
		return (HS_REJECT);

	for (ops = DSttops; ops != NULL; ops = ops->tt_next)
	{
		if (strcmp (op, ops->tt_op) == 0)
		{
			if (ops->tt_func != NULL)
				return ((*ops->tt_func) (msg));
			else
				return (HS_REJECT);
		}
	}

	return (HS_REJECT);
}

static Tt_status
dispatch_message (msg)
Tt_message msg;
{
	Tt_status ttrc;

	switch (ds_handle_tt_op (msg))
	{
	case HS_REJECT:
		ttrc = tt_message_reject (msg);
		break;
	case HS_REPLY:
		ttrc = tt_message_reply (msg);
		break;
	case HS_FAIL:
		ttrc = tt_message_fail (msg);
		break;
	case HS_NO_REPLY:
	default:
		ttrc = TT_OK;
		break;
	}

	tt_message_destroy (msg);
	return (ttrc);
}

static void
ds_message_receive (signo)
int signo;
{
	void	(*handler)();
	fd_set	rdmask;
	Tt_message msg;


	handler = signal (SIGIO, SIG_IGN);

	FD_ZERO (&rdmask);
	FD_SET (0, &rdmask);
	FD_SET (DStt_fd, &rdmask);
	if (select (DSwidth, &rdmask, NULL, NULL, NULL) > 0)
	{
		if (FD_ISSET (DStt_fd, &rdmask))
		{
			msg = tt_message_receive();
			if (msg != NULL)
				dispatch_message (msg);
		}
	}

	/* For some unknown reason, you have to turn on async I/O everytime.
	 * ZZZ: I am not sure if it is a bug in async I/O!
	 */
	ds_tt_asynio (ds_message_receive);
	sigsetmask (0);
}

/*
 * This function is copied from libdeskset because ds_tooltalk.c depends
 * on XView.
 */
static int
ds_tooltalk_init (appname)
char *appname; 
{
	char		*tt_procid;
	char		*tt_appname;
	char		*tt_ptype;
	Tt_status	 tt_status;
	int		 i = 0;
	Tt_message	 in_msg;

	DSstackmark = tt_mark();
	tt_procid = tt_open();
 
	if ((tt_status = tt_ptr_error (tt_procid)) != TT_OK) 
		return ( tt_status );

	/* get tooltalk session */

	DStt_sessid = tt_default_session();
        
	/* join session */

	/*
	 * if ((tt_status = tt_session_join(DStt_sessid)) != TT_OK) 
	 *	return (tt_status);
	 */

	/* establish fd to wait on for messages */

	DStt_fd = tt_fd();

	/*
	 * Append our name to the front of it.. 
	 */

	/*
	 * If the appname is NULL, then this application does not want to
	 * be a handler.  So, in this case, just initialize, but do not
	 * declare ptype and return.
	 */
 
	if (appname == (char *) NULL)
		return (0);

	tt_ptype = (char *) malloc(strlen (SUN_DESKSET) + strlen (appname) + 1);

	sprintf (tt_ptype,"%s%s", SUN_DESKSET, appname);
		
	/* set ptype of this application for incoming messages */

	if ((tt_status = tt_ptype_declare (tt_ptype)) != TT_OK) 
		return (tt_status);

	/*
	 * Return 0 - everything went OK
	 */

	return (0);
}

ds_tt_oper (op, func)
char *op;
int (*func)();
{
	Op_tt *ops;

	ops = (Op_tt *) malloc (sizeof(Op_tt));
	ops->tt_op = op;
	ops->tt_func = func;
	ops->tt_next = DSttops;
	DSttops = ops;
	return (0);
}


ds_tt_init (app_string)
char *app_string;
{
	/* get number of file descriptors */
	DSwidth = ulimit(4, 0);

	if (ds_tooltalk_init (app_string) != 0)
	{
		fprintf (stderr, "Could not initialize Tool Talk\n");
		return (-1);
	}

	/* built-in handler */
	ds_tt_oper (DS_REQ_TLOCK, handle_tt_tlock);

	return (ds_tt_asynio (ds_message_receive));
}

static
ds_tt_asynio (handler)
void (*handler)();
{
	int	pgrp;

	/* Need async I/O to handle tool-talk message */
	signal (SIGIO, handler);

	if (fcntl (DStt_fd, F_SETFL, FASYNC) != 0)
	{
		perror ("fcntl");
		return (-1);
	}

	pgrp = getpgrp (0);
	ioctl (DStt_fd, SIOCSPGRP, &pgrp);
	
	return (0);
}


ds_tt_done ()
{
	signal (SIGIO, SIG_IGN);
	tt_session_quit (DStt_sessid);
	tt_release (DSstackmark);
	tt_close ();
}

static Tt_message
msg_create (op, file, class)
char *op;
char *file;
Tt_class class;
{
	Tt_message msg;

	msg = tt_message_create();
	tt_message_class_set (msg, class);
	tt_message_address_set (msg, TT_PROCEDURE);
	tt_message_disposition_set (msg, TT_DISCARD);
	tt_message_op_set (msg, op);
	tt_message_scope_set (msg, TT_FILE);
	tt_message_file_set (msg, file);
	return (msg);
}


static struct lock_obj *
lock_add (head, path)
struct lock_obj **head;
char *path;
{
	struct lock_obj *lo;
	struct lock_obj *p_prev;
	struct lock_obj *p_head = *head;
	Tt_status ttrc;
	Tt_pattern pattern;

	p_prev = NULL;
	while (p_head != NULL)
	{
		if (strcmp (p_head->l_path, path) == 0)
		{
			p_head->l_count++;
			return (p_head);
		}
		p_prev = p_head;
		p_head = p_head->l_next;
	}

	pattern = tt_pattern_create();
	ttrc = tt_pattern_category_set (pattern, TT_HANDLE);
	ttrc = tt_pattern_scope_add (pattern, TT_FILE);
	ttrc = tt_pattern_file_add (pattern, path);
	ttrc = tt_pattern_register (pattern);
	if (ttrc != TT_OK)
	{
		tt_pattern_destroy (pattern);
		CP((TT_Status, ttrc, "Can't register FM_LOCK pattern\n"));
		return (NULL);
	}

	/* lock successfully, save the locking handle */
	lo = (struct lock_obj *) malloc (sizeof(struct lock_obj));
	lo->l_path = strdup (path);
	lo->l_pattern = pattern;
	lo->l_count = 1;
	lo->l_next = NULL;

	if (p_prev == NULL)
		*head = lo;
	else
		p_prev->l_next = lo;

	return (lo);
}


static void
lock_remove (head, path)
struct lock_obj **head;
char *path;
{
	struct lock_obj *p_prev;
	struct lock_obj *p_head = *head;

	p_prev = NULL;
	while (p_head != NULL)
	{
		if ((path == NULL) || (strcmp (p_head->l_path, path) == 0))
		{
			if ((--p_head->l_count <= 0) || (path == NULL))
			{
				if (p_prev == NULL)
					*head = p_head->l_next;
				else
					p_prev->l_next = p_head->l_next;

				DP(("destroy pattern %s\n", p_head->l_path));
				tt_pattern_destroy (p_head->l_pattern);
				free (p_head->l_path);
				free (p_head);
			}
			if (path != NULL)
				break;
		}
		p_prev = p_head;
		p_head = p_head->l_next;
	}
}

static struct lock_obj *
lock_find (p_head, path)
struct lock_obj *p_head;
char *path;
{
	while (p_head != NULL)
	{
		if (strcmp (p_head->l_path, path) == 0)
			return (p_head);

		p_head = p_head->l_next;
	}
	return (NULL);
}

/*
 * Current implementation uses Tool-Talk message to lock a file.  It also
 * uses Tool-Talk to notify the lock holder to give up the lock.
 *
 * FM_LOCK may return:	0 for successful completion.
 *			-1 for unrecoverable error.
 *			>0 if a process holds the lock.
 */

ds_tt_lock (path, cmd)
char *path;
int cmd;
{
	Tt_message msg;
	Tt_status ttrc;
	Tt_state state;
	Tt_pattern pattern;
	void	(*handle)();
	fd_set	rdmask;
	static struct lock_obj *lock_list;

	switch (cmd)
	{
	case FM_ULOCK:
		DP(("Unlocking %s\n", (path == NULL) ? "*" : path));
		lock_remove (&lock_list, path);
		break;

	case FM_LOCK:
		handle = signal (SIGIO, SIG_IGN);

		msg = msg_create ("tlock", path, TT_REQUEST);
		ttrc = tt_message_send (msg);
		tt_message_destroy (msg);
		if (ttrc != TT_OK)
		{
			CP((TT_Status, ttrc, "Can't send tlock msg\n"));
			signal (SIGIO, handle);
			return (-1);
		}

		DP(("waiting for reply msg of test_lock\n"));

		FD_ZERO (&rdmask);
		FD_SET (DStt_fd, &rdmask); 
		while (select (DSwidth, &rdmask, NULL, NULL, NULL) < 0)
		{
			if (errno == EINTR)
				continue;
			perror ("tt_message_receive: select");
			signal (SIGIO, handle);
			return (-1);
		}
		msg = tt_message_receive ();
		signal (SIGIO, handle);

		/* it is locked */
		state = tt_message_state (msg);
		tt_message_destroy (msg);
		if (state == TT_HANDLED)
		{
			DP(("%s is locked\n", path));
			return (1);
		}
		else if (state != TT_FAILED)
		{
			CP((TT_State, state, "test_lock reply msg state\n"));
		}
		else
		{
			/* state should be TT_FAILED, i.e. not locked */
			DP(("%s is not locked\n", path));
		}

		DP(("registering pattern\n"));
		if (lock_add (&lock_list, path) == NULL)
			return (-1);
		break;

	case FM_NOTIFY:
		msg = msg_create (DS_REQ_UNLOCK, path, TT_NOTICE);
		ttrc = tt_message_send (msg);
		tt_message_destroy (msg);
		if (ttrc != TT_OK)
		{
			CP((TT_Status, ttrc, "Can't send FM_NOTIFY message\n"));
			return (-1);
		}
		break;

	default:
		return (-1);
	}

	return (0);
}
#endif	TOOLTALK_LOCK
