#ident "@(#)svrstr.c	24.9 91/09/12 LIBNUCLEUS SMI"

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
#include <NeWS/svrstr.h>
#include <nucleus/account.h>

/*
 *	Support for the save/restore primitives
 */

add_saveset(ee, key, value, obj)
    register struct execution_environment *ee;
    register struct object *key,
               *value,
               *obj;
{
    register struct saveset *ss;
    register struct saveent *se;
    register    i;
    if ((ss = ee->savelog) == 0)
	return;
    if (key->type != null_type) {
	/*
	 * First, see if there's already a log entry for this triple at the
	 * current level
	 */
	register    left = SEARCHLIMIT;
	register    level = ss->level;
	se = &ss->entries[i = ss->used];
	while (--left >= 0) {
	    if (--i < 0) {
		if ((ss = ss->next) == 0)
		    break;
		se = &ss->entries[i = ss->used];
	    }
	    se--;
	    if (se->level < level)
		break;
	    if (equal_object(key, &se->key)
		    && equal_object(obj, &se->obj))
		return;
	}
    }
    /* No: add an entry to the log */
    ss = ee->savelog;
    if (ss->used >= SAVESETSIZE) {
	ss = (struct saveset *) palloc(ee->private_pool, sizeof(struct saveset));
	MA_create(interpreter_family, save_set, sizeof(struct saveset));
	ss->next = ee->savelog;
	ss->level = ee->savelog->level;
	ee->savelog = ss;
	ss->used = 0;
    }
    se = &ss->entries[ss->used++];
    se->key = *key;
    object_incref(key);
    se->value = *value;
    object_incref(value);
    se->obj = *obj;
    object_incref(obj);
    se->level = ss->level;
}

unwind_saveset(ee, level)
    register struct execution_environment *ee;
{
    register struct saveset *ss;
    register struct saveent *se;
    if ((ss = ee->savelog) == 0)
	return;
    ee->savelog = 0;
    se = &ss->entries[ss->used];
    while (1) {
	if (ss->used <= 0) {
	    register struct saveset *prev = ss;
	    ss = ss->next;
	    pfree(prev);
	    MA_destroy(interpreter_family, save_set, sizeof(struct saveset));
	    if (ss == 0)
		break;
	    se = &ss->entries[ss->used];
	    continue;
	}
	se--;
	if (se->level < level)
	    break;
	ss->used--;
	switch (se->obj.type) {
	case dictionary_type:
	    if (se->key.type != null_type) {
		define_object_in_dictionary(se->key, se->value,
					    dict_of(se->obj), (ENTITY *) 0);
		object_decref(&se->key);
		
	    } else {
		DeleteObjectFromDict(se->value, dict_of(se->obj));
		object_decref(&se->value);
	    }
	    break;
	case fontid_type:
	    {
		register struct object *psfobj;
		register DICT *dict;
		struct object dict_ptr;
		extern DICT *DictToFontMap;
		REF psfref;
		PSFONT psfont;
		FONTFAMILY fam;

		dict = dict_of(getref(&se->key));
		set_typed_object(&dict_ptr, obptr_type);
		dict_ptr.value.obptr = (void *) dict;
		psfobj = FindObjectInDict(dict_ptr, DictToFontMap);
		assert(psfobj && equal_object(psfobj, &se->value));

		psfref = getref(psfobj);
		psfont = (PSFONT) entity_addr(psfref);
		fam = (FONTFAMILY) entity_addr(psfont->family);

		assert(instancedict_of(psfont) == dict);

		if ((DICT *) fam->directory == dict) {
		    /*
		     * Now the user defined font dict pointer from the
		     * font family to the dict becomes counted.
		     */
		    object_incref(&se->key);
		}

		if (instancedict_of(fam) == dict) {
		    /*
		     * Now the user defined font dict pointer from the
		     * font family to the dict becomes counted.
		     */
		    object_incref(&se->key);
		}

		DeleteObjectFromDict(&dict_ptr, DictToFontMap);

		/*
		 * The se->key counted reference is inherited
		 * by the psfont's instancedict pointer.
		 */
		/* object_decref(&se->key); */
		object_decref(&se->value);
	    }
	    break;
        CasePackedarrayType:
            assert(ispacked_array_corpus(corpus_of(se->obj)) == 0);
	CaseArrayType:
	    {
		register struct object *slot;
		assert(se->key.type == integer_type);
		assert(!(se->key.value.integer < 0
			 || se->key.value.integer
			     >= (int)se->obj.value.subarray.length));
		slot = &((struct corpus *) entity_addr(se->obj))->
		    corpus.array.objects[se->key.value.integer
					 + se->obj.value.subarray.start];
		object_decref(slot);
		*slot = se->value;
	    }
	    break;
	default:
	    {
		register DICT *idict;
		assert(object_has_entity(&se->obj));
		idict = instancedict_of(entity_addr(se->obj));
		if (idict)
		    if (se->key.type != null_type)
			define_object_in_dictionary(se->key, se->value,
							idict, (ENTITY *) 0);
		    else {
			DeleteObjectFromDict(se->value, idict);
			object_decref(&se->value);
		    }
		else
		    object_decref(&se->value);
	    }
	    object_decref(&se->key);
	    break;
	}
	object_decref(&se->obj);
    }
    ee->savelog = current_savelog = ss;
}

gsave_level(ee)
    struct execution_environment *ee;
{
    register GRAPHICS_CONTEXT gc;
    register    level = 0;
    gc = (GRAPHICS_CONTEXT) entity_addr(ee->gontext);
    while (gc = gc_get_gsaved(gc))
	level++;
    return level;
}



initialize_svrstr()
{
}
