#ident "@(#)ps_envd.c	24.18 91/12/09 LIBNEWS SMI"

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
#include <NeWS/environ.h>

#include <nucleus/keyboard.h>

#define ix_BellDuration		0
#define ix_BellPercent		1
#define ix_BellPitch		2
#define ix_AutoRepeat		3
#define ix_KeyClickPercent	4
#define ix_KeyRepeatThresh	5
#define ix_KeyRepeatTime	6
#define ix_Leds			7
#define ix_AccelDenominator	8
#define ix_AccelNumerator	9
#define ix_MotionCompression	10
#define ix_Threshold		11
#define ix_KeySymMap		12
#define ix_MinKeyCode		13
#define ix_MaxKeyCode		14
#define ix_ModifierKeyMap	15
#define ix_LedMap		16
#define ix_LedCount		17
#define ix_RepeatKeyMap		18

int collapsePtrMotion;		/* true if pointer motion compression is on */

extern void osi_devicecontrol();
extern enum error_type set_keysymmap_array();
extern enum error_type set_modifiermap_array();
extern enum error_type set_ledmap_array();
extern enum error_type set_repeatkeymap_array();


static enum error_type
env_magic(ee, env, which, value)
    register struct execution_environment *ee;
    register struct corpus *env;
    register int which;
    register struct object *value;
{
    register struct environment *environ;
    enum error_type err;
    int kbd_mask;
    int ptr_mask;

    assert(env != NULL);
    assert(env->type == environ_type);
    assert(env->corpus.environ != NULL);

    environ = env->corpus.environ;

    assert(environ->type == pointer_type || environ->type == keyboard_type);
    assert(environ->devname != NULL);

    ptr_mask = 0;	/* Not implemented yet (0 always) */
    kbd_mask = 0;	/* click and leds supported */

    switch (which) {

    case GET_MAGIC(ix_BellDuration):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	  set_integer_object(value, environ->env.keybd.bell_duration);
        }
        break;

    case SET_MAGIC(ix_BellDuration):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.keybd.bell_duration = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.keybd.bell_duration = value->value.integer;
        } else 
            return typecheck_error_code;
        break;

    case GET_MAGIC(ix_BellPercent):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	  set_integer_object(value, environ->env.keybd.bell);
        }
        break;

    case SET_MAGIC(ix_BellPercent):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.keybd.bell = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.keybd.bell = value->value.integer;
        } else 
            return typecheck_error_code;

        break;

    case GET_MAGIC(ix_BellPitch):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	  set_integer_object(value, environ->env.keybd.bell_pitch);
        }
        break;

    case SET_MAGIC(ix_BellPitch):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.keybd.bell_pitch = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.keybd.bell_pitch = value->value.integer;
        } else
            return typecheck_error_code;

        break;

    case GET_MAGIC(ix_AutoRepeat):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
            set_boolean_object(value, environ->env.keybd.autoRepeat);
        }
        break;

    case SET_MAGIC(ix_AutoRepeat):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type != boolean_type)
            return typecheck_error_code;

        environ->env.keybd.autoRepeat = value->value.boolean;
        break;

    case GET_MAGIC(ix_KeyClickPercent):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    set_integer_object(value, environ->env.keybd.click);
        }
        break;

    case SET_MAGIC(ix_KeyClickPercent):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.keybd.click = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.keybd.click = value->value.integer;
        } else
            return typecheck_error_code;
	kbd_mask = KEYBOARD_CLICKFLAG;
        break;

    case GET_MAGIC(ix_KeyRepeatThresh):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    struct object o;
            err = TimeStampToTimeObj(&o,&environ->env.keybd.key_repeat_thresh);
            if (err != no_error_code)
                return err;
            *value = o;
        }
        break;

    case SET_MAGIC(ix_KeyRepeatThresh):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        err = ValidateTimeObj(value, TRUE);
        if (err != no_error_code)
            return err;

        environ->env.keybd.key_repeat_thresh = TimeObjToTimeStamp(value);

        break;

    case GET_MAGIC(ix_KeyRepeatTime):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    struct object o;
            err = TimeStampToTimeObj(&o,&environ->env.keybd.key_repeat_time);
            if (err != no_error_code)
                return err;
            *value = o;
        }
        break;

    case SET_MAGIC(ix_KeyRepeatTime):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        err = ValidateTimeObj(value, TRUE);
        if (err != no_error_code)
            return err;

        environ->env.keybd.key_repeat_time = TimeObjToTimeStamp(value);

        break;

    case GET_MAGIC(ix_Leds):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
            set_integer_object(value, environ->env.keybd.leds);
        }
        break;

    case SET_MAGIC(ix_Leds):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (value->type != integer_type)
            return typecheck_error_code;

        environ->env.keybd.leds = value->value.integer;
	kbd_mask = KEYBOARD_LEDSFLAG;
        break;

    case GET_MAGIC(ix_AccelDenominator):
        if (environ->type != pointer_type) {
            clear_object(value);
        } else {
	    set_integer_object(value, environ->env.ptr.accelDenom);
        }
        break;

    case SET_MAGIC(ix_AccelDenominator):
        if (environ->type != pointer_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.ptr.accelDenom = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.ptr.accelDenom = value->value.integer;
        } else
            return typecheck_error_code;

        break;

    case GET_MAGIC(ix_AccelNumerator):
        if (environ->type != pointer_type) {
            clear_object(value);
        } else {
	   set_integer_object(value, environ->env.ptr.accelNum);
        }
        break;

    case SET_MAGIC(ix_AccelNumerator):
        if (environ->type != pointer_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.ptr.accelNum = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.ptr.accelNum = value->value.integer;
        } else
            return typecheck_error_code;

        break;

    case GET_MAGIC(ix_MotionCompression):
        if (environ->type != pointer_type) {
            clear_object(value);
        } else {
            set_boolean_object(value, collapsePtrMotion);
            environ->env.ptr.do_compression = collapsePtrMotion;
        }
        break;

    case SET_MAGIC(ix_MotionCompression):
        if (environ->type != pointer_type)
            return invalidaccess_error_code;

        if (value->type != boolean_type)
            return typecheck_error_code;

        environ->env.ptr.do_compression = value->value.boolean;
        collapsePtrMotion = value->value.boolean;
        break;

    case GET_MAGIC(ix_Threshold):
        if (environ->type != pointer_type) {
            clear_object(value);
        } else {
	   set_integer_object(value, environ->env.ptr.threshold);
        }
        break;

    case SET_MAGIC(ix_Threshold):
        if (environ->type != pointer_type)
            return invalidaccess_error_code;

        if (value->type == real_type) {
	    environ->env.ptr.threshold  = value->value.real;
        } else if (value->type == integer_type) {
	    environ->env.ptr.threshold  = value->value.integer;
        } else
            return typecheck_error_code;

        break;

    case GET_MAGIC(ix_KeySymMap):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    *value = environ->env.keybd.keysymmap;
	    object_incref(value);
        }
        break;

    case SET_MAGIC(ix_KeySymMap):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (!is_array_type(value->type)) {
            return typecheck_error_code;
        }

	return set_keysymmap_array(value, environ);

    case GET_MAGIC(ix_MinKeyCode):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
            set_integer_object(value, environ->env.keybd.minkeycode);
        }
        break;

    case SET_MAGIC(ix_MinKeyCode):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_MaxKeyCode):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
            set_integer_object(value, environ->env.keybd.maxkeycode);
        }
        break;

    case SET_MAGIC(ix_MaxKeyCode):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_ModifierKeyMap):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    *value = environ->env.keybd.modifiermap;
	    object_incref(value);
        }
        break;

    case SET_MAGIC(ix_ModifierKeyMap):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (!is_array_type(value->type)) {
            return typecheck_error_code;
        }

	return set_modifiermap_array(value, environ);

    case GET_MAGIC(ix_LedMap):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    *value = environ->env.keybd.ledmap;
	    object_incref(value);
        }
        break;

    case SET_MAGIC(ix_LedMap):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (!is_array_type(value->type)) {
            return typecheck_error_code;
        }

	return set_ledmap_array(value, environ);

    case GET_MAGIC(ix_LedCount):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
            set_integer_object(value, environ->env.keybd.ledcount);
        }
        break;

    case SET_MAGIC(ix_LedCount):
        return invalidaccess_error_code;
        break;

    case GET_MAGIC(ix_RepeatKeyMap):
        if (environ->type != keyboard_type) {
            clear_object(value);
        } else {
	    *value = environ->env.keybd.repeatkeymap;
	    object_incref(value);
        }
        break;

    case SET_MAGIC(ix_RepeatKeyMap):
        if (environ->type != keyboard_type)
            return invalidaccess_error_code;

        if (!is_array_type(value->type)) {
            return typecheck_error_code;
        }

	return set_repeatkeymap_array(value, environ);

    default:
        return unregistered_error_code;
    }

    if (IS_SET_MAGIC(which)) {
	if (environ->type == pointer_type)
	    osi_devicecontrol(environ - currentenvironment, ptr_mask);
	else if (environ->type == keyboard_type)
	    osi_devicecontrol(environ - currentenvironment, kbd_mask);
    }

    return no_error_code;
}


