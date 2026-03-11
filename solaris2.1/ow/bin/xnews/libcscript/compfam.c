#ident "@(#)compfam.c	1.7 92/02/14 LIBCSCRIPT SMI"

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

#include "cv_common.h"		/* includes shapes */
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <cscript/cs_context.h>
#include <palloc/memaccount.h>
#include <math.h>

#include <NeWS/PostScript.h>

extern Unsgn32 core_family;

static void
compfont_initialize_font()
{
}

extern REF glyph_concretefont();

static void
compfont_buildfont(pf, matrix, printermatch, wmode)
    register PSFONT pf;
    RMATRIX     matrix;
    int         printermatch;
    int         wmode;
{
    struct compfontfamily *compfamily;
    REF         retref;
    struct compfont *ret;
    int         nfonts,
                sz;

    compfamily = (struct compfontfamily *) (entity_addr(pf->family));
    nfonts = compfamily->numfonts;
    sz = sizeof(struct compfont) + sizeof(ret->fontarray[0]) * (nfonts - 1);
    retref = pnew(NO_POOL, cs_font_type, (Unsgn32) sz);
    ret = (struct compfont *) entity_addr(retref);

    xnewscopy((char *) ret->matrix, (char *) matrix, sizeof ret->matrix);
    ret->printermatched = printermatch;
    ret->wmode = wmode;
    ret->ftype = CompositeFont;
    switch (compfamily->fmaptype) {
    case 2:
	ret->encoding = CEightEight;
	break;
    case 3:
	ret->encoding = CEsc;
	break;
    case 4:
	ret->encoding = COneSeven;
	break;
    case 5:
	ret->encoding = CNineSeven;
	break;
    case 6:
	ret->encoding = CSubsVector;
	break;
    }
    ret->nfonts = nfonts;
    ret->fsize = sz;
    zero_ref(ret->comment.srcfont);
    ret->u.ops = cv_methods_for_font(ret);
    if (!is_ref_zero(pf->lasthit))
	decref(pf->lasthit);
    assign_ref(pf->lasthit, (ENTITY *) ret);
    ret->fam.compfamily = compfamily;
    memset((char *) ret->fontarray, 0, nfonts * sizeof(ret->fontarray[0]));
    /*
     * Add this new font to the family's hash table.
     */
    {
	register struct cachedfont **ht;
	register    hash;
	register struct cachedfont *retcached;

	retcached = (struct cachedfont *)
	    palloc(cs_font_pool, sizeof *retcached);
	MA_adjust(core_family, cs_fontfamily_type, sizeof *retcached);
	memset((char *) retcached, 0, sizeof *retcached);
	retcached->font = (FONT) ret;
	xnewscopy((char *) retcached->matrix, (char *) ret->matrix,
	       sizeof retcached->matrix);
	retcached->printermatched = ret->printermatched;
	retcached->wmode = wmode;
	hash = HASHFONT(retcached->matrix);
	ht = &compfamily->hash[((unsigned short)
				((hash >> 16) ^ hash)) % FONTHASHSIZE];
	retcached->next = *ht;
	*ht = retcached;
	retcached->hash = hash;

	/* Add this new font to the simple scale table */
	if (!wmode && ret->matrix[0][0] == ret->matrix[1][1]
		&& ret->matrix[0][1] == ret->matrix[1][0]
		&& ret->matrix[0][1] == 0
		&& ret->matrix[0][0] > 0
		&& irint(ret->matrix[0][0]) < FONTTABLESIZE)
	    for (hash = irint(ret->matrix[0][0]);
		    hash < FONTTABLESIZE &&
		    (compfamily->table[hash] == 0
		     || compfamily->table[hash]->matrix[0][0]
		     < retcached->matrix[0][0]);
		    hash++)
		compfamily->table[hash] = retcached;
    }


    /* Initialize the font. */

    fontfamily_initialize(compfamily, ret, compfamily->directory);
}

static void
compfont_buildchar()
{
}

static void
compfont_charpath()
{
}

static void
compfont_bbox()
{
}

struct fontfamily_opsvector compfont_ops = {
    compfont_initialize_font,
    glyph_concretefont,
    compfont_buildfont,
    compfont_buildchar,
    compfont_charpath,
    compfont_bbox
};
