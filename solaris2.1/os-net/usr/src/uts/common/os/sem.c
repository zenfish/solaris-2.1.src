/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sem.c	1.25	92/09/09 SMI" /* from S5R4 1.17 */

/*
 * Inter-Process Communication Semaphore Facility.
 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/map.h>
#include <sys/kmem.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/cpuvar.h>
#include <sys/debug.h>
#include <sys/var.h>
#include <sys/cmn_err.h>

/*
 * Protects all sem data structures.
 */
static kmutex_t sem_lock;

struct seminfo seminfo;

/*
 *	ATTENTION: All ye who enter here
 *	As an optimization, all global data items are declared in space.c
 *	When this module get unloaded, the data stays around. The data
 * 	is only allocated on first load.
 */

/*
 * The following variables seminfo_* are there so that the
 * elements of the data structure seminfo can be tuned
 * (if necessary) using the /etc/system file syntax for
 * tuning of integer data types.
 */
int seminfo_semmap = 10;	/* # of entries in semaphore map */
int seminfo_semmni = 10;	/* # of semaphore identifiers */
int seminfo_semmns = 60;	/* # of semaphores in system */
int seminfo_semmnu = 30;	/* # of undo structures in system */
int seminfo_semmsl = 25;	/* max # of semaphores per id */
int seminfo_semopm = 10;	/* max # of operations per semop call */
int seminfo_semume = 10;	/* max # of undo entries per process */
int seminfo_semusz = 96;	/* size in bytes of undo structure */
int seminfo_semvmx = 32767;	/* semaphore maximum value */
int seminfo_semaem = 16384;	/* adjust on exit max value */


/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>
#include <sys/syscall.h>

extern void seminit();
extern void semexit();
extern semsys();

