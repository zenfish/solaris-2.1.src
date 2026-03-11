

#ident	"@(#)kgmon.c	1.1	91/06/04 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This file contains functions that duplicate the image presented by
 * /dev/ksyms, and change the st_value fields in the symbol table in
 * order to create a pseudo "contiguous" text range for gprof to use.
 */

#include <sys/types.h>
#include <sys/errno.h>
#include <sys/elf.h>
#include <stdio.h>
#include <sys/fcntl.h>
#include <nlist.h>
#include <macros.h>
#include <sys/cpuvar.h>
#include <kvm.h>
#include <sys/ioccom.h>
#include <sys/gprof.h>
#include <fcntl.h>

#define	NO_MOD1 "make sure there is a symbolic link from "
#define	NO_MOD2 "/devices/pseudo/profile:profile\n"
#define	NO_MOD3 "to /dev/profile.  e.g. ln -s "
#define	NO_MOD4	"/devices/pseudo/profile:profile /dev/profile\n"
#define	PROFILER	"/dev/profile"
#define	SYMBOLS		"/dev/ksyms"
#define	OUTPUT		"gmon.syms"
#define	KERNELBASE	0
#define	SYSBASE		1
#define	SYSLIMIT	2
#define	ETEXT		3
#define	CPU_STRUCT	4
#define	NCPUS		5
#define	MCOUNT		6
#define	GMON_NAME_SIZE	80
#define	NCPU_SIZE	7
#define	CPUS		32
#define	VALID_CPU(i)	((cpus[i].cpu_flags & CPU_RUNNING))

static struct nlist nl[] = {
	{ "scb", 0, 0, 0, 0, 0 },	/* start of kernel text space */
	{ "Sysbase", 0, 0, 0, 0, 0 },	/* start of kmem_alloc space */
	{ "Syslimit", 0, 0, 0, 0, 0 },	/* end of kmem_alloc space */
	{ "etext", 0, 0, 0, 0, 0 },	/* end of kernel text */
	{ "cpu", 0, 0, 0, 0, 0 },	/* cpu struct (array of) */
	{ "ncpus", 0, 0, 0, 0, 0 },	/* how many CPUs */
	{ "kernel_profiling", 0, 0, 0, 0, 0 },
			/* compiled with GPROF? */
	{ "", 0, 0, 0, 0, 0 }
};

static	int	which_cpus[CPUS];
static	struct	cpu 	cpus[CPUS];
static	kernp_t	pr[CPUS];
static 	int	how_many_cpus;
static 	int	ncpus;
static 	char	*image;
static 	boolean_t	status_only;
static 	int	image_size;
static 	u_int	kernel_base;
static 	caddr_t 	Sysbase;
static 	caddr_t 	Syslimit;
static 	caddr_t 	etext;
extern 	int 	errno;
static	int 	rc;
static	char	*system = NULL;
static	char	*kmemf  = NULL;
static	kvm_t	*kd;
static	int 	fd;
static	int 	fromindex;
static	int 	endfrom;
static	int	buffer_size;
static	int	fromssize;
static	u_int	tossize;
static	u_long	magic_point;
static	u_long	relocation_factor;
static	u_long 	frompc;
static	int 	toindex;
static	int	kernel_textsize;
static	int 	module_textsize;
static	u_long	selfpc;
static	char	*kernel_lowpc;
static	char	*module_lowpc;
static	char	*kernel_highpc;
static	char	*module_highpc;
static	int 	tolimit;
static	u_short	*sbuf;
static	u_short	*froms;
static	u_short	*kfroms;
static	u_short	*buf;
static	char	*local_buf;
static	struct 	tostruct 	*tos, *ktos;
static	struct	phdr	header;
static	struct 	kern_profiling prof;
static	struct	rawarc rawarc;
static	struct 	cpu this_cpu, *cpu_ptr;
static	char 	per_cpu[NCPU_SIZE];
static	char 	gmon_name[GMON_NAME_SIZE];
static	char 	*gmon_prefix = "gmon";
static	char 	*gmon_suffix = ".out";
static	int	debug = 0;

/*
 * Returns 0 for success, 1 if failure.
 */
