#ident	"@(#)main.c	1.29	92/07/14 SMI" /* from SunOS 4.1 */

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/reboot.h>
#include <sys/bootconf.h>
#include <sys/reg.h>
#include <sys/debug/debugger.h>
#ifdef	__ELF
#include <sys/elf.h>
#else	/* __ELF */
#include <sys/a.out.h>
#endif	/* __ELF */

char bootname[50];	/* space for "/unix" and room to patch to whatever */
char target_bootname[80];	/* the actual thing we load */
char target_bootargs[80];	/* the arguments we pass to it */

extern int debugcmd();
extern char *malloc();
extern char estack[];

struct bootops *bootops;
extern int use_align;
extern int pagesize;

#define	MALLOC_PAD	0x1000		/* malloc pad */

static interactive = 0;			/* true if -d flag passed in */
static void parseparam(char *, int, char *, char *);

main()
{
	func_t go2, load_it();
	char *arg;
#ifdef mc68000
	struct regs fakeregs;
	struct stkfmt fakestkfmt;
	int fakedfc, fakesfc;
#endif

	ttysync();
	spawn((int *)estack, debugcmd);

	while ((go2 = load_it(&arg)) == (func_t)-1)
		continue;
	if (go2 == (func_t)-2)
		prom_exit_to_mon();

	free(malloc(MALLOC_PAD));
	printf("%s loaded - 0x%x bytes used\n",
	    arg, mmu_ptob(pagesused));

	if (interactive) {
#ifdef mc68000
		bzero((caddr_t)&fakeregs, sizeof (fakeregs));
		bzero((caddr_t)&fakestkfmt, sizeof (fakestkfmt));
		(void) cmd(fakedfc, fakesfc, fakeregs, fakestkfmt);
#else
		(void) cmd();
#endif
		if (dotrace) {
			scbstop = 1;
			dotrace = 0;
		}
	}
	nobrk = 1;		/* no more sbrk's allowed */

	exitto(go2);
	/*NOTREACHED*/
}

/*
 * Read in a Unix executable file and return its entry point.
 * Handle the various a.out formats correctly.
 * "Io" is the standalone file descriptor to read from.
 * Print informative little messages if "print" is on.
 * Returns -1 for errors.
 */
