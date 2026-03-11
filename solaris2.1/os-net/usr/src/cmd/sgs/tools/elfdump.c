/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)elfdump.c	1.6	92/07/14 SMI"

/*
 * Dump an elf file.
 */
#include	<sys/elf.h>
#include	<fcntl.h>
#include	<stdio.h>
#include	<libelf.h>
#include	<link.h>
#include	<stdlib.h>
#include	<stdarg.h>
#include	<string.h>


static const char *	usage_msg = "usage: %s [-cdeinprs] [-N name] file\n";

typedef struct cache {
	Elf32_Shdr *	c_shdr;
	Elf_Data *	c_data;
	char *		c_name;
} Cache;

extern unsigned long	elfhash();

/*
 * Define our own printing routine.  All Elf routines referenced call upon
 * this routine to carry out the actual printing.
 */
void
Dbg_print(const char * format, ...)
{
	va_list		ap;

	va_start(ap, format);
	(void) vprintf(format, ap);
	(void) printf("\n");
}

/*
 * Define our own standard error routine.
 */
static void
failure(const char * name)
{
	(void) fprintf(stderr, "%s failed: %s\n", name,
		elf_errmsg(elf_errno()));
	exit(1);
}

main(int argc, char ** argv)
{
	Elf32_Shdr *	shdr;
	Elf *		elf;
	Elf_Scn *	scn;
	Elf32_Ehdr *	ehdr;
	Elf_Data *	data;
	int		c, fd;
	char *		strs, * names, * name = NULL;
	int		dynflag, ehdrflag, interpflag, noteflag, phdrflag,
			relflag, secflag, symflag;
	unsigned int	cnt;
	Cache *		cache, * _cache;

	/*
	 * If no arguments are supplied print everything, otherwise print
	 * just what we are asked for.
	 */
	if ((argc == 2) && (argv[1][0] != '-'))
		dynflag = ehdrflag = interpflag = noteflag = phdrflag =
			relflag = secflag = symflag = 1;
	else {
		dynflag = ehdrflag = interpflag = noteflag = phdrflag =
			relflag = secflag = symflag = 0;

		opterr = 0;
		while ((c = getopt(argc, argv, "cdeinprsN:")) != EOF) {
			switch (c) {
			case 'c':
				secflag++;
				break;
			case 'd':
				dynflag++;
				break;
			case 'e':
				ehdrflag++;
				break;
			case 'i':
				interpflag++;
				break;
			case 'n':
				noteflag++;
				break;
			case 'p':
				phdrflag++;
				break;
			case 'r':
				relflag++;
				break;
			case 's':
				symflag++;
				break;
			case 'N':
				name = optarg;
				break;
			case '?':
				(void) fprintf(stderr, usage_msg, argv[0]);
				exit(1);
			default:
				break;
			}
		}
	}

	if ((argc - optind) != 1) {
		(void) fprintf(stderr, usage_msg, argv[0]);
		exit(1);
	}

	/*
	 * Open the input file and initialize the elf interface.
	 */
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

	if ((ehdr = elf32_getehdr(elf)) == NULL)
		failure("elf_getehdr");


	/*
	 * Print the elf header.
	 */
	if (ehdrflag)
		Elf_elf_header(ehdr);


	/*
	 * Print the program headers.
	 */
	if (phdrflag && ehdr->e_phnum) {
		Elf32_Phdr *	phdr;
		if ((phdr = elf32_getphdr(elf)) == NULL)
			failure("elf32_getphdr");

		for (cnt = 0; cnt < ehdr->e_phnum; cnt++, phdr++) {
			Dbg_print("");
			Dbg_print("Program Header[%d]:", cnt);
			Elf_phdr_entry(phdr);
		}
	}


	/*
	 * If we don't want any section information we might as well
	 * return now.
	 */
	if (!dynflag && !interpflag && !noteflag && !relflag && !secflag &&
	    !symflag)
		return (0);


	/*
	 * Obtain the .shstrtab data buffer to provide the required section
	 * name strings.
	 */
	if ((scn = elf_getscn(elf, ehdr->e_shstrndx)) == NULL)
		failure("elf_getscn");

	if ((data = elf_getdata(scn, NULL)) == NULL)
		failure("elf_getdata");

	names = data->d_buf;


	/*
	 * Fill in the cache descriptor with information for each section.
	 */
	if ((cache = (Cache *)malloc(ehdr->e_shnum * sizeof (Cache))) == 0)
		failure("malloc");

	_cache = cache;
	_cache++;
	for (scn = NULL; scn = elf_nextscn(elf, scn); _cache++) {
		if ((_cache->c_shdr = elf32_getshdr(scn)) == NULL)
			failure("elf32_getshdr");

		if ((_cache->c_data = elf_getdata(scn, NULL)) == NULL)
			failure("elf_getdata");

		_cache->c_name = names + _cache->c_shdr->sh_name;
	}

	/*
	 * Print the sections.
	 */
	if (secflag) {
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];

			if (name && strcmp(name, _cache->c_name))
				continue;

			Dbg_print("");
			Dbg_print("Section Header[%d]:  sh_name: %s", cnt,
				_cache->c_name);
			Elf_shdr_entry(_cache->c_shdr);
		}
	}

	/*
	 * Print the .interp section.
	 */
	if (interpflag) {
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];

			if (strcmp(".interp", _cache->c_name))
				continue;

			Dbg_print("");
			Dbg_print("Interpreter Section:  .interp");
			Dbg_print("	%s", (char *)_cache->c_data->d_buf);
			break;
		}
	}

	/*
	 * Print the symbols.
	 */
	if (symflag) {
		Elf32_Sym *	syms;
		int		symn, _cnt;
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];
			shdr = _cache->c_shdr;

			if ((shdr->sh_type != SHT_SYMTAB) &&
			    (shdr->sh_type != SHT_DYNSYM))
				continue;
			if (name && strcmp(name, _cache->c_name))
				continue;

			/*
			 * Determine the symbol data and number.
			 */
			syms = (Elf32_Sym *)_cache->c_data->d_buf;
			symn = shdr->sh_size / shdr->sh_entsize;

			/*
			 * Get the data buffer for the associated string
			 * table.
			 */
			strs = (char *)cache[shdr->sh_link].c_data->d_buf;

			/*
			 * loop through the symbol tables entries.
			 */
			Dbg_print("");
			Dbg_print("Symbol Table:  %s", _cache->c_name);
			Dbg_print("     index   value    size   type "
				"bind  shndx      name");

			for (_cnt = 0; _cnt < symn; _cnt++, syms++) {
				char	index[10];
				char *	sec;

				if (syms->st_shndx < SHN_LORESERVE)
					sec = cache[syms->st_shndx].c_name;
				else
					sec = NULL;

				(void) sprintf(index, " [%d]", _cnt);
				Elf_sym_table_entry(index, syms, sec,
					strs + syms->st_name);
			}
		}
	}


	/*
	 * Print the relocations.
	 */
	if (relflag) {
		Elf32_Rela *	rela,  * rend;
		Elf32_Sym *	syms;
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];
			shdr = _cache->c_shdr;

			if ((shdr->sh_type != SHT_RELA) &&
			    (shdr->sh_type != SHT_REL))
				continue;
			if (name && strcmp(name, _cache->c_name))
				continue;

			/*
			 * Get a pointer to the relocation data buffer and
			 * determine the number of relocations available.
			 */
			rela = (Elf32_Rela *)_cache->c_data->d_buf;
			rend = rela + (shdr->sh_size / shdr->sh_entsize);

			/*
			 * Get the data buffer for the associated symbol
			 * table.
			 */
			syms = (Elf32_Sym *)cache[shdr->sh_link].c_data->d_buf;

			/*
			 * Get the data buffer for the associated string
			 * table.
			 */
			shdr = cache[shdr->sh_link].c_shdr;
			strs = (char *)cache[shdr->sh_link].c_data->d_buf;

			/*
			 * loop through the relocation entries.
			 */
			Dbg_print("");
			Dbg_print("Relocation: %s", _cache->c_name);
			Dbg_print("\ttype\t\t   offset     addend  "
				"section     with respect to");

			while (rela < rend) {
				char		section[24];
				char *		_name;
				int		type;
				Elf32_Sym *	_sym;

				/*
				 * Determine the symbol with which this
				 * relocation is associated.  If the symbol
				 * represents a section offset construct an
				 * appropriate string.
				 */
				_sym = syms + ELF32_R_SYM(rela->r_info);
				if (ELF32_ST_TYPE(_sym->st_info) ==
				    STT_SECTION) {
					(void) sprintf(section,
						"%.12s (section)",
						cache[_sym->st_shndx].c_name);
					_name = section;
				} else
					_name = strs + _sym->st_name;

				type = ELF32_R_TYPE(rela->r_info);
				Elf_reloc_entry("",
					_conv_rel_type_str(type),
					rela->r_offset, rela->r_addend,
					_cache->c_name, _name, "");
				rela++;
			}
		}
	}


	/*
	 * Print the dynamic section.
	 */
	if (dynflag) {
		Elf32_Dyn *	dyn;
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];
			shdr = _cache->c_shdr;

			if (strcmp(".dynamic", _cache->c_name))
				continue;

			dyn = (Elf32_Dyn *)_cache->c_data->d_buf;

			/*
			 * Get the data buffer for the associated string
			 * table.
			 */
			strs = (char *)cache[shdr->sh_link].c_data->d_buf;

			Dbg_print("");
			Dbg_print("Dynamic Section:  .dynamic");
			Elf_dyn_print(dyn, strs);
		}
	}


	/*
	 * Print the note sections.
	 */
	if (noteflag) {
		for (cnt = 1; cnt < ehdr->e_shnum; cnt++) {
			_cache = &cache[cnt];
			shdr = _cache->c_shdr;

			if (shdr->sh_type != SHT_NOTE)
				continue;
			if (name && strcmp(name, _cache->c_name))
				continue;

			Dbg_print("");
			Dbg_print("Note Section:  %s", _cache->c_name);
			Elf_note_entry((long *)_cache->c_data->d_buf);
		}
	}
	return (0);
}
