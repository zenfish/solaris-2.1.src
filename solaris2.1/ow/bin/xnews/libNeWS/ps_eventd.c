#ident "@(#)ps_eventd.c	24.14 91/07/06 LIBNEWS SMI"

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
#include <NeWS/input.h>


#define ix_Action	0
#define ix_Canvas	1
#define ix_ClientData	2
#define ix_Coordinates	3
#define ix_Exclusivity	4
#define ix_Interest	5
#define ix_IsInterest	6
#define ix_IsPreChild	7
#define ix_IsQueued	8
#define ix_KeyState	9
#define ix_Name		10
#define ix_Priority	11
#define ix_Process	12
#define ix_Serial	13
#define ix_Synchronous	14
#define ix_Synthetic	15
#define ix_TimeStamp	16
#define ix_XLocation	18
#define ix_YLocation	19


extern unsigned int match_type();


int disableSynthetic = 0;


#define MAXFRACT	32767
#define MAXNEGFRACT	-32768

static enum error_type
event_magic(ee, evt, which, value)
    register struct execution_environment *ee;
    register struct corpus *evt;
    register int which;
    register struct object *value;
{
    register enum error_type err;

    assert(evt != NULL);
    assert(evt->type == event_type);

    switch (which) {

    case GET_MAGIC(ix_Action):
        *value = evt->corpus.event.action;
        object_incref(value);
        break;

    case SET_MAGIC(ix_Action):
        if (evt->corpus.event.is_interest) {
            removeInterestBackptr(evt, &evt->corpus.event.action);
        }

        object_decref(&evt->corpus.event.action);
        evt->corpus.event.action = *value;
        object_incref(&evt->corpus.event.action);

        if (evt->corpus.event.is_interest) {
            evt->corpus.event.action_match = match_type(&evt->corpus.event.action);
            setEventMatchMask(evt, FALSE, TRUE);
            addInterestBackptr(evt, &evt->corpus.event.action);
            add_invalid_canvas(&evt->corpus.event.canvas, FALSE);
            refreshWinTree();
        }
        break;

    case GET_MAGIC(ix_Canvas):
        *value = evt->corpus.event.canvas;
        object_incref(value);
        break;

    case SET_MAGIC(ix_Canvas):
        if (value->type != xn_canvas_type
                && value->type != dictionary_type
                    && !is_array_type(value->type)
                        && value->type != null_type)
            return typecheck_error_code;

        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;

        object_decref(&evt->corpus.event.canvas);
        evt->corpus.event.canvas = *value;
        object_incref(&evt->corpus.event.canvas);
        break;

    case GET_MAGIC(ix_ClientData):
        *value = evt->corpus.event.client_data;
        object_incref(value);
        break;

    case SET_MAGIC(ix_ClientData):
        object_decref(&evt->corpus.event.client_data);
        evt->corpus.event.client_data = *value;
        object_incref(&evt->corpus.event.client_data);
        break;

    case GET_MAGIC(ix_Coordinates): {
        int screen_x;
        int screen_y;
        int canvas_x;
        int canvas_y;
        float x;
        float y;
        register struct corpus *arr;
	REF cur_canvas;

	cur_canvas = cs_currentcanvas(ee->gontext);
        if (cur_canvas.type == orphan_canvas_type ||
		equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
            canvas_x = evt->corpus.event.loc_x;
            canvas_y = evt->corpus.event.loc_y;
        } else {
            screen_x = evt->corpus.event.loc_x;
            screen_y = evt->corpus.event.loc_y;
            cs_screentocanvas(cur_canvas,
		screen_x, screen_y,
		&canvas_x, &canvas_y);
        }

        cs_flitransform(ee->gontext,
		(float) canvas_x, (float) canvas_y, &x, &y);

        arr = new_composite(current_pool, value,
            array_type, 2, (char *) 0);

        /* BUG FIXED: event /Coordinates get did not check for VMerror */

        if (arr == NULL)
            return VMerror_error_code;

        set_real_object(&arr->corpus.array.objects[0], x);
        set_real_object(&arr->corpus.array.objects[1], y);
        } break;

    case SET_MAGIC(ix_Coordinates): {
        float canvas_x;
        float canvas_y;
        int screen_x;
        int screen_y;
        register struct corpus *arr;
        register struct object *src;
	float xval, yval;
	REF cur_canvas;

        if (!is_array_type(value->type))
            return typecheck_error_code;

        if (value->value.subarray.length != 2)
            return typecheck_error_code;

        arr = corpus_of(*value);
        src = arr->corpus.array.objects + value->value.subarray.start;

	if ((src[0].type != real_type && src[0].type != integer_type) ||
	    (src[1].type != real_type && src[1].type != integer_type)) {
	  return(typecheck_error_code);
	}

	if (src[0].type == integer_type)
	  xval = src[0].value.integer;
	else
	  xval = src[0].value.real;

	if (src[1].type == integer_type)
	  yval = src[1].value.integer;
	else
	  yval = src[1].value.real;

        cs_fltransform(ee->gontext, xval, yval, &canvas_x, &canvas_y);

	cur_canvas = cs_currentcanvas(ee->gontext);
	if (cur_canvas.type != orphan_canvas_type
		&& !equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
	    cs_canvastoscreen(cur_canvas,
		canvas_x, canvas_y, &screen_x, &screen_y);
	} else {
	    screen_x = canvas_x;
	    screen_y = canvas_y;
	}

        evt->corpus.event.loc_x = screen_x;
        evt->corpus.event.loc_y = screen_y;
        } break;

    case GET_MAGIC(ix_Exclusivity):
        set_boolean_object(value, evt->corpus.event.is_exclusive);
        break;

    case SET_MAGIC(ix_Exclusivity):
        if (value->type != boolean_type)
            return typecheck_error_code;

        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;

        evt->corpus.event.is_exclusive = value->value.boolean;
        break;

    case GET_MAGIC(ix_Interest):
        if (evt->corpus.event.inter.type == event_type) {
            set_object_from_ref(value, evt->corpus.event.inter);
            object_incref(value);
        } else {
            clear_object(value);
        }
        break;

    case SET_MAGIC(ix_Interest):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_IsInterest):
        set_boolean_object(value, evt->corpus.event.is_interest);
        break;

    case SET_MAGIC(ix_IsInterest):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_IsPreChild):
        set_boolean_object(value, evt->corpus.event.pre_child);
        break;

    case SET_MAGIC(ix_IsPreChild):
        if (value->type != boolean_type)
            return typecheck_error_code;

        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;

        evt->corpus.event.pre_child = value->value.boolean;
        break;

    case GET_MAGIC(ix_IsQueued):
        set_boolean_object(value, evt->corpus.event.is_queued);
        break;

    case SET_MAGIC(ix_IsQueued):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_KeyState):
        if (is_array_type(evt->corpus.event.kstate.type)) {
            set_object_from_ref(value, evt->corpus.event.kstate);
            value->value.subarray.length =
                corpus_of(evt->corpus.event.kstate)->corpus.array.size;
            object_incref(value);
        } else {
            if (new_composite(current_pool, value,
                    array_type, 0, (char *) NULL) == NULL)
                return VMerror_error_code;
        }
        break;

    case SET_MAGIC(ix_KeyState):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Name):
        *value = evt->corpus.event.name;
        object_incref(value);
        break;

    case SET_MAGIC(ix_Name):
        if (evt->corpus.event.is_interest) {
            removeInterestBackptr(evt, &evt->corpus.event.name);
        }

        object_decref(&evt->corpus.event.name);
        evt->corpus.event.name = *value;
        object_incref(&evt->corpus.event.name);

        if (evt->corpus.event.is_interest) {
            evt->corpus.event.name_match = match_type(&evt->corpus.event.name);
            setEventMatchMask(evt, TRUE, FALSE);
            addInterestBackptr(evt, &evt->corpus.event.name);
            add_invalid_canvas(&evt->corpus.event.canvas, FALSE);
            refreshWinTree();
        }
        break;

    case GET_MAGIC(ix_Priority):
        set_real_object(value, floatfr(evt->corpus.event.priority));
        break;

    case SET_MAGIC(ix_Priority):
	if (value->type != integer_type && value->type != real_type) {
	  return typecheck_error_code;
	}

        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;

        evt->corpus.event.priority = 
	  (value->type == integer_type ? 
	   fracti(value->value.integer) : 
	   fractf(value->value.real));

        break;
    case GET_MAGIC(ix_Process):
        if (is_ref_zero(evt->corpus.event.process)) {
            clear_object(value);
        } else {
            set_object_from_ref(value, evt->corpus.event.process);
            if (softcount_of(*value) == refcount_of(*value))
                value->soft = TRUE;
            object_incref(value);
        }
        break;

    case SET_MAGIC(ix_Process):
        if (value->type != process_type
                && value->type != null_type)
            return typecheck_error_code;

        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;

        decref(evt->corpus.event.process);
        evt->corpus.event.process = getref(value);
        incref(evt->corpus.event.process);
        break;

    case GET_MAGIC(ix_Serial):
        set_integer_object(value, evt->corpus.event.serial);
        break;

    case SET_MAGIC(ix_Serial):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Synchronous):
        set_boolean_object(value, evt->corpus.event.sync);
        break;

    case SET_MAGIC(ix_Synchronous):
        if (value->type != boolean_type)
            return typecheck_error_code;

        evt->corpus.event.sync = value->value.boolean;
        break;

    case GET_MAGIC(ix_Synthetic): {
        register int synthetic;
        synthetic = disableSynthetic ? FALSE : evt->corpus.event.synthetic;
        set_boolean_object(value, synthetic);
        } break;

    case SET_MAGIC(ix_Synthetic):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_TimeStamp): {
	struct object newobj;
	err = TimeStampToTimeObj(&newobj, &evt->corpus.event.time);
	if (err != no_error_code)
	    return err;
	*value = newobj;
        } break;

    case SET_MAGIC(ix_TimeStamp):
        if (evt->corpus.event.is_interest)
            return invalidaccess_error_code;
	
	err = ValidateTimeObj(value, TRUE);
	if (err != no_error_code)
	    return err;

        evt->corpus.event.time = TimeObjToTimeStamp(value);
        break;


    case GET_MAGIC(ix_XLocation): {
        int screen_x;
        int screen_y;
        int canvas_x;
        int canvas_y;
        float xval, yval;
	REF cur_canvas;

	cur_canvas = cs_currentcanvas(ee->gontext);
        if (cur_canvas.type == orphan_canvas_type ||
		equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
            canvas_x = evt->corpus.event.loc_x;
            canvas_y = evt->corpus.event.loc_y;
        } else {
            screen_x = evt->corpus.event.loc_x;
            screen_y = evt->corpus.event.loc_y;
            cs_screentocanvas(cur_canvas,
		screen_x, screen_y,
		&canvas_x, &canvas_y);
        }

        cs_flitransform(ee->gontext,
		(float) canvas_x, (float) canvas_y, &xval, &yval);

        set_real_object(value, xval);
        } break;

    case SET_MAGIC(ix_XLocation): {
        float x,y;
	float canvas_x, canvas_y;
        int screen_x;
        int screen_y;
	REF cur_canvas;

	if (value->type != real_type && value->type != integer_type) 
	  return typecheck_error_code;

	x = value->type == integer_type ? 
	  value->value.integer :
	    value->value.real;
        y = 1.0;

        cs_fltransform(ee->gontext, x, y, &canvas_x, &canvas_y);

	cur_canvas = cs_currentcanvas(ee->gontext);
	if (cur_canvas.type != orphan_canvas_type
		&& !equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
	    cs_canvastoscreen(cur_canvas,
		canvas_x, canvas_y, &screen_x, &screen_y);
	} else {
	    screen_x = canvas_x;
	}

        evt->corpus.event.loc_x = screen_x;
        } break;

    case GET_MAGIC(ix_YLocation): {
        int screen_x;
        int screen_y;
        int canvas_x;
        int canvas_y;
        float xval, yval;
	REF cur_canvas;

	cur_canvas = cs_currentcanvas(ee->gontext);
        if (cur_canvas.type == orphan_canvas_type ||
		equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
            canvas_x = evt->corpus.event.loc_x;
            canvas_y = evt->corpus.event.loc_y;
        } else {
            screen_x = evt->corpus.event.loc_x;
            screen_y = evt->corpus.event.loc_y;
            cs_screentocanvas(cur_canvas,
		screen_x, screen_y,
		&canvas_x, &canvas_y);
        }

        cs_flitransform(ee->gontext,
		(float) canvas_x, (float) canvas_y, &xval, &yval);

        set_real_object(value, yval);
        } break;
    case SET_MAGIC(ix_YLocation): {
        float x,y;
	float canvas_x, canvas_y;
        int screen_x;
        int screen_y;
	REF cur_canvas;

	if (value->type != real_type && value->type != integer_type) 
	  return typecheck_error_code;

        x = 1.0;
	y = value->type == integer_type ? 
	  value->value.integer :
	    value->value.real;

        cs_fltransform(ee->gontext, x, y, &canvas_x, &canvas_y);

	cur_canvas = cs_currentcanvas(ee->gontext);
	if (cur_canvas.type != orphan_canvas_type
		&& !equal_ref(cur_canvas, GlobalRoot->opaqueparent)) {
	    cs_canvastoscreen(cur_canvas,
		canvas_x, canvas_y, &screen_x, &screen_y);
	} else {
	    screen_x = canvas_x;
	}

        evt->corpus.event.loc_y = screen_y;
        } break;

    default:
        return unregistered_error_code;
    }

    if (IS_SET_MAGIC(which))
        evt->corpus.event.synthetic = TRUE;

    return no_error_code;
}


