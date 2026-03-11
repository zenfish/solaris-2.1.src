/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_FLOCK_H
#define	_SYS_FLOCK_H

#pragma ident	"@(#)flock.h	1.12	92/07/14 SMI"	/* SVr4.0 11.11	*/

#ifdef	__cplusplus
extern "C" {
#endif

#define	INOFLCK		1	/* Vnode is locked when reclock() is called. */
#define	SETFLCK		2	/* Set a file lock. */
#define	SLPFLCK		4	/* Wait if blocked. */
#define	RCMDLCK		8	/* RGETLK/RSETLK/RSETLKW specified */

#define	IGN_PID		(-1)	/* ignore epid when cleaning locks */

/* file locking structure (connected to vnode) */

#define	l_end		l_len
#define	MAXEND		017777777777

/*
 * extended flock info
 */
#define	l_xxx	pad[0]
#define	l_rpid	pad[1]

typedef struct attacher {
	struct filock *my_filock;
	struct attacher *next;
	struct attacher *prev;
} attacher_t;

typedef struct filock {
	kcondvar_t cv;
	struct	flock set;	/* contains type, start, and end */
	struct	{
		int granted_flag;	/* granted flag */
		struct filock *blk;	/* for sleeping locks only */
		struct attacher *blocking_list;
		struct attacher *my_attacher;
	}	stat;
#ifdef	u3b
	int	wakesem;
#endif
	struct	filock *prev;
	struct	filock *next;
} filock_t;

/* file and record locking configuration structure */
/* record use total may overflow */
struct flckinfo {
	long reccnt;	/* number of records currently in use */
	long rectot;	/* number of records used since system boot */
};

/* structure that contains list of locks to be granted */

#define	GRANT_LOCK_FLAG		0xf	/* flag in eld.l_xxx to signify   */
					/* grant locks need to be granted */
					/* by lockmgr			  */
#define	MAX_GRANT_LOCKS		52

typedef struct grant_lock {
	struct filock *grant_lock_list[MAX_GRANT_LOCKS];
	struct grant_lock *next;
} grant_lock_t;

extern struct flckinfo	flckinfo;

#if defined(__STDC__)
int	reclock(struct vnode *, struct flock *, int, int, off_t);
#else
int	reclock();
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_FLOCK_H */
