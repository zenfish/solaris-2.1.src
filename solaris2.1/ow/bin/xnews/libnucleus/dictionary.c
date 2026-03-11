#ident "@(#)dictionary.c	24.28 92/01/27 LIBNUCLEUS SMI"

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

#include <palloc/memaccount.h>
extern unsigned core_family;

#include <sys/types.h>
#include <NeWS/PostScript.h>


/*
 * TODO:
 *
 * REMIND: still need to put in checks for VMerror's and other errors.
 *
 */

/*
 * dictionary.c -
 *	PostScript dictionary implementation
 */


extern struct saveset *current_savelog; /* The savelog attached to the
					 * current process, if it's in use */
/*
 * The find handlers.
 */
static struct object	*find_object_in_hash_genericdict();
static struct object	*find_object_in_hash_refdict();
static struct object	*find_object_in_linear_genericdict();
static struct object	*find_object_in_linear_refdict();


/*
 * The define handlers.
 */

static int keytypeindex[(unsigned) maximum_type];
#define AddKeyValueToDict(key, value, dict) \
   (dict)->handler->define[keytypeindex[(int)(key)->type]]((key),(value),(dict))
static void	add_refkey_to_linear_refdict();
static void	add_refkey_to_hash_refdict();
static void	add_objkey_to_refdict();
static void	add_objkey_to_linear_genericdict();
static void	add_objkey_to_hash_genericdict();

/*
 * The grow handlers.
 */

#define GrowDict(dict)	(dict)->handler->grow((dict))
static void	grow_refdict();
static void	grow_genericdict();

/*
 * The delete handlers.
 */
static void	delete_object_from_linear_refdict();
static void	delete_object_from_linear_genericdict();
static void	delete_object_from_hash_refdict();
static void	delete_object_from_hash_genericdict();

/*
 * The trim handlers 
 */
static void	trim_linear_refdict();
static void	trim_linear_genericdict();
static void	trim_hash_refdict();
static void	trim_hash_genericdict();


/*
 * The dictionary handler vectors. REMIND: These should be consts in ANSI C.
 */

DictHandler *FirstDictHandler;

static DictHandler LinearRefDictHandler = {
    find_object_in_linear_refdict,
    {
	add_refkey_to_linear_refdict,
	add_objkey_to_refdict
    },
    delete_object_from_linear_refdict,
    grow_refdict,
    trim_linear_refdict
};


static DictHandler HashRefDictHandler = {
    find_object_in_hash_refdict,
    {
	add_refkey_to_hash_refdict,
	add_objkey_to_refdict
    },
    delete_object_from_hash_refdict,
    grow_refdict,
    trim_hash_refdict
};


static DictHandler LinearGenericDictHandler = {
    find_object_in_linear_genericdict,
    {
	add_objkey_to_linear_genericdict,
	add_objkey_to_linear_genericdict
    },
    delete_object_from_linear_genericdict,
    grow_genericdict,
    trim_linear_genericdict
};


static DictHandler HashGenericDictHandler = {
    find_object_in_hash_genericdict,
    {
	add_objkey_to_hash_genericdict,
	add_objkey_to_hash_genericdict
    },
    delete_object_from_hash_genericdict,
    grow_genericdict,
    trim_hash_genericdict
};


/*
 * Return size of dictionary's objects.
 */
int
DictObjectSize(d)
    register DICT *d;
{
    assert (d->handler == &LinearRefDictHandler
	||  d->handler == &HashRefDictHandler
	||  d->handler == &LinearGenericDictHandler
	||  d->handler == &HashGenericDictHandler);

    return((d->handler == &LinearRefDictHandler
	||  d->handler == &HashRefDictHandler) ?
		sizeof(struct refdict) : sizeof(struct genericdict));
    
}

/*
 * Return !0 if objects are linear (not hashed).
 */
int
IsLinearDict(d)
    register DICT *d;
{
    assert (d->handler == &LinearRefDictHandler
	||  d->handler == &HashRefDictHandler
	||  d->handler == &LinearGenericDictHandler
	||  d->handler == &HashGenericDictHandler);

    return (d->handler == &LinearRefDictHandler
			|| d->handler == &LinearGenericDictHandler);
}

/*
 * return !0 if dictionary has objects of type refdict.
 */
int
IsRefDict(d)
    register DICT *d;
{
    assert (d->handler == &LinearRefDictHandler
	||  d->handler == &HashRefDictHandler
	||  d->handler == &LinearGenericDictHandler
	||  d->handler == &HashGenericDictHandler);

    return (d->handler == &LinearRefDictHandler
			|| d->handler == &HashRefDictHandler);
}

/*
 * Insert key and value into dict. Real_object is used by put_primitive
 * and other places which wish to put something into a magic dictionary.
 * Pointer to objects may change after a call to this routine.
 */
/*
 * If an error other than no_error_code is returned, then the refcount of
 * value is NOT reduced.  If no_error_code is returned, then it is reduced
 * (implicitly, by storing it in the definition). Thus all calls must check
 * the return code and do the appropriate thing to account for the refcount
 * change.
 */
