#ident "@(#)core.c	24.8 91/05/21 LIBCORE SMI"

/*
**   ----------------------------------------------------------------- 
**          Copyright (C) 1986,1991  Sun Microsystems, Inc
**                      All rights reserved. 
**            Notice of copyright on this source code 
**            product does not indicate publication. 
**   
**                    RESTRICTED RIGHTS LEGEND: 
**   Use, duplication, or disclosure by the Government is subject 
**   to restrictions as set forth in subparagraph (c)(1)(ii) of 
**   the Rights in Technical Data and Computer Software clause at 
**   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
**   FAR Supplement. 
**   ----------------------------------------------------------------- 
*/


/*
 * core.c
 *	Server core layer processing that creates units of work
 *	and manages their life spans.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <memory.h>
#include <Core/core.h>
#include <Core/misc.h>			/* misc accounting types */
#include <palloc/memaccount.h>
#include <NeWS/PostScript.h>

/*
 * Type association table for entitied types *only* - indexed by type.  Its 
 * size is just big enough to hold all possible entitied types.
 */
static struct core_type_assoc {
    unsigned	size;			/* Size of a data structure
					 * of this type. */
    Pool	*type_pool;		/* Allocation pool for this type. */
    int		(*destroy_proc)();	/* Destruction handler. */
    int		(*init_proc)();		/* Initialization handler. */
    int		(*obsolete_proc)();	/* Obsolescence handler. */
#ifdef DEBUG
    enum type	type;			/* Type. */
    unsigned	used:1;			/* Error detection. */
    unsigned 	pad:31;			/* Pad for alignment. */
#endif
} core_type_assoc[BOUNDING_TYPE];

/* the following macros are used for accessing the above array
   core_type_assoc.  Use ONLY these macros for accessing the array.
   Basically, the last two bits of the type field may have to be
   masked off before the array is accessed */

/* tp is the type itself */
#define is_masked_type(tp) \
	((tp >= first_encoded_type) && \
	 (tp <= last_encoded_type))
#define get_generic_type(tp) \
	(is_masked_type(tp) ? (tp & type_mask) : (tp))

#define CORE_TYPE_ASSOC(tp) \
	(core_type_assoc[get_generic_type(tp)])
#define CORE_TYPE_ASSOC_SIZE(tp) \
	(core_type_assoc[get_generic_type(tp)].size)
#define CORE_TYPE_ASSOC_TYPE_POOL(tp) \
	(core_type_assoc[get_generic_type(tp)].type_pool)
#define CORE_TYPE_ASSOC_DESTROY_PROC(tp) \
	(core_type_assoc[get_generic_type(tp)].destroy_proc)
#define CORE_TYPE_ASSOC_INIT_PROC(tp) \
	(core_type_assoc[get_generic_type(tp)].init_proc)
#define CORE_TYPE_ASSOC_OBSOLETE_PROC(tp) \
	(core_type_assoc[get_generic_type(tp)].obsolete_proc)
#ifdef DEBUG
#define CORE_TYPE_ASSOC_TYPE(tp) \
	(core_type_assoc[get_generic_type(tp)].type)
#define CORE_TYPE_ASSOC_USED(tp) \
	(core_type_assoc[get_generic_type(tp)].used)
#endif



/*
 * Accounting families.
 */
unsigned int	core_family = -1;
unsigned int	misc_family = -2;

/*
 * Public functions.
 */

/*
 * Procedure that does nothing and returns a 0.
 * Used via a constant definition in core.h primarily by calls
 * to register_type().
 */
int
noop_proc()
{
	return(0);
}

/*
 * Function to initialize an ENTITY that is referenced by the 
 * specified REF.  Used by the font processing code because 
 * it doesn't always use the pnew() processing and therefore.
 * must initialize the entity fields after allocating storage
 * for data structures.
 */
void
init_entity(ref)
REF	ref;
{
    ENTITY *entp;
    struct core_type_assoc *cta = &CORE_TYPE_ASSOC((unsigned)(ref).type);

    entp = entity_addr(ref);

    /* 
     * Initialize the entity referenced by the ref.  Set all fields since 
     * we don't know what we're working with.
     */
    entp->type         = ref.type;
    entp->instancedict = 0;
    entp->access       = full_access;
    entp->refcount     = 1;
    entp->softcount    = 0;
    /*
     * Invoke type-specific initialization.
     */
   (*cta->init_proc)(ref);
}

REF
pnew(pool, type, size)
Pool		*pool;
enum type	type;
unsigned size;
{
    REF ref;
    long *eptr;
    struct core_type_assoc *cta = &CORE_TYPE_ASSOC((unsigned)type);

    assert((unsigned)type >= (unsigned)ENTITY_TYPE && 
			(unsigned)type < (unsigned)BOUNDING_TYPE);

    if (size < cta->size)	size = cta->size;
    if (pool == (Pool *)NULL)	pool = cta->type_pool;
    eptr = (long *) palloc(pool, size);

    if (eptr == NULL) {
	return NULLREF;  /* We are out of memory! */
    }  

    /* Test to see if address fits inside of the REF entity field. */
    if (((unsigned) eptr & ADDR_MASK) != (unsigned) eptr) {
	pfree(eptr);
	return NULLREF;
    }  

    MA_create(core_family, (unsigned)type, size);
    /*
     * Since most of the server structures require zero'ed memory,
     * it's initialized to zeroes here. 
     */
    memset((char *)eptr, 0, (int)size);
    /*
     * Perform initialization processing explicity for speed.
     * Set type and entity offset in REF; shifting zeroes the
     * ENTITY offset.  Then in the ENTITY, set type, turn on 
     * readable/writeable bits (shifting zeroes the instancedict
     * pointer), and set refcount (softcount was zeroed by
     * memset).
     */
    refword(&ref) = ((unsigned) type << TYPE_SHIFT) | (long) eptr;

    eptr[0] = ((unsigned) type << TYPE_SHIFT) | 3;
    ((ENTITY *)eptr)->access  = full_access;;
    ((ENTITY *)eptr)->refcount  = 1;
    /*
     * Type-specific initialization.
     */
#ifdef REF_TRACE
    trace_new(eptr);
#endif
    if ((*cta->init_proc)(ref) == 0)
    	return ref;
    else
	return NULLREF;
}

