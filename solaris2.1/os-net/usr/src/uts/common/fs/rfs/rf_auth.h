/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_RFS_AUTH_H
#define	_SYS_RFS_AUTH_H

#pragma ident	"@(#)rf_auth.h	1.11"

#include <sys/t_lock.h>
#include <sys/types.h>
#include <sys/vnode.h>
#include <sys/idtab.h>
#include <sys/cred.h>
#include <sys/rf_cirmgr.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Exported interfaces of RFS id mapping.
 */
#ifdef __STDC__
extern void	vattr_rmap(gdp_t *, vattr_t *);
extern int	rf_setidmap(char *, int, struct idtab *, cred_t *);
extern void	rf_freeidmap(char *);
extern int	rf_addalist(char **, char **);
extern int	rf_checkalist(char *, char *);
extern void	auth_init(void);
extern void	rf_remalist(caddr_t);
extern uid_t	gluid(gdp_t *, id_t);
extern uid_t	glgid(gdp_t *, id_t);

#else

extern void	vattr_rmap();
extern int	rf_setidmap();
extern void	rf_freeidmap();
extern int	rf_addalist();
extern int	rf_checkalist();
extern void	auth_init();
extern void	rf_remalist();
extern uid_t	gluid();
extern uid_t	glgid();
#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_RFS_AUTH_H */
