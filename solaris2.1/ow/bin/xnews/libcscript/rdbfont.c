#ident "@(#)rdbfont.c	24.5 91/08/14 LIBCSCRIPT SMI"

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
 *	Read PostScript binary font
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <sys/stat.h>
#include "cv_common.h"
#include <cscript/cs_font.h>

#include <palloc/memaccount.h>

extern unsigned	core_family;
void floatfr_array();

struct sh_glyph EmptyGlyph = { RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_32 };

/*
 * Unpack a binary font: take data read in and set up font
 * structure information appropriately.
 *
 * This really means where there are pointers in the font structure add
 * the new location in memory to the offsets that have been stored in
 * the binary font file.
 */

FONT
unpackbfont(f)
    register FONT f;
{
    register    i = 0;
    register    j = 0;
    register struct wglyph *g;
    int		nstring;
    int		saveprops;
    char	*stringprops;
    char	*str;
    int		len;

    if (f->fam.name)
	f->fam.name = f->fam.name + (int) f;
    if (f->properties) {
	saveprops = (int)f->properties + (int) f;
	f->properties = (XFONT_PROP *) saveprops;
        while(f->properties[i].name != 0)
            ++i;
 
        /* count of stringed props */
        if (nstring = f->properties[i].value) {
 
            /* account for null property at ends */
            i++, nstring++;
            stringprops = (char *)((i + nstring)*sizeof(XFONT_PROP) +
                                  saveprops);

	    /* Last property contains offset for start of actual strings. */
	    str = (char *)(f->properties[i + nstring - 1].value + (int) f);

	    /* run through string properties and atom'ize */
            while (f->properties[i].name != 0L) {
		len = strlen(str);
                f->properties[i - 1].name = MakeAtom(str, len, 1);
                str += len + 1;
                if (stringprops[j]) {
		    len = strlen(str);
                    f->properties[i - 1].value = MakeAtom(str, len, 1);
                    str += len + 1;
                } else
                    f->properties[i - 1].value = f->properties[i].value;
                i++, j++;
            }
	    f->properties[i - 1].name = 0;
	    f->properties[i - 1].value = 0;
        }
    }

    /*
     * We don't care about this string, so unconditionally
     * set it to null.  This is necessary since the field 
     * is a union with a REF to a font.  If the REF is never
     * set, it will test true anyway if this part of the 
     * union points to the ownership string.
     * If we ever write fonts out, this may be a problem,
     * since we'll want to write out ownership information.
     */
    f->comment.owner = NULL;
    for (i = 0, g = f->glyphs; i < (int)f->nglyphs; i++, g++)
	if (g->glyph)
	    *(int *) &g->glyph += (int) f;
    for (i = 0, g = f->glyphs; i < (int)f->nglyphs; i++, g++)
	if (g->glyph == 0)
	    if (f->defaultchar > 0 && f->defaultchar < f->nglyphs
		    && f->glyphs[f->defaultchar].glyph)
		*g = f->glyphs[f->defaultchar];
	    else
		g->glyph = &EmptyGlyph;
    return f;
}

/*
 * cv_readbfont -
 * Returns REF that references a struct font.
 */
REF
cv_readbfont(name, prepad)
    char       *name;
{
    register    fd = open(name, 0);
    struct stat st;
    register FONT f;
    REF  fref;
    register int i, size;
    register char *s;

    if (fd < 0)
	return(NULLREF);
    if (fstat(fd, &st) < 0) {
	if (close(fd) < 0)
	    perror("close: cv_readbfont");
	return(NULLREF);
    }
    fref = pnew(NO_POOL, cs_font_type, (Uns32) (st.st_size + prepad));
    f = (FONT) entity_addr(fref);

    size = (int) st.st_size;
    s = (char *) (((int) f) + prepad);
    while (size > 0 && (i = read(fd, s, size)) > 0) {
	size -= i;
	s += i;
    }
    if (i < 0)
	perror("read: cv_readbfont");

    if (close(fd) < 0)
	perror("close: cv_readbfont");
    if (f->u.magic != FONT_MAGIC) {
	pfree((char *)f);
	MA_destroy(core_family, cs_font_type, st.st_size + prepad);
	return(NULLREF);
    }

    /*
     * The font matrix read in from a file is in fract format;
     * It is stored internally as a float matrix.
     * REMIND: This depends on sizeof(float) == sizeof(fract).
     */
    floatfr_array(f->matrix, sizeof(f->matrix)/sizeof(float));

    /*
     * Re-initialize the entity fields since we overwrote them
     * reading in the file.  If the file was invalid, the test
     * above caught that.
     */
    init_entity(fref);
    f = unpackbfont((FONT)(((int) f) + prepad));
    f->fsize = (Uns32) (st.st_size + prepad);
    return(fref);
}

void
floatfr_array(frmat, len)
    register fract *frmat;
    register int len;
{
    register float *flmat = (float *) frmat;
    register int i;

    for (i=0; i<len; i++, flmat++, frmat++)
	*flmat = (floatfr(*frmat));
}
