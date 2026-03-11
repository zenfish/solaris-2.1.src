/*
 * Copyright (c) 1989-1991 by Sun Microsystems, Inc.
 */

#ifndef _SYS_AUTOCONF_H
#define	_SYS_AUTOCONF_H

#pragma ident	"@(#)autoconf.h	1.14	92/07/14 SMI"

/* Derived from autoconf.h, SunOS 4.1.1 1.15 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * This defines a parallel structure to the devops list.
 */

#include <sys/dditypes.h>
#include <sys/devops.h>
#include <sys/mutex.h>
#include <sys/thread.h>

struct devnames {
	char    *dn_name;		/* Name of this driver */
	int	dn_flags;		/* per-driver flags, see below */
	struct par_list *dn_pl;		/* parent list, for making devinfos */
	kmutex_t dn_lock;		/* Per driver lock (see below) */
	kcondvar_t dn_wait;		/* busy/waiting condition variable. */
	int	dn_circular;		/* Circular driver dependency count */
	kthread_id_t dn_busy_thread;	/* Thread holding busy/waiting */
	dev_info_t *dn_head;		/* Head of instance list */
	int	dn_instance;		/* Next instance no. to assign */
	/*
	 * Reserved for future expansion
	 */
	void	*dn_inlist;		/* instance # nodes for this driver */
};

/*
 * dn_lock is used to protect the driver initialization/attach/loading
 * from fini/detach/unloading and also protects each drivers devops
 * reference count and the dn_head linked list of driver instances.
 * It protects the flags, the busy_changing counts and is used when
 * waiting for the per-driver conditon variable, when the driver is already
 * busy/changing.
 */

/*
 * Defines for flags.
 */

#define	DN_DEVI_MADE		0x2
#define	DN_WALKED_TREE		0x4
#define	DN_DEVS_ATTACHED	0x8

#define	DN_BUSY_LOADING		0x10
#define	DN_BUSY_UNLOADING	0x20
#define	DN_BUSY_CHANGING_BITS	0x30
#define	DN_BUSY_CHANGING(flg)	(((flg) & DN_BUSY_CHANGING_BITS) != 0)

extern struct devnames *devnamesp;
extern char *nullstr;
extern struct dev_ops nodev_ops, mod_nodev_ops;
extern krwlock_t devinfo_tree_lock;

/*
 * Acquires dn_lock, as above.
 */
#define	LOCK_DEV_OPS(lp)	mutex_enter((lp))
#define	UNLOCK_DEV_OPS(lp)	mutex_exit((lp))

/*
 * Not to be used without obtaining the per-driver lock.
 */
#define	INCR_DEV_OPS_REF(opsp)	(opsp)->devo_refcnt++
#define	DECR_DEV_OPS_REF(opsp)	(opsp)->devo_refcnt--
#define	CB_DRV_INSTALLED(opsp)	((opsp) != &nodev_ops && \
				(opsp) != &mod_nodev_ops)
#define	DRV_UNLOADABLE(opsp)	((opsp)->devo_refcnt == 0)
#define	DEV_OPS_HELD(opsp)	((opsp)->devo_refcnt > 0)
#define	NEXUS_DRV(opsp)		((opsp)->devo_bus_ops != NULL)

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_AUTOCONF_H */
