#ident	"@(#)lock.c	1.3	91/10/21 SMI"

/*
 *		Copyright (C) 1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 *		RESTRICTED RIGHTS LEGEND:
 *   Use, duplication, or disclosure by the Government is subject
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of
 *   the Rights in Technical Data and Computer Software clause at
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA
 *   FAR Supplement.
 */

/*
 * This file contains code for the crash functions: mutex, sema, rwlock,
 * and lock.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/t_lock.h>
#include "crash.h"


getmutexinfo()
{
	unsigned long addr = -1;
	kmutex_t mb;
	char c;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			readbuf(addr, 0, 0, -1, &mb, sizeof (mb), "mutex");
			prmutex(&mb);
		} while (args[optind]);
	} else longjmp(syn, 0);
}


prmutex(mp)
kmutex_t *mp;
{
	unsigned int	type;
	kthread_id_t	owner;
	struct mutex_stats *stats;

	type = mp->m_generic.m_type / 32;	/* kernel internal conversion */

	switch (type) {
	case	MUTEX_ADAPTIVE:
		fprintf(fp, " waiters %x   lock %x\n",
			mp->m_adaptive.m_waiters, mp->m_adaptive.m_lock);
		owner = MUTEX_OWNER(mp);
		if (owner == MUTEX_NO_OWNER)
			owner = NULL;
		fprintf(fp, "\ttype: MUTEX_ADAPTIVE\towner %x\n", owner);
		break;
	case	MUTEX_SPIN:
		fprintf(fp, " minspl %x oldspl %x lock %x\n",
			mp->m_spin.m_minspl, mp->m_spin.m_oldspl,
			mp->m_spin.m_spinlock);
		fprintf(fp, "\ttype: MUTEX_SPIN\n");
		break;
	case	MUTEX_ADAPTIVE_STAT:
		stats = MUTEX_STATS(mp);
		if (stats == MUTEX_NO_STATS)
			stats = NULL;
		fprintf(fp, " type: MUTEX_ADAPTIVE_STAT\tstats %x\n", stats);
		break;
	case	MUTEX_SPIN_STAT:
		stats = MUTEX_STATS(mp);
		if (stats == MUTEX_NO_STATS)
			stats = NULL;
		fprintf(fp, " type: MUTEX_SPIN_STAT\tstats %x\n", stats);
		break;
	}
}


getsemainfo()
{
	unsigned long addr = -1;
	char c;
	struct _ksema sb;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			readbuf(addr, 0, 0, -1, &sb, sizeof (sb), "semaphore");
			prsema(&sb);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prsema(sp)
struct _ksema *sp;
{
	fprintf(fp, "\ttype %d   waiters %d   count %d\n",
		sp->type, sp->waiters, sp->count);
}


getrwlockinfo()
{
	unsigned long addr = -1;
	struct _krwlock rwb;
	char c;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			readbuf(addr, 0, 0, -1, &rwb, sizeof (rwb), "rwlock");
			prrwlock(&rwb);
		} while (args[optind]);
	} else longjmp(syn, 0);
}


prrwlock(rwp)
struct _krwlock *rwp;
{
	fprintf(fp, "\ttype %d   waiters %d  owner %8x\n",
		rwp->type,
		rwp->waiters,
		rwp->owner);
	fprintf(fp, "\twritewanted %d   holdcnt %d\n",
		rwp->un.rw.writewanted,
		rwp->un.rw.holdcnt);
}


getlock()
{
	unsigned long addr = -1;
	struct lockinfo lck;
	char c;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			readbuf(addr, 0, 0, -1, &lck, sizeof (lck), "lockinfo");
			prlock(&lck);
		} while (args[optind]);
	} else longjmp(syn, 0);
}


prlock(lckp)
struct lockinfo *lckp;
{
	fprintf(fp, "LOCKINFO:\towner %x   pc %x   sp %x\n",
		lckp->owner,
		lckp->pc,
		lckp->sp);
	fprintf(fp, "\tid %d   type %d   hashbucket %d   next %x\n",
		lckp->id,
		lckp->type,
		lckp->hashbucket,
		lckp->next);
}
