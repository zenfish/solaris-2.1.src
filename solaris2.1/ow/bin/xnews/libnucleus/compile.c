#ident "@(#)compile.c	24.11 91/07/07 LIBNUCLEUS SMI"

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
#include <nucleus/compile.h>

#define equal_name(name1, name2) \
	((unsigned long)(name1) == (unsigned long)(name2))


static struct name_data *if_name;
static struct name_data *ifelse_name;
static struct name_data *eq_name;
static struct name_data *dup_name;
static struct name_data *type_name;
static struct name_data *pop_name;
static struct name_data *roll_name;
static struct name_data *index_name;

static struct object packcountcheck_name;

struct object unpacked_objects[UNPACKED_OBJECT_TBLSIZE];

/*
 * Array compile related functions.
 */

/* Pack an array. Return -1 if nothing in the array is packable,
 * otherwise return the base of the new packed array.
 * The integers -1, 0, 1, 2,... are in posns 255,254,253,...  This is
 * hardwired stuff, be careful if the list of small integer objects is
 * changed (see load_unpack_array).  When this list is changed, the max
 * value of the PS pack table must be changed accordingly. For example:
 * -1,0,1,2 means that non-integer packed table values must be <= 251.
 */

static int unpacked_objects_cnt = 0;	/* Number of items in unpacked map */

do_packing(base, newbase, num_objects, nbytes)
    struct object *base, *newbase;
    int num_objects;
    int *nbytes;
{
    int i;
    unsigned char *to;
    struct object *from = base;   	/* point to unpacked objects */
    unsigned char *data_ptr;
    struct object *last_object = &base[num_objects];
    unpacked_addr addr;

    if (unpacked_objects_cnt == 0) {
	return(0);		/* Packing impossible: nothing in table */
    }

    to = (unsigned char *) newbase;

    while(from < last_object) {
	switch (from->type) {
	CasePackedarrayType:
	CaseArrayType:
	    if (from->executable == 0)	/* Only handle executables */
		break;
	    {
	    unsigned char *f;
	    if (&from[1] < last_object && from[1].type == operator_type
			&& equal_name(from[1].value.def->name, if_name)) {
		*to++ = (int)optimized_if;
	        *to++ = (int)unpacked_object;	/* array marker */
		pack_object(to, from);
		to += sizeof_packed_object;
		*to++ = from[1].value.def->pack_index;	/* Trailing marker */
		assert(to[-1] != 0);
		from += 2;
		continue;
	    }
	    if (&from[2] < last_object
			&& (is_packedarray_type(from[1].type)
			    || is_array_type(from[1].type))
		        && from[1].executable != 0
			&& from[2].type == operator_type
			&& equal_name(from[2].value.def->name, ifelse_name)) {

		*to++ = (int)optimized_ifelse;		/* Optimized marker */
		*to++ = (int)unpacked_object;		/* array marker */
		pack_object(to, from);
		to += sizeof_packed_object;
		*to++ = (int)unpacked_object;		/* array marker */
		pack_object(to, &from[1]);
		to += sizeof_packed_object;
		*to++ = from[2].value.def->pack_index;	/* Trailing marker */
		assert(to[-1] != 0);
		from += 3;
		continue;
	    }
	    }
	    break;
	case name_type:
            i = from->executable ?
			(int)packed_executable_name : (int)packed_name;
	    addr = from[0].entity;
            assert((addr & 0xff000000) == 0);
	    if (&from[1] < last_object			/* k eq */
			&& i == (int)packed_name
			&& from[1].type == operator_type
			&& equal_name(from[1].value.def->name, eq_name)) {
		*to++ = (int) optimized_k_eq;
		*to++ = i;			/* name */
		pack_addr(to, &addr);
		to += sizeof_packed_addr;
		*to++ = from[1].value.def->pack_index;
		assert(to[-1] != 0);
		from += 2;
		continue;
	    }
            *to++ = i;                          /* Copy index, not object */
	    pack_addr(to, &addr);
	    to += sizeof_packed_addr;
	    ++from;
            continue;
	case operator_type:
	    i = from->value.def->pack_index;
	    if (&from[3] < last_object			/* dup type /name eq */
			&& from[0].type == operator_type
			&& from[1].type == operator_type
			&& from[2].type == name_type
			&& from[2].executable == FALSE
			&& from[3].type == operator_type
			&& equal_name(from[0].value.def->name, dup_name)
			&& equal_name(from[1].value.def->name, type_name)
			&& equal_name(from[3].value.def->name, eq_name)) {
		*to++ = (int) optimized_dup_type_k_eq;
		*to++ = i;				/* dup */
		assert(to[-1] != 0);
		*to++ = from[1].value.def->pack_index;	/* type */
		assert(to[-1] != 0);
		*to++ = (int)packed_name;		/* name */
		addr = from[2].entity;
		assert((addr & 0xff000000) == 0);
		pack_addr(to, &addr);
		to += sizeof_packed_addr;
		*to++ = from[3].value.def->pack_index;	/* eq */
		assert(to[-1] != 0);
		from += 4;
		continue;
	    }

	    if (&from[1] < last_object
			&& equal_name(from[0].value.def->name, pop_name)
			&& from[1].type == operator_type
			&& equal_name(from[1].value.def->name, pop_name)) {
		*to++ = (int)optimized_pop2;
		*to++ = i;
		*to++ = i;
		from += 2;	
		continue;
	    }
            if (*to = i) {        /* zero==notpacked */
		++to;
		++from;
		continue;
	    }
	    break;
	case integer_type:
	    i = from->value.integer;
	    i = ispacked_integer(i) ? (i + 2) : 0;
	    if(i) {
		if (&from[2] < last_object
			&& ptoi(i) > 1	/* range check */
			&& from[1].type == integer_type
			&& from[2].type == operator_type
			&& equal_name(from[2].value.def->name, roll_name)) {
		    int j = from[1].value.integer;
		    j = ispacked_integer(j) ? (j + 2) : 0;
		    if (j) {
			    *to++ = (int) optimized_n_n_roll;
			    *to++ = i;
			    *to++ = j;
			    *to++ = from[2].value.def->pack_index;
			    assert(to[-1] != 0);
			    from += 3;
			    continue;
		    }
		}
		if (&from[1] < last_object
			&& ptoi(i) >= 0	/* Range check */
			&& from[1].type == operator_type
			&& equal_name(from[1].value.def->name, index_name)) {
		    *to++ = (int)optimized_n_index;
		    *to++ = i;
		    *to++ = from[1].value.def->pack_index;
		    assert(to[-1] != 0);
		    from += 2;
		    continue;
		}

		/* No compile, but it's a packed integer */
		*to++ = i;
		++from;
		continue;
	    }
	    /* Fall through */
	default:
	    break;
	}

	/*
	 * Couldn't pack/optimize this object, so put it into
	 * array as a full-width object preceded by unpacked_object
	 * marker.
	 */

	*to++ = (int)unpacked_object;
        pack_object(to, from);
        to += sizeof_packed_object;
	++from;
    }
    *to++ = (int) packed_terminator;	/* incr to for following accounting */
    *nbytes = (unsigned)to - (unsigned)newbase; 
    return(1);
}