static struct sysent ipcsem_sysent = {
	5,
	SETJUMP,
	semsys
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_syscallops;

static struct modlsys modlsys = {
	&mod_syscallops, "System V semaphore facility", &ipcsem_sysent
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlsys, NULL
};


_init()
{
	int retval;

	if ((retval = mod_install(&modlinkage)) != 0)
		return (retval);
	seminit();
	return (0);
}

_fini()
{
	register int retval;
	register int i;
	register struct semid_ds	*sp;

	retval = mod_remove(&modlinkage);
	if (retval == 0) {
		for (i = 0, sp = sema; i < seminfo.semmni; i++, sp++) {
			if (sp->sem_perm.mode & IPC_ALLOC) {
				if (mod_install(&modlinkage))
					cmn_err(CE_PANIC,
					    "Couldn't re-install semsys\n");
				return (EBUSY);
			}
		}
		mutex_destroy(&sem_lock);
	}
	return (retval);
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

extern struct sem_undo	*semunp;	/* ptr to head of undo chain */
extern struct sem_undo	*semfup;	/* ptr to head of free undo chain */

/*
 * Argument vectors for the various flavors of semsys().
 */

/* define macro to round up to integer size  from machdep.c in sun4c/os */
#define	INTSZ(X)	howmany((X), sizeof (int))

#define	SEMCTL	0
#define	SEMGET	1
#define	SEMOP	2

struct semsysa {
	int		opcode;
};

struct semctla {
	int		opcode;
	int		semid;
	uint		semnum;
	int		cmd;
	int		arg;
};

struct semgeta {
	int		opcode;
	key_t		key;
	int		nsems;
	int		semflg;
};

struct semopa {
	int		opcode;
	int		semid;
	struct sembuf	*sops;
	uint		nsops;
};

/*
 * semaoe - Create or update adjust on exit entry.
 */
static int
semaoe(val, id, num)
	short	val;	/* operation value to be adjusted on exit */
	int	id;	/* semid */
	ushort	num;	/* semaphore number */
{
	register struct undo		*uup;	/* ptr to entry to update */
	register struct	undo		*uup2;	/* ptr to move entry */
	register struct sem_undo	*up;	/* ptr to process undo struct */
	register struct	sem_undo	*up2;	/* ptr to undo list */
	register int			i;	/* loop control */
	register int			found;	/* matching entry found flag */

	ASSERT(MUTEX_HELD(&sem_lock));

	if (val == 0)
		return (0);
	if (val > seminfo.semaem || val < -seminfo.semaem)
		return (ERANGE);

	/*
	 * If this process doesn't yet have any undo structures,
	 * get a free one and initialize it.
	 */
	if ((up = sem_undo[curproc->p_slot]) == NULL)
		if ((up = semfup) == NULL)
			return (ENOSPC);
		else {
			semfup = up->un_np;
			up->un_np = NULL;
			sem_undo[curproc->p_slot] = up;
		}
	/*
	 * Check for an existing undo structure for this semaphore.
	 */
	for (uup = up->un_ent, found = i = 0; i < up->un_cnt; i++) {
		if (uup->un_id < id ||
		    (uup->un_id == id && uup->un_num < num)) {
			uup++;
			continue;
		}
		if (uup->un_id == id && uup->un_num == num)
			found = 1;
		break;
	}
	/*
	 * If this is a new undo structure, link it into the active undo list.
	 * Then look for the undo entry insertion point, keeping the entries
	 * sorted by id; if necessary, shuffle remaining entries up.
	 */
	if (!found) {
		if (up->un_cnt >= seminfo.semume)
			return (EINVAL);
		if (up->un_cnt == 0) {
			up->un_np = semunp;
			semunp = up;
		}
		uup2 = &up->un_ent[up->un_cnt++];
		while (uup2-- > uup)
			*(uup2 + 1) = *uup2;
		/* Insert a new undo entry, then done */
		uup->un_id = id;
		uup->un_num = num;
		uup->un_aoe = -val;
		return (0);
	}
	/*
	 * If an entry already existed for this semaphore, adjust it.
	 */
	uup->un_aoe -= val;
	if (uup->un_aoe > seminfo.semaem || uup->un_aoe < -seminfo.semaem) {
		uup->un_aoe += val;
		return (ERANGE);
	}
	/*
	 * If new adjust-on-exit value is zero, remove this undo entry
	 * from the list.  If new undo entry count is zero, remove this
	 * undo structure from the active undo list; however, retain this
	 * structure for the current process until semexit().
	 */
	if (uup->un_aoe == 0) {
		uup2 = &up->un_ent[--(up->un_cnt)];
		while (uup++ < uup2)
			*(uup - 1) = *uup;
		if (up->un_cnt == 0) {

			/* Remove process from undo list. */
			if (semunp == up)
				semunp = up->un_np;
			else {
				for (up2 = semunp; up2 != NULL;
				    up2 = up2->un_np) {
					if (up2->un_np == up) {
						up2->un_np = up->un_np;
						break;
					}
				}
			}
			up->un_np = NULL;
		}
	}
	return (0);
}

/*
 * semunrm - Undo entry remover.
 *
 * This routine is called to clear all undo entries for a set of semaphores
 * that are being removed from the system or are being reset by SETVAL or
 * SETVALS commands to semctl.
 */
static void
semunrm(id, low, high)
	int	id;	/* semid */
	ushort	low;	/* lowest semaphore being changed */
	ushort	high;	/* highest semaphore being changed */
{
	register struct sem_undo	*pp;	/* ptr to predecessor to p */
	register struct	sem_undo	*p;	/* ptr to current entry */
	register struct undo		*up;	/* ptr to undo entry */
	register int			i;	/* loop control */
	register int			j;	/* loop control */

	ASSERT(MUTEX_HELD(&sem_lock));

	pp = NULL;
	p = semunp;
	while (p != NULL) {

		/* Search through current structure for matching entries. */
		for (up = p->un_ent, i = 0; i < p->un_cnt; /* CSTYLED */) {
			if (id < up->un_id)
				break;
			if (id > up->un_id || low > up->un_num) {
				up++;
				i++;
				continue;
			}
			if (high < up->un_num)
				break;
			/* squeeze out one entry */
			for (j = i; ++j < p->un_cnt; /* CSTYLED */)
				p->un_ent[j - 1] = p->un_ent[j];
			p->un_cnt--;
		}

		/* Reset pointers for next round. */
		if (p->un_cnt == 0) {

			/* Remove from linked list. */
			if (pp == NULL) {
				semunp = p->un_np;
				p->un_np = NULL;
				p = semunp;
			} else {
				pp->un_np = p->un_np;
				p->un_np = NULL;
				p = pp->un_np;
			}
		} else {
			pp = p;
			p = p->un_np;
		}
	}
}

/*
 * semundo - Undo work done up to finding an operation that can't be done.
 */
static void
semundo(op, n, id, sp)
	register struct sembuf	*op;	/* first operation that was done ptr */
	register int		n;	/* # of operations that were done */
	register int		id;	/* semaphore id */
	register struct semid_ds *sp;	/* semaphore data structure ptr */
{
	register struct sem	*semp;	/* semaphore ptr */

	ASSERT(MUTEX_HELD(&sem_lock));

	for (op += n - 1; n--; op--) {
		if (op->sem_op == 0)
			continue;
		semp = sp->sem_base + op->sem_num;
		semp->semval -= op->sem_op;
		if (op->sem_flg & SEM_UNDO)
			(void) semaoe(-op->sem_op, id, op->sem_num);
	}
}

/*
 * semconv - Convert user supplied semid into a ptr to the associated
 * semaphore header.
 */
static int
semconv(s, spp)
	register int	s;	/* semid */
	struct semid_ds	**spp;	/* semaphore header to be returned */
{
	register struct semid_ds	*sp;	/* ptr to associated header */

	if (s < 0)
		return (EINVAL);

	ASSERT(MUTEX_HELD(&sem_lock));

	sp = &sema[s % seminfo.semmni];
	if ((sp->sem_perm.mode & IPC_ALLOC) == 0 ||
	    (s / seminfo.semmni) != sp->sem_perm.seq) {
		return (EINVAL);
	}
	*spp = sp;
	return (0);
}

/*
 * semctl - Semctl system call.
 */
static int
semctl(uap, rvp)
	register struct semctla *uap;
	rval_t *rvp;
{
	struct	semid_ds		*sp;	/* ptr to semaphore header */
	register struct sem		*p;	/* ptr to semaphore */
	register unsigned int		i;	/* loop control */
	register int			error = 0;
	caddr_t				base;
	register struct cred		*cr;

	ASSERT(MUTEX_HELD(&sem_lock));

	if (error = semconv(uap->semid, &sp)) {
		return (error);
	}
	rvp->r_val1 = 0;
	cr = CRED();
	switch (uap->cmd) {

	/* Remove semaphore set. */
	case IPC_O_RMID:
	case IPC_RMID:
		if (cr->cr_uid != sp->sem_perm.uid &&
		    cr->cr_uid != sp->sem_perm.cuid && !suser(cr)) {
			return (EPERM);
		}
		semunrm(uap->semid, 0, sp->sem_nsems);
		for (i = sp->sem_nsems, p = sp->sem_base; i--; p++) {
			p->semval = p->sempid = 0;
			if (p->semncnt) {
				cv_broadcast(&p->semncnt_cv);
				p->semncnt = 0;
			}
			if (p->semzcnt) {
				cv_broadcast(&p->semzcnt_cv);
				p->semzcnt = 0;
			}
		}
		rmfree(semmap, (long)sp->sem_nsems,
		    (ulong)(sp->sem_base-sem) + 1);
		if (uap->semid + seminfo.semmni < 0)
			sp->sem_perm.seq = 0;
		else
			sp->sem_perm.seq++;
		sp->sem_perm.mode = 0;
		return (0);

	/* Set ownership and permissions. */
	case IPC_SET:  {
		struct semid_ds id;

		if (cr->cr_uid != sp->sem_perm.uid &&
		    cr->cr_uid != sp->sem_perm.cuid && !suser(cr)) {
			return (EPERM);
		}
		if (copyin((caddr_t)uap->arg, (caddr_t)&id, sizeof (id))) {
			return (EFAULT);
		}
		if (id.sem_perm.uid < (uid_t)0 || id.sem_perm.uid > MAXUID ||
		    id.sem_perm.gid < (gid_t)0 || id.sem_perm.gid > MAXUID)
			return (EINVAL);
		sp->sem_perm.uid = id.sem_perm.uid;
		sp->sem_perm.gid = id.sem_perm.gid;
		sp->sem_perm.mode = id.sem_perm.mode & 0777 | IPC_ALLOC;
		sp->sem_ctime = hrestime.tv_sec;
		return (0);
	    }

	case IPC_O_SET: {
		struct o_semid_ds id;

		if (cr->cr_uid != sp->sem_perm.uid &&
		    cr->cr_uid != sp->sem_perm.cuid && !suser(cr))
			return (EPERM);
		if (copyin((caddr_t)uap->arg, (caddr_t)&id, sizeof (id)))
			return (EFAULT);
		if (id.sem_perm.uid > MAXUID || id.sem_perm.gid > MAXUID)
			return (EINVAL);
		sp->sem_perm.uid = id.sem_perm.uid;
		sp->sem_perm.gid = id.sem_perm.gid;
		sp->sem_perm.mode = id.sem_perm.mode & 0777 | IPC_ALLOC;
		sp->sem_ctime = hrestime.tv_sec;
		return (0);
	    }

	/* Get semaphore data structure. */
	case IPC_O_STAT: {
		struct o_semid_ds id;

		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);

		/*
		 * copy expanded semid_ds structure to an SVR3 semid_ds version.
		 * Check whether SVR4 values are too large to store into an SVR3
		 * semid_ds structure.
		 */

		if ((unsigned)sp->sem_perm.uid > USHRT_MAX ||
		    (unsigned)sp->sem_perm.gid > USHRT_MAX ||
		    (unsigned)sp->sem_perm.cuid > USHRT_MAX ||
		    (unsigned)sp->sem_perm.cgid > USHRT_MAX ||
		    (unsigned)sp->sem_perm.seq > USHRT_MAX)
			return (EOVERFLOW);

		id.sem_perm.uid = (o_uid_t) sp->sem_perm.uid;
		id.sem_perm.gid = (o_gid_t) sp->sem_perm.gid;
		id.sem_perm.cuid = (o_uid_t) sp->sem_perm.cuid;
		id.sem_perm.cgid = (o_gid_t) sp->sem_perm.cgid;
		id.sem_perm.mode = (o_mode_t) sp->sem_perm.mode;
		id.sem_perm.seq = (ushort) sp->sem_perm.seq;
		id.sem_perm.key = sp->sem_perm.key;

		id.sem_base = NULL;	/* kernel addr */
		id.sem_nsems = sp->sem_nsems;
		id.sem_otime = sp->sem_otime;
		id.sem_ctime = sp->sem_ctime;

		if (copyout((caddr_t)&id, (caddr_t)uap->arg, sizeof (id)))
			return (EFAULT);
		return (0);
	    }

	case IPC_STAT:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);

		if (copyout((caddr_t)sp, (caddr_t)uap->arg, sizeof (*sp)))
			return (EFAULT);
		return (0);

	/* Get # of processes sleeping for greater semval. */
	case GETNCNT:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);
		if (uap->semnum >= sp->sem_nsems)
			return (EINVAL);
		rvp->r_val1 = (sp->sem_base + uap->semnum)->semncnt;
		return (0);

