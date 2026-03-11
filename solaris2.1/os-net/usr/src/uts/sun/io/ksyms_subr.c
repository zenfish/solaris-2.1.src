#ident	"@(#)ksyms_subr.c	1.8	92/10/02 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * ksyms_subr.c - contains ksyms routines.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/kmem.h>
#include <sys/kobj.h>
#include <sys/modctl.h>
#include <vm/as.h>
#include <vm/seg_kp.h>
#include <sys/cmn_err.h>
#include <sys/ksyms.h>
#include <sys/sysmacros.h>
#include <sys/ddi.h>

#define	RETRY_TIMES	2	/* # of tries if mod sys busy */

/* globals */
struct elf_image **ksyms_image;		/* head of array of ELF images */
struct elf_image **ksyms_clones;	/* clone device array */
int nksyms_images = KSYMS_IMAGES;	/* MAX # of ELF images */
int nksyms_clones = KSYMS_NUMCLONES;	/* MAX # of clone devices */
int ksyms_oneimage = 0;			/* set if only one image allowed */

/* externs */
extern int mod_mix_changed;		/* in modctl.c */
extern kmutex_t mod_lock;		/* in modctl.c */

/*
 * Initialization routine. Allocate our image and clone tables.
 */
void
ksyms_init()
{

	register struct elf_image **tmp;

	mutex_enter(image_mtx);
	if (ksyms_image == (struct elf_image **)0) {
		mutex_exit(image_mtx);

		tmp = (struct elf_image **)kmem_zalloc(
		    nksyms_images * sizeof (struct elf_image **), KM_SLEEP);

		/*
		 * Maybe another thread called ksyms_init, and
		 * successfully allocated ksyms_image while the first
		 * thread was sleeping in kmem_zalloc...
		 */
		mutex_enter(image_mtx);
		if (ksyms_image == (struct elf_image **)0)
			ksyms_image = tmp;
	}
	mutex_exit(image_mtx);

	mutex_enter(clone_mtx);
	if (ksyms_clones == (struct elf_image **)0) {
		mutex_exit(clone_mtx);

		tmp = (struct elf_image **)kmem_zalloc(
		    nksyms_clones * sizeof (struct elf_image **), KM_SLEEP);

		mutex_enter(clone_mtx);
		if (ksyms_clones == (struct elf_image **)0)
			ksyms_clones = tmp;
	}
	mutex_exit(clone_mtx);
}

/*
 * Reset - called when driver is unloaded. Free our image and clone
 * tables. This is NOT a driver reset routine for exporting to the kernel.
 */
void
ksyms_reset()
{
	mutex_enter(image_mtx);
	mutex_enter(clone_mtx);

	kmem_free((caddr_t)ksyms_image,
	    (nksyms_images * sizeof (struct elf_image **)));
	kmem_free((caddr_t)ksyms_clones,
	    (nksyms_clones * sizeof (struct elf_image **)));

	mutex_exit(clone_mtx);
	mutex_exit(image_mtx);
}

/*
 * Create an ELF image of the symbol tables currently in the system. Takes
 * one parameter, a dev_t * for the device. Allocates a clone reference
 * for this device. Returns 0 for success, 1 if a failure occurs.
 */
int
ksyms_create(dev_t *dev)
{
	void ksyms_cleanup(int);
	static struct elf_image *makeimage();
	static int get_cur_elfimage();
	static int alloc_clone();
	static void init_clone(dev_t *, int, int);

	register struct elf_image *eip;
	register int clone;
	register int i;
	register int status = 0;

	ksyms_cleanup(1);	/* first get rid of any old moldy images */

	/*
	 * Allocate a clone device entry for the image.
	 */

	mutex_enter(image_mtx); /* must hold this first */
	mutex_enter(clone_mtx);
	if ((clone = alloc_clone()) < 0) {
		cmn_err(CE_CONT, "ksyms: too many open references.\n");
		mutex_exit(clone_mtx);
		mutex_exit(image_mtx);
		return (-1);
	}

	/*
	 * If there's already an ELF image that is a snapshot of the
	 * current module symbol tables, use that snapshot instead
	 * of making another one.
	 */
	if ((i = get_cur_elfimage()) < 0) {
		/*
		 * Look for an unused ksyms_image entry.
		 */
		for (i = 0; i < nksyms_images; i++) {
			if (ksyms_image[i] == NULL)
				break;
		}

		if (i >= nksyms_images) {
			/* no free entry */
			status = -1;
			goto creat_exit;
		}

		if ((eip = makeimage()) == (struct elf_image *)0) {
			/* can't build image */
			status = -1;
			goto creat_exit;
		}

		ksyms_image[i] = eip;	/* remember this ELF image */
		ksyms_image[i]->refcnt = 1;
		ksyms_image[i]->index = i; /* translation for clones */
	} else
		ksyms_image[i]->refcnt++;
	/*
	 * initialize the clone.
	 */
	init_clone(dev, clone, i);

creat_exit:
	mutex_exit(clone_mtx);
	mutex_exit(image_mtx);
	return (status);
}

