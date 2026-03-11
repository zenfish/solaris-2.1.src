/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)environ.h 1.6 92/07/07"
#endif

/*
 * "get_default_arch" returns a pointer to a static string containing the
 * default system architecture. This has the form "xxx.yyy" where "xxx" is
 * the instruction set architecture, and "yyy" is the implementation
 * architecture.
 */
/*
 * "get_default_impl" and "get_default_inst" return pointers to the
 * implementation and instruction set components of the default architecture.
 * "get_nodename" returns a pointer to the node or machine name.
 */
extern char           *get_default_arch(void);
extern char           *get_default_impl(void);
extern char           *get_default_inst(void);
extern char           *get_nodename(void);
extern char           *get_current_locale(void);
extern char           *get_default_locale(void);
extern void            exec_sh(int sig);
extern void            exec_reboot(void);
extern void            set_current_locale(char *loc);
extern int             ns_configured(void);
extern int             path_is_executable(char *fn);
extern int             path_is_readable(char *fn);
extern int             path_is_writeable(char *fn);