static int
gprof_reloc(u_long sysbase, u_long relocation_factor)
{
	static void error_exit(char *);
	static int symbol_reloc(Elf32_Sym *, int, u_long, u_long);

	register int		i;
	int 			id, od;
	Elf32_Ehdr		*ehdr;
	Elf32_Shdr		*shdr;
	Elf32_Sym		*symtab;
	struct stat		statbuf;

	/* open our symbol image */
	if ((id = open(SYMBOLS, O_RDONLY)) < 0)
		error_exit("cannot open ksyms driver.");

	/* get the size of the image. */
	if ((fstat(id, &statbuf)) < 0)
		error_exit("fstat of ksyms driver failed.");

	image_size = statbuf.st_size;

	if ((image = (char *)malloc(image_size)) == (char *)0)
		error_exit("cannot malloc memory.");

	if (read(id, image, image_size) < 0)
		error_exit("read of ksyms driver failed.");

	/* get the elf hdr. */
	ehdr = (Elf32_Ehdr *)image;

	/*
		 * Run thru the section headers, looking for the symbol table's
		 * section hdr. Zap the st_value fields.
		 */
	shdr = (Elf32_Shdr *)((u_int)image + (u_int)ehdr->e_shoff);
	for (i = 0; (u_short)i < ehdr->e_shnum; i++, shdr =
	    (Elf32_Shdr *)((u_int)shdr + sizeof (Elf32_Shdr))) {
		if (shdr->sh_type == SHT_SYMTAB) {
			symtab = (Elf32_Sym *)((u_int)image +
			    (u_int)shdr->sh_offset);
			if (symbol_reloc(symtab, shdr->sh_size,
			    sysbase, relocation_factor) < 0)
				error_exit("symbol relocation failed.");
			break;
		}
	}

	/* open the output file. */
	if ((od = open(OUTPUT, O_WRONLY | O_CREAT, 0664)) < 0)
		error_exit("cannot open output file.");

	if (write(od, image, image_size) < 0)
		error_exit("cannot write to output file.");

	fprintf(stdout, "a.out symbols for the kernel and modules ");
	fprintf(stdout, "have been dumped to gmon.syms\n");
	free(image);
	return (0);
}

/*
 * Zap all the st_value fields that fall in the module address space so
 * that the module text looks like it starts right after the kernel etext.
 */
static int
symbol_reloc(Elf32_Sym *sym, int size, u_long sysbase, u_long relocation_factor)
{
	register Elf32_Sym *wk;

	for (wk = sym; wk < (Elf32_Sym *)((u_int)sym + (u_int)size); wk++) {
		if (wk->st_value >= (Elf32_Addr)sysbase)  {
			wk->st_value -= (Elf32_Addr)relocation_factor;
		}
	}
	return (0);
}

static void
error_exit(char *s)
{
	fprintf(stdout, "gprof_reloc: %s\n", s);
	perror("gprof_reloc");
	if (image != (char *)0)
		free(image);
	exit(-1);
}

