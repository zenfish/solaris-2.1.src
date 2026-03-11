/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)kvmopen.c	2.27	92/07/14 SMI"

#include "kvm.h"
#include "kvm_impl.h"
#include <stdio.h>
#include <nlist.h>
#include <varargs.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/param.h>
#include <sys/mman.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/swap.h>
#include <sys/sysmacros.h>	/* for roundup() */
#include <sys/proc.h>
#include <sys/thread.h>
#include <sys/msgbuf.h>

/*
 * This used to be in sys/param.h in 4.1.
 * It now lives in sys/fs/ufs_fs.h, which is a strange place for
 * non-fs specific macros.  Anyhow, we just copy it to avoid hauling
 * in a whole load of fs-specific include files.
 */
#define isset(a,i)      ((a)[(i)/NBBY] & (1<<((i)%NBBY)))

static struct nlist knl[] = {
	{ "Sysmap" },
#define X_SYSMAP	0
	{ "Syslimit" },
#define X_SYSLIMIT	1
	{ "practive" },
#define X_PROC		2
	{ "nproc" },
#define X_NPROC		3
	{ "segvn_ops" },
#define X_SEGVN		4
	{ "segmap_ops" },
#define X_SEGMAP	5
	{ "segdev_ops" },
#define X_SEGDEV	6
	{ "swapinfo" },
#define X_SWAPINFO	7
	{ "memsegs" },
#define X_MEMSEGS	8
	{ "segu_ops" },
#define X_SEGU		9
	{ "page_hash" },
#define X_PAGE_HASH	10
	{ "page_hashsz" },
#define X_PAGE_HASHSZ	11
	{ "econtig" },
#define X_ECONTIG	12
	{ "kas" },
#define X_KAS		13
	{ "kvseg" },
#define X_KSEG		14
	{ "segkmem_ops" },
#define X_SEGKMEM	15
	{ "segkp_ops" },
#define X_SEGKP		16
	{ "segkp_nbuckets" },
#define X_SEGKP_NBUCK	17
	{ "nbuckets" },		/* XXX this should be deleted as soon as */
				/* segkp_nbuckets becomes official */
#define X_NBUCK		18
	{ "end" },
#define X_END		19
	{ "E_Sysmap" },
#define X_E_SYSMAP	20
	{ "E_Syslimit" },
#define X_E_SYSLIMIT	21
	{ "E_kvseg" },
#define X_E_KSEG	22
	{ "" },
};
#define knlsize	(sizeof (knl) / sizeof (struct nlist))

#ifdef sun3
#include <machine/cpu.h>
u_long _kvm_kend;
u_long _kvm_gapaddr;
u_long _kvm_gapsize;
#endif sun3

extern caddr_t mmap();

static void openerror(), openperror();
static int getkvtopdata(kvm_t *, char *, char *);
static int getkvar();

/*
 * Open kernel namelist and core image files and initialize libkvm
 */
