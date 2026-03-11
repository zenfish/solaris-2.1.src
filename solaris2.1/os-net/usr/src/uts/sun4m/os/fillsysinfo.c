/*
 * Copyright (c) 1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)fillsysinfo.c	1.43	92/10/10 SMI"

#include <sys/errno.h>
#include <sys/pte.h>
#include <sys/module.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/cpu.h>

#include <sys/mmu.h>
#include <sys/obpdefs.h>
#include <sys/promif.h>
#include <sys/comvec.h>
#include <sys/devaddr.h>
#include <sys/ddi_impldefs.h>
#include <sys/intreg.h>
#include <sys/cmn_err.h>

/*
 * The OpenBoot Standalone Interface supplies the kernel with
 * implementation dependent parameters through the devinfo/property mechanism
 */

#define	MAXSYSNAME 20
#define	NMODULES 4


typedef enum { XDRBOOL, XDRINT, XDRSTRING } xdrs;
/*
 * structure describing properties that we are interested in querying the
 * OBP for.
 */
struct getprop_info {
	char   *name;
	xdrs	type;
	u_int  *var;
};

/*
 * structure used to convert between a string returned by the OBP & a type
 * used within the kernel. We prefer to paramaterize rather than type.
 */
struct convert_info {
	char *name;
	u_int var;
	char *realname;
};

/*
 * structure describing nodes that we are interested in querying the OBP for
 * properties.
 */
struct node_info {
	char			*name;
	int			size;
	struct getprop_info	*prop;
	struct getprop_info	*prop_end;
	unsigned int		*value;
};

/*
 * macro definitions for routines that form the OBP interface
 */
#define	NEXT			(int)prom_nextnode
#define	CHILD			(int)prom_childnode
#define	GETPROP			prom_getprop
#define	GETPROPLEN		prom_getproplen


extern dnode_t	prom_nextnode(), prom_childnode();
extern int	prom_getprop(), prom_getproplen();

/* 0=quiet; 1=verbose; 2=debug */
int	debug_fillsysinfo = 0;
#define	VPRINTF if (debug_fillsysinfo) prom_printf

#define	CLROUT(a, l)			\
{					\
	register int c = l;		\
	register char *p = (char *)a;	\
	while (c-- > 0)			\
		*p++ = 0;		\
}

#define	CLRBUF(a)	CLROUT(a, sizeof (a))


/*
 * list of well known devices that must be mapped, and the variables that
 * contain their addresses.
 */
caddr_t v_auxio_addr;
caddr_t v_iommu_addr;
caddr_t v_memerr_addr;
caddr_t v_counter_addr[5];	/* 4 @ level14, 1 @ level 10 */
struct cpu_intreg *v_interrupt_addr[5];	/* 4 (1 per module) + 1 (system) */
caddr_t v_eeprom_addr;
caddr_t v_sbusctl_addr;
caddr_t v_vmectl_addr[2];	/* Error regs, int vect reg	*/

/*
 * Multiple addresses broken out here to avoid run-time arithmetic
 */
struct sys_intreg *v_sipr_addr;
caddr_t v_level10clk_addr;

/*
 * Some globals that are set depending on whether a particular device
 * exists in the system.
 */
enum	mc_type mc_type;
int	vme;
int	ioc;
int	diagleds;

/*
 * Some nodes have functions that need to be called when they're seen.
 */
void	have_eccmemctl();
void	have_counter();
void	have_interrupt();
void	have_auxio();
void	have_vme();
void	have_leds();

static struct wkdevice {
	char *wk_namep;
	void (*wk_func)();
	caddr_t *wk_vaddrp;
	u_short wk_flags;
#define	V_MUSTHAVE	0x0001
#define	V_OPTIONAL	0x0000
#define	V_MAPPED	0x0002
} wkdevice[] = {
	{ "iommu", NULL, &v_iommu_addr, V_MUSTHAVE },
	{ "eccmemctl", have_eccmemctl, &v_memerr_addr, V_OPTIONAL },
	{ "parmemctl", NULL, &v_memerr_addr, V_OPTIONAL },
	{ "counter", have_counter, NULL, V_MUSTHAVE },
	{ "interrupt", have_interrupt, NULL, V_MUSTHAVE },
	{ "eeprom", NULL, &v_eeprom_addr, V_MUSTHAVE },
	{ "sbus", NULL, &v_sbusctl_addr, V_MUSTHAVE },
	{ "auxio", have_auxio, &v_auxio_addr, V_OPTIONAL },
	{ "vme", have_vme, NULL, V_OPTIONAL },
	{ "leds", have_leds, NULL, V_OPTIONAL },
	{ 0, },
};

