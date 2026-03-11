/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)arsyms.c	1.2	92/03/24 SMI"

/*
 * Program to dump an archive symbols table.
 */
#include	<sys/elf.h>
#include	<fcntl.h>
#include	<stdio.h>
#include	<libelf.h>
#include	<stdlib.h>

extern	char *	optarg;
extern	int	optind;

static const char *	usage_msg = "usage: %s [-v] file\n";

extern unsigned long	elfhash();

void
#ifdef	_STDC_
main(int argc, char ** argv)
#else
main(argc, argv)
	int	argc;
	char **	argv;
#endif
{
	Elf *		elf;
	int		c, fd, verbose = 0;
	unsigned int	cnt, ptr;
	Elf_Arsym *	arsym;

	while ((c = getopt(argc, argv, "v")) != -1) {
		switch (c) {
		case 'v':
			verbose++;
			break;
		case '?':
			(void) fprintf(stderr, usage_msg, argv[0]);
			exit(1);
		default:
			break;
		}
	}

	if ((argc - optind) != 1) {
		(void) fprintf(stderr, usage_msg, argv[0]);
		exit(1);
	}

	if ((fd = open(argv[optind], O_RDONLY)) == -1) {
		(void) fprintf(stderr, "can't open %s for reading\n",
			argv[optind]);
		exit(1);
	}
	(void) elf_version(EV_CURRENT);
	if (((elf = elf_begin(fd, ELF_C_READ, NULL)) == NULL) ||
		(elf_kind(elf) != ELF_K_AR)) {
		(void) fprintf(stderr, "input file %s is not elf archive\n",
			argv[optind]);
		exit(1);
	}

	/*
	 * Get the archive symbol table.
	 */
	if ((arsym = elf_getarsym(elf, &ptr)) == 0) {
		(void) fprintf(stderr, "can't locate archive symbol table\n");
		exit(1);
	}

	/*
	 * Print out all the symbol entries.
	 */
	(void) printf("	offset     hash         symbol\n");
	for (cnt = 0; cnt < ptr; cnt++, arsym++) {
		(void) printf("[%d]	%-8d   0x%8.8x   %s\n",  cnt,
			arsym->as_off, arsym->as_hash,
			(arsym->as_name ? arsym->as_name : "(null)"));
	}
}
