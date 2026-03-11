/*
 * Copyright (c) 1985-1991, Sun Microsystems, Inc.
 */

#pragma ident	"@(#)main.c	1.5	92/07/14 SMI"

/* from: readfile.c 1.19 88/02/08 */

#include <sys/param.h>
#include <sys/saio.h>
#include <sys/elf.h>
#include <sys/comvec.h>

/*
#define DEBUG_BOOTBLK
*/

Elf32_Ehdr elfhdr;

char *bootname = "/ufsboot";

static unsigned long readfile();
static int fd;

extern char helloworld[];
extern void seek(), exitto(), bcopy(), bzero();
extern int open(), close(), read();
extern int strncmp(char *, char *, int);
/*
 *  This value is supplied for sun4's only.
 *  For v0 OBP's it is overwritten with the correct value.
 */
union sunromvec *romp = (union sunromvec *)0xffe81000;

u_char prom_type;
void
exit()
{
	if (prom_type == OBP_V0_ROMVEC_VERSION)
		(*romp->obp.op_exit)();
	else
		(*romp->sunmon.v_exit_to_mon)();
}


void
main(union sunromvec *ptr)
{
	register unsigned long load;
	register char **boot;

#ifdef DEBUG_BOOTBLK
	(*romp->sunmon.v_printf)(helloworld);
#endif /* DEBUG_BOOTBLK */

	if (ptr != (union sunromvec *)0) {
		prom_type = OBP_V0_ROMVEC_VERSION;
		romp = ptr;
	} else
		prom_type = SUNMON_ROMVEC_VERSION;

	if ((fd = open(bootname)) != -1) {
		load = readfile(fd);
		(void)close(fd);
		exitto(load);
		/*NOTREACHED*/
	}
	exit();
	/*NOTREACHED*/
}

static unsigned long
readfile(register int io)
{
	Elf32_Phdr phdr;	/* program header */
	register int i;
	register char *addr;

	seek(io, (off_t)0);
	if (read(io, (char *)&elfhdr, sizeof (elfhdr)) != sizeof (elfhdr))
		exit();

	/*
	 * ELF?
	 */
	if (strncmp((char *)elfhdr.e_ident, ELFMAG, 4) == 0) {
		if (elfhdr.e_phnum == 0)
			exit();
		for (i = 0; i < (int)elfhdr.e_phnum; i++) {
			seek(io,
			    (off_t)(elfhdr.e_phoff + (elfhdr.e_phentsize * i)));
			if (read(io, (char *)&phdr, sizeof (phdr)) <
			    sizeof (phdr))
				exit();
			if (phdr.p_type != PT_LOAD)
				continue;
			seek(io, (off_t)phdr.p_offset);
			if (read(io, (char *)phdr.p_vaddr, (int)phdr.p_filesz) <
			    phdr.p_filesz)
				exit();
			if (phdr.p_memsz > phdr.p_filesz)
				bzero((char *)phdr.p_vaddr + phdr.p_filesz,
				    (int)(phdr.p_memsz - phdr.p_filesz));
		}
		return ((unsigned long)elfhdr.e_entry);
	}
}

#ifdef lint

/*ARGSUSED*/ void setpgmap(a, p) char *a; { }
/*ARGSUSED*/ void bcopy(f, t, u) char *f, *t; unsigned u; { }
/*ARGSUSED*/ void bzero(a, l) char *a; { }
/*ARGSUSED*/ int strcmp(s1, s2) char *s1, *s2; { return (0); }
/*ARGSUSED*/ int strncmp(s1, s2, i) char *s1, *s2; { return (0); }
/*ARGSUSED*/ int strlen(s) char *s; { return (0); }
/*ARGSUSED*/ void exitto(ul) unsigned long ul; { }

#endif lint
