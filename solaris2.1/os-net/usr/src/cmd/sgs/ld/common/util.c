/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)util.c	1.10	92/08/20 SMI"	/* SVR4 6.2/18.2 */

/*
 * Utility functions
 */

#ifdef	__STDC__
#include	<stdarg.h>
#include	<unistd.h>
#else
#include	<varargs.h>
#endif

#include	<stdio.h>
#include	<signal.h>
#include	"globals.h"
#include	"debug.h"

#ifndef	__STDC__
extern void	exit();
extern char *	malloc();
extern char *	calloc();
extern int	unlink();
#endif

static CONST char
	* Errmsg_list = "internal error: invalid list passed to %s",
	* Errmsg_nmem = "internal error: unable to allocate %d bytes";

static	Ofl_desc *	Ofl;

/*
 * Local Constants
 */
#define	MALLOC_CHUNK	500

/*
 * Exit after cleaning up
 */
static void
ldexit()
{
	(void) signal(SIGINT, SIG_IGN);
	(void) signal(SIGQUIT, SIG_DFL);
	(void) signal(SIGTERM, SIG_IGN);
	(void) signal(SIGHUP, SIG_DFL);

	/*
	 * If we have created an output file remove it.
	 */
	if (Ofl->ofl_fd > 0)
		(void) unlink(Ofl->ofl_name);
	exit(EXIT_FAILURE);
	/* NOTREACHED */
}

/*
 * Trap signals so as to call ldexit().
 */
void
#ifdef	__STDC__
init_signals(Ofl_desc * ofl)
#else
init_signals(ofl)
	Ofl_desc *	ofl;
#endif
{
	/*
	 * Initialize the output file descriptor address for use in the
	 * signal handler routine.
	 */
	Ofl = ofl;

#ifdef	__STDC__
	if (signal(SIGINT, (void (*)(int)) ldexit) == SIG_IGN)
		(void) signal(SIGINT, SIG_IGN);
	if (signal(SIGHUP, (void (*)(int)) ldexit) == SIG_IGN)
		(void) signal(SIGHUP, SIG_IGN);
	if (signal(SIGQUIT, (void (*)(int)) ldexit) == SIG_IGN)
		(void) signal(SIGQUIT, SIG_IGN);
#else
	if (signal(SIGINT, (void (*)()) ldexit) == SIG_IGN)
		(void) signal(SIGINT, SIG_IGN);
	if (signal(SIGHUP, (void (*)()) ldexit) == SIG_IGN)
		(void) signal(SIGHUP, SIG_IGN);
	if (signal(SIGQUIT, (void (*)()) ldexit) == SIG_IGN)
		(void) signal(SIGQUIT, SIG_IGN);
#endif
}

/*
 * Print a message to stdout
 */
/* VARARGS2 */
void
#ifdef	__STDC__
lderror(Error error, CONST char * format, ...)
#else
lderror(error, format, va_alist)
	Error		error;		/* Severity of the error */
	CONST char *	format;		/* Printf(3)-style format string */
	va_dcl
#endif
{
	int		elferr;		/* to hold libelf error code */
	va_list		ap;

	static CONST char * strings[] = {
		"",		"warning: ",	"fatal: ",
		"fatal: ",	"elf error: "
	};

	if (error > ERR_CONTINUE)
		(void) fputs("ld: ", stderr);
	(void) fputs(strings[error], stderr);

#ifdef	__STDC__
	va_start(ap, format);
#else
	va_start(ap);
#endif
	(void) vfprintf(stderr, format, ap);
	if (error == ERR_ELF)
		if ((elferr = elf_errno()) != 0)
			(void) fprintf(stderr, ": %s ", elf_errmsg(elferr));
	(void) fprintf(stderr, "\n");
	(void) fflush(stderr);
	va_end(ap);
	if (error > ERR_DEADLY)
		ldexit();
}

/*
 * List manipulation routines
 */

/*
 * Add an item to the indicated list.
 */
void
#ifdef	__STDC__
list_append(List * lst, CONST void * item)
#else
list_append(lst, item)
	List *		lst;		/* The list */
	CONST void *	item;		/* The item */
#endif
{
	CONST char *	errmsg = "list_append()";

	if (lst == NULL)
		lderror(ERR_FATAL, Errmsg_list, errmsg);
	if (lst->head == NULL)
		lst->head = lst->tail = NEWZERO(Listnode);
	else {
		if (lst->tail == NULL)
			lderror(ERR_FATAL, Errmsg_list, errmsg);
		lst->tail->next = NEWZERO(Listnode);
		lst->tail = lst->tail->next;
	}
	lst->tail->data = (void *)item;
	lst->tail->next = NULL;
}