static	int
dumpstate(int snapping)
{
	int 	j;
	int 	cpu_index;
	int 	text_size;
	int 	mode;
	int	first_time;
	int 	elements;

	first_time = -1;
	for (cpu_index = 0; cpu_index < CPUS; cpu_index++) {
		if (which_cpus[cpu_index] == 0) {
			continue;
		}
		if (! (cpus[cpu_index].cpu_flags & CPU_RUNNING)) {
			continue;
		}
		if (cpus[cpu_index].cpu_profiling == NULL) {
			fprintf(stdout, "%s%s",
			    "profiling is not initialized\n",
			    "please type 'kgmon -i'\n");
			exit(1);
		}
		for (j = 0; j < GMON_NAME_SIZE; j++) {
			gmon_name[j] = '\0';
		}
		strcpy(gmon_name, gmon_prefix);
		if (how_many_cpus > 1) {
			sprintf(per_cpu, "%d", cpu_index);
			strcat(gmon_name, per_cpu);
		}
		strcat(gmon_name, gmon_suffix);
		if ((fd = creat(gmon_name, 0666)) == NULL) {
			fprintf(stdout, "error %d creating %s file\n", errno,
			    gmon_name);
			return (-1);
		}
		mode = pr[cpu_index].profiling;
		if (mode == PROFILE_OFF && snapping) {
			fprintf(stdout, "%s",
			    "profiling is not running, you cannot snapshot\n");
			return (-1);
		}
		if (mode == PROFILE_ON && (snapping == 0)) {
			fprintf(stdout, "%s%s",
			    "profiling is on, you must halt ",
			    "before dumping the data\n");
			return (-1);
		}
		if (first_time) {
			fprintf(stdout, "one moment ");
			fflush(stdout);
			fprintf(stdout, "\n");
			first_time = 0;
		}
		kernel_lowpc = pr[cpu_index].kernel_lowpc;
		if ((u_int)kernel_lowpc == kernel_base) {
			if (debug) {
				fprintf(stdout, "profile_lock = %x\n",
				    pr[cpu_index].profiling_lock);
				fprintf(stdout, "profiling = %d\n",
				    pr[cpu_index].profiling);
				fprintf(stdout, "kernel_textsize = %u\n",
				    pr[cpu_index].kernel_textsize);
				fprintf(stdout, "kernel_lowpc = %x\n",
				    pr[cpu_index].kernel_lowpc);
				fprintf(stdout, "kernel_highpc = %x\n",
				    pr[cpu_index].kernel_highpc);
				fprintf(stdout, "module_texsize = %u\n",
				    pr[cpu_index].module_textsize);
				fprintf(stdout, "text_size = %u\n",
				    pr[cpu_index].text_size);
				fprintf(stdout, "module_lowpc = %x\n",
				    pr[cpu_index].module_lowpc);
				fprintf(stdout, "module_highpc = %x\n",
				    pr[cpu_index].module_highpc);
				fprintf(stdout, "tolimt = %d\n",
					pr[cpu_index].tolimit);
				fprintf(stdout, "kcount = %x\n",
					pr[cpu_index].kcount);
				fprintf(stdout, "froms = %x\n",
					pr[cpu_index].froms);
				fprintf(stdout, "tos = %x\n",
					pr[cpu_index].tos);
			}
			module_textsize = pr[cpu_index].module_textsize;
			kernel_textsize = pr[cpu_index].kernel_textsize;
			module_lowpc = pr[cpu_index].module_lowpc;
			module_highpc = pr[cpu_index].module_highpc;
			kernel_lowpc = pr[cpu_index].kernel_lowpc;
			kernel_highpc = pr[cpu_index].kernel_highpc;
			text_size = pr[cpu_index].text_size;
			if (module_lowpc == 0) {
				magic_point = (u_long)0xFFFFFFFF;
				relocation_factor = 0;
			} else {
				magic_point = (u_long)module_lowpc;
				relocation_factor =
				    (u_long)(module_lowpc - kernel_highpc);
			}
			if (debug) {
				fprintf(stdout,
				    "magic point is %x\n", magic_point);
				fprintf(stdout,
				    "relocation factor is %x\n",
				    relocation_factor);
			}
			buffer_size = text_size;
			if ((buffer_size % HISTFRACTION) != 0)
				buffer_size += 1;
			elements = (buffer_size / HISTFRACTION);
			header.lpc = pr[cpu_index].kernel_lowpc;
			if (relocation_factor) {
				header.hpc = (pr[cpu_index].module_highpc -
				    relocation_factor);
			} else {
				header.hpc = kernel_highpc;
			}
			header.ncnt = buffer_size;
			if ((write(fd, &header, (sizeof (struct phdr)))) !=
			    sizeof (struct phdr)) {
				fprintf(stdout,
				    "write error %d writing header to ",
				    errno);
				fprintf(stdout, "gmon.out\n");
				exit(2);
			}
			sbuf = pr[cpu_index].kcount;
			if ((buf = (u_short *)calloc(elements, HISTFRACTION))
			    == (u_short *)NULL) {
				fprintf(stdout,
				    "buf calloc error %d\n", errno);
				return (-1);
			}
			if ((rc = kvm_read(kd, (off_t)sbuf, (char *)buf,
			    buffer_size)) != buffer_size)  {
				fprintf(stdout,
				    "kvm_read error %d read %d bytes\n",
				    errno, rc);
				return (-1);
			}
			if ((rc = write(fd, (char *)buf, buffer_size)) !=
			    buffer_size) {
				fprintf(stdout,
				    "write error %d wrote %d bytes\n",
				    errno, rc);
				return (-1);
			}
			free(buf);
			fromssize = buffer_size;
			kfroms = pr[cpu_index].froms;
			if ((buf = (u_short *)calloc(elements, HISTFRACTION))
			    == (u_short *)NULL) {
				fprintf(stdout, "buf calloc error %d\n", errno);
				return (-1);
			}
			if ((rc = kvm_read(kd, (off_t)kfroms, (char *)buf,
			    fromssize)) != fromssize) {
				fprintf(stdout, "kvm_read error %d froms: ",
				    errno);
				fprintf(stdout, "requested %d, got %d",
				    fromssize, rc);
				exit(3);
			}
			tolimit = pr[cpu_index].tolimit;
			if (debug)
				fprintf(stdout, "tolimit = %d\n",
				    tolimit);
			tossize = (tolimit * (int)(sizeof (struct tostruct)));
			if (debug) {
				fprintf(stdout, "allocating %d bytes for tos\n",
				    tossize);
				fflush(stdout);
			}
			if ((tos = (struct tostruct *)calloc(tolimit,
			    (sizeof (struct tostruct)))) == NULL) {
				fprintf(stdout, "tos calloc error %d\n",
				    errno);
				return (-1);
			}
			ktos = pr[cpu_index].tos;
			if ((rc = kvm_read(kd, (off_t)ktos, (char *)tos,
			    tossize)) != tossize) {
				fprintf(stdout, "kvm_read error %d tos: i",
				    errno);
				fprintf(stdout, "request %d, got %d",
				    tossize, rc);
				exit(4);
			}
			endfrom = (fromssize / sizeof (*froms));
			if (debug) {
				fprintf(stdout, "DUMPING FROM 0 to %d\n",
				    endfrom);
			}
			froms = buf;
			for (fromindex = 0; fromindex < endfrom; fromindex++) {
				if (froms[fromindex] == 0) {
					continue;
				}
				frompc = ((u_long)kernel_lowpc + (fromindex *
				    PROFILE_GRANULARITY));
				toindex = froms[fromindex];
				while ((toindex != 0) && (toindex < tolimit)) {
					if (debug) {
						fprintf(stdout,
						"froms[%d] -> tos[%d] ",
						fromindex, froms[fromindex]);
						fprintf(stdout,
						"frompc %x selfpc %x",
						frompc, tos[toindex].selfpc);
						fprintf(stdout,
						" count %d\n",
						tos[toindex].count);
						fflush(stdout);
					}
					rawarc.raw_frompc = frompc;
					selfpc = (u_long)tos[toindex].selfpc;
					if ((frompc == 0) || (selfpc == 0)) {
						continue;
					}
					if (selfpc >= magic_point) {
						selfpc -= relocation_factor;
	if (debug) {
		fprintf(stdout, "relocated selfpc = %x\n", selfpc);
		fflush(stdout);
	}
					}
					rawarc.raw_selfpc = selfpc;
					rawarc.raw_count = tos[toindex].count;
					toindex = tos[toindex].link;
					if ((rc = write(fd, &rawarc,
					    (sizeof (rawarc)))) !=
					    (sizeof (rawarc))) {
						fprintf(stdout,
						    "write error %d\n",
						    errno);
						exit(5);
					}
				}
			}
			free(buf);
			free(tos);
			close(fd);
		} else {
			fprintf(stdout,
				"profiling structure has garbage in it!");
			if (debug) {
				fprintf(stdout, "profile_lock = %x\n",
				    pr[cpu_index].profiling_lock);
				fprintf(stdout, "profiling = %d\n",
				    pr[cpu_index].profiling);
				fprintf(stdout, "kernel_textsize = %u\n",
				    pr[cpu_index].kernel_textsize);
				fprintf(stdout, "kernel_lowpc = %x\n",
				    pr[cpu_index].kernel_lowpc);
				fprintf(stdout, "kernel_highpc = %x\n",
				    pr[cpu_index].kernel_highpc);
				fprintf(stdout, "module_texsize = %u\n",
				    pr[cpu_index].module_textsize);
				fprintf(stdout, "module_lowpc = %x\n",
				    pr[cpu_index].module_lowpc);
				fprintf(stdout, "module_highpc = %x\n",
				    pr[cpu_index].module_highpc);
				fprintf(stdout, "tolimt = %d\n",
					pr[cpu_index].tolimit);
				fprintf(stdout, "kcount = %x\n",
					pr[cpu_index].kcount);
				fprintf(stdout, "froms = %x\n",
					pr[cpu_index].froms);
				fprintf(stdout, "tos = %x\n",
					pr[cpu_index].tos);
			}
			exit(6);
		}
	}
	if (relocation_factor) {
		if (gprof_reloc((u_long)module_lowpc, relocation_factor) < 0) {
			fprintf(stdout, "couldn't relocate symbols\n");
			return (0);
		}
	}
	return (0);
}

