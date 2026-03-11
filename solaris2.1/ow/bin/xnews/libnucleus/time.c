#ident "@(#)time.c	1.13 91/07/07 LIBNUCLEUS SMI"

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
#include <nucleus/time.h>

/*
 * REMIND: should be consts when ANSI compiler is available (remind in time.h)
 */

/*
 * distant future time must have high bit off so that sign is not
 * propogated when timestamp to timeval assignments are made.
 */

/* TimeStamp time_longTimeOut = {xxx, xxx};	OS dependent, see sunosi.h */

TimeStamp time_0 = 		{ 0, 0,      0};
TimeStamp time_1msec =		{ 0, 0,   1000};
TimeStamp time_halfsec = 	{ 0, 0, 500000};
TimeStamp time_10secs =		{10, 0,      0};

enum error_type
ValidateTimeObj(time, RangeCheckTime)
    register struct object *time;
    int RangeCheckTime;
{

    register struct object *t;

    if (!is_array_type(time->type))
	return typecheck_error_code;

    if (time->value.subarray.length != 2)
	return rangecheck_error_code;

    t = &corpus_of(*time)->corpus.array.objects[time->value.subarray.start];

    if (t[0].type != integer_type || t[1].type != integer_type)
	return typecheck_error_code;
    
    /* Be strict, e.g. if a timeval is being put into an event. */ 
    if (RangeCheckTime == TRUE) {
	if (t[0].value.integer < 0
		|| t[1].value.integer < 0
		|| t[1].value.integer >= FSEC_PER_WSEC)
	return rangecheck_error_code;
    }

    return no_error_code;
}


TimeStamp
AddTimeStamps(t1, t2)
    register TimeStamp *t1, *t2;
{
    register unsigned long fsec, carry;
    TimeStamp ret;

    /*
    assert(t1->fsec < FSEC_PER_WSEC); 
    assert(t2->fsec < FSEC_PER_WSEC); 
    */

    fsec = t1->fsec + t2->fsec;
    carry = fsec / FSEC_PER_WSEC;

    ret.wsec = t1->wsec + t2->wsec + carry;
    ret.fuzzycmp = t1->fuzzycmp | t2->fuzzycmp;
    ret.fsec = (carry > 0) ? (fsec - carry * FSEC_PER_WSEC) : fsec;

    return ret;
}

TimeStamp
SubTimeStamps(t1, t2)
    register TimeStamp *t1, *t2;
{
    TimeStamp ret;

    assert(t1->fsec < FSEC_PER_WSEC); 
    assert(t2->fsec < FSEC_PER_WSEC); 

#ifdef DEBUG
    if (t1->wsec == t2->wsec) {
	assert(t1->fsec >= t2->fsec);
    }
#endif
    assert (t1->wsec >= t2->wsec);
    assert(t1->fsec < FSEC_PER_WSEC && t2->fsec < FSEC_PER_WSEC);

    ret.wsec = t1->wsec - t2->wsec;
    ret.fsec = t1->fsec;

    if (t2->fsec > t1->fsec) {
	ret.wsec -= 1;
	ret.fsec += FSEC_PER_WSEC;
    }

    ret.fsec -= t2->fsec;

    ret.fuzzycmp = t1->fuzzycmp | t2->fuzzycmp;

    assert(ret.fsec < FSEC_PER_WSEC);

    return ret;
}

enum error_type
TimeStampToTimeObj(to, from)
    register struct object *to;
    register TimeStamp *from;
{

    register struct object *t;

    if (new_composite(current_pool, to, array_type, 2, (char *)NULL) == 0) {
        return VMerror_error_code;
    }

    t = &corpus_of(*to)->corpus.array.objects[0];

    set_integer_object(&t[0], from->wsec);
    set_integer_object(&t[1], from->fsec);

    assert(from->fsec < FSEC_PER_WSEC);

    return no_error_code;
}


TimeStamp
TimeObjToTimeStamp(time)
    register struct object *time;
{
    register struct object *t;

    t = &corpus_of(*time)->corpus.array.objects[time->value.subarray.start];
    return NormalizeTimeStamp(t[0].value.integer, t[1].value.integer);
}


/*
 * Insignificant time expresses that portion of an X11 client's
 * (32 bit) timestamp that has been lost when converted from the server's
 * time representation to that of a 32 bit timestamp.
 * E.g., in the case of Sun OS, this means that 999 microseconds are
 * truncated when a server time stamp is tranformed to a 32 bit unsigned.
 */
#define TIME_TRUNCATION 999
int
CompareTimeStamps(t1, t2)
    register TimeStamp *t1, *t2;
{
    register int diff;

    assert(t1->fsec < FSEC_PER_WSEC && t2->fsec < FSEC_PER_WSEC);

    if (t1->wsec < t2->wsec)
        return EARLIER;

    if (t1->wsec > t2->wsec)
        return LATER;

    /*
     * A fuzzycmp implies the timestamps are equal at the fsec level if
     * (-TIME_TRUNCATION <= (fsec1-fsec2) <= TIME_TRUNCATION)
     * otherwise a direct compare of the fsec values determines results of
     * comparison.
     */
    if (t1->fuzzycmp || t2->fuzzycmp) {
        diff = (int)t1->fsec - (int)t2->fsec;
        if (diff < -TIME_TRUNCATION)
            return EARLIER;
        if (diff > TIME_TRUNCATION)
            return LATER;
        return SAMETIME;
    }

    if (t1->fsec < t2->fsec)
        return EARLIER;

    if (t1->fsec > t2->fsec)
        return LATER;

    return SAMETIME;
}


initialize_time() {
    assert(LATER == 1 && SAMETIME == 0 && EARLIER == -1);
}
