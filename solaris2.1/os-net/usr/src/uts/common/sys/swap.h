/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 *	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ifndef	_SYS_SWAP_H
#define	_SYS_SWAP_H

#pragma ident	"@(#)swap.h	1.19	92/07/14 SMI"	/* SVr4.0 11.16 */

#include <vm/anon.h>

#ifdef	__cplusplus
extern "C" {
#endif

/* The following are for the swapctl system call */

#define	SC_ADD		1	/* add a specified resource for swapping */
#define	SC_LIST		2	/* list all the swapping resources */
#define	SC_REMOVE	3	/* remove the specified swapping resource */
#define	SC_GETNSWP	4	/* get number of swap resources configured */
#define	SC_AINFO	5	/* get anonymous memory resource information */

typedef struct swapres {
	char	*sr_name;	/* pathname of the resource specified */
	off_t	sr_start;	/* starting offset of the swapping resource */
	off_t 	sr_length;	/* length of the swap area */
} swapres_t;

typedef struct swapent {
	char 	*ste_path;	/* get the name of the swap file */
	off_t	ste_start;	/* starting block for swapping */
	off_t	ste_length;	/* length of swap area */
	long	ste_pages;	/* numbers of pages for swapping */
	long	ste_free;	/* numbers of ste_pages free */
	long	ste_flags;	/* see below */
} swapent_t;

/* ste_flags values */

#define	ST_INDEL	0x01		/* Deletion of file is in progress. */
					/* Prevents others from deleting or */
					/* allocating from it */
#define	ST_DOINGDEL	0x02		/* Set during deletion of file */
					/* Clearing during deletion signals */
					/* that you want to add the file back */
					/* again, and will eventually cause */
					/* it to be added back */

typedef struct	swaptable {
	int	swt_n;			/* number of swapents following */
	struct	swapent	swt_ent[1];	/* array of swt_n swapents */
} swaptbl_t;

/*
 * VM - virtual swap device.
 */

struct	swapinfo {
	struct	vnode *si_vp;		/* vnode (commonvp if device) */
	u_int	si_soff;		/* starting offset (bytes) of file */
	u_int	si_eoff;		/* ending offset (bytes) of file */
	int	si_allocs;		/* # of conseq. allocs from this area */
	struct	swapinfo *si_next;	/* next swap area */
	short	si_flags;		/* flags defined below */
	ulong	si_npgs;		/* number of pages of swap space */
	ulong	si_nfpgs;		/* number of free pages of swap space */
	int 	si_pnamelen;		/* swap file name length + 1 */
	char 	*si_pname;		/* swap file name */
	int 	si_mapsize;		/* # bytes allocated for bitmap */
	u_int 	*si_swapslots;		/* bitmap of slots, unset == free */
	int 	si_hint;		/* first page to check if free */
/*
 * These fields are just for optimizing search for free slots.  Delete for FCS
 */
	int	si_checkcnt;		/* # of checks to find freeslot */
	int	si_alloccnt;		/* used to find ave checks */
};

/* Common flags for swap_rename and swap alloc */
#define	SA_ANY	0x01	/* Will accept any slot. */
#define	SA_NOT 	0x02 	/* Must have slot from swap dev other than input one */
#define	SA_MASK	0x03	/* Mask for swap_alloc-only flags */
/* swap rename flags only */
#define	SA_NORESV 0x04	/* Don't reserve anon space for rename */

#define	IS_SWAPVP(vp)	(((vp)->v_flag & VISSWAP) != 0)

/* Special error codes for swap_rename() */
#define	SE_NOSWAP	-1	/* No swap slots available to rename to */
#define	SE_NOANON	-2	/* No anon slot for swap slot, so no rename */

#ifdef _KERNEL
/*
 * Macro converting from anon slot to associated vnode and offset.
 * Normally reading from these fields of the anon slot is protected by
 * an_lock. However, there are a couple of places (segvn_kluster) where
 * we can't lock it because it could deadlock. Fortunately in those places
 * the action taken based on the name is not critical, or we're holding
 * another lock required during rename of the slot (page_lock, or anon_lock).
 */
#define	swap_xlate(AP, VPP, OFFP)	\
{					\
	*(VPP) = (AP)->an_vp;		\
	*(OFFP) = (AP)->an_off;		\
}

extern int swap_init(struct vnode *);
extern void swap_free(struct anon *);
extern struct anon *swap_anon(struct vnode *, u_int);
extern int swap_rename(struct vnode *, u_int, struct vnode **, u_int *, int);
extern int swap_alloc(struct anon *, u_int);
#endif	/* _KERNEL */

extern int swap_debug;
#ifdef SWAP_DEBUG
#define	SW_RENAME	0x01
#define	SW_RESV		0x02
#define	SW_ALLOC	0x04
#define	SW_CTL		0x08
#define	SWAP_PRINT(f, s, x1, x2, x3, x4, x5) \
		if (swap_debug & f) \
			printf(s, x1, x2, x3, x4, x5);
#else SWAP_DEBUG
#define	SWAP_PRINT(f, s, x1, x2, x3, x4, x5)
#endif SWAP_DEBUG

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_SWAP_H */