enum error_type
define_object_in_dictionary(key, value, dict, real_object)
    struct object key,
                  value;
    register DICT *dict;
    ENTITY * 	  real_object;
{
    register struct object *ret;
    int hash;
    DECLARE_COLLIDE

    /* BUG FIXED: return codes from define_object_in_dictionary were silly */

    if (key.type == null_type) {
	current_process->error_code = typecheck_error_code;
	return typecheck_error_code;
    }

    assert(dict);
    if (!dict) {
	current_process->error_code = invalidaccess_error_code;
	return invalidaccess_error_code;
    }


    ret = FindObjectInDict(key, dict);

    if (ret) {
	if (ret->type == magic_variable_type) {
            /* BUG: define_object_in_dictionary original val lost if save and magic */

            current_process->error_code =
                set_magic_variable(current_process, real_object, ret, &value);

	    /*
	     * if there was some sort of error on the magic access
	     * we don't want to decref the value object
	     */
	    if (current_process->error_code != no_error_code)
                return current_process->error_code;

	    object_decref(&value);
	} else {
	    if (current_savelog) {
		struct object dobj;
		set_typed_entity_object(&dobj, dict->type, dict);
		add_saveset(current_process, &key, ret, &dobj);
	    }
	    object_decref(ret);
	    *ret = value;
	}

    	DICT_STAT_REPORT(ds_collide_type, dict, INCR_COLLIDE());
	return no_error_code;
    }

    /* Key not found so add new key-value pair */
    if(real_object != (ENTITY *)NULL) {   /* instance dict */
	register DICT *idict;
	if ((idict = instancedict_of(real_object)) == 0) {/* create if needed */
	    idict = (DICT *) new_composite(pool_of(real_object),
			(struct object *)NULL,
			dictionary_type, INFINITE_DICT_SIZE, (char *)NULL);
	    set_instancedict(real_object, idict);
	}
	/* Key not in fixed portion, recurse using instance dict */
	return(define_object_in_dictionary(key, value, idict, (ENTITY *)NULL));
    }

    /*
     * see if we have enough room in this dictionary for another kv pair
     *
     * if the dictionary is linear, don't grow it until it is full.  If it
     * is not linear, grow it when we start infringing on the hashing pad.
     */
    if ((dict->used == dict->size)
      || (!IsLinearDict(dict)
	&& ((int)dict->used >= ((int)dict->size*DICT_MAX_USE_PERCENTAGE/100)))){
	if (dict->used >= dict->max_size) {
	    current_process->error_code = dictfull_error_code;
	    return dictfull_error_code;
	}
	GrowDict(dict);
	assert(dict->max_size >= dict->used);
	assert(dict->size > dict->used);
	assert(IsLinearDict(dict)
	    || ((int)dict->used
		< ((int)dict->size * DICT_MAX_USE_PERCENTAGE / 100) + 1));

	/* Dictionary grown */

	/* if we didn't get any bigger... */
	if (dict->used >= dict->size) {
	    current_process->error_code = VMerror_error_code;
	    return VMerror_error_code;
	}
    }

    AddKeyValueToDict(&key, &value, dict);
    object_incref(&key);

    if (current_savelog) {
	struct object dobj;
	static struct object nullobj;
	set_typed_entity_object(&dobj, dict->type, dict);
	add_saveset(current_process, &nullobj, &key, &dobj);
    }

    assert((IsLinearDict(dict) && ((int)dict->used <= (int)dict->size))
      || ((int)dict->used
		< ((int)dict->size * DICT_MAX_USE_PERCENTAGE / 100) + 1));
    if (dict->interest_backptr) {
	addInterestObj(dict->interest_backptr, &key);
	refreshWinTree();
    }
    hash_object(hash, &key);
    hash = qdhash(hash);
    setqdbit(dict->qdhashtable, hash);
    return no_error_code;
}


static struct object *
find_object_in_hash_genericdict(key,  dict)
    struct object key;
    register DICT *dict;
{
    register struct genericdict *kv;
    register unsigned hash;

    hash_object(hash, &key);

    kv = &dict->objects.genericdict[hash_index(hash, dict->size)];

    while (object_word0(&kv->key) != 0) {
        if (equal_object(&kv->key, &key)) {
            DICT_STAT_REPORT(ds_collide_type, dict, INCR_COLLIDE());
            return &kv->value;
        }
        INCR_COLLIDE();
        if (--kv < dict->objects.genericdict)
            kv = &dict->objects.genericdict[dict->size - 1];
    }

    return 0;
}


static struct object *
find_object_in_hash_refdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct refdict *kv;
    register unsigned hash;

    hash_object(hash, &key);

    kv = &dict->objects.refdict[hash_index(hash, dict->size)];

    while (object_word0(&kv->key) != 0) {
        if (equal_ref(kv->key, key)) {
            DICT_STAT_REPORT(ds_collide_type, dict, INCR_COLLIDE());
            return &kv->value;
        }
        INCR_COLLIDE();
        if (--kv < dict->objects.refdict)
            kv = &dict->objects.refdict[dict->size - 1];
    }

    return 0;
} 

static struct object *
find_object_in_linear_genericdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct genericdict *kv;

    assert(dict->used <= LINEAR_SIZE_CUTOFF);

    for (kv=dict->objects.genericdict + dict->used-1;
                                kv >= dict->objects.genericdict; --kv) {
        if (equal_object(&kv->key, &key))
            return &kv->value;
    }

    return 0;
}


static struct object *
find_object_in_linear_refdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct refdict *kv;

    assert(dict->used <= LINEAR_SIZE_CUTOFF);

    for (kv=dict->objects.refdict+dict->used-1;
                                kv >= dict->objects.refdict; --kv) {
        if (equal_ref(kv->key, key))
            return &kv->value;
    }
    return 0;
}


/*
 * Assumes caller has determined key is not already in dictionary.
 */
