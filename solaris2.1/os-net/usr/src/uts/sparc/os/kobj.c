/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 */

#pragma ident	"@(#)kobj.c	1.26	92/07/14 SMI"

/*
 * This provides three functions to the rest of the kernel:
 *
 *  void *kobj_load_module()
 *	load the named file into the kernel, and return a handle
 *
 *  int kobj_unload_module()
 *	unload the module
 *
 *  unsigned int kobj_lookup()
 *	return the value of a symbol in a module
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/kma.h>
#include <sys/modctl.h>
#include <sys/map.h>
#include <sys/reboot.h>
#include <sys/bootconf.h>
#include <sys/cmn_err.h>

#include <vm/seg_kp.h>

#include <sys/uio.h>
#include <sys/file.h>
#include <sys/vnode.h>
#include <sys/user.h>

#ifdef sparc
#define	ELF_TARGET_SPARC
#endif
#include <sys/elf.h>

#include <sys/kobj.h>

extern struct kobj_symbol_info *kobj_symbol_info;

#ifndef MOD_MAX_MODULES
#define	MOD_MAX_MODULES 100
#endif

#define	KOBJ_SPACE (512 * 1024)
#define	KOBJ_MAP_SEGMENTS (MOD_MAX_MODULES)
static struct map *kobj_map;
static char *kobj_map_space;
int kobj_map_space_len = KOBJ_SPACE;

static struct kobj_mem kobj_mem_head;

static struct kobj_stat {
	int nalloc;
	int nfree;
	int nalloc_calls;
	int nfree_calls;
	int kmem_allocs;
	int nchunks;
} kobj_stat;


/* round A up to next multiple of B */
#define	ALIGN(a, b) ((b) == 0 ? (a) : ((((a) + (b) - 1) / (b)) * (b)))

#ifdef __STDC__
#define	_(a) a
#else
#define	_(a) ()
#endif

extern int modrootloaded;
extern int swaploaded;
extern int moddebug;
static int loading_kernel_module;
static struct module *kernel_module;

extern struct bootops *bootops;

int strcmp _((char *, char *));
int strlen _((char *));
char *strcpy _((char *, char *));
void modprintf _((char *, ...));
int splimp ();
int splx ();
int mapinit ();
int kcopy ();

#ifdef USER_TEST_MODE
#define	segvn_create 0
#define	kzfod_argsp 0
#endif

extern struct as kas;

Elf32_Sym *kobj_lookup_all _((struct module *, char *, int));
static Elf32_Sym *lookup_one _((struct module *, char *));
static int do_symbols _((struct module *, unsigned int, struct _buf *));
static int do_relocate _((struct module *, char *, int, int, Elf32_Shdr *));
static int get_progbits_size _((struct module *, struct _buf *));
static int get_progbits _((struct module *, struct _buf *));
static int get_syms _((struct module *, struct _buf *));
static int do_dependents _((struct modctl *, int));
static int do_common _((struct module *, struct _buf *));
static int do_relocations _((struct module *, struct _buf *));
static void free_module_data _((struct module *));
static int kobj_map_setup _((void));
static int kobj_qsort _((char *, int, int, int (*)(), char *));
static int kobj_sym_compare _((int *, int *, struct module *));
static unsigned int hash_name _((char *));

/* Used by obpsym: OBP symbol table callbacks */
char *kobj_searchsym _((struct module *, u_int, u_int *));
/* could be changed to static, if USER_TEST_MODE is removed */
void kobj_sym_insert _((struct module *, char *, int));

#ifdef USER_TEST_MODE
int load_base_aout _((struct module *));
#endif

int
kobj_getmodinfo (xmp, modinfo)
	void *xmp;
	struct modinfo *modinfo;
{
	struct module *mp;
	mp = (struct module *)xmp;
	modinfo->mi_base = mp->space;
	modinfo->mi_size = mp->space_size;
	return (0);
}

/* return non-zero for a bad address */
int
kobj_addrcheck (xmp, adr)
	void *xmp;
	caddr_t adr;
{
	struct module *mp;

	mp = (struct module *)xmp;
	if (mp == kernel_module) {
#ifdef USER_TEST_MODE
		extern char etext[];
		if (adr >= (caddr_t)0 && adr < etext)
			return (0);
#else
		extern char E_Syslimit[];
		if (adr >= (caddr_t)KERNELBASE && adr < (caddr_t)E_Syslimit)
			return (0); /* ok, it's a kernel address */
#endif
		return (1);
	}

	if (adr >= mp->space && adr < mp->space + mp->space_size)
		return (0); /* ok */
	if (mp->bss && adr >= (caddr_t)mp->bss &&
		adr < (caddr_t)mp->bss + mp->bss_size)
		return (0);
	return (1);
}

void
kobj_load_module(struct modctl *modp, int use_path)
{
	register char *filename = modp->mod_filename;
	register char *modname = modp->mod_modname;
	register int id = modp->mod_id;
	int i;
	int n;
	struct _buf *file;
	struct module *mp = NULL;
	static int map_error;
	int *byaddr;
	int kernel_size;

	ASSERT(modp->mod_busy && modp->mod_mp == NULL);

	if (kernel_module == NULL)
		loading_kernel_module = 1;

	if (swaploaded && kobj_map_space == NULL && map_error == 0) {
		if (kobj_map_setup () < 0)
			map_error = 1;
	}

	if ((mp = (struct module *)kobj_zalloc(sizeof (*mp),
	    KM_SLEEP)) == NULL)
		goto bad;

	if ((file = kobj_open_path(filename, use_path)) == (struct _buf *)-1)
		goto bad;

	if (kobj_read_file(file, (char *)&mp->hdr, sizeof (mp->hdr), 0) < 0) {
		modprintf ("kobj_load_module: %s read header failed\n",
		    modname);
		goto bad;
	}
	for (i = 0; i < SELFMAG; i++) {
		if (mp->hdr.e_ident[i] != ELFMAG[i]) {
#ifdef USER_TEST_MODE
			if (loading_kernel_module) {
				loading_kernel_module = 0;
				kernel_module = mp;
				if (load_base_aout (mp) >= 0)
					return (mp);
			}
#endif
			if (moddebug & MODDEBUG_ERRMSG)
				modprintf ("%s not an elf module\n", modname);
			goto bad;
		}
	}

	n = mp->hdr.e_shentsize * mp->hdr.e_shnum;
	mp->shdrs = kobj_zalloc(n, KM_SLEEP);
	if (mp->shdrs == NULL)
		goto bad;

	if (kobj_read_file (file, mp->shdrs, n, mp->hdr.e_shoff) < 0) {
		modprintf ("kobj_load_module: %s error reading \
section headers\n",
		    modname);
		goto bad;
	}

	if (loading_kernel_module == 0) {
		/* read in sections */
		if (get_progbits (mp, file) < 0) {
			modprintf ("%s error reading sections\n", modname);
			goto bad;
		}
	} else {
		if ((kernel_size = get_progbits_size(mp, file)) < 0) {
			modprintf("error reading kernel size\n");
			goto bad;
		}
	}
	/* read in symbols; adjust values for each section's real address */
	if (get_syms (mp, file) < 0) {
		modprintf ("%s error reading symbols\n", modname);
		goto bad;
	}

	/*
	 * Get the mutex to make life easy in the ksyms driver.
	 */
	mutex_enter(&mod_lock);
	ASSERT(modp->mod_mp == NULL);
	modp->mod_mp = mp;
	mod_mix_changed++;
	mutex_exit(&mod_lock);

	if (loading_kernel_module == 0) {
		/* load all dependents */
		if (kobj_do_dependents(modp) < 0) {
			modprintf("%s error doing dependents\n", modname);
			goto bad;
		}

		/*
		 * resolve undefined and common symbols,
		 * also allocates common space
		 */
		if (do_common(mp, file) < 0) {
			modprintf ("%s error doing common\n", modname);
			goto bad;
		}
		/* process relocation tables */
		if (do_relocations(mp, file) < 0) {
			modprintf ("%s error doing relocations\n", modname);
			goto bad;
		}
	}

	kobj_close_file (file);

	if (boothowto & RB_DEBUG) {
		mp->syminfo = (struct kobj_symbol_info *)
		    kobj_zalloc(sizeof (struct kobj_symbol_info), KM_SLEEP);
		mp->syminfo->version = 0;
		mp->syminfo->id = id;
		mp->syminfo->base1 = loading_kernel_module ? KERNELBASE :
		    (unsigned int)mp->space;
		mp->syminfo->len1 = loading_kernel_module ? kernel_size :
		    mp->space_size;
		mp->syminfo->base2 = mp->bss;
		mp->syminfo->len2 = mp->bss_size;
		mp->syminfo->base3 = 0;
		mp->syminfo->len3 = 0;
		mp->syminfo->nsyms = mp->nsyms;
		mp->syminfo->symsize = mp->symhdr->sh_entsize;
		mp->syminfo->symtbl = mp->symtbl;
		mp->syminfo->string_size = mp->strhdr->sh_size;
		mp->syminfo->strings = mp->strings;
		mp->syminfo->hash_size = KOBJ_HASHSZ;
		mp->syminfo->buckets = mp->buckets;
		mp->syminfo->chains = mp->chains;

		byaddr = (int *)kobj_zalloc(sizeof (int) * mp->nsyms, KM_SLEEP);
		for (i = 0; i < mp->nsyms; i++)
			byaddr[i] = i;
		if (kobj_qsort ((char *)byaddr, mp->nsyms, sizeof (int),
			kobj_sym_compare, (char *)mp) < 0) {
			kobj_free (byaddr, mp->nsyms * sizeof (int));
			mp->syminfo->byaddr = NULL;
		} else {
			mp->syminfo->byaddr = byaddr;
		}

		if (kobj_symbol_info == NULL) {
		/*
			 * Kernel symbol table is first
			 */
			mp->syminfo->next = kobj_symbol_info;
			kobj_symbol_info = mp->syminfo;

		} else {
			mp->syminfo->next = kobj_symbol_info->next;
			kobj_symbol_info->next = mp->syminfo;
		}
	}
	if (loading_kernel_module) {
		loading_kernel_module = 0;
		kernel_module = mp;
	}

	return;
bad:
	if (file != (struct _buf *)-1)
		kobj_close_file(file);
	free_module_data(mp);

	/*
	 * Get the mutex to make life easy in the ksyms driver.
	 */
	mutex_enter(&mod_lock);
	modp->mod_mp = NULL;
	mutex_exit(&mod_lock);
}