	/* Get pid of last process to operate on semaphore. */
	case GETPID:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);
		if (uap->semnum >= sp->sem_nsems)
			return (EINVAL);
		rvp->r_val1 = (sp->sem_base + uap->semnum)->sempid;
		return (0);

	/* Get semval of one semaphore. */
	case GETVAL:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);
		if (uap->semnum >= sp->sem_nsems)
			return (EINVAL);
		rvp->r_val1 = (sp->sem_base + uap->semnum)->semval;
		return (0);

	/* Get all semvals in set. */
	case GETALL:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);
		base = (caddr_t)uap->arg;
		for (i = sp->sem_nsems, p = sp->sem_base; i--; p++) {
			if (copyout((caddr_t)&p->semval, base,
			    sizeof (p->semval)))
				return (EFAULT);
			base += sizeof (p->semval);
		}
		return (0);

	/* Get # of processes sleeping for semval to become zero. */
	case GETZCNT:
		if (error = ipcaccess(&sp->sem_perm, SEM_R, cr))
			return (error);
		if (uap->semnum >= sp->sem_nsems)
			return (EINVAL);
		rvp->r_val1 = (sp->sem_base + uap->semnum)->semzcnt;
		return (0);

	/* Set semval of one semaphore. */
	case SETVAL:
		if (error = ipcaccess(&sp->sem_perm, SEM_A, cr))
			return (error);
		if (uap->semnum >= sp->sem_nsems)
			return (EINVAL);
		if ((unsigned)uap->arg > seminfo.semvmx)
			return (ERANGE);
		p = sp->sem_base + uap->semnum;
		if ((p->semval = uap->arg) != 0) {
			if (p->semncnt) {
				p->semncnt = 0;
				cv_broadcast(&p->semncnt_cv);
			}
		} else if (p->semzcnt) {
			p->semzcnt = 0;
			cv_broadcast(&p->semzcnt_cv);
		}
		p->sempid = curproc->p_pid;
		semunrm(uap->semid, uap->semnum, uap->semnum);
		return (0);

	/* Set semvals of all semaphores in set. */
	case SETALL: {
		register unsigned short *vals;
		unsigned vsize;

		if (error = ipcaccess(&sp->sem_perm, SEM_A, cr))
			return (error);
		/* allocate space to hold all semaphore values */
		vsize = sp->sem_nsems * sizeof (short);
		vals = (unsigned short *) kmem_alloc(vsize, KM_SLEEP);
			/* XXX - correct call? */

		if (copyin((caddr_t)uap->arg, (caddr_t)vals, vsize)) {
			error = EFAULT;
			goto seterr;
		}
		for (i = 0; i < sp->sem_nsems; /* CSTYLED */)
			if (vals[i++] > (unsigned)seminfo.semvmx) {
				error = ERANGE;
				goto seterr;
			}
		semunrm(uap->semid, 0, sp->sem_nsems);
		for (i = 0, p = sp->sem_base; i < sp->sem_nsems;
		    (p++)->sempid = curproc->p_pid) {
			if ((p->semval = vals[i++]) != 0) {
				if (p->semncnt) {
					p->semncnt = 0;
					cv_broadcast(&p->semncnt_cv);
				}
			} else if (p->semzcnt) {
				p->semzcnt = 0;
				cv_broadcast(&p->semzcnt_cv);
			}
		}
seterr:
		kmem_free((caddr_t)vals, vsize);
		return (error);
	}

	default:
		return (EINVAL);
	}

	/* NOTREACHED */
}