static void
add_refkey_to_linear_refdict(key, value, dict)
    register struct object *key;
    register struct object *value;
    DICT *dict;
{
    register struct refdict *kv;
    struct object tempkey;
    int hash;
    int i;

    if (dict->used < LINEAR_SIZE_CUTOFF) {
        kv = &dict->objects.refdict[dict->used++];
        kv->key = getref(key);
        kv->value = *value;
    } else {			/* Transform to hash dictionary */
	register int used = dict->used;

        /*
         * Adding a new k/v means it may need to grow.
         */
	dict->handler = &HashRefDictHandler;

        if (used >= ((int)dict->size * DICT_MAX_USE_PERCENTAGE / 100)) {
	    GrowDict(dict);
	    assert(dict->max_size >= dict->used);
	    assert(dict->size > dict->used);
	    assert((int)dict->used
		< ((int)dict->size*DICT_MAX_USE_PERCENTAGE/100)+1);
        } else {
	    kv = (struct refdict *) ALLOCATE_LOCAL(used*sizeof(struct refdict));
	    xnewscopy((char *)kv, (char *)dict->objects.refdict,
		    used * sizeof(struct refdict));

	    memset((char *)dict->objects.refdict, 0,
		    			used * sizeof(struct refdict));
	    dict->used = 0;
	    for (i=0; i < used; ++i) {
	        set_object_from_ref(&tempkey, kv[i].key);
		AddKeyValueToDict(&tempkey, &kv[i].value, dict);
	    }
	    DEALLOCATE_LOCAL(kv);
        }
	/* Add the kv pair supplied by caller */
	AddKeyValueToDict(key, value, dict);
    }

    return;
}



/*
 * Assumes caller has determined key is not already in dictionary.
 */
static void
add_objkey_to_linear_genericdict(key, value, dict)
    register struct object *key;
    register struct object *value;
    DICT *dict;
{
    register struct genericdict *kv;
    int hash;
    int i;


    if (dict->used < LINEAR_SIZE_CUTOFF) {
        kv = &dict->objects.genericdict[dict->used++];
        kv->key = *key;
        kv->value = *value;
    } else {			/* Transform to hash dictionary */
	register int used = dict->used;

        /*
         * Adding a new k/v means it may need to grow.
         */
	dict->handler = &HashGenericDictHandler;

        if (used >= ((int)dict->size * DICT_MAX_USE_PERCENTAGE / 100)) {
	    GrowDict(dict);
	    assert(dict->max_size >= dict->used);
	    assert(dict->size > dict->used);
	    assert((int)dict->used
		< ((int)dict->size*DICT_MAX_USE_PERCENTAGE/100)+1);
        } else {
	    kv = (struct genericdict *)
		    ALLOCATE_LOCAL(used*sizeof(struct genericdict));
	    xnewscopy((char *)kv, (char *)dict->objects.genericdict,
		    used * sizeof(struct genericdict));

	    memset((char *)dict->objects.refdict, 0,
		    			used * sizeof(struct genericdict));
	    dict->used = 0;
	    for (i=0; i < used; ++i) {
		AddKeyValueToDict(&kv[i].key, &kv[i].value, dict);
	    }
	    DEALLOCATE_LOCAL(kv);
        }
	/* Add the kv pair supplied by caller */
	AddKeyValueToDict(key, value, dict);
    }

    return;
}



/*
 * Assumes caller has determined there is enough space
 * for this key/value insertion and that
 * the key is not already in the dict.
 */
static void
add_refkey_to_hash_refdict(key, value, dict)
    register struct object *key;
    register struct object *value;
    register DICT *dict;
{
    register unsigned hash;
    register struct refdict *kv;

    hash_object(hash, key);
    kv = &dict->objects.refdict[hash_index(hash, dict->size)];
    while (!is_ref_zero(kv->key) != 0) {
        assert(!equal_ref(kv->key, *key));
        if (--kv < dict->objects.refdict)
            kv = &dict->objects.refdict[dict->size - 1];
    }

    kv->key = getref(key);
    kv->value = *value;
    ++dict->used;
    return;
}


/*
 * Assumes caller has made sure
 * dict is large enough to handle this insertion and that the
 * key/value pair is not alread in the dict. 
 */
static void
add_objkey_to_hash_genericdict(key, value, dict)
    register struct object *key;
    register struct object *value;
    register DICT *dict;
{
    register unsigned hash;
    register struct genericdict *kv;

    hash_object(hash, key);
    kv = &dict->objects.genericdict[hash_index(hash, dict->size)];

    while (object_word0(&kv->key) != 0) {
        assert(!equal_object(&kv->key, key));
        if (--kv < dict->objects.genericdict)
            kv = &dict->objects.genericdict[dict->size - 1];
    }

    kv->key = *key;
    kv->value = *value;
    ++dict->used;
    return;
}

static void
delete_object_from_linear_refdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct refdict *ret;
    struct object oldkey;
    DECLARE_COLLIDE

    if (key.type == null_type)
        return;
    ret = dict->objects.refdict + dict->used - 1;
    while (ret >= dict->objects.refdict) {
        if (equal_ref(ret->key, key)) {
            break;
        }
        ret--;
    }
    if (ret < dict->objects.refdict)
        return;

    if (current_savelog) {
        struct object dobj;
        set_typed_entity_object(&dobj, dict->type, dict);
        add_saveset(current_process, &key, &ret->value, &dobj);
    }

    if (dict->interest_backptr)
        set_object_from_ref(&oldkey, ret->key);
    else
        decref(ret->key);
    object_decref(&ret->value);
    if (dict->used > 0) {
        *ret = dict->objects.refdict[dict->used - 1];
        zero_ref(dict->objects.refdict[dict->used - 1].key);
        clear_object(&dict->objects.refdict[dict->used - 1].value);
    }
    dict->used--;
    if (dict->interest_backptr) {
        deleteInterestObj(dict->interest_backptr, &oldkey);
        object_decref(&oldkey);
        refreshWinTree();
    }
    DICT_TRACE_REPORT(0, 0, dict);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
}