static	int
resetstate()
{
	int 	cpu_index;
	int 	mode;
	int	first_time;

	first_time = -1;
	for (cpu_index = 0; cpu_index < CPUS; cpu_index++) {
		if (which_cpus[cpu_index] == 0) {
			continue;
		}
		if (! (cpus[cpu_index].cpu_flags & CPU_RUNNING)) {
			continue;
		}
		if (cpus[cpu_index].cpu_profiling == NULL) {
			fprintf(stdout, "profiling is not initialized\n");
			fprintf(stdout, "please type 'kgmon -i'\n");
			exit (5);
		}
		mode = pr[cpu_index].profiling;
		if (mode == PROFILE_ON) {
			fprintf(stdout, "%s%s",
			    "profiling is on, you must halt before",
			    " resetting the buffers\n");
			return (-1);
		}
		if (first_time) {
			fprintf(stdout, "one moment ");
			fflush(stdout);
			first_time = 0;
			fprintf(stdout, "\n");
		}
		kernel_lowpc = pr[cpu_index].kernel_lowpc;
		if ((u_int)kernel_lowpc == kernel_base) {
			buffer_size = pr[cpu_index].text_size;
			if ((local_buf = (char *)calloc(buffer_size,
			    sizeof (char))) == (char *)NULL) {
				fprintf(stdout,
				    "error %d allocing %d bytes\n",
				    errno, buffer_size);
				return (0);
			}
			sbuf = pr[cpu_index].kcount;
			kfroms = pr[cpu_index].froms;
			/*
			 * the kcount and froms array are the same size,
			 * we can use one local
			 * array to zero out both arrays
			 */
			if (debug) {
				fprintf(stdout,
				    "about to write %d bytes to kcount %x\n",
				    buffer_size, sbuf);
			}
			if ((kvm_write(kd, (off_t)sbuf, local_buf,
			    buffer_size)) != buffer_size) {
				fprintf(stdout,
				    "kvm_write error %d on kcount array\n",
				    errno);
				exit(7);
			}
			if (debug) {
				fprintf(stdout,
				    "about to write %d bytes to froms %x\n",
				    buffer_size, kfroms);
			}
			if ((kvm_write(kd, (off_t)kfroms, local_buf,
			    buffer_size)) != buffer_size) {
				fprintf(stdout,
				    "kvm_write error %d on froms array\n",
				    errno);
				exit(8);
			}
			free(local_buf);
			tolimit = pr[cpu_index].tolimit;
			tossize = (tolimit * (sizeof (struct tostruct)));
			tos = (struct tostruct *)calloc(tolimit,
			    (sizeof (struct tostruct)));
			if (tos == (struct tostruct *)NULL) {
				fprintf(stdout,
				    "calloc error %d tos struct\n", errno);
				return (-1);
			}
			ktos = pr[cpu_index].tos;
			if (debug) {
				fprintf(stdout,
				    "writing %d bytes to tos %x\n",
				    tossize, ktos);
			}
			if ((kvm_write(kd, (off_t)ktos, (char *)tos,
			    tossize)) != tossize) {
				fprintf(stdout, "kvm_write error %d on tos\n",
				    errno);
				exit(9);
			}
			free(tos);
		} else {
			fprintf(stdout,
				"profiling structure has garbage in it!\n");
			if (debug) {
				fprintf(stdout, "profile_lock = %x\n",
				    pr[cpu_index].profiling_lock);
				fprintf(stdout, "profiling = %d\n",
				    pr[cpu_index].profiling);
				fprintf(stdout, "kernel_textsize = %u\n",
				    pr[cpu_index].kernel_textsize);
				fprintf(stdout, "kernel_lowpc = %x\n",
				    pr[cpu_index].kernel_lowpc);
				fprintf(stdout, "kernel_highpc = %x\n",
				    pr[cpu_index].kernel_highpc);
				fprintf(stdout, "module_texsize = %u\n",
				    pr[cpu_index].module_textsize);
				fprintf(stdout, "text_size = %u\n",
				    pr[cpu_index].text_size);
				fprintf(stdout, "module_lowpc = %x\n",
				    pr[cpu_index].module_lowpc);
				fprintf(stdout, "module_highpc = %x\n",
				    pr[cpu_index].module_highpc);
				fprintf(stdout, "tolimt = %d\n",
				    pr[cpu_index].tolimit);
				fprintf(stdout, "kcount = %x\n",
				    pr[cpu_index].kcount);
				fprintf(stdout, "froms = %x\n",
				    pr[cpu_index].froms);
				fprintf(stdout, "tos = %x\n",
				    pr[cpu_index].tos);
			}
			exit(10);
		}
	}
	return (0);
}

