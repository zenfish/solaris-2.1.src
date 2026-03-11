#ident "@(#)ps_cmapd.c	24.16 91/07/25 LIBNEWS SMI"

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
#ifdef DEBUG
#include <graphics/di/sh_WID.h>
#endif /*DEBUG*/

#define ix_Visual		0
#define ix_Installed	       	1
#define ix_Installable		2

/* This is not documented on purpose */
#define ix_ForceLoad    	3	/* Sunview bug workaround */

#ifdef DEBUG
#define ix_cthwcmap		4
#define ix_ctsharewid		5
#define ix_ctsharewidhwcmap	6
#endif /*DEBUG*/


static enum error_type
cmap_magic(ee, cmap, which, value)
    register struct execution_environment *ee;
    register COLORMAP cmap;
    register int which;
    register struct object *value;
{
    assert(cmap != NULL);
    assert(cmap->type == colormap_type);

    switch (which) {

    case GET_MAGIC(ix_Visual): {
        REF 	     vdp_ref;
        Visual_datap vdp;

        vdp_ref = pnew(NO_POOL, visual_type, 0);
        if (is_ref_zero(vdp_ref))
	    return VMerror_error_code;

	vdp = visual_of(vdp_ref);
	vdp->pVisual = cmap->pVisual;
        set_object_from_ref(value, vdp_ref);

        break;
    }

    case SET_MAGIC(ix_Visual):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Installed):
        set_boolean_object(value, IsMapInstalled(cmap->mid, cmap->pScreen));
        break;

    case SET_MAGIC(ix_Installed): 
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Installable): {
        set_boolean_object(value, cmap->pScreen->InstallColormap != cs_Noop);
        break;
    }

    case SET_MAGIC(ix_Installable): 
        return invalidaccess_error_code;

    /* 
    ** Sunview bug workaround
    **
    ** When starting up an xnews server on a screen which does not have
    ** the Sunview cursor focus (e.g. an alternate screen), Sunview does
    ** not install the colormap into the hardware of that screen.  This 
    ** problem specifically occurs when the screen is either not the first 
    ** of a multi-screen set or if the screen is an X11/NeWS screen being 
    ** started from within.  Thisis a real pain during normal system operation 
    ** and is a filed bug (1038783).  But it is absolutely crucial during 
    ** server startup and banner painting to have the proper colormap installed.
    ** Thus, this kludge.
    */
    case SET_MAGIC(ix_ForceLoad): {
	if (value->type != boolean_type)
            return typecheck_error_code;

	/* orphan colormaps do not have a ct */
	if (cs_cmap_ct(cmap)) 
	    Set_Ct(cs_cmap_ct(cmap), CT_FORCE_LOAD, value->value.boolean);
	else
	    clear_object(value);

        break;
    }

    case GET_MAGIC(ix_ForceLoad): {
	if (cs_cmap_ct(cmap)) 
            set_boolean_object(value, Get_Ct(cs_cmap_ct(cmap), CT_FORCE_LOAD));
	else
            set_boolean_object(value, 0);
        break;
    }

#ifdef DEBUG
    case SET_MAGIC(ix_cthwcmap):
	return invalidaccess_error_code;

    case GET_MAGIC(ix_cthwcmap): {
	CT	ct = cs_cmap_ct(cmap);

	/* orphan colormaps do not have a ct */
	if (!ct) {
	    clear_object(value);
	    break;
        }

        set_integer_object(value, Get_Ct(ct, CT_HW_CMAP));
	break;
    }

    case SET_MAGIC(ix_ctsharewid):
	return invalidaccess_error_code;

    case GET_MAGIC(ix_ctsharewid): {
	CT	ct = cs_cmap_ct(cmap);
        CT_LIST list;
	
	/* orphan colormaps do not have a ct */
	if (!ct) {
	    clear_object(value);
	    break;
        }

	/* REMINDDDJ: FIXME: Interface Busting... */
	list = ct->CT_share;
        if (!list || !list->list) {
	    clear_object(value);
	} else {
	    MPG	mpg;
	    mpg = Get_Raster(list->list->ras, RAS_MPG);
	    if (!mpg) {
	        clear_object(value);
	    } else {
        	set_integer_object(value, Get_Wid(mpg->wid, WID_VALUE));
	    }
	}

	break;
    }
#endif /*DEBUG*/

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_cmapdict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 10, (char *) NULL);

    magicdict_table[(int) colormap_type] = md;

    define_magic("Visual",    	md, cmap_magic, ix_Visual);    
    define_magic("Installed", 	md, cmap_magic, ix_Installed); 
    define_magic("Installable",	md, cmap_magic, ix_Installable); 

    /* Undocumented attribute */
    define_magic("ForceLoad",	md, cmap_magic, ix_ForceLoad);

#ifdef DEBUG
    /* MHC debugging attributes */
    define_magic("cthwcmap", 	md, cmap_magic, ix_cthwcmap);
    define_magic("ctsharewid", 	md, cmap_magic, ix_ctsharewid);
#endif /*DEBUG*/
}

