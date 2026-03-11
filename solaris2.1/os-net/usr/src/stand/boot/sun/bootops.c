/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 */

#pragma ident	"@(#)bootops.c	1.26	92/08/07 SMI"

#include <sys/types.h>
#include <sys/bootconf.h>
#include <sys/pte.h>
#include <sys/reboot.h>
#include <sys/param.h>
#include <sys/obpdefs.h>
#include <sys/promif.h>

#ifdef DEBUG
static int debug = 0;
#else
#define	debug	0
#endif DEBUG
#define	dprintf	if (debug) printf

extern caddr_t		memlistpage;
extern caddr_t		tablep;
extern char 		filename[];
extern int 		verbosemode, cache_state;
extern struct memlist *pinstalledp, *pfreelistp, *vfreelistp;

extern int		kern_open(char *str, int flags);
extern int		kern_read(int fd, caddr_t buf, u_int size);
extern int		kern_lseek(int filefd, off_t hi, off_t lo);
extern caddr_t		kern_resalloc(caddr_t virthint, u_int size, int align);
extern void		kern_killboot(void);
extern int		kern_close(int fd);

extern int		bgetprop(struct bootops *, char *name, void *buf);
extern int		bgetproplen(struct bootops *, char *name);
extern char		*bnextprop(struct bootops *, char *prev);

extern void		update_memlist(char *name, char *prop,
				struct memlist **l);
extern void 		print_memlist(struct memlist *av);
extern void		print_v2prommemlist(char *name, char *prop);
extern char 		*translate_v0tov2(char *s);
extern void		install_memlistptrs(void);
extern struct memlist *	fill_memlists(char *name, char *prop);

int boot_version = BO_VERSION;

#define	MAXARGS	8

struct bootops bootops;
extern char *systype;	/* set in filesystem specific library used */

struct bootcode {
	char    letter;
	short   bit;
} bootcode[] = {	/* see reboot.h */
	'a',    RB_ASKNAME,
	's',    RB_SINGLE,
	'i',    RB_INITNAME,
	'h',    RB_HALT,
	'b',    RB_NOBOOTRC,
	'd',    RB_DEBUG,
	'w',    RB_WRITABLE,
	'G',	RB_GDB,
	'c',	RB_CONFIG,
	'r',	RB_RECONFIG,
	'v',	RB_VERBOSE,
	0,	0
};


#define	skip_whitespc(cp) while (cp && (*cp == '\t' || *cp == '\n' || \
	*cp == '\r' || *cp == ' ')) cp++;
/*
 *  This routine is for V2+ proms only.  It assumes
 *  and inserts whitespace twixt all arguments.
 *
 *  We have 2 kinds of inputs to contend with:
 *	filename -options
 *		and
 *	-options
 *  This routine assumes buf is a ptr to sufficient space
 *  for all of the goings on here.
 */
void
v2_getargs(char *defname, char *buf)
{
	char *cp, *tp;

	tp = prom_bootargs();

	if (!tp || *tp == '\0') {
		strcpy(buf, defname);
		return;
	}

	skip_whitespc(tp);

	/*
	 * If we don't have an option indicator, then we
	 * already have our filename prepended. Check to
	 * see if the filename is "vmunix" - if it is, sneakily
	 * translate it to the default name.
	 */
	if (*tp && *tp != '-') {
		if (!strcmp(tp, "vmunix") || !strcmp(tp, "/vmunix"))
			(void) strcpy(buf, defname);
		else
			(void) strcpy(buf, tp);
		return;
	}

	/* else we have to insert it */

	cp = defname;	/* this used to be a for loop, but cstyle is buggy */
	while (cp && *cp)
		*buf++ = *cp++;

	if (*tp) {
		*buf++ = ' ';	/* whitspc separator */

		/* now copy in the rest of the bootargs, as they were */
		(void) strcpy(buf, tp);
	} else {
		*buf = '\0';
	}
}

/*
 *  Here we know everything we need except for the
 *  name of standalone we want to boot.
 *  This routine for V0/sunmon only.
 */
void
sunmon_getargs(char *defname, char *buf)
{
	struct bootparam *bp;
	char *cp;
	int i;
	extern char *strrchr(char *s, char c);

	bp = prom_bootparam();

	cp = bp->bp_argv[0];

	/*
	 * Since sunmon's consider the filename as part of the device
	 * string, we gotta strip it off to get at it.
	 */
	cp = strrchr(cp, ')');

	cp++;
	if (cp && *cp) {
		/*
		 * There's already a file in the bootparam
		 * so we use what the user wants .. UNLESS
		 * the name is 'vmunix' which we quietly
		 * translate to the default name anyway. Ick.
		 */
		if (!strcmp(cp, "vmunix") || !strcmp(cp, "/vmunix"))
			(void) strcpy(buf, defname);
		else
			(void) strcpy(buf, cp);
	} else {
		/*
		 * gotta roll our own anyway
		 */
		(void) strcpy(buf, defname);
	}

	for (i = 1; i < MAXARGS; i++) {
		/* see if we have any more args */
		cp = bp->bp_argv[i];

		/* if so, then insert blanks twixt them */
		if (cp && *cp) {
			(void) strcat(buf, " ");
			(void) strcat(buf, cp);
		}
	}
	return;
}

/*
 * Here are the bootops wrappers
 */
static int
bkern_open(struct bootops *bop, char *str, int flags)
{
	return (kern_open(str, flags));
}

static int
bkern_read(struct bootops *bop, int fd, caddr_t buf, u_int size)
{
	return (kern_read(fd, buf, size));
}

static int
bkern_lseek(struct bootops *bop, int filefd, off_t hi, off_t lo)
{
	return (kern_lseek(filefd, hi, lo));
}

static int
bkern_close(struct bootops *bop, int fd)
{
	return (kern_close(fd));
}

static caddr_t
bkern_resalloc(struct bootops *bop, caddr_t virthint, u_int size, int align)
{
	return (kern_resalloc(virthint, size, align));
}

static void bkern_free(struct bootops *bop, caddr_t virt, u_int size)
{}

static caddr_t
bkern_map(struct bootops *bop, caddr_t virt, int space, caddr_t phys,
    u_int size)
{
	return ((caddr_t)0);
}

static void
bkern_unmap(struct bootops *bop, caddr_t virt, u_int size)
{}

static void
bkern_killboot(struct bootops *bop)
{
	kern_killboot();
}

