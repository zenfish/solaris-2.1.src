#ident "@(#)f3_alloc.c	23.8 91/07/06 LIBFOLIO SMI"

/* from alloc.c 2.4 90/02/12 */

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include        <stdio.h>
#include        <string.h>
#include    	<setjmp.h>
#include        "cdefs.h"
#include	"frmath.h"
#include	"execute.h"
#include    	"opcntrl.h"
#include    	"oparith.h"
#include    	"opgraph.h"
#include    	"opother.h"
#include    	"glbvars.h"
#include	"alloc.h"		
#include    	"error.h"

#include	<sys/types.h>

int	PSCNT;

long	AllocAllowed(allowed)	/**********************************************/
long	allowed;
{
	pstate	*psp,*nextpsp;
	objhead	*targ,*next;

	if (allowed > 0)
	    ALLOWED = allowed;

	for (	psp = PSTATES.morerecent;
		(ALLOWED < ALLOCATED)	&&
		psp != (pstate *)(&PSTATES);
		psp = nextpsp) {

	    targ = psp->myobjects.link;
	    while (targ) {
		next = targ->link;
		if (targ->size > 0) {
#ifdef DEBUG
	/*		Printf("AA deallocating temp object !!\n"); */
#endif
			targ->size = -targ->size;
		} /* !!! */
		ALLOCATED += targ->size; /* all objects should be permanent */
		free((char *)targ);
		targ = next;
	    }
	    ALLOCATED -= sizeof(pstate);
	    PSCNT--;
	    psp->lessrecent->morerecent = psp->morerecent;
	    psp->morerecent->lessrecent = psp->lessrecent;
	    nextpsp = psp->morerecent;
	    free((char *)psp);
	}
	return(ALLOCATED);
}

char	*AllocObj(size,perm)	/**********************************************/
int	 size;
bool	 perm;
{
	objhead	*p;
	pstate	*psp = PSP;


	p = (objhead *)malloc(size);
	CHECK(NO_SPACE, !p);

	ALLOCATED += size;

	if (perm) size = -size;
	p->size = size;
	p->link = psp->myobjects.link;
	psp->myobjects.link = p;

	return((char *)p);
}

pstate	*AllocPState()		/**********************************************/
{
	pstate	*p;

	p = (pstate *)malloc(sizeof(pstate));
	if (p) {
	    ALLOCATED += sizeof(pstate);
	    PSCNT++;
	    p->myobjects.size = 0;
	    p->myobjects.link = NULL;
	    p->lessrecent = PSTATES.lessrecent;
	    p->morerecent = (pstate *)(&PSTATES);
	    PSTATES.lessrecent = p->lessrecent->morerecent = p;
	}

	return(p);
}

void	AllocPreambleDone()	/**********************************************/
{
	f3pair	*gp;
	f3pair	*globall = GLOBALL;
	objhead	*prev,*targ;

	for (gp = GLOBAL0; gp < globall; gp++) {
	    if ( gp->funix == EXECPROCix	|| /* ... XPROC perm already */
		 gp->funix == ARRAYix ) {
		AllocMakePerm((objhead *)(gp->arg.p));
	    }
	}

	if (SP > SB) return;

	prev = &(PSP->myobjects);
	for (;;) {
	    targ = prev->link;

	    /* explore to the end of the list (!targ) */
	    if ( !targ )	break;

	    if (targ->size > 0) { /* temporary; waste it */
		ALLOCATED -= targ->size;
		prev->link = targ->link;
		free((char *)targ);
	    } else {		  /* permanent */
		prev = targ;
	    }
	}
}

void	AllocSymbolDone1()	/**********************************************/
{
	f3pair	*sp;
	f3pair	*sb = SB;
	objhead	*prev,*targ;
	pstate	*psp;

	for (sp = SP-1; sp >= sb; sp--) {
	    targ = (objhead *)(sp->arg.p);
	    if (targ->size < 0) {
		continue;		/* permanent (!) */
	    }

	    ALLOCATED -= targ->size;	/* reclaim size now */
	    targ->size = 0;
	}

	for (	psp = PSTATES.lessrecent;
		psp->active && psp != (pstate *)(&PSTATES);
		psp = psp->lessrecent ) {
	    prev = &(psp->myobjects);
	    for (;;) {
		targ = prev->link;

		/* first permanent object (size<0) ends the process */
		if (!targ)		break;
		if (targ->size < 0)	break;

		/* object is either a true blood temporary (size > 0)
		   or a 'stack object' (size == 0); both must be
		   unlinked but only the former must be freed and
		   taken from ALLOCATED */
		prev->link = targ->link;
		if (targ->size > 0) {
		    ALLOCATED -= targ->size;
		    free((char *)targ);
		}
	    }
	}
}

void	AllocSymbolDone2()	/**********************************************/
{
	f3pair	*sp;
	f3pair	*sb = SB;
	objhead	*targ;

	for (sp = SP-1; sp >= sb; sp--) {
	    targ = (objhead *)(sp->arg.p);
	/*  only 'stack objects' should be freed */
	    if (targ->size == 0) {
		free((char *)targ);
	    }
	}
	SP = SB;

	AllocAllowed(ALLOWED);
}

#ifdef DEBUG
int	MALLOC_DEBUG=0;
#endif

void	AllocInitialize()	/**********************************************/
{
	PSTATES.morerecent =
	PSTATES.lessrecent = (pstate *)(&PSTATES);
	PSCNT = 0;
	ALLOCATED = 0;
	ALLOWED = ALLOCDEFAULT;
	HI = (char *)sbrk(0);

#ifdef DEBUG
	/* malloc_debug(MALLOC_DEBUG); */
#endif
}
