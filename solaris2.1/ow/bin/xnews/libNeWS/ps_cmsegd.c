#ident "@(#)ps_cmsegd.c	24.4 90/10/11 LIBNEWS SMI"


/*
 * Copyright (c) 1986-1990 by Sun Microsystems, Inc.
 */


#ifdef OBSOLETE
#include <server/server.h>
#include <portable/portable.h>
#include <NeWS/PostScript.h>


#define ix_Colormap	0
#define ix_Mask		1
#define ix_Slot		2


static enum error_type
cmapseg_magic(ee, cmapseg, which, value)
    register struct execution_environment *ee;
    register struct corpus *cmapseg;
    register int which;
    register struct object *value;
{
    declare_error(invalidaccess);
#ifdef notdef
    assert(cmapseg != NULL);
    assert(cmapseg->type == cmapentry_type);

    switch (which) {

    case GET_MAGIC(ix_Colormap):
        set_object_from_ref(value, cmapseg->corpus.cmapentry.cmap);
        object_incref(value);
        break;

    case SET_MAGIC(ix_Colormap):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Mask): {
        register long mask = 0;
        register int i;

        /* reverse-engineer the mask */
        for (i = 0; i < cmapseg->corpus.cmapentry.ncolors; i++) {
            mask |= (cmapseg->corpus.cmapentry.colorlist[i] -
                        cmapseg->corpus.cmapentry.index);
        }

        set_integer_object(value, mask);
	} break;

    case SET_MAGIC(ix_Mask):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Slot):
        set_integer_object(value, cmapseg->corpus.cmapentry.index);
        break;

    case SET_MAGIC(ix_Slot):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
#endif /*notdef*/
}


void
initialize_ps_cmapsegdict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 10, (char *) NULL, refdict);

    magicdict_table[(int) cmapentry_type] = md;

    define_magic("Colormap", md, cmapseg_magic, ix_Colormap); 
    define_magic("Mask",     md, cmapseg_magic, ix_Mask);     
    define_magic("Slot",     md, cmapseg_magic, ix_Slot);     
}
#endif /*OBSOLETE*/