static void
delete_object_from_linear_genericdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct genericdict *ret;
    struct object oldkey;
    DECLARE_COLLIDE

    if (key.type == null_type)
        return;
    ret = dict->objects.genericdict + dict->used - 1;
    while (ret >= dict->objects.genericdict) {
        if (equal_object(&ret->key, &key)) {
            break;
        }
        ret--;
    }
    if (ret < dict->objects.genericdict)
        return;

    if (current_savelog) {
        struct object dobj;
        set_typed_entity_object(&dobj, dict->type, dict);
        add_saveset(current_process, &key, &ret->value, &dobj);
    }

    if (dict->interest_backptr)
        oldkey = ret->key;
    else
        object_decref(&ret->key);
    object_decref(&ret->value);
    if (dict->used > 0) {
        *ret = dict->objects.genericdict[dict->used - 1];
        zero_ref(dict->objects.genericdict[dict->used - 1].key);
        clear_object(&dict->objects.genericdict[dict->used - 1].value);
    }
    dict->used--;
    if (dict->interest_backptr) {
        deleteInterestObj(dict->interest_backptr, &oldkey);
        object_decref(&oldkey);
        refreshWinTree();
    }
    DICT_TRACE_REPORT(0, 0, dict);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
}


static void
delete_object_from_hash_refdict(key, dict)
    struct object key;
    register DICT *dict;
{
    register struct refdict *ret;
    register unsigned hash;
    struct object value;
    struct object oldkey;
    register struct refdict *p;
    DECLARE_COLLIDE

    if (key.type == null_type)
        return;

    hash_object(hash, &key);
    ret = &dict->objects.refdict[hash_index(hash, dict->size)];
    while (!equal_ref(ret->key, key)) {
        if (is_ref_zero(ret->key))
            return;
        INCR_COLLIDE();
        if (--ret < dict->objects.refdict)
            ret = &dict->objects.refdict[dict->size - 1];
    }
    DICT_STAT_REPORT(ds_collide_type, dict, INCR_COLLIDE());

    if (current_savelog) {
        struct object dobj;
        set_typed_entity_object(&dobj, dict->type, dict);
        add_saveset(current_process, &key, &ret->value, &dobj);
    }

    if (dict->interest_backptr)
        set_object_from_ref(&oldkey, ret->key);
    else
        decref(ret->key);
    object_decref(&ret->value);

    zero_ref(ret->key);
    clear_object(&ret->value);

    while (1) {
        if (--ret < dict->objects.refdict)
    	    ret = &dict->objects.refdict[dict->size - 1];
        if (is_ref_zero(ret->key))
    	    break;
        set_object_from_ref(&key, ret->key);
        value = ret->value;
        zero_ref(ret->key);
        clear_object(&ret->value);
        hash_object(hash, &key);
        p = &dict->objects.refdict[hash_index(hash, dict->size)];
        while (!is_ref_zero(p->key)) {
    	    assert(!equal_ref(p->key, key));
    	    if (--p < dict->objects.refdict)
    	        p = &dict->objects.refdict[dict->size - 1];
        }
        p->key = getref(&key);
        p->value = value;
    }

    dict->used--;
    if (dict->interest_backptr) {
        deleteInterestObj(dict->interest_backptr, &oldkey);
        object_decref(&oldkey);
        refreshWinTree();
    }
    DICT_TRACE_REPORT(0, 0, dict);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
}


static void
delete_object_from_hash_genericdict(key, dict)
    struct object key;
    register DICT *dict;
{

    register struct genericdict *ret;
    register unsigned int hash;
    register struct genericdict *p;
    struct object oldkey;
    struct object value;
    DECLARE_COLLIDE

    if (key.type == null_type)
        return;

    hash_object(hash, &key);
    ret = &dict->objects.genericdict[hash_index(hash, dict->size)];
    while (!equal_object(&ret->key, &key)) {
        if (object_word0(&ret->key) == 0)
            return;
        INCR_COLLIDE();
        if (--ret < dict->objects.genericdict)
            ret = &dict->objects.genericdict[dict->size - 1];
    }
    DICT_STAT_REPORT(ds_collide_type, dict, INCR_COLLIDE());

    if (current_savelog) {
        struct object dobj;
        set_typed_entity_object(&dobj, dict->type, dict);
        add_saveset(current_process, &ret->key, &ret->value, &dobj);
    }
    if (dict->interest_backptr)
        oldkey = ret->key;
    else
        object_decref(&ret->key);
    object_decref(&ret->value);

    clear_object(&ret->key);
    clear_object(&ret->value);
    while (1) {
        if (--ret < dict->objects.genericdict)
            ret = &dict->objects.genericdict[dict->size - 1];
        if (object_word0(&ret->key) == 0)
            break;
        key = ret->key;
        value = ret->value;
        clear_object(&ret->key);
        clear_object(&ret->value);
        hash_object(hash, &key);
        p = &dict->objects.genericdict[hash_index(hash, dict->size)];
        while (object_word0(&p->key) != 0) {
            assert(!equal_object(&p->key, &key));
            if (--p < dict->objects.genericdict)
                p = &dict->objects.genericdict[dict->size - 1];
        }
        p->key = key;
        p->value = value;
    }
    dict->used--;
    if (dict->interest_backptr) {
        deleteInterestObj(dict->interest_backptr, &oldkey);
        object_decref(&oldkey);
        refreshWinTree();
    }
    DICT_TRACE_REPORT(0, 0, dict);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
}