/*
 * Allocate space for the ELF image and fill it in.
 *
 * Returns  a pointer to the new image for success, NULL if a failure
 * occurs.
 */

static struct elf_image *
makeimage()
{
	static void copysyms(struct module *,
			Elf32_Sym **, Elf32_Sym **, caddr_t *,  u_int *);

	extern struct ksyms_headers ehdr;
	extern void bcopy(char *, char *, u_int);
	extern struct as kas;
	extern void _start();	/* locore.s */
	extern char etext[];	/* ditto */
	extern char edata[];	/* ditto */
	extern char t0stack[];	/* ditto - thread 0 stack - first in data */
	struct elf_image *eip;
	register int retry = 0;
	register int mod_mix = 0;
	register struct elf_image *retval;
	register struct ksyms_headers *hdr;
	register struct modctl *w;
	register Elf32_Shdr *sym_hdr;
	register Elf32_Shdr *str_hdr;
	register int nlocals = 0;
	register int nglobals = 0;	/* total of globals (w/ dups) */
	register int strsize = 0;
	caddr_t base;
	u_int len;
	u_int str_index = 1;	/* index into string table */
	register Elf32_Sym *localp;	/* buf to build local sym table */
	register Elf32_Sym *globalp;	/* buf to build globals sym table */
	register caddr_t	stringp;	/* buf to build str table */
	register u_int	size_loc = 0;	/* size of locals table */
	register u_int	size_gbl = 0;	/* size of globals table */
	register u_int	size_str = 0;	/* size of str table */
	Elf32_Sym *wlk_loc;	/* tmp ptr used to walk thru local syms */
	Elf32_Sym *wlk_glb;	/* tmp ptr used to walk thru global syms */
	caddr_t wlk_str;	/* tmp ptr used to move thru string table */
	register caddr_t image;	/* tmp ptr */

	ASSERT(MUTEX_HELD(image_mtx));
	ASSERT(MUTEX_HELD(clone_mtx));

	/*
	 * traverse the modules list to get sizes.
	 */
restart:
	mutex_enter(&mod_lock);
	mod_mix = mod_mix_changed;
	w = &modules;
	do {
		if (w->mod_mp != NULL) {
			sym_hdr = ((struct module *)(w->mod_mp))->symhdr;
			str_hdr = ((struct module *)(w->mod_mp))->strhdr;
			nlocals += sym_hdr->sh_info;
			nglobals += (sym_hdr->sh_size / sym_hdr->sh_entsize) -
					sym_hdr->sh_info;
			strsize += (u_int)str_hdr->sh_size;
		}
		w = w->mod_next;
	} while (w != &modules);

	/*
	 * We now know the maximum size the image COULD be.
	 */

	/*
	 * All this for mod_lock? yuck.
	 */
	retry = 0;
	if ((localp = (Elf32_Sym *)kmem_zalloc((u_int)(nlocals *
	    sizeof (Elf32_Sym)), KM_NOSLEEP)) == (Elf32_Sym *)0) {
		mutex_exit(&mod_lock);
		localp = (Elf32_Sym *)kmem_zalloc((u_int)(nlocals *
		    sizeof (Elf32_Sym)), KM_SLEEP);
		mutex_enter(&mod_lock);
		if (mod_mix != mod_mix_changed) {
			mutex_exit(&mod_lock);
			retry++;
			kmem_free((caddr_t)localp,
			    (u_int)(nlocals * sizeof (Elf32_Sym)));
			nlocals = nglobals = strsize = 0;
			if (retry <= RETRY_TIMES)
				goto restart;
			else
				return ((struct elf_image *)0);
		}
	}

	retry = 0;
	if ((globalp = (Elf32_Sym *)kmem_zalloc((u_int)(nglobals *
	    sizeof (Elf32_Sym)), KM_NOSLEEP)) == (Elf32_Sym *)0) {
		mutex_exit(&mod_lock);
		globalp = (Elf32_Sym *)kmem_zalloc((u_int)(nglobals *
		    sizeof (Elf32_Sym)), KM_SLEEP);
		mutex_enter(&mod_lock);
		if (mod_mix != mod_mix_changed) {
			mutex_exit(&mod_lock);
			retry++;
			kmem_free((caddr_t)localp,
			    (u_int)(nlocals * sizeof (Elf32_Sym)));
			kmem_free((caddr_t)globalp,
			    (u_int)(nglobals * sizeof (Elf32_Sym)));
			nlocals = nglobals = strsize = 0;
			if (retry <= RETRY_TIMES)
				goto restart;
			else
				return ((struct elf_image *)0);
		}
	}

	retry = 0;
	if ((stringp = kmem_zalloc(strsize, KM_NOSLEEP)) == (char *)0) {
		mutex_exit(&mod_lock);
		stringp = kmem_zalloc(strsize, KM_SLEEP);
		mutex_enter(&mod_lock);
		if (mod_mix != mod_mix_changed) {
			mutex_exit(&mod_lock);
			retry++;
			kmem_free((caddr_t)localp,
			    (u_int)(nlocals * sizeof (Elf32_Sym)));
			kmem_free((caddr_t)globalp,
			    (u_int)(nglobals * sizeof (Elf32_Sym)));
			kmem_free(stringp, strsize);
			nlocals = nglobals = strsize = 0;
			if (retry <= RETRY_TIMES)
				goto restart;
			else
				return ((struct elf_image *)0);
		}
	}

	/* allocate space for this image struct. */
	retry = 0;
	if ((eip = kmem_zalloc(sizeof (struct elf_image), KM_NOSLEEP)) ==
	    (struct elf_image *)0) {
		mutex_exit(&mod_lock);
		eip = kmem_zalloc(sizeof (struct elf_image), KM_SLEEP);
		mutex_enter(&mod_lock);
		if (mod_mix != mod_mix_changed) {
			mutex_exit(&mod_lock);
			retry++;
			kmem_free((caddr_t)localp,
			    (u_int)(nlocals * sizeof (Elf32_Sym)));
			kmem_free((caddr_t)globalp,
			    (u_int)(nglobals * sizeof (Elf32_Sym)));
			kmem_free(stringp, strsize);
			kmem_free((caddr_t)eip, sizeof (struct elf_image));
			nlocals = nglobals = strsize = 0;
			if (retry <= RETRY_TIMES)
				goto restart;
			else
				return ((struct elf_image *)0);
		}
	}

	/*
	 * Create a list of modules that make up this ELF image.
	 * This is used to determine if an existing ELF image is a snapshot
	 * of the current modules in the system.
	 */

	wlk_loc = localp;
	wlk_glb = globalp;
	/* first byte of string table is null */
	wlk_str = (caddr_t)((u_int)stringp + (u_int)1);

	w = &modules;
	do {
		/*
		 * Load the symbols from this module into the various
		 * symbol tables. Add to our new string table as well.
		 */
		if (w->mod_mp != NULL)
			copysyms((struct module *)w->mod_mp,
				&wlk_loc, &wlk_glb, &wlk_str, &str_index);

		w = w->mod_next;
	} while (w != &modules); /* circular list. Interesting... */

	/*
	 * Store the current module mix.
	 */
	eip->curr_mod_mix = mod_mix_changed;
	mutex_exit(&mod_lock);

	/*
	 * Now that we know how big the symbol/string tables are. These
	 * sizes plus the size of the elf hdrs equals our image size.
	 * Reserve this much virtual/pageable memory.
	 */

	size_loc = (u_int)wlk_loc - (u_int)localp;
	size_gbl = (u_int)wlk_glb - (u_int)globalp;
	size_str = (u_int)wlk_str - (u_int)stringp;
	eip->elf_size = (u_int)sizeof (struct ksyms_headers) +
	    size_loc + size_gbl + size_str;

#ifdef	KSYMS_DEBUG
	printf("makeimage: size_loc: %x, size_gbl: %x, size_str: %x\n",
	    size_loc, size_gbl, size_str);
#endif	/* KSYMS_DEBUG */

	if ((base = (caddr_t)segkp_get(segkp,
	    roundup(eip->elf_size, PAGESIZE), 0)) == NULL) {
		cmn_err(CE_CONT, "ksyms: Can't allocate address space for \
ELF image.\n");
		kmem_free(eip, sizeof (struct elf_image));
		retval = (struct elf_image *)0;
		goto makeimage_err;
	}

	eip->elf_base = base;

	/* copy in the ELF header */
	hdr = (struct ksyms_headers *)base;
	*hdr = ehdr;	/* struct copy */

	image = (caddr_t)((u_int)base + (u_int)sizeof (ehdr));
#ifdef	KSYMS_DEBUG
	printf("makeimage: start: %x elf_size: %x\n",
	    base, eip->elf_size);
	printf("makeimage: address of locals: %x\n", image);
#endif	/* KSYMS_DEBUG */

	/* copy in the locals */
	bcopy((caddr_t)localp, image, size_loc);
	image = (caddr_t)((u_int)image + size_loc);

#ifdef	KSYMS_DEBUG
	printf("makeimage: address of globals: %x\n", image);
#endif	/* KSYMS_DEBUG */
	/* copy the globals */
	bcopy((caddr_t)globalp, image, size_gbl);
	image = (caddr_t)((u_int)image + size_gbl);

#ifdef	KSYMS_DEBUG
	printf("makeimage: address of strings: %x\n", image);
#endif	/* KSYMS_DEBUG */
	/* finally, our new string table */
	bcopy(stringp, image, size_str);

	/*
	 * Now we have what we need to initialize the ELF headers.
	 */

	/*
	 * First, update the program headers.
	 * XXXX - note that the memsz calculations DO NOT include the
	 * sizes of the text/data contained in the modules. The text/data
	 * for modules are lumped into one chunk... Seems to work ok
	 * just using the size of the /unix text/data...
	 */
	hdr->text_phdr.p_vaddr = (Elf32_Addr)_start;
	hdr->text_phdr.p_memsz = (Elf32_Word)((u_int)etext - (u_int)_start);
	hdr->data_phdr.p_vaddr = (Elf32_Addr)t0stack;
	hdr->data_phdr.p_memsz = (Elf32_Word)((u_int)edata - (u_int)t0stack);

	/* Size of symbol table and Index to first global symbol */
	hdr->sym_shdr.sh_size = (Elf32_Word)(size_loc + size_gbl);
	hdr->sym_shdr.sh_info = (Elf32_Word)(size_loc / sizeof (Elf32_Sym));

	/* offset and size of string table */
	hdr->str_shdr.sh_offset = (Elf32_Off)((u_int)sizeof (ehdr) +
	    (u_int)(hdr->sym_shdr.sh_size));
	hdr->str_shdr.sh_size = (Elf32_Word)size_str;

	/* we have our image built. */
	retval = eip;

makeimage_err:
	kmem_free((caddr_t)localp, (u_int)(nlocals * sizeof (Elf32_Sym)));
	kmem_free((caddr_t)globalp, (u_int)(nglobals * sizeof (Elf32_Sym)));
	kmem_free(stringp, strsize);
	return (retval);
}