/*
 * register_type
 *	Register the handlers for a specific type with the core 
 *	handlers.  To create a new type, add a new type to the
 *	enum type list and call register_type.
 */
void
register_type(type, name, size, pool, init_proc, destroy_proc, obsolete_proc)
enum type	type;
char		*name;
unsigned	size;
Pool		*pool;
int		(*init_proc)(),
		(*destroy_proc)(), 
		(*obsolete_proc)();
{
    assert(CORE_TYPE_ASSOC_USED((unsigned)type) == 0);
    assert((unsigned)type >= (unsigned)ENTITY_TYPE && 
			(unsigned)type < (unsigned)BOUNDING_TYPE);
    assert((unsigned)size != 0);
    assert(init_proc && obsolete_proc && destroy_proc &&
			destroy_proc != noop_proc);

    MA_describe(core_family, (unsigned)type, name);

    CORE_TYPE_ASSOC_SIZE((unsigned)type) = size;
    if (pool == CREATE_TYPE_POOL)
	pool = new_pool((Pool *)NULL, size, name);
    CORE_TYPE_ASSOC_TYPE_POOL((unsigned)type) = pool;
    CORE_TYPE_ASSOC_INIT_PROC((unsigned)type) = init_proc;
    CORE_TYPE_ASSOC_DESTROY_PROC((unsigned)type) = destroy_proc;
    CORE_TYPE_ASSOC_OBSOLETE_PROC((unsigned)type) = obsolete_proc;

#ifdef DEBUG
    CORE_TYPE_ASSOC_TYPE((unsigned)type) = type;
    CORE_TYPE_ASSOC_USED((unsigned)type) = 1;
#endif

    return;
}

/*
 * If REFCOUNT_BY_FUNCTION is defined, the macros incref, decref,
 * harden and soften become functions.  Used for debugging and
 * gathering statistics.
 */

#ifdef REFCOUNT_BY_FUNCTION


/*
 * incref ( REF ref )
 *	Comments are with the macro in core.h.
 */
void
incref(ref)
    REF ref;
{
    INCREF(ref);
}

/*
 * decref ( REF ref )
 *	Comments are with the macro in core.h.
 */
void
decref(ref)
    REF ref;
{
    DECREF(ref);
}

/*
 * harden ( REF *refp )
 *	Comments are with the macro in core.h.
 */
void
harden(refp)
    REF *refp;
{
    HARDEN(refp);
}

/*
 * soften ( REF *refp )
 *	Comments are with the macro in core.h.
 */
void
soften(refp)
    REF *refp;
{
    SOFTEN(refp);
}

#endif  /* REFCOUNT_BY_FUNCTION */

/*
 * Initialize core layer processing.  
 *	Define NULLREF - general-purpose REF set to all zeroes.  Used 
 *	for initialization, testing, return values, etc.
 */

REF	NULLREF;

void
initialize_0_core()
{

    zero_ref(NULLREF);

    MA_family(core_family, (unsigned)BOUNDING_TYPE, "Core types");
    MA_family(misc_family, (unsigned)num_misc_account_types, 
						"Miscellaneous types");
    MA_describe(misc_family, (unsigned)font_overhead, "font overhead");
    MA_describe(misc_family, (unsigned)cachedfont, "cached (unused) font");
}

/*
 * Private functions
 */

/*
 * call_destroy_proc
 *	Find destruction procedure for type.  Call it to destroy
 *	the unit referenced by the REF.
 */
int
call_destroy_proc(ref)
REF ref;
{
    struct core_type_assoc *cta = &CORE_TYPE_ASSOC((unsigned)ref.type);

    ENTITY *idp;
    int   retval;

    assert(entity_has_refcount(ref));

    assert((get_type(&ref)) == (entity_of(ref)).type);

#ifdef REF_TRACE
    trace_destroy(entity_addr(ref));
#endif
    /*
     * First, save the instance dict pointer and destroy the
     * referenced entity.
     */

    idp = (ENTITY *)(refword(entity_addr(ref)) & ADDR_MASK);
    retval = (*cta->destroy_proc)(ref);

    /*
     * Second, clean up the instance dictionary, if there is one.
     * Don't do it for processes since it's ok if their refcount is 0.
     * free_process() will do it when it really needs to.
     */  

    if (idp && (ref).type != process_type) {
	REF dictref;
	assign_ref(dictref, idp);
	decref(dictref);
    }

    if ((ref.type != process_type) && (ref.type != cs_font_type))
	MA_destroy(core_family, get_type(&ref), cta->size);

    return retval;
}

/*
 * call_obsolete_proc
 *	Find obsolescence procedure for type.  Call it to obsolete 
 *	the unit reference by the REF.
 */
int
call_obsolete_proc(ref)
REF ref;
{
    assert(entity_has_refcount(ref));
    assert((ref).type == (entity_of(ref)).type);
    assert((ref).type == (entity_of(ref)).type);
#ifdef REF_TRACE
    trace_obsolete(entity_addr(ref));
#endif

    return((*CORE_TYPE_ASSOC_OBSOLETE_PROC((unsigned)(ref).type))(ref));
}

