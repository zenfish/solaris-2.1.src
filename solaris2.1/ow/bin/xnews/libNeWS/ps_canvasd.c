#ident "@(#)ps_canvasd.c	24.46 92/03/25 LIBNEWS SMI"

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

#include <unistd.h>

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/visual.h>
#include <cscript/cs_canvas.h>
#include <cscript/cs_cmapst.h>
#include <nucleus/canvas.h>

#ifndef NEWS_ONLY
#include <X11/X.h>
#include <X11server/windowstr.h>
#include <X11server/dixstruct.h>
#endif

#ifdef DEBUG
#include <graphics/di/sh_WID.h>
#endif /*DEBUG*/

extern struct object all_events_keyword;
extern struct object matched_events_keyword;
extern struct object no_events_keyword;


#define ix_TopCanvas          0
#define ix_BottomCanvas       1
#define ix_CanvasAbove        2
#define ix_CanvasBelow        3
#define ix_TopChild           4
#define ix_Parent             5
#define ix_Transparent        6
#define ix_Mapped             7
#define ix_Retained           8
#define ix_SaveBehind         9
#define ix_Color              10
#define ix_Cursor             11
#define ix_EventsConsumed     12
#define ix_Interests          13
#define ix_VisibilityInterest 14
#define ix_Colormap           15
#define ix_Visual             16
#define ix_VisualList         17
#define ix_SharedFile         18
#define ix_RowBytes           19
#define ix_Grabbed            20
#define ix_GrabToken          21
#define ix_AntiAliased        22
#define ix_AntiAliasedScale   23
#define ix_OffscreenCache     24
#define ix_ExternalDB	      25
#define ix_PixelRatio         26
#ifdef NEWSPLATE
#define ix_RecordFile         27
#endif /* NEWSPLATE */

#ifdef DEBUG
#define ix_wid_expect	      28
#endif /*DEBUG*/
#define ix_Matrix             29
#define ix_XOwner             30

#ifdef SHARECANVAS
struct object SharedFile;
#endif
#ifdef NEWSPLATE
struct object RecordFile;
#endif /* NEWSPLATE */


static enum error_type
relcan_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;
    REF result;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
            clear_object(value);
            return no_error_code;
        }
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_TopCanvas):
        result = cs_topcanvas(cvref);
        goto make_result;

    case SET_MAGIC(ix_TopCanvas):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_BottomCanvas):
        result = cs_bottomcanvas(cvref);
        goto make_result;

    case SET_MAGIC(ix_BottomCanvas):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_CanvasAbove):
        result = cs_canvasabove(cvref);
        goto make_result;

    case SET_MAGIC(ix_CanvasAbove):
        if (cs_isglobalroot(cvref)) {
            return invalidaccess_error_code;
        } else if (value->type == null_type) {
            cs_insertcanvasabove(cvref, cs_topchild(cs_parent(cvref)),
                cs_xrelpos(cvref), cs_yrelpos(cvref));
        } else if (value->type != xn_canvas_type) {
            return typecheck_error_code;
        } else if (!equal_ref(cs_parent(getref(value)), cs_parent(cvref))) {
            return invalidaccess_error_code;
        } else {
            cs_insertcanvasabove(cvref, cs_prev(getref(value)),
                cs_xrelpos(cvref), cs_yrelpos(cvref));
        }
        CheckCrossings(lastEventTime);
        break;

    case GET_MAGIC(ix_CanvasBelow):
        result = cs_canvasbelow(cvref);
        goto make_result;

    case SET_MAGIC(ix_CanvasBelow):
        if (cs_isglobalroot(cvref)) {
            return invalidaccess_error_code;
        } else if (value->type == null_type) {
            cs_insertcanvasabove(cvref, NULLREF,
                cs_xrelpos(cvref), cs_yrelpos(cvref));
        } else if (value->type != xn_canvas_type) {
            return typecheck_error_code;
        } else if (!equal_ref(cs_parent(getref(value)), cs_parent(cvref))) {
            return invalidaccess_error_code;
        } else {
            cs_insertcanvasabove(cvref, getref(value),
                cs_xrelpos(cvref), cs_yrelpos(cvref));
        }
        CheckCrossings(lastEventTime);
        break;

    case GET_MAGIC(ix_TopChild):
        result = cs_topchild(cvref);
        goto make_result;

    case SET_MAGIC(ix_TopChild):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Parent):
        result = cs_parent(cvref);

