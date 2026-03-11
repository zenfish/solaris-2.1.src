#ident "@(#)ps_time.c	1.12 91/07/06 LIBNEWS SMI"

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

/* Copy time out of a PS array into one of these for simplicity */
typedef struct TempTime {
    int secs;
    int usecs;
} TempTime;

static
normalizetimeval(time)
    register TempTime *time;
{
    register int secs, usecs;
    register int carry;

    secs = time->secs;
    usecs = time->usecs;

    if (usecs >= 1000000 || usecs <= -1000000) {
	carry = usecs / 1000000;
	secs += carry;
	usecs -= carry * 1000000;
    }


    if (secs < 0 && usecs > 0) {
	secs += 1;		/* Borrow */
	usecs -= 1000000;
    }
    else if (secs > 0 && usecs < 0) {
	secs -= 1;		/* Borrow */
	usecs += 1000000;
    }

    time->secs = secs;
    time->usecs = usecs;
}

/*
 * cmptimeval is similar to CompareTimeStamp, but there is no fuzzycmp.
 * The input times are normalized as a by-product of this call.
 */
static int
cmptimeval(t1, t2)
    register TempTime *t1;
    register TempTime *t2;
{
    register int res;

    normalizetimeval(t1);
    normalizetimeval(t2);

    if (t1->secs > t2->secs)
	return LATER;
    if (t1->secs < t2->secs)
	return EARLIER;
    if (t1->usecs > t2->usecs)
	return LATER;
    if (t1->usecs < t2->usecs)
	return EARLIER;
    return SAMETIME;
}

/*
 * Utility normally called from operators that take in a time
 * increment. If the time increment is less than zero, return zero,
 * otherwise return the normalized input time.
 */
TimeStamp
NormalizeTimeStamp(s, u)
    int s;
    int u;
{
    TempTime t;
    TempTime zero;
    TimeStamp ret;

    t.secs = s;
    t.usecs = u;

    zero.secs = zero.usecs = 0;
    if (cmptimeval(&t, &zero) == EARLIER)
	return time_0;

    ret.wsec = t.secs;		/* t was normalized in cmptimeval */
    ret.fuzzycmp = 0;
    ret.fsec = t.usecs;
    return ret;
}


/* Put intermediate representation of time back into a PS array for output */
static void
puttimeval(t, res)
    register TempTime *t;
    register struct object *res;
{
    register struct object *r;

    r = &corpus_of(*res)->corpus.array.objects[res->value.subarray.start];

    object_decref(&r[0]);
    object_decref(&r[1]);

    set_integer_object(&r[0], t->secs);
    set_integer_object(&r[1], t->usecs);
}

/* Given a PS array, return a temporary representation of time */
static TempTime
gettimeval(o)
    register struct object *o;
{
    TempTime ret;
    register struct object *a;

    a = &corpus_of(*o)->corpus.array.objects[o->value.subarray.start];
    ret.secs =  a[0].value.integer;
    ret.usecs = a[1].value.integer;
    return ret;
}

static enum error_type
validateresobj(res)
    register struct object *res;
{
    if (!is_array_type(res->type))
	return typecheck_error_code;

    if(res->value.subarray.length != 2)
	return rangecheck_error_code;

    return no_error_code;
}


static int
addtimeval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *tob1, *tob2, *resob;
    TempTime t1, t2;
    enum error_type err;

    check_ostackunderflow(3);

    tob1 =  &ee->ostack_ptr[-3];
    tob2 =  &ee->ostack_ptr[-2];
    resob = &ee->ostack_ptr[-1];

    if ((err = ValidateTimeObj(tob1, FALSE)) != no_error_code
        	|| (err = ValidateTimeObj(tob2, FALSE)) != no_error_code) {
	handle_error(ee,err);
	JUMP_NEW;
    }

    if ((err = validateresobj(resob)) != no_error_code) {
	handle_error(ee,err);
	JUMP_NEW;
    }

    t1 = gettimeval(tob1);
    t2 = gettimeval(tob2);

    t1.secs +=  t2.secs;	/* Put results back into t1 */
    t1.usecs += t2.usecs;

    normalizetimeval(&t1);
    puttimeval(&t1, resob);

    object_decref(tob1);
    object_decref(tob2);
    *tob1 = *resob;
    adj_ostack(-2);

    JUMP_OLD;
}


