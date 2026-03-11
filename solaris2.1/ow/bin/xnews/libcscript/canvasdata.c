#ifndef lint
static char sccsid[] = "@(#) canvasdata.c 24.1 90/08/06 CSCRIPT SMI";
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * Note that this module uses the field "clientData" in a canvas.  In this
 * module, the term "context" might be defined as "client-specific data".
 */

#include "cv_common.h"
#include <cscript/cs_canvas.h>

static int types = 1;

struct cell {
    int          type;
    char*        data;
    void         (*proc) ();
    struct cell* next;
};

typedef struct cell* CELL;

/*********************************************************************
 *
 *                     PUBLIC PROCEDURES
 *
 *********************************************************************/

#ifndef NEWS_ONLY
/*
 * The procedure cs_cd_unique_type is called if a client needs a unique type
 * not already in use by another client.
 */
cs_cd_unique_type()
{
    types++;
    return types;
}

/*
 * cs_cd_create creates a new "context" of type "type" that contains "data".
 * "data" is associated with "canvas"; it is said to hang on the canvas.
 * "type" must not already hang on the canvas.
 */
cs_cd_create(type, data, proc, canvas)
    int    type;
    char*  data;
    void   (*proc) ();
    REF    canvas;
{
    register RCANVAS cv;
    CELL c;

    cv = rcanvas_of(canvas);

    c = (CELL) palloc(NO_POOL, sizeof *c);
    c->type = type;
    c->data = data;
    c->proc = proc;
    c->next = (CELL)cv->clientData;
    cv->clientData = (char*) c;
#ifdef DEBUG
    {	/* make lint happy; don't define i unless you use it. */
	CELL i;
	for (i = c->next; i; i = i->next)
	    assert(c->type != i->type);
    }
#endif
}

/*
 * cs_cd_find retrieves the data field from the specified context for canvas.
 * 0 is returned if no such context exists on the window.
 */
char * 
cs_cd_find(type, canvas)
    int    type;
    REF    canvas;
{
    register RCANVAS cv;
    CELL i;

    cv = rcanvas_of(canvas);
    for (i = (CELL)cv->clientData; i; i = i->next)
        if (i->type == type)
            return i->data;
    return 0;
}

/*
 * Return 1 if type is in the list; return 0 otherwise.
 */
cs_cd_exists(type, canvas)
    int    type;
    REF    canvas;
{
    register RCANVAS cv;
    CELL i;

    cv = rcanvas_of(canvas);
    for (i = (CELL)cv->clientData; i; i = i->next)
        if (i->type == type)
            return 1;
    return 0;
}

/*
 * cs_cd_set changes the actual data pointer of a context.  Subsequent
 * cs_cd_find's will return the new data.  The destroy proc is called
 * for the old data.
 */
cs_cd_set(type, data, canvas)
    int    type;
    char*  data;
    REF    canvas;
{
    register RCANVAS cv;
    CELL i;

    cv = rcanvas_of(canvas);
    for (i = (CELL)cv->clientData; i; i = i->next)
        if (i->type == type) {
            (*i->proc) (i->data, canvas);
            i->data = data;
        }
}


/*********************************************************************
 *
 *                     UTILITY PROCEDURES
 *
 *********************************************************************/

/*
 * cv_cd_destroy destroys a context of the specific "type" on "canvas".  The
 * destroy proc will get called.
 */
void
cv_cd_destroy(type, canvas)
    int    type;
    RCANVAS canvas;
{
    CELL i, old;
    REF cvref;

    i = (CELL)canvas->clientData;
    assign_ref(cvref, canvas);
    if (i && i->type == type) {
        (*i->proc) (i->data, cvref);
        canvas->clientData = (char*)i->next;
        pfree(i);
    } else
    for (i = (CELL)canvas->clientData; i && i->next; i = i->next)
        if (i->next->type == type) {
            (*i->next->proc) (i->next->data, cvref);
            old = i->next;
            i->next = i->next->next;
            pfree(old);
            break;
        }
}
#endif

/*
 * cv_cd_destroy_all destroys all the contexts on canvas.
 */
void
cv_cd_destroy_all(canvas)
    RCANVAS canvas;
{
    CELL i, old;
    REF cvref;

    assign_ref(cvref, canvas);
    for (i = (CELL)canvas->clientData; i; ) {
        (*i->proc) (i->data, cvref);
        i = i->next;
    }
    for (i = (CELL)canvas->clientData; i; ) {
        old = i;
        i = i->next;
        pfree(old);
    }
    canvas->clientData = 0;
}
