#ident	"@(#)readfile.c	1.35	92/07/14 SMI"
/*
 * Copyright (c) 1985-1991 Sun Microsystems, Inc.
 */

#include <sys/sysmacros.h>
#include <sys/exechdr.h>
#include <sys/elf.h>
#include <sys/bootconf.h>

extern int	get_progmemory(caddr_t vaddr, u_int size, int align);
extern int 	verbosemode;

union {
	struct exec X;
	Elf32_Ehdr Elfhdr;
} ex;

#define	x ex.X
#define	elfhdr ex.Elfhdr


int use_align = 0;

/*
 * Read in a Unix executable file and return its entry point.
 * Handle the various a.out formats correctly.
 * "fd" is the standalone file descriptor to read from.
 * Print informative little messages if "print" is on.
 * Returns -1 for errors.
 *
 */

#ifdef DEBUG
static int debug = 1;
#else DEBUG
static int debug = 0;
#endif DEBUG

#define	dprintf		if (debug) printf

extern int (*readelf())();

int (*
readfile(int fd, int print))()
{
	register int i;
	register int shared = 0;

	dprintf("fd = %x\n",fd);

	i = read(fd, (char *)&elfhdr, sizeof elfhdr);
	if (x.a_magic == ZMAGIC || x.a_magic == NMAGIC)
		shared = 1;
	if (i != sizeof(elfhdr)) {
		printf("Error reading ELF header.\n");
		return ((int (*)()) -1);
	}
	if (!shared && x.a_magic != OMAGIC) {
	    if (*(int *)(((Elf32_Ehdr *)&x)->e_ident) == *(int *)(ELFMAG)) {
		if (verbosemode) {
			dprintf("calling readelf, elfheader is:\n");
			dprintf("e_ident\t0x%x, 0x%x, 0x%x, 0x%x\n",
			    *(int *)&elfhdr.e_ident[0],
			    *(int *)&elfhdr.e_ident[4],
			    *(int *)&elfhdr.e_ident[8],
			    *(int *)&elfhdr.e_ident[12]);
			dprintf("e_machine\t0x%x\n", elfhdr.e_machine);
			dprintf("e_entry\t0x%x\n", elfhdr.e_entry);
			dprintf("e_shoff\t0x%x\n", elfhdr.e_shoff);
			dprintf("e_shnentsize\t0x%x\n", elfhdr.e_shentsize);
			dprintf("e_shnum\t0x%x\n", elfhdr.e_shnum);
			dprintf("e_shstrndx\t0x%x\n", elfhdr.e_shstrndx);
		}
			return (readelf(fd, print, &elfhdr));
	    } else {
		printf("File not executable.\n");
		return ((int (*)()) -1);
	    }
	}
	return ((int (*)()) -1);
}


int (*
readelf(int fd, int print, Elf32_Ehdr *elfhdrp))()
{

	Elf32_Phdr phdr;	/* program header */
	int i;
	caddr_t  loadaddr;
	int text_addr = 0;
	int text_size = 0;
	u_int	size;
	caddr_t	entrypt;
	int	align = 0;

	if (elfhdrp->e_phnum == 0 || elfhdrp->e_phoff == 0) 
		goto elferror;

	loadaddr = entrypt = (caddr_t)elfhdrp->e_entry;
	if (verbosemode)
		dprintf("Entry point: 0x%x\n",entrypt);
	if (print) 
		printf("Size: ");

	for (i = 0; i < (int)elfhdrp->e_phnum; i++) {
		if (verbosemode) {
			dprintf("Doing header %d\n", i);
		}
		dprintf("lseek: args = %x, %x, %x\n",fd, elfhdrp->e_phoff +
                    (elfhdrp->e_phentsize * i), 0);
		if (lseek(fd, elfhdrp->e_phoff +
		    (elfhdrp->e_phentsize * i), 0) == -1) {
			goto elferror;
		}
		if (read(fd, &phdr, sizeof (phdr)) != sizeof (phdr)) {
			goto elferror;
		}

		if (verbosemode) {
			dprintf("phdr\n");
			dprintf("\t.p_offset = %x, .p_vaddr = %x\n",
				phdr.p_offset,phdr.p_vaddr);
			dprintf("\t.p_memsz = %x, .p_filesz = %x\n",
				phdr.p_memsz, phdr.p_filesz);
		}

		if (phdr.p_type == PT_LOAD) {
			if (verbosemode) {
				dprintf("seeking to 0x%x\n", 
						phdr.p_offset);
			}
			if (lseek(fd, phdr.p_offset, 0) == -1) {
				goto elferror;
			}
			if (print)
				printf("%d+", phdr.p_filesz);
			if ((phdr.p_flags & (PF_X | PF_W)) == PF_X) {
				/* text start */
				text_addr = phdr.p_vaddr;	
				/* text size */
				text_size = phdr.p_filesz;	
				if (verbosemode) {
					dprintf("text_addr 0x%x, text_size 0x%x\n", 
						text_addr, text_size);
				}
			}

			/*
			 * The ELF format specifies the load addr 
			 * of the data segment, and it is most 
			 * likely NOT contiguous with
			 * the text segment.  To account for this, 
			 * we must offset our loadaddr.
			 */
			if (phdr.p_vaddr > (text_addr + text_size)) {
				loadaddr = (caddr_t)phdr.p_vaddr;
				if (verbosemode) {
					dprintf("p_vaddr 0x%x, text + size 0x%x\n", 
					phdr.p_vaddr, text_addr + text_size);
				}
			}

			if (phdr.p_align && use_align) {
				align = phdr.p_align;
				dprintf("Setting alignment to %x\n",align);
			}

			/*
			 * We're all setup to read.
			 * Now let's allocate some memory.
			 */

			if (phdr.p_memsz <= phdr.p_filesz) {

					/* just the text, thank you */
				if (get_progmemory(loadaddr,phdr.p_filesz,align))
					goto elferror;

			} else {	
				/* alloc enuf for bss, too */
				if (get_progmemory(loadaddr,phdr.p_memsz,align))
					goto elferror;
			}

			if (verbosemode) {
				dprintf("reading 0x%x bytes into 0x%x\n",
				    phdr.p_filesz, loadaddr);
			}
			if (read(fd, loadaddr, phdr.p_filesz) != 
					phdr.p_filesz) {
				goto elferror;
			}
			loadaddr += phdr.p_filesz;

			/* zero out BSS */
			if (phdr.p_memsz > phdr.p_filesz) {
				if (verbosemode) {
					dprintf("bss from 0x%x size 0x%x\n", 
						loadaddr, 
						phdr.p_memsz - 
						phdr.p_filesz);
				}

				bzero(loadaddr, (phdr.p_memsz - 
					phdr.p_filesz));
				if (print)
					printf("%d Bytes\n",
						phdr.p_memsz - 
						phdr.p_filesz);
			}
		}
	}
	return (int(*)())(entrypt);
elferror:
	printf("Elf read error.\n");
	return ((int (*)()) -1);
}