void
initialize_ps_eventdict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 30, (char *)NULL);

    magicdict_table[(int) event_type] = md;

    /* Below, I means you can't set it when it's an
     * interest, N means you can't set it ever.
     */

    define_magic("Action",      md, event_magic, ix_Action);      
    define_magic("Canvas",      md, event_magic, ix_Canvas);      
    define_magic("ClientData",  md, event_magic, ix_ClientData);  
    define_magic("Coordinates", md, event_magic, ix_Coordinates); 
    define_magic("Exclusivity", md, event_magic, ix_Exclusivity); 
    define_magic("Interest",    md, event_magic, ix_Interest);    
    define_magic("IsInterest",  md, event_magic, ix_IsInterest);  
    define_magic("IsPreChild",  md, event_magic, ix_IsPreChild);  
    define_magic("IsQueued",    md, event_magic, ix_IsQueued);    
    define_magic("KeyState",    md, event_magic, ix_KeyState);    
    define_magic("Name",        md, event_magic, ix_Name);        
    define_magic("Priority",    md, event_magic, ix_Priority);    
    define_magic("Process",     md, event_magic, ix_Process);     
    define_magic("Serial",      md, event_magic, ix_Serial);      
    define_magic("Synchronous", md, event_magic, ix_Synchronous); 
    define_magic("Synthetic",   md, event_magic, ix_Synthetic);   
    define_magic("TimeStamp",   md, event_magic, ix_TimeStamp);   
    define_magic("XLocation",   md, event_magic, ix_XLocation);   
    define_magic("YLocation",   md, event_magic, ix_YLocation);   
}