void
setup_bootops()
{
	bootops.bsys_version = boot_version;
	bootops.bsys_super = NULL;
	bootops.bsys_open = bkern_open;   /* set up function ptrs */
	bootops.bsys_read = bkern_read;
	bootops.bsys_seek = bkern_lseek;
	bootops.bsys_close = bkern_close;
	bootops.bsys_alloc = bkern_resalloc;
	bootops.bsys_free = bkern_free;	/* fake deallocator */
	bootops.bsys_map = bkern_map;		/* fake mapper */
	bootops.bsys_unmap = bkern_unmap;	/* fake unmapper */
	bootops.bsys_quiesce_io = bkern_killboot;
	bootops.bsys_getproplen = bgetproplen;
	bootops.bsys_getprop = bgetprop;
	bootops.bsys_nextprop = bnextprop;

	if (!memlistpage) /* paranoia runs rampant */
		prom_panic("\nMemlistpage not setup yet.");

	bootops.boot_mem = (struct bsys_mem *)memlistpage;

	update_memlist("memory", "available", &pfreelistp);
	update_memlist("virtual-memory", "available", &vfreelistp);

	dprintf("\nPhysinstalled: ");
	if (debug) print_memlist(pinstalledp);
	dprintf("\nPhysfree: ");
	if (debug) print_memlist(pfreelistp);
	dprintf("\nVirtfree: ");
	if (debug) print_memlist(vfreelistp);
}

void
install_memlistptrs(void)
{
	/* Actually install the list ptrs in the 1st 3 spots */
	/* Note that they are relative to the start of boot_mem */
	bootops.boot_mem->physinstalled = pinstalledp;
	bootops.boot_mem->physavail = pfreelistp;
	bootops.boot_mem->virtavail = vfreelistp;

	/* prob only need 1 page for now */
	bootops.boot_mem->extent = tablep - memlistpage;

	dprintf("physinstalled = %x\n", bootops.boot_mem->physinstalled);
	dprintf("physavail = %x\n", bootops.boot_mem->physavail);
	dprintf("virtavail = %x\n", bootops.boot_mem->virtavail);
	dprintf("extent = %x\n", bootops.boot_mem->extent);
}

/*
 *	A word of explanation is in order.
 *	This routine is meant to be called during
 *	boot_release(), when the kernel is trying
 *	to ascertain the current state of memory
 *	so that it can use a memlist to walk itself
 *	thru kvm_init().
 *	There are 3 stories to tell:
 *	SunMon:  We will have been keeping
 *		memlists for this prom all along,
 *		so we just export the internal list.
 *	V0:	Again, we have been keeping memlists
 *		for V0 all along, so we just export
 *		the internally-kept one.
 *	V2+:	For V2 and later (V2+) we need to
 *		reread the prom memlist structure
 *		since we have been making prom_alloc()'s
 *		fast and furious until now.  We just
 *		call fill_memlists() again to take
 *		another V2 snapshot of memory.
 */

void
update_memlist(char *name, char *prop, struct memlist **list)
{
	struct memlist *newlist;

	if (prom_getversion() > 0) {
	/* Just take another prom snapshot */
		*list = fill_memlists(name, prop);
	}
	install_memlistptrs();
	return;
}

/*
 *  This routine is meant to be called by the
 *  kernel to shut down all boot and prom activity.
 *  After this routine is called, PROM or boot IO is no
 *  longer possible, nor is memory allocation.
 */
void
kern_killboot()
{
	if (verbosemode) {
		dprintf("Entering boot_release()\n");
		dprintf("\nPhysinstalled: ");
		if (debug) print_memlist(pinstalledp);
		dprintf("\nPhysfree: ");
		if (debug) print_memlist(pfreelistp);
		dprintf("\nVirtfree: ");
		if (debug) print_memlist(vfreelistp);
	}
	if (debug) {
		printf("Calling quiesce_io()\n");
		prom_enter_mon();
	}

	/*
	 *  open and then close all network devices
	 *  must walk devtree for this
	 */
	silence_nets();

	/* close all open devices */
	closeall();

	/*
	 *  Now we take YAPS (yet another Prom snapshot) of
	 *  memory, just for safety sake.
	 */
	update_memlist("memory", "available", &pfreelistp);
	update_memlist("virtual-memory", "available", &vfreelistp);

	if (verbosemode) {
	dprintf("physinstalled = %x\n", bootops.boot_mem->physinstalled);
	dprintf("physavail = %x\n", bootops.boot_mem->physavail);
	dprintf("virtavail = %x\n", bootops.boot_mem->virtavail);
	dprintf("extent = %x\n", bootops.boot_mem->extent);
	dprintf("Leaving boot_release()\n");
	dprintf("Physinstalled: \n");
		if (debug) print_memlist(pinstalledp);
		dprintf("Physfree:\n");
		if (debug) print_memlist(pfreelistp);
		dprintf("Virtfree: \n");
		if (debug) print_memlist(vfreelistp);
	}

#ifdef DEBUG_MMU
	dump_mmu();
	prom_enter_mon();
#endif DEBUG_MMU
}

void
print_v2prommemlist(char *name, char *prop)
{
	struct avreg *buf;
	dnode_t node;
	pstack_t *stk;
	int i, len, links;
	dnode_t sp[OBP_STACKDEPTH];

	if (prom_getversion() <= 0) {
		return;
	}

	node = prom_nextnode(0);
	stk = prom_stack_init(sp, sizeof (sp));

	if ((node = prom_findnode_byname(node, name, stk)) != OBP_NONODE) {
		len = prom_getproplen(node, prop);
		buf = (struct avreg *)kmem_alloc(len);
		prom_getprop(node, prop, (char *)buf);

		links = len / sizeof (struct avreg);

		for (i = 0; i < links; i++)
			printf("addr=  0x%x, size= 0x%x\n",
				buf[i].start, buf[i].size);
	} else {
		printf("Error printing prom memlist.\n");
	}
	prom_stack_fini(stk);
}

/*
 * Parse command line to determine boot flags.  We create a
 * new string as a result of the parse which has our own
 * set of private flags removed.
 */
