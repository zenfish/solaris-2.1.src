#pragma ident "@(#)alloc.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * alloc.h 2.2 90/01/24
 *
 */

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#define	TEMP	FALSE
#define	PERM	TRUE
#define	ALLOCDEFAULT	(1024 * 50)

#define	AllocMakePerm(p)	if ((p)->size > 0) (p)->size = -(p)->size

extern void	 AllocInitialize();

extern char	*AllocObj( /* int size, bool permanency */ );
/*	Allocates an object of <size> bytes; this number must include
	space for an <objhead>. The object belongs to the current preamble
	state (*PSP), and is TEMP/PERM depending on <permanency>. May fail
	with a <NO_SPACE> error. */

extern pstate	*AllocPState();
/*	Allocates a preamble state header and returns a pointer to it. The
	allocated preamble state is placed as the most recently used one.
	Returns NULL when allocation fails. */

extern void	 AllocPreambleDone();
/*	Should be called after the preamble has been executed. It makes
	every object in global memory permanent; additionally, if the stack
	is empty, it frees every temporary object in the current preamble
	state. This call is also used by the <alloc> module to update the
	position of the current preamble in the MRU-LRU list. */

extern void	 AllocSymbolDone1();
/*	Should be called after the execution of a symbol. It partially
	reclaims the space occupied by temporary objects in the current
	preamble (it does not truly free the objects in the stack, because
	these are still needed; it does, however, count them as deleted
	in <ALLOCATED> and <PSP->myobjects.size>. */

extern void	 AllocSymbolDone2();
/*	Should be called whenever the current symbol will not be accessed
	any longer (eg, before beginning the execution of a new symbol); it
	completes the space reclamation initiated by <AllocSymbolDone1> (frees
	the stack objects) and enforces the decacheing limit. */

extern long	 AllocAllowed( /* long limit */ );
/*	Sets the new decacheing limit to <limit> and, if necessary,
	decaches preamble states (beginning with the least recently used
	and progressing to the most recently used) until the remaining
	preamble states occupy no more than <limit> bytes. Returns the
	remaining total bytes allocated. A negative value of <limit> does
	not change the decacheing limit but still enforces it. */


