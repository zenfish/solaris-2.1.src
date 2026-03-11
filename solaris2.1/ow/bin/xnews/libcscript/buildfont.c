#ident "@(#)buildfont.c	24.6 92/01/27 LIBCSCRIPT SMI"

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


/*
 * routines to build new fonts and new characters in them.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <graphics/shapes.h>
#include <cscript/cs_context.h>
#include <graphics/sh_clrlst.h>
#include <graphics/sh_glyph.h>
#include <palloc/memaccount.h>
#include <Core/misc.h>		/* misc accounting types */
#include "cv_common.h"

extern Unsgn32 core_family;

extern void ValidateFont();
extern void pst_compute_font_properties();

/*
 * cs_definefont -
 * Register a fontfamily and a family opsvector.
 * Return REF that references a struct psfont.
 */
REF
cs_definefont(name, nml, ops, udata)
    char       *name;
    struct fontfamily_opsvector *ops;
    char       *udata;
{
    REF         famref,
                fontref;
    register struct fontfamily *fam;
    register struct psfont *font;
    int		size;
    extern struct fontfamily_opsvector compfont_ops;

    if (nml < 0)
	nml = strlen(name);

    if (ops == &compfont_ops) {
	size = sizeof(struct compfontfamily);
    } else {
	size = sizeof(struct fontfamily);
    }
    famref = pnew(NO_POOL, cs_fontfamily_type, size + nml + 1);
    fam = (FONTFAMILY) (entity_addr(famref));

    fam->m.ops = ops;
    fam->directory = udata;
    fam->FamilyName = (char *) fam + size;
    xnewscopy(fam->FamilyName, name, nml);
    fam->FamilyName[nml] = 0;

    fontref = pnew(NO_POOL, psfont_type, 0);
    font = (PSFONT) (entity_addr(fontref));

    /*
     * Only set the non-zero fields because pnew() zero'ed the
     * structure. Don't incref family - transferring reference from
     * pnew().
     */
    font->family = famref;
    font->matrix[0][0] = 1;
    font->matrix[1][0] = 0;
    font->matrix[0][1] = 0;
    font->matrix[1][1] = 1;
    font->matrix[2][0] = 0;
    font->matrix[2][1] = 0;
    font->simplescale = 1;
    font->printermatch = 1;
    font->revision = -1;
    return fontref;
}