int
bootflags(register char *cp)
{
	register int i, boothowto = 0;
	static char buf[256];
	register char *op = buf;
	char *save_cp = cp;

	if (cp == NULL)
		return (0);

	/*
	 * skip over filename, if necessary
	 */
	while (*cp && *cp != '-')
		*op++ = *cp++;

	/*
	 * consume the bootflags, if any.
	 */
	if (*cp && *cp++ == '-') {
		while (*cp && *cp != ' ' && *cp != '\t') {
		if (*cp == 'V')
				verbosemode = 1;
			else if (*cp == 'n') {
				cache_state = 0;
		printf("Warning:  boot will not enable cache.\n");
			} else
				for (i = 0; bootcode[i].letter; i++) {
					if (*cp == bootcode[i].letter) {
						boothowto |= bootcode[i].bit;
						break;
					}
				}
			cp++;
		}
	} else
		return (0);

	/*
	 * Update the output string only with the bootflags we're
	 * *supposed* to pass on to the standalone.
	 */
	if (boothowto) {
		*op++ = '-';
		for (i = 0; bootcode[i].letter; i++)
			if (bootcode[i].bit & boothowto)
				*op++ = bootcode[i].letter;
	}

	/*
	 * Copy the rest of the string, if any..
	 */
	while (*op++ = *cp++)
		;

	/*
	 * Now copy the resulting buffer back onto the original. Sigh.
	 */
	(void) strcpy(save_cp, buf);

	return (boothowto);
}

void
set_cache_state(int cache_state)
{
	extern int vac;
	extern void sunm_turnon_cache();
	extern void sunm_cache_prog(caddr_t start, caddr_t end);
	extern char end[], _start[];

	if (vac && cache_state) {
		/* mark boot's pages as cacheable */
		sunm_cache_prog(_start, end);
		/* clear the tags and set the CACHE bit in sys enable reg */
		sunm_turnon_cache();
	}
}

/*
 * XXX	Some questionable stuff re: SCSI names someone needs
 *	to verify this stuff
 */
