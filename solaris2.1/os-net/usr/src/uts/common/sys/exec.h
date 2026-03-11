/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_EXEC_H
#define	_SYS_EXEC_H

#pragma ident	"@(#)exec.h	1.20	92/07/14 SMI"	/* from SVr4.0 1.15 */

#include <vm/seg.h>
#include <vm/seg_vn.h>

#ifdef	__cplusplus
extern "C" {
#endif

#define	getexmag(x)	(x[0] << 8) + x[1]

struct execa {
	char    *fname;
	char    **argp;
	char    **envp;
};

typedef struct execenv {
	caddr_t ex_brkbase;
	u_int	ex_brksize;
	short   ex_magic;
	vnode_t *ex_vp;
} execenv_t;

struct execsw {
	short		*exec_magic;
	int		(*exec_func)();
	int		(*exec_core)();
	krwlock_t	*exec_lock;
};

#define	LOADABLE_EXEC(e)	((e)->exec_lock)
#define	LOADED_EXEC(e)		((e)->exec_func)

extern int nexectype;		/* number of elements in execsw */
extern struct execsw execsw[];
extern kmutex_t execsw_lock;

#ifdef sparc
#include <sys/stack.h>
#define	GET_NARGC(nc, na) \
	(int)(SA(nc + (na + 4) * NBPW) + sizeof (struct rwindow))
#else /* sparc */
#define	GET_NARGC(nc, na) (int)(nc + (na + 4) * NBPW)
#endif /* sparc */

#ifdef _KERNEL

/*
 * User argument structure for stack image management
 */
struct uarg {
	int	na;
	int	ne;
	int	nc;
	char	*fname;
	int	auxsize;
	caddr_t	stackend;
	struct	as *as;
	caddr_t	hunk_base;
	u_int	hunk_size;
	struct	anon_map *amp;
	int	traceinval;
};

/*
 * The following macro is a machine dependent encapsulation of
 * postfix processing to hide the stack direction from elf.c
 * thereby making the elf.c code machine independent.
 */
#define	execpoststack(ARGS, ARRAYADDR, BYTESIZE)  \
	(copyout((caddr_t)ARRAYADDR, ARGS->stackend, BYTESIZE) ? EFAULT \
		: ((ARGS->stackend += BYTESIZE), 0))


#define	INTPSZ	MAXPATHLEN
struct intpdata {
	char	*intp;
	char	*intp_name;
	char	*intp_arg;
};

#if defined(__STDC__)

extern int execmap(vnode_t *, caddr_t, size_t, size_t, off_t, int, int);
extern void setexecenv(struct execenv *);
extern int setregs(void);
extern int core_seg(proc_t *, vnode_t *, off_t, caddr_t,
		size_t, rlim_t, cred_t *);
extern int gexec(vnode_t *, struct execa *, struct uarg *,
		struct intpdata *, int, long *, caddr_t, struct cred *);
extern int execpermissions(struct vnode *, struct vattr *, struct uarg *);
extern struct execsw *findexecsw(short magic);
extern struct execsw * allocate_execsw(char *name, short magic);

#else

extern int execmap();
extern void setexecenv();
extern int setregs();
extern int core_seg();
extern int gexec();
extern int execpermissions();

#endif	/* __STDC__ */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_EXEC_H */
