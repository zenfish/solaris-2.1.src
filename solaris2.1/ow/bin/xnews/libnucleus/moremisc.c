#ident "@(#)moremisc.c	24.7 91/01/06 LIBNUCLEUS SMI"


/*
 * Copyright (c) 1987, 1990 by Sun Microsystems, Inc.
 */


#include <math.h>
#include <values.h>

#include <server/server.h>
#include <portable/portable.h>
#include <NeWS/PostScript.h>


/* Load a fract matrix from a PS array object. */

enum error_type
load_frmatrix_from_array (matrix, array_object)
  fract matrix[];
  register struct object* array_object;
{
    register struct corpus* b = corpus_of (*array_object);
    register int i = 6;
    register struct object* p;

    assert (is_array_type(array_object->type) || is_packedarray_type(array_object->type));
    assert (array_object->value.subarray.length == 6);

    /* REMIND: is the array_object array ever going to be packed? */
    if (ispacked_array_corpus(b))
        (void) unpack(b, FALSE);

    p = &b->corpus.array.objects[array_object->value.subarray.start];
    while (i-- > 0)
	switch (p[i].type) {
	case integer_type:
	    matrix[i] = fracti(p[i].value.integer);
	    break;

	  case real_type:
	    matrix[i] = fractf(p[i].value.real);
	    break;

	  default:
	    return typecheck_error_code;
	}
    return no_error_code;
}    


/* Load a float matrix from a PS array object. */

enum error_type
load_flmatrix_from_array (matrix, array_object)
  float matrix[];
  register struct object* array_object;
{
    register struct corpus* b = corpus_of (*array_object);
    register int i = 6;
    register struct object* p;

    assert (is_array_type(array_object->type) || is_packedarray_type(array_object->type));
    assert (array_object->value.subarray.length == 6);

    /* REMIND: is the array_object array ever going to be packed? */
    if (ispacked_array_corpus(b))
        (void) unpack(b, FALSE);

    p = &b->corpus.array.objects[array_object->value.subarray.start];
    while (i-- > 0)
	switch (p[i].type) {
	  case integer_type:
	    matrix[i] = p[i].value.integer;
	    break;

	  case real_type:
	    matrix[i] = p[i].value.real;
	    break;

	  default:
	    return typecheck_error_code;
	}
    return no_error_code;
}    


/* Load a PS array object from a float matrix. */

void
load_array_from_flmatrix (array, matrix)
    register struct object* array;
    float matrix[];
{
    register int i = 6;

    while (i-- > 0)
        array[i].value.real = matrix[i];
}


void
initialize_moremisc()
{
}