/*
 * this is the dictionary growth function.  Intuitively, we want to grow
 * dictionaries slow enough so that they don't have much wasted space, but
 * not so slow as to cause serious fragmentation and wasted growth time.
 *
 * This curve is mostly based on empirical findings while running PostScript
 * code.  It turns out that most dictionaries are created with growable (i.e.
 * very big) size, but don't use much space.  Also, there are some very
 * strong tendencies to use certain numbers of keys, which is reflected
 * in the data.
 *
 * The curve is *very* tightly coupled with INITIAL_GROWABLE_SIZE
 */

#define INCREASEINTERVAL	10

static      increase[] = {
#define INCREASESIZ             (sizeof(increase) / sizeof(increase[0]))
            240,  /* 0  <= size < INCREASEINTERVAL */
             50,  /* INCREASEINTERVAL <= size < CONV...*2 */
             50,
             30,
             30,
             20,
             20,
             20,
             10,
             10   /*  > INCREASEINTERVAL * 10 */
};

#define dict_realloc(dict, size) prealloc(dict->objects.refdict, size)


/*
 * Grow a dictionary to max_use slots
 */
static int
grow_get_newsize(dict)
    register DICT *dict;
{
    int         size;
    register    n;

    n = dict->size / INCREASEINTERVAL;
    if(n >= INCREASESIZ)
        n = INCREASESIZ - 1;    /* last element */
    size = (int)dict->size * (100 + increase[n]) / 100;
    if (dict->max_size < LINEAR_SIZE_CUTOFF) {
	if (size > (int)dict->max_size)
	    size = dict->max_size;
    } else {
        if (size > ((int)dict->max_size * 100 / DICT_MAX_USE_PERCENTAGE + 1))
	    size = ((int)dict->max_size * 100 / DICT_MAX_USE_PERCENTAGE + 1);
    }

    /*
     * make sure the dict grows by some useful amount
     */
    if (size < INITIAL_GROWABLE_SIZE)
	size = INITIAL_GROWABLE_SIZE;

    /*
     * Dicts don't have instance dicts - yet.
     */
    assert(instancedict_of(dict) == 0);
    return size;
}

static void
grow_refdict(dict)
    register DICT *dict;
{
    register struct refdict *elmt;
    register struct refdict *tempkv;
    register int size;
    register int n;
    DICT newdict;
    struct object o;

    size = grow_get_newsize(dict);

    xnewscopy((char *)&newdict, (char *)dict, sizeof(DICT));
    newdict.size = size;
    newdict.used = 0;

    /* rehash objects into newdict from dict, don't change ref cnts */

    tempkv = elmt = (struct refdict *) 
		ALLOCATE_LOCAL(dict->size * sizeof(struct refdict));
    xnewscopy((char *) elmt, (char *) dict->objects.refdict,
		dict->size * sizeof(struct refdict));
    newdict.objects.refdict = (struct refdict *)
		dict_realloc(dict, size * sizeof(struct refdict));
    memset((char *)newdict.objects.refdict, 0, size*sizeof(struct refdict));

    for (n = dict->size; --n >= 0; ++elmt) {
	if (elmt->key.type != null_type) {
	    set_object_from_ref(&o, elmt->key);
	    AddKeyValueToDict(&o, &elmt->value, &newdict);
	}
    }

    DEALLOCATE_LOCAL(tempkv);

    DICT_TRACE_REPORT(dict, &newdict, 0);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
    MA_adjust(core_family, dictionary_type,
	(unsigned) ((newdict.size - dict->size) * sizeof(struct refdict)));
    *dict = newdict;
}

static void
grow_genericdict(dict)
    register DICT *dict;
{
    register struct genericdict *elmt;
    register struct genericdict *tempkv;
    register int size;
    register int n;
    DICT newdict;

    size = grow_get_newsize(dict);

    xnewscopy((char *)&newdict, (char *)dict, sizeof(DICT));
    newdict.size = size;
    newdict.used = 0;

    tempkv = elmt = (struct genericdict *)
		ALLOCATE_LOCAL(dict->size * sizeof(struct genericdict));
    xnewscopy((char *) elmt, (char *) dict->objects.genericdict,
		dict->size * sizeof(struct genericdict));
    newdict.objects.genericdict = (struct genericdict *)
		dict_realloc(dict, size * sizeof(struct genericdict));
    memset((char *)newdict.objects.genericdict, 0,
		size * sizeof(struct genericdict));

    for (n = dict->size; --n >= 0; ++elmt) {
	if (elmt->key.type != null_type) {
	    AddKeyValueToDict(&elmt->key, &elmt->value, &newdict);
	}
    }
    DEALLOCATE_LOCAL(tempkv);

    DICT_TRACE_REPORT(dict, &newdict, 0);
    DICT_STAT_REPORT(ds_statchange_type, dict, 0);
    MA_adjust(core_family, dictionary_type,
         (unsigned) ((newdict.size - dict->size) * sizeof(struct genericdict)));
    *dict = newdict;
}

/*
 * turn this dictionary into a generic dict.  Make a concerted effort to use
 * realloc, rather than allocing a new dictionary and freeing the old.  Use
 * alloca if possible to do this.
 */