/*
 * semexit - Called by exit() to clean up on process exit.
 */
void
semexit()
{
	register struct sem_undo	*up;	/* process undo struct ptr */
	register struct	sem_undo	*p;	/* undo struct ptr */
	struct semid_ds			*sp;	/* semid being undone ptr */
	register int			i;	/* loop control */
	register long			v;	/* adjusted value */
	register struct sem		*semp;	/* semaphore ptr */

	mutex_enter(&sem_lock);
	if ((up = sem_undo[curproc->p_slot]) == NULL) {
		mutex_exit(&sem_lock);
		return;
	}
	if (up->un_cnt == 0)
		goto cleanup;
	for (i = up->un_cnt; i--; /* CSTYLED */) {
		if (semconv(up->un_ent[i].un_id, &sp) != 0)
			continue;
		v = (long)(semp = sp->sem_base + up->un_ent[i].un_num)->semval +
		    up->un_ent[i].un_aoe;
		if (v < 0 || v > seminfo.semvmx)
			continue;
		semp->semval = (ushort) v;
		if (v == 0 && semp->semzcnt) {
			semp->semzcnt = 0;
			cv_broadcast(&semp->semzcnt_cv);
		}
		if (up->un_ent[i].un_aoe > 0 && semp->semncnt) {
			semp->semncnt = 0;
			cv_broadcast(&semp->semncnt_cv);
		}
	}
	up->un_cnt = 0;
	if (semunp == up)
		semunp = up->un_np;
	else
		for (p = semunp; p != NULL; p = p->un_np)
			if (p->un_np == up) {
				p->un_np = up->un_np;
				break;
			}
cleanup:
	up->un_np = semfup;
	semfup = up;
	sem_undo[curproc->p_slot] = NULL;
	mutex_exit(&sem_lock);
}

