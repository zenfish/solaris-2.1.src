#ident "@(#)ps_env.c	24.24 91/07/06 LIBNEWS SMI"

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

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/Xatom.h>
#include <X11server/windowstr.h>
#include <X11server/input.h>

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

#include <nucleus/keyboard.h>

TimeStamp default_key_repeat_thresh = DEFAULT_KEY_REPEAT_THRESH;
TimeStamp default_key_repeat_time   = DEFAULT_KEY_REPEAT_TIME;

struct environment *kbd_env;

extern Atom	SUN_XA_LEDMAP;
extern KeySymsRec curKeySyms;
extern KeyCode  *modifierKeyMap;
extern CARD16	maxKeysPerModifier;
extern KeySym   LEDmap[];
extern CARD8    autorepeatKeyMap[];                             /* bitmap */
extern struct environment *alloc_environment();
extern struct object keysymmap_keyword;
extern struct object modifiermap_keyword;

enum error_type init_keysymmap_array();
enum error_type init_modifiermap_array();
enum error_type init_ledmap_array();
enum error_type init_repeatkeymap_array();

extern void osi_devicecontrol();
extern void SendMappingNotify();
extern void SendNeWSMappingNotify();


enum error_type
createmouseenv(return_ob, buf)
    register struct object *return_ob;
    register char *buf;
{
    register struct environment *env;
    REF b;

    env = alloc_environment(buf);
    if (env == NULL)
        return undefined_error_code;

    b = pnew(server_pool, environ_type, 0);
    if (is_ref_zero(b))
        return VMerror_error_code;

    env->type = pointer_type;
    env->env.ptr.accelNum       = DEFAULT_ACCEL_NUM;
    env->env.ptr.accelDenom     = DEFAULT_ACCEL_DENOM;
    env->env.ptr.threshold      = DEFAULT_THRESHOLD;
    env->env.ptr.do_compression = DEFAULT_COMPRESSION;
    collapsePtrMotion           = DEFAULT_COMPRESSION;

    osi_devicecontrol(env - currentenvironment, POINTER_ALLFLAGS);

    corpus_of(b)->corpus.environ = env;
    set_object_from_ref(return_ob, b);

    return no_error_code;
}

enum error_type
createkbdenv(return_ob, buf)
    register struct object *return_ob;
    register char *buf;
{
    register struct environment *env;
    REF b;
    enum error_type err;

    env = alloc_environment(buf);
    if (env == NULL)
        return undefined_error_code;

    b = pnew(server_pool, environ_type, 0);
    if (is_ref_zero(b))
        return VMerror_error_code;

    env->type = keyboard_type;
    env->env.keybd.click             = DEFAULT_KEYBOARD_CLICK;
    env->env.keybd.bell              = DEFAULT_BELL;
    env->env.keybd.bell_pitch        = DEFAULT_BELL_PITCH;
    env->env.keybd.bell_duration     = DEFAULT_BELL_DURATION;
    env->env.keybd.leds              = DEFAULT_LEDS;
    env->env.keybd.autoRepeat        = DEFAULT_AUTOREPEAT;
    env->env.keybd.key_repeat_time   = default_key_repeat_time;
    env->env.keybd.key_repeat_thresh = default_key_repeat_thresh;

    if ((err = init_keysymmap_array(env)))
	return(err);
    env->env.keybd.minkeycode = curKeySyms.minKeyCode;
    env->env.keybd.maxkeycode = curKeySyms.maxKeyCode;

    if ((err = init_modifiermap_array(env)))
	return(err);

    if ((err = init_ledmap_array(env)))
	return(err);
    env->env.keybd.ledcount = LEDmap[0];

    if ((err = init_repeatkeymap_array(env)))
	return(err);

    kbd_env = env;

    osi_devicecontrol(env - currentenvironment, KEYBOARD_ALLFLAGS);

    corpus_of(b)->corpus.environ = env;
    set_object_from_ref(return_ob, b);

    return no_error_code;
}


enum error_type
init_keysymmap_array(env)
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = curKeySyms.mapWidth * (curKeySyms.maxKeyCode -
            curKeySyms.minKeyCode + 1);
 
    a = new_composite(NO_POOL, &env->env.keybd.keysymmap, array_type,
		mapsize, (char *) NULL);
         
    if (!a)
        return VMerror_error_code;
 
    for (i=0; i < mapsize; i++)
        set_integer_object(&a->corpus.array.objects[i], curKeySyms.map[i]);

    return no_error_code;
}
 

