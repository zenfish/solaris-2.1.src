/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_PRSYSTM_H
#define	_SYS_PRSYSTM_H

#pragma ident	"@(#)prsystm.h	1.12	92/08/28 SMI"	/* SVr4.0 1.4	*/

#include <sys/procfs.h>

#ifdef	__cplusplus
extern "C" {
#endif

#if defined(__STDC__)

extern void prinvalidate(struct user *);
extern void prgetpsinfo(proc_t *, struct prpsinfo *);
extern void prgetstatus(kthread_t *, prstatus_t *);
extern void prgetprfpregs(klwp_t *, prfpregset_t *);
extern int  prnsegs(proc_t *);
extern void prfree(proc_t *);
extern void prexit(proc_t *);
extern void prlwpexit(kthread_t *);
extern void prexecstart(void);
extern void prexecend(void);
extern void prstop(klwp_t *, int, int);
extern void prnotify(struct vnode *);
extern void prstep(klwp_t *);
extern void prnostep(klwp_t *);
extern void prdostep(void);
extern int  prundostep(void);
extern int  donice(kthread_t *, cred_t *, int, int *);

#else

extern void prinvalidate();
extern void prgetpsinfo();
extern void prgetstatus();
extern void prgetprfpregs();
extern int  prnsegs();
extern void prfree();
extern void prexit();
extern void prlwpexit();
extern void prexecstart();
extern void prexecend();
extern void prstop();
extern void prnotify();
extern void prstep();
extern void prnostep();
extern void prdostep();
extern int  prundostep();

#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_PRSYSTM_H */