/*
 * Copy the module's symbol table entries into our symbols buffers,
 * and add to our string tbl buffer it's strings, adjusting the symbol
 * name offset accordingly.
 *
 * If the symbol is a stub, it's tossed.
 *
 * If the symbol is already defined (global) it's tossed.
 *
 * If the symbol (local) is null symbol entry, and the kernel module
 * has already been transferred, it's tossed.
 *
 * LOCKS: mod_lock should be set.
 */
static void
copysyms(struct module *mod, Elf32_Sym **localpp, Elf32_Sym **globalpp,
	caddr_t *stringpp, u_int *stridx)
{
	extern Elf32_Sym *kobj_lookup_all(struct module *, char *, int);
	static int is_stub(Elf32_Sym *);
	register int i;
	register char *symname = (char *)0;
	Elf32_Sym *sp, *tp, *ck;

	ASSERT(MUTEX_HELD(&mod_lock));

	/* LINTED [alignment is ok] */
	sp = (Elf32_Sym *)mod->symtbl;

	for (i = 0; i < mod->nsyms; i++) {
		symname = (char *)((u_int)mod->strings +
		    (u_int)sp->st_name);
		if (ELF32_ST_BIND(sp->st_info) == STB_LOCAL) {
			/* first the locals... */
			if ((sp->st_shndx != SHN_UNDEF) ||
			    (mod == (struct module *)(modules.mod_mp))) {
				**localpp = *sp++; /* struct copy */
				tp = *localpp;
				(*localpp)++;
			} else {
				/* otherwise, toss it. */
				sp++;
				continue;
			}
		} else {
			/*
			 * then the globals ...
			 *
			 * If the current module being copied *IS*
			 * the kernel module, no sense in looking for
			 * symbols in the kernel.
			 */
			if (mod != (struct module *)(modules.mod_mp)) {
				ck = kobj_lookup_all(mod, symname, 0);
				if (ck != (Elf32_Sym *)0) {
					/*
					 * If the symbol we found is a
					 * stub, then we don't have a
					 * duplicate, we have the *REAL*
					 * entry point for the stub.
					 * In that case, keep it. Otherwise
					 * it's a duplicate definition.
					 * Toss it.
					 */
					if (is_stub(ck) != 0) {
						sp++;
						continue;
					}
				}
			} else {
				/*
				 * The kernel module. If this sym
				 * is a stub, then Toss.
				 */
				if (is_stub(sp) == 0) {
					sp++;
					continue;
				}
			}
			/* typical global... */
			**globalpp = *sp++; /* struct copy */
			tp = *globalpp;
			(*globalpp)++;
		}

		/*
		 * Since our symbol table is in core, and all the
		 * symbols have been relocated, the shndx means nothing;
		 * our sh table certainly won't match that of the elf
		 * file for this module. The kernel linker has already done
		 * any relocation necessary. Thus, mark all the symbols
		 * shndx as absolute. Handle copying strtbl symname as well.
		 */
		if (tp->st_name != 0) {
			tp->st_shndx = SHN_ABS;
			tp->st_name = *stridx;
			while (*symname != '\0') {
				**stringpp = *symname++;
				(*stringpp)++;
				(*stridx)++;
			}
			(*stringpp)++;	/* step over null */
			(*stridx)++;	/* ditto here. */
		}
	}
}

