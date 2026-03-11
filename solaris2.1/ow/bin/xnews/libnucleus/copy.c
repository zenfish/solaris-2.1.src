#ident "@(#)copy.c	24.16 92/01/27 LIBNUCLEUS SMI"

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
#include <palloc/memaccount.h>

extern unsigned	core_family;
extern struct saveset *current_savelog;  /* The savelog attached to the
					  * current process, if it's in use */


/* A[i,] <- B */
enum error_type
array_copy(A, i, B)
    register struct object *A;
    register int            i;
    register struct object *B;
{
    struct corpus    *a = corpus_of(*A);
    struct corpus    *b = corpus_of(*B);
    IntBackPtr		*has_backptr;
    register struct object *oldB_array = 0; /* For speed, keep old B array */
    register int	    oldB_size;
    struct object *start_A;

    if (i < 0
	|| (i + (int)B->value.substring.length)
			> (int)A->value.substring.length) {
	return rangecheck_error_code;
    }

    assert(!is_packedarray_type(A->type));
    if (is_array_type(A->type)) {
        struct object *ai;
        struct object *bi;

        /* If B is packed, unpack it */
        if (ispacked_array_corpus(b)) {
	    oldB_size  = b->corpus.array.packed_size;
            oldB_array = unpack(b, TRUE); /* Save old packed array */
	}
        start_A = &a->corpus.array.objects[A->value.substring.start];
        ai = &a->corpus.array.objects[A->value.substring.start+i];
        bi = &b->corpus.array.objects[B->value.substring.start];
	has_backptr = a->corpus.array.interest_backptr;

	/*
	 * In order to handle copying of overlapping intervals on the
	 * same array, incref all of b first, then decref all of a.
	 */
	i = B->value.substring.length;	/* REDEF of i */
	if (has_backptr && a != b) {
	    while (--i >= 0) {
		object_incref(&bi[i]);
		addInterestObj(has_backptr, &bi[i]);
	    }
	} else {
	    while (--i >= 0) 
	        object_incref(&bi[i]);
	}
	i = B->value.substring.length;	/* Reset i */
	if (has_backptr && a != b) {
	    struct object old;
	    while (--i >= 0) {
		old = ai[i];
		if (current_savelog) {
		    struct object index;
		    int current_loc;

		    current_loc = &ai[i] - start_A;
		    set_integer_object(&index, current_loc);
		    add_saveset(current_process, &index, &old, A);
		} 
		clear_object(&ai[i]);
		deleteInterestObj(has_backptr, &old);
		DECREF(getref(&old));
	    }
	} else {
	    while (--i >= 0) {
		if (current_savelog) {
		    struct object index;
		    int current_loc;

		    current_loc = &ai[i] - start_A;
		    set_integer_object(&index, current_loc);
		    add_saveset(current_process, &index, &ai[i], A);
		} 
	        DECREF(getref(&ai[i]));
	    }
	}
	/* Now move the objects */
	xnewscopy((char *)ai,
	       (char *)bi,
	       (int)B->value.substring.length * sizeof (struct object));
        /* If either array was unpacked, then repack it */
        if (oldB_array) {       /* Non-zero if B was packed */
            pfree(b->corpus.array.objects);      /* free the unpacked array */
            b->corpus.array.objects = oldB_array;/* restore the packed array  */
	    set_packed_array_size(b, oldB_size); /* Indicate packed array */
        }
	if (has_backptr)
	    refreshWinTree();
    } else {			/* string type */
	xnewscopy((char *)&a->corpus.string.chars[A->value.substring.start + i],
	       (char *)&b->corpus.string.chars[B->value.substring.start],
	       (int)B->value.substring.length);
    }
    return no_error_code;
}


/* E1 E2  ->  E2 */
enum error_type
event_copy(dst, src)
    REF  *src;
    REF  *dst;
{
    register struct corpus *e1 = corpus_of(*src);
    register struct corpus *e2 = corpus_of(*dst);

    if (e2->corpus.event.is_interest || e2->corpus.event.is_queued)
	return invalidaccess_error_code;
    event_dec_refs(dst);
    corpus_copy(event, e2, e1);
    zero_ref(e2->corpus.event.next);
    e2->corpus.event.is_interest = 0;
    e2->corpus.event.is_queued = 0;
    event_inc_refs(dst);
    return no_error_code;
}


void
initialize_copy()
{
}
