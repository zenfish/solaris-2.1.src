#ifndef _NUCLEUS_COMPILE_H
#define _NUCLEUS_COMPILE_H


#ident "@(#)compile.h	24.4 90/12/07 NUCLEUS SMI"


/*
 * Copyright (c) 1988-1990 by Sun Microsystems, Inc.
 */

/*
 * This header file deals with packed arrays, both packing and peephole
 * optimizations. Peephole optimization group certain object sequences 
 * into a single operation.
 */

/*
* The optimized flag values and indices used in packed arrays for indexing
* the unpacked_object table. 
* THE ORDERING OF THE FOLLOWING LIST IS CRITICAL AS IT MUST CORRESPOND TO THE
* PACKED_INDEX VALUES ESTABLISHED IN COMPILE.C: load_unpack_array().
*/
enum arraycompile_type {
        unpacked_object,	/* Full width struct object */

	/* Packed ints: -1 to +5 */
	packed_neg_one,		/* value must be 1! */
	packed_zero,
	packed_one,
	packed_two,
	packed_three,
	packed_four,
	packed_five,

	/* inlined operators */
	inline_lineto,
	inline_rlineto,
	inline_dup,
	inline_exch,
	inline_add,
	inline_eq,
	inline_pop,

	/* Optimized operator array marker values */
#define FIRST_OPTIMIZED		(int) optimized_ifelse
	optimized_ifelse,	/* Operators compounded with args  */
	optimized_if,
	optimized_pop2,
	optimized_dup_type_k_eq,
	optimized_roll,
	optimized_n_index,
	optimized_k_eq,
	optimized_n_n_roll,

	/* Packed executable and non-executable names */
        packed_name,			/* Non-executable name */
        packed_executable_name,		/* Executable name */

	packed_terminator,
	packed_maximum
};

#define ispacked_integer(i) (i >= -1 && i <= 5)	  /* Packed int value range */

#define ptoi(n)		((n) - 2)	/* Packed int index to int value */

/* unpacked_addr must be large enough to hold ref.entity */

typedef unsigned long unpacked_addr;

/*
 * Macros for manipulating the packed and unpacked representations
 * of things in packed arrays. A packed address is the entity field
 * of a ref or object. This only uniquely defines the address of an
 * entity, leaving out other reference information. We only use this
 * to identify name objects. A packed address is 24 bits, or 3 bytes.
 *
 * A packed object is stored by copying all eight bytes. It isn't
 * actually packed, just misaligned.
 *
 * pack_addr(unsigned char *p, unpacked_addr *a);
 * unpack_addr(unpacked_addr *a, unsigned char *p);
 *
 * pack_object(unsigned char *p, struct object *o);
 * unpack_object(struct object *o, unsigned char *p);
 */

#define sizeof_packed_addr 3
#define sizeof_packed_object sizeof(struct object)

#ifdef LITTLENDIAN

#define pack_addr(p,a) {						\
    register unsigned char *pack_addr_ap = (unsigned char *)(a);	\
    assert(sizeof(*(a)) == 4);						\
    (p)[0] = pack_addr_ap[0];						\
    (p)[1] = pack_addr_ap[1];						\
    (p)[2] = pack_addr_ap[2];						\
    assert(pack_addr_ap[3] == 0);					\
}

#define unpack_addr(a,p) {						\
    register unsigned char *unpack_addr_ap = (unsigned char *)(a);	\
    assert(sizeof(*(a)) == 4);						\
    unpack_addr_ap[0] = (p)[0];						\
    unpack_addr_ap[1] = (p)[1];						\
    unpack_addr_ap[2] = (p)[2];						\
    unpack_addr_ap[3] = 0;						\
}

#else /* LITTLEENDIAN */

#define pack_addr(p,a) {						\
    register unsigned char *pack_addr_ap = (unsigned char *)(a);	\
    assert(sizeof(*(a)) == 4);						\
    assert(pack_addr_ap[0] == 0);					\
    (p)[0] = pack_addr_ap[1];						\
    (p)[1] = pack_addr_ap[2];						\
    (p)[2] = pack_addr_ap[3];						\
}

#define unpack_addr(a,p) {						\
    register unsigned char *unpack_addr_ap = (unsigned char *)(a);	\
    assert(sizeof(*(a)) == 4);						\
    unpack_addr_ap[0] = 0;						\
    unpack_addr_ap[1] = (p)[0];						\
    unpack_addr_ap[2] = (p)[1];						\
    unpack_addr_ap[3] = (p)[2];						\
}

#endif /* LITTLEENDIAN */

#define pack_object(p,o) {						\
    register unsigned char *pack_object_op = (unsigned char *)(o);	\
    assert(sizeof(*(o)) == 8);						\
    (p)[0] = pack_object_op[0];						\
    (p)[1] = pack_object_op[1];						\
    (p)[2] = pack_object_op[2];						\
    (p)[3] = pack_object_op[3];						\
    (p)[4] = pack_object_op[4];						\
    (p)[5] = pack_object_op[5];						\
    (p)[6] = pack_object_op[6];						\
    (p)[7] = pack_object_op[7];						\
}

#define unpack_object(o,p) {						\
    register unsigned char *unpack_object_op = (unsigned char *)(o);	\
    assert(sizeof(*(o)) == 8);						\
    unpack_object_op[0] = (p)[0];					\
    unpack_object_op[1] = (p)[1];					\
    unpack_object_op[2] = (p)[2];					\
    unpack_object_op[3] = (p)[3];					\
    unpack_object_op[4] = (p)[4];					\
    unpack_object_op[5] = (p)[5];					\
    unpack_object_op[6] = (p)[6];					\
    unpack_object_op[7] = (p)[7];					\
}

#endif /* _NUCLEUS_COMPILE_H */