/* Ordering and contents must match enum packtype operator values */
struct inline_execution {
    char *opname;
    enum arraycompile_type arraycompile_type;
};

static
struct inline_execution inline_execution[] = {
        {"lineto",	inline_lineto},
        {"rlineto",	inline_rlineto},
        {"dup",		inline_dup},
        {"exch",	inline_exch},
        {"add",		inline_add},
        {"eq",		inline_eq},
        {"pop",		inline_pop},
        {(char *)0,	0}

};

/*
 * An internal operator used at server initialization only.
 */
 
static int
load_unpack_array(ee)
    struct execution_environment *ee;
{
    struct object *optr;
    int i;	/* Posn of next empty slot */

    /* operator load:packed => -*/

    check_ostackunderflow(1);

    optr = &ee->ostack_ptr[-1];

    if (equal_object(optr, &packcountcheck_name)) {
	adj_ostack(-1);
	if (unpacked_objects_cnt != UNPACKED_OBJECT_TBLSIZE) {
	    osi_server_message(MESSAGE_WARNING, ""
"The number of objects in the NeWS object packing table does not match\n"
"it's size:  Some NeWS objects may not be executed at peak efficiency,\n"
"or there may be unused preallocated memory.\n"
"The table allocates space for %d objects but contains %d objects",
			UNPACKED_OBJECT_TBLSIZE, unpacked_objects_cnt);
	    psio_fprintf(psio_stderr, "Warning: Packing Table\n");
	    psio_flush(psio_stderr);
	}
	JUMP_OLD;
    }

/* REMIND: This needs to be recoded to use osi_server_message & not psio */
    if (optr->type != operator_type ||
			unpacked_objects_cnt >= UNPACKED_OBJECT_TBLSIZE) {
	psio_fprintf(psio_stderr, "Warning: cannot pack: ");
        decode_object(psio_stderr, *optr, 1);
	psio_fprintf(psio_stderr, "\n");
	psio_flush(psio_stderr);
	adj_ostack(-1);
	JUMP_OLD;
    }

    /* If the packing table is full, quietly exit. */

    if (unpacked_objects_cnt >= UNPACKED_OBJECT_TBLSIZE) {
	adj_ostack(-1);
	JUMP_OLD;
    }

    i = unpacked_objects_cnt;
    if (i == 0) {	/* Some built-in initializations */
	int j;
	struct object o;
        struct object *toptr;

	unpacked_objects_cnt = 1;	/* Oth element for unpacked objects */
     	for (i = 1; i <= 7; ++i) {	/* packed ints -1 to +5 are 1st */
	    j = ptoi(i);
            set_integer_object(&unpacked_objects[i], j);
    	}

	/* Setup for the inline, quicker executed array objects */
	for (j=0; inline_execution[j].opname; ++j) {
	    o = get_name_from_buf(inline_execution[j].opname,
					strlen(inline_execution[j].opname));
	    assert(o.type != null_type);
	    i = (int)inline_execution[j].arraycompile_type;
	    toptr = FindObjectInDict(o, system_dictionary);
	    assert(toptr != NULL);
	    unpacked_objects[i] = *toptr;
	    toptr->value.def->pack_index = i;
	}

	/* Place holders for compiled type, set type to impossible object */
	for (i = FIRST_OPTIMIZED; i < (int)packed_maximum; ++i)
	    unpacked_objects[i].type = maximum_type;
        i = unpacked_objects_cnt = (int)packed_maximum;
    }

    /* The ordinary case as read from the PS file containing packing list */
    if (optr->value.def->pack_index == 0) {
    	unpacked_objects[i] = *optr;
    	optr->value.def->pack_index = i;
    	++unpacked_objects_cnt;
    }

    adj_ostack(-1);
    JUMP_OLD;
}

initialize_compile()
{
    struct object name;

    define_operator("load:unpack", load_unpack_array);
    assert(sizeof(unsigned long) == 4); /* A built-in packing assumption */

    name = new_name_from_str("if");
    if_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("ifelse");
    ifelse_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("eq");
    eq_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("dup");
    dup_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("type");
    type_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("pop");
    pop_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("roll");
    roll_name = (struct name_data *) entity_addr(name);

    name = new_name_from_str("index");
    index_name = (struct name_data *) entity_addr(name);

    packcountcheck_name = new_name_from_str("packcountcheck");
}