static	int
turnonoff(int onoff, int tell_me, int just_checking)
{
	int 	mode;
	int	count;
	int 	cpu_index;
	off_t	to;
	char 	*from;
	int	first_time;
	int 	last_time;

	count = 0;
	first_time = -1;
	last_time = 0;
	for (cpu_index = 0; cpu_index < CPUS; cpu_index++) {
		if (which_cpus[cpu_index] == 0) {
			continue;
		}
		count++;
		mode = pr[cpu_index].profiling;
		if (debug)
			printf("mode is %d, tell_me is %d\n",
			    mode, tell_me);
		if (tell_me)  {
			if (first_time) {
				first_time = 0;
				fprintf(stdout, "kernel profiling ");
				if (how_many_cpus > 1) {
					fprintf(stdout, "for cpu %d, ",
						cpu_index);
				}
			} else {
				fprintf(stdout, "%d, ", cpu_index);
			}
			if ((onoff == mode) && (! just_checking) && last_time) {
				fprintf(stdout, "already ");
			}
			if (! just_checking) {
				mode = onoff;
			}
			if (how_many_cpus == count) {
				last_time = -1;
			}
			if (last_time) {
				switch (mode) {
				case PROFILE_NCPUS:
					fprintf(stdout, "%s%s",
					    "has not been initialized, ",
					    "type 'kgmon -i'\n");
					break;
				case PROFILE_ON:
					fprintf(stdout, "is running\n");
					break;
				case PROFILE_OFF:
					fprintf(stdout, "is off\n");
					break;
				case PROFILE_INIT:
					fprintf(stdout, "is initialized\n");
					break;
				case PROFILE_DUMP:
					fprintf(stdout, "%s%s",
					    "data has been dumped to ",
					    "the gmon.out file\n");
					break;
				case PROFILE_SNAP:
					fprintf(stdout, "%s%s",
					    "has been snap-shotted to ",
					    " the gmon.out file\n");
					break;
				case PROFILE_RESET:
					fprintf(stdout,
						"buffers have been reset\n");
					break;
				case PROFILE_DEALLOC:
					fprintf(stdout, "%s%s",
						"buffers have been ",
						"deallocated\n");
					break;
				default:
					fprintf(stdout,
						"in an unknown state = %x\n",
						onoff);
				}
			}
		}
		if (debug) {
			fprintf(stdout, "profile_lock = %x\n",
			    pr[cpu_index].profiling_lock);
			fprintf(stdout, "profiling = %d\n",
			    pr[cpu_index].profiling);
			fprintf(stdout, "kernel_textsize = %u\n",
			    pr[cpu_index].kernel_textsize);
			fprintf(stdout, "kernel_lowpc = %x\n",
			    pr[cpu_index].kernel_lowpc);
			fprintf(stdout, "kernel_highpc = %x\n",
			    pr[cpu_index].kernel_highpc);
			fprintf(stdout, "module_texsize = %u\n",
			    pr[cpu_index].module_textsize);
			fprintf(stdout, "text_size = %u\n",
			    pr[cpu_index].text_size);
			fprintf(stdout, "module_lowpc = %x\n",
			    pr[cpu_index].module_lowpc);
			fprintf(stdout, "module_highpc = %x\n",
			    pr[cpu_index].module_highpc);
			fprintf(stdout, "tolimt = %d\n",
				pr[cpu_index].tolimit);
			fprintf(stdout, "kcount = %x\n",
				pr[cpu_index].kcount);
			fprintf(stdout, "froms = %x\n",
				pr[cpu_index].froms);
			fprintf(stdout, "tos = %x\n",
				pr[cpu_index].tos);
		}
		if (! just_checking) {
			pr[cpu_index].profiling = onoff;
			pr[cpu_index].profiling_lock = 0;
			to = (off_t)cpus[cpu_index].cpu_profiling;
			from = (char *)&pr[cpu_index];
			if ((kvm_write(kd, (off_t)to, (char *)from,
			    sizeof (kernp_t))) != sizeof (kernp_t)) {
				fprintf(stdout,
				    "error %d writing profiling flag\n",
				    errno);
				return (-1);
			}
		}
	}
	return (0);
}


