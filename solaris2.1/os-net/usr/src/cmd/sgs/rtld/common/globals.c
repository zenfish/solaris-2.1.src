/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)globals.c	1.11	92/07/14 SMI"

#include	"thread.h"
#include	"rtld.h"
#include	"externs.h"
#include	"paths.h"
#include	"signal.h"

/*
 * Declarations of global variables used in ld.so.
 */
int		_sigkill =	SIGKILL;
rwlock_t	_rt_rwlock =	{ SHAREDMUTEX, SHAREDCV, SHAREDCV, 0, 0, 0 };
const sigset_t	_iset =		{ ~0UL, ~0UL, ~0UL, ~0UL };
sigset_t	_oset =		{ 0 };

Rt_pmap *	_lm_head =	0;	/* head of rt_private_map */
Rt_pmap *	_lm_tail =	0;	/* tail of rt_private_map */
Rt_pmap *	_lm_rtld =	0;	/* rtld rt_private_map */

struct r_debug _r_debug = {
	DBG_VERSION,
	0,
	(unsigned long)_r_debug_state,
	RT_CONSISTENT,
	0
};

/*
 * Initialize the process name incase someone calls exec() with a null
 * argv[0] specified.
 */
const char *	_proc_name = "(unknown)";

char *		_rt_error = 0;		/* string describing last error */
Interp *	_rt_intp = 0;		/* ELF interpreter info */

const char *	_rt_name = LDSO_NAME;

List		_preload_list = {NULL, NULL};

int		_rt_secure = 0;		/* setuid/setgid flag */
Pnode *		_trusted = 0;		/* list of trusted directories */
const char *	_envdirs = 0;		/* env variable LD_LIBRARY_PATH */
size_t		_syspagsz = 0;		/* system page size */
unsigned long	_flags = 0;		/* machine specific file flags */

/*
 * Control flags.
 */
int		_rt_tracing = 0;	/* tracing loaded objects? */
int		_rt_warn = 0;		/* print warnings for undefines? */
int		_rt_print_bindings = 0;	/* log bindings */

#ifdef DEBUG
int		_debugflag;		/* debugging level */
const char *	_zero_str = "0";	/* NULL string for debugging */
#endif

/*
 * Pointers to beginning array of R_M32_COPY records.
 */
struct rel_copy *	_rt_copy_entries = 0;

/*
 * Define any global error messages.  These are normally provided when both
 * an elf and a.out file required the same message.
 * Lstmsg messages are for rtlasterr() and should have *no* tailing newline
 * (refer dlerror()), Errmsg messages are for rtfprintf() errors.
 */
const char
	* Lstmsg_cmdz = "%s: %s: %s: can't map /dev/zero: errno=%d",
	* Lstmsg_cmfl = "%s: %s: %s: can't map file: errno=%d",
	* Lstmsg_cmsg = "%s: %s: %s: can't map segment: errno=%d",
	* Lstmsg_cofl = "%s: %s: %s: can't open file: errno=%d",
	* Lstmsg_cotf = "%s: %s: %s: corrupt or truncated file",
	* Lstmsg_csps = "%s: %s: %s: can't set protections on segment: "
			"errno=%d",
	* Lstmsg_rirt =	"%s: %s: relocation error: invalid type %d at 0x%x: "
			"referenced in %s",
	* Lstmsg_rsnf =	"%s: %s: relocation error: symbol not found: %s: "
			"referenced in %s",
	* Lstmsg_rvob =	"%s: %s: relocation error: "
			"value 0x%x overflows %d bits at 0x%x: "
			"referenced in %s";

const char
	* Errmsg_rsnf =	"\tsymbol not found: %s\t\t(%s)\n";