func_t
readfile(io, print, name)
	register int io;
	int print;
	char *name;
{
	char *addr;
	int i;
#ifdef	__ELF
	Elf32_Ehdr elfhdr;
	Elf32_Phdr *proghdr;
	int text_seg;
	int data_seg;
	u_int prog_size;
	int bsslen;
	caddr_t err;
	caddr_t vaddr_text, vaddr_data;
	u_int	n, memsize_text, memsize_data;

	/*
	 * Do things one at a time, and be more forthright at the points
	 * of failure.  The previous version of this function was too hard
	 * to debug.
	 */
	if (read(io, &elfhdr, sizeof (elfhdr)) != sizeof (elfhdr)) {
		printf("Unable to read ELF header");
		goto elferr;
	}
	if (elfhdr.e_ident[EI_MAG0] != ELFMAG0 ||
		elfhdr.e_ident[EI_MAG1] != ELFMAG1 ||
		elfhdr.e_ident[EI_MAG2] != ELFMAG2 ||
		elfhdr.e_ident[EI_MAG3] != ELFMAG3 ||
		elfhdr.e_type != ET_EXEC || elfhdr.e_version != EV_CURRENT) {
		printf("Erroneous ELF header");
		goto elferr;
	}
	if (elfhdr.e_phnum == 0) {
		printf("No ELF program header");
		goto elferr;
	}
	/* Seek to the program header table. */
	if (lseek(io, (long) elfhdr.e_phoff, 0) == -1) {
		printf("Unable to find ELF program header");
		goto elferr;
	}
	/* Get space for a copy of the program header table. */
	if ((proghdr = (Elf32_Phdr *) malloc(elfhdr.e_phentsize *
		elfhdr.e_phnum)) == NULL) {
		printf("Unable to malloc proghdr copy");
		goto elferr;
	}
	/* Read the program header table. */
	if (read(io, (char *) proghdr, elfhdr.e_phentsize * elfhdr.e_phnum) !=
		elfhdr.e_phentsize * elfhdr.e_phnum) {
		printf("Unable to read ELF program header");
		goto elferr;
	}
	/* The text is the first segment with execute access(!?!) */
	for (text_seg = 0; (u_int) text_seg < (u_int) elfhdr.e_phnum;
		text_seg++)
		if (proghdr[text_seg].p_flags & PF_X) break;

	/* Be sure that we found an executable segment. */
	if (text_seg == elfhdr.e_phnum) {
		printf("No executable segment found");
		goto elferr;
	}
	data_seg = text_seg + 1;
	if (data_seg == elfhdr.e_phnum) {
		/* No data?  Be very suspicious of this case. */
		printf("\nNo data found.\n");
		prog_size = proghdr[text_seg].p_memsz;
	}
	else
		prog_size = proghdr[data_seg].p_vaddr +
			proghdr[data_seg].p_memsz - proghdr[text_seg].p_vaddr;


	/*
	 * see if we need to "stretch" our mem allocations
	 *  to be aligned on a page boundary.
	 *  Note that we round *down*.
	 */
	vaddr_text = (caddr_t)proghdr[text_seg].p_vaddr;
	memsize_text = (u_int)proghdr[text_seg].p_memsz;
	if (n = ((u_int)vaddr_text & (pagesize - 1))) {
		vaddr_text -= n;
		memsize_text += n;
	}

	vaddr_data = (caddr_t)proghdr[data_seg].p_vaddr;
	memsize_data = (u_int)proghdr[data_seg].p_memsz;
	if (n = ((u_int)vaddr_data & (pagesize - 1))) {
		vaddr_data -= n;
		memsize_data += n;
	}

	/*
	 * ELF allows for a virtual address hole betwixt the text and
	 *  data segs.  So we allocate 2 chunks of memory here to acct for that.
	*/
	err = BOP_ALLOC(bootops, (caddr_t)vaddr_text, memsize_text,
		use_align ? proghdr[text_seg].p_align : BO_NO_ALIGN);
	if (err != vaddr_text)
		prom_panic("Unable to get memory for text_seg.\n");

	err = BOP_ALLOC(bootops, (caddr_t)vaddr_data, memsize_data,
		use_align ? proghdr[data_seg].p_align : BO_NO_ALIGN);
	if (err != vaddr_data)
		prom_panic("Unable to get memory for data_seg.\n");

	/* misnomer:  this is really a scalar describing the _last_ page used */
	pagesused = btoc(prog_size);

	/* Seek to the text segment. */
	if (lseek(io, (long) proghdr[text_seg].p_offset, 0) == -1) {
		printf("Unable to find program text");
		goto elferr;
	}
	/* Read the text. */
	if (read(io, (char *) proghdr[text_seg].p_vaddr,
		proghdr[text_seg].p_filesz) != proghdr[text_seg].p_filesz)
		goto shread;
	if (print)
		printf("Size: %d", proghdr[text_seg].p_filesz);

	if (data_seg != elfhdr.e_phnum) {
		/* There are data.  Read them. */
		addr = (char *) proghdr[data_seg].p_vaddr;
		if (lseek(io, (long) proghdr[data_seg].p_offset, 0) == -1) {
			printf("Unable to find program data.\n");
			goto shread;
		}
		if (print)
			printf("+%d", proghdr[data_seg].p_filesz);
		if (read(io, addr, proghdr[data_seg].p_filesz) !=
			proghdr[data_seg].p_filesz)
			goto shread;
		bsslen = proghdr[data_seg].p_memsz -
			proghdr[data_seg].p_filesz;
		if (print)
			printf("+%d bytes\n", bsslen);
		addr = (char *) (proghdr[data_seg].p_filesz + (int) addr);
		for (i = 0; i < bsslen; i++)
			*addr++ = 0;
	}

	debuginit(io, &elfhdr, proghdr, name);
	return ((func_t)elfhdr.e_entry);
elferr:
	printf("; cannot load program.\n");
	return ((func_t) -1);

#else	/* __ELF */

#define	LOAD	0x4000

	struct exec x, y;
	int loadaddr;
	register int shared = 0;
	register int segsiz;
	register int datasize;

	i = read(io, (char *)&x, sizeof (x));
	y = x;
	if (i != sizeof (x) || N_BADMAG(x)) {
		printf("magic = 0x%x\n", x.a_magic);
		printf("Not executable\n");
		return ((func_t)-1);
	}
	shared = (x.a_magic == OMAGIC? 0: 1);
	if (print)
		printf("Size: %d", x.a_text);
	datasize = x.a_data;
	if (!shared) {
		x.a_text = x.a_text + x.a_data;
		x.a_data = 0;
	}
	if (lseek(io, N_TXTOFF(x), 0) == -1)
		goto shread;
	if (read(io, (char *)LOAD, (int)x.a_text) < x.a_text)
		goto shread;
	addr = (char *)(x.a_text + LOAD);
	if (x.a_machtype == M_OLDSUN2)
		segsiz = OLD_SEGSIZ;
	else
		segsiz = SEGSIZ;
	if (shared)
		while ((int)addr & (segsiz-1))
			*addr++ = 0;
	if (print)
		printf("+%d", datasize);
	if (read(io, addr, (int)x.a_data) < x.a_data)
		goto shread;
	if (print)
		printf("+%d", x.a_bss);
	addr += x.a_data;
	for (i = 0; i < x.a_bss; i++)
		*addr++ = 0;
	if (print)
		printf(" bytes\n");
	if (x.a_machtype != M_OLDSUN2 && x.a_magic == ZMAGIC)
		loadaddr = LOAD + sizeof (struct exec);
	else
		loadaddr = LOAD;
	debuginit(io, &y, name);
	return ((func_t)loadaddr);
#endif	/* __ELF */

shread:
	printf("Truncated file\n");
	return ((func_t)-1);
}