kvm_t *
kvm_open(namelist, corefile, swapfile, flag, err)
	char *namelist;
	char *corefile;
	char *swapfile;
	int flag;
	char *err;
{
	register int msize;
	register kvm_t *kd;
	struct nlist kn[knlsize];
	u_long memseg;

	kd = (kvm_t *)malloc((u_int)sizeof (struct _kvmd));
	if (kd == NULL) {
		openperror(err, "cannot allocate space for kvm_t");
		return (NULL);
	}
	kd->namefd = -1;
	kd->corefd = -1;
	kd->virtfd = -1;
	kd->swapfd = -1;
	kd->pnext = 0;
	kd->uarea = NULL;
	kd->pbuf = NULL;
	kd->sbuf = NULL;
	kd->Sysmap = NULL;
	kd->E_Sysmap = NULL;
	kd->econtig = NULL;
	kd->sip = NULL;
	kd->corecdp = NULL;
	kd->swapcdp = NULL;

	/* copy static array to dynamic storage for reentrancy purposes */
	memcpy(kn, knl, sizeof (knl));

	switch (flag) {
	case O_RDWR:
		kd->wflag = 1;
		break;
	case O_RDONLY:
		kd->wflag = 0;
		break;
	default:
		openerror(err, "illegal flag 0x%x to kvm_open()", flag);
		goto error;
	}

	if (namelist == NULL)
		namelist = LIVE_NAMELIST;
	kd->name = namelist;
	if ((kd->namefd = open(kd->name, O_RDONLY, 0)) < 0) {
		openperror(err, "cannot open %s", kd->name);
		goto error;
	}

	if (corefile == NULL) {
		corefile = LIVE_COREFILE;
		kd->virt = LIVE_VIRTMEM;
		if ((kd->virtfd = open(kd->virt, flag, 0)) < 0) {
			openperror(err, "cannot open %s", kd->virt);
			goto error;
		}
		flag = O_RDONLY;	/* open /dev/mem readonly */
	}
	kd->core = corefile;
	if ((kd->corefd = open(kd->core, flag, 0)) < 0) {
		openperror(err, "cannot open %s", kd->core);
		goto error;
	}
	if (condensed_setup(kd->corefd, &kd->corecdp, kd->core, err) == -1)
		goto error;	/* condensed_setup calls openperror */
	if (swapfile != NULL) {
		kd->swap = swapfile;
		if ((kd->swapfd = open(kd->swap, O_RDONLY, 0)) < 0) {
			openperror(err, "cannot open %s", kd->swap);
			goto error;
		}
		if (condensed_setup(kd->swapfd, &kd->swapcdp, kd->swap,
				    err) == -1)
			goto error;
	}

	/*
	 * read kernel data for internal library use
	 */
	if (nlist(kd->name, kn) == -1 ) {
		openerror(err, "%s: not a kernel namelist", kd->name);
		goto error;
	}

	/*
	 * fetch the translation table from the memory image
	 * so that we can translate virtual addresses in the range
	 * KERNELBASE -> econtig into physical offsets.  And no,
	 * we can't just subtract KERNELBASE from the va any more ..
	 */
	if (getkvtopdata(kd, err, "kvtopdata") != 0) {
		openerror(err, "%s: unable to read kvtopdata", kd->core);
		goto error;
	}

#ifdef sun3
/*
 * The following cruft is necessary to deal with the discontinuity
 * in the kernel virtual-to-physical mapping on Sun-3's that results
 * from the presence of the 3/50 frame buffer memory at 1MB.  Virtual
 * addresses greater than _kvm_gapaddr have their physical addresses
 * offset by _kvm_gapsize.
 */
	if (kn[X_END].n_type == N_UNDF) {
		openerror(err, "%s: _end not defined", kd->core);
		goto error;
	}
	_kvm_kend = ctob(btoc(kn[X_END].n_value - KERNELBASE)) + KERNELBASE;
	if (_kvm_kend < KERNELBASE + OBFBADDR) {
		_kvm_gapaddr = _kvm_kend;
		_kvm_gapsize = (KERNELBASE + OBFBADDR - _kvm_kend) + FBSIZE;
	} else {
		_kvm_gapaddr = KERNELBASE + OBFBADDR;
		_kvm_gapsize = FBSIZE;
	}
#endif sun3

	if (getkvar(kd, kn[X_KAS].n_value, (caddr_t)&kd->Kas, 
	    sizeof (struct as), err, "kas") != 0)
		goto error;

	if (getkvar(kd, (u_long)kd->Kas.a_segs, (caddr_t)&kd->Ktextseg, 
	    sizeof (struct seg), err, "ktextseg") != 0)
		goto error;

	if (getkvar(kd, kn[X_KSEG].n_value,(caddr_t)&kd->Kseg,
	    sizeof (struct seg), err, "kvseg") != 0)
		goto error;

	if (kn[X_E_KSEG].n_value) {
		/*
		 * Not all kernels have or need this map
		 */
		if (getkvar(kd, kn[X_E_KSEG].n_value, (caddr_t)&kd->E_Kseg,
		    sizeof (struct seg), err, "E_kvseg") != 0)
			goto error;
	}

	if (getkvar(kd, kn[X_ECONTIG].n_value, (caddr_t)&kd->econtig,
	    sizeof (int), err, "econtig") != 0)
		goto error;

	/*
	 * XXX	Why do we nlist() for Syslimit and E_Syslimit if we're
	 *	going to compute them anyway?
	 */

	kd->Syslimit = (u_int)kd->Kseg.s_base + kd->Kseg.s_size;
	msize = (kd->Kseg.s_size >> MMU_PAGESHIFT) * sizeof (struct pte);
	kd->Sysmap = (struct pte *)malloc((u_int)msize);
	if (kd->Sysmap == NULL) {
		openperror(err, "cannot allocate space for Sysmap");
		goto error;
	}
	if (getkvar(kd, kn[X_SYSMAP].n_value, (caddr_t)kd->Sysmap,
	    msize, err, "Sysmap") != 0)
		goto error;

	if (kn[X_E_KSEG].n_value) {
		/*
		 * Not all kernels have or need this map
		 */
		kd->E_Syslimit = (u_int)kd->E_Kseg.s_base + kd->E_Kseg.s_size;
		msize = (kd->E_Kseg.s_size >> MMU_PAGESHIFT)
		    * sizeof (struct pte);
		kd->E_Sysmap = (struct pte *)malloc((u_int)msize);
		if (kd->E_Sysmap == NULL) {
			openperror(err, "cannot allocate space for E_Sysmap");
			goto error;
			}
		if (getkvar(kd, kn[X_E_SYSMAP].n_value, (caddr_t)kd->E_Sysmap,
		    msize, err, "E_Sysmap") != 0)
			goto error;
	}

#define getval(o, b)	\
	if (kvm_read(kd, kn[o].n_value, 				\
		(caddr_t)&kd->b, sizeof (kd->b)) != sizeof (kd->b)) {	\
		openerror(err, "%s: can't find %s", kd->name, #b);	\
		goto error;						\
	}

	/* save segment mapping and process table info */
	kd->segvn = (struct seg_ops *)kn[X_SEGVN].n_value;
	kd->segmap = (struct seg_ops *)kn[X_SEGMAP].n_value;
	kd->segkmem = (struct seg_ops *)kn[X_SEGKMEM].n_value;
	kd->segdev = (struct seg_ops *)kn[X_SEGDEV].n_value;
	kd->segu = (struct seg_ops *)kn[X_SEGU].n_value;
	kd->segkp = (struct seg_ops *)kn[X_SEGKP].n_value;

	kvm_read(kd, kn[X_MEMSEGS].n_value, (caddr_t)&memseg, sizeof memseg);
	kvm_read(kd, memseg, (caddr_t)&kd->memseg, sizeof (struct memseg));
	getval(X_SWAPINFO, swapinfo);

	getval(X_PAGE_HASH, page_hash);
	getval(X_PAGE_HASHSZ, page_hashsz);
	/*
	 * In order to determine the current proc, we must first
	 * determine the current thread.
	 */
	{
		static proc_t *prc;

		kvm_read(kd, kn[X_PROC].n_value, (caddr_t)&prc,
			 sizeof (proc_t *));
		kd->proc = (u_long)prc;
	}	
	kd->pnext = kd->proc;
	getval(X_NPROC, nproc);

	/*
	 * Look for segkp_nbuckets.  Some early kernels may not have
	 * this value defined.  If not, look for nbuckets.  If that
	 * is not defined, default to 100, the right value for kernels
	 * that didn't define either symbol.
	 *
	 * XXX in the future we should only look for segkp_nbuckets.
	 */
	
	if (kn[X_SEGKP_NBUCK].n_value) {
		getval(X_SEGKP_NBUCK, nbuckets);
	} else if (kn[X_NBUCK].n_value) {
		getval(X_NBUCK, nbuckets);
	} else
		kd->nbuckets = 100;
		
	return (kd);

error:
	(void) kvm_close(kd);
	return (NULL);
}

/*
 * Translate kernel virtual address in the range KERNELBASE
 * to econtig to a physical offset in the memory image
 */
u_int
kvtop(kvm_t *kd, u_int va)
{
	register int	i;
	register u_int	pagesize = kd->kvtopdata.pagesize;

	for (i = 0; i < NKVTOPENTS; i++) {
		struct kvtopent *ke = &(kd->kvtopdata.kvtopmap[i]);

		if (ke->kvpm_vaddr <= va &&
		    va < ke->kvpm_vaddr + ke->kvpm_len * pagesize) {
			return (ke->kvpm_pfnum * pagesize
			    + (va - ke->kvpm_vaddr));
		}

		if (ke->kvpm_vaddr == 0)
			break;
	}

	return ((u_int) -1);	/* an "impossible" address */
}

static int
readkvar(kvm_t *kd, u_long paddr, caddr_t buf, int size, char *err, char *name)
{
	if (_uncondense(kd, kd->corefd, &paddr)) {
		openperror(err, "%s: uncondense error on %s", kd->core, name);
		return (-1);
	}
	if (lseek(kd->corefd, (off_t)paddr, L_SET) == -1) {
		openperror(err, "%s: seek error on %s", kd->core, name);
		return (-1);
	}
	if (read(kd->corefd, buf, size) != size) {
		openperror(err, "%s: read error on %s", kd->core, name);
		return (-1);
	}
	return (0);
}

#define MSGBUF_PHYS	0x2000		/* true forall archs? */

static int
getkvtopdata(kvm_t *kd, char *err, char *name)
{
	struct msgbuf_hd msgbuf_hd;

	if (readkvar(kd, MSGBUF_PHYS, (char *)&msgbuf_hd, sizeof (msgbuf_hd),
	    err, name) == -1) {
		openerror(err, "%s: unable to read msgbuf for %s", kd->core,
		    name);
		return (-1);
	}

	if (msgbuf_hd.msgh_magic != MSG_MAGIC) {
		openerror(err, "%s: corrupt msgbuf for %s", kd->core, name);
		/* bailing out near line 1 .. */
		return (-1);
	}

	if (readkvar(kd, msgbuf_hd.msgh_map, (char *)&kd->kvtopdata,
	    sizeof (struct kvtopdata), err, name) == -1) {
		openerror(err, "%s: unable to read %s", kd->core, name);
		return (-1);
	}

	/*
	 * Validate the kvtopdata to make sure we believe it.
	 */
	if (kd->kvtopdata.kvtopmap[0].kvpm_vaddr <= KERNELBASE) {
		openerror(err, "%s: corrupt %s", kd->core, name);
		return (-1);
	}

	return (0);
}

static int
getkvar(kd, kaddr, buf, size, err, name)
	kvm_t *kd;
	u_long kaddr;
	caddr_t buf;
	int size;
	char *err, *name;
{
	u_int paddr;

	paddr = kvtop(kd, kaddr);
	return (readkvar(kd, paddr, buf, size, err, name));
}

static int
condensed_setup(fd, cdpp, name, err)
	int fd;
	struct condensed **cdpp;
	char *name, *err;
{
	struct dumphdr *dp = (struct dumphdr *) -1;
	struct condensed *cdp;
	char *bitmap = (char *) -1;
	off_t *atoo = NULL;
	off_t offset;
	int bitmapsize;
	int pagesize;
	int chunksize;
	int nchunks;
	int i;
	int rc = 0;

	*cdpp = cdp = NULL;

	/* See if beginning of file is a dumphdr */
	dp = (struct dumphdr *)mmap(0, sizeof(struct dumphdr),
					PROT_READ, MAP_PRIVATE, fd, 0);
	if ((int)dp == -1) {
		/* This is okay; assume not condensed */
		KVM_ERROR_2("cannot mmap %s; assuming non_condensed", name);
		goto not_condensed;
	}
	if (dp->dump_magic != DUMP_MAGIC || 
	    (dp->dump_flags & DF_VALID) == 0) {
		/* not condensed */
		goto not_condensed;
	}
	pagesize = dp->dump_pagesize;

	/* get the bitmap */
	bitmapsize = dp->dump_bitmapsize;
	bitmap = mmap(0, bitmapsize, PROT_READ, MAP_PRIVATE, fd, pagesize);
	if ((int)bitmap == -1) {
		openperror(err, "cannot mmap %s's bitmap", name);
		goto error;
	}

	/* allocate the address to offset table */
	if ((atoo = (off_t *)
		calloc(bitmapsize * NBBY, sizeof(*atoo))) == NULL) {
		openperror(err, "cannot allocate %s's uncondensing table",
				name);
		goto error;
	}

	/* allocate the condensed structure */
	if ((cdp = (struct condensed *)
			malloc(sizeof(struct condensed))) == NULL) {
		openperror(err, "cannot allocate %s's struct condensed",
				name);
		goto error;
	}
	cdp->cd_atoo = atoo;
	cdp->cd_atoosize = bitmapsize * NBBY;
	cdp->cd_dp = dp;
	*cdpp = cdp;

	cdp->cd_chunksize = chunksize = pagesize * dp->dump_chunksize;
	offset = pagesize + roundup(bitmapsize, pagesize);
	nchunks = dp->dump_nchunks;

	for (i=0; nchunks > 0; i++) {
		if (isset(bitmap, i)) {
			atoo[i] = offset;
			offset += chunksize;
			nchunks--;
		}
	}

	goto done;

error:
	rc = -1;
not_condensed:
	if (cdp) {
		(void) free((char *)cdp);
		*cdpp = NULL;
	}
	if ((int)dp != -1)
		(void) munmap((caddr_t)dp, sizeof(*dp));
	if (atoo)
		(void) free((char *)atoo);
done:
	if ((int)bitmap != -1)
		(void) munmap((caddr_t)bitmap, bitmapsize);

	return (rc);
}

static void
condensed_takedown(cdp)
	struct condensed *cdp;
{
	struct dumphdr *dp;
	off_t *atoo;

	if (cdp) {
		if ((int)(dp = cdp->cd_dp) != -1) {
			(void) munmap((caddr_t)dp, sizeof(*dp));
		}
		if ((atoo = cdp->cd_atoo) != NULL) {
			(void) free((char *)atoo);
		}
		(void) free((char *)cdp);
	}
}

/*
 * Close files associated with libkvm
 */
int
kvm_close(kd)
	kvm_t *kd;
{
	register struct swapinfo *sn;

	(void) kvm_setproc(kd);	/* rewind process table state */
	if (kd->namefd != -1) {
		(void) close(kd->namefd);
	}
	if (kd->corefd != -1) {
		(void) close(kd->corefd);
	}
	if (kd->virtfd != -1) {
		(void) close(kd->virtfd);
	}
	if (kd->swapfd != -1) {
		(void) close(kd->swapfd);
	}
	if (kd->pbuf != NULL) {
		free((char *)kd->pbuf);
	}
	if (kd->sbuf != NULL) {
		free((char *)kd->sbuf);
	}
	if (kd->Sysmap != NULL) {
		free((char *)kd->Sysmap);
	}
	if (kd->E_Sysmap != NULL) {
		free((char *)kd->E_Sysmap);
	}
	while ((sn = kd->sip) != NULL) {
		kd->sip = sn->si_next;
		free(sn->si_pname);
		free((char *)sn);
	}
	condensed_takedown(kd->corecdp);
	condensed_takedown(kd->swapcdp);
	free((char *)kd);
	return (0);
}

/*
 * Reset the position pointers for kvm_nextproc().
 * This routine is here so that kvmnextproc.o isn't always included.
 */
int
kvm_setproc(kd)
	kvm_t *kd;
{

	kd->pnext = kd->proc;		/* rewind the position ptr */
	return (0);
}

#ifdef sun3
/*
 * convert virtual address into physical address
 * undocumented for savecore to use to bypass handling of frame buffer hole
 *
 */
int
kvm_kdtop(kd, addr)
kvm_t *kd;
int addr;
{
        return(kvtop(kd, addr + KERNELBASE));
}
#endif

/*
 * openerror - print error messages for kvm_open() if prefix is non-NULL
 */
/*VARARGS*/
static void
openerror(va_alist)
	va_dcl
{
	va_list args;
	char *prefix, *fmt;

	va_start(args);

	prefix = va_arg(args, char *);
	if (prefix == NULL)
		goto done;

	fprintf(stderr, "%s: ", prefix);
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	putc('\n', stderr); 

done:
	va_end(args);
}

/*VARARGS*/
static void
openperror(va_alist)
	va_dcl
{
	va_list args;
	char *prefix, *fmt;

	va_start(args);

	prefix = va_arg(args, char *);
	if (prefix == NULL)
		goto done;

	fprintf(stderr, "%s: ", prefix);
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	fprintf(stderr, ": ");
	perror("");

done:
	va_end(args);
}

/* debugging routines */
#ifdef _KVM_DEBUG

int _kvm_debug = _KVM_DEBUG;

/*VARARGS*/
void
_kvm_error(va_alist)
	va_dcl
{
	va_list args;
	char *fmt;

	if (!_kvm_debug)
		return;

	va_start(args);

	fprintf(stderr, "libkvm: ");
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	putc('\n', stderr); 

	va_end(args);
}

/*VARARGS*/
void
_kvm_perror(va_alist)
	va_dcl
{
	va_list args;
	char *fmt;

	if (!_kvm_debug)
		return;

	va_start(args);

	fprintf(stderr, "libkvm: ");
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	perror("");

	va_end(args);
}

#endif _KVM_DEBUG
