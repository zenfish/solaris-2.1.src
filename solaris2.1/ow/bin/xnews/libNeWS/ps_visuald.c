#ident "@(#)ps_visuald.c	24.8 91/07/06 LIBNEWS SMI"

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
#include <NeWS/visual.h>
#include <X11/X.h>

#define ix_Class		0
#define ix_RedMask		1
#define ix_GreenMask		2
#define ix_BlueMask		3
#define ix_BitsPerRGB		4
#define ix_MapEntries		5
#define ix_Depth		6
#define ix_XID			7

static struct object    staticgray_keyword,
			grayscale_keyword,
			staticcolor_keyword,
			pseudocolor_keyword,
			truecolor_keyword,
			directcolor_keyword;


/* ARGSUSED*/
static enum error_type
visual_magic(ee, vdp, which, value)
    register struct execution_environment *ee;
    register Visual_datap vdp;
    register int which;
    register struct object *value;
{
    VISUAL	pVisual;

    assert(vdp != NULL);
    assert(vdp->type == visual_type);

    pVisual = vdp->pVisual;
    assert(pVisual != NULL);
	
    switch (which) {

    case GET_MAGIC(ix_Class): 
        switch (visual_get_class(pVisual)) {
        case StaticGray: 
            *value = staticgray_keyword;
            break;
        case GrayScale: 
	    *value = grayscale_keyword;
            break;
        case StaticColor: 
	    *value = staticcolor_keyword;
            break;
        case PseudoColor: 
	    *value = pseudocolor_keyword;
            break;
        case TrueColor: 
	    *value = truecolor_keyword;
            break;
        case DirectColor: 
	    *value = directcolor_keyword;
            break;
        }
        break;
        
    case SET_MAGIC(ix_Class):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_RedMask):
        set_integer_object(value, visual_get_redMask(pVisual));
	break;

    case SET_MAGIC(ix_RedMask):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_GreenMask):
        set_integer_object(value, visual_get_greenMask(pVisual));
	break;

    case SET_MAGIC(ix_GreenMask):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_BlueMask):
        set_integer_object(value, visual_get_blueMask(pVisual));
	break;

    case SET_MAGIC(ix_BlueMask):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_BitsPerRGB):
	set_integer_object(value, visual_get_bitsPerRGBValue(pVisual));
        break;

    case SET_MAGIC(ix_BitsPerRGB):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_MapEntries):
	set_integer_object(value, visual_get_ColormapEntries(pVisual));
        break;

    case SET_MAGIC(ix_MapEntries):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Depth):
	set_integer_object(value, visual_get_visDepth(pVisual));
        break;

    case SET_MAGIC(ix_Depth):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_XID):
	set_integer_object(value, visual_get_vid(pVisual));
        break;

    case SET_MAGIC(ix_XID):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_visualdict()
{
    register DICT *md;
    struct object o;

    /* define keywords used by interface */
    staticgray_keyword  = new_name_from_str("StaticGray");
    grayscale_keyword   = new_name_from_str("GrayScale");
    staticcolor_keyword = new_name_from_str("StaticColor");
    pseudocolor_keyword = new_name_from_str("PseudoColor");
    truecolor_keyword   = new_name_from_str("TrueColor");
    directcolor_keyword = new_name_from_str("DirectColor");

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 10, (char *)NULL);

    magicdict_table[(int) visual_type] = md;

    /* define external visual attributes */
    define_magic("Class",	md, visual_magic, ix_Class);
    define_magic("RedMask",	md, visual_magic, ix_RedMask);
    define_magic("GreenMask",	md, visual_magic, ix_GreenMask);
    define_magic("BlueMask",	md, visual_magic, ix_BlueMask);
    define_magic("BitsPerRGB",	md, visual_magic, ix_BitsPerRGB);
    define_magic("MapEntries",	md, visual_magic, ix_MapEntries);
    define_magic("Depth",	md, visual_magic, ix_Depth);
    define_magic("XID",		md, visual_magic, ix_XID);
}
