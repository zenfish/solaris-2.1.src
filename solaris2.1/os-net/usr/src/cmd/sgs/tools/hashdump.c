/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)hashdump.c	1.2	92/07/14 SMI"

/*
 * Program to dump an ELF hashtable.  The ELF file is read and the hash table
 * buckets are scanned.  The number of symbols associated with each bucket are
 * maintained in the count[] which is printed after all scanning is complete.
 * Under the -v (verbose) option, all symbols names are printed.
 */
#include	<sys/elf.h>
#include	<fcntl.h>
#include	<stdio.h>
#include	<libelf.h>
#include	<stdlib.h>

#define	MAXCOUNT	20

extern	char *	optarg;
extern	int	optind;

static const char *	usage_msg = "usage: %s [-v] file\n";
static unsigned long	count[MAXCOUNT];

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
	Elf_Scn *	scn;
	int		c, fd, verbose = 0;
	unsigned int	cnt, size;
	Elf32_Shdr *	shdr;
	unsigned long	ndx, bkts, syms;
	unsigned long *	hash, * chain;
	char *		str;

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
		(elf_kind(elf) != ELF_K_ELF)) {
		(void) fprintf(stderr, "input file %s is not elf\n",
			argv[optind]);
		exit(1);
	}

	/*
	 * Scan the sections of the file until we find a hash table.
	 */
	scn = NULL;
	for (cnt = 1; (scn = elf_nextscn(elf, scn)); cnt++) {
		Elf_Data *	data;
		Elf32_Sym *	sym;

		shdr = elf32_getshdr(scn);
		if (shdr->sh_type != SHT_HASH)
			continue;

		if (((data = elf_getdata(scn, 0)) == 0) ||
			((size = data->d_size) == 0)) {
			(void) fprintf(stderr, "empty hash section?");
			continue;
		}
		hash = (unsigned long *)data->d_buf;

		/*
		 * From the hash section header determine which symbol
		 * table we need to reference.
		 */
		scn = elf_getscn(elf, shdr->sh_link);
		if (((data = elf_getdata(scn, 0)) == 0) ||
			(data->d_size == 0)) {
			(void) fprintf(stderr, "empty symbol table?");
			continue;
		}
		sym = (Elf32_Sym *)data->d_buf;
		shdr = elf32_getshdr(scn);

		/*
		 * From the symbol table determine which string table we
		 * need to reference.
		 */
		scn = elf_getscn(elf, shdr->sh_link);
		if (((data = elf_getdata(scn, 0)) == 0) ||
			(data->d_size == 0)) {
			(void) fprintf(stderr, "empty string table?");
			continue;
		}
		str = (char *)data->d_buf;


		bkts = *hash;
		chain = hash + 2 + bkts;

		hash++;
		(void) printf("File %s:  total symbols=%d, total size=0x%x\n",
			argv[optind], *hash++, size);
		if (verbose)
			(void) printf("bucket symndx\tsymbols\n");

		/*
		 * Loop through the hash buckets, printing the appropriate
		 * symbols.
		 */
		for (ndx = 0; ndx < bkts; ndx++, hash++) {
			Elf32_Sym *	_sym;
			char *		_str;
			unsigned long	_ndx, _cnt;

			if (*hash == 0) {
				count[0]++;
				continue;
			}
			_sym = sym + *hash;
			_str = str + _sym->st_name;
			if (verbose)
				(void) printf("  %3d  [%d]\t%s  (%lx)\n",
					ndx, *hash, _str, elfhash(_str));
			_cnt = 1;
			/*
			 * Determine if any other symbols are chained to this
			 * bucket.
			 */
			_ndx = chain[*hash];
			while (_ndx) {
				_sym = sym + _ndx;
				_str = str + _sym->st_name;
				if (verbose)
					(void) printf("\t[%d]\t%s  (%lx)\n",
						_ndx, _str, elfhash(_str));
				_ndx = chain[_ndx];
				_cnt++;
			}
			if (_cnt >= MAXCOUNT)
				(void) fprintf(stderr, "warning: too many "
					"symbols to count, bucket=%d "
					"count=%d\n",
					ndx, _cnt);
			else
				count[_cnt]++;
		}
		break;
	}

	/*
	 * Print out the count information.
	 */
	bkts = syms = 0;
	for (ndx = 0; ndx < MAXCOUNT; ndx++) {
		unsigned long	_cnt;

		_cnt = count[ndx];
		if (_cnt == 0)
			continue;
		(void) printf("\t%4d buckets contain %4d symbols\n", _cnt, ndx);
		bkts += _cnt;
		syms += (ndx * _cnt);
	}
	(void) printf("Total:  %4d buckets\t    %5d symbols (global)\n",
		bkts, syms);
}

unsigned long
elfhash(char * str)
{
	unsigned long	g, hval = 0;

	while (*str) {
		hval = (hval << 4) + *str++;
		if ((g = (hval & 0xf0000000)) != 0)
			hval ^= g >> 24;
		hval &= ~g;
	}
	return (hval);
}