static int
kfetch(int index)
{
	off_t off;
	int value;

	off = (off_t)nl[CPU_STRUCT].n_value;
	if ((kvm_read(kd, off, (char *)&value, sizeof (value))) !=
	    sizeof (value)) {
		fprintf(stdout, "kgmon: kernel read error\n");
		exit(11);
	}
	return (value);
}


static void
ioctl_error(int code)
{
	switch (code) {
	case (EALREADY) :
		fprintf(stdout, "profiling is already initialized\n");
		break;
	case (ENOTINIT) :
		fprintf(stdout, "profiling is not initialized\n");
		break;
	case (EPROF_UNDEF) :
		fprintf(stdout, "%s%s",
			"this kernel was not compiled with ",
			"profiling\n");
		break;
	case (ENOMEM) :
		fprintf(stdout, "%s%s",
		    "there is not enough memory	( in Sysmap? ) ",
		    "to allocate profiling buffers\n");
		break;
	case (EPROFILING) :
		fprintf(stdout, "%s%s%s%s",
			"profiling is on, please turn it off",
			"and deallocate the profile buffers\n",
			"( using kgmon -d ), and then ",
			"re-initialize the buffers\n");
		break;
	default:
		fprintf(stdout, "profile ioctl error %d\n",
		    code);
		if (errno == ENOENT) {
			fprintf(stdout, NO_MOD1);
			fprintf(stdout, NO_MOD2);
			fprintf(stdout, NO_MOD3);
			fprintf(stdout, NO_MOD4);
		}
	}
	exit (5);
}

