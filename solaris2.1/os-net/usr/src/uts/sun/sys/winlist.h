/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_WINLIST_H
#define	_SYS_WINLIST_H

#pragma ident	"@(#)winlist.h	1.5	92/07/14 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

#define	CBSIZE 28
#define	CROUND	0x1F		/* clist rounding; sizeof (int *) + CBSIZE-1 */
/*
 * A clist structure is the head of a linked list queue
 * of characters.  The characters are stored in blocks
 * containing a link and CBSIZE (param.h) characters.
 * The routines in tty_subr.c manipulate these structures.
 */
struct clist {
	int	c_cc;		/* character count */
	char	*c_cf;		/* pointer to first char */
	char	*c_cl;		/* pointer to last char */
};

/*
 * Raw structures for the character list routines.
 */
struct cblock {
	struct cblock *c_next;
	char	c_info[CBSIZE];
};
/* #ifdef KERNEL */
struct	cblock *cfree;
int	nclist;
struct	cblock *cfreelist;
int	cfreecount;
/* #endif */

#ifndef NULL
#define	NULL 0
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_WINLIST_H */
