/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _SYS_KOBJ_H
#define	_SYS_KOBJ_H

#pragma ident	"@(#)kobj.h	1.15	92/07/14 SMI"

#include <sys/modctl.h>
#include <sys/elf.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * List of modules maintained by kobj.c
 */
struct module_list {
	struct module_list *next;
	struct module *mp;
};

#define	KOBJ_HASHSZ 101

struct module {
	struct kobj_symbol_info *syminfo;
	int total_allocated;

	Elf32_Ehdr hdr;
	char *shdrs;
	Elf32_Shdr *symhdr, *strhdr;

	char *depends_on;

	unsigned int symsize;
	char *symspace;	/* symbols + strings + hashtbl, or NULL */
	int symswappable;

	unsigned int space_size;
	char *space; /* text, data, bss */

	unsigned int symtbl_section;
	/* pointers into symspace, or NULL */
	char *symtbl;
	char *strings;
	unsigned int *buckets;
	unsigned int *chains;

	unsigned int nsyms;

	unsigned int bss_align;
	unsigned int bss_size;
	unsigned int bss;

	struct module_list *head, *tail;
};

/*
 * This structure is for the debugger, and it is separate
 * from the main structures so we don't have to change it
 * as often
 */
struct kobj_symbol_info {
	struct kobj_symbol_info *next;
	unsigned int base1, len1;
	unsigned int base2, len2;
	unsigned int base3, len3;
	int nsyms;
	int symsize;
	char *symtbl;
	int string_size;
	char *strings;
	int hash_size;
	unsigned int *buckets;
	unsigned int *chains;
	int *byaddr;
	int version;
	int id;
};


struct kobj_mem {
	struct kobj_mem	*km_next;
	struct kobj_mem *km_prev;
	ulong_t		km_addr;
	size_t		km_size;
	ulong_t		km_alloc_addr;
	size_t		km_alloc_size;
};

struct _buf {
	int		_cnt;
	char		*_ptr;
	char		*_base;
	int		 _size;
	int		 _fd;
	int		 _off;
	char 		*_name;
	int		_ln;
};

#define	kobj_filename(p) ((p)->_name)
#define	kobj_linenum(p)  ((p)->_ln)
#define	kobj_newline(p)	 ((p)->_ln++)
#define	kobj_getc(p)	(--(p)->_cnt >= 0 ? ((int)*(p)->_ptr++):kobj_filbuf(p))
#define	kobj_ungetc(p)	 (++(p)->_cnt > (p)->_size ? -1 : ((int)*(p)->_ptr--))

#define	B_OFFSET(f_offset) (f_offset & (MAXBSIZE-1))	/* Offset into buffer */
#define	F_PAGE(f_offset)   (f_offset & ~(MAXBSIZE-1))	/* Start of page */

#ifdef __STDC__

void kobj_sym_insert(struct module *, char *, int);
void kobj_load_module(struct modctl *, int);
void kobj_unload_module(struct modctl *);
void kobj_set_linkage(void *, void *);
void *kobj_get_linkage(void *);
void *kobj_id_to_module(int, int);
unsigned int kobj_lookup(void *, char *);
Elf32_Sym *kobj_lookup_all(struct module *, char *, int);
int kobj_addrcheck(void *, caddr_t);
int kobj_module_to_id(void *);
int kobj_getmodinfo(void *, struct modinfo *);
int kobj_get_needed(void *, short *, int);
unsigned int kobj_getsymvalue(char *, int);
char *kobj_getsymname(unsigned int, unsigned int *);

int kobj_open(char *);
struct _buf *kobj_open_path ();
int kobj_read(int, char *, unsigned int, unsigned int);
void kobj_close(int);
char *kobj_getsymname(unsigned int, unsigned int *);
void *kobj_zalloc(size_t size, int flag);
void kobj_free(void *address, size_t size);
struct _buf *kobj_open_file(char *pathname);
void kobj_close_file(struct _buf *file);
int kobj_read_file(struct _buf *file, char *buf, unsigned size, unsigned off);
unsigned int kobj_getelfsym(char *name, void *mp, int *size);


#else

void kobj_sym_insert();
void kobj_load_module();
void kobj_unload_module();
void kobj_set_linkage();
void *kobj_get_linkage();
void *kobj_id_to_module();
unsigned int kobj_lookup();
Elf32_Sym *kobj_lookup_all();
int kobj_addrcheck();
int kobj_module_to_id();
int kobj_getmodinfo();
int kobj_get_needed();
unsigned int kobj_getsymvalue();
char *kobj_getsymname();

int kobj_open();
struct _buf *kobj_open_path ();
int kobj_read();
void kobj_close();
char *kobj_getsymname();
void *kobj_zalloc();
void kobj_free();

struct _buf *kobj_open_file();
void kobj_close_file();
int kobj_read_file();

#endif

#ifdef	__cplusplus
}
#endif

#endif /* !_SYS_KOBJ_H */