make_result:

        if (!is_ref_zero(result)) {
            if (refcount_of(result) == softcount_of(result))
                result.soft = TRUE;
            set_object_from_ref(value, result);
            object_incref(value);
        } else {
            clear_object(value);
        }
        break;

    case SET_MAGIC(ix_Parent): {
        REF oldparent;

	if (cs_isroot(cvref) || cs_isglobalroot(cvref))
	    return invalidaccess_error_code;

	oldparent = cs_parent(cvref);

	if (value->type == xn_canvas_type) {
	    if (cs_specialsetparent(cvref, getref(value)) < 0)
	        return invalidaccess_error_code;
	} else if (value->type == null_type) {
	    return invalidaccess_error_code;
	} else {
	    return typecheck_error_code;
        }

	reparentCanvasMasks(cvref, oldparent);
        CheckCrossings(lastEventTime);
	} break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
tstcan_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;
    register int bool;
    register int result;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type && IS_SET_MAGIC(which))
	return invalidaccess_error_code;

    if (IS_SET_MAGIC(which) && (which != SET_MAGIC(ix_Matrix))) {
        if (value->type != boolean_type)
	    return typecheck_error_code;
        bool = value->value.boolean;
    } else {
        result = TRUE;
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_Transparent):
	if (cv->type == orphan_canvas_type || !cs_transparent(cvref))
	    result = FALSE;
	goto make_result;

    case SET_MAGIC(ix_Transparent):
	if (cs_isroot(cvref) || cs_isglobalroot(cvref))
	    return invalidaccess_error_code;

	if (bool) {
	    cs_make_transparent(cvref);
	} else {
	    cs_make_opaque(cvref);
	}

    case GET_MAGIC(ix_Mapped):
	if (cv->type == orphan_canvas_type || !cs_mapped(cvref))
	    result = FALSE;
	goto make_result;

    case SET_MAGIC(ix_Mapped):
	if (cs_isroot(cvref) || cs_isglobalroot(cvref))
	    return invalidaccess_error_code;

	if (bool) {
	    cs_map(cvref, 1);
	} else {
	    cs_unmap(cvref, 1);
	}

	CheckCrossings(lastEventTime);
        break;

    case GET_MAGIC(ix_Retained):
	if (cv->type == xn_canvas_type && !cs_retained(cvref))
	    result = FALSE;
	goto make_result;

    case SET_MAGIC(ix_Retained):
        /* BUG: canvas /Retained bool put is allowed on root or globalroot? */

	if (bool) {
	    cs_make_retained(cvref);
	} else {
	    cs_make_nonretained(cvref);
	}
	break;

    case GET_MAGIC(ix_SaveBehind):
	if (cs_isroot(cvref)
		|| cv->type == orphan_canvas_type
		|| !cs_saveback(cvref))
	    result = FALSE;
	goto make_result;

    case SET_MAGIC(ix_SaveBehind):
	if (cs_isroot(cvref) || cs_isglobalroot(cvref))
	    return invalidaccess_error_code;
	if (bool) {
	    cs_setsaveback(cvref, 1);
	} else {
	    cs_setsaveback(cvref, 0);
        }
	break;

    case GET_MAGIC(ix_Color):
	/* 
	** False if the canvas is black-and-white (i.e. the depth is 1);
        ** True if the canvas provides chromatic colors or shades of gray.
	*/
	if (cs_depth(cvref) == 1)
	    result = FALSE;

make_result:

        set_boolean_object(value, result);
        break;

    case SET_MAGIC(ix_Color):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Matrix):
      if (new_composite(current_pool, value,
			array_type, 6, (char *)NULL) == 0) {
	return VMerror_error_code;
      }

	if (write_matrix(ee, value, canvas_get_transform(cv)) == NULL) {
	  object_decref(value);
	  return ee->error_code;
	}

        break;

    case SET_MAGIC(ix_Matrix):
      {
	RMATRIX matrix;

	if (read_matrix(ee, value, matrix) == NULL)
	  return ee->error_code;

	xnewscopy((char*) canvas_get_transform(cv), (char*) matrix,
	       sizeof(RMATRIX));
	break;
      }
    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
