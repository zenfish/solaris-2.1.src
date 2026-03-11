#ifndef lint
static char sccsid[] = "@(#)Xdebug.c 24.1 90/08/06";
#endif lint

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * Xdebug.c -- PostScript interface to debug some X11ish primitives 
 */

#include <server/server.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <NeWS/PostScript.h>
#include <X11server/cache.h>

/* - => pixel */

static
currentpixel(ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;

    set_typed_object (optop, fixed_type);

    if (ee->execee.value.def->index == 0)
	optop->value.fixed = fracti (cs_currentfgpixel (ee->gontext));
    else
	optop->value.fixed = fracti (cs_currentbgpixel (ee->gontext));	

    ee->optop++;
}

/* pixel => - */

static
setpixel(ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;

    if (ee->execee.value.def->index == 0)
	cs_setfgpixel (ee->gontext, floorfr (optop[-1].value.fixed));
    else
	cs_setbgpixel (ee->gontext, floorfr (optop[-1].value.fixed));

    ee->optop--;
}

/* 1 or 0 => - */

static
setliteralpixels (ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;

    cs_setliteralpixels (ee->gontext, floorfr (optop[-1].value.fixed));

    ee->optop--;
}

static
textextents(ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;
    TEXTEXTENT_INFO ti;

    if (optop[-1].type != string_type) {
	ee->error_code = typecheck_error_code;
	return;
    }

    cs_ctextextent (cs_currentfont(ee->gontext),
		    (char *)(corpus_of(getref(optop - 1))->corpus.string.chars
		    + optop[-1].value.substring.start),
		    (int)optop[-1].value.substring.length,
		    &ti);

    object_decref(optop - 1);
    ee->optop--;
    optop = ee->optop;

    if (optop + 8 > ee->overflow && grow_stack (ee, 8) < 0) {
	ee->error_code = stackoverflow_error_code;
	return;
    }

    set_fixed_object(optop + 0, fracti(ti.drawDirection));
    set_fixed_object(optop + 1, fracti(ti.fontAscent));
    set_fixed_object(optop + 2, fracti(ti.fontDescent));
    set_fixed_object(optop + 3, fracti(ti.overallAscent));
    set_fixed_object(optop + 4, fracti(ti.overallDescent));
    set_fixed_object(optop + 5, fracti(ti.overallWidth));
    set_fixed_object(optop + 6, fracti(ti.overallLeft));
    set_fixed_object(optop + 7, fracti(ti.overallRight));

    ee->optop += 8;
}

static
imageshow (ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;

    if (optop[-1].type != string_type) {
	ee->error_code = typecheck_error_code;
	return;
    }

    if (! cs_hascurrentpoint (ee->gontext)) {
	ee->error_code = nocurrentpoint_error_code;
	return;
    }

    cs_cimageshow(ee->gontext,
		  corpus_of(optop[-1])->corpus.string.chars
		  + optop[-1].value.substring.start,
		  (int)optop[-1].value.substring.length);

    object_decref (optop - 1);
    ee->optop--;
}

#ifdef MALLOC_DEBUG

static
setmallocdebug (ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;
    extern int malloc_debug ();

    malloc_debug (floorfr (optop[-1].value.fixed));
    ee->optop--;
}

static
mallocverify (ee)
  register struct execution_environment *ee;
{
    register struct object *optop = ee->optop;
    extern int malloc_verify ();

    set_typed_object (optop, fixed_type);

    optop->value.fixed = fracti (malloc_verify ());
    ee->optop++;
}

#endif /* MALLOC_DEBUG */


int
init_Xdebug()
{
    define_X_operator("Xtextextents", textextents, 0, 1, 8);
    define_X_operator("Ximageshow", imageshow, 0, 1, 0);
    define_X_operator("Xcurrentfgpixel", currentpixel, 0, 0, 1);
    define_X_operator("Xcurrentbgpixel", currentpixel, 1, 0, 1);
    define_X_operator("Xsetfgpixel", setpixel, 0, 1, 0);
    define_X_operator("Xsetbgpixel", setpixel, 1, 1, 0);
    define_X_operator("Xsetliteralpixels", setliteralpixels, 0, 1, 0);
}


int
initialize_Xdebug ()
{
#ifdef MALLOC_DEBUG
    define_operator("setmallocdebug", setmallocdebug, 0, 1, 0);
    define_operator("mallocverify", mallocverify, 0, 0, 1);
#endif /* MALLOC_DEBUG */
}
