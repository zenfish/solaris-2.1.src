/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)boot.c	1.31	92/07/14 SMI"

#include <sys/types.h>
#include <sys/promif.h>
#include <sys/comvec.h>
#include <sys/fs/ufs_fsdir.h>
#include <sys/fcntl.h>
#include <sys/reboot.h>
#include <sys/bootconf.h>

#ifdef DEBUG
static int	debug = 1;
#define	HALTBOOT
#else DEBUG
#define	debug  0
#endif DEBUG

#define	dprintf		if (debug) printf
#define	SUCCESS		0
#define FAILURE		-1

/*
 * The file system is divided into blocks of usually 8K each.
 * Each block would then hold 16 sectors of 512 bytes each.
 * Sector zero is reserved for the label.
 * Sectors 1 through 15 are reserved for the boot block program.
 */


/*
 *  These variables should be declared as pointers (and init'd
 *  as such, if you wish) so that the boot getprop code works right.
 */
char	*kernname = "/kernel/unix";
char	*my_own_name = "boot";
char    *v2path, *v2args;

int	boothowto = 0;
int 	verbosemode = 0;

/* 
 *  We enable the cache by default
 *  but boot -n will leave it alone...
 *  that is, we use whatever state the PROM left it in.
 */
int	cache_state = 1;
char    filename[MAXNAMLEN];
char	filename2[MAXNAMLEN];

extern int		(*readfile(int fd, int print))();
extern int 		mountroot(caddr_t devpath);
extern struct memlist 	*fill_memlists(caddr_t name, caddr_t prop);
extern void		get_filename(char *str, char *filename);
extern void		closeall(void);
extern int		bootflags(char *s);
extern void		setup_bootops(void);

/*  These are the various memory lists */
struct memlist 	*pfreelistp, /* physmem available */
		*vfreelistp, /* virtmem available */
		*pinstalledp;   /* physmem installed */

#define	MAXARGS		8

/*
 * Reads in the standalone (client) program and jumps to it.  If this
 * attempt fails, prints "boot failed" and returns to its caller.
 *
 * It will try to determine if it is loading a Unix file by
 * looking at what should be the magic number.  If it makes
 * sense, it will use it; otherwise it jumps to the first
 * address of the blocks that it reads in.
 *
 * This new boot program will open a file, read the ELF header,
 * attempt to allocate and map memory at the location at which
 * the client desires to be linked, and load the program at
 * that point.  It will then jump there.
 */

union sunromvec *romp = (union sunromvec *)0xffe81000;

main(union sunromvec *iromp)
{
	extern char *systype;		/* XXXX - defined in fs spec lib */
	register struct bootparam *bp;
	register int fd;
	int (*go2)();

	char	*cp;
	static	char    bpath[256], bargs[256];
	int	print = 0;
	int 	n, i, len;
	extern	void fiximp(void);

	/*
	 * We are called with romp value, or 0 if sunmon.
	 */
	if (iromp != 0)
		romp = iromp;
	fiximp();

	dprintf("\n%sboot: V%d /boot interface.\n", systype, BO_VERSION);
#ifdef HALTBOOT
	prom_enter_mon();
#endif HALTBOOT

#ifdef DEBUG_MMU
	dump_mmu();
#endif DEBUG_MMU

	/* this list is a map of pmem actually installed */
	pinstalledp = fill_memlists("memory", "reg");

	pfreelistp = fill_memlists("memory", "available");
	vfreelistp = fill_memlists("virtual-memory", "available");

#ifdef DEBUG_LISTS
	dprintf("Physmem avail:\n");
	if (debug) print_memlist(pfreelistp);
	dprintf("Virtmem avail:\n");
	if (debug) print_memlist(vfreelistp);
	dprintf("Phys installed:\n");
	if (debug) print_memlist(pinstalledp);
	prom_enter_mon();
#endif DEBUG_LISTS

        kmem_init();

	/*
	 * Setup bootpath
	 */
	if (prom_getversion() <= 0) {
		struct bootparam *bp = prom_bootparam();

		cp = (char *)strchr(bp->bp_argv[0], ')');
		n = cp - bp->bp_argv[0] + 1;
		strncpy(bpath, bp->bp_argv[0], n);
		*(bpath + n) = '\0';
		sunmon_getargs(kernname, bargs);
	} else {
		strcpy(bpath, prom_bootpath());
		v2_getargs(kernname, bargs);
	}

	/*
	 * both of *_getargs() routines will place the filename as the 
	 * first arg.  Any args that follow must begin with '-' and they
	 * will be separated from the filename by a space.  So we just
	 * copy the name of the file out to filename here.
	 */
	for (cp = bargs, i = 0; *cp && *cp != ' ' && *cp != '-'; cp++, i++)
		filename[i] = *cp;

       	dprintf("bootpath: 0x%x %s bootargs: 0x%x %s filename: 0x%x %s\n", 
	    bpath, bpath, bargs, bargs, filename, filename);

	if (prom_getversion() <= 0) {
		extern char *translate_v0tov2(char *s);

		v2path = translate_v0tov2(bpath);
	} else
		v2path = bpath;

	v2args = bargs;

	/*
	 * Our memory lists should be "up" by this time
	 */
	setup_bootops();

	if (bargs && *bargs)
		boothowto = bootflags(bargs);

	if (boothowto & RB_VERBOSE)
		print = 1;

	if (verbosemode)
		printf("v2path = %s\n",v2path);

	/*
	 * (we might've disabled cacheing with boot -n)
	 */
	set_cache_state(cache_state);

	/*
	 * Open our native device driver 
	 */
	if (mountroot(bpath) != SUCCESS) 
		prom_panic("Could not mount filesystem.\n");

	/* Save the filename, just in case we need it again */
	strcpy(filename2, filename);

        for (;;) {

                if (boothowto & RB_ASKNAME) {
			char tmpname[MAXNAMLEN];

                        printf("Enter filename [%s]: ",filename);
			(void) gets(tmpname);
			if (tmpname[0] != '\0')
				strcpy(filename,tmpname);

                }
		if ((fd = open(filename, O_RDONLY)) == FAILURE) {
			printf("Bad filename.\n");
			boothowto |= RB_ASKNAME;

			/* restore that which The User has taken away */
			strcpy(filename, filename2);

			continue;
		}

		if ((go2 = readfile(fd, print)) != (int(*)()) -1) {
			close(fd);
		} else {
			printf("boot failed\n");;
                	boothowto |= RB_ASKNAME;
			continue;
		}

                if (boothowto & RB_HALT) {
			printf("Boot halted.\n");
			prom_enter_mon();
		}

		/* update (or create) some bootprops */
		strcpy(my_own_name, filename);
		dprintf("Calling exitto(%x)\n",go2);

                exitto(go2);
	}
}