cancur_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
            clear_object(value);
            return no_error_code;
        }
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_Cursor): {
	REF curs;

	curs = cs_getcanvascursor(cvref);

	if (!is_ref_zero(curs)) {
	    set_object_from_ref(value, curs);
	    object_incref(value);
	} else {
	    clear_object(value);
	}
        } break;

    case SET_MAGIC(ix_Cursor):
	if (value->type == cursor_type) {
	    cs_setcanvascursor(cvref, getref(value));
	} else if (value->type == null_type) {
	    cs_setcanvascursor(cvref, NULLREF);
	} else {
	    return typecheck_error_code;
	}
        break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
evtcon_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
            clear_object(value);
            return no_error_code;
        }
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_EventsConsumed):
        switch (xncv_eventsconsumed(cvref)) {
        case AllEvents:
            *value = all_events_keyword;
            break;
        case MatchedEvents:
            *value = matched_events_keyword;
            break;
        case NoEvents:
            *value = no_events_keyword;
            break;
        default:
            clear_object(value);
            break;
        }
        break;

    case SET_MAGIC(ix_EventsConsumed):
        if (value->type != name_type)
            return typecheck_error_code;

        if (equal_object(value, &all_events_keyword)) {
            xncv_seteventsconsumed(cvref, AllEvents);
        } else if (equal_object(value, &matched_events_keyword)) {
            xncv_seteventsconsumed(cvref, MatchedEvents);
        } else if (equal_object(value, &no_events_keyword)) {
            xncv_seteventsconsumed(cvref, NoEvents);
        } else {
            return rangecheck_error_code;
        }
        break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
canint_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
			return(return_interests((EvConsCell *)0, (EvConsCell *)0, value));
        }
    }

    switch (which) {

    case GET_MAGIC(ix_Interests):
        return(return_interests(cv->preInterest, cv->postInterest, value));
    case SET_MAGIC(ix_Interests):
        return invalidaccess_error_code;
    default:
        return unregistered_error_code;
    }
}


static enum error_type
visint_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
            /* BUG: canvas /VisibilityInterest get should return null for orphan */
            set_boolean_object(value, FALSE);
            return no_error_code;
        }
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_VisibilityInterest):
	set_boolean_object(value, cs_visinterest(cvref));
        break;

    case SET_MAGIC(ix_VisibilityInterest):
	if (value->type != boolean_type)
	    return typecheck_error_code;

	if (value->value.boolean) {
	    cs_setvisinterest(cvref);
	} else {
	    cs_clrvisinterest(cvref);
        }
        break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


/*
 * Return the input agent process (owner or creator of the window)
 * of an "X" window (window created through X or through newXcanvas operator).
 */
static enum error_type
xowner_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
	    clear_object(value);
            return no_error_code;
        }
    }

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_XOwner):
	if (xcs_x(cvref)) {
	    set_object_from_ref(value, xcs_client(cvref)->input_agent);
	    object_incref(value);
	} else {
	    clear_object(value);
	}
        break;

    case SET_MAGIC(ix_XOwner):
	return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


#define VISUALS_MATCH(vis1, vis2) \
    ((vis1)->class 		== (vis2)->class		&&    \
     (vis1)->redMask 		== (vis2)->redMask		&&    \
     (vis1)->greenMask 		== (vis2)->greenMask		&&    \
     (vis1)->blueMask 		== (vis2)->blueMask		&&    \
     (vis1)->offsetRed 		== (vis2)->offsetRed		&&    \
     (vis1)->offsetGreen	== (vis2)->offsetGreen		&&    \
     (vis1)->offsetBlue 	== (vis2)->offsetBlue		&&    \
     (vis1)->bitsPerRGBValue 	== (vis2)->bitsPerRGBValue	&&    \
     (vis1)->ColormapEntries 	== (vis2)->ColormapEntries	&&    \
     (vis1)->visDepth		== (vis2)->visDepth)