static void
expand_dict_to_genericdict(dict)
    DICT *dict;
{
    register int i;
    register int size;
    register struct refdict *oldkv;
    register struct genericdict *newkv;

    assert(dict->handler == &LinearRefDictHandler
				|| dict->handler == &HashRefDictHandler);
    oldkv = (struct refdict *)
		ALLOCATE_LOCAL(dict->size * sizeof(struct refdict));
    xnewscopy((char *)oldkv, (char *) dict->objects.refdict,
		dict->size * sizeof(struct refdict));

    newkv = (struct genericdict *) dict_realloc(dict,
		dict->size * sizeof(struct genericdict));

    size = dict->size;
    for (i = 0; i < size; ++i) {
	set_object_from_ref(&newkv[i].key, oldkv[i].key);
	newkv[i].value = oldkv[i].value;
    }
    DEALLOCATE_LOCAL(oldkv);
    dict->objects.genericdict = newkv;
    dict->handler = IsLinearDict(dict) ?
		&LinearGenericDictHandler : &HashGenericDictHandler;

    MA_adjust(core_family, dictionary_type,
	(unsigned)(size
	    * (sizeof(struct genericdict) - sizeof(struct refdict))));
    return;
}


/*
 * Adding a key that must be represented as a full-width object.
 * Expand what is a refdict into a generic dict then call appropriate
 * dict handler to do the addition.
 */
static void
add_objkey_to_refdict(key, value, dict)
    register struct object *key;
    register struct object *value;
    register DICT *dict;
{
    expand_dict_to_genericdict(dict);
    AddKeyValueToDict(key, value, dict);
}

static void
trim_linear_refdict(dict)
    register DICT *dict;
{
    register int size;
    register int oldsize;

    size = (int)dict->used * 100 / (100 - TRIM_SLOP) + TRIM_SLOP_CONST;
    if (size > (int)dict->size || dict == system_dictionary)
	return;

    oldsize = dict->size;
    dict->objects.refdict = (struct refdict *)
            dict_realloc(dict, size * sizeof(struct refdict));
    dict->size = size;
    MA_adjust(core_family, dictionary_type,
		(unsigned) (size - oldsize) * sizeof(struct refdict));
}


static void
trim_linear_genericdict(dict)
    register DICT *dict;
{
    register int size;
    register int oldsize;

    size = (int)dict->used * 100 / (100 - TRIM_SLOP) + TRIM_SLOP_CONST;
    if (size > (int)dict->size || dict == system_dictionary)
	return;

    oldsize = dict->size;

    dict->objects.genericdict = (struct genericdict *)
            dict_realloc(dict, size * sizeof(struct genericdict));
    dict->size = size;
    MA_adjust(core_family, dictionary_type,
		(unsigned) (size - oldsize) * sizeof(struct genericdict));
}

static void
trim_hash_refdict(dict)
    register DICT *dict;
{
    register int size;
    register int oldsize;
    register int n;
    register struct refdict *oldkv;
    struct object lobj;

    size = (int)dict->used
	* 100 / (DICT_MAX_USE_PERCENTAGE - TRIM_SLOP) + TRIM_SLOP_CONST;

    if (size > (int)dict->size || dict == system_dictionary)
        return;

    oldsize = dict->size;
    dict->size = size;
    dict->used = 0;

    oldkv = (struct refdict *)
		ALLOCATE_LOCAL(oldsize * sizeof(struct refdict));
    xnewscopy((char *)oldkv, (char *) dict->objects.refdict,
		oldsize * sizeof(struct refdict));
    dict->objects.refdict = (struct refdict *)
		dict_realloc(dict, size * sizeof(struct refdict));
    memset((char *)dict->objects.refdict, 0,
		size * sizeof(struct refdict));
    n = oldsize;
    while (--n >= 0) {
    	if (!is_ref_zero(oldkv[n].key)) {
	    set_object_from_ref(&lobj, oldkv[n].key);
	    AddKeyValueToDict(&lobj, &oldkv[n].value, dict);
	}
    }
    DEALLOCATE_LOCAL(oldkv);
    MA_adjust(core_family, dictionary_type,
                (unsigned) (size - oldsize) * sizeof(struct refdict));
}


static void
trim_hash_genericdict(dict)
    register DICT *dict;
{
    register int size;
    register int oldsize;
    register int n;
    register struct genericdict *oldkv;
    struct object lobj;

    size = (int)dict->used
	* 100 / (DICT_MAX_USE_PERCENTAGE - TRIM_SLOP) + TRIM_SLOP_CONST;

    if (size > (int)dict->size || dict == system_dictionary)
        return;

    oldsize = dict->size;
    dict->size = size;
    dict->used = 0;

    oldkv = (struct genericdict *)
	    ALLOCATE_LOCAL(oldsize * sizeof(struct genericdict));
    xnewscopy((char *)oldkv, (char *) dict->objects.genericdict,
	    oldsize * sizeof(struct genericdict));
    dict->objects.genericdict = (struct genericdict *)
	    dict_realloc(dict, size * sizeof(struct genericdict));
    memset((char *)dict->objects.genericdict, 0,
	    size * sizeof(struct genericdict));
    n = oldsize;
    while (--n >= 0) {
        if (object_word0(&oldkv[n].key) != 0) {
	    AddKeyValueToDict(&oldkv[n].key, &oldkv[n].value, dict);
        }
    }
    DEALLOCATE_LOCAL(oldkv);
    MA_adjust(core_family, dictionary_type,
                (unsigned) (size - oldsize) * sizeof(struct genericdict));
}

struct operator_def operator_defs[MAX_OPERATOR_DEFS];
int operator_defs_index = 0;

