/*	@(#)kvm_impl.h 2.16 90/07/19 SMI	*/

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#include <unistd.h>
#include <sys/types.h>
#include <vm/seg.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/page.h>
#include <sys/dumphdr.h>
#include <sys/kvtopdata.h>

/* libkvm library debugging */
#ifdef _KVM_DEBUG
/* no varargs for macros, unfortunately */
#define KVM_ERROR_1(s)		_kvm_error((s))
#define KVM_ERROR_2(s,t)	_kvm_error((s),(t))
#define KVM_PERROR_1(s)		_kvm_perror((s))
#define KVM_PERROR_2(s,t)	_kvm_perror((s),(t))
extern void _kvm_error(), _kvm_perror();
#else
#define KVM_ERROR_1(s)		/* do nothing */
#define KVM_ERROR_2(s,t)	/* do nothing */
#define KVM_PERROR_1(s)		/* do nothing */
#define KVM_PERROR_2(s,t)	/* do nothing */
#endif _KVM_DEBUG

#define	LIVE_NAMELIST	"/dev/ksyms"
#define	LIVE_COREFILE	"/dev/mem"
#define	LIVE_VIRTMEM	"/dev/kmem"
#define	LIVE_SWAPFILE	"/dev/drum"

#ifdef sun3
extern u_long		_kvm_gapaddr, _kvm_gapsize;
#define	kvtop(kd, x)    (((x) >= _kvm_gapaddr) ? \
				((x) - KERNELBASE + _kvm_gapsize) : \
				(x) - KERNELBASE)
#else
extern u_int	kvtop(kvm_t *kd, u_int x);
#endif sun3

struct _kvmd {		/* libkvm dynamic variables */
	int	wflag;		/* true if kernel opened for write */
	int	namefd;		/* namelist file descriptor */
	int	corefd;		/* corefile file descriptor */
	int	virtfd;		/* virtual memory file descriptor */
	int	swapfd;		/* swap file descriptor */
	char	*name;		/* saved name of namelist file */
	char	*core;		/* saved name of corefile file */
	char	*virt;		/* saved name of virtual memory file */
	char	*swap;		/* saved name of swap file */

	u_int	nproc;		/* number of process structures */
	u_long	proc;		/* address of process table */
	u_int	Syslimit;	/* max kernel virtual addr mapped by Sysmap */
	u_int	E_Syslimit;	/* max kernel virtual addr mapped by E_Sysmap*/
	u_int	econtig;	/* end of contiguous kernel memory */
	struct pte *Sysmap;	/* kernel pte cache */
	struct pte *E_Sysmap;	/* (optional) kernel 'ethernet' pte cache */
	struct as Kas;		/* kernel address space */
	struct seg Ktextseg;	/* segment that covers kernel text+data */
	struct seg Kseg;	/* segment structure that covers Sysmap */
	struct seg E_Kseg;	/* segment structure that covers E_Sysmap */
	struct seg_ops *segvn;	/* ops vector for segvn segments */
	struct seg_ops *segmap;	/* ops vector for segmap segments */
	struct seg_ops *segdev;	/* ops vector for segdev segments */
	struct seg_ops *segkmem; /* ops vector for segkmem segments */
	struct seg_ops *segu;   /* ops vector for segu segments */
	struct seg_ops *segkp;  /* ops vector for segkp segments */
	struct swapinfo *sip;	/* ptr to linked list of swapinfo structures */
	struct swapinfo *swapinfo; /* kernel virtual addr of 1st swapinfo */
	struct memseg memseg;   /* first memory segment */
	u_int nbuckets;		/* number of segkp buckets */
	u_int	page_hashsz;	/* number of buckets in page hash list */
	struct page **page_hash; /* address of page hash list */

	struct proc *pbuf;	/* pointer to process table cache */
	int	pnext;		/* kvmnextproc() pointer */
	char	*uarea;		/* pointer to u-area buffer */

	char	*sbuf;	/* pointer to process stack cache */
	int	stkpg;		/* page in stack cache */
	struct seg useg;	/* segment structure for user pages */

	struct as Uas;		/* default user address space */
	struct condensed {
		struct dumphdr *cd_dp;	/* dumphdr pointer */
		off_t	*cd_atoo;	/* pointer to offset array */
		int cd_atoosize;	/* number of elements in array */
		int cd_chunksize;	/* size of each chunk, in bytes */
		} *corecdp;	/* if not null, core file is condensed */
	struct condensed *swapcdp; /* if not null, swap file is condensed */
	struct kvtopdata kvtopdata;	/* for kvtop() */
};