void
kobj_unload_module (modp)
	struct modctl *modp;
{
	mutex_enter(&mod_lock);
	free_module_data((struct module *)modp->mod_mp);
	modp->mod_mp = NULL;
	mod_mix_changed++;
	mutex_exit(&mod_lock);
}

static void
free_module_data (mp)
	struct module *mp;
{
	struct kobj_symbol_info *si, **sip;
	struct module_list *mlp, *tmp;

	if (mp == NULL)
		return;

	for (sip = &kobj_symbol_info, si = *sip;
	    si;
	    sip = &si->next, si = *sip) {
		if (si == mp->syminfo) {
			*sip = si->next;
			if (si->byaddr)
				kobj_free(si->byaddr,
				    mp->nsyms * sizeof (int));
			kobj_free (si, sizeof (*si));
			break;
		}
	}

	mlp = mp->head;
	while (mlp) {
		tmp = mlp;
		mlp = mlp->next;
		kobj_free((char *)tmp, sizeof (*tmp));
	}
	if (mp->bss)
		kobj_free ((void *)mp->bss, mp->bss_size);
	if (mp->symspace)
		if (mp->symswappable)
			rmfree(kobj_map, mp->symsize, (u_long)mp->symspace);
		else
			kobj_free(mp->symspace, mp->symsize);
	if (mp->space)
		kobj_free (mp->space, mp->space_size);
	if (mp->symhdr)
		kobj_free(mp->symhdr, mp->hdr.e_shentsize);
	if (mp->shdrs)
		kobj_free(mp->shdrs,
		    mp->hdr.e_shentsize * mp->hdr.e_shnum);
	kobj_free((char *)mp, sizeof (*mp));
}

static int
get_progbits_size(mp, file)
	struct module *mp;
	struct _buf *file;
{

	unsigned int bits_align, bits_ptr;
	unsigned int secnum;
	Elf32_Shdr *shp;

	/*
	 * loop through sections to find out how much space we need
	 * for text, data, (also bss that is already assigned)
	 */
	bits_align = 0;
	bits_ptr = 0;
	for (secnum = 1; secnum < mp->hdr.e_shnum; secnum++) {
		shp = (Elf32_Shdr *)(mp->shdrs + secnum * mp->hdr.e_shentsize);
		if (!(shp->sh_flags & SHF_ALLOC))
			continue;
		if (!loading_kernel_module && shp->sh_addr != 0) {
			modprintf ("%s non-zero sect addr in input file\n",
			    file->_name);
			return (-1);
		}
		if (shp->sh_addralign > bits_align)
			bits_align = shp->sh_addralign;
		bits_ptr = ALIGN (bits_ptr, shp->sh_addralign);
		bits_ptr += shp->sh_size;
	}
	return (bits_ptr);
}

static int
get_progbits (mp, file)
	struct module *mp;
	struct _buf *file;
{
	unsigned int bits_align, bits_ptr;
	unsigned int secnum;
	Elf32_Shdr *shp;

	/*
	 * loop through sections to find out how much space we need
	 * for text, data, (also bss that is already assigned)
	 */
	bits_align = 0;
	bits_ptr = 0;
	if ((bits_ptr = get_progbits_size(mp, file)) == -1)
		return (-1);

	mp->space_size = bits_ptr;
	if ((mp->space = kobj_zalloc(mp->space_size, KM_SLEEP)) == NULL)
		return (-1);
	bits_ptr = (unsigned int)mp->space;

	/* now loop though sections assigning addresses and loading the data */
	for (secnum = 1; secnum < mp->hdr.e_shnum; secnum++) {
		shp = (Elf32_Shdr *)(mp->shdrs + secnum * mp->hdr.e_shentsize);
		if (!(shp->sh_flags & SHF_ALLOC))
			continue;

		bits_ptr = ALIGN (bits_ptr, shp->sh_addralign);
		if (shp->sh_type == SHT_PROGBITS) {
			if (kobj_read_file (file, (char *)bits_ptr,
			    shp->sh_size, shp->sh_offset) < 0)
				return (-1);
		}
		shp->sh_type = SHT_PROGBITS;
		shp->sh_addr = bits_ptr;

		bits_ptr += shp->sh_size;
	}
	return (0);
}

static int
kobj_sym_compare (a, b, mp)
	int *a, *b;
	struct module *mp;
{
	unsigned int v1, v2;
	char *symtbl;
	int entsize;

	symtbl = mp->symtbl;
	entsize = mp->symhdr->sh_entsize;

	v1 = ((Elf32_Sym *)(symtbl + *a * entsize))->st_value;
	v2 = ((Elf32_Sym *)(symtbl + *b * entsize))->st_value;
	if (v1 < v2)
		return (-1);
	else if (v1 > v2)
		return (1);
	else
		return (0);
}

static int
get_syms (mp, file)
	struct module *mp;
	struct _buf *file;
{
	unsigned int secnum;
	Elf32_Shdr *shp;
	int i;
	Elf32_Sym *sp, *ksp;
	char *symname;

	extern char stubs_base[], stubs_end[];

	/* find the section header for the symbol table */
	for (secnum = 1; secnum < mp->hdr.e_shnum; secnum++) {
		shp = (Elf32_Shdr *)(mp->shdrs + secnum * mp->hdr.e_shentsize);
		if (shp->sh_type == SHT_SYMTAB) {
			mp->symtbl_section = secnum;
			mp->symhdr = kobj_zalloc(mp->hdr.e_shentsize, KM_SLEEP);
			if (mp->symhdr == NULL)
				return (-1);
			kcopy(shp, mp->symhdr, mp->hdr.e_shentsize);
			break;
		}
	}