struct magic_def magic_defs[MAX_MAGIC_DEFS];
int magic_defs_index = 0;

struct operator_def *
new_operator(name, function)
    register struct name_data *name;
    register int (*function)();
{
    register struct operator_def *def;

    if (operator_defs_index >= MAX_OPERATOR_DEFS)
        return NULL;

    def = &operator_defs[operator_defs_index];
    ++operator_defs_index;

    def->function   = function;
    def->name       = name;
    def->pack_index = 0;

    return def;
}


struct magic_def *
new_magic(name, function, index)
    register struct name_data *name;
    register enum error_type (*function)();
    register int index;
{
    register struct magic_def *def;

    if (magic_defs_index >= MAX_MAGIC_DEFS)
        return NULL;

    def = &magic_defs[magic_defs_index];
    ++magic_defs_index;

    def->function    = function;
    def->name        = name;
    def->magic_index = index;

    return def;
}


struct operator_def *
operator_def_from_function(function)
    register int (*function)();
{
    register int i;

    for (i=0; i < operator_defs_index; ++i)  
      if (operator_defs[i].breakpoint_bypass.type != null_type) {
        if (operator_defs[i].real_function == function)
	  return &operator_defs[i];
      } else {
        if (operator_defs[i].function == function)
	  return &operator_defs[i];
      }

    return NULL;
}


void
define_operator_in_dict(dict, name, function)
    register DICT *dict;
    register char *name;
    register int (*function)();
{
    struct object key;
    register struct name_data *nd;
    register struct operator_def *def;
    struct object op;

    key = new_name_from_str(name);
    nd = (struct name_data *) entity_addr(key);

    def = new_operator(nd, function);

    assert(def != NULL);

    clear_object(&op);
    op.type = operator_type;
    op.executable = 1;
    op.value.def = def;

    assert(FindObjectInDict(key, dict) == NULL);

    define_object_in_dictionary(key, op, dict, (ENTITY *) NULL);
}


void
define_magic_in_dict(dict, name, function, index)
    register DICT *dict;
    register char *name;
    register enum error_type (*function)();
    register int index;
{
    struct object key;
    register struct name_data *nd;
    register struct magic_def *mvdef;
    struct object mv;

    key = new_name_from_str(name);
    nd = (struct name_data *) entity_addr(key);

    mvdef = new_magic(nd, function, index);

    assert(mvdef != NULL);

    clear_object(&mv);
    mv.type = magic_variable_type;
    mv.executable = 1;
    mv.value.mvdef = mvdef;

    assert(FindObjectInDict(key, dict) == NULL);

    define_object_in_dictionary(key, mv, dict, (ENTITY *) NULL);
}


enum error_type
get_magic_variable(ee, e, mv, val)
    register struct execution_environment *ee;
    register ENTITY *e;
    register struct object *mv;
    register struct object *val;
{
    struct magic_def *mvdef;

    assert(ee != NULL);
    assert(mv->type == magic_variable_type);

    mvdef = mv->value.mvdef;

    return (*mvdef->function)(ee, e, GET_MAGIC(mvdef->magic_index), val);
}


enum error_type
set_magic_variable(ee, e, mv, val)
    register struct execution_environment *ee;
    register ENTITY *e;
    register struct object *mv;
    register struct object *val;
{
    struct magic_def *mvdef;

    assert(ee != NULL);
    assert(mv->type == magic_variable_type);

    mvdef = mv->value.mvdef;

    return (*mvdef->function)(ee, e, SET_MAGIC(mvdef->magic_index), val);
}


/*
 * Copy to <- from
 * This copy function is here because there is dictionary specific
 * details that should not be known to the outside world.
 */
enum error_type
dict_corpus_copy(to, from)
    register DICT *to;
    register DICT *from;
{
    register int n;
    register IntBackPtr *has_backptr;
    struct object key;
    struct object value;
    int   objsize_b;
    int   arraysize;
    Pool *objpool;
    DictEnumState es;
    struct object dobj;
    static struct object nullobj;

    /*
     * if (to not writeable||from not readable){error=invalidaccess_error_code;
     * } else
     */
    if (to->used != 0 || to->max_size < from->used)
        return rangecheck_error_code;

    set_typed_entity_object(&dobj, to->type, to);
    has_backptr = to->interest_backptr;

    if (to->size == from->size && IsRefDict(to) == IsRefDict(from)) {
        /*
	 * Dict objects identical in size & type, so memcopy them.
	 * Use the refdict member of the object union even if we
	 * don't know the dict type.
         */
        xnewscopy((char *)to->objects.refdict, (char *)from->objects.refdict,
    	   				(int)to->size * DictObjectSize(to));

        es = DictEnumInit(to);
        while(DictEnumNext(&key, &value, &es)) {
       	    object_incref(&key);
       	    object_incref(&value);
	    if (current_savelog) {
		add_saveset(current_process, &nullobj, &key, &dobj);
	    }
       	    if (has_backptr)
    	        addInterestObj(has_backptr, &key);
        }
    } else {
	/*
	 * Dict objects not equal, free to's objects and realloc new ones.
	 */
	objsize_b = DictObjectSize(from);
        arraysize = from->size * objsize_b;

        objpool = pool_of(to->objects.refdict);
        pfree(to->objects.refdict);		/* free old kv array */
    	    /* Alloc new growable portion */
        to->objects.refdict = (struct refdict *) palloc(objpool, arraysize);
        MA_adjust(core_family, dictionary_type,
    	      	from->size * objsize_b - to->size * DictObjectSize(to));

        /* REMIND: Ideally there should be no IsRefDict */
        if (IsRefDict(from)) {
    	    register struct refdict *ai, *bi;	/* From dict is refdict */
	    struct object keyobj;

    	    bi = from->objects.refdict;
    	    ai = to->objects.refdict;
    	    for (n = from->size; --n >= 0; ++ai, ++bi) {
    	        *ai = *bi;
    	        if (object_word0(&bi->key) != 0) {
	            if (current_savelog) {
			set_object_from_ref(&keyobj, ai->key);
		        add_saveset(current_process, &nullobj, &keyobj, &dobj);
	            }
    		    incref(ai->key);
    		    object_incref(&ai->value);
    	        }
    	        if (has_backptr)
    		    addInterestObj(has_backptr, &bi->key);
    	    }
        } else {
    	    register struct genericdict *ai, *bi;   /* From dict generic dict */
    	    bi = from->objects.genericdict;
    	    ai = to->objects.genericdict;
    	    for(n = from->size; --n >= 0; ++ai, ++bi) {
    	        *ai = *bi;
    	        if (object_word0(&bi->key) != 0) {
	            if (current_savelog) {
		        add_saveset(current_process, &nullobj, &ai->key, &dobj);
	            }
    		    object_incref(&ai->key);
    		    object_incref(&ai->value);
    	        }
    	        if (has_backptr)
    		    addInterestObj(has_backptr, &bi->key);
    	    }
        }
    }

    if (has_backptr)
        refreshWinTree();

    xnewscopy(to->qdhashtable, from->qdhashtable, sizeof(from->qdhashtable));
    to->size = from->size;
    to->used = from->used;
    to->handler = from->handler;

    return no_error_code;
}

