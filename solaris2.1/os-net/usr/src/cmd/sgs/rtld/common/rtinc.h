/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)rtinc.h	1.6	92/07/14 SMI"	/* from SVr4.0 H6.2 load  1.2 */

#ifndef	RTINC_DOT_H
#define	RTINC_DOT_H

/*
 * Global macros, struct definitions and commonly needed include files.
 */

/*
 * LIST_TRAVERSE(List *L, Listnode *N, void *D)
 * is used as the only "argument" of a "for" loop to traverse a linked list.
 * The node pointer N is set to each node in turn and the corresponding data
 * pointer is copied to D.  The macro is used as in
 *   for (LIST_TRAVERSE(some_list, np, item)) {
 *	process(item);
 *   }
 */
#define	LIST_TRAVERSE(L, N, D) \
	(void) (((N) = (L)->head) != NULL && ((D) = (N)->data) != NULL); \
	(N) != NULL; \
	(void) (((N) = (N)->next) != NULL && ((D) = (N)->data) != NULL)

typedef	struct	listnode Listnode;
typedef	struct	list	List;

struct	listnode {			/* A node on a linked list */
	void		*data;		/* The data item */
	Listnode	*next;		/* The next element */
};

struct	list {				/* A linked list */
	Listnode	*head;		/* The first element */
	Listnode	*tail;		/* The last element */
};

/*
 * Return the greater of the two arguements.
 */
#define	max(a, b) ((a) < (b) ? (b) : (a))

/*
 * Types of directory search rules.
 */
#define	ENVDIRS 1
#define	RUNDIRS 2
#define	DEFAULT 3

/*
 * Linked list of directory names in a search path.
 */
struct pathnode {
	const char *name;
	int len;
	struct pathnode *next;
};
typedef struct pathnode Pnode;

/*
 * Make sure we get all commonly needed include files.
 */
#include	<fcntl.h>
#include	<elf.h>
#include	<link.h>
#include	<dlfcn.h>
#include	"machdep.h"
#include	"rtld.h"
#include	"dllib.h"
#include	"externs.h"
#include	<unistd.h>
#include	<sys/mman.h>


#ifdef	DEBUG
/*
 * Print a debugging message
 * Usage: DPRINTF(DBG_MAIN, (MSG_DEBUG, "I am here"));
 */
#define	DPRINTF(D, M)	if (_debugflag & (D)) _rtfprintf M
#else
#define	DPRINTF(D, M)
#endif

#endif
