#ifndef lint
static char sccsid[] = "@(#) cmap.c 24.2 90/08/07";
#endif


/*
 * Copyright (c) 1986-1990 by Sun Microsystems, Inc.
 */


#include <server/server.h>
#include <portable/portable.h>
#include <NeWS/PostScript.h>

#ifdef OWGX
#include <cscript/cscript.h>
#else
#include <cscript/cs_cmapst.h>
#endif /*OWGX*/
#include <X11/X.h>


#ifdef OWGX
/*FIXME*/
#else
/*
** The following function is also used in colormap.c and cs_cmap.c
*/

/*
** Creates a NeWS corpus for a colormap entry, adds it to the 
** 'slots' array of the colormap, and performs the proper
** reference counting.  
**
** IMPORTANT: the corpus returned has a reference count of 1,
** but this reference is because the corpus will either be
** put on the postscript stack or into the X11 resources database.
** The reference from cmap->slots[pixel].pixel is NOT counted.
**
** Returns 0 on memory allocation failure.
**
** Note: should only be executed if cmap->slots[pixel] is NULLREF.
*/

int
create_cmapentry_corpus(cmapref, pixel)
REF	cmapref;
Pixel	pixel;

{
    	COLORMAP	cmap = (COLORMAP)(entity_addr(cmapref));
	struct corpus	*c;
	REF		tmp;

	/* allocate new colormap entry corpus body */
	tmp = pnew(current_pool, cmapentry_type, 0);
	if ((c = corpus_of(tmp)) == (struct corpus *) 0)
		    return 0;

	/* fill in colormap entry information */
	c->corpus.cmapentry.cmap = cmapref;
	c->corpus.cmapentry.index = pixel;
	c->corpus.cmapentry.ncolors = 1;
	c->corpus.cmapentry.colorlist = &(c->corpus.cmapentry.index);
	assign_ref(cmap->slots[pixel].pixel, c);

	/* incref the colormap */
	incref(cmapref);

	return 1;
}
#endif /*OWGX*/


void
initialize_cmap()
{
}
