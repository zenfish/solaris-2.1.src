/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * ksyms.h - definitions for the ksyms driver.
 */

#ifndef	_SYS_KSYMS_H
#define	_SYS_KSYSM_H

#ident	"@(#)ksyms.h	1.4	92/07/14 SMI"

#include <sys/types.h>
#include <sys/elf.h>
#include <sys/thread.h>

#ifdef	__cplusplus
extern "C" {
#endif

/* generic definitions */
struct elf_image {
	int index;			/* image index identifier */
	int refcnt;			/* reference count */
	int curr_mod_mix;		/* cookie reflecting cur mod mix */
	caddr_t	elf_base;		/* base address of ELF image */
	u_int elf_size;			/* size of ELF image */
};
#define	KSYMS_IMAGES	10		/* number of ELF images */
#define	KSYMS_NUMCLONES	20		/* number of clone devices */

/* ELF headers section */
#define	SHSTRTABLE	"\0.symtab\0.strtab\0.shstrtab\0"

struct ksyms_headers {
	Elf32_Ehdr	elf_hdr;	/* Elf file header */
	Elf32_Phdr	text_phdr;	/* text program header */
	Elf32_Phdr	data_phdr;	/* data program header */
	Elf32_Shdr	null_shdr;	/* first shdr is null */
	Elf32_Shdr	sym_shdr;	/* symtab shdr */
	Elf32_Shdr	str_shdr;	/* strtab shdr */
	Elf32_Shdr	shstr_shdr;	/* shstrtab shdr */
	char		shstr_raw[sizeof (SHSTRTABLE)];
};

/* exported function declarations */
extern void		ksyms_init();
extern void		ksyms_reset();
extern void		ksyms_cleanup(int);
extern void		ksyms_clsclone(dev_t);
extern int		ksyms_create(dev_t *);
extern struct elf_image	*ksyms_elfimage(dev_t);

/* externs */
extern struct elf_image **ksyms_clones;	/* defined in subr.c */
extern struct elf_image **ksyms_image;	/* defined in subr.c */
extern int nksyms_images;	/* tunable: MAX # of ELF images */
extern int nksyms_clones;	/* tunable: MAX # of clone devices */
extern int ksyms_oneimage;	/* tunable: set if only one image allowed */
extern kmutex_t *clone_mtx;	/* protect clone list */
extern kmutex_t *image_mtx;	/* protect image list */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_KSYMS_H */