	/* get the associated string table header */
	if (mp->symhdr->sh_link >= mp->hdr.e_shnum)
		return (-1);
	mp->strhdr = (Elf32_Shdr *)
		(mp->shdrs + mp->symhdr->sh_link * mp->hdr.e_shentsize);

	mp->nsyms = mp->symhdr->sh_size / mp->symhdr->sh_entsize;

	/*
	 * allocate enough space in one chunk for the symbol table, string
	 * table, hash table buckets, and hash table chains
	 */
	mp->symsize = mp->symhdr->sh_size + mp->strhdr->sh_size + sizeof (int)
		+ KOBJ_HASHSZ * sizeof (int) + mp->nsyms * sizeof (int);

	/* make it a multiple of 4, also ensure non-zero */
	mp->symsize = (mp->symsize + 4) & ~3;

	/*
	 * Normally if KADB is present we lock down all symbol tables
	 * and if KADB is not present we unlock all symbol tables.
	 *
	 * There are reasons why users may want to override the default.
	 * One reason is that if the system is not boot with KADB and
	 * keeps crashing for some reason, symbols may not be in
	 * the crash dump unless the symbols are locked down.
	 * Another reason is that locking down symbols may make the
	 * system behave differently than if they are not locked down.
	 * So you may want to boot with KADB but not lock down symbols.
	 *
	 * There are two flags in moddebug to control the locking of symbols.
	 * MODDEBUG_LOCKSYMBOLS forces symbols to be locked down regardless
	 * of the presence of KADB.  If this flag is not set, then
	 * MODDEBUG_UNLOCKSYMBOLS can be set to unlock symbols even when
	 * KADB is present.
	 */
	if (kobj_map_space == NULL) {
		mp->symspace = kobj_zalloc(mp->symsize, KM_SLEEP);
		mp->symswappable = 0;
	} else {
		mp->symspace = (char *)rmalloc_wait(kobj_map, mp->symsize);
		bzero (mp->symspace, mp->symsize);
		mp->symswappable = 1;
	}

	mp->symtbl = mp->symspace;
	mp->strings = mp->symspace + mp->symhdr->sh_size;
	mp->buckets = (unsigned int *)
	    ((((int)mp->strings + mp->strhdr->sh_size) | (sizeof (int)-1)) + 1);
	mp->chains = mp->buckets + KOBJ_HASHSZ; /* buckets is an (uint *) */

	if (kobj_read_file (file, mp->symtbl,
	    mp->symhdr->sh_size, mp->symhdr->sh_offset) < 0 ||
	    kobj_read_file (file, mp->strings,
	    mp->strhdr->sh_size, mp->strhdr->sh_offset) < 0)
		return (-1);

	/*
	 * loop through the symbol table adjusting values to account
	 * for where each section got loaded into memory.  Also
	 * fill in the hash table.
	 */

	for (i = 1; i < mp->nsyms; i++) {
		sp = (Elf32_Sym *)(mp->symtbl + i * mp->symhdr->sh_entsize);

		/* don't adjust the values of symbols in the kernel itself */
		if (loading_kernel_module == 0) {
			if (sp->st_shndx < SHN_LORESERVE) {
				if (sp->st_shndx >= mp->hdr.e_shnum) {
					modprintf ("%s bad shndx in \
symbol %d\n", file->_name, i);
					return (-1);
				}
				shp = (Elf32_Shdr *)
				    (mp->shdrs +
				    sp->st_shndx * mp->hdr.e_shentsize);
				sp->st_value += shp->sh_addr;
			}
		}

		if (sp->st_name == 0)
			continue;
		if (sp->st_name >= mp->strhdr->sh_size)
			return (-1);

		symname = mp->strings + sp->st_name;

		if (kernel_module &&
		    ELF32_ST_BIND (sp->st_info) == STB_GLOBAL) {
			ksp = lookup_one (kernel_module, symname);
			if (ksp && ELF32_ST_BIND (ksp->st_info) == STB_GLOBAL &&
			    sp->st_shndx != SHN_COMMON &&
			    sp->st_shndx != SHN_UNDEF &&
			    (ksp->st_value < (unsigned int)stubs_base ||
			    ksp->st_value >= (unsigned int)stubs_end))
				modprintf ("%s symbol %s multiply defined\n",
				    file->_name, symname);
		}
		kobj_sym_insert (mp, symname, i);
	}
	return (0);
}

int
kobj_do_dependents(struct modctl *modp)
{
	register struct module *mp;
	char *p, *q, *limit;
	Elf32_Sym *sp;
	struct modctl *req;
	struct module_list *mlp;
	int retval = 0;

	char *on_name = NULL;
	mp = modp->mod_mp;

	sp = lookup_one(mp, "_depends_on");
	if (sp) {
		on_name = kobj_zalloc(MODMAXNAMELEN, KM_SLEEP);
		p = (char *)sp->st_value;
		limit = mp->space + mp->space_size;
		/*
		 * make sure the value points within one of the sections for
		 * this module
		 */
		if (p < mp->space || p >= limit) {
			retval =  -1;
			goto out;
		}
		mp->depends_on = p;
		while (1) {
			retval = 0;
			/* skip whitespace */
			while (p < limit && (*p == ' ' || *p == '\t'))
				p++;
			if (p >= limit || *p == 0)
				break;
			q = on_name;
			while (q - on_name <
			    MODMAXNAMELEN && p < limit && *p &&
			    *p != ' ' && *p != '\t') {
				*q++ = *p++;
			}
			*q = 0;
			if ((req = mod_load_requisite(modp, on_name)) == NULL) {
				goto out;
			}

			for (mlp = mp->head; mlp; mlp = mlp->next) {
				if (mlp->mp == req->mod_mp)
					break;	/* already on the list */
			}

			if (mlp == NULL) {
				mlp = (struct module_list *)
				    kobj_zalloc(sizeof (*mlp), KM_SLEEP);

				mlp->mp = req->mod_mp;
				mlp->next = NULL;
				if (mp->tail)
					mp->tail->next = mlp;
				else
					mp->head = mlp;
				mp->tail = mlp;
			}
			mod_release_mod(req);

			/* skip to next whitespace */
			while (p < limit && *p && *p != ' ' && *p != '\t')
				p++;
		}
	} else {
		mp->depends_on = "";
	}

out:
	if (on_name != NULL)
		kobj_free(on_name, MODMAXNAMELEN);
	return (retval);
}

static int
do_relocations(mp, file)
	struct module *mp;
	struct _buf *file;
{
	unsigned int secnum;
	Elf32_Shdr *shp, *rshp;
	unsigned int nreloc;
	void *reltbl = NULL;

	/* do the relocations */
	for (secnum = 1; secnum < mp->hdr.e_shnum; secnum++) {
		rshp = (Elf32_Shdr *)
			(mp->shdrs + secnum * mp->hdr.e_shentsize);
		if (rshp->sh_type == SHT_REL) {
			modprintf("%s can't process type SHT_REL\n",
			    file->_name);
			goto bad;
		}
		if (rshp->sh_type != SHT_RELA)
			continue;
		if (rshp->sh_link != mp->symtbl_section) {
			modprintf("%s reloc for non-default symtab\n",
			    file->_name);
			goto bad;
		}
		if (rshp->sh_info >= mp->hdr.e_shnum) {
			modprintf("do_relocations: %s sh_info out of \
range %d\n", file->_name, secnum);
			goto bad;
		}
		nreloc = rshp->sh_size / rshp->sh_entsize;
		if ((reltbl = kobj_zalloc (rshp->sh_size, KM_SLEEP)) == NULL)
			goto bad;
		if (kobj_read_file(file, reltbl, rshp->sh_size,
		    rshp->sh_offset) < 0) {
			modprintf("do_relocations: %s error reading \
reloc table %d\n", file->_name, secnum);
			goto bad;
		}

		/* get the section header that this reloc table refers to */
		shp = (Elf32_Shdr *)
		    (mp->shdrs + rshp->sh_info * mp->hdr.e_shentsize);

		if (do_relocate(mp, reltbl, nreloc,
		    rshp->sh_entsize, shp) < 0) {
			modprintf("do_relocations: %s do_relocate failed\n",
			    file->_name);
			goto bad;
		}

		kobj_free (reltbl, rshp->sh_size);
		reltbl = NULL;
	}
	return (0);
bad:
	if (reltbl)
		kobj_free (reltbl, rshp->sh_size);
	return (-1);
}


