#ident "@(#)ps_halftn.c	24.27 92/01/27 LIBNEWS SMI"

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
#include "objectexec.h"
#include <math.h>

struct dlpair {
    char *dl_sym;
    int (*dl_addr)();
};

#define	HALFTONE_INIT			0
#define	HALFTONE_SET_THRESHOLD		1
#define	HALFTONE_GET_COORDS		2
#define	HALFTONE_SPOT			3
#define	HALFTONE_GET_THRESHOLD		4
#define	HALFTONE_FREE_ENVIRONMENT	5
#define	HALFTONE_CONFIG			6
#define	HALFTONE_FIRST_FUNC		HALFTONE_INIT
#define	HALFTONE_LAST_FUNC		HALFTONE_CONFIG

#ifdef	USE_DYNAMIC_LOADING
#define	HALFTONE_DEFAULT_DLIB		"libhalftone.so"
#define HALFTONE_DEFAULT_DLIB_LEN	18 /* strlen(HALFTONE_DEFAULT_DLIB) */
static enum error_type setscreen_open_dlib();
static struct dlpair htlib[HALFTONE_LAST_FUNC+1] = {
#ifndef	__STDC__
    { "_halftone_init", (int (*)()) 0 },
    { "_halftone_set_threshold", (int (*)()) 0 },
    { "_halftone_get_coords", (int (*)()) 0 },
    { "_halftone_spot", (int (*)()) 0 },
    { "_halftone_get_threshold", (int (*)()) 0 },
    { "_halftone_free_environment", (int (*)()) 0 },
    { "_halftone_config", (int (*)()) 0 },
#else
    { "halftone_init", (int (*)()) 0 },
    { "halftone_set_threshold", (int (*)()) 0 },
    { "halftone_get_coords", (int (*)()) 0 },
    { "halftone_spot", (int (*)()) 0 },
    { "halftone_get_threshold", (int (*)()) 0 },
    { "halftone_free_environment", (int (*)()) 0 },
    { "halftone_config", (int (*)()) 0 },
#endif	/*!__STDC__*/
};
#else	/* link statically */
extern int  halftone_init();
extern void halftone_set_threshold();
extern void halftone_get_coords();
extern int  halftone_spot();
extern void halftone_get_threshold();
extern void halftone_free_environment();
extern int halftone_config();

static struct dlpair htlib[HALFTONE_LAST_FUNC+1] = {
    { "halftone_init", halftone_init },
    { "halftone_set_threshold", (int (*)()) halftone_set_threshold },
    { "halftone_get_coords", (int (*)()) halftone_get_coords },
    { "halftone_spot", halftone_spot },
    { "halftone_get_threshold", (int (*)()) halftone_get_threshold },
    { "halftone_free_environment", (int (*)()) halftone_free_environment },
    { "halftone_config", halftone_config },
};
#endif	/* USE_DYNAMIC_LOADING */

static enum error_type setscreen_start();
static enum error_type sethalftone();
static enum error_type setthreshold();
static void setdefault();

static struct object HalftoneType;
static struct object Frequency;
static struct object Angle;
static struct object SpotFunction;
static struct object HalftoneLevels; /* not supported */
static struct object TransferFunction; /* not supported */
static struct object Width;
static struct object Height;
static struct object Thresholds;
static struct object AccurateScreens;
static struct object ActualFrequency;
static struct object ActualAngle;


/* Note on the memory management of this file:
 * The possibility to hit an error condition in this file
 * or within the possibly following continuation is almost
 * inifinite. As memory gets allocated in various places
 * and freed in others the following scheme got adapted:
 * "setscreen_prim" and "sethalftone_prim" allocate a
 * cs_halftone_type data structure, which gets passed to all
 * the called procedure. If they allocate resources, they
 * get anchored in the cs_halftone_type structure. Should
 * an error occur in any location, the procedures simply
 * return an error_code. If this happens "setscreen_prim"
 * and "sethalftone_prim" call "decref" and jump to
 * the standard error handler. As at this point there is only
 * one reference to the cs_halftone structure "decref" in
 * turn calls "cs_destroy_halftone_type" which frees up all the
 * resources anchored in it (and the cs_halftone structure
 * itself). In case of a continuation, cs_halftone goes onto
 * the estack as an object. Should an error occur within the
 * continuation, the standard error handler will free it for
 * us.
 * If everything runs to completion the cs_halftone structure
 * gets anchored in the current graphic state in all other
 * cases the current graphic state is left undisturbed.
 */