void
initialize_ps_envdict()
{
    register DICT *md;
    struct object o;

    collapsePtrMotion = FALSE;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 25, (char *)NULL);

    magicdict_table[(int) environ_type] = md;

    define_magic("BellDuration",       md, env_magic, ix_BellDuration);      
    define_magic("BellPercent",        md, env_magic, ix_BellPercent);       
    define_magic("BellPitch",          md, env_magic, ix_BellPitch);         

    define_magic("AutoRepeat",         md, env_magic, ix_AutoRepeat);        
    define_magic("KeyClickPercent",    md, env_magic, ix_KeyClickPercent);   
    define_magic("KeyRepeatThresh",    md, env_magic, ix_KeyRepeatThresh);   
    define_magic("KeyRepeatTime",      md, env_magic, ix_KeyRepeatTime);     

    define_magic("Leds",               md, env_magic, ix_Leds);              

    define_magic("AccelDenominator",   md, env_magic, ix_AccelDenominator);  
    define_magic("AccelNumerator",     md, env_magic, ix_AccelNumerator);    
    define_magic("MotionCompression",  md, env_magic, ix_MotionCompression); 
    define_magic("Threshold",          md, env_magic, ix_Threshold);         

    define_magic("KeySymMap",          md, env_magic, ix_KeySymMap);     
    define_magic("MinKeyCode",         md, env_magic, ix_MinKeyCode);     
    define_magic("MaxKeyCode",         md, env_magic, ix_MaxKeyCode);     

    define_magic("ModifierKeyMap",     md, env_magic, ix_ModifierKeyMap);     

    define_magic("LedMap",             md, env_magic, ix_LedMap); 
    define_magic("LedCount",           md, env_magic, ix_LedCount); 

    define_magic("RepeatKeyMap",       md, env_magic, ix_RepeatKeyMap); 
}