static enum error_type
canmap_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    register COLORMAP	  	cmap;
    REF 	  		cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    assign_ref(cvref, cv);

    switch (which) {

    case GET_MAGIC(ix_Colormap):

        /* global root canvas doesn't have a colormap */
	if (cs_isglobalroot(cvref))
	    return invalidaccess_error_code;

	if (!(cmap = cs_get_colormap(cvref)))
	    clear_object(value);	/* colormap is None */
	else {
	    set_typed_entity_object(value, cmap->type, cmap);
	    object_incref(value);
	}
        break;

    /* 
    ** IMPORTANT NOTE: IF THIS CODE IS EVER ACTIVATED, THE CASE OF 
    ** FREEING THE OLD COLORMAP MUST BE PROPERLY DEALT WITH.  THE
    ** CODE BELOW DOES NOT HANDLE THIS PROPERLY.
    */
    case SET_MAGIC(ix_Colormap):

        /* global root canvas doesn't have a colormap */
	if (cs_isglobalroot(cvref))
	    return invalidaccess_error_code;

	if (value->type != colormap_type && value->type != null_type)
            return typecheck_error_code;

        /* 
        ** REMINDDJ: Previously, setting the /Colormap of a rooted canvas to 
        ** null caused the colormap of the parent to be inherited.  We retain
	** these semantics for compatibility.  However, cases which don't
        ** make any sense, we just set the colormap field of the canvas to
        ** null.  Now that the rest of the code can handle this, it should
        ** not harm anything.  Also, if the parent colormap is null, that
        ** is okay too.
	**
        ** The cases where inheriting the parent colormap doesn't have any
	** meaning are for an orphan canvas and for the root canvas.
        */
	if (value->type == null_type) {

	    if (cv->type == orphan_canvas_type ||	
		(cv->type == xn_canvas_type && cs_isroot(cvref)))
		cmap = NULL;
	    else 
	        cmap = cs_getcolormap(cs_parent(cvref));

	} else {
	    cmap = cmap_ref(getref(value));
	}

	if (CMAP_IS_ZOMBIE(cmap)) {
	    return typecheck_error_code;
	}
	
        /* verify that the new colormap's visual is the same as the canvas visual */
	if (cmap && !VISUALS_MATCH(cmap->pVisual, cs_get_visual(cvref)))
	    return typecheck_error_code;

	if (!cv_set_colormap(cv, cmap))
	    return VMerror_error_code;

        break;

#ifdef DEBUG
    case SET_MAGIC(ix_wid_expect):
	return invalidaccess_error_code;

    case GET_MAGIC(ix_wid_expect): {
	MPG	mpg = NULL;

	if (cs_isglobalroot(cvref))
	    return invalidaccess_error_code;
	if (cv->type == xn_canvas_type)
	    mpg = Get_Raster(cv->screenpart, RAS_MPG);

	if (mpg && mpg->wid) {
            set_integer_object(value, Get_Wid(mpg->wid, WID_VALUE));
        } else {	    
	    clear_object(value);
	}
    
	break;
    }
#endif /*DEBUG*/

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
canvis_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF 	 cvref;
    REF 	 vdp_ref;
    Visual_datap vdp;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    assign_ref(cvref, cv);

    if (cv->type == orphan_canvas_type || cs_isglobalroot(cvref)) {
        if (IS_SET_MAGIC(which)) {
            return invalidaccess_error_code;
        } else {
            clear_object(value);
            return no_error_code;
        }
    }

    switch (which) {

    case GET_MAGIC(ix_Visual): {

        if (!cv->pVisual)
	    clear_object(value);
        else {

            vdp_ref = pnew(NO_POOL, visual_type, 0);
            if (is_ref_zero(vdp_ref)) {
	        return VMerror_error_code;
	    }

	    vdp = visual_of(vdp_ref);
	    vdp->pVisual = cv->pVisual;
            set_object_from_ref(value, vdp_ref);
        }

        return no_error_code;
    }

    case SET_MAGIC(ix_Visual):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_VisualList): {
	register VISUAL 	    pVisual;
	register VISUAL 	    *ppVisual;
        register struct object 	    *object;
        register int 		    i;
          	 struct corpus 	    *arr;
	         SCREENINFO 	    pScreen = cs_screeninfo(cvref);
		 enum error_type    status = no_error_code;

        /* this attribute is valid only for a root canvas */
	if (cvref.type != xn_canvas_type ||
            (RCANVAS)cv != rcv_ref(((RCANVAS)cv)->screeninfo->canvases)) 
            return invalidaccess_error_code;

        arr = new_composite(current_pool, value,
            array_type, pScreen->numVisuals, (char *) NULL);

        if (arr == NULL) {
	    status = VMerror_error_code;
	    goto Exit;
	}

	object = arr->corpus.array.objects;
        for (i = 0, pVisual = screen_first_visual(pScreen);
	     i < pScreen->numVisuals; 
	     i++, pVisual++, object++) {

		    vdp_ref = pnew(NO_POOL, visual_type, 0);
		    if (is_ref_zero(vdp_ref)) {
			object_decref(value);
		        status = VMerror_error_code;
		        goto Exit;
		    }

		    vdp = visual_of(vdp_ref);
		    vdp->pVisual = pVisual;
	            set_object_from_ref(object, vdp_ref);
	}

Exit:
        return status;
    } 

    case SET_MAGIC(ix_VisualList):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    /* NOTREACHED */
}


