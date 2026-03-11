#ident "@(#)misc.c	24.14 91/09/11 LIBNUCLEUS SMI"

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

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#ifndef SYSV
#include <sys/socket.h>
#endif
#include <math.h>
#include <NeWS/PostScript.h>
#include <NeWS/encoding.h>
#include <NeWS/environ.h>

extern void coredevtimer();

/*
 * Miscellaneous routines for the PostScript interpreter
 */

/*
 * Coerce a "struct object"'s to be real. 
 * An error code value is returned
 * to indicate success (all objects converted to real), typecheck
 * (a non-numeric value found among the arguments), or rangecheck
 * (a numeric value was not convertable to real).
 */
enum error_type
coerce_to_real(op)
    register struct object	*op;
{
    switch (op->type) {
	case null_type:	/* this is here to trick compilers into generating
			 * a full jump table */
	default:
	    return typecheck_error_code;
	case integer_type:
	    op->value.real = op->value.integer;
	    op->type = real_type;
	    break;
	case real_type:
	    break;
    }
    return no_error_code;
}

/*
 * Coerce an arbitrary number of numeric "struct object"'s to all
 * be real.  This function takes a pointer to the first
 * and last object to convert.  All of the objects are assumed to
 * be contiguous between these two.  An error code value is returned
 * to indicate success (all objects converted to real), typecheck
 * (a non-numeric value found among the arguments), or rangecheck
 * (a numeric value was not convertable to real).
 */
enum error_type
coerce_to_reals(opstart, opend)
    register struct object	*opstart;
    register struct object	*opend;
{
    register struct object	*op;

    for (op = --opstart; ++op <= opend; ) {
	switch (op->type) {
	case null_type:	/* this is here to trick compilers into generating
			 * a full jump table */
	default:
	    return typecheck_error_code;
	case integer_type:
	    op->value.real = op->value.integer;
	    op->type = real_type;
	    break;
	case real_type:
	    break;
	}
    }
    return no_error_code;
}

struct object *
read_matrix(ee, mat, matrix)
    register struct execution_environment *ee;
    register struct object *mat;
    register RMATRIX matrix;
{
    register struct corpus *c;
    register struct object *p;
    register int    i;

    if (!is_array_type(mat->type) && !is_packedarray_type(mat->type)) {
        ee->error_code = typecheck_error_code;
        return NULL;
    }

    if (mat->value.subarray.length != 6) {
        ee->error_code = rangecheck_error_code;
        return NULL;
    }

    if (is_readable(mat) == 0) {
        ee->error_code = invalidaccess_error_code;
        return NULL;
    }

    /* REMIND: is the mat array every going to be packed? */
    if (ispacked_array_corpus(corpus_of( *mat)))
        (void) unpack(corpus_of( *mat), FALSE);

    c = corpus_of(*mat);

    if (c->corpus.array.interest_backptr != NULL) {
        ee->error_code = invalidaccess_error_code;
        return NULL;
    }

    p = c->corpus.array.objects + mat->value.subarray.start;

    for (i = 0; i < 6; i++) {
        /* BUG: read_mat does not pay attention to savelog */
	switch(p[i].type) {
	    case integer_type:
		p[i].value.real = p[i].value.integer;
		p[i].type = real_type;
		break;
	    case real_type:
		break;
	    default :
            ee->error_code = typecheck_error_code;
            return NULL;
	}
    }

    if (matrix) {
	matrix[0][0] = p[0].value.real;
	matrix[0][1] = p[1].value.real;
	matrix[1][0] = p[2].value.real;
	matrix[1][1] = p[3].value.real;
	matrix[2][0] = p[4].value.real;
	matrix[2][1] = p[5].value.real;	
    }

    return p;
}

struct object *
write_matrix(ee, mat, matrix)
    register struct execution_environment *ee;
    register struct object *mat;
    register float *matrix;
{
    register struct corpus *c;
    register struct object *p;
    register int    i;

    if (!is_array_type(mat->type) && !is_packedarray_type(mat->type)) {
        ee->error_code = typecheck_error_code;
        return NULL;
    }

    if (mat->value.subarray.length != 6) {
        ee->error_code = rangecheck_error_code;
        return NULL;
    }

    if (is_writeable(mat) == 0) {
        ee->error_code = invalidaccess_error_code;
        return NULL;
    }

    /* REMIND: is the mat array every going to be packed? */
    if (ispacked_array_corpus(corpus_of( *mat)))
        (void) unpack(corpus_of( *mat), FALSE);

    c = corpus_of(*mat);

    if (c->corpus.array.interest_backptr != NULL) {
        ee->error_code = invalidaccess_error_code;
        return NULL;
    }

    p = c->corpus.array.objects + mat->value.subarray.start;

    /* BUG: write_mat does not pay attention to savelog */

    if (matrix) {
	for (i = 0; i < 6; i++) {
	    object_decref(p + i);
	    set_real_object(p + i, matrix[i]);
	}
    } else {
	for (i = 0; i < 6; i++) 
	    object_decref(p + i);
    }

    return p;
}

/*
 * screen saver stuff
 */

TimeStamp ScreenSaverTime;
TimeStamp ScreenSaverInterval;
int  ScreenSaverBlanking;
int  ScreenSaverAllowExposures;
int  screenIsSaved;

TimeStamp initialScreenSaverTime = INITIAL_SCREEN_SAVER_TIME;
TimeStamp defaultScreenSaverTime = DEFAULT_SCREEN_SAVER_TIME;
TimeStamp defaultScreenSaverInterval = DEFAULT_SCREEN_SAVER_INTERVAL;
int  defaultScreenSaverBlanking = DEFAULT_SCREEN_SAVER_BLANKING;
int  defaultScreenSaverAllowExposures = DEFAULT_SCREEN_SAVER_EXPOSURES;

/*
 * SaveScreens() -- the interface to this routine is a artifact of the
 *      MIT X11R1 server.
 */
void
SaveScreens(on, mode)
    int on;
    int mode;
{
    int what;
    SCREENINFO *screens;
    extern DisplayInfo displayInfo;
    int i;
    char *fb;

    if (on == SCREEN_SAVER_FORCER)
    {
        if (mode == ScreenSaverReset)
            what = SCREEN_SAVER_OFF;
        else
           what = SCREEN_SAVER_ON;
    }
    else
        what = on;

    if (what == screenIsSaved)
        return ;

    screens = displayInfo.screens;
    for (i = 0; i < displayInfo.numScreens; i++) {
        fb = screens[i]->fbname;
        if (what == SCREEN_SAVER_ON) {
            osi_blankfb(fb, TRUE);
	    coredevtimer(1);
        } else {
            osi_blankfb(fb, FALSE);
	    coredevtimer(0);
        }
    }

    screenIsSaved = what;
}


void
initialize_miscellaneous()
{

    ScreenSaverTime = initialScreenSaverTime;
    ScreenSaverInterval = defaultScreenSaverInterval;
    ScreenSaverBlanking = defaultScreenSaverBlanking;
    ScreenSaverAllowExposures = defaultScreenSaverAllowExposures;
    screenIsSaved = SCREEN_SAVER_OFF;
}
