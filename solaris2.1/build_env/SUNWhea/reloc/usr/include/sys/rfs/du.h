/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef	_SYS_RFS_DU_H
#define	_SYS_RFS_DU_H

#pragma ident	"@(#)du.h	1.2	90/09/13 SMI"	/* SVr4.0 1.1	*/

#include <sys/t_lock.h>
#include <sys/types.h>
#include <sys/cred.h>
#include <sys/pathname.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/statvfs.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Entry points for RFS into the SVR3.X system call protocol
 */

#ifdef __STDC__
/* Entry points specific to the client */
extern int	du_lookup(vnode_t *, char *, vnode_t **, pathname_t *, int,
		    vnode_t *, cred_t *);
extern int	du_access(vnode_t *, int, int, cred_t *);
extern int	du_create(vnode_t *, char *, vattr_t *, vcexcl_t, int,
		    vnode_t **, cred_t *);
extern int	du_fcntl(int, vnode_t *, int, caddr_t, int, offset_t, cred_t *);
extern int	du_getattr(vnode_t *, vattr_t *, int, cred_t *);
extern int	du_mkdir(vnode_t *, char *, vattr_t *, vnode_t **, \
			cred_t *);
extern int	du_open(vnode_t **, int, cred_t *);
extern int	du_remove(vnode_t *, char *, cred_t *);
extern int	du_rename(vnode_t *, char *, vnode_t *, char *, cred_t *);
extern int	du_rmdir(vnode_t *, char *, vnode_t *, cred_t *);
extern int	du_setattr(vnode_t *, vattr_t *, cred_t *, int);
extern int	du_fstatfs(vfs_t *, statvfs_t *);

/* Entry points specific to the server */
extern int	dusr_saccess(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_chdirec(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_chmod(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_iupdate(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_chown(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_coredump(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_creat(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_exec(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_fcntl(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_fstat(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_fstatfs(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_link(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_link1(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_mkdir(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_mknod(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_open(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_rmdir(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_rmount(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_seek(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_stat(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_statfs(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_unlink(rfsr_state_t *, rfsr_ctrl_t *);
extern int	dusr_utime(rfsr_state_t *, rfsr_ctrl_t *);
#else
/* Entry points specific to the client */
extern int	du_lookup();
extern int	du_access();
extern int	du_create();
extern int	du_fcntl();
extern int	du_getattr();
extern int	du_mkdir();
extern int	du_open();
extern int	du_remove();
extern int	du_rename();
extern int	du_rmdir();
extern int	du_setattr();
extern int	du_fstatfs();

/* Entry points specific to the server */
extern int	dusr_saccess();
extern int	dusr_chdirec();
extern int	dusr_chmod();
extern int	dusr_iupdate();
extern int	dusr_chown();
extern int	dusr_coredump();
extern int	dusr_creat();
extern int	dusr_exec();
extern int	dusr_fcntl();
extern int	dusr_fstat();
extern int	dusr_fstatfs();
extern int	dusr_link();
extern int	dusr_link1();
extern int	dusr_mkdir();
extern int	dusr_mknod();
extern int	dusr_open();
extern int	dusr_rmdir();
extern int	dusr_rmount();
extern int	dusr_seek();
extern int	dusr_stat();
extern int	dusr_statfs();
extern int	dusr_unlink();
extern int	dusr_utime();
#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_RFS_DU_H */
