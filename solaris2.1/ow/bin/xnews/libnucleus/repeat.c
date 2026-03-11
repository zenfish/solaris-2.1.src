#ident "@(#)repeat.c	24.9 91/07/07 LIBNUCLEUS SMI"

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

/*
 * code to implement repeat keys
 */

extern struct environment *kbd_env;

extern struct object up_keyword;
extern struct object down_keyword;

extern short eventq_last_x, eventq_last_y;

DICT *repeat_keys;
REF shuttle;

struct object current_down;

void
check_repeat_status(event)
    register struct corpus *event;
{
    register struct corpus *shev;
    int keycode;

    shev = corpus_of(shuttle);
    keycode = event->corpus.event.name.value.integer - 0x6F00 + 7;

    if (equal_object(&event->corpus.event.action, &down_keyword)) {
	if (! equal_object(&event->corpus.event.name, &current_down)) {
	    if (corpus_of(shuttle)->corpus.event.is_queued)
	        dequeueEvent(shuttle);

	    assert(refcount_of(shuttle) >= 1);
	    object_decref(&current_down);
	    current_down = event->corpus.event.name;
	    object_incref(&current_down);

	    if (kbd_env->env.keybd.autoRepeat && is_autorepeatkey(keycode)) {
		assert(!shev->corpus.event.is_queued);
		/* position */
		shev->corpus.event.loc_x = event->corpus.event.loc_x;
		shev->corpus.event.loc_y = event->corpus.event.loc_y;
		/* time */
		shev->corpus.event.time =
		   AddTimeStamps(&currentTime,
					&kbd_env->env.keybd.key_repeat_thresh);
		decref(shev->corpus.event.kstate);
		clear_object(&shev->corpus.event.kstate);
		
		incref(shuttle);
		add_event_to_queue(shuttle, FALSE);
	    }
	}
    } else {
	if (equal_object(&event->corpus.event.name, &current_down)) {
	    object_decref(&current_down);
	    clear_object(&current_down);
	}
    }
    return;
}


void
repeat_shuttle_arrived(event)
    register struct corpus *event;
{
    register struct corpus *keyev;
    REF keystroke;

    assert(event == corpus_of(shuttle));
    assert(refcount_of(shuttle) >= 2);
    if (current_down.type != null_type &&
	    kbd_env->env.keybd.autoRepeat &&
	    is_autorepeatkey(current_down.value.integer-0x6F00+7)) {
	keystroke = pnew(NO_POOL, event_type, 0);
        keyev = corpus_of(keystroke);
	corpus_copy(event, keyev, event);
	event_inc_refs(&keystroke);

	/* name */
	object_decref(&keyev->corpus.event.name);
        keyev->corpus.event.name = current_down;
        object_incref(&current_down);

	/* action */
	object_decref(&keyev->corpus.event.action);
        keyev->corpus.event.action = down_keyword;
        object_incref(&keyev->corpus.event.action);

	/* Location */
	keyev->corpus.event.loc_x = eventq_last_x;
	keyev->corpus.event.loc_y = eventq_last_y;

        distributeevent(&keystroke);
        decref(keystroke);

        event->corpus.event.time = AddTimeStamps(&currentTime,
					&kbd_env->env.keybd.key_repeat_time);
	incref(shuttle);
	decref(event->corpus.event.kstate);
	clear_object(&event->corpus.event.kstate);
        add_event_to_queue(shuttle, FALSE);
	assert(refcount_of(shuttle) >= 3);
    }
    return;
}


static struct object repeat_keys_obj;

void
initialize_repeatkeys()
{
    struct object val;

    /* define repeat keys dictionary */
    repeat_keys = (DICT *) new_composite(NO_POOL, &repeat_keys_obj,
			dictionary_type, 100, (char *)NULL);
    repeat_keys->max_size = 256;

    /* define repeat shuttle */
    shuttle = pnew(NO_POOL, event_type, 0);
    corpus_of(shuttle)->corpus.event.name = new_name_from_str("RepeatShuttle");

}


dno_ps_repeatkeys(NeWSPackage)
    DICT *NeWSPackage;
{
    define_object_in_dictionary(new_name_from_str("repeatkeydict"),
	repeat_keys_obj, NeWSPackage, (ENTITY *)0);
}