enum error_type
SetNeWSKeySymsMap()
{
    object_decref(&kbd_env->env.keybd.keysymmap);
    return(init_keysymmap_array(kbd_env));
} 
		 

enum error_type
set_keysymmap_array(new_keysymmap, env)
    struct object *new_keysymmap;
    struct environment *env;
{
    struct corpus *a;
    int i, status, nrows, mapsize, mapwidth;
    KeySymsRec KeySyms;

    nrows = curKeySyms.maxKeyCode - curKeySyms.minKeyCode + 1;
    if ((int)new_keysymmap->value.subarray.length % nrows != 0)
        return rangecheck_error_code;

    mapwidth = (int)new_keysymmap->value.subarray.length / nrows;
    if (mapwidth < 1 || mapwidth > MAXMAPWIDTH)
	return rangecheck_error_code;

    mapsize = mapwidth * nrows;

    a = corpus_of(getref(new_keysymmap));
    for (i=0; i < mapsize; i++) {
        if (a->corpus.array.objects[i].type != integer_type)
	    return typecheck_error_code;
    }

    /* build new KeySymsRec for X */
    KeySyms.map = (KeySym *)palloc(X_server_pool, mapsize * sizeof(KeySym));
    if (KeySyms.map == NULL)
	return VMerror_error_code;
    KeySyms.maxKeyCode = curKeySyms.maxKeyCode;
    KeySyms.minKeyCode = curKeySyms.minKeyCode;
    KeySyms.mapWidth = mapwidth;
    for (i=0; i < mapsize; i++)
        KeySyms.map[i] = a->corpus.array.objects[i].value.integer;
    status = SetXKeySymsMap(&KeySyms);
    pfree(KeySyms.map);
    if (status < 0)
	return VMerror_error_code;

    /*
     * ok, now replace the keysym map
     */
    object_decref(&env->env.keybd.keysymmap);
    object_incref(new_keysymmap);
    env->env.keybd.keysymmap = *new_keysymmap;

    /*
     * and tell all clients that keysym map has changed
     */
    SendMappingNotify(MappingKeyboard, KeySyms.minKeyCode, mapsize);
    SendNeWSMappingNotify(&keysymmap_keyword);

    return no_error_code;
}


enum error_type
init_modifiermap_array(env)
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = MAXMODIFIERS * maxKeysPerModifier;
 
    a = new_composite(NO_POOL, &env->env.keybd.modifiermap, array_type,
		mapsize, (char *) NULL);
         
    if (!a)
        return VMerror_error_code;
 
    for (i=0; i < mapsize; i++)
        set_integer_object(&a->corpus.array.objects[i], modifierKeyMap[i]);

    return no_error_code;
}

enum error_type
SetNeWSModifierKeyMap()
{
    object_decref(&kbd_env->env.keybd.modifiermap);
    return(init_modifiermap_array(kbd_env));
}

enum error_type
set_modifiermap_array(new_modifiermap, env)
    struct object *new_modifiermap;
    struct environment *env;
{
    struct corpus *a;
    int i, status, mapsize, mapwidth;
    KeyCode *inputMap;

    if (new_modifiermap->value.subarray.length % MAXMODIFIERS != 0)
        return rangecheck_error_code;

    mapwidth = new_modifiermap->value.subarray.length / MAXMODIFIERS;
    if (mapwidth < 1 || mapwidth > MAXMAPWIDTH)
	return rangecheck_error_code;

    mapsize = mapwidth * MAXMODIFIERS;

    a = corpus_of(getref(new_modifiermap));
    for (i=0; i < mapsize; i++) {
        if (a->corpus.array.objects[i].type != integer_type)
	    return typecheck_error_code;
    }

    /* build new modifiermap for X */
    inputMap = (KeyCode *)palloc(X_server_pool, mapsize * sizeof(KeyCode));
    if (inputMap == NULL)
	return VMerror_error_code;
    for (i=0; i < mapsize; i++)
        inputMap[i] = a->corpus.array.objects[i].value.integer;
    status = SetXModifierKeyMap(inputMap, mapwidth);
    pfree(inputMap);
    if (status < 0)
	return VMerror_error_code;

