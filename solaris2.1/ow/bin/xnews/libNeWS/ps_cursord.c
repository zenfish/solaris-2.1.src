#ident "@(#)ps_cursord.c	24.6 91/07/06 LIBNEWS SMI"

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

#include <NeWS/PostScript.h>

#define ix_CursorColor	0
#define ix_CursorFont	1
#define ix_CursorChar	2
#define ix_MaskColor	3
#define ix_MaskFont	4
#define ix_MaskChar	5


static enum error_type
cursor_magic(ee, curs, which, value)
    register struct execution_environment *ee;
    register CURSOR curs;
    register int which;
    register struct object *value;
{
    REF cursref;
    struct packedcolor cursorcolor;
    struct packedcolor maskcolor;
    unsigned short cursorchar;
    unsigned short maskchar;
    REF cursorfont;
    REF maskfont;

    assert(curs != NULL);
    assert(curs->type == cursor_type);

    assign_ref(cursref, curs);

    switch (which) {

    case GET_MAGIC(ix_CursorColor):
        cs_getcursorcolors(cursref, &cursorcolor, &maskcolor);

        /* Note: see comment in currentcolor_prim() about comparing colors */

        clear_object(value);
        set_typed_object(value, color_type);
        value->value.color.pcolor = cursorcolor;
        break;

    case SET_MAGIC(ix_CursorColor):
        if (value->type != color_type)
            return typecheck_error_code;

        cs_getcursorcolors(cursref, &cursorcolor, &maskcolor);
        assert(value->value.color.pcolor.type == 0);
        cursorcolor = value->value.color.pcolor;
        cs_recolorcursor(cursref, &cursorcolor, &maskcolor);
        break;

    case GET_MAGIC(ix_CursorFont):
        cs_getcursorinfo(cursref, &cursorfont, &cursorchar,
            &maskfont, &maskchar);
        set_object_from_ref(value, cursorfont);
        object_incref(value);
        break;

    case SET_MAGIC(ix_CursorFont):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_CursorChar):
        cs_getcursorinfo(cursref, &cursorfont, &cursorchar,
            &maskfont, &maskchar);
        set_integer_object(value, cursorchar);
        break;

    case SET_MAGIC(ix_CursorChar):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_MaskColor):
        cs_getcursorcolors(cursref, &cursorcolor, &maskcolor);

        /* Note: see comment in currentcolor_prim() about comparing colors */

        clear_object(value);
        set_typed_object(value, color_type);
        value->value.color.pcolor = maskcolor;
        break;

    case SET_MAGIC(ix_MaskColor):
        if (value->type != color_type)
            return typecheck_error_code;

        cs_getcursorcolors(cursref, &cursorcolor, &maskcolor);
        assert(value->value.color.pcolor.type == 0);
        maskcolor = value->value.color.pcolor;
        cs_recolorcursor(cursref, &cursorcolor, &maskcolor);
        break;

    case GET_MAGIC(ix_MaskFont):
        cs_getcursorinfo(cursref, &cursorfont, &cursorchar,
            &maskfont, &maskchar);
        set_object_from_ref(value, maskfont);
        object_incref(value);
        break;

    case SET_MAGIC(ix_MaskFont):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_MaskChar):
        cs_getcursorinfo(cursref, &cursorfont, &cursorchar,
            &maskfont, &maskchar);
        set_integer_object(value, maskchar);
        break;

    case SET_MAGIC(ix_MaskChar):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_cursordict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 10, (char *)NULL);

    magicdict_table[(int) cursor_type] = md;

    define_magic("CursorColor", md, cursor_magic, ix_CursorColor); 
    define_magic("CursorFont",  md, cursor_magic, ix_CursorFont);  
    define_magic("CursorChar",  md, cursor_magic, ix_CursorChar);  

    define_magic("MaskColor",   md, cursor_magic, ix_MaskColor);   
    define_magic("MaskFont",    md, cursor_magic, ix_MaskFont);    
    define_magic("MaskChar",    md, cursor_magic, ix_MaskChar);    
}