static int
RefDictEnumHandler(key, val, state)
    register struct object *key;
    register struct object *val;
    register DictEnumState *state;
{
    register struct refdict *rdp;
    register struct refdict *erdp;

    /*
     * REMIND: performance win using dict.used on linear dicts?
     */
    erdp = &state->dict->objects.refdict[state->dict->size];
    rdp =  &state->dict->objects.refdict[state->index];

    for (; rdp < erdp; ++rdp) {
	if (refword(&rdp->key) == 0)
	    continue;
        set_object_from_ref(key, rdp->key);
	*val = rdp->value;
	state->index = 1 + (rdp - &state->dict->objects.refdict[0]);
	return 1;
    }

    return 0;
}

static int
GenericDictEnumHandler(key, val, state)
    register struct object *key;
    register struct object *val;
    register DictEnumState *state;
{
    register struct genericdict *gdp;
    register struct genericdict *egdp; 

    /*
     * REMIND: performance win using dict.used on linear dicts?
     */
    egdp = &state->dict->objects.genericdict[state->dict->size];
    gdp =  &state->dict->objects.genericdict[state->index];

    for (; gdp < egdp; ++gdp) {
	if (refword(&getref(&gdp->key)) == 0)
	    continue;
	*key = gdp->key;
	*val = gdp->value;
	state->index = 1 + (gdp - &state->dict->objects.genericdict[0]);
	return 1;
    }

    return 0;
}

/*
 * Warning: It is very dangerous to enumerate over dictionaries 
 * that can under go internal change during an enumeration!!
 */
DictEnumState
DictEnumInit(dict)
    register DICT *dict;
{
    DictEnumState es;

    es.dict = dict;
    es.index = 0;

    es.dictEnumHandler = 
		(IsRefDict(dict)) ? RefDictEnumHandler: GenericDictEnumHandler;

    return es;
}

initialize_0_dictionary()
{
    register int i;

    /* 
     * Dicts start life as linear refdicts.
     */
    FirstDictHandler = &LinearRefDictHandler; 

    /*
     * Refdict_types store enums whose values are used to index
     * arrays in the dictionary handlers;
     */
    /*
     * 1's index generic dictionary puts, 0's index refdict puts 
     */
    for (i=0; i < (int)maximum_type; ++i)
        keytypeindex[i] = 1;

    keytypeindex[(unsigned) null_type] =       0;
    keytypeindex[(unsigned) marker_type] =     0;
    keytypeindex[(unsigned) name_type] =       0;
    keytypeindex[(unsigned) environ_type] =    0;
    keytypeindex[(unsigned) event_type] =      0;
    keytypeindex[(unsigned) file_type] =       0;
    keytypeindex[(unsigned) file_readonly_type] =          0;
    keytypeindex[(unsigned) file_executeonly_type] =       0;
    keytypeindex[(unsigned) file_noaccess_type] =          0;
    keytypeindex[(unsigned) monitor_type] =    0;
    keytypeindex[(unsigned) opaque_type] =     0;
    keytypeindex[(unsigned) shape_type] =      0;
    keytypeindex[(unsigned) dictionary_type] = 0;
    keytypeindex[(unsigned) process_type] =    0;
#ifndef NEWS_ONLY
    keytypeindex[(unsigned) x_interest_type] = 0;
#endif
    keytypeindex[(unsigned) orphan_canvas_type] = 0;
    keytypeindex[(unsigned) xn_canvas_type] =     0;
    keytypeindex[(unsigned) cs_gc_type] =         0;
    keytypeindex[(unsigned) x_gc_type] = 	  0;
    keytypeindex[(unsigned) colormap_type] =	  0;
    keytypeindex[(unsigned) cursor_type] = 	  0;
    keytypeindex[(unsigned) psfont_type] = 	  0;
    keytypeindex[(unsigned) visual_type] = 	  0;
}