/* the following started life in rtld/sparc/reloc.c */

#define	MASK(n) ((1<<(n))-1)
#define	IN_RANGE(v, n)   ((-(1<<((n)-1))) <= (v) && (v) < (1<<((n)-1)))
#define	IS_PC_RELATIVE(X) (pc_rel_type[(X)] == 1)

/*
 * PC relative relocation if non-zero.
 */
static unsigned char pc_rel_type[] = {
	0,				/* R_SPARC_NONE	*/
	0,				/* R_SPARC_8	*/
	0,				/* R_SPARC_16	*/
	0,				/* R_SPARC_32	*/
	1,				/* R_SPARC_DISP8	*/
	1,				/* R_SPARC_DISP16	*/
	1,				/* R_SPARC_DISP32	*/
	1,				/* R_SPARC_WDISP30	*/
	1,				/* R_SPARC_WDISP22	*/
	0,				/* R_SPARC_HI22	*/
	0,				/* R_SPARC_22	*/
	0,				/* R_SPARC_13	*/
	0,				/* R_SPARC_LO10	*/
	0,				/* R_SPARC_GOT10	*/
	0,				/* R_SPARC_GOT13	*/
	0,				/* R_SPARC_GOT22	*/
	1,				/* R_SPARC_PC10	*/
	1,				/* R_SPARC_PC22	*/
	1,				/* R_SPARC_WPLT30	*/
	0,				/* R_SPARC_COPY	*/
	0,				/* R_SPARC_GLOB_DAT	*/
	0,				/* R_SPARC_JMP_SLOT	*/
	0,				/* R_SPARC_RELATIVE	*/
	0				/* R_SPARC_UA32	*/
};

static int
do_relocate (mp, reltbl, nreloc, relocsize, shp)
	struct module *mp;
	char *reltbl;
	int nreloc;
	int relocsize;
	Elf32_Shdr *shp;
{
	unsigned long baseaddr, stndx;
	register unsigned long off, reladdr, rend;
	register unsigned int rtype;
	register long addend;
	long value;
	Elf32_Sym *symref, *symdef, *symdef1;
	char *name;
	unsigned long *offptr;
	union {
		unsigned long l;
		char c[4];
	} symval;
	int err = 0;
	int symnum;

	reladdr = (unsigned long)reltbl;
	baseaddr = shp->sh_addr;
	rend = reladdr + nreloc * relocsize;

	symnum = -1;
	/* loop through relocations */
	while (reladdr < rend) {
		symnum++;
		rtype = ELF32_R_TYPE(((Elf32_Rela *)reladdr)->r_info);
		off = ((Elf32_Rela *)reladdr)->r_offset;
		stndx = ELF32_R_SYM(((Elf32_Rela *)reladdr)->r_info);
		if (stndx >= mp->nsyms) {
			modprintf ("do_relocate: bad strndx %d\n", symnum);
			return (-1);
		}
		addend = (long) (((Elf32_Rela *)reladdr)->r_addend);
		reladdr += relocsize;


		if (rtype == R_SPARC_NONE)
			continue;

		off += baseaddr;


		/*
		 * if R_SPARC_RELATIVE, simply add base addr
		 * to reloc location
		 */

		if (rtype == R_SPARC_RELATIVE)
			value = baseaddr;

		else {
			/*
			 * get symbol table entry - if symbol is local
			 * value is base address of this object
			 */
			symref = (Elf32_Sym *)
				(mp->symtbl+(stndx * mp->symhdr->sh_entsize));

			if (ELF32_ST_BIND(symref->st_info) == STB_LOCAL) {
				/* *** this is different for .o and .so */
				value = symref->st_value;
			} else {
				/*
				 * global or weak
				 * lookup symbol definition - error
				 * if name not found and reference was
				 * not to a weak symbol - weak
				 * references may be unresolved
				 */
				name = (char *)(mp->strings + symref->st_name);
				symdef1 = kobj_lookup_all (mp, name, 1);
				if (symdef1 == NULL &&
				    ELF32_ST_BIND (symref->st_info)
				    != STB_WEAK) {
					modprintf ("not found: %s\n",
						name);
					err = 1;
					continue;
				} else { /* symbol found  - relocate */
					symdef = symdef1;
					if (symdef == (Elf32_Sym *)0)
						/* undefined weak global */
						continue;
					/*
					 * calculate location of definition
					 * - symbol value plus base address of
					 * containing shared object
					 */
					value = symdef->st_value;

					/*
					 * calculate final value -
					 * if PC-relative, subtract ref addr
					 */
					if (IS_PC_RELATIVE(rtype))
						value -= off;

				} /* end else symbol found */
			} /* end global or weak */
		} /* end not R_SPARC_RELATIVE */

		if (rtype != R_SPARC_UA32 && (off & 3) != 0) {
			modprintf ("unaligned reloc\n");
			return (-1);
		}

		offptr = (unsigned long *)off;

		/*
		 * insert value calculated at reference point
		 * 3 cases - normal byte order aligned, normal byte
		 * order unaligned, and byte swapped
		 * for the swapped and unaligned cases we insert value
		 * a byte at a time
		 */
		symval.l = value;
		switch (rtype) {

		case R_SPARC_GLOB_DAT:  /* 32bit word aligned */
		case R_SPARC_RELATIVE:
		case R_SPARC_DISP32:
		case R_SPARC_32:
			/*
			 * 7/19/89 rmk adding current value of *offptr to
			 * value.  Should not be needed, since this is a
			 * RELA type and *offptr should be in addend
			 */
			*offptr = *offptr + value + addend;
			break;

		case R_SPARC_NONE:
			break;
		case R_SPARC_8:
		case R_SPARC_DISP8:
			value += addend;
			if (IN_RANGE(value, 8))
				*offptr |= value;
			else {
				modprintf("relocation error: value %x\
overflows %d bits at location %x", value, 8, offptr);
				err = 1;
			}
			break;
		case R_SPARC_LO10:	/* 10 bits truncated in 13 bit field */
		case R_SPARC_PC10:
			value += addend;
			value &= MASK(10);
			*offptr |= value;
			break;

		case R_SPARC_13:
			value += addend;
			if (IN_RANGE(value, 16))
				*offptr |= value;
			else {
	modprintf("relocation error: value %x overflows %d bits at location %x",
					value, 16, off);
				err = 1;
			}
			break;

		case R_SPARC_16:
		case R_SPARC_DISP16:
			value += addend;
			if (IN_RANGE(value, 16))
				*offptr |= value;
			else {
	modprintf("relocation error: value %x overflows %d bits at location %x",
					value, 16, off);
				err = 1;
			}
			break;

		case R_SPARC_22:
			value += addend;
			if (IN_RANGE(value, 22))
				*offptr |= value;
			else {
	modprintf("relocation error: value %x overflows %d bits at location %x",
					value, 22, off);
				err = 1;
			}
			break;
		case R_SPARC_PC22:
			value += addend;
			value = (unsigned)value >> 10;
			if (IN_RANGE(value, 22))
				*offptr |= value;
			else {
	modprintf("relocation error: value %x overflows %d bits at location %x",
					value, 22, off);
				err = 1;
			}
			break;
		case R_SPARC_WDISP22:
			value += addend;
			value = (unsigned)value >> 2;
			if (IN_RANGE(value, 22))
				*offptr |= value;
			else {
	modprintf("relocation error: value %x overflows %d bits at location %x",
					value, 22, off);
				err = 1;
			}
			break;
		case R_SPARC_HI22:
			value += addend;
			value = (unsigned)value >> 10;
			*offptr |= value;
			break;
		case R_SPARC_WDISP30:
		case R_SPARC_WPLT30:
			value = (unsigned)value >> 2;
			*offptr |= value;
			break;
		case R_SPARC_UA32:
			symval.l += addend;
			((char *)off)[0] = symval.c[0];
			((char *)off)[1] = symval.c[1];
			((char *)off)[2] = symval.c[2];
			((char *)off)[3] = symval.c[3];
			break;
		default:
			modprintf("invalid relocation type %d at 0x%x",
				rtype, off);
			err = 1;
			goto done;
		}
	} /* end of while loop */
done:
	if (err)
		return (-1);
	return (0);
}

