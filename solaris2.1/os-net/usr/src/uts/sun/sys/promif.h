/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 */

#ifndef	_SYS_PROMIF_H
#define	_SYS_PROMIF_H

#pragma ident	"@(#)promif.h	1.10	92/08/07 SMI"

#include <sys/types.h>
#include <sys/cpu.h>
#include <sys/obpdefs.h>

#include <sys/dditypes.h>
#include <sys/ddidmareq.h>
#include <sys/ddi_impldefs.h>

#include <sys/varargs.h>

#ifdef	__cplusplus
extern "C" {
#endif

extern	caddr_t		prom_alloc(caddr_t virthint, u_int size, int align);
extern	char		*prom_bootargs(void);
extern	struct bootparam *prom_bootparam(void);
extern	dnode_t		prom_findnode_byname(dnode_t id, char *name,
			    pstack_t *ps);
extern	dnode_t		prom_findnode_bydevtype(dnode_t id, char *devtype,
			    pstack_t *ps);
extern	int		prom_getnode_byname(dnode_t id, char *name);
extern	char		*prom_bootpath(void);
extern	int		prom_devicetype(dnode_t id, char *type);
extern	char		*prom_fbtype(void);
extern	void		prom_enter_mon(void);
extern	void		prom_exit_to_mon(void);
extern	void		prom_free(caddr_t virt, u_int size);
extern	int		prom_input_source(void);
extern	int		prom_output_sink(void);
extern	char		*prom_fbtype(void);
extern	u_char		prom_getchar(void);
extern	int		prom_getidprom(caddr_t addr, int size);
extern	int		prom_getmacaddr(ihandle_t hd, caddr_t ea);
extern	int		prom_getproplen(dnode_t nodeid, caddr_t name);
extern	int		prom_getprop(dnode_t nodeid, caddr_t name,
			    caddr_t value);
extern	u_int		prom_gettime(void);
extern	int		prom_sethandler(void (*v0_func)(), void (*v2_func)());
extern	int		prom_idlecpu(dnode_t node);
extern	void		prom_init(char *progname);
extern	void		prom_initgetkey(void);

extern	char		*prom_stdinpath(short cpu_type);
extern	char		*prom_stdoutpath(short cpu_type);
extern	int		prom_stdin_devname(short cpu_type, char *buffer);
extern	int		prom_stdout_devname(short cpu_type, char *buffer);
extern	int		prom_stdin_is_keyboard(void);
extern	int		prom_stdout_is_framebuffer(void);
extern	int		prom_devname_from_pathname(char *path, char *buffer);
extern	int		prom_stdin_stdout_equivalence(short cpu_type);
extern	char		*prom_path_options(char *pathname);
extern	char		*prom_path_gettoken(char *from, char *to);
extern	void		prom_pathname(char *pathname);

extern	void		prom_interpret(char *str, int arg1,
			    int arg2, int arg3, int arg4, int arg5);
extern	caddr_t		prom_map(caddr_t virthint, u_int space,
			    u_int phys, u_int size);
extern	int		prom_mayget(void);
extern	int		prom_mayput(char c);
extern	dnode_t		prom_nextnode(dnode_t nodeid);
extern	dnode_t		prom_rootnode(void);
extern	dnode_t		prom_parentnode(dnode_t nodeid);
extern  int		prom_close(int fd);
extern  int		prom_open(char *name);
extern  int		prom_read(ihandle_t fd, caddr_t buf, u_int len,
			    u_int startblk, char type);
extern	int		prom_seek(int fd, int high, int low);
extern	dnode_t		prom_childnode(dnode_t nodeid);
extern	caddr_t		prom_nextprop(dnode_t nodeid, caddr_t previous);
extern	void		prom_panic(char *string);
extern	phandle_t	prom_getphandle(ihandle_t i);
extern	void		prom_printf(char *fmt, ...);
extern	void		prom_vprintf(char *fmt, va_list adx);
extern	char		*prom_sprintf(char *s, char *fmt, ...);
extern	char		*prom_vsprintf(char *s, char *fmt, va_list adx);
extern	void		prom_putchar(char c);
extern	void		prom_reboot(char *bootstr);
extern	int		prom_resumecpu(dnode_t node);
extern	void		prom_setcxsegmap(int c, caddr_t v, int seg);
extern	int		prom_setprop(dnode_t nodeid, caddr_t name,
			    caddr_t value, int len);
extern	pstack_t	*prom_stack_init(dnode_t *buf, size_t max);
extern	void		prom_stack_fini(pstack_t *ps);
extern	int		prom_stopcpu(dnode_t node);
extern	int		prom_startcpu(dnode_t node, struct regspec context,
			    int whichcontext, caddr_t pc);
extern	void		prom_montrap(void (*funcptr)());
extern	int		prom_getversion(void);
extern	int		prom_is_openprom(void);
extern	void		prom_writestr(char *buf, u_int bufsize);

#define	PROM_STOP	{	\
	prom_printf("File %s line %d\n", __FILE__, __LINE__); \
	prom_enter_mon();	\
}

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_PROMIF_H */
