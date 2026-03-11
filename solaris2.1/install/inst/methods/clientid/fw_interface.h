/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)fw_interface.h 1.9 92/09/21 SMI"

#ifndef		_fw_interface_h
#define		_fw_interface_h

/*
 * This header file defines all of the function prototypes used in
 * fw_interface.c
 */

void	fw_init(int, char **);
char 	*fw_req_arg(char *, char *);
char 	*fw_next_argname(char *);
char 	*fw_next_argvalue(char *);
void	fw_stringarg_set(char *, char *);
void	fw_endrow(void);
void	fw_reqpar_fail(char *, char *);
void	fw_badval_fail(char *, char *, char *);
void	fw_baddir_fail(char *, char *, char *, int);
void	fw_absdir_fail(char *, char *, int);
void	fw_cantwrite_fail(char *, char *, char *);
void	fw_badfile_fail(char *, char *, char *);
void	fw_noentry_fail(char *, char *, char *, char *);
void	fw_badentry_fail(char *, char *, char *, char *);
void	fw_nomem_fail(char *);
void	fw_partinstall_fail(char *, char *);
void	fw_cmdexec_fail(char *, char *, int);
void	fw_cmdrun_fail(char *, char *, int);
void	fw_badpart_fail(char *, char *, int);
void	fw_reqarch_fail(char *, char *, char *, char *, char *);
void	fw_noarch_fail(char *);
void	fw_pkgadd_fail(char *, char *, int);
void	fw_cp_fail(char *, char *, char *, int);
void	fw_syscall_fail(char *, char *, int);
void	fw_killed(char *, int);

#endif		/* ! _fw_interface_h */