static struct devtab {
	u_int 	machtype;
	char 	*v0name;
	int	controller;
	int	unit;
	char 	*v2name;	/* the object of our desire */
} v0tov2tab[] = {

/* mach		name	ctlr	unit	v2name			*/

/*	The 4/110	*/

{SUN4_MACH_110,	"sd",	0,	0x0,	"/obio/ncr@210,a000000/sd@0,0"},
{SUN4_MACH_110,	"sd",	0,	0x1,	"/obio/ncr@210,a000000/sd@0,1"},
{SUN4_MACH_110,	"sd",	0,	0x8,	"/obio/ncr@210,a000000/sd@1,0"},
{SUN4_MACH_110,	"sd",	0,	0x9,	"/obio/ncr@210,a000000/sd@1,1"},
{SUN4_MACH_110,	"sd",	0,	0x10,	"/obio/ncr@210,a000000/sd@2,0"},
{SUN4_MACH_110,	"sd",	0,	0x11,	"/obio/ncr@210,a000000/sd@2,1"},
{SUN4_MACH_110,	"sd",	0,	0x18,	"/obio/ncr@210,a000000/sd@3,0"},
{SUN4_MACH_110,	"sd",	0,	0x20,	"/obio/ncr@210,a000000/sd@4,0"},
{SUN4_MACH_110,	"sd",	0,	0x28,	"/obio/ncr@210,a000000/sd@5,0"},
{SUN4_MACH_110,	"sd",	0,	0x30,	"/obio/ncr@210,a000000/sd@6,0"},

{SUN4_MACH_110,	"ie",	0,	0,	"/obio/ie@210,f6000000"	},

/*	The 4/260	*/

{SUN4_MACH_260,	"sd", 	0,	0x0,	"/vme/ncr@3d,200000/sd@0,0"},
{SUN4_MACH_260, "sd",	0,	0x1,	"/vme/ncr@3d,200000/sd@0,1"},
{SUN4_MACH_260,	"sd", 	0,	0x8,	"/vme/ncr@3d,200000/sd@1,0"},
{SUN4_MACH_260, "sd",	0,	0x9,	"/vme/ncr@3d,200000/sd@1,1"},
{SUN4_MACH_260,	"sd", 	0,	0x10,	"/vme/ncr@3d,200000/sd@2,0"},
{SUN4_MACH_260, "sd",	0,	0x11,	"/vme/ncr@3d,200000/sd@2,1"},
{SUN4_MACH_260,	"sd", 	0,	0x18,	"/vme/ncr@3d,200000/sd@3,0"},
{SUN4_MACH_260, "sd",	0,	0x20,	"/vme/ncr@3d,200000/sd@4,0"},
{SUN4_MACH_260,	"sd",	0,	0x28,	"/vme/ncr@3d,200000/sd@5,0"},
{SUN4_MACH_260, "sd",	0,	0x30,	"/vme/ncr@3d,200000/sd@6,0"},

{SUN4_MACH_260,	"sd", 	1,	0x0,	"/vme/ncr@3d,204000/sd@0,0"},
{SUN4_MACH_260,	"sd",	1,	0x1,	"/vme/ncr@3d,204000/sd@0,1"},
{SUN4_MACH_260,	"sd", 	1,	0x8,	"/vme/ncr@3d,204000/sd@1,0"},
{SUN4_MACH_260, "sd",	1,	0x9,	"/vme/ncr@3d,204000/sd@1,1"},
{SUN4_MACH_260,	"sd", 	1,	0x10,	"/vme/ncr@3d,204000/sd@2,0"},
{SUN4_MACH_260, "sd",	1,	0x11,	"/vme/ncr@3d,204000/sd@2,1"},
{SUN4_MACH_260,	"sd", 	1,	0x18,	"/vme/ncr@3d,204000/sd@3,0"},
{SUN4_MACH_260,	"sd", 	1,	0x20,	"/vme/ncr@3d,204000/sd@4,0"},
{SUN4_MACH_260,	"sd", 	1,	0x28,	"/vme/ncr@3d,204000/sd@5,0"},
{SUN4_MACH_260,	"sd", 	1,	0x30,	"/vme/ncr@3d,204000/sd@6,0"},

{SUN4_MACH_260,	"sd", 	2,	0x0,	"/vme/ncr@3d,208000/sd@0,0"},
{SUN4_MACH_260, "sd",	2,	0x1,	"/vme/ncr@3d,208000/sd@0,1"},
{SUN4_MACH_260,	"sd", 	2,	0x8,	"/vme/ncr@3d,208000/sd@1,0"},
{SUN4_MACH_260, "sd",	2,	0x9,	"/vme/ncr@3d,208000/sd@1,1"},
{SUN4_MACH_260,	"sd", 	2,	0x10,	"/vme/ncr@3d,208000/sd@2,0"},
{SUN4_MACH_260, "sd",	2,	0x11,	"/vme/ncr@3d,208000/sd@2,1"},
{SUN4_MACH_260,	"sd", 	2,	0x18,	"/vme/ncr@3d,208000/sd@3,0"},
{SUN4_MACH_260,	"sd", 	2,	0x20,	"/vme/ncr@3d,208000/sd@4,0"},
{SUN4_MACH_260,	"sd", 	2,	0x28,	"/vme/ncr@3d,208000/sd@5,0"},
{SUN4_MACH_260,	"sd", 	2,	0x30,	"/vme/ncr@3d,208000/sd@6,0"},

{SUN4_MACH_260,	"xd", 	0,	0,	"/vme/xdc@6d,ee80/xd@0,0"},
{SUN4_MACH_260,	"xd", 	0,	1,	"/vme/xdc@6d,ee80/xd@1,0"},
{SUN4_MACH_260,	"xd", 	0,	2,	"/vme/xdc@6d,ee80/xd@2,0"},
{SUN4_MACH_260,	"xd", 	0,	3,	"/vme/xdc@6d,ee80/xd@3,0"},

{SUN4_MACH_260,	"xd", 	1,	0,	"/vme/xdc@6d,ee90/xd@0,0"},
{SUN4_MACH_260,	"xd", 	1,	1,	"/vme/xdc@6d,ee90/xd@1,0"},
{SUN4_MACH_260,	"xd", 	1,	2,	"/vme/xdc@6d,ee90/xd@2,0"},
{SUN4_MACH_260,	"xd", 	1,	3,	"/vme/xdc@6d,ee90/xd@3,0"},

{SUN4_MACH_260,	"xd", 	2,	0,	"/vme/xdc@6d,eea0/xd@0,0"},
{SUN4_MACH_260,	"xd", 	2,	1,	"/vme/xdc@6d,eea0/xd@1,0"},
{SUN4_MACH_260,	"xd", 	2,	2,	"/vme/xdc@6d,eea0/xd@2,0"},
{SUN4_MACH_260,	"xd", 	2,	3,	"/vme/xdc@6d,eea0/xd@3,0"},

{SUN4_MACH_260,	"xd", 	3,	0,	"/vme/xdc@6d,eeb0/xd@0,0"},
{SUN4_MACH_260,	"xd", 	3,	1,	"/vme/xdc@6d,eeb0/xd@1,0"},
{SUN4_MACH_260,	"xd", 	3,	2,	"/vme/xdc@6d,eeb0/xd@2,0"},
{SUN4_MACH_260,	"xd", 	3,	3,	"/vme/xdc@6d,eeb0/xd@3,0"},

{SUN4_MACH_260,	"xy",	0,	0,	"/vme/xyc@2d,ee40/xy@0,0"},
{SUN4_MACH_260,	"xy",	0,	1,	"/vme/xyc@2d,ee40/xy@1,0"},
{SUN4_MACH_260,	"xy",	1,	0,	"/vme/xyc@2d,ee48/xy@0,0"},
{SUN4_MACH_260,	"xy",	1,	1,	"/vme/xyc@2d,ee48/xy@1,0"},

{SUN4_MACH_260,	"ie",	0,	0,	"/obio/ie@210,f6000000"},

/*	The 4/330	*/

{SUN4_MACH_330,	"sd",	0,	0x0,	"/obio/esp@210,fa000000/sd@0,0"},
{SUN4_MACH_330, "sd",	0,	0x1,	"/obio/esp@210,fa000000/sd@0,1"},
{SUN4_MACH_330,	"sd",	0,	0x8,	"/obio/esp@210,fa000000/sd@1,0"},
{SUN4_MACH_330, "sd",	0,	0x9,	"/obio/esp@210,fa000000/sd@1,1"},
{SUN4_MACH_330,	"sd",	0,	0x10,	"/obio/esp@210,fa000000/sd@2,0"},
{SUN4_MACH_330, "sd",	0,	0x11,	"/obio/esp@210,fa000000/sd@2,1"},
{SUN4_MACH_330,	"sd",	0,	0x18,	"/obio/esp@210,fa000000/sd@3,0"},
{SUN4_MACH_330,	"sd",	0,	0x20,	"/obio/esp@210,fa000000/sd@4,0"},
{SUN4_MACH_330,	"sd",	0,	0x28,	"/obio/esp@210,fa000000/sd@5,0"},
{SUN4_MACH_330,	"sd",	0,	0x30,	"/obio/esp@210,fa000000/sd@6,0"},

{SUN4_MACH_330,	"sd", 	1,	0x0,	"/vme/ncr@3d,200000/sd@0,0"},
{SUN4_MACH_330, "sd",	1,	0x1,	"/vme/ncr@3d,200000/sd@0,1"},
{SUN4_MACH_330,	"sd", 	1,	0x8,	"/vme/ncr@3d,200000/sd@1,0"},
{SUN4_MACH_330, "sd",	1,	0x9,	"/vme/ncr@3d,200000/sd@1,1"},
{SUN4_MACH_330,	"sd", 	1,	0x10,	"/vme/ncr@3d,200000/sd@2,0"},
{SUN4_MACH_330, "sd",	1,	0x11,	"/vme/ncr@3d,200000/sd@2,1"},
{SUN4_MACH_330,	"sd", 	1,	0x18,	"/vme/ncr@3d,200000/sd@3,0"},
{SUN4_MACH_330, "sd",	1,	0x20,	"/vme/ncr@3d,200000/sd@4,0"},
{SUN4_MACH_330,	"sd",	1,	0x28,	"/vme/ncr@3d,200000/sd@5,0"},
{SUN4_MACH_330, "sd",	1,	0x30,	"/vme/ncr@3d,200000/sd@6,0"},

{SUN4_MACH_330,	"sd", 	2,	0x0,	"/vme/ncr@3d,204000/sd@0,0"},
{SUN4_MACH_330,	"sd",	2,	0x1,	"/vme/ncr@3d,204000/sd@0,1"},
{SUN4_MACH_330,	"sd", 	2,	0x8,	"/vme/ncr@3d,204000/sd@1,0"},
{SUN4_MACH_330, "sd",	2,	0x9,	"/vme/ncr@3d,204000/sd@1,1"},
{SUN4_MACH_330,	"sd", 	2,	0x10,	"/vme/ncr@3d,204000/sd@2,0"},
{SUN4_MACH_330, "sd",	2,	0x11,	"/vme/ncr@3d,204000/sd@2,1"},
{SUN4_MACH_330,	"sd", 	2,	0x18,	"/vme/ncr@3d,204000/sd@3,0"},
{SUN4_MACH_330,	"sd", 	2,	0x20,	"/vme/ncr@3d,204000/sd@4,0"},
{SUN4_MACH_330,	"sd", 	2,	0x28,	"/vme/ncr@3d,204000/sd@5,0"},
{SUN4_MACH_330,	"sd", 	2,	0x30,	"/vme/ncr@3d,204000/sd@6,0"},

/* Can we really boot off the fourth SCSI controller? */

{SUN4_MACH_330,	"sd", 	3,	0x0,	"/vme/ncr@3d,208000/sd@0,0"},
{SUN4_MACH_330, "sd",	3,	0x1,	"/vme/ncr@3d,208000/sd@0,1"},
{SUN4_MACH_330,	"sd", 	3,	0x8,	"/vme/ncr@3d,208000/sd@1,0"},
{SUN4_MACH_330, "sd",	3,	0x9,	"/vme/ncr@3d,208000/sd@1,1"},
{SUN4_MACH_330,	"sd", 	3,	0x10,	"/vme/ncr@3d,208000/sd@2,0"},
{SUN4_MACH_330, "sd",	3,	0x11,	"/vme/ncr@3d,208000/sd@2,1"},
{SUN4_MACH_330,	"sd", 	3,	0x18,	"/vme/ncr@3d,208000/sd@3,0"},
{SUN4_MACH_330,	"sd", 	3,	0x20,	"/vme/ncr@3d,208000/sd@4,0"},
{SUN4_MACH_330,	"sd", 	3,	0x28,	"/vme/ncr@3d,208000/sd@5,0"},
{SUN4_MACH_330,	"sd", 	3,	0x30,	"/vme/ncr@3d,208000/sd@6,0"},

{SUN4_MACH_330,	"xd", 	0,	0,	"/vme/xdc@6d,ee80/xd@0,0"},
{SUN4_MACH_330,	"xd", 	0,	1,	"/vme/xdc@6d,ee80/xd@1,0"},
{SUN4_MACH_330,	"xd", 	0,	2,	"/vme/xdc@6d,ee80/xd@2,0"},
{SUN4_MACH_330,	"xd", 	0,	3,	"/vme/xdc@6d,ee80/xd@3,0"},

{SUN4_MACH_330,	"xd", 	1,	0,	"/vme/xdc@6d,ee90/xd@0,0"},
{SUN4_MACH_330,	"xd", 	1,	1,	"/vme/xdc@6d,ee90/xd@1,0"},
{SUN4_MACH_330,	"xd", 	1,	2,	"/vme/xdc@6d,ee90/xd@2,0"},
{SUN4_MACH_330,	"xd", 	1,	3,	"/vme/xdc@6d,ee90/xd@3,0"},

{SUN4_MACH_330,	"xd", 	2,	0,	"/vme/xdc@6d,eea0/xd@0,0"},
{SUN4_MACH_330,	"xd", 	2,	1,	"/vme/xdc@6d,eea0/xd@1,0"},
{SUN4_MACH_330,	"xd", 	2,	2,	"/vme/xdc@6d,eea0/xd@2,0"},
{SUN4_MACH_330,	"xd", 	2,	3,	"/vme/xdc@6d,eea0/xd@3,0"},

{SUN4_MACH_330,	"xd", 	3,	0,	"/vme/xdc@6d,eeb0/xd@0,0"},
{SUN4_MACH_330,	"xd", 	3,	1,	"/vme/xdc@6d,eeb0/xd@1,0"},
{SUN4_MACH_330,	"xd", 	3,	2,	"/vme/xdc@6d,eeb0/xd@2,0"},
{SUN4_MACH_330,	"xd", 	3,	3,	"/vme/xdc@6d,eeb0/xd@3,0"},

{SUN4_MACH_330,	"xy",	0,	0,	"/vme/xyc@2d,ee40/xy@0,0"},
{SUN4_MACH_330,	"xy",	0,	1,	"/vme/xyc@2d,ee40/xy@1,0"},
{SUN4_MACH_330,	"xy",	1,	0,	"/vme/xyc@2d,ee48/xy@0,0"},
{SUN4_MACH_330,	"xy",	1,	1,	"/vme/xyc@2d,ee48/xy@1,0"},

{SUN4_MACH_330, "id",	0,	0, "/vme/pn@4d,1080000/ipi3sc@0,0/id@0,0"},
{SUN4_MACH_330, "id",	0,	1, "/vme/pn@4d,1080000/ipi3sc@0,0/id@1,0"},
{SUN4_MACH_330, "id",	0,	2, "/vme/pn@4d,1080000/ipi3sc@0,0/id@2,0"},
{SUN4_MACH_330, "id",	0,	3, "/vme/pn@4d,1080000/ipi3sc@0,0/id@3,0"},
{SUN4_MACH_330, "id",	0,	4, "/vme/pn@4d,1080000/ipi3sc@0,0/id@4,0"},
{SUN4_MACH_330, "id",	0,	5, "/vme/pn@4d,1080000/ipi3sc@0,0/id@5,0"},
{SUN4_MACH_330, "id",	0,	6, "/vme/pn@4d,1080000/ipi3sc@0,0/id@6,0"},
{SUN4_MACH_330, "id",	0,	7, "/vme/pn@4d,1080000/ipi3sc@0,0/id@7,0"},

{SUN4_MACH_330, "id",	1,	0, "/vme/pn@4d,1080000/ipi3sc@1,0/id@0,0"},
{SUN4_MACH_330, "id",	1,	1, "/vme/pn@4d,1080000/ipi3sc@1,0/id@1,0"},
{SUN4_MACH_330, "id",	1,	2, "/vme/pn@4d,1080000/ipi3sc@1,0/id@2,0"},
{SUN4_MACH_330, "id",	1,	3, "/vme/pn@4d,1080000/ipi3sc@1,0/id@3,0"},
{SUN4_MACH_330, "id",	1,	4, "/vme/pn@4d,1080000/ipi3sc@1,0/id@4,0"},
{SUN4_MACH_330, "id",	1,	5, "/vme/pn@4d,1080000/ipi3sc@1,0/id@5,0"},
{SUN4_MACH_330, "id",	1,	6, "/vme/pn@4d,1080000/ipi3sc@1,0/id@6,0"},
{SUN4_MACH_330, "id",	1,	7, "/vme/pn@4d,1080000/ipi3sc@1,0/id@7,0"},

{SUN4_MACH_330, "id",	2,	0, "/vme/pn@4d,1080000/ipi3sc@2,0/id@0,0"},
{SUN4_MACH_330, "id",	2,	1, "/vme/pn@4d,1080000/ipi3sc@2,0/id@1,0"},
{SUN4_MACH_330, "id",	2,	2, "/vme/pn@4d,1080000/ipi3sc@2,0/id@2,0"},
{SUN4_MACH_330, "id",	2,	3, "/vme/pn@4d,1080000/ipi3sc@2,0/id@3,0"},
{SUN4_MACH_330, "id",	2,	4, "/vme/pn@4d,1080000/ipi3sc@2,0/id@4,0"},
{SUN4_MACH_330, "id",	2,	5, "/vme/pn@4d,1080000/ipi3sc@2,0/id@5,0"},
{SUN4_MACH_330, "id",	2,	6, "/vme/pn@4d,1080000/ipi3sc@2,0/id@6,0"},
{SUN4_MACH_330, "id",	2,	7, "/vme/pn@4d,1080000/ipi3sc@2,0/id@7,0"},

{SUN4_MACH_330, "id",	3,	0, "/vme/pn@4d,1080000/ipi3sc@3,0/id@0,0"},
{SUN4_MACH_330, "id",	3,	1, "/vme/pn@4d,1080000/ipi3sc@3,0/id@1,0"},
{SUN4_MACH_330, "id",	3,	2, "/vme/pn@4d,1080000/ipi3sc@3,0/id@2,0"},
{SUN4_MACH_330, "id",	3,	3, "/vme/pn@4d,1080000/ipi3sc@3,0/id@3,0"},
{SUN4_MACH_330, "id",	3,	4, "/vme/pn@4d,1080000/ipi3sc@3,0/id@4,0"},
{SUN4_MACH_330, "id",	3,	5, "/vme/pn@4d,1080000/ipi3sc@3,0/id@5,0"},
{SUN4_MACH_330, "id",	3,	6, "/vme/pn@4d,1080000/ipi3sc@3,0/id@6,0"},
{SUN4_MACH_330, "id",	3,	7, "/vme/pn@4d,1080000/ipi3sc@3,0/id@7,0"},

{SUN4_MACH_330, "id",	4,	0, "/vme/pn@4d,1080000/ipi3sc@4,0/id@0,0"},
{SUN4_MACH_330, "id",	4,	1, "/vme/pn@4d,1080000/ipi3sc@4,0/id@1,0"},
{SUN4_MACH_330, "id",	4,	2, "/vme/pn@4d,1080000/ipi3sc@4,0/id@2,0"},
{SUN4_MACH_330, "id",	4,	3, "/vme/pn@4d,1080000/ipi3sc@4,0/id@3,0"},
{SUN4_MACH_330, "id",	4,	4, "/vme/pn@4d,1080000/ipi3sc@4,0/id@4,0"},
{SUN4_MACH_330, "id",	4,	5, "/vme/pn@4d,1080000/ipi3sc@4,0/id@5,0"},
{SUN4_MACH_330, "id",	4,	6, "/vme/pn@4d,1080000/ipi3sc@4,0/id@6,0"},
{SUN4_MACH_330, "id",	4,	7, "/vme/pn@4d,1080000/ipi3sc@4,0/id@7,0"},

{SUN4_MACH_330,	"le",	0,	0,	"/obio/le@210,f9000000"},

/*	The 4/470 and 4/490	*/

{SUN4_MACH_470,	"sd", 	0,	0x0,	"/vme/ncr@3d,200000/sd@0,0"},
{SUN4_MACH_470, "sd",	0,	0x1,	"/vme/ncr@3d,200000/sd@0,1"},
{SUN4_MACH_470,	"sd", 	0,	0x8,	"/vme/ncr@3d,200000/sd@1,0"},
{SUN4_MACH_470, "sd",	0,	0x9,	"/vme/ncr@3d,200000/sd@1,1"},
{SUN4_MACH_470,	"sd", 	0,	0x10,	"/vme/ncr@3d,200000/sd@2,0"},
{SUN4_MACH_470, "sd",	0,	0x11,	"/vme/ncr@3d,200000/sd@2,1"},
{SUN4_MACH_470,	"sd", 	0,	0x18,	"/vme/ncr@3d,200000/sd@3,0"},
{SUN4_MACH_470, "sd",	0,	0x20,	"/vme/ncr@3d,200000/sd@4,0"},
{SUN4_MACH_470,	"sd",	0,	0x28,	"/vme/ncr@3d,200000/sd@5,0"},
{SUN4_MACH_470, "sd",	0,	0x30,	"/vme/ncr@3d,200000/sd@6,0"},

{SUN4_MACH_470,	"sd", 	1,	0x0,	"/vme/ncr@3d,204000/sd@0,0"},
{SUN4_MACH_470,	"sd",	1,	0x1,	"/vme/ncr@3d,204000/sd@0,1"},
{SUN4_MACH_470,	"sd", 	1,	0x8,	"/vme/ncr@3d,204000/sd@1,0"},
{SUN4_MACH_470, "sd",	1,	0x9,	"/vme/ncr@3d,204000/sd@1,1"},
{SUN4_MACH_470,	"sd", 	1,	0x10,	"/vme/ncr@3d,204000/sd@2,0"},
{SUN4_MACH_470, "sd",	1,	0x11,	"/vme/ncr@3d,204000/sd@2,1"},
{SUN4_MACH_470,	"sd", 	1,	0x18,	"/vme/ncr@3d,204000/sd@3,0"},
{SUN4_MACH_470,	"sd", 	1,	0x20,	"/vme/ncr@3d,204000/sd@4,0"},
{SUN4_MACH_470,	"sd", 	1,	0x28,	"/vme/ncr@3d,204000/sd@5,0"},
{SUN4_MACH_470,	"sd", 	1,	0x30,	"/vme/ncr@3d,204000/sd@6,0"},

{SUN4_MACH_470,	"sd", 	2,	0x0,	"/vme/ncr@3d,208000/sd@0,0"},
{SUN4_MACH_470, "sd",	2,	0x1,	"/vme/ncr@3d,208000/sd@0,1"},
{SUN4_MACH_470,	"sd", 	2,	0x8,	"/vme/ncr@3d,208000/sd@1,0"},
{SUN4_MACH_470, "sd",	2,	0x9,	"/vme/ncr@3d,208000/sd@1,1"},
{SUN4_MACH_470,	"sd", 	2,	0x10,	"/vme/ncr@3d,208000/sd@2,0"},
{SUN4_MACH_470, "sd",	2,	0x11,	"/vme/ncr@3d,208000/sd@2,1"},
{SUN4_MACH_470,	"sd", 	2,	0x18,	"/vme/ncr@3d,208000/sd@3,0"},
{SUN4_MACH_470,	"sd", 	2,	0x20,	"/vme/ncr@3d,208000/sd@4,0"},
{SUN4_MACH_470,	"sd", 	2,	0x28,	"/vme/ncr@3d,208000/sd@5,0"},
{SUN4_MACH_470,	"sd", 	2,	0x30,	"/vme/ncr@3d,208000/sd@6,0"},

{SUN4_MACH_470,	"xd", 	0,	0,	"/vme/xdc@6d,ee80/xd@0,0"},
{SUN4_MACH_470,	"xd", 	0,	1,	"/vme/xdc@6d,ee80/xd@1,0"},
{SUN4_MACH_470,	"xd", 	0,	2,	"/vme/xdc@6d,ee80/xd@2,0"},
{SUN4_MACH_470,	"xd", 	0,	3,	"/vme/xdc@6d,ee80/xd@3,0"},

{SUN4_MACH_470,	"xd", 	1,	0,	"/vme/xdc@6d,ee90/xd@0,0"},
{SUN4_MACH_470,	"xd", 	1,	1,	"/vme/xdc@6d,ee90/xd@1,0"},
{SUN4_MACH_470,	"xd", 	1,	2,	"/vme/xdc@6d,ee90/xd@2,0"},
{SUN4_MACH_470,	"xd", 	1,	3,	"/vme/xdc@6d,ee90/xd@3,0"},

{SUN4_MACH_470,	"xd", 	2,	0,	"/vme/xdc@6d,eea0/xd@0,0"},
{SUN4_MACH_470,	"xd", 	2,	1,	"/vme/xdc@6d,eea0/xd@1,0"},
{SUN4_MACH_470,	"xd", 	2,	2,	"/vme/xdc@6d,eea0/xd@2,0"},
{SUN4_MACH_470,	"xd", 	2,	3,	"/vme/xdc@6d,eea0/xd@3,0"},

{SUN4_MACH_470,	"xd", 	3,	0,	"/vme/xdc@6d,eeb0/xd@0,0"},
{SUN4_MACH_470,	"xd", 	3,	1,	"/vme/xdc@6d,eeb0/xd@1,0"},
{SUN4_MACH_470,	"xd", 	3,	2,	"/vme/xdc@6d,eeb0/xd@2,0"},
{SUN4_MACH_470,	"xd", 	3,	3,	"/vme/xdc@6d,eeb0/xd@3,0"},

{SUN4_MACH_470,	"xy",	0,	0,	"/vme/xyc@2d,ee40/xy@0,0"},
{SUN4_MACH_470,	"xy",	0,	1,	"/vme/xyc@2d,ee40/xy@1,0"},
{SUN4_MACH_470,	"xy",	1,	0,	"/vme/xyc@2d,ee48/xy@0,0"},
{SUN4_MACH_470,	"xy",	1,	1,	"/vme/xyc@2d,ee48/xy@1,0"},

/*
 * Though these names are actually for the sun4/4XX machine, they are
 * designed to look like the names built into the OBP of the 4/6XX machines.
 */

{SUN4_MACH_470, "id",	0,	0, "/vme/pn@4d,1080000/ipi3sc@0,0/id@0,0"},
{SUN4_MACH_470, "id",	0,	1, "/vme/pn@4d,1080000/ipi3sc@0,0/id@1,0"},
{SUN4_MACH_470, "id",	0,	2, "/vme/pn@4d,1080000/ipi3sc@0,0/id@2,0"},
{SUN4_MACH_470, "id",	0,	3, "/vme/pn@4d,1080000/ipi3sc@0,0/id@3,0"},
{SUN4_MACH_470, "id",	0,	4, "/vme/pn@4d,1080000/ipi3sc@0,0/id@4,0"},
{SUN4_MACH_470, "id",	0,	5, "/vme/pn@4d,1080000/ipi3sc@0,0/id@5,0"},
{SUN4_MACH_470, "id",	0,	6, "/vme/pn@4d,1080000/ipi3sc@0,0/id@6,0"},
{SUN4_MACH_470, "id",	0,	7, "/vme/pn@4d,1080000/ipi3sc@0,0/id@7,0"},

{SUN4_MACH_470, "id",	1,	0, "/vme/pn@4d,1080000/ipi3sc@1,0/id@0,0"},
{SUN4_MACH_470, "id",	1,	1, "/vme/pn@4d,1080000/ipi3sc@1,0/id@1,0"},
{SUN4_MACH_470, "id",	1,	2, "/vme/pn@4d,1080000/ipi3sc@1,0/id@2,0"},
{SUN4_MACH_470, "id",	1,	3, "/vme/pn@4d,1080000/ipi3sc@1,0/id@3,0"},
{SUN4_MACH_470, "id",	1,	4, "/vme/pn@4d,1080000/ipi3sc@1,0/id@4,0"},
{SUN4_MACH_470, "id",	1,	5, "/vme/pn@4d,1080000/ipi3sc@1,0/id@5,0"},
{SUN4_MACH_470, "id",	1,	6, "/vme/pn@4d,1080000/ipi3sc@1,0/id@6,0"},
{SUN4_MACH_470, "id",	1,	7, "/vme/pn@4d,1080000/ipi3sc@1,0/id@7,0"},

{SUN4_MACH_470, "id",	2,	0, "/vme/pn@4d,1080000/ipi3sc@2,0/id@0,0"},
{SUN4_MACH_470, "id",	2,	1, "/vme/pn@4d,1080000/ipi3sc@2,0/id@1,0"},
{SUN4_MACH_470, "id",	2,	2, "/vme/pn@4d,1080000/ipi3sc@2,0/id@2,0"},
{SUN4_MACH_470, "id",	2,	3, "/vme/pn@4d,1080000/ipi3sc@2,0/id@3,0"},
{SUN4_MACH_470, "id",	2,	4, "/vme/pn@4d,1080000/ipi3sc@2,0/id@4,0"},
{SUN4_MACH_470, "id",	2,	5, "/vme/pn@4d,1080000/ipi3sc@2,0/id@5,0"},
{SUN4_MACH_470, "id",	2,	6, "/vme/pn@4d,1080000/ipi3sc@2,0/id@6,0"},
{SUN4_MACH_470, "id",	2,	7, "/vme/pn@4d,1080000/ipi3sc@2,0/id@7,0"},

{SUN4_MACH_470, "id",	3,	0, "/vme/pn@4d,1080000/ipi3sc@3,0/id@0,0"},
{SUN4_MACH_470, "id",	3,	1, "/vme/pn@4d,1080000/ipi3sc@3,0/id@1,0"},
{SUN4_MACH_470, "id",	3,	2, "/vme/pn@4d,1080000/ipi3sc@3,0/id@2,0"},
{SUN4_MACH_470, "id",	3,	3, "/vme/pn@4d,1080000/ipi3sc@3,0/id@3,0"},
{SUN4_MACH_470, "id",	3,	4, "/vme/pn@4d,1080000/ipi3sc@3,0/id@4,0"},
{SUN4_MACH_470, "id",	3,	5, "/vme/pn@4d,1080000/ipi3sc@3,0/id@5,0"},
{SUN4_MACH_470, "id",	3,	6, "/vme/pn@4d,1080000/ipi3sc@3,0/id@6,0"},
{SUN4_MACH_470, "id",	3,	7, "/vme/pn@4d,1080000/ipi3sc@3,0/id@7,0"},

{SUN4_MACH_470, "id",	4,	0, "/vme/pn@4d,1080000/ipi3sc@4,0/id@0,0"},
{SUN4_MACH_470, "id",	4,	1, "/vme/pn@4d,1080000/ipi3sc@4,0/id@1,0"},
{SUN4_MACH_470, "id",	4,	2, "/vme/pn@4d,1080000/ipi3sc@4,0/id@2,0"},
{SUN4_MACH_470, "id",	4,	3, "/vme/pn@4d,1080000/ipi3sc@4,0/id@3,0"},
{SUN4_MACH_470, "id",	4,	4, "/vme/pn@4d,1080000/ipi3sc@4,0/id@4,0"},
{SUN4_MACH_470, "id",	4,	5, "/vme/pn@4d,1080000/ipi3sc@4,0/id@5,0"},
{SUN4_MACH_470, "id",	4,	6, "/vme/pn@4d,1080000/ipi3sc@4,0/id@6,0"},
{SUN4_MACH_470, "id",	4,	7, "/vme/pn@4d,1080000/ipi3sc@4,0/id@7,0"},

{SUN4_MACH_470,	"ie",	0,	0,	"/obio/ie@210,f6000000"},

{ 0,		"",	0,	0,	"",		}
};