static void
open_error()
{

	fprintf(stdout, "profile open error %d\n", errno);
	if (errno == ENOENT) {
		fprintf(stdout, NO_MOD1);
		fprintf(stdout, NO_MOD2);
		fprintf(stdout, NO_MOD3);
		fprintf(stdout, NO_MOD4);
	}
	exit (5);
}

int
get_info(int id)
{
	int 	i, j, k;
	int	count;
	off_t 	off;
	int	mode;
	int	value;
	int	retval;
	char    *cred = NULL;
	char    *data = NULL;
	struct	cpu	*cpu_ptr;
	int 	mask = 0x00000001;

	for (i = 0; i < CPUS; i++) {
		which_cpus[i] = 0;
	}
	if ((rc = ioctl(id, NCPUS_PROFILING, data, cred, &retval)) < 1) {
		ioctl_error(errno);
	}
	if (debug) {
		printf("ioctl returned %x for rc and %x for retval\n",
			rc, retval);
	}
	how_many_cpus = 0;
	for (i = 0; i < CPUS; i++) {
		k = (rc & mask);
		how_many_cpus += k;
		if (k) {
			if (debug) {
				printf("rc is %x, mask is %x and k is %x\n",
				    rc, mask, k);
			}
			which_cpus[i] = PROFILE_ON;
		}
		rc = (rc >> 1);
	}
	if (debug) {
		for (i = 0; i < CPUS; i++) {
			if (which_cpus[i] != 0) {
				printf("which_cpus[%d] is on\n", i);
			}
		}
		printf("how_many_cpus = %d\n", how_many_cpus);
	}
	off = (off_t)nl[CPU_STRUCT].n_value;
	count = 0;
	for (i = 0; i < CPUS; i++) {
		if (debug)
			printf("offset for cpu %d = %x\n", i, off);
		if (which_cpus[i]) {
			count++;
			if ((kvm_read(kd, off, (char *)&value,
			    sizeof (value))) != sizeof (value)) {
				fprintf(stdout,
				    "kgmon: get_info read error\n");
			}
			cpu_ptr = (struct cpu *)value;
			if (kvm_read(kd, (off_t)cpu_ptr, (char *)&cpus[i],
			    (sizeof (struct cpu))) != sizeof (struct cpu)) {
				fprintf(stdout,
				    "kvm_read error %d reading cpu struct\n",
				    errno);
				if (debug) {
					printf("cpu_ptr = %x &cpus[%d] = %x\n",
					    cpu_ptr, i, &cpus[i]);
				}
			}
			if (! VALID_CPU(i)) {
				continue;
			}
			if (cpus[i].cpu_profiling == NULL) {
				continue;
			}
			if (kvm_read(kd, (off_t)cpus[i].cpu_profiling,
				(char *)&pr[i], (sizeof (kernp_t))) !=
				sizeof (kernp_t)) {
				fprintf(stdout,
				    "kvm_read error %d reading ",
				    errno);
				fprintf(stdout, "profiling struct\n");
			}
			mode = pr[i].profiling;
			if (count == how_many_cpus)
				return (0);
		}
		off += (sizeof (struct cpu *));
		if (how_many_cpus == 1) {
			return (0);
		}
	}
	return (0);
}