/*
 * Prompt for name of file to be read into memory for debugging.
 */
func_t
load_it(arg)
	register char **arg;
{
	register int howto;
	register int io;
	func_t go2;
	char bargs[50];
	extern char myname_default[];

	*arg = "";

	if (*myname == '\0') {
		if (BOP_GETPROP(bootops->bsys_super, "whoami", myname) == -1)
			(void) strcpy(myname, myname_default);
	} else if (interactive == 0) {
		/*
		 * 2nd time thru and we are not interactive,
		 * return fatal error code back to caller.
		 */
		return ((func_t)-2);
	}

	if (BOP_GETPROP(bootops->bsys_super, "boot-args", bargs) != -1)
		howto = bootflags(bargs);
	else {
		prom_printf("missing boot-args property. boot problem?\n");
		howto = 0;
	}

	if (howto & RB_DEBUG)
		interactive = 1;

	/*
	 * Now we have to ask for the name of the program to load
	 * if we are interactive. If not, we check to see if someone
	 * has already patched the default bootname string, and
	 * if they haven't, we ask boot for the name.
	 */
	*aline = '\0';
	if (interactive) {
		printf("%s: ", myname);
		gets(aline);
	}

	if (*aline == '\0') {
		if (*bootname != '\0') {
			register char *s, *p;

			s = aline;
			p = bootname;
			while (*p)
				*s++ = *p++;
			*s = '\0';
		} else
			(void) BOP_GETPROP(bootops->bsys_super,
			    "default-name", aline);
		printf("%s: %s\n", myname, aline);
	}

	parseparam(aline, howto, target_bootname, target_bootargs);
	*arg = target_bootname;
	io = open(aline, 0);
	if (io >= 0) {
		go2 = readfile(io, 1, aline);
		close(io);		/* Done with it. */
	} else {
		printf("boot failed\n");
		go2 = (func_t)-1;
	}
	return (go2);
}

#ifndef RB_GDB
#define	RB_GDB	0x400
#endif

struct bootf {
	char	let;
	short	bit;
} bootf[] = {
	'a',	RB_ASKNAME,
	's',	RB_SINGLE,
	'i',	0,
	'h',	RB_HALT,
	'b',	RB_NOBOOTRC,
	'd',	RB_DEBUG,
	'w',	RB_WRITABLE,
	'G',	RB_GDB,
	'c',	RB_CONFIG,
	'r',	RB_RECONFIG,
	'v',	RB_VERBOSE,
	0,	0
};

/*
 * Parse the boot line to determine boot flags
 */
bootflags(cp)
	register char *cp;
{
	register int i, boothowto = 0;

	while (cp && *cp && *cp != '-')
		cp++;

	if (cp && *cp++ == '-') {
		do {
			for (i = 0; bootf[i].let; i++) {
				if (*cp == bootf[i].let) {
					boothowto |= bootf[i].bit;
					break;
				}
			}
			cp++;
		} while (bootf[i].let && *cp);
	}
	return (boothowto);
}

/*
 * Parse the boot line and put it in boot property strings for the kernel
 * we're trying to debug. Stuff in -a -s or -as if s/he only typed one
 * argument and if they were in effect before.
 */
static void
parseparam(char *line, int defaults, char *bootname, char *bootargs)
{
	register int	nargs, i;

	while (*line && *line != ' ')
		*bootname++ = *bootargs++ = *line++;
	*bootname = '\0';	/* terminate the kernels "whoami" string */

	if (*line == ' ')
		nargs = 2;
	else
		nargs = 1;

	*line++ = '\0';		/* terminate line for open */
	*bootargs++ = ' ';	/* to separate the args */

	if (nargs == 2) {
		/*
		 * Copy all the switches, and append an extra 'd' too
		 */
		if (*line != '-')
			*bootargs++ = '-';
		while (*line && *line != ' ')
			*bootargs++ = *line++;
		*bootargs++ = 'd';
		*bootargs = '\0';
	} else {
		/*
		 * Stuff in default switches if user didn't respecify
		 */
		defaults |= RB_DEBUG;		/* or in debug flag */
		*bootargs++ = '-';
		for (i = 0; bootf[i].let; i++) {
			if (defaults & bootf[i].bit)
				*bootargs++ = bootf[i].let;
		}
		*bootargs = '\0';
	}
}