static char buf[OBP_MAXDEVNAME];

/*
 *  This routine will conz up a name from a V0 PROM which
 *  the kernel can understand as a V2 name.
 *  As long as the kernel gets its device
 *  path from boot, this routine is really only needed by boot.
 */
char *
translate_v0tov2(char *name)
{
	int i;
	int mach;
	struct bootparam *bp = prom_bootparam();
	char tmp[4];

	/* this must have been setup previously by some impl code */

	extern short cputype;

	switch (prom_getversion()) {

	case SUNMON_ROMVEC_VERSION:
		mach = cputype & CPU_MACH;
	/* Grunt.  Table lookup.  Pure and simple.  */
		for (i = 0; v0tov2tab[i].machtype; i++)
			if ((mach == v0tov2tab[i].machtype) &&
			    (!strncmp(name, v0tov2tab[i].v0name, 2)) &&
			    (bp->bp_ctlr == v0tov2tab[i].controller) &&
			    (bp->bp_unit == v0tov2tab[i].unit))  {

#define	v0n  v0tov2tab[i].v0name
#define v2n  v0tov2tab[i].v2name

				if (strcmp(v0n, "ie") == 0 ||
				    strcmp(v0n, "le") == 0)
					strcpy(buf, v2n);
				else
				  	sprintf(buf, "%s:%c", v2n,
						bp->bp_part + 'a');
#undef v0n
#undef v2n
				dprintf("boot_dev_name: '%s'\n", buf);
				return (buf);
			}
		return ((char *)0);

	case OBP_V0_ROMVEC_VERSION:
		if (strncmp(name, "sd", 2) == 0) {
			static char targs[] = "31204567";
			dnode_t opt_node;
			dnode_t sp[OBP_STACKDEPTH];
			pstack_t *stk;

			if ((cputype & CPU_ARCH) == SUN4E_ARCH)
				strcpy(targs, "01234567");

			stk = prom_stack_init(sp, sizeof (sp));
			opt_node = prom_findnode_byname(prom_nextnode(0),
			    "options", stk);
			prom_stack_fini(stk);
			if (prom_getproplen(opt_node, "sd-targets") > 0)
				prom_getprop(opt_node, "sd-targets", targs);
			dprintf("sd-targets is '%s'\n", targs);
			sprintf(buf,
			    "/sbus@1,f%c000000/esp@0,800000/sd@%c,0:%c",
			    (cputype & CPU_ARCH) == SUN4E_ARCH ? '0' : '8',
			    targs[bp->bp_unit], bp->bp_part + 'a');
			dprintf("boot_dev_name: '%s'\n", buf);
			return (buf);
		} else if (strncmp(name, "le", 2) == 0) {
			if ((cputype & CPU_ARCH) == SUN4E_ARCH)
				strcpy(buf, "/sbus@1,f0000000/le@0,c00000");
			else
				strcpy(buf, "/sbus@1,f8000000/le@0,c00000");
			dprintf("boot_dev_name: '%s'\n", buf);
			return (buf);
		} else {
			printf("boot device '%c%c' not supported by V0 OBP.\n",
			    *name, *(name+1));
			return ((char *)0);
		}

	case OBP_V2_ROMVEC_VERSION:
	case OBP_V3_ROMVEC_VERSION:
		prom_panic("Should not find V0 name on this machine");

	default:
		prom_panic("Bad romvec version");
	}

}