static int
do_common(mp, file)
	struct module *mp;
	struct _buf *file;
{
	/*
	 * first time through, assign all symbols defined in other
	 * modules, and count up how much common space will be needed
	 * (bss_size and bss_align)
	 */
	if (do_symbols(mp, 0, file) < 0)
		return (-1);

	/*
	 * increase bss_size by the maximum delta that could be
	 * computed by the ALIGN below
	 */
	mp->bss_size += mp->bss_align;
	if (mp->bss_size) {
		mp->bss = (unsigned int)kobj_zalloc(mp->bss_size, KM_SLEEP);
		if (mp->bss == NULL)
			return (-1);

		/* now assign addresses to all common symbols */
		if (do_symbols(mp, ALIGN (mp->bss, mp->bss_align), file) < 0)
			return (-1);
	}
	return (0);
}

static int
do_symbols(mp, bss_base, file)
	struct module *mp;
	unsigned int bss_base;
	struct _buf *file;
{
	int bss_align;
	unsigned int bss_ptr;
	int err;
	int i;
	Elf32_Sym *sp, *sp1;
	char *name;
	int assign;

	if (bss_base == 0)
		assign = 0;
	else
		assign = 1;

	bss_align = 0;
	bss_ptr = bss_base;
	err = 0;
	for (i = 1; i < mp->nsyms; i++) {
		sp = (Elf32_Sym *)(mp->symtbl+mp->symhdr->sh_entsize*i);
		/*
		 * we know that st_name is in bounds, since get_syms
		 * has already checked all of the symbols
		 */
		name = mp->strings + sp->st_name;
		if (sp->st_shndx != SHN_UNDEF && sp->st_shndx != SHN_COMMON)
			continue;

		if (ELF32_ST_BIND (sp->st_info) != STB_LOCAL) {
			if ((sp1 = kobj_lookup_all(mp, name, 0)) != NULL) {
				sp->st_shndx = SHN_ABS;
				sp->st_value = sp1->st_value;
				continue;
			}
			if (ELF32_ST_BIND (sp->st_info) == STB_WEAK)
				continue;
		}

		if (sp->st_shndx == SHN_UNDEF) {
			modprintf("%s: undefined symbol %s\n",
			    file->_name, name);
			err = -1;
			continue;
		}

		/* it's a common symbol - st_value is the required alignment */
		if (sp->st_value > bss_align)
			bss_align = sp->st_value;
		bss_ptr = ALIGN (bss_ptr, sp->st_value);
		if (assign) {
			sp->st_shndx = SHN_ABS;
			sp->st_value = bss_ptr;
		}
		bss_ptr += sp->st_size;
	}
	if (err)
		return (err);
	if (assign == 0) {
		mp->bss_align = bss_align;
		mp->bss_size = bss_ptr;
	}
	return (0);
}


static unsigned int
hash_name (p)
	char *p;
{
	register unsigned long g;
	unsigned int hval;

	hval = 0;
	while (*p) {
		hval = (hval << 4) + *p++;
		if ((g = (hval & 0xf0000000)) != 0)
			hval ^= g >> 24;
		hval &= ~g;
	}
	return (hval);
}

/* look for name in all modules */
unsigned int
kobj_getsymvalue (name, kernelonly)
	char *name;
	int kernelonly;
{
	Elf32_Sym *sp;
	struct modctl *modp;

	if ((sp = lookup_one (kernel_module, name)) != NULL)
		return (sp->st_value);

	if (kernelonly)
		return (NULL);	/* didn't find it in the kernel so give up */

	for (modp = modules.mod_next;
		modp != &modules;
		modp = modp->mod_next) {
		if (modp->mod_mp == NULL)
			continue;
		if ((sp = lookup_one (modp->mod_mp, name)) != NULL)
			return (sp->st_value);
	}
	return (0);
}

/* look for a symbol near value. */
char *
kobj_getsymname(value, offset)
	u_int value;
	u_int *offset;
{
	register char *name;
	struct modctl *modp;

	if ((name = kobj_searchsym (kernel_module, value, offset)) != NULL)
		return (name);

	for (modp = modules.mod_next;
		modp != &modules;
		modp = modp->mod_next) {
		if (modp->mod_mp == NULL)
			continue;
		if ((name = kobj_searchsym(modp->mod_mp, value,
		    offset)) != NULL)
			return (name);
	}
	return (NULL);
}

/* return address of symbol and size */

unsigned int
kobj_getelfsym(char *name, void *mp, int *size)
{
	struct module *modp;
	Elf32_Sym *sp;

	if (mp != NULL)
		modp = mp;
	else
		modp = kernel_module;

	if ((sp = lookup_one(modp, name)) != NULL) {
		*size = (int)sp->st_size;
		return (sp->st_value);
	}
}

unsigned int
kobj_lookup (mod, name)
	void *mod;
	char *name;
{
	Elf32_Sym *sp;

	sp = lookup_one (mod, name);

	if (sp == NULL)
		return (0);

	return (sp->st_value);
}

char *
kobj_searchsym(mp, value, offset)
	struct module *mp;
	u_int value;
	u_int *offset;
{
	Elf32_Sym *symtabptr;
	char *strtabptr;
	int symnum;
	Elf32_Sym *sym;
	Elf32_Sym *cursym;
	u_int curval;

	*offset = -1;			/* assume not found */
	cursym  = NULL;

	if (kobj_addrcheck(mp, (caddr_t)value) != 0)
		return (NULL);		/* not in this module */

	strtabptr  = mp->strings;
	symtabptr  = (Elf32_Sym *)mp->symtbl;

	/*
	 * Scan the module's symbol table for a symbol <= value
	 */
	for (symnum = 0, sym = symtabptr;
		symnum < mp->nsyms;
		symnum++, sym = (Elf32_Sym *)
		    ((char *)sym+mp->symhdr->sh_entsize)) {
		if (ELF32_ST_BIND (sym->st_info) != STB_GLOBAL) {
			if (ELF32_ST_BIND (sym->st_info) != STB_LOCAL)
				continue;

			if (ELF32_ST_TYPE(sym->st_info) != STT_OBJECT &&
			    ELF32_ST_TYPE(sym->st_info) != STT_FUNC)
				continue;
		}

		curval = sym->st_value;

		if (curval > value)
			continue;

		if (value - curval < *offset) {
			*offset = value - curval;
			cursym = sym;
		}
	}
	if (cursym == NULL)
		return (NULL);

	return (strtabptr + cursym->st_name);
}

Elf32_Sym *
kobj_lookup_all(mp, name, include_self)
	struct module *mp;
	char *name;
	int include_self;
{
	Elf32_Sym *sp;
	struct module_list *mlp;

	if (include_self && (sp = lookup_one (mp, name)) != NULL)
		return (sp);

	for (mlp = mp->head; mlp; mlp = mlp->next) {
		if ((sp = lookup_one (mlp->mp, name)) != NULL &&
		    ELF32_ST_BIND (sp->st_info) != STB_LOCAL)
			return (sp);
	}
	if ((sp = lookup_one (kernel_module, name)) != NULL &&
	    ELF32_ST_BIND (sp->st_info) != STB_LOCAL)
		return (sp);
	return (NULL);
}

