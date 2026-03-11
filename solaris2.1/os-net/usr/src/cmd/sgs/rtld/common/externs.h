/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	_EXTERNS_DOT_H
#define	_EXTERNS_DOT_H

#ident	"@(#)externs.h	1.15	92/07/21 SMI"

/*
 * Declarations of external symbols used in ld.so.
 */

#include	"thread.h"
#include	"sgs.h"
#include	"rtld.h"
#include	"dllib.h"
#include	"signal.h"

/*
 * Data symbols.
 */
extern int		errno;		/* libc errno */
extern int		_sigkill;	/* default signal for kill() */

extern const sigset_t	_iset;		/* signal mask for mutex calls */
extern sigset_t		_oset;		/* original signal mask */
extern rwlock_t		_rt_rwlock;	/* readers/writers lock */

extern Rt_pmap *	_lm_head;	/* head of rt_private_map chain */
extern Rt_pmap *	_lm_tail;	/* tail of rt_private_map chain */
extern Rt_pmap *	_lm_rtld;	/* run-time linker rt_private_map */

extern unsigned long	_flags;		/* machine specific file flags */
extern List		_preload_list;	/* preloadable file list */
extern const char *	_proc_name;	/* file name of executing process */
extern struct r_debug	_r_debug;	/* debugging information */
extern Rel_copy *	_rt_copy_entries; /* head of copy relocations list */
extern char *		_rt_error;	/* string describing last error */
extern const char *	_rt_name;	/* name of the dynamic linker */
extern Interp *		_rt_intp;	/* ELF executable interpreter info */
extern int		_rt_print_bindings; /* logging binding activity flag */
extern int		_rt_secure;	/* setuid/setgid flag */
extern const char *	_envdirs;	/* env variable LD_LIBRARY_PATH */
extern int		_rt_tracing;	/* tracing loaded objects? */
extern int		_rt_warn;	/* print warnings for undefines? */
extern size_t		_syspagsz;	/* system page size */
extern const char *	_zero_str;	/* string for "0" */
extern Pnode *		_trusted;	/* list of trusted dirs */

extern Fct		_elf_fct;	/* ELF file class dependent data */
extern Fct		_aout_fct;	/* a.out (4.x) file class dependent */
					/*	data */
#ifdef DEBUG
extern int		_debugflag;
extern const char *	_dz_name;
#endif

/*
 * Function declarations.
 */
extern int		_analyze_so(Rt_pmap *, int);
extern Fct *		_are_u_this(int, const char *, Fmap *);
extern int		_caller();
extern char *		_dlerror(void);
extern int		_dl_listadd(Rt_pmap *, Dl_obj *, Lm_list **);
extern unsigned long	_dl_lookup(Rt_pmap *, char *);
extern void		_dz_init(int);
extern int		_dz_open();
extern void		_dz_close();
extern unsigned long	_elf_hash(const char *);
extern Pnode *		_get_next_dir(Pnode **, Rt_pmap *);
extern Rt_pmap *	_is_so_loaded(const char *);
extern Rt_pmap *	_load_so(const char *, Rt_pmap *, unsigned long);
extern Elf32_Sym *	_lookup_sym(const char *, unsigned long, Rt_pmap *,
				Rt_pmap *, Rt_pmap **, int);
extern Pnode *		_make_dir_list(const char *);
extern const char *	_readenv(const char **, int *);
extern void		_rt_atexit(void);
extern void		_rt_init(Rt_pmap *);
extern void		_rtfprintf(int, const char *, ...);
extern void		_rtlasterr(const char *, ...);
extern void		_rtlogbind(char *, caddr_t, char *, char *);
extern void *		_rtmalloc(unsigned int);
extern void		_rtmkspace(char *, size_t);
extern void		_rtsprintf(char *, const char *, ...);
extern void		_rt_cleanup(int);
extern void		_r_debug_state(void);
extern int		_setup(Rt_pmap *, int);
extern int		_so_find(const char *, Rt_pmap *, const char **);
extern const char *	_so_gen_path(Pnode *, char *, Rt_pmap *);
extern int		_so_btsave(Rt_pmap *, Rt_pmap *);
extern void		_zero(caddr_t, int);

#ifdef	DEBUG
extern void		usage_debug();
#endif

/*
 * Functions to provided mutex support (stolen from the threads library).
 */
extern void		_rt_mutex_enter(mutex_t *);
extern void		_rt_mutex_exit(mutex_t *);
extern void		_rt_rw_enter(rwlock_t *, rw_type_t);
extern void		_rt_rw_exit(rwlock_t *);

/*
 * Global error messages
 */
extern const char *	Lstmsg_cmdz;
extern const char *	Lstmsg_cmfl;
extern const char *	Lstmsg_cmsg;
extern const char *	Lstmsg_cofl;
extern const char *	Lstmsg_cotf;
extern const char *	Lstmsg_csps;
extern const char *	Lstmsg_rirt;
extern const char *	Lstmsg_rsnf;
extern const char *	Lstmsg_rvob;

extern const char *	Errmsg_rsnf;

/*
 * System calls.  External declarations are defined in unistd.h and mmap.h,
 * here we simply make sure we avoid binding to the weak definitions.
 */
#if	!defined(lint)
#define			close		_close
#define			exit		_exit
#define			getegid		_getegid
#define			geteuid		_geteuid
#define			getgid		_getgid
#define			getpid		_getpid
#define			kill		_kill
#define			lseek		_lseek
#define			mmap		_mmap
#define			mprotect	_mprotect
#define			munmap		_munmap
#define			open		_open
#define			read		_read
#define			sysconf		_sysconf
#define			write		_write
#endif

#ifdef	DEBUG
/*
 * Global debug message strings.
 */
extern const char *	Dbgmsg_pmff;
extern const char *	Dbgmsg_smfo;
extern const char *	Dbgmsg_smfb;
#endif

#endif