/*
 * REMINDJDN
 * What should happen if you try SHAREDCANVAS or WINDOWGRABBER
 * actions on the global root? What are the right error semantics?
 */


#ifdef SHARECANVAS


static enum error_type
shrcan_magic(ee, ocv, which, value)
    register struct execution_environment *ee;
    register OCANVAS ocv;
    register int which;
    register struct object *value;
{
    struct object o;
    register int len;
    char fn[200], absfn[512], *valuestring;
    register DICT *idict;
    register enum error_type err;
    register struct object *ivalue;
    int rowbytes;
    REF  cref;

    assert(ocv != NULL);
    assign_ref(cref, ocv);

    switch (which) {
    case GET_MAGIC(ix_SharedFile):
        if (ocv->type == orphan_canvas_type && 
	    (idict = instancedict_of((ENTITY *)ocv)) &&
            (ivalue = FindObjectInDict(SharedFile, idict))) {
	    valuestring = (char *)(corpus_of(*ivalue)->corpus.string.chars
                + ivalue->value.substring.start);
	    new_composite(current_pool, value, string_type,
	        ivalue->value.substring.length, valuestring); 
	} else {
	    new_composite(current_pool, value,
	        string_type, 0, (char *)NULL);
	}
	break;
    case SET_MAGIC(ix_SharedFile):
#ifndef NODEF
	if (ocv->type != orphan_canvas_type) {
	    return typecheck_error_code;
	}
    	if (!(canvas_get_retainedpart(ocv))) {
	    return typecheck_error_code;
     	}
    	if (!is_string_type(value->type)) {
            return typecheck_error_code;
    	}
	/* create the instance dict if it doesn't exist already */
    	if ((idict = instancedict_of((ENTITY *)ocv)) == 0) {
            idict = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 
	        INITIAL_GROWABLE_SIZE, (char *)NULL);
      	    set_instancedict((ENTITY *)ocv, idict);
            idict->max_size = INFINITE_DICT_SIZE;
    	}
	valuestring = (char *)(corpus_of(*value)->corpus.string.chars
            + value->value.substring.start);
	len = value->value.substring.length;
	if (len > 200) {
	    return rangecheck_error_code;
	}
        strncpy(fn, valuestring, len);
        fn[len] = 0;
        abspath(fn, absfn);
	/* file must be R/W */
        if ((access(absfn, R_OK|W_OK)) ==  -1) {
            return invalidfileaccess_error_code;
    	}
	/* define the key in instance dict */
	if ((err = define_object_in_dictionary(SharedFile, 
	        *value, idict, (ENTITY *)0)) != no_error_code) {
	    return err;
	}
	object_incref(value);
	if (len > 0) {
	    if (canvas_get_shared(ocv)) {
		/*
		 * here to remap, need to munmap the old pointer
		 * and mmaps the new pointer; in the event of
		 * of error, the canvas' raster will be restored
		 * to a normal raster.
		 */
	       	if (cs_sharefile_unmap(cref) != 0) {
		    cs_sharefile_restore(cref);
		    goto recover;
		}
	        if (cs_sharefile_map(absfn, cref, 1) != 0) {
		    cs_sharefile_restore(cref);
		    goto recover;
		}
	    } else {
		/*
		 * here to map a previously unmapped canvas, if
		 * error, the raster should still be intact, so
		 * just return with error code.
		 */
	        if (cs_sharefile_map(absfn, cref, 0) != 0)
		    goto recover;
	    }
	} else {
	    if (canvas_get_shared(ocv)) {
		/*
		 * here to unmap, if error return error code, else
		 * replace the mmaped raster with a normal raster.
		 */
	       	if (cs_sharefile_unmap(cref) != 0)
		    return invalidfileaccess_error_code;
		else
                    cs_sharefile_restore(cref);
	    }
	}
	break;

recover:
        new_composite(current_pool, value, string_type, 0, (char *)NULL); 
	if ((err = define_object_in_dictionary(SharedFile,
	        *value, idict, (ENTITY *)0)) != no_error_code) {
	    return err;
	}
	return invalidfileaccess_error_code;
#else
        return unimplemented_error_code;
#endif
    case GET_MAGIC(ix_RowBytes):
        rowbytes = cs_rowbytes_info(cref);
	set_integer_object(value, rowbytes);
	break;
    case SET_MAGIC(ix_RowBytes):
        return invalidaccess_error_code; /* Read only */
    default:
        return unregistered_error_code;
    }
    return no_error_code;
}