static Elf32_Sym *
lookup_one (mp, name)
	struct module *mp;
	char *name;
{
	unsigned int hval;
	unsigned int *ip;
	char *name1;
	Elf32_Sym *sp;

	hval = hash_name(name);

	for (ip = &mp->buckets[hval % KOBJ_HASHSZ]; *ip;
	    ip = &mp->chains[*ip]) {
		sp = (Elf32_Sym *)(mp->symtbl +
		    mp->symhdr->sh_entsize * *ip);
		name1 = mp->strings + sp->st_name;
		if (strcmp(name, name1) == 0 &&
		    ELF32_ST_TYPE(sp->st_info) != STT_FILE)
			return (sp);
	}
	return (NULL);
}

#ifndef USER_TEST_MODE
static
#endif
void
kobj_sym_insert (mp, name, index)
	struct module *mp;
	char *name;
	int index;
{
	unsigned int *ip;
	for (ip = &mp->buckets[hash_name(name) % KOBJ_HASHSZ];
	    *ip;
	    ip = &mp->chains[*ip]) {
		;
	}
	*ip = index;
}

/*
 * fullname is dynamically allocated to be able to hold the
 * maximum size string that can be constructed from name.
 * path is exactly like the shell PATH variable.
 */
struct _buf *
kobj_open_path(name, use_path)
	char *name;
	int use_path;
{
	char *p, *q;
	char *pathp;
	char *pathpsave;
	char *fullname;
	int maxpathlen;
	register struct _buf *file;

	extern char *default_path;

	if (loading_kernel_module || !use_path)
		pathp = "";		/* use name as specified */
	else
		pathp = default_path;	/* use system default path */

	pathpsave = pathp;		/* keep this for error reporting */

	/*
	 * Allocate enough space for the largest possible fullname.
	 * since path is of the form <directory> : <directory> : ...
	 * we're potentially allocating a little more than we need to
	 * but we'll allocate the exact amount when we find the right directory.
	 * (The + 3 below is one for NULL terminator and one for the '/'
	 * we might have to add at the beginning of path and one for
	 * the '/' between path and name.)
	 */
	maxpathlen = strlen(pathp) + strlen(name) + 3;
	fullname = kobj_zalloc(maxpathlen, KM_SLEEP);

	while (1) {
		p = fullname;
		if (*pathp != '\0' && *pathp != '/')
			*p++ = '/';	/* path must start with '/' */
		while (*pathp && *pathp != ':' && *pathp != ' ')
			*p++ = *pathp++;
		if (p != fullname && p[-1] != '/')
			*p++ = '/';
		q = name;
		while (*q)
			*p++ = *q++;
		*p = 0;
		if ((file = kobj_open_file(fullname)) != (struct _buf *)-1) {
			kobj_free(fullname, maxpathlen);
			return (file);
		}
		if (*pathp == 0)
			break;
		pathp++;
	}
	kobj_free(fullname, maxpathlen);
	if (moddebug & MODDEBUG_ERRMSG)
		modprintf("can't open %s, path is %s\n", name, pathpsave);
	return ((struct _buf *)-1);
}

int
kobj_open(char *filename)
{
	struct vnode *vp;
	register int fd, s;

	if (modrootloaded) {
		int errno = vn_open(filename, UIO_SYSSPACE, FREAD, 0, &vp, 0);
		if (errno) {
			static char *err =
			    "kobj_open: vn_open of %s fails, errno = %d\n";
			if (moddebug & MODDEBUG_ERRMSG)
				modprintf(err, filename, errno);
			return (-1);
		} else {
			if (moddebug & MODDEBUG_ERRMSG)
				modprintf("kobj_open: '%s' vp = 0x%x\n",
				    filename, vp);
			return ((int)vp);
		}
	} else {
		/*
		 * If the bootops are nil, it means boot is no longer
		 * available to us.  So we make it look as if we can't
		 * open the named file - which is reasonably accurate.
		 */
		fd = -1;
		if (bootops != (struct bootops *) 0) {
#if 0
			mutex_enter(&boot_lock);
#endif
			s = splimp();
			fd = BOP_OPEN(bootops, filename, 0);
#if 0
			mutex_exit(&boot_lock);
#endif
			splx(s);
		}

		if (moddebug & MODDEBUG_ERRMSG) {
			if (fd < 0)
				modprintf("kobj_open: can't open %s\n",
				    filename);
			else
				modprintf("kobj_open: '%s' descr = 0x%x\n",
				    filename, fd);
		}
		return (fd);
	}
}

int
kobj_read(int descr, char *buf, unsigned size, unsigned offset)
{
	int resid, stat;

#if 0
	modprintf("read descr %d, buf 0x%x, size %d, offset %d\n",
		descr, buf, size, offset);
#endif
	if (modrootloaded) {
		if ((stat = vn_rdwr(UIO_READ, (struct vnode *)descr, buf, size,
		    offset, UIO_SYSSPACE, 0, (long)0, CRED(), &resid)) != 0) {
			modprintf("vn_rdwr failed with error 0x%x\n", stat);
			return (-1);
		}
		return (size - resid);
	} else {
		register int s;
		register int count;
#if 0
		mutex_enter(&boot_lock);
#endif
		s = splimp();
		count = 0;

		if (BOP_SEEK(bootops, descr, (off_t)0, offset) != 0) {
			modprintf("kobj_read: seek 0x%x failed\n", offset);
			goto out;
		}

		count = BOP_READ(bootops, descr, buf, size);
#ifdef VAC
		vac_flush(buf, size);
#endif

		if (count < size) {
			if (moddebug & MODDEBUG_ERRMSG)
				modprintf("kobj_read: req. %d bytes, got %d\n",
				    size, count);
		}
out:
#if 0
		mutex_exit(&boot_lock);
#endif
		splx(s);
#if 0
		modprintf("kobj_read: req. %d bytes, got %d\n'", size, count);
		{
			register int in, c, bound;

			bound = (count > 78) ? 78 : count;
			for (in = 0; in < bound; in++) {
				c = buf[in];
				if (c >= 0x20 && c < 0x7f)
					modprintf("%c", c);
				else
					modprintf(".");
			}
		}
		modprintf("'\n");
#endif
		return (count);
	}
}

void
kobj_close(int descr)
{
	if (moddebug & MODDEBUG_ERRMSG)
		modprintf("kobj_close: 0x%x\n", descr);

	ASSERT(descr != -1);

	if (modrootloaded) {
		register struct vnode *vp = (struct vnode *)descr;
		(void) VOP_CLOSE(vp, FREAD, 1, 0, CRED());
		VN_RELE(vp);
	} else if (bootops != (struct bootops *)0)
		(void) BOP_CLOSE(bootops, descr);
}

struct _buf *
kobj_open_file(char *name)
{
	register struct _buf *file;

	if ((file = (struct _buf *)
	    kmem_alloc(sizeof (struct _buf), KM_SLEEP)) ==
	    NULL || (file->_base = kmem_alloc(MAXBSIZE, KM_SLEEP)) == NULL ||
	    (file->_name = (char *)kmem_alloc(strlen(name)+1, KM_SLEEP)) ==
	    NULL)
		cmn_err(CE_PANIC, "kobj_open: Cannot allocate buffer.");

	if ((file->_fd = kobj_open(name)) == -1) {
		kmem_free(file->_base, MAXBSIZE);
		kmem_free(file->_name, strlen(name)+1);
		kmem_free(file, sizeof (struct _buf));
		return ((struct _buf *) -1);
	}
	file->_cnt = file->_size = file->_off = 0;
	file->_ln = 1;
	file->_ptr = file->_base;
	strcpy(file->_name, name);
	return (file);
}