/*
 * close a clone device. If ours is the last reference and the ELF
 * image doesn't represent the modules currently loaded, then get rid
 * of this image.  Otherwise, keep it around until there's a request to
 * unload this module.
 */
void
ksyms_clsclone(dev_t dev)
{
	extern minor_t getminor(dev_t);
	static void destroy(int);
	static int get_cur_elfimage();
	register struct elf_image *eip;
	register int clone;

	mutex_enter(image_mtx);
	if (ksyms_image == (struct elf_image **)0) {
		mutex_exit(image_mtx);
		return;
	}

	clone = (int)getminor(dev);

	mutex_enter(clone_mtx);
	if ((eip = ksyms_clones[clone]) == (struct elf_image *)0)
		goto clsclone_xit;	/* already closed */
	else
		ksyms_clones[clone] = (struct elf_image *)0;	/* closed */

#ifdef	KSYMS_DEBUG
	printf("ksyms_clsclone: closing clone: 0x%x using image: 0x%x\n",
	    clone, eip->index);
#endif	/* KSYMS_DEBUG */

	if (--eip->refcnt != 0)
		goto clsclone_xit;	/* still referenced */

	if (eip->index != get_cur_elfimage())
		destroy(eip->index);	/* image is out of date. */
clsclone_xit:
	mutex_exit(clone_mtx);
	mutex_exit(image_mtx);
}

