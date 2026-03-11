#ifndef lint
static char sccsid[] = "@(#) Xsupport.c 24.5 90/11/28";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

/*-
 * Xsupport.c - Routines that require NeWS includes, that are called by 
 * routines that require X11 includes, and therefore cannot be in the
 * same module.
 */


#include <server/server.h>
#include <portable/portable.h>

#include <ctype.h>
#include <sys/errno.h>

#include <NeWS/PostScript.h>
#include <NeWS/psio.h>
#include <NeWS/input.h>

#include <X11/X.h>
#include <X11/Xproto.h>

#include <X11server/input.h>
#include <X11server/misc.h>
#include <X11server/window.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/cache.h>

extern TimeStamp lastEventTime;;

SendDoItEvent(client, string)
    register ClientPtr client;
    char *string;
{

    REF		evt;
    register struct corpus	*e;
    struct corpus *c;

    evt = pnew(NO_POOL, event_type, 0);
    e = corpus_of(evt);

    e->corpus.event.name = get_cache(doit_keyword);
    c = new_composite(current_pool, &e->corpus.event.action,
		  string_type, strlen(string), string);
    c->writeable = FALSE;
    e->corpus.event.action.executable = 1;
    e->corpus.event.time = lastEventTime;;
    e->corpus.event.process = client->input_agent;
    incref(e->corpus.event.process);

    enqueueEvent(evt, FALSE);
}


SendInputAgentEvent(client, name, data, type)
    register ClientPtr client;
    struct object *name;
    struct object *data;
    enum type     type;
{

    REF      		evt;
    register struct corpus      *e;

    evt = pnew(NO_POOL, event_type, 0);
    e = corpus_of(evt);

    e->corpus.event.name = *name;
    if (((int)type < (int)maximum_type) && ((int)type > (int)null_type))
    	e->corpus.event.client_data = *data;
    e->corpus.event.time = lastEventTime;;
    e->corpus.event.process = client->input_agent;
    incref(e->corpus.event.process);

    enqueueEvent(evt, FALSE);
}