static int
setscreen_prim(ee)
    struct execution_environment *ee;
{
    struct object *freq;
    struct object *angl;
    struct object *proc;
    REF cht;
    HALFTONE ht;
    enum error_type err;
    int jump_new;
    float frequency, tmp1, tmp2;

    /* frequency angle proc => - */

    jump_new = 0;

    check_ostackunderflow(3);
    freq = ee->ostack_ptr-3;
    angl = ee->ostack_ptr-2;
    proc = ee->ostack_ptr-1;

    cht = pnew(NO_POOL, cs_halftone_type, 0);

    if ((ht = (HALFTONE) entity_addr(cht)) == NULL) {
	declare_error(VMerror);
    }

    /*
     * The test for frequency == 0 is for backwards compatibility
     * with OWV2.  In this case, the default device screening is set.
     */
    object_to_double(freq, frequency);

    if( proc->type == dictionary_type ) {
	err = sethalftone(ee, proc, cht, & jump_new);
    } else if( proc->type == null_type || frequency == 0.0 ) {
	setdefault(ee, & cht);
        object_decref( freq );
        object_decref( angl );
        object_decref( proc );
        adj_ostack(-3);
	JUMP_OLD;
    } else {
	err = setscreen_start(ee, freq, angl, proc, 0, cht,
						&jump_new, &tmp1, &tmp2);
    }

    if( err != no_error_code ) {
	decref(cht);
	handle_error(ee, err);
	JUMP_NEW;
    }

    /*
     * if we called sethalftone earlier, freq and angl were not tested,
     * they may be REF objects, therefore we a object_decref here
     */
    object_decref( freq );
    object_decref( angl );
    ht->SpotFunction = *proc;
    adj_ostack(-3);

    if( jump_new ) {
	JUMP_NEW;
    } else {
	JUMP_OLD;
    }
} /* end of setscreen_prim */


static int
sethalftone_prim(ee)
    struct execution_environment *ee;
{
    struct object *obj;

    REF cht;
    HALFTONE ht;
    enum error_type err;
    int jump_new = 0;

    /* dict => - */

    check_ostackunderflow(1);
    obj = ee->ostack_ptr-1;

    cht = pnew(NO_POOL, cs_halftone_type, 0);

    if ((ht = (HALFTONE) entity_addr(cht)) == NULL) {
	declare_error(VMerror);
    }

    if (obj->type == null_type) {
	setdefault(ee, & cht);
        adj_ostack(-1);
	JUMP_OLD;
    } else if( obj->type == dictionary_type ) {
	err = sethalftone(ee, obj, cht, & jump_new);
    } else {
	err = typecheck_error_code;
    }

    if( err != no_error_code ) {
	decref(cht);
	handle_error(ee, err);
	JUMP_NEW;
    }

    ht->SpotFunction = *obj;
    adj_ostack(-1);

    if (jump_new) {
	JUMP_NEW;
    } else {
	JUMP_OLD;
    }
} /* end of sethalftone_prim */


static int
currentscreen_prim(ee)
    struct execution_environment *ee;
{
    HALFTONE ht;

    /* - currentscreen => freq angl proc */

    check_ostackoverflow(3);

    ht = (HALFTONE) entity_addr(gc_ref(ee->gontext)->halftone);

    if (ht == NULL) {
	set_real_object(ee->ostack_ptr, 60.);
	set_real_object(ee->ostack_ptr+1, 0.);
	clear_object(ee->ostack_ptr+2);
    } else {
        assert(ht->type == cs_halftone_type);
        set_real_object(ee->ostack_ptr, ht->frequency);
        set_real_object(ee->ostack_ptr+1, ht->angle);
        *(ee->ostack_ptr+2) = ht->SpotFunction;
        object_incref(ee->ostack_ptr+2);
    }
    adj_ostack(3);
    JUMP_OLD;
} /* end of currentscreen_prim */


static int
currenthalftone_prim(ee)
    struct execution_environment *ee;
{
    HALFTONE ht;

    /* - currenthalftone => halftone */

    check_ostackoverflow(1);

    ht = (HALFTONE) entity_addr(gc_ref(ee->gontext)->halftone);