    /* 
     * ok, now replace the modifiermap
     */
    object_decref(&env->env.keybd.modifiermap);
    object_incref(new_modifiermap);
    env->env.keybd.modifiermap = *new_modifiermap;

    /*
     * and tell all clients that the modifiermap has changed
     */
    SendMappingNotify(MappingModifier, 0, 0);
    SendNeWSMappingNotify(&modifiermap_keyword);

    return no_error_code;
}

enum error_type
init_ledmap_array(env)
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = MAXLEDS;

    a = new_composite(NO_POOL, &env->env.keybd.ledmap, array_type,
		mapsize, (char *) NULL);
         
    if (!a)
        return VMerror_error_code;
 
    for (i=0; i < mapsize; i++)
        set_integer_object(&a->corpus.array.objects[i], LEDmap[i+1]);

    return no_error_code;
}


enum error_type
SetNeWSLedMap()
{
    int			mapsize;
    struct corpus	*a;
    int			i;
    REF			cv;
    Atom		actual_type;
    char		actual_format;
    unsigned long	nitems;
    unsigned long	bytes_after;
    unsigned char	*data;
    int			retval;
    DISPLAYINFO		display;

    mapsize = MAXLEDS;

    a = corpus_of(getref(&kbd_env->env.keybd.ledmap));
 
    display = cs_displayinfo();
    cv = display->screens[0]->canvases;

    retval = get_property(cv, SUN_XA_LEDMAP, 0L, 33L, XA_INTEGER,
		 &actual_type, &actual_format, &nitems, &bytes_after, &data);

    if (retval == 0 && actual_type == XA_INTEGER && nitems) {
        for (i=0; i < mapsize; i++)
            set_integer_object(&a->corpus.array.objects[i], ((int *)data)[i]);
    }

    return no_error_code;
}

enum error_type
set_ledmap_array(new_ledmap, env)
    struct object *new_ledmap;
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = MAXLEDS;
    if (new_ledmap->value.subarray.length != MAXLEDS) {
        return rangecheck_error_code;
    }

    a = corpus_of(getref(new_ledmap));
    for (i=0; i < mapsize; i++) {
        if (a->corpus.array.objects[i].type != integer_type)
	    return typecheck_error_code;
    }

    /* set led map property */
    /* LEDmap[0] is number of available LEDs */
    for (i=0; i < mapsize; i++)
        LEDmap[i+1] = a->corpus.array.objects[i].value.integer;
    set_ledmap_prop();

    object_decref(&env->env.keybd.ledmap);
    object_incref(new_ledmap);
    env->env.keybd.ledmap = *new_ledmap;

    return no_error_code;
}


enum error_type
init_repeatkeymap_array(env)
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = KEYCODEMAPSIZE;
 
    a = new_composite(NO_POOL, &env->env.keybd.repeatkeymap,
		array_type, mapsize, (char *) NULL);
         
    if (!a)
        return VMerror_error_code;
 
    for (i=0; i < mapsize; i++)
        set_integer_object(&a->corpus.array.objects[i], autorepeatKeyMap[i]);

    return no_error_code;
}

enum error_type
SetNeWSRepeatKeyMap()
{
    object_decref(&kbd_env->env.keybd.repeatkeymap);
    return(init_repeatkeymap_array(kbd_env));
}

enum error_type
set_repeatkeymap_array(new_repeatkeymap, env)
    struct object *new_repeatkeymap;
    struct environment *env;
{
    struct corpus *a;
    int i, mapsize;

    mapsize = KEYCODEMAPSIZE;

    if (new_repeatkeymap->value.subarray.length != mapsize) {
        return rangecheck_error_code;
    }

    a = corpus_of(getref(new_repeatkeymap));
    for (i=0; i < mapsize; i++) {
        if (a->corpus.array.objects[i].type != integer_type)
	    return typecheck_error_code;
    }

    /* build new repeatkeymap for X */
    for (i=0; i < mapsize; i++)
        autorepeatKeyMap[i] = a->corpus.array.objects[i].value.integer;

    /*
     * ok, now replace the repeatkey map
     */
    object_decref(&env->env.keybd.repeatkeymap);
    object_incref(new_repeatkeymap);
    env->env.keybd.repeatkeymap = *new_repeatkeymap;

    return no_error_code;
}

dno_ps_env(NeWSPackage)
    DICT *NeWSPackage;
{
}