static int
subtimeval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *tob1, *tob2, *resob;
    TempTime t1, t2;
    enum error_type err;

    check_ostackunderflow(3);

    tob1 =  &ee->ostack_ptr[-3];
    tob2 =  &ee->ostack_ptr[-2];
    resob = &ee->ostack_ptr[-1];

    if ((err = ValidateTimeObj(tob1, FALSE)) != no_error_code
        	|| (err = ValidateTimeObj(tob2, FALSE)) != no_error_code) {
	handle_error(ee,err);
	JUMP_NEW;
    }

    if ((err = validateresobj(resob)) != no_error_code) {
	handle_error(ee,err);
	JUMP_NEW;
    }

    t1 = gettimeval(tob1);
    t2 = gettimeval(tob2);

    t1.secs -=  t2.secs;       /* Put results back into t1 */
    t1.usecs -= t2.usecs;

    normalizetimeval(&t1);
    puttimeval(&t1, resob);

    object_decref(tob1);
    object_decref(tob2);
    *tob1 = *resob;
    adj_ostack(-2);

    JUMP_OLD;
}


static int
cmptimeval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *tob1, *tob2;
    register int res;
    TempTime t1, t2;
    enum error_type err;

    check_ostackunderflow(2);

    tob1 = &ee->ostack_ptr[-2];
    tob2 = &ee->ostack_ptr[-1];

    if ((err = ValidateTimeObj(tob1, FALSE)) != no_error_code
        	|| (err = ValidateTimeObj(tob2, FALSE)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    t1 = gettimeval(tob1);
    t2 = gettimeval(tob2);

    res = cmptimeval(&t1, &t2);

    object_decref(tob1);
    object_decref(tob2);
    set_integer_object(tob1, res);
    adj_ostack(-1);

    JUMP_OLD;
}


static int
storetimeval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *secob, *usecob, *res;
    TempTime t;
    int argc;
    enum error_type err;

    check_ostackunderflow(2);

    usecob = &ee->ostack_ptr[-2];
    res =    &ee->ostack_ptr[-1];

    if((err = validateresobj(res)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW
    }

    if (usecob->type == real_type) {
	argc = 2;
	t.secs = (int)usecob->value.real;	/* The whole part */
	t.usecs = (usecob->value.real - t.secs) * 1000000;
    }
    else {
	argc = 3;
        check_ostackunderflow(3);
        secob =  &ee->ostack_ptr[-3];
        if (secob->type != integer_type || usecob->type != integer_type) {
	    declare_error(typecheck);
        }
        t.secs =  secob->value.integer;
        t.usecs = usecob->value.integer;
    }


    normalizetimeval(&t);

    puttimeval(&t, res);
    ee->ostack_ptr[-argc] = *res;

    adj_ostack(-(argc-1));
    JUMP_OLD;
}


static int
timeval_prim(ee)
    register struct execution_environment *ee;
{
    struct object newobj;
    enum error_type err;

    check_ostackoverflow(1);

    if ((err = TimeStampToTimeObj(&newobj, &time_0)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    ee->ostack_ptr[0] = newobj;
    adj_ostack(1);
    JUMP_OLD;
}

xtoservertime_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *t;
    TimeStamp ts;
    enum error_type err;

    check_ostackunderflow(1); 

    t = &ee->ostack_ptr[-1];

    if (t->type != integer_type) {
        declare_error(typecheck);
    }

    ts = ClientTimeToServerTime(t->value.integer);
    err = TimeStampToTimeObj(t, &ts);

    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    JUMP_OLD;
}


servertoxtime_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *t;
    register int i;
    TimeStamp ts;
    enum error_type err;

    check_ostackunderflow(1);

    t = &ee->ostack_ptr[-1];

    if ((err = ValidateTimeObj(t, FALSE) != no_error_code) != no_error_code) {
    	handle_error(ee, err);
    	JUMP_NEW;
    }

    ts = TimeObjToTimeStamp(t);	/* Probably not necessary to normalize */
    i = TSTOMILLI(ts);

    set_integer_object(t, i);
    JUMP_OLD
}

initialize_ps_time()
{
    assert(EARLIER == -1 && SAMETIME == 0 && LATER == 1);
}

dno_ps_time(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("addtimeval", addtimeval_prim, NeWSPackage);
    define_package_operator("subtimeval", subtimeval_prim, NeWSPackage);
    define_package_operator("cmptimeval", cmptimeval_prim, NeWSPackage);
    define_package_operator("storetimeval", storetimeval_prim, NeWSPackage);
    define_package_operator("timeval", timeval_prim, NeWSPackage);
    define_package_operator("xtoservertime", xtoservertime_prim, NeWSPackage);
    define_package_operator("servertoxtime", servertoxtime_prim, NeWSPackage);
}