#endif SHARECANVAS


#ifdef WINDOWGRABBER


static enum error_type
wingrb_magic(ee, rcv, which, value)
    register struct execution_environment *ee;
    register RCANVAS rcv;
    register int which;
    register struct object *value;
{
    REF cref;

    assert(rcv != NULL);

    if(rcv->type == orphan_canvas_type) {
        switch (which) {
        case GET_MAGIC(ix_Grabbed):
            set_integer_object(value, 0);
            break;
        case SET_MAGIC(ix_Grabbed):
            if(value->type != boolean_type)
                return typecheck_error_code;
             break;
        case GET_MAGIC(ix_GrabToken):
            set_integer_object(value, 0);
            break;
        case SET_MAGIC(ix_GrabToken):
            return invalidaccess_error_code;
        default:
            return unregistered_error_code;
        }
        return no_error_code;
    }

    if (rcv->type != xn_canvas_type) {
        return unregistered_error_code;
    }

    assign_ref(cref, rcv);

    switch (which) {
    case GET_MAGIC(ix_Grabbed):
	set_boolean_object(value, cs_wingrab_grabtoken(cref));
        break;
    case SET_MAGIC(ix_Grabbed):
        if (value->type != boolean_type) {
            return typecheck_error_code;
        }
        if (value->value.boolean)
            (void) cs_wingrab_grab(cref, 1);
        else
            (void) cs_wingrab_ungrab(cref, 1);
        break;
    case GET_MAGIC(ix_GrabToken):
        set_integer_object(value, cs_wingrab_grabtoken(cref));
        break;
    case SET_MAGIC(ix_GrabToken):
        /* no setting permission, read-only */
        return invalidaccess_error_code;
    default:
        return unregistered_error_code;
    }
    return no_error_code;
}


#endif WINDOWGRABBER




/*
 * routine for setting anti-aliasing attributes
 */
aa_magic(ee, rcv, which, value)
    register struct execution_environment *ee;
    register RCANVAS rcv;
    register int which;
    register struct object *value;
{
    REF cref;

    assert(rcv != NULL);

    if(rcv->type == orphan_canvas_type) {
        switch (which) {
        case GET_MAGIC(ix_AntiAliasedScale):
            set_integer_object(value, 0);
            break;
        case GET_MAGIC(ix_AntiAliased):
            set_boolean_object(value, FALSE);
            break;
        case SET_MAGIC(ix_AntiAliased):
        case SET_MAGIC(ix_AntiAliasedScale):
            return invalidaccess_error_code;
        default:
            return unregistered_error_code;
        }
        return no_error_code;
    }

    if (rcv->type != xn_canvas_type) {
        return unregistered_error_code;
    }

    assign_ref(cref, rcv);

    switch (which) {
    case GET_MAGIC(ix_AntiAliased):
        if (cs_isglobalroot(cref))
            return invalidaccess_error_code;
        set_boolean_object(value, (cs_antialiased(cref, 0, 0) ? TRUE : FALSE));
        break;
    case SET_MAGIC(ix_AntiAliased):
        if (cs_isglobalroot(cref))
            return invalidaccess_error_code;
        if (value->type != boolean_type) {
            return typecheck_error_code;
        }
        (void) cs_antialiased(cref, 1, (value->value.boolean == TRUE ? 1 : 0));
        break;

    case GET_MAGIC(ix_AntiAliasedScale):
        if (cs_isglobalroot(cref))
            return invalidaccess_error_code;
        set_integer_object(value, cs_antialiasedscale(cref)); 
        break;
    case SET_MAGIC(ix_AntiAliasedScale):
        /* no setting permission, read-only */
        return invalidaccess_error_code;
    default:
        return unregistered_error_code;
    }
   return no_error_code;
}


/*
 * routine for setting offscreen cache attribute
 */