/*
 * semget - Semget system call.
 */
static int
semget(uap, rvp)
	register struct semgeta *uap;
	rval_t *rvp;
{
	struct semid_ds	*sp;			/* semaphore header ptr */
	register ulong	i;			/* temp */
	int		s;			/* ipcget status return */
	register int	error;

	ASSERT(MUTEX_HELD(&sem_lock));

	if (error = ipcget(uap->key, uap->semflg, (struct ipc_perm *)sema,
	    seminfo.semmni, sizeof (*sp), &s, (struct ipc_perm **)&sp))
		return (error);
	if (s) {
		/* This is a new semaphore set.  Finish initialization. */
		if (uap->nsems <= 0 || uap->nsems > seminfo.semmsl) {
			sp->sem_perm.mode = 0;
			return (EINVAL);
		}
		if ((i = rmalloc(semmap, (long)uap->nsems)) == NULL) {
			sp->sem_perm.mode = 0;
			return (ENOSPC);
		}
		/* point to first semaphore */
		sp->sem_base = sem + (i - 1);
		sp->sem_nsems = uap->nsems;
		sp->sem_ctime = hrestime.tv_sec;
		sp->sem_otime = 0;
		{
			/* init reserve area */
			int i;

			for (i = 0; i < 4; i++)
				sp->sem_perm.pad[i] = 0;
			sp->sem_pad1 = 0;
			sp->sem_pad2 = 0;
			for (i = 0; i < 4; i++)
				sp->sem_pad3[i] = 0;
		}
	} else if (uap->nsems && sp->sem_nsems < (unsigned)uap->nsems)
		return (EINVAL);

	/* sem_perm.seq incremented by semctl() when semaphore group released */
	rvp->r_val1 = sp->sem_perm.seq * seminfo.semmni + (sp - sema);
	return (0);
}