void
kobj_close_file(struct _buf *file)
{
	kobj_close(file->_fd);
	kmem_free(file->_base, MAXBSIZE);
	kmem_free(file->_name, strlen(file->_name)+1);
	kmem_free(file, sizeof (struct _buf));
}

int
kobj_read_file(struct _buf *file, char *buf, unsigned size, unsigned off)
{
	register int b_size, c_size;
	register int b_off;	/* Offset into buffer for start of bcopy */
	register int count = 0;
	register int page_addr;

	if (moddebug & MODDEBUG_ERRMSG)
		modprintf("kobj_read_file: size=%x, offset=%x\n", size, off);
	while (size) {
		page_addr = F_PAGE(off);
		b_size = file->_size;
		/*
		 * If we have the filesystem page the caller's refering to
		 * and we have something in the buffer,
		 * satisfy as much of the request from the buffer as we can.
		 */
		if (page_addr == file->_off && b_size > 0) {
			b_off = B_OFFSET(off);
			c_size = b_size - b_off;
			/*
			 * If there's nothing to copy, we're at EOF.
			 */
			if (c_size <= 0)
				break;
			if (c_size > size)
				c_size = size;
			if (buf) {
				if (moddebug & MODDEBUG_ERRMSG)
					modprintf("copying %x bytes\n", c_size);
				bcopy(file->_base+b_off, buf, c_size);
				size -= c_size;
				off += c_size;
				buf += c_size;
				count += c_size;
			} else {
				cmn_err(CE_WARN, "kobj_read: system error");
			}
		} else {
			/*
			 * If the caller's offset is page aligned and
			 * the caller want's at least a filesystem page and
			 * the caller provided a buffer,
			 * read directly into the caller's buffer.
			 */
			if (page_addr == off &&
			    (c_size = F_PAGE(size)) && buf) {
				c_size = kobj_read(file->_fd, buf, c_size,
					page_addr);
				if (c_size != F_PAGE(size))
					break;
				size -= c_size;
				off += c_size;
				buf += c_size;
				count += c_size;
			/*
			 * Otherwise, read into our buffer and copy next time
			 * around the loop.
			 */
			} else {
				file->_off = page_addr;
				c_size = kobj_read(file->_fd, file->_base,
						MAXBSIZE, page_addr);
				file->_ptr = file->_base;
				file->_cnt = c_size;
				file->_size = c_size;
				/*
				 * If a _filbuf call or nothing read, break.
				 */
				if (buf == NULL || c_size == 0) {
					count = c_size;
					break;
				}
			}
			if (moddebug & MODDEBUG_ERRMSG)
				modprintf("read %x bytes\n", c_size);
		}
	}
	if (moddebug & MODDEBUG_ERRMSG)
		modprintf("count = %x\n", count);
	return (count);
}

int
kobj_filbuf(struct _buf *f)
{
	if (kobj_read_file(f, (char *)NULL, MAXBSIZE, f->_off+f->_size) > 0) {
		return (kobj_getc(f));
	}
	return (-1);
}

int
kobj_map_setup(void)
{
	caddr_t base;
	struct module *mp;
	char *old;
	struct modctl *modp;
	int flags = 0;

	if (kobj_map_space)
		return (0);

	if (((moddebug & MODDEBUG_LOCKSYMBOLS) != 0) ||
	    ((boothowto & RB_DEBUG) != 0 &&
	    (moddebug & MODDEBUG_UNLOCKSYMBOLS) == 0)) {
		return (-1);
	}
	if ((base =
	    (caddr_t)segkp_get(segkp, kobj_map_space_len, flags)) == NULL) {
		modprintf ("can't allocate address space for kobj symbols\n");
		return (-1);
	}

	kobj_map_space = (char *)base;
	kobj_map = kobj_zalloc(sizeof (struct map) * KOBJ_MAP_SEGMENTS,
	    KM_SLEEP);
	mapinit(kobj_map, kobj_map_space_len, (u_long)kobj_map_space,
	    "kobj_map", KOBJ_MAP_SEGMENTS);

	/*
	 * Normally if KADB is present we lock down all symbol tables
	 * and if KADB is not present we unlock all symbol tables.
	 *
	 * There are reasons why users may want to override the default.
	 * One reason is that if the system is not boot with KADB and
	 * keeps crashing for some reason, symbols may not be in
	 * the crash dump unless the symbols are locked down.
	 * Another reason is that locking down symbols may make the
	 * system behave differently than if they are not locked down.
	 * So you may want to boot with KADB but not lock down symbols.
	 *
	 * There are two flags in moddebug to control the locking of symbols.
	 * MODDEBUG_LOCKSYMBOLS forces symbols to be locked down regardless
	 * of the presence of KADB.  If this flag is not set, then
	 * MODDEBUG_UNLOCKSYMBOLS can be set to unlock symbols even when
	 * KADB is present.
	 */


	/*
	 * copy initial symbol tables from kmem_zalloc memory to
	 * kobj_map.
	 */
	modp = &modules;
	do {
		if ((mp = modp->mod_mp) != NULL && mp->symspace != 0) {
			old = mp->symspace;
			mp->symspace = (char *)
			    rmalloc_wait(kobj_map, mp->symsize);
			kcopy(old, mp->symspace, mp->symsize);
			mp->symswappable = 1;

			mp->symtbl = mp->symspace;
			mp->strings = mp->symspace + mp->symhdr->sh_size;
			mp->buckets = (unsigned int *)
				((((int)mp->strings + mp->strhdr->sh_size)
				    | (sizeof (int)-1)) + 1);
			mp->chains = mp->buckets + KOBJ_HASHSZ;
			kobj_free (old, mp->symsize);

			if (boothowto & RB_DEBUG) {
				old = (char *)mp->syminfo->byaddr;
				if (old) {
					mp->syminfo->byaddr = (int *)
					    rmalloc_wait(kobj_map,
					    sizeof (int) * mp->nsyms);
					kcopy(old, mp->syminfo->byaddr,
					    sizeof (int) * mp->nsyms);
					kobj_free(old,
					    sizeof (int) * mp->nsyms);
				}
				mp->syminfo->symtbl = mp->symtbl;
				mp->syminfo->strings = mp->strings;
				mp->syminfo->buckets = mp->buckets;
				mp->syminfo->chains = mp->chains;
			}

		}
		modp = modp->mod_next;
	}  while (modp != &modules);
	return (0);
}

/*
 * qsort stolen from libc, then hacked to use a small data
 * stack instead of doing recursion, and also to be reentrant
 *
 * qsort.c 1.8 88/02/08 SMI; from UCB 4.2 83/03/089
 */

/*
 * qsort.c:
 * Our own version of the system qsort routine which is faster by an average
 * of 25%, with lows and highs of 10% and 50%.
 * The THRESHold below is the insertion sort threshold, and has been adjusted
 * for records of size 48 bytes.
 * The MTHREShold is where we stop finding a better median.
 */

#define		THRESH		4		/* threshold for insertion */
#define		MTHRESH		6		/* threshold for median */

/*
 * set a reasonable limit on the number of items that can be sorted,
 * in order to conserve kernel stack space.  Also, we may be sorting
 * at high priority
 *
 * a stack size of 17 means it can sort up to 128K symbols.  The
 * current kernel has 5K
 */

#define	QSORT_STACK_SIZE 17
#define	QSORT_N_LIMIT (1 << QSORT_STACK_SIZE)

/*
 * qsort:
 * First, set up some global parameters for qst to share.  Then, quicksort
 * with qst(), and then a cleanup insertion sort ourselves.  Sound simple?
 * It's not...
 */