offsc_magic(ee, rcv, which, value)
    register struct execution_environment *ee;
    register RCANVAS rcv;
    register int which;
    register struct object *value;
{
    REF cref;

    assert(rcv != NULL);

    if(rcv->type == orphan_canvas_type) {
        switch (which) {
        case GET_MAGIC(ix_OffscreenCache):
            set_integer_object(value, 0);
            break;
        case SET_MAGIC(ix_OffscreenCache):
            return invalidaccess_error_code;
        default:
            return unregistered_error_code;
        }
        return no_error_code;
    }

    if (rcv->type != xn_canvas_type) {
        return unregistered_error_code;
    }

    assign_ref(cref, rcv);

    switch (which) {
    case GET_MAGIC(ix_OffscreenCache):
        set_integer_object(value, cs_offscreencache(cref, -1));
        break;
    case SET_MAGIC(ix_OffscreenCache):
        if (value->type != boolean_type) {
            return typecheck_error_code;
        }
        (void) cs_offscreencache(cref, value->value.boolean);
        break;
    default:
        return unregistered_error_code;
    }
   return no_error_code;
}


/*
 * routine for setting external double buffering attribute
 */
xtrnldb_magic(ee, rcv, which, value)
    register struct execution_environment *ee;
    register RCANVAS rcv;
    register int which;
    register struct object *value;
{
    REF cref;

    assert(rcv != NULL);

    if(rcv->type == orphan_canvas_type) {
        switch (which) {
        case GET_MAGIC(ix_ExternalDB):
            set_integer_object(value, 0);
            break;
        case SET_MAGIC(ix_ExternalDB):
            return invalidaccess_error_code;
        default:
            return unregistered_error_code;
        }
        return no_error_code;
    }

    if (rcv->type != xn_canvas_type) {
        return unregistered_error_code;
    }

    assign_ref(cref, rcv);

    switch (which) {
    case GET_MAGIC(ix_ExternalDB):
        set_integer_object(value, cs_externaldb(cref, -1));
        break;
    case SET_MAGIC(ix_ExternalDB):
        if (value->type != boolean_type) {
            return typecheck_error_code;
        }
        (void) cs_externaldb(cref, value->value.boolean);
        break;
    default:
        return unregistered_error_code;
    }
   return no_error_code;
}


/*
 * routine for setting canvas device specific paramters
 */
canparam_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    extern float type_pixelratio;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    switch (which) {
    case GET_MAGIC(ix_PixelRatio):
	set_real_object(value, type_pixelratio);
        break;
    case SET_MAGIC(ix_PixelRatio):
	/* REMIND - This should be an invalidaccess on rooted canvases. */
	/*
	 * REMIND - We ignore the cv for now until we have better font
	 * caching characteristics that take this value into account in
	 * choosing a "struct font".
	 */
	switch (value->type) {
	case integer_type:
	    type_SetPixelRatio((float) value->value.integer);
	    break;
	case real_type:
	    type_SetPixelRatio(value->value.real);
	    break;
	default:
            return typecheck_error_code;
	}
        break;
    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


#ifdef NEWSPLATE
/* 
 * recordfile_magic()
 *    /RecordFile: creates and attaches a recording raster to the canvas,
 * 	  	   and sets the filename.
 */
static enum error_type
recordfile_magic(ee, rcv, which, value)
    register struct execution_environment *ee;
    register RCANVAS rcv;
    register int which;
    register struct object *value;
{
    struct object ivalue;
    PSFILE    *recfile;
    REF		cref;
    REF         rfref;

    assert(rcv != NULL);
    assign_ref(cref, rcv);

    switch (which) {
    case GET_MAGIC(ix_RecordFile): /* RecordFile */
        if ((rcv)->type  == xn_canvas_type) { 
	    if (!(is_ref_zero(canvas_get_recordfile(rcv)))) {
		set_object_from_ref(value,canvas_get_recordfile(rcv));
		object_incref(value);
	    } else {
		/* should set value = FALSE, no recordfile set */
	      set_boolean_object(value, FALSE);
	    }
	} else {
	  set_boolean_object(value, FALSE);
	}
	break;
      case SET_MAGIC(ix_RecordFile): /* RecordFile */
	if (rcv->type != xn_canvas_type) {
	    return typecheck_error_code;
	}
	
	if (!is_file_type(value->type)) {
	    return typecheck_error_code;
	}
	
	/* 
	 * if an file is already set, it needs to be decref'd
	 * and closed, unless it is the same file as the new one.
	 */
	if (!(is_ref_zero(canvas_get_recordfile(rcv)))) {
	    set_object_from_ref(&ivalue,canvas_get_recordfile(rcv));
	    if (!(equal_ref(canvas_get_recordfile(rcv),getref(value)))) {
		close_file_object(&ivalue,FALSE);
	    }
	    object_decref(&ivalue);
	    /* even if it is the same file, it is incref'd below */
	}
	
	/* put the ref in the RCANVAS struct */
	rfref = getref(value);
	object_incref(value);
	canvas_set_recordfile(rcv,rfref);

	recfile = (PSFILE *)(corpus_of(*value)->corpus.file.outbuf);
	/*
	 * No need to check for (recfile == (PSFILE *)NULL) since
	 * this just turns off recording 
	 */

	/*
	 * set recorded bit in canvas, create a recording raster,
	 * put the psfile in to the RASTER and put the raster
	 * in the canvas->screeninfo. flushes the font chache.
	 */
	if (init_recordfile(recfile, cref) != 0) {
	    /* don't know how to handle error here */
	}
	break;

    default:
	return invalidaccess_error_code;
	break;
    }
    return no_error_code;
}
#endif	/* NEWSPLATE */

void
initialize_ps_canvasdict()
{
    register DICT *md;
    struct object o;

#define CANVAS_DICT_SIZE 33
#ifndef	NEWSPLATE
    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type,
					    CANVAS_DICT_SIZE, (char *)NULL);
#else
    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type,
					    CANVAS_DICT_SIZE+1, (char *)NULL);