    if (ht == NULL) {
    	clear_object( ee->ostack_ptr );
    	adj_ostack(1);
	JUMP_OLD;
    }
    assert(ht->type == cs_halftone_type);

    if( ht->SpotFunction.type != dictionary_type ) {
	clear_object( ee->ostack_ptr );
    } else {
        *ee->ostack_ptr = ht->SpotFunction;
        object_incref(ee->ostack_ptr);
    }
    adj_ostack(1);
    JUMP_OLD;
} /* end of currenthalftone_prim */


static int
statusdict_setscreenconfig_prim(ee)
    struct execution_environment *ee;
{
    struct object *int1, *int2, *str;
    int len;

    /* int int string statusdict_setscreenconfig => int int string */

    check_ostackunderflow(3);

    int1 = ee->ostack_ptr - 3;
    int2 = ee->ostack_ptr - 2;
    str  = ee->ostack_ptr - 1;

    if (int1->type != integer_type || int2->type != integer_type ||
						    !is_string_type(str->type)) {
	declare_error(typecheck);
    }

    len = str->value.substring.length;

    /* special hook to set a new halftone library */
    if (int1->value.integer == 1) {
#ifdef	USE_DYNAMIC_LOADING
	enum error_type err;
	if ((err = setscreen_open_dlib(corpus_of(*str)->corpus.string.chars +
			str->value.substring.start, len)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}

	JUMP_OLD;
#else
	declare_error(undefinedresult);
#endif	/* USE_DYNAMIC_LOADING */
    }

#ifdef	USE_DYNAMIC_LOADING
    if (htlib[HALFTONE_CONFIG].dl_addr == NULL) {
	enum error_type err;
	if ((err = setscreen_open_dlib(HALFTONE_DEFAULT_DLIB,
				HALFTONE_DEFAULT_DLIB_LEN)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
    }
#endif	/* USE_DYNAMIC_LOADING */

    if (!htlib[HALFTONE_CONFIG].dl_addr(&int1->value.integer,
		&int2->value.integer, corpus_of(*str)->corpus.string.chars +
		str->value.substring.start, &len)) {
	declare_error(undefinedresult);
    }

    assert(len <= (int)str->value.substring.length);

    str->value.substring.length = len;

    JUMP_OLD;
} /* end of statusdict_setscreenconfig_prim */


void
initialize_ps_halftone()
{
    define_operator("setscreen", setscreen_prim);
    define_operator("sethalftone", sethalftone_prim);
    define_operator("currentscreen", currentscreen_prim);
    define_operator("currenthalftone", currenthalftone_prim);
    define_operator("statusdict_setscreenconfig", statusdict_setscreenconfig_prim);
    define_debug_operator(".setscreen_cont", setscreen_cont);

    HalftoneType = new_name_from_str("HalftoneType");
    Frequency = new_name_from_str("Frequency");
    Angle = new_name_from_str("Angle");
    SpotFunction = new_name_from_str("SpotFunction");
    HalftoneLevels = new_name_from_str("HalftoneLevels");
    TransferFunction = new_name_from_str("TransferFunction");
    Width = new_name_from_str("Width");
    Height = new_name_from_str("Height");
    Thresholds = new_name_from_str("Thresholds");
    AccurateScreens = new_name_from_str("AccurateScreens");
    ActualFrequency = new_name_from_str("ActualFrequency");
    ActualAngle = new_name_from_str("ActualAngle");
} /* end of initialize_ps_halftone */


static enum error_type
sethalftone(ee, htd, cht, jptr)
    struct execution_environment * ee;
    struct object * htd;
    REF cht;
    int * jptr;
{
    DICT * d;
    struct object * htt;
    HALFTONE ht;
    enum error_type err;

    ht = (HALFTONE) entity_addr(cht);
    assert( ht != NULL );
    err = no_error_code;

    d	= dict_of(*htd);
    htt	= FindObjectInDict(HalftoneType, d);

    if( (htt == NULL) || (htt->type != integer_type) ) {
	return(typecheck_error_code);
    }

    switch(htt->value.integer) {
	case 1: {
	    /* HalftoneType == 1 */
	    struct object    * freq;
	    struct object    * angl;
	    struct object    * proc;
	    struct object    * accurate;
	    int		aflag;
	    float Afreq;
	    float Aangl;

    	    if( (freq = FindObjectInDict(Frequency, d)) == NULL) {
		return(typecheck_error_code);
	    }
    	    if( (angl = FindObjectInDict(Angle, d)) == NULL) {
		return(typecheck_error_code);
	    }
    	    if( (proc = FindObjectInDict(SpotFunction, d)) == NULL) {
		return(typecheck_error_code);
	    }
    	    if( (accurate = FindObjectInDict(AccurateScreens, d)) ==
									NULL) {
		/* AccurateScreens is not defined, used old screening */
		aflag	= 0;
	    } else {
		/* AccurateScreens is defined, check type */
    		if (accurate->type != boolean_type) {
		    return(typecheck_error_code);
		}
		if ( accurate->value.boolean ) {
		    aflag = 1;
		} else {
		    aflag = 0;
		}
	    }
	    err = setscreen_start(ee, freq, angl, proc, aflag, cht, jptr,
							    &Afreq, &Aangl);

	    if( err == no_error_code ) {
    	    	if( (freq = FindObjectInDict(ActualFrequency, d)) !=
									NULL) {
			object_decref( freq );
			set_real_object(freq, Afreq);
	    	}
    	    	if( (angl = FindObjectInDict(ActualAngle, d)) != NULL) {
			object_decref( angl );
			set_real_object(angl, Aangl);
	    	}
	    }
	}
	break;
	case 3: {
	    /* HalftoneType == 3 */
	    struct object	* width;
	    struct object	* height;
	    struct object	* thresholds;

    	    if( (width = FindObjectInDict(Width, d)) == NULL) {
		return(typecheck_error_code);
	    }
    	    if( (height = FindObjectInDict(Height, d)) == NULL) {
		return(typecheck_error_code);
	    }
    	    if( (thresholds = FindObjectInDict(Thresholds, d)) == NULL) {
		return(typecheck_error_code);
	    }
	    err = setthreshold(ee, width, height, thresholds, cht);
	}
	break;
	default:
	    err = rangecheck_error_code;
	break;
    }
    ht->frequency = 60.;
    ht->angle = 0.;
    return( err );
} /* end of sethalftone */


static enum error_type
setthreshold(ee, width, height, thresholds, cht)
    struct execution_environment * ee;
    struct object * width;
    struct object * height;
    struct object * thresholds;
    REF cht;
{
    unsigned int w;
    unsigned int h;
    unsigned int sz;
    unsigned char * th;
    unsigned char * src;
    HALFTONE ht;
    CONTEXT ctx;
    struct corpus * c;
    GRAPHICS_CONTEXT gc;

    ht = (HALFTONE) entity_addr(cht);
    assert(ht != NULL);

    if( width->type != integer_type || height->type != integer_type ||
 	!is_string_type(thresholds->type) ) {
	return(typecheck_error_code);
    }
    w = width->value.integer;
    h = height->value.integer;
    sz = w*h;

    if( (w<=0) || (h<=0) || (thresholds->value.substring.length != sz) ) {
	return(undefinedresult_error_code);
    }
    if ((th = palloc(NO_POOL, sz)) == NULL) {
	return(VMerror_error_code);
    }
    if ((ht->sht = Create_Halftone(NULL, 0)) == NULL) {
	pfree(th);
	return(VMerror_error_code);
    }
    Set_Halftone(ht->sht, HT_THRESHOLD, th);
    Set_Halftone(ht->sht, HT_WIDTH, w);
    Set_Halftone(ht->sht, HT_HEIGHT, h);
    Set_Halftone(ht->sht, HT_OFFSET, 0);

    c = corpus_of(*thresholds);
    src = c->corpus.string.chars + thresholds->value.substring.start;
    xnewscopy(th, src, sz);

    gc = gc_ref(ee->gontext);

    if (!is_ref_zero(gc->halftone)) {
	decref(gc->halftone);
    }
    gc->halftone = cht;
    ctx = gc_get_context((GRAPHICS_CONTEXT) entity_addr(ee->gontext));
    assert(ctx != NULL);
    Set_Context(ctx, CTX_HALFTONE, ht->sht);
    return( no_error_code );
} /* end of setthresholds */



static void
setdefault(ee, cht)
    struct execution_environment * ee;
    REF * cht;
{
    CONTEXT ctx;
    GRAPHICS_CONTEXT gc;
    
    gc = gc_ref(ee->gontext);

    if (!is_ref_zero(gc->halftone)) {
	decref(gc->halftone);
    }   
    zero_ref(gc->halftone);
    ctx = gc_get_context((GRAPHICS_CONTEXT) entity_addr(ee->gontext));
    Set_Context(ctx, CTX_HALFTONE, NULL);
    decref(*cht);
} /* end of setdefault */



static enum error_type
setscreen_start(ee, freq, angl, proc, aflag, cht, jptr, Afreq, Aangl)
    struct execution_environment *ee;
    struct object *freq;
    struct object *angl;
    struct object *proc;
    int aflag;
    REF cht;
    int * jptr;
    float * Afreq;
    float * Aangl;
{
    float angle, frequency;
    HALFTONE ht;
    long size;
    unsigned char *th;
    RMATRIX * tr;
    float xres, yres;

    /*
     * proc is pushed on estack in setscreen_cont
     * check is done here instead for efficiency
     */
    check_estackoverflow(2);

    ht = (HALFTONE) entity_addr(cht);
    assert( ht != NULL );

    object_to_double(freq, frequency);

    if (frequency <= 0.0) {
	return(undefinedresult_error_code);
    }

    object_to_double(angl, angle);

    /* REDBOOK COMPLIANCE: setscreen proc->type == executable proc */
    /* Adobe does not do any checks on the proc->type, so won't we. */

    tr = cs_defaultmatrix(cs_currentcanvas(ee->gontext));
#ifndef MAX
#define MAX(a,b) (((a)>(b))?(a):(b))
#endif
    /* if the *canvas itself* has been rotated, the necessary */
    /* resolution information is in the 0,1&1,0 spots in the matrix */
    xres = MAX(fabs((*tr)[0][0]),fabs((*tr)[0][1])) * 72.0;
    yres = MAX(fabs((*tr)[1][1]),fabs((*tr)[1][0])) * 72.0;

    ht->frequency = frequency;
    ht->angle = angle; /* in degree */

#ifdef	USE_DYNAMIC_LOADING
    if (htlib[HALFTONE_INIT].dl_addr == 0) {
	enum error_type err;
	if ((err = setscreen_open_dlib(HALFTONE_DEFAULT_DLIB,
			    HALFTONE_DEFAULT_DLIB_LEN)) != no_error_code) {
	    return(err);
	}
    }
#endif	/* USE_DYNAMIC_LOADING */

    if (!htlib[HALFTONE_INIT].dl_addr(aflag, xres, yres, &frequency, &angle,
							    &size, &ht->env)) {
	return(VMerror_error_code);
    }

    assert(size > 0);
    assert(ht->env != NULL);

    *Afreq = frequency;
    *Aangl = angle;

    if ((th = palloc(NO_POOL, size)) == NULL) {
	return(VMerror_error_code);
    }
    if ((ht->sht = Create_Halftone(NULL, 0)) == NULL) {
	pfree(th);
	return(VMerror_error_code);
    }
    Set_Halftone(ht->sht, HT_THRESHOLD, th);
    (void) htlib[HALFTONE_SET_THRESHOLD].dl_addr(ht->env, th);

    estack_p = setscreen_cont;
    estack_cnt = 2;
    set_object_from_ref(& estack_ob1, cht);
    assert( estack_ob1.type == cs_halftone_type );
    estack_ob2 = *proc;
    object_incref( & estack_ob2 );
    *jptr = 1;
    return(no_error_code);
} /* end of setscreen_start */


int
setscreen_cont(ee)
    struct execution_environment *ee;
{
    struct object *obj;
    HALFTONE ht;
    float xcoord, ycoord;
    float result;
    struct object * proc;

    CHECK_FOR_TIMEOUT;

    assert( (estack_cnt == 2) || (estack_cnt == 3) );
    ht = (HALFTONE) entity_addr( getref(& estack_ob1) );
    assert(ht != NULL);

    if( estack_cnt == 3 ) {
	obj = ee->ostack_ptr - 1;

	object_to_double(obj, result);

	if (result <= -1.1 || result >= 1.1) {
	    declare_error(rangecheck);
	}
	else if (result < -1.0)
	    result = -1.0;
	else if (result > 1.0)
	    result = 1.0;

	adj_ostack(-1);

	if (!htlib[HALFTONE_SPOT].dl_addr(ht->env, result)) {
	    setscreen_exit(ee);
	    JUMP_OLD;
	}
    } else {
	estack_cnt = 3;
	clear_object( & estack_ob3);
    }

    (void) htlib[HALFTONE_GET_COORDS].dl_addr(ht->env, &xcoord, &ycoord);

    check_ostackoverflow(2);
    set_real_object(ee->ostack_ptr + 1, ycoord);
    set_real_object(ee->ostack_ptr, xcoord);
    adj_ostack(2);

    proc = &estack_ob2;
    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
}


static int
setscreen_exit(ee)
    struct execution_environment *ee;
{
    HALFTONE ht;
    CONTEXT ctx;
    GRAPHICS_CONTEXT gc = gc_ref(ee->gontext);
    unsigned long width, height, offset;
    unsigned char *threshold;

    ht = (HALFTONE) entity_addr( getref(& estack_ob1) );
    assert(ht != NULL);

    (void) htlib[HALFTONE_GET_THRESHOLD].dl_addr(ht->env, &threshold,
						    &width, &height, &offset);
    setscreen_free_environment(ht->env);
    ht->env = NULL;

    Set_Halftone(ht->sht, HT_WIDTH, width);
    Set_Halftone(ht->sht, HT_HEIGHT, height);
    Set_Halftone(ht->sht, HT_OFFSET, offset);

    if (!is_ref_zero(gc->halftone)) {
	decref(gc->halftone);
    }
    gc->halftone = getref(& estack_ob1);
    object_decref( & estack_ob2 );

    ctx = gc_get_context((GRAPHICS_CONTEXT) entity_addr(ee->gontext));
    assert(ctx != NULL);
    Set_Context(ctx, CTX_HALFTONE, ht->sht);
}


setscreen_free_environment(env)
    void *env;
{
    (void) htlib[HALFTONE_FREE_ENVIRONMENT].dl_addr(env);
}

#ifdef	USE_DYNAMIC_LOADING
/*
 * Map the halftone library into the address space.
 * Set all the interface routine addresses in htlib.
 *
 * Return no_error_code if open was successful or if the currently
 * opened library is the same as the one requested, else return 
 * error type (VMerror or undefinedfilename).
 */
static enum error_type
setscreen_open_dlib(name, len)
    char *name;
    int len;
{
    register struct dlpair *s, *d;
    register void *dlib;
    register char *cp;
    struct dlpair dtbl[HALFTONE_LAST_FUNC+1];
    static void *halftone_dlib_handle;
    static char *halftone_dlib_name;
    extern void *osi_dlopen();
    extern int osi_dlclose();
    extern caddr_t *osi_dlsym();

    if (halftone_dlib_name && !memcmp(halftone_dlib_name, name, len))
	return no_error_code;		/* same lib name as current library */

    if ((cp = (char *) palloc(NO_POOL, len + 1)) == NULL) {
	return VMerror_error_code;	/* make sure we can alloc new name */
    }

    xnewscopy(cp, name, len);
    cp[len] = '\0';

    if ((dlib = osi_dlopen(cp, 1)) == NULL) {	/* open of new lib failed */
	pfree(cp);
	return undefinedfilename_error_code;
    }

    for (s=dtbl, d=htlib; d<=&htlib[HALFTONE_LAST_FUNC]; s++, d++) {
	if ((s->dl_addr = (int (*)()) osi_dlsym(dlib, d->dl_sym)) == NULL) {
	    (void) osi_dlclose(dlib);
	    pfree(cp);
	    return VMerror_error_code;
	}
    }

    /*
     * No errors have occurred and the library is mapped in.
     * Fill in the halftone dispatch table and update the
     * current dlib pointers.
     */
    for (s=dtbl, d=htlib; d<=&htlib[HALFTONE_LAST_FUNC]; s++, d++)
	d->dl_addr = s->dl_addr;

    if (halftone_dlib_handle)
	(void) osi_dlclose(halftone_dlib_handle);

    if (halftone_dlib_name)
	pfree(halftone_dlib_name);

    halftone_dlib_handle = dlib;
    halftone_dlib_name = cp;

    return no_error_code;
}
#endif	/* USE_DYNAMIC_LOADING */