main(argc, argv)
int argc;
char *argv[];
{
	int	mode;
	int	disp;
	int	defined;
	int 	rc, id;
	long 	moddebug;
	int 	no_unload;
	int	retval;
	char    *cred;
	char    *data;
	char 	*cmdname;
	boolean_t	snapshotting;
	boolean_t report = B_TRUE;
	int	openmode = O_RDWR;

	cmdname = argv[0];
	if ((kd = kvm_open(system, kmemf, NULL, openmode, cmdname))
	    == NULL) {
		fprintf(stdout, "error %d opening %s\n", errno,
		    system);
		exit(12);
	}
	if (kvm_nlist(kd, nl) < 0) {
		fprintf(stdout, "%s: no namelist\n",
		    system == NULL ? "/kernel/unix" : system);
		exit(13);
	}
	if ((id = open(PROFILER, O_RDONLY)) < 0) {
		open_error();
	}
	defined = (int)nl[MCOUNT].n_value;
	if (defined == NULL) {
		fprintf(stdout,
		    "profiling is not compiled into this kernel\n");
		exit(14);
	}
	kernel_base = (u_int)nl[KERNELBASE].n_value;
	Sysbase = (caddr_t)nl[SYSBASE].n_value;
	Syslimit = (caddr_t)nl[SYSLIMIT].n_value;
	etext = (caddr_t)nl[ETEXT].n_value;
	ncpus = kfetch(NCPUS);
	if (debug)
		fprintf(stdout, "ncpus from kvm_read is %d\n",
			ncpus);
	cred = data = (char *)NULL;
	status_only = B_FALSE;
	if (argc == 1) {
		if ((rc = get_info(id)) == -1)
			exit(15);
		status_only = B_TRUE;
		report = B_TRUE;
		mode = PROFILE_QUERY;
		turnonoff(mode, report, status_only);
		exit(16);
	}
	argc--, argv++;
	while (argc > 0 && argv[0][0] == '-') {
		rc = get_info(id);
		snapshotting = B_FALSE;
		switch (argv[0][1]) {
		case 'i' :
			{
				fprintf(stdout, "one moment ");
				fflush(stdout);
				fprintf(stdout, "\n");
				if ((rc = ioctl(id, INIT_PROFILING, data,
				    cred, &retval)) != 0) {
					ioctl_error(errno);
				}
				fprintf(stdout,
					"profiling has been initialized\n");
				rc = get_info(id);
				break;
			}
		case 'b':
			{
				disp = PROFILE_ON;
				report = B_TRUE;
				status_only = B_FALSE;
				turnonoff(disp, report, status_only);
				break;
			}
		case 'h':
			{
				disp = PROFILE_OFF;
				report = B_TRUE;
				status_only = B_FALSE;
				turnonoff(disp, report, status_only);
				break;
			}
		case 'r':
			{
				if ((rc = resetstate()) == 0) {
					fprintf(stdout, "%s%s",
						"profiling buffers have ",
						"been reset.\n");
				}
				break;
			}
		case 's':
			{
				snapshotting = B_TRUE;
			}
		case 'p':
			{
				if ((rc = dumpstate(snapshotting)) != 0) {
					fprintf(stdout,
						"profiling data not dumped\n");
				} else {
					fprintf(stdout, "%s%s",
					    "profiling data has been ",
					    "dumped to gmon.out\n");
				}
				break;
			}
		case 'd' :
			{
				if ((rc = ioctl(id, DEALLOC_PROFILING, data,
				    cred, &retval)) != 0) {
					ioctl_error(errno);
				} else {
					fprintf(stdout, "%s%s",
					    "profiling buffers have ",
						"been deallocated\n");
				}
				break;
			}
		default:
			{
				fprintf(stdout,
				    "Usage: kgmon [ -i -b -h -r -p -s -d ]\n");
				fprintf(stdout,
				    "	-i = initialize profiling buffers\n");
				fprintf(stdout,
				    "	-b = begin profiling\n");
				fprintf(stdout,
				    "	-h = halt profiling\n");
				fprintf(stdout,
				    "	-r = reset the profiling buffers\n");
				fprintf(stdout,
				    "	-p = dump the profiling buffers\n");
				fprintf(stdout,
				    "	-s = snap shot the profiling data\n");
				fprintf(stdout,
				    "	-d = deallocate profiling buffers\n");
				exit (5);
			}
		}
		if ((rc = close(id)) != 0) {
			fprintf(stdout, "error %d closing profile\n",
			    errno);
		}
		argc--, argv++;
	}
	kvm_close(kd);
	exit(0);
	/* NOTREACHED */
}
