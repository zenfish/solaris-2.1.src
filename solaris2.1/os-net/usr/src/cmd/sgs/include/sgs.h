/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef	_SGS_H
#define	_SGS_H

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)sgs.h	1.8	92/07/14 SMI"

/*
 * Software identification.
 */
#define	SGS		""
#define	SGU_PKG		"Software Generation Utilities"
#define	SGU_REL		"(SGU) SunOS/SVR4 (LK-1.0)"


/* The first few .got and .plt entries are reserved
 *	PLT[0]	jump to dynamic linker (indirect through GOT[2])
 *
 *	GOT[0]	address of _DYNAMIC
 *	GOT[1]	link map address
 *	GOT[2]	address of rtbinder in rtld
 */
#define	PLT_XRTLD	0	/* plt index for jump to rtld */
#define	PLT_XNumber	4

#define	GOT_XDYNAMIC	0	/* got index for _DYNAMIC */
#define	GOT_XLINKMAP	1	/* got index for link map */
#define	GOT_XRTLD	2	/* got index for rtbinder */
#define	GOT_XNumber	3


#ifndef	_ASM
/*
 * LIST_TRAVERSE() is used as the only "argument" of a "for" loop to traverse
 * a linked list. The node pointer `node' is set to each node in turn and the
 * corresponding data pointer is copied to `data'.  The macro is used as in
 * 	for (LIST_TRAVERSE(List * list, Listnode * node, void * data)) {
 *		process(data);
 *	}
 */
#ifdef	__STDC__
#define	LIST_TRAVERSE(L, N, D) \
	(void) (((N) = (L)->head) != NULL && ((D) = (N)->data) != NULL); \
	(N) != NULL; \
	(void) (((N) = (N)->next) != NULL && ((D) = (N)->data) != NULL)
#else
#define	LIST_TRAVERSE(L, N, D) \
	(void) (((N) = (L)->head) != NULL && \
	((void *)(D) = (N)->data) != NULL); \
	(N) != NULL; \
	(void) (((N) = (N)->next) != NULL && ((void *)(D) = (N)->data) != NULL)
#endif

typedef	struct	listnode Listnode;
typedef	struct	list	List;

struct	listnode {			/* A node on a linked list */
	void *		data;		/* The data item */
	Listnode *	next;		/* The next element */
};

struct	list {				/* A linked list */
	Listnode *	head;		/* The first element */
	Listnode *	tail;		/* The last element */
};

#endif
#endif