static void map_wellknown(int);

void
map_wellknown_devices()
{
	struct wkdevice *wkp;
	int fail = 0;

	map_wellknown(NEXT(0));

	/*
	 * See if it worked
	 */
	for (wkp = wkdevice; wkp->wk_namep; ++wkp) {
		if (wkp->wk_flags == V_MUSTHAVE) {
			cmn_err(CE_CONT, "required device %s not mapped\n",
			    wkp->wk_namep);
			fail++;
		}
	}

	if (fail)
		cmn_err(CE_PANIC, "map_wellknown_devices");
}

/*
 * map_wellknown - map known devices & registers
 */
static void
map_wellknown(int curnode)
{
	char tmp_name[MAXSYSNAME];
	static void fill_address(int, char *);

#ifdef	VPRINTF
	VPRINTF("map_wellknown(%x)\n", curnode);
#endif	VPRINTF

	for (curnode = CHILD(curnode); curnode; curnode = NEXT(curnode)) {
		CLRBUF(tmp_name);
		if (GETPROP(curnode, OBP_NAME, (caddr_t) tmp_name) != -1)
			fill_address(curnode, tmp_name);
		map_wellknown(curnode);
	}
}

static void
fill_address(int curnode, char *namep)
{
	struct wkdevice *wkp;
	int size;

	for (wkp = wkdevice; wkp->wk_namep; ++wkp) {
		if (strcmp(wkp->wk_namep, namep) != 0)
			continue;
		if (wkp->wk_flags == V_MAPPED)
			return;
		if (wkp->wk_vaddrp != NULL) {
			if ((size = GETPROPLEN(curnode, OBP_ADDRESS)) == -1) {
				prom_printf("device %s size %d\n", namep, size);
				continue;
			}
			if (size > sizeof (caddr_t)) {
				prom_printf("device %s address prop too big\n",
					    namep);
				continue;
			}
			if (GETPROP(curnode, OBP_ADDRESS,
				    (caddr_t) wkp->wk_vaddrp) == -1) {
				prom_printf("device %s not mapped\n", namep);
				continue;
			}
#ifdef	VPRINTF
			VPRINTF("fill_address: %s mapped to %x\n", namep,
				*wkp->wk_vaddrp);
#endif	/* VPRINTF */
		}
		if (wkp->wk_func != NULL)
			(*wkp->wk_func)(curnode);
		wkp->wk_flags = V_MAPPED;
	}
}

void
have_eccmemctl(int node)
{
	mc_type = memctl_type();
}

void
have_counter(int node)
{
	int size;

	size = GETPROPLEN(node, OBP_ADDRESS);
	if (size == -1 || size > sizeof (v_counter_addr))
		cmn_err(CE_PANIC, "counter addr size");
	if (GETPROP(node, OBP_ADDRESS, (caddr_t)v_counter_addr) == -1)
		cmn_err(CE_PANIC, "counter address");
	v_level10clk_addr = v_counter_addr[size / sizeof (caddr_t) - 1];
}

void
have_interrupt(int node)
{
	int size;

	size = GETPROPLEN(node, OBP_ADDRESS);
	if (size == -1 || size > sizeof (v_interrupt_addr))
		cmn_err(CE_PANIC, "interrupt addr size");
	if (GETPROP(node, OBP_ADDRESS, (caddr_t)v_interrupt_addr) == -1)
		cmn_err(CE_PANIC, "interrupt address");
	v_sipr_addr = (struct sys_intreg *)
		v_interrupt_addr[size / sizeof (caddr_t) - 1];
}

void
have_vme(int node)
{
	int size;
	extern void (*v_flush_writebuffers_to)(), flush_vme_writebuffers();

	vme = 1;
	if (GETPROPLEN(node, "iocache?") != -1)
		ioc = 1;
	size = GETPROPLEN(node, OBP_ADDRESS);
	if (size == -1 || size > sizeof (v_vmectl_addr))
		cmn_err(CE_PANIC, "vme addr size");
	if (GETPROP(node, OBP_ADDRESS, (caddr_t)v_vmectl_addr) == -1)
		cmn_err(CE_PANIC, "vme address");

	/* hack because the vme and sbus nexi don't handle flushes */
	v_flush_writebuffers_to = flush_vme_writebuffers;
}

void
have_leds()
{
	diagleds = 1;
}

void
have_auxio()
{
}