/*
 * Add an item to the indicated list after the given node
 * and return a pointer to the list node created
 */
Listnode *
#ifdef	__STDC__
list_insert(Listnode * lnp, CONST void * item)
#else
list_insert(lnp, item)
	Listnode *	lnp;		/* The node to insert after */
	CONST void *	item;		/* The item */
#endif
{
	Listnode *	nlnp;		/* Temp list node ptr */

	if (lnp == NULL)
		lderror(ERR_FATAL, Errmsg_list, (CONST char *)"list_insert()");
	nlnp = NEWZERO(Listnode);
	nlnp->data = (void *)item;
	nlnp->next = lnp->next;
	lnp->next = nlnp;
	return (nlnp);
}

/*
 * Prepend an item to the indicated list and return a pointer to the
 * list node created
 */
Listnode *
#ifdef	__STDC__
list_prepend(List * lst, CONST void * item)
#else
list_prepend(lst, item)
	List *		lst;		/* The list */
	CONST void *	item;		/* The item */
#endif
{
	Listnode *	lnp;		/* Temp list node ptr */

	if (lst == NULL)
		lderror(ERR_FATAL, Errmsg_list, (CONST char *)"list_prepend()");
	if (lst->head == NULL)
		lst->head = lst->tail = NEWZERO(Listnode);
	else {
		lnp = NEWZERO(Listnode);
		lnp->next = lst->head;
		lst->head = lnp;
	}
	lst->head->data = (void *)item;
	return (lst->head);
}

/*
 * Find out where to insert the node for reordering.  List of insect structures
 * is traversed and the is_txtndx field of the insect structure is examined
 * and that determines where the new input section should be inserted.
 * All input sections which have a non zero is_txtndx value will be placed
 * in ascending order before sections with zero is_txtndx value.  This
 * implies that any section that does not appear in the map file will be
 * placed at the end of this list as it will have a is_txtndx value of 0.
 * Returns:  NULL if the input section should be inserted at beginning
 * of list else A pointer to the entry AFTER which this new section should
 * be inserted.
 */
Listnode*
list_where(lst, num)
	List *lst;
	Word num;
{
	Listnode	*ln, *pln;	/* Temp list node ptr */
	Is_desc		*tsect;		/* Temp Insect structure */
	Word		n;

	if (lst == NULL)
		lderror(ERR_FATAL, Errmsg_list, (CONST char *)"list_where");

	/*  No input sections exist, so add at beginning of list */
	if (lst->head == NULL)
		return (NULL);

	for (ln = lst->head, pln = ln; ln != NULL; pln = ln, ln = ln->next) {
		tsect = (Is_desc *) ln->data;
		/*
		 *  This should never happen, but if it should we
		 *  try to do the right thing.  Insert at the
		 *  beginning of list if no other items exist, else
		 *  end of already existing list, prior to this null
		 *  item.
		 */
		if (tsect == NULL) {
			if (ln == pln) {
				return (NULL);
			} else {
				return (pln);
			}
		}
		/*
		 *  We have reached end of reorderable items.  All
		 *  following items have is_txtndx values of zero
		 *  So insert at end of reorderable items.
		 */
		if ((n = tsect->is_txtndx) > num || n == 0) {
			if (ln == pln) {
				return (NULL);
			} else {
				return (pln);
			}
		}
		/*
		 *  We have reached end of list, so insert
		 *  at the end of this list.
		 */
		if (n != 0 && ln->next == NULL)
			return (ln);
	}
	return (NULL);
}

/*
 * Memory allocation interface routines
 */

/*
 * Call malloc(3) to allocate memory and exit gracefully
 * if none can be found
 */
void *
mymalloc(nBytes)
	unsigned int	nBytes;	/* Number of bytes to allocate */
{
	register void *	mem;	/* Pointer to memory to be allocated */

	if ((mem = malloc(nBytes)) == NULL) {
		lderror(ERR_FATAL, Errmsg_nmem, nBytes);
	}
	DBG_CALL((DBG_UTIL_5, nBytes, mem));
	return (mem);
}

/*
 * Call calloc(3) to allocate ZEROED-OUT memory and exit gracefully
 * if none can be found
 */
void *
mycalloc(nBytes)
	unsigned int	nBytes;	/* Number of bytes to allocate */
{
	register void *	mem;	/* Pointer to memory to be allocated */

	if ((mem = calloc(1, nBytes)) == NULL) {
		lderror(ERR_FATAL, Errmsg_nmem, nBytes);
	}
	DBG_CALL((DBG_UTIL_6, nBytes, mem));
	return (mem);
}