static int
kobj_qsort(base, n, qsz, qcmp, arg)
	char	*base;
	int	n;
	int	qsz;
	int	(*qcmp)();
	char *arg;
{
	register char c, *i, *j, *lo, *hi;
	char *min, *max;
	int thresh;			/* THRESHold in chars */
	int mthresh;		/* MTHRESHold in chars */

	if (n <= 1)
		return (0);

	if (n >= QSORT_N_LIMIT)
		return (-1);

	thresh = qsz * THRESH;
	mthresh = qsz * MTHRESH;
	max = base + n * qsz;
	if (n >= THRESH) {
		qst(base, max, qsz, qcmp, arg, thresh, mthresh);
		hi = base + thresh;
	} else {
		hi = max;
	}
	/*
	 * First put smallest element, which must be in the first THRESH, in
	 * the first position as a sentinel.  This is done just by searching
	 * the first THRESH elements (or the first n if n < THRESH), finding
	 * the min, and swapping it into the first position.
	 */
	for (j = lo = base; (lo += qsz) < hi; /* CSTYLED */)
		if (qcmp(j, lo, arg) > 0)
			j = lo;
	if (j != base) {
		/* swap j into place */
		for (i = base, hi = base + qsz; i < hi; /* CSTYLED */) {
			c = *j;
			*j++ = *i;
			*i++ = c;
		}
	}
	/*
	 * With our sentinel in place, we now run the following hyper-fast
	 * insertion sort.  For each remaining element, min, from [1] to [n-1],
	 * set hi to the index of the element AFTER which this one goes.
	 * Then, do the standard insertion sort shift on a character at a time
	 * basis for each element in the frob.
	 */
	for (min = base; (hi = min += qsz) < max; /* CSTYLED */) {
		while (qcmp(hi -= qsz, min, arg) > 0)
			/* void */;
		if ((hi += qsz) != min) {
			for (lo = min + qsz; --lo >= min; /* CSTYLED */) {
				c = *lo;
				for (i = j = lo; (j -= qsz) >= hi; i = j)
					*i = *j;
				*i = c;
			}
		}
	}

	return (0);
}

/*
 * qst:
 * Do a quicksort
 * First, find the median element, and put that one in the first place as the
 * discriminator.  (This "median" is just the median of the first, last and
 * middle elements).  (Using this median instead of the first element is a big
 * win).  Then, the usual partitioning/swapping, followed by moving the
 * discriminator into the right place.  Then, figure out the sizes of the two
 * partions, do the smaller one recursively and the larger one via a repeat of
 * this code.  Stopping when there are less than THRESH elements in a partition
 * and cleaning up with an insertion sort (in our caller) is a huge win.
 * All data swaps are done in-line, which is space-losing but time-saving.
 * (And there are only three places where this is done).
 */

int maxdepth;

static
qst(base, max, qsz, qcmp, arg, thresh, mthresh)
	char *base, *max;
	int qsz;
	int (*qcmp)();
	char *arg;
	int thresh;
	int mthresh;
{
	register char c, *i, *j, *jj;
	register int ii;
	char *mid, *tmp;
	int lo, hi;

	/*
	 * these are all of the variables that are used before set
	 * after a recursive call returns
	 */
	struct {
		char *base, *max;
		int lo, hi;
		char *i, *j;
	} *sp, stack[QSORT_STACK_SIZE]; /* 408 bytes with stack_size = 17 */
	int stack_resume;
	int stackp;

	stackp = 0;
top:
	if (stackp > maxdepth)
		maxdepth = stackp;

	/*
	 * At the top here, lo is the number of characters of elements in the
	 * current partition.  (Which should be max - base).
	 * Find the median of the first, last, and middle element and make
	 * that the middle element.  Set j to largest of first and middle.
	 * If max is larger than that guy, then it's that guy, else compare
	 * max with loser of first and take larger.  Things are set up to
	 * prefer the middle, then the first in case of ties.
	 */
	lo = max - base;		/* number of elements as chars */
	do	{
		mid = i = base + qsz * ((lo / qsz) >> 1);
		if (lo >= mthresh) {
			j = (qcmp((jj = base), i, arg) > 0 ? jj : i);
			if (qcmp(j, (tmp = max - qsz), arg) > 0) {
				/* switch to first loser */
				j = (j == jj ? i : jj);
				if (qcmp(j, tmp, arg) < 0)
					j = tmp;
			}
			if (j != i) {
				ii = qsz;
				do	{
					c = *i;
					*i++ = *j;
					*j++ = c;
				} while (--ii);
			}
		}
		/*
		 * Semi-standard quicksort partitioning/swapping
		 */
		for (i = base, j = max - qsz; /* empty */; /* empty */) {
				while (i < mid && qcmp(i, mid, arg) <= 0)
				i += qsz;
			while (j > mid) {
				if (qcmp(mid, j, arg) <= 0) {
					j -= qsz;
					continue;
				}
				tmp = i + qsz;	/* value of i after swap */
				if (i == mid) {
					/* j <-> mid, new mid is j */
					mid = jj = j;
				} else {
					/* i <-> j */
					jj = j;
					j -= qsz;
				}
				goto swap;
			}
			if (i == mid) {
				break;
			} else {
				/* i <-> mid, new mid is i */
				jj = mid;
				tmp = mid = i;	/* value of i after swap */
				j -= qsz;
			}
		swap:
			ii = qsz;
			do	{
				c = *i;
				*i++ = *jj;
				*jj++ = c;
			} while (--ii);
			i = tmp;
		}
		/*
		 * Look at sizes of the two partitions, do the smaller
		 * one first by recursion, then do the larger one by
		 * making sure lo is its size, base and max are update
		 * correctly, and branching back.  But only repeat
		 * (recursively or by branching) if the partition is
		 * of at least size THRESH.
		 */
		i = (j = mid) + qsz;
		if ((lo = j - base) <= (hi = max - i)) {
			if (lo >= thresh) {
				sp = &stack[stackp];
				sp->base = base;
				sp->max = max;
				sp->lo = lo;
				sp->hi = hi;
				sp->i = i;
				sp->j = j;
				stack_resume &= ~(1 << stackp);
				stackp++;
				max = j;
				goto top;
			}
		resume0:
			base = i;
			lo = hi;
		} else {
			if (hi >= thresh) {
				sp = &stack[stackp];
				sp->base = base;
				sp->max = max;
				sp->lo = lo;
				sp->hi = hi;
				sp->j = j;
				stack_resume |= (1 << stackp);
				stackp++;
				base = i;
				goto top;
			}
		resume1:
			max = j;
		}
	} while (lo >= thresh);

	if (stackp) {
		stackp--;
		sp = &stack[stackp];
		base = sp->base;
		max = sp->max;
		lo = sp->lo;
		hi = sp->hi;
		i = sp->i;
		j = sp->j;
		if (stack_resume & (1 << stackp))
			goto resume1;
		else
			goto resume0;
	}
}

void
kobj_free(void *address, size_t size)
{
	int i;
	size_t freesize, oldsize, newsize;
	off_t newaddr;
	struct kobj_mem *kmp;

	kobj_stat.nfree_calls++;
	if (size > MAXABIG) {
		newsize = ctob(btoc(size));
	} else {
		i = 0;			/* get next power of 2 size */
		newsize = size;
		while ((newsize >>= 1) > 0)
			i++;
		newsize = 1 << (i);
		if (size > newsize)
			newsize <<= 1;
		if (newsize < MINASMALL)
			newsize = MINASMALL;
	}
	kobj_stat.nfree += size;
	kmem_free(address, size);
	kobj_stat.kmem_allocs -= newsize;
	return;
}


void *
kobj_zalloc(size_t size, int flag)
{
	struct kobj_mem *kmp, *curkmp;
	size_t cursize = 0;
	off_t curaddr, newaddr;
	size_t newsize;
	int i;

	kobj_stat.nalloc_calls++;
	if (size > MAXABIG) {
		newsize = ctob(btoc(size));
	} else {
		i = 0;			/* get next power of 2 size */
		newsize = size;
		while ((newsize >>= 1) > 0)
			i++;
		newsize = 1 << (i);
		if (size > newsize)
			newsize <<= 1;
		if (newsize < MINASMALL)
			newsize = MINASMALL;
	}
	kobj_stat.nalloc += size;
	kobj_stat.kmem_allocs += newsize;
	return (kmem_zalloc(size, flag));
}