#endif	/* NEWSPLATE */

    magicdict_table[(int) xn_canvas_type] = md;
    magicdict_table[(int) orphan_canvas_type] = md;
    define_magic("TopCanvas",          md, relcan_magic, ix_TopCanvas);         
    define_magic("BottomCanvas",       md, relcan_magic, ix_BottomCanvas);
    define_magic("CanvasAbove",        md, relcan_magic, ix_CanvasAbove);
    define_magic("CanvasBelow",        md, relcan_magic, ix_CanvasBelow);
    define_magic("TopChild",           md, relcan_magic, ix_TopChild);
    define_magic("Parent",             md, relcan_magic, ix_Parent);
    define_magic("Transparent",        md, tstcan_magic, ix_Transparent);
    define_magic("Mapped",             md, tstcan_magic, ix_Mapped);
    define_magic("Retained",           md, tstcan_magic, ix_Retained);
    define_magic("SaveBehind",         md, tstcan_magic, ix_SaveBehind);
    define_magic("Color",              md, tstcan_magic, ix_Color);
    define_magic("Matrix",             md, tstcan_magic, ix_Matrix);
    define_magic("Cursor",             md, cancur_magic, ix_Cursor);
    define_magic("EventsConsumed",     md, evtcon_magic, ix_EventsConsumed);
    define_magic("Interests",          md, canint_magic, ix_Interests);
    define_magic("VisibilityInterest", md, visint_magic, ix_VisibilityInterest);
    define_magic("Colormap",           md, canmap_magic, ix_Colormap);
    define_magic("Visual",             md, canvis_magic, ix_Visual);
    define_magic("VisualList",         md, canvis_magic, ix_VisualList);

#ifdef SHARECANVAS
    SharedFile = new_name_from_str("SharedFile");
    define_magic("SharedFile",         md, shrcan_magic, ix_SharedFile);
    define_magic("RowBytes",           md, shrcan_magic, ix_RowBytes);
#endif SHARECANVAS

#ifdef WINDOWGRABBER
    define_magic("Grabbed",            md, wingrb_magic, ix_Grabbed);
    define_magic("GrabToken",          md, wingrb_magic, ix_GrabToken);
#endif WINDOWGRABBER

      define_magic("AntiAliased",      md, aa_magic, ix_AntiAliased);
      define_magic("AntiAliasedScale", md, aa_magic, ix_AntiAliasedScale);
      define_magic("OffscreenCache",   md, offsc_magic, ix_OffscreenCache);
      define_magic("ExternalDB",       md, xtrnldb_magic, ix_ExternalDB);
      define_magic("PixelRatio",       md, canparam_magic, ix_PixelRatio);
#ifdef NEWSPLATE
    RecordFile = new_name_from_str("RecordFile");

    define_magic("RecordFile",         md, recordfile_magic, ix_RecordFile);
#endif /* NEWSPLATE */

#ifdef DEBUG
    define_magic("widexpect",          md, canmap_magic, ix_wid_expect);
#endif /*DEBUG*/
      define_magic("XOwner",           md, xowner_magic, ix_XOwner);
}