/*
 * Get rid of all unreferenced ELF images.  If keep_current is non-zero,
 * we'll keep around an image that matches the currently loaded modules.
 */
void
ksyms_cleanup(int keep_current)
{
	static void destroy(int);
	static int get_cur_elfimage();

	register int i;
	register int curix;

	mutex_enter(image_mtx);
	if (ksyms_image == NULL) {
		mutex_exit(image_mtx);
		return;
	}

	if (keep_current)
		curix = get_cur_elfimage();
	else
		curix = -1;

	for (i = 0; i < nksyms_images; i++) {
		if (i != curix && ksyms_image[i] != NULL &&
		    ksyms_image[i]->refcnt == 0)
			destroy(i);
	}
	mutex_exit(image_mtx);
}

static void
destroy(int n)
{
	extern struct as kas;
	register struct elf_image *eip;

	ASSERT(MUTEX_HELD(image_mtx));

#ifdef	KSYMS_DEBUG
	printf("destroy: destroying image: 0x%x\n", n);
#endif	/* KSYMS_DEBUG */

	eip = ksyms_image[n];
	ksyms_image[n] = NULL;

	segkp_release(segkp, eip->elf_base);
	kmem_free(eip, sizeof (struct elf_image));
}

/*
 * return the most current image.
 */