/*
 * seminit - Called by main() to initialize the semaphore map.
 */
void
seminit()
{
	register i;

	mutex_init(&sem_lock, "Sys V semaphore", MUTEX_DEFAULT, DEFAULT_WT);
	/*
	 * seminfo_* are inited in param.c to default values
	 * These values can be tuned if need be using the
	 * integer tuning capabilities in the /etc/system file.
	 */
	seminfo.semmap = seminfo_semmap;
	seminfo.semmni = seminfo_semmni;
	seminfo.semmns = seminfo_semmns;
	seminfo.semmnu = seminfo_semmnu;
	seminfo.semmsl = seminfo_semmsl;
	seminfo.semopm = seminfo_semopm;
	seminfo.semume = seminfo_semume;
	seminfo.semusz = seminfo_semusz;
	seminfo.semvmx = seminfo_semvmx;
	seminfo. semaem = seminfo_semaem;

	if (sem == NULL)
		sem = (struct sem *)
		    kmem_zalloc(seminfo.semmns * sizeof (struct sem), KM_SLEEP);
	if (sema == NULL)
		sema = (struct semid_ds *)kmem_zalloc(seminfo.semmni *
		    sizeof (struct semid_ds), KM_SLEEP);

	if (sem_undo == NULL)
		sem_undo = (struct sem_undo **)kmem_zalloc(v.v_proc *
		    sizeof (struct sem_undo *), KM_SLEEP);
	if (semu == NULL)
		semu =  (int *)
		    kmem_zalloc((INTSZ(seminfo.semusz * seminfo.semmnu) *
		    sizeof (int)), KM_SLEEP);

	/* initialize the semaphore map with semmns entries */
	if (semmap == NULL) {
		semmap = rmallocmap(seminfo.semmap);
		rmfree(semmap, (size_t)seminfo.semmns, (ulong_t)1);
	}

	/* link all free undo structures together */
	if (semfup == NULL) {
		semfup = (struct sem_undo *) semu;
		for (i = 0; i < seminfo.semmnu - 1; i++) {
			semfup->un_np =
			    (struct sem_undo *)((uint)semfup + seminfo.semusz);
			semfup = semfup->un_np;
		}
		semfup->un_np = NULL;
		semfup = (struct sem_undo *) semu;
	}
}

/*
 * semop - Semop system call.
 */
static int
semop(uap, rvp)
	register struct semopa *uap;
	rval_t *rvp;
{
	register struct sembuf		*op;	/* ptr to operation */
	register int			i;	/* loop control */
	struct semid_ds			*sp;	/* ptr to associated header */
	register struct sem		*semp;	/* ptr to semaphore */
	int again, error = 0;
	struct sembuf			*uops;	/* ptr to copy of user ops */

	ASSERT(MUTEX_HELD(&sem_lock));

	CPU_STAT_ADD(CPU, cpu_sysinfo.sema, 1);	/* bump semaphore op count */
	if (error = semconv(uap->semid, &sp))
		return (error);
	if (uap->nsops > seminfo.semopm)
		return (E2BIG);
	/* allocate space to hold all semaphore operations */
	uops = (struct sembuf *) kmem_alloc(uap->nsops * sizeof (*uops),
	    KM_SLEEP);

	if (copyin((caddr_t)uap->sops, (caddr_t)uops,
	    uap->nsops * sizeof (*op))) {
		error = EFAULT;
		goto semoperr;
	}

	/* Verify that sem #s are in range and permissions are granted. */
	for (i = 0, op = uops; i++ < uap->nsops; op++) {
		if (error = ipcaccess(&sp->sem_perm,
		    op->sem_op ? SEM_A : SEM_R, CRED()))
			goto semoperr;
		if (op->sem_num >= sp->sem_nsems) {
			error = EFBIG;
			goto semoperr;
		}
	}
	again = 0;
check:
	/*
	 * Loop waiting for the operations to be satisfied atomically.
	 * Actually, do the operations and undo them if a wait is needed
	 * or an error is detected.
	 */
	if (again) {
		struct semid_ds *junk;

		/* Verify that the semaphores haven't been removed. */
		if (semconv(uap->semid, &junk) != 0)
			return (EIDRM);
		/* Copy in user operation list after sleep. */
		if (copyin((caddr_t)uap->sops, (caddr_t)uops,
		    uap->nsops * sizeof (*op)))
			return (EFAULT);

	}
	again = 1;

	for (i = 0, op = uops; i < uap->nsops; i++, op++) {
		semp = sp->sem_base + op->sem_num;
		if (op->sem_op > 0) {
			if (op->sem_op + (long)semp->semval > seminfo.semvmx ||
			    ((op->sem_flg & SEM_UNDO) &&
			    (error = semaoe(op->sem_op, uap->semid,
			    op->sem_num)))) {
				if (i)
					semundo(uops, i,
					    uap->semid, sp);
				if (error == 0)
					error = ERANGE;	/* XXX - not in ours */
				goto semoperr;
			}
			semp->semval += op->sem_op;
			if (semp->semncnt) {
				semp->semncnt = 0;
				cv_broadcast(&semp->semncnt_cv);
			}
			if (semp->semzcnt && !semp->semval) {
				semp->semzcnt = 0;
				cv_broadcast(&semp->semzcnt_cv);
			}
			continue;
		}
		if (op->sem_op < 0) {
			if (semp->semval >= (unsigned)(-op->sem_op)) {
				if ((op->sem_flg & SEM_UNDO) &&
				    (error = semaoe(op->sem_op, uap->semid,
				    op->sem_num))) {
					if (i)
						semundo(uops, i,
						    uap->semid, sp);
					goto semoperr;
				}
				semp->semval += op->sem_op;
				if (semp->semzcnt && !semp->semval) {
					semp->semzcnt = 0;
					cv_broadcast(&semp->semzcnt_cv);
				}
				continue;
			}
			if (i)
				semundo(uops, i, uap->semid, sp);
			if (op->sem_flg & IPC_NOWAIT)
				return (EAGAIN);

			semp->semncnt++;
			if (!cv_wait_sig(&semp->semncnt_cv, &sem_lock)) {
				if ((semp->semncnt)-- <= 1) {
					semp->semncnt = 0;
					cv_broadcast(&semp->semncnt_cv);
				}
				return (EINTR);
			}
			goto check;
		}
		if (semp->semval) {
			if (i)
				semundo(uops, i, uap->semid, sp);
			if (op->sem_flg & IPC_NOWAIT) {
				error = EAGAIN;
				goto semoperr;
			}

			semp->semzcnt++;
			if (!cv_wait_sig(&semp->semzcnt_cv, &sem_lock)) {
				if ((semp->semzcnt)-- <= 1) {
					semp->semzcnt = 0;
					cv_broadcast(&semp->semzcnt_cv);
				}
				error = EINTR;
				goto semoperr;
			}
			goto check;
		}
	}

	/* All operations succeeded.  Update sempid for accessed semaphores. */
	for (i = 0, op = uops; i++ < uap->nsops;
	    (sp->sem_base + (op++)->sem_num)->sempid = curproc->p_pid)
		;
	sp->sem_otime = hrestime.tv_sec;
	rvp->r_val1 = 0;
semoperr:
	/* Before leaving, deallocate the buffer that held the user semops */
	kmem_free((caddr_t)uops, (sizeof (*uops) * uap->nsops));
	return (error);
}

/*
 * semsys - System entry point for semctl, semget, and semop system calls.
 */
int
semsys(uap, rvp)
	register struct semsysa *uap;
	rval_t *rvp;
{
	register int error;

	mutex_enter(&sem_lock);

	switch (uap->opcode) {
	case SEMCTL:
		error = semctl((struct semctla *)uap, rvp);
		break;
	case SEMGET:
		error = semget((struct semgeta *)uap, rvp);
		break;
	case SEMOP:
		error = semop((struct semopa *)uap, rvp);
		break;
	default:
		error = EINVAL;
		break;
	}

	mutex_exit(&sem_lock);

	return (error);
}