static int
get_cur_elfimage()
{
	register struct elf_image *eip;
	register int i;

	ASSERT(MUTEX_HELD(image_mtx));

	/*
	 * If we're only supposed to use one image, then if we already
	 * have created one, use it!
	 */
	if (ksyms_oneimage) {
		if (ksyms_image[0] != NULL)
			return (0);
		else
			return (-1);
	/* NOTREACHED */
	}

	/*
	 * Search for an ELF image that has the same symbol tables
	 * as the modules currently loaded.
	 */
	for (i = 0; i < nksyms_images; i++) {
		if ((eip = ksyms_image[i]) == NULL)
			continue;

		mutex_enter(&mod_lock);
		if (eip->curr_mod_mix == mod_mix_changed) {
			mutex_exit(&mod_lock);
			return (i);
		}
		mutex_exit(&mod_lock);
	}
	return (-1);	/* no image is current. */
}

/*
 * Given a device, return the image ptr, or null if error.
 */
struct elf_image *
ksyms_elfimage(dev_t dev)
{
	extern minor_t getminor(dev_t);
	register int clone;
	register struct elf_image *val = NULL;

	ASSERT(MUTEX_HELD(image_mtx));	/* clone holds image ptrs */

	clone = (int)getminor(dev);

	mutex_enter(clone_mtx);

	if (ksyms_clones && clone < nksyms_clones)
		val = ksyms_clones[clone];

	mutex_exit(clone_mtx);

	return (val);
}

/*
 * Initialize a clone reference to the elf_image selected by the index
 * parameter.
 * Set the devp parameter to this minor number.
 */
static void
init_clone(dev_t *devp, int clone, int indx)
{
	extern major_t getemajor(dev_t);
	extern dev_t makedevice(major_t, minor_t);
#ifdef	KSYMS_DEBUG
	printf("init_clone: selected minor: 0x%x for image: 0x%x.\n",
	    clone, indx);
#endif	/* KSYMS_DEBUG */

	ASSERT(MUTEX_HELD(image_mtx));
	ASSERT(MUTEX_HELD(clone_mtx));

	ksyms_clones[clone] = ksyms_image[indx];
	*devp = makedevice(getemajor(*devp), (minor_t)clone);
}

/*
 * Reserve a clone device. Returns the index of an unused clone device,
 * or -1 if no free clone devices exist.
 */
static int
alloc_clone()
{
	register int i;

	ASSERT(MUTEX_HELD(image_mtx));
	ASSERT(MUTEX_HELD(clone_mtx));

	/* find a free minor number from our allowable range. */
	for (i = 0; i < nksyms_clones; i++) {
		if (ksyms_clones[i] == (struct elf_image *)0)
			break;
	}

	if (i >= nksyms_clones)	/* no free slots */
		return (-1);
	else
		return (i);	/* found one */
}

/*
 * Look at a symbol table entry and determine if it is a stub entry.
 *
 * Returns: 0 if 'sym' is a stub, -1 otherwise.
 */
static int
is_stub(Elf32_Sym *sym)
{
	extern char stubs_base[], stubs_end[]; /* modstubs.s, stubs.c */

	if ((sym->st_value >= (u_int)stubs_base) &&
	    (sym->st_value < (u_int)stubs_end)) {
		if (ELF32_ST_TYPE(sym->st_info) == STT_NOTYPE)
			return (0); /* yep, it's a stub. */
	}
	return (-1);
}
