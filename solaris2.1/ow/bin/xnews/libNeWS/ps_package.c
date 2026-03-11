#ident "@(#)ps_package.c	1.22 92/01/27 LIBNEWS SMI"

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


/*
 * Package Stuff.
 */
static struct object MajorVersion;
static struct object MinorVersion;
static struct object PackageType;
static struct object BeginPackageProc;
static struct object EndPackageProc;
static DICT *PackageDirectory;
static DICT *NeWSPackage;
static DICT *shareddict;
struct object PackageName;

static struct object *find_package_in_PackageDirectory();
static enum error_type define_package_in_PackageDirectory();
static struct object open_package_file();

static int beginpackage_cont();
static int findpackage_cont();
extern int waitprocess_prim();
extern void deactivate_dict();

static void
BeginPackage(ee, dict)
    register struct execution_environment *ee;
    struct object *dict;
{
    register struct estack_ent *prevsend;
    extern void activate_dict();

    /*
     * Move userdict and all dictionaries above it up by one
     * and then insert the new package under userdict.
     *
     * Note: this is an overlapping memory copy.
     */
    xnewscopy(ee->dstack_userdict + 1, ee->dstack_userdict, 
	(ee->dstack_ptr - ee->dstack_userdict) *
	sizeof(*ee->dstack_ptr));

    /*
     * Use ee->dstack_userdict as a handy pointer to where the new
     * package gets inserted.
     */
    ee->dstack_userdict->dict = getref(dict);
    ee->dstack_userdict += 1;
    ee->dstack_lock += 1;
    object_incref(dict);
    adj_dstack(1);

    activate_dict(ee, getref(dict));

    if (ee->dstack_send > 0)
      ee->dstack_send++;

    return;
}

static int
beginpackage_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;
    register DICT *dp;
    struct object *obj;
    struct object *beginproc;

    check_ostackunderflow(1);
    check_estackoverflow(2);
    check_dstackoverflow(1);

    dict = ee->ostack_ptr-1;

    if (dict->type != dictionary_type) {
        declare_error(typecheck);
    }

    dp = (DICT *)entity_addr(getref(dict));
    if (!is_readable(dict)) {
	declare_error(invalidaccess);
    }
    if (!dp->ispackage) {
	declare_error(invalidpackage);
    }

    /*
     * /BeginPackageProc is optional
     */
    if ((obj = FindObjectInDict(BeginPackageProc, dp)) == 0) {
	BeginPackage(ee, dict);
	object_decref(dict);
	adj_ostack(-1);
	JUMP_OLD;
    } else if ((!is_array_type(obj->type) && !is_packedarray_type(obj->type)) ||
		!is_executable(obj)) {
	declare_error(invalidpackage);
    } else {
	beginproc = obj;

	/*
	 * Execute the /BeginPackageProc procedure first.
	 */
	estack_p = beginpackage_cont;
	estack_ob1 = *dict;
	estack_cnt = 1;

	/*
	 * At this point the package is still on the operand stack.
	 * Leave it there for BeginPackageProc.
	 */
	object_incref(dict);

	OBJECT_EXEC(beginproc, FALSE, TRUE, TRUE);
    }
}


static int
beginpackage_cont(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;

    check_dstackoverflow(1);
    dict = &estack_ob1;

    BeginPackage(ee, dict);

    object_decref(dict);

    JUMP_OLD;
}


static int
endpackage_prim(ee)
    register struct execution_environment *ee;
{
    register DICT *dp;
    register struct estack_ent *prevsend;
    REF dict;
    struct object *obj;
    struct object *endproc;

    check_dstackunderflow(2, 0);
    check_ostackoverflow(1);

    dict = ee->dstack_userdict[-1].dict;
    dp = (DICT *)entity_addr(dict);

    if (!dp->ispackage) {
	declare_error(dictstackunderflow);
    }

    /*
     * /EndPackageProc is optional.  If it isn't there, we just won't
     * execute it.
     */
    if (((obj = FindObjectInDict(EndPackageProc, dp)) != 0) &&
	((!is_array_type(obj->type) && !is_packedarray_type(obj->type)) ||
		!is_executable(obj))) {
	declare_error(invalidpackage);
    }
    endproc = obj;

    deactivate_dict(ee, dict);

    /*
     * Move userdict and all dictionaries above it down by one.
     *
     * Note: this is an overlapping memory copy.
     */
    xnewscopy(ee->dstack_userdict - 1, ee->dstack_userdict,
 	(ee->dstack_ptr - ee->dstack_userdict) *
	sizeof(*ee->dstack_ptr));

    ee->dstack_userdict -= 1;
    ee->dstack_lock -= 1;
    adj_dstack(-1);

    if (ee->dstack_send > 0)
      ee->dstack_send--;

    if (endproc != NULL) {
	/*
	 * Push the package onto the operand stack.
	 */
	set_object_from_ref(ee->ostack_ptr, dict);
	adj_ostack(1);

	OBJECT_EXEC(endproc, FALSE, FALSE, TRUE);
    } else {
        decref(dict);
	JUMP_OLD;
    }
}


#ifdef FLATTENPACKAGES
static int
flattenpackages_prim(ee)
    register struct execution_environment *ee;
{
}
#endif


static int
definepackage_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *pg;
    register struct object *key;
    register struct object *obj;
    register DICT *dp;
    struct object *majorversion, *minorversion;
    enum error_type err;

    /* key dictionary => package */

    check_ostackunderflow(2);

    pg = ee->ostack_ptr-1;
    key = ee->ostack_ptr-2;

    if (pg->type != dictionary_type || key->type == null_type) {
        declare_error(typecheck);
    }

    if (is_string_type(key->type)) {
	/* Go ahead and nuke the value on the stack */
	convert_string_to_name(key);
    }

    /*
     * Check for all required package dictionary keys.
     */
    dp = dict_of(*pg);

    if ((obj = FindObjectInDict(PackageType, dp)) == 0) {
        declare_error(invalidpackage);
    }

    /*
     * We only understand type 1 packages.
     */
    if (obj->type != integer_type || obj->value.integer != 1) {
	declare_error(invalidpackage);
    }

    if ((obj = FindObjectInDict(MajorVersion, dp)) == 0) {
        declare_error(invalidpackage);
    }
    if (obj->type != integer_type) {
	declare_error(invalidpackage);
    }
    majorversion = obj;

    if ((obj = FindObjectInDict(MinorVersion, dp)) == 0) {
        declare_error(invalidpackage);
    }
    if (obj->type != integer_type) {
	declare_error(invalidpackage);
    }
    minorversion = obj;

    /*
     * /BeginPackageProc is optional, but if it is there, it has
     * to be an executable array.
     */
    if (((obj = FindObjectInDict(BeginPackageProc, dp)) != 0) &&
    	((!is_array_type(obj->type) && !is_packedarray_type(obj->type)) ||
		!is_executable(obj))) {
	declare_error(invalidpackage);
    }

    /*
     * /EndPackageProc is optional, but if it is there, it has
     * to be an executable array.
     */
    if (((obj = FindObjectInDict(EndPackageProc, dp)) != 0) &&
	((!is_array_type(obj->type) && !is_packedarray_type(obj->type)) ||
		!is_executable(obj))) {
	declare_error(invalidpackage);
    }

    /*
     * Make it a package.
     */
    dp->ispackage = 1;

    set_access(pg, readonly_access);

    /*
     * Ok, everything checks out. Add the package to PackageDirectory.
     */
    err = define_package_in_PackageDirectory(key, pg,
	majorversion->value.integer, minorversion->value.integer);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    object_incref(pg);

    ee->ostack_ptr[-2] = *pg;
    adj_ostack(-1);

    JUMP_OLD;
}


static int
findpackage_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *minorversion;
    register struct object *majorversion;
    register struct object *key;
    register struct object *ret;
    struct object pgfile;
    struct execution_environment *ne;
    int warn;
    extern struct object defaulterrordict;

    check_ostackunderflow(3);

    minorversion = ee->ostack_ptr - 1;
    majorversion = ee->ostack_ptr - 2;
    key = ee->ostack_ptr - 3;

    if (minorversion->type != integer_type ||
		majorversion->type != integer_type ||
		key->type == null_type) {
	declare_error(typecheck);
    }

    if (is_string_type(key->type)) {
	/* Go ahead and nuke the value on the stack */
	convert_string_to_name(key);
    }

    ret = find_package_in_PackageDirectory(key,
	majorversion->value.integer,
	minorversion->value.integer,
	&warn);

    if (!ret) {
	struct execution_environment *ne;
	struct object newproc;
	struct object userdict;

	/*
	 * Search the disk.
	 */

	check_estackoverflow(3);

	pgfile = open_package_file(key,
		majorversion->value.integer,
		minorversion->value.integer);
	if (pgfile.type == null_type) {
	    declare_error(invalidpackage);
	}
	pgfile.executable = 1;

	/*
	 * Ok, we managed to find a suitable package file and we
	 * successfully opened it and created a file object for it.
	 * Now create a new process and have it read the package
	 * file for us. We will then sit in 'waitprocess' until it
	 * finishes.
	 */

	ne = create_process();
        if (!ne) {
	    object_decref(&pgfile);
            declare_error(VMerror);
        }
	set_typed_entity_object(&newproc, process_type, ne);

	/*
	 * Set up the new process's execution stack so that it
	 * will execute the package file object and read in the
	 * package definition.
	 */
        if (ne->estack_ptr == ne->estack_limit) {
            if (grow_estack(ne, 1)) {
                object_decref(&newproc);
                declare_error(VMerror);    /* estack overflow in ne */
            }
        }
        ne->estack_ptr->p = object_exec;
        ne->estack_ptr->cnt = 1;
	ne->estack_ptr->ob1 = pgfile;
	ne->estack_ptr++;

	/*
	 * Give our new process a userdict.
	 */
        if (ne->dstack_ptr == ne->dstack_limit) {
            if (grow_dstack(ne, 1)) {
                object_decref(&newproc);
                declare_error(VMerror);    /* estack overflow in ne */
            }
        }
        (void) new_composite(NO_POOL, &userdict,
            dictionary_type, 30000, (char *) NULL);
	ne->dstack_userdict->dict = getref(&userdict);
	ne->dstack_ptr++;

        ne->errordict = getref(&defaulterrordict);
	incref(ne->errordict);

        ne->autobind = 1;
	ne->detail_desired = 1;

        ne->process_state = runnable_process;
        enqueue_runnable(ne, TRUE);

	/*
	 * Replace our current execution stack entry with a continuation
	 * operator and save some state. Then push the new process
	 * on the operand stack and arrange to call waitprocess.
	 */
	estack_p = findpackage_cont;
	estack_ob1 = *key;
	estack_ob2 = *majorversion;
	estack_ob3 = *minorversion;
	estack_cnt = 3;

	adj_estack(1);

	estack_p = waitprocess_prim;
	estack_cnt = 0;

        set_typed_entity_object(&ee->ostack_ptr[-3], process_type, ne);

	adj_ostack(-2);

	JUMP_NEW;
    }

    if (warn) {
	package_version_warning(ee, key,
		majorversion->value.integer,
		minorversion->value.integer);
    }

    /*
     * Return the package.
     */
    object_incref(ret);
    ee->ostack_ptr[-3] = *ret;
    adj_ostack(-2);

    JUMP_OLD;
}


static int
package_version_warning(ee, key, majorversion, minorversion)
    struct execution_environment *ee;
    struct object *key;
    int majorversion, minorversion;
{
    psio_fprintf(psio_stderr, "\nProcess (");
    if (ee != NULL)
        decode_object(psio_stderr, ee->process_name, 1);
    else
        psio_fprintf(psio_stderr, "UNKNOWN");
    psio_fprintf(psio_stderr, ") ---\n");
    psio_fprintf(psio_stderr, "\tNeWS: package warning -- ");
    decode_object(psio_stderr, *key, 1);
    psio_fprintf(psio_stderr, " version %d.%d\n", majorversion, minorversion);
    psio_fprintf(psio_stderr,
	"This software package may need to be upgraded.\n\n");
    psio_flush(psio_stderr);
}


static int
findpackage_cont(ee)
    register struct execution_environment *ee;
{
    register struct object *minorversion;
    register struct object *majorversion;
    register struct object *key;
    register struct object *ret;
    int warn;

    /*
     * First thing we do is get rid of the terminal value
     * returned (through waitprocess) by the process we
     * started up to read in the package file for us.
     */
    adj_ostack(-1);

    /*
     * By this point we have executed a file containing
     * PostScript that should have created a package and
     * executed "definepackage" thereby adding the new
     * package to PackageDirectory. So, let's see if it's
     * really there.
     */
    key = &estack_ob1;
    majorversion = &estack_ob2;
    minorversion = &estack_ob3;

    assert(estack_cnt == 3 && minorversion->type == integer_type &&
	majorversion->type == integer_type && key->type != null_type);

    ret = find_package_in_PackageDirectory(key, majorversion->value.integer,
	minorversion->value.integer, &warn);

    if (!ret) {
	/*
	 * This shouldn't happen. If we got here then the package
	 * file must somehow be wrong.
	 */

	/*
	 * There should be enough operand stack space left over
	 * from when findpackage_prim was called so this shouldn't fail.
	 */
	check_ostackoverflow(3);

	ee->ostack_ptr[0] = *key;
	ee->ostack_ptr[1] = *majorversion;
	ee->ostack_ptr[2] = *minorversion;
	adj_ostack(3);

	declare_error(invalidpackage);
    }

    if (warn) {
	package_version_warning(ee, key, majorversion->value.integer,
	    minorversion->value.integer);
    }

    /*
     * Return the package.
     */
    object_incref(ret);
    *ee->ostack_ptr = *ret;
    adj_ostack(1);

    JUMP_OLD;
}


/*
 * Put the package into the PackageDirectory.  Don't incref it.
 */
static enum error_type
define_package_in_PackageDirectory(key, pg, majorversion, minorversion)
    struct object *key;
    struct object *pg;
    int majorversion, minorversion;
{
    struct object *oldarray;
    struct corpus *ocp;
    struct corpus *ncp;
    DICT *dp;
    struct object *obj;
    struct object narr;
    enum error_type err;
    int i, size;

    /*
     * See if there is already an array of existing package versions.
     */
    oldarray = FindObjectInDict(*key, PackageDirectory);

    /*
     * See if this new package has the same version number as an
     * existing one. If it does, then just replace the old package
     * with the new one.
     */
    if (oldarray) {
	ocp = corpus_of(getref(oldarray));
	for (i=0; i < (int)oldarray->value.subarray.length; i++) {
	    assert(ocp->corpus.array.objects[i].type == dictionary_type);
	    dp = dict_of(ocp->corpus.array.objects[i]);
	    assert(dp->ispackage);

            obj = FindObjectInDict(MajorVersion, dp);
            assert(obj && obj->type == integer_type);

	    if (obj && obj->value.integer == majorversion) {
        	obj = FindObjectInDict(MinorVersion, dp);
        	assert(obj && obj->type == integer_type);
		if (obj && obj->value.integer <= minorversion) {
		    /*
		     * Yes! Now, just decref the old entry and whomp
		     * ourselves into their array slot.
		     */
		    object_decref(&ocp->corpus.array.objects[i]);
		    ocp->corpus.array.objects[i] = *pg;
		    return no_error_code;
		} else {
		    /*
		     * If the new minor version is less than the existing
		     * one then we aren't interested. Go away!
		     */
		    return invalidpackage_error_code;
		}
	    }
        }
    }

    /*
     * At this point we need to add the new package as an extra
     * entry so make a new array which is the right size.
     */
    size = 1;
    if (oldarray) {
	assert(is_array_type(oldarray->type));
	assert(oldarray->value.subarray.start == 0);
	/*
	 * REMIND
	 * The number 65535 shouldn't be hard coded.
	 */
        if (oldarray->value.subarray.length == 65535)
	    return dictfull_error_code;
	size += oldarray->value.subarray.length;
    }
    ncp = new_composite(current_pool, &narr, array_type, size,
	(char *)NULL);
    if (!ncp)
	return VMerror_error_code;

    if (oldarray) {
        /*
         * Copy the contents of the old array to the new array.
         */
	for (i=0; i < (int)oldarray->value.subarray.length; i++) {
	    ncp->corpus.array.objects[i] = ocp->corpus.array.objects[i];
	    object_incref(&ncp->corpus.array.objects[i]);
	}
    }

    /*
     * Add the new package to the new array.
     */
    ncp->corpus.array.objects[size-1] = *pg;
    object_incref(pg);

    /*
     * Define the new array of packages into PackageDirectory.
     */
    err = define_object_in_dictionary(*key, narr, PackageDirectory,
	(ENTITY *) 0);

    if (err != no_error_code)
	object_decref(&narr);
    else
        object_decref(pg);

    return err;
}


/*
 * Remove the specified package from PackageDirectory. The majorversion and
 * minorversion number must match exactly.
 */
static enum error_type
delete_package_from_PackageDirectory(key, majorversion, minorversion)
    struct object *key;
    int majorversion, minorversion;
{
    int size;
    int j;
    int i;
    struct object *oldarray;
    struct corpus *ocp;
    struct corpus *ncp;
    DICT *dp;
    struct object *obj;
    struct object narr;
    enum error_type err = no_error_code;

    oldarray = FindObjectInDict(*key, PackageDirectory);
    if (oldarray) {
	ocp = corpus_of(getref(oldarray));
	size = ocp->corpus.array.size;
	for (i=0; i < size; i++) {
	    assert(ocp->corpus.array.objects[i].type == dictionary_type);
	    dp = dict_of(ocp->corpus.array.objects[i]);
	    assert(dp->ispackage);

            obj = FindObjectInDict(MajorVersion, dp);
            assert(obj && obj->type == integer_type);

	    if (obj && obj->value.integer == majorversion) {
        	obj = FindObjectInDict(MinorVersion, dp);
        	assert(obj && obj->type == integer_type);
		if (obj && obj->value.integer == minorversion) {
		    /*
		     * Yes!
		     */
		    if (size == 1) {
			/*
			 * This is the last entry, so just nuke the
			 * entry in the PackageDirectory.
			 */
			DeleteObjectFromDict(*key, PackageDirectory);
		    } else {
			/*
			 * We need a smaller array.
			 */
    			ncp = new_composite(current_pool, &narr, array_type,
			    size-1, (char *)NULL);
			if (!ncp)
			    return VMerror_error_code;
        		/*
			 * Copy the first part, skip the entry we are deleting,
			 * and then copy the second part.
			 */
			for (j=0; j < i; j++) {
	    		    ncp->corpus.array.objects[j] =
				ocp->corpus.array.objects[j];
	    		    object_incref(&ncp->corpus.array.objects[j]);
			}
			for (j=size-1; j > i; j--) {
	    		    ncp->corpus.array.objects[j-1] =
				ocp->corpus.array.objects[j];
	    		    object_incref(&ncp->corpus.array.objects[j-1]);
			}
    			/*
		         * Define the new array of packages into
			 * PackageDirectory.
		         */
		        err = define_object_in_dictionary(*key, narr,
			    PackageDirectory, (ENTITY *) 0);
		        if (err != no_error_code)
			    object_decref(&narr);
		    }
		    return err;
		}
	    }
        }
    }

    /*
     * If they try to undefine a package that doesn't exist
     * then just return without doing anything. This is
     * similar to the undef primitive.
     */
    return no_error_code;
}



static struct object *
find_package_in_PackageDirectory(key, majorversion, minorversion, warn)
    struct object *key;
    int majorversion, minorversion;
    int *warn;
{
    struct object *pg = (struct object *)0;
    struct object *obj;
    struct object *array;
    struct corpus *cp;
    DICT *dp;
    int pgminor = -1;
    int i;

    /*
     * See if there is already an array of existing package versions.
     */
    array = FindObjectInDict(*key, PackageDirectory);

    if (!array)
	return NULL;

    cp = corpus_of(getref(array));
    for (i=0; i < (int)array->value.subarray.length; i++) {
	assert(cp->corpus.array.objects[i].type == dictionary_type);
	dp = dict_of(cp->corpus.array.objects[i]);
	assert(dp->ispackage);

        obj = FindObjectInDict(MajorVersion, dp);
        assert(obj && obj->type == integer_type);

	if (obj && obj->value.integer == majorversion) {
            obj = FindObjectInDict(MinorVersion, dp);
            assert(obj && obj->type == integer_type);
	    if (obj && obj->value.integer > pgminor) {
		/*
		 * We found a new potential match.
		 */
		pg = &cp->corpus.array.objects[i];
		pgminor = obj->value.integer;
	    }
	}
    }

    *warn = (pgminor < minorversion) ? 1: 0;
    return pg;
}


static struct object
open_package_file(key, majorversion, minorversion)
    struct object *key;
    int majorversion, minorversion;
{
    struct object newobj;
    int namelen;
    char *name;
    char buf[1024];

    /*
     * Conjure up a file name based on the key and the
     * majorversion and minorversion numbers.
     */
    switch(key->type) {
    case name_type: {
	struct name_data *kwd;

	kwd = (struct name_data *) entity_addr(getref(key));
	name = kwd->name;
	namelen = kwd->namelen;
	break;
    }

    CaseStringType: {
	struct corpus *cp;

	cp = corpus_of(getref(key));
	name = (char *)cp->corpus.string.chars + key->value.substring.start;
	namelen = key->value.substring.length;
	break;
    }

    default:
	/*
	 * If the key isn't a name or string then we don't
	 * understand how to name that key in the unix file system.
	 * Return as if we simply failed to find a package file with
	 * that name.
	 */
	newobj.type = null_type;
	return newobj;
    }

    /*
     * Figure out the file name of the best matching package file.
     * This is operating environment specific.
     */
    if (!osi_find_package(buf, namelen, name, majorversion, minorversion)) {
	newobj.type = null_type;
	return newobj;
    }

    /*
     * Try to open the file.
     */
    newobj = open_file(buf, strlen(buf), "r", NULL);
    return newobj;
}



static int
ispackage_prim(ee)
    struct execution_environment *ee;
{
    int ispackage;

    /* dictionary => boolean */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type != dictionary_type) {
	declare_error(typecheck);
    }

    ispackage = dict_of(ee->ostack_ptr[-1])->ispackage;
    object_decref(ee->ostack_ptr - 1);
    set_boolean_object(ee->ostack_ptr - 1, ispackage);
    JUMP_OLD;
}


static int
currentpackage_prim(ee)
    struct execution_environment *ee;
{
    struct dstack_ent *ds;
    DICT *dict;

    /* -- => package */

    check_ostackoverflow(1);
    check_dstackunderflow(1, 0);

    clear_object(ee->ostack_ptr);
    if (ee->dstack_ptr > ee->dstack_userdict) {
	ds = ee->dstack_userdict;
	while (--ds != ee->dstack_base) {
	    dict = dict_of(ds->dict);
	    if (dict->ispackage) {
		set_object_from_ref(ee->ostack_ptr, ds->dict);
		incref(ds->dict);
		break;
	    }
	}
    }

    adj_ostack(1);
    JUMP_OLD;
}


void
get_packagestack_as_object(ee, objp)
    struct execution_environment *ee;
    struct object *objp;
{
    int n, length;
    struct corpus *arr;
    struct dstack_ent *src;
    struct object *dst;

    if (ee->process_state == dead_process) {
	clear_object(objp);
	return;
    }

    length = ee->dstack_userdict - ee->dstack_base - 1;
    if (ee->dstack_ptr <= ee->dstack_userdict)
	length = 0;
    else
	length = ee->dstack_userdict - ee->dstack_base - 1;

    if (objp->type == null_type) {
	arr = new_composite(current_pool, objp, array_type, length, (char *)0);
	if (arr == NULL) {
	    clear_object(objp);
	    return;
	}
    } else {
	arr = corpus_of(*objp);
    }

    assert(is_array_type(objp->type));
    assert(is_writeable(objp));

    if (length > (int)objp->value.subarray.length) {
	length = objp->value.subarray.length;
    } else if (length < (int)objp->value.subarray.length) {
	objp->value.subarray.length = length;
    }

    if (ee->savelog) {
	save_array_contents(ee, objp, 0, length);
    }

    if (arr->corpus.array.interest_backptr) {
	remove_array_interest(ee, objp, 0, length);
    }

    n = length;
    src = ee->dstack_base + 1;
    dst = arr->corpus.array.objects + objp->value.subarray.start;
    while (n > 0) {
	object_decref(dst);
	set_object_from_ref(dst, src->dict);
	object_incref(dst);
	src++;
	dst++;
	n--;
    }

    if (arr->corpus.array.interest_backptr) {
	add_array_interest(ee, objp, 0, length);
	refreshWinTree();
    }

    return;
}


static int
packagestack_prim(ee)
    struct execution_environment *ee;
{
    int i, length;
    struct corpus *arr;
    struct object obj;

    /* array => array */

    check_ostackunderflow(1);

    if (!is_array_type(ee->ostack_ptr[-1].type)) {
	declare_error(typecheck);
    }

    get_packagestack_as_object(ee, ee->ostack_ptr - 1);

    JUMP_OLD;
}

/*
 * Maybe it should return two bools, one for major number, and one for minor?
 */
static int
knownpackage_prim(ee)
    struct execution_environment *ee;
{
    struct object *minorversion;
    struct object *majorversion;
    struct object *key;
    struct object *ret;
    struct dstack_ent *ds;
    DICT *dict;
    int warn, found;

    /* key majorversion minorversion => boolean */

    check_ostackunderflow(3);

    minorversion = ee->ostack_ptr - 1;
    majorversion = ee->ostack_ptr - 2;
    key = ee->ostack_ptr - 3;

    if (minorversion->type != integer_type ||
		majorversion->type != integer_type ||
		key->type == null_type) {
        declare_error(typecheck);
    }

    if (is_string_type(key->type)) {
	/* Go ahead and nuke value on stack */
	convert_string_to_name(key);
    }

    ret = find_package_in_PackageDirectory(key, majorversion->value.integer,
        minorversion->value.integer, &warn);
    found = FALSE;
    if (ret) {
	/* Search down package stack for "ret" */
	ds = ee->dstack_userdict;
	while (--ds != ee->dstack_base) {
	    dict = dict_of(ds->dict);
	    if (dict->ispackage && equal_ref(ds->dict, *ret)) {
		found = TRUE;
		if (warn) {
		    package_version_warning(ee, key,
			majorversion->value.integer,
			minorversion->value.integer);
		}
		break;
	    }
	}
    }
    adj_ostack(-2);
    set_boolean_object(ee->ostack_ptr - 1, found);
    JUMP_OLD;
}


/*
 * remove all packages from the package stack.
 * It's similar to cleardictstack.
 */
static int
clearpackagestack_prim(ee)
    register struct execution_environment *ee;
{
    int n;
    int i;
    register struct estack_ent *prevsend;

    /*
     * Figure out how many dictionaries we need to
     * remove. This code assumes we would leave only
     * systemdict and userdict after we finish.
     */
    n = (ee->dstack_userdict - ee->dstack_base) - 1;
    if (n == 0) {
	JUMP_OLD;
    }

    for(i=1; i <= n; i++) {
        deactivate_dict(ee, ee->dstack_userdict[-i].dict);
        decref(ee->dstack_userdict[-i].dict);
    }

    /*
     * Move userdict and all dictionaries above it down by n.
     *
     * Note: this is an overlapping memory copy.
     */
    xnewscopy(ee->dstack_userdict - n, ee->dstack_userdict, 
	(ee->dstack_ptr - ee->dstack_userdict) *
	sizeof(*ee->dstack_ptr));

    /*
     * Use ee->dstack_userdict as a handy pointer to where the new
     * package gets inserted.
     */
    ee->dstack_userdict -= n;
    ee->dstack_lock -= n;
    adj_dstack(-n);

    if (ee->dstack_send > 0)
      ee->dstack_send -= n;

    JUMP_OLD;
}

/*
 * Undef the package from PackageDirectory.
 *
 * REMINDJDN
 * How does this interplay with save/restore?
 */
static int
undefinepackage_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *minorversion;
    register struct object *majorversion;
    register struct object *key;
    enum error_type err;

    check_ostackunderflow(3);

    minorversion = ee->ostack_ptr - 1;
    majorversion = ee->ostack_ptr - 2;
    key = ee->ostack_ptr - 3;

    if (minorversion->type != integer_type ||
		majorversion->type != integer_type ||
		key->type == null_type) {
	declare_error(typecheck);
    }

    if (is_string_type(key->type)) {
	/* Go ahead and nuke value on stack */
	convert_string_to_name(key);
    }

    err = delete_package_from_PackageDirectory(key, majorversion->value.integer,
	minorversion->value.integer);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    adj_ostack(-3);

    JUMP_OLD;
}


static int
countpackagestack_prim(ee)
    register struct execution_environment *ee;
{
    int size;

    check_ostackoverflow(1);
    size = (ee->dstack_userdict - ee->dstack_base) - 1;
    set_integer_object(ee->ostack_ptr, size);
    adj_ostack(1);
    JUMP_OLD;
}



/*
 * This is a total hack just like the rest of the autoload
 * mechanism. The entire thing should be replaced with a new
 * and more generalized notion of magic objects and then autoload
 * should be implemented in terms of it. [jdn]
 *
 * In the meantime, the following 2 operators are called immediately
 * before and after trying to make changes to a package during autoloading.
 * Doing this serves 2 purposes. It turns off the package stack
 * lookup cache (not yet implemented). It also sets an autoload-in-progress
 * bit on the package and on the process. This is then later referenced
 * during dictionary "write" permission checking. Yuck!
 */

static int
beginautoload_prim(ee)
    register struct execution_environment *ee;
{
    struct object *dict;
    DICT *dp;

    check_ostackunderflow(1);

    dict = ee->ostack_ptr - 1;

    if (dict->type != dictionary_type) {
	declare_error(typecheck);
    }

    /*
     * If this isn't a package then we're done. This
     * allows autoload to be used on ordinary dictionaries.
     * It's not clear that this is useful but I'm leaving it
     * in for now.
     */
    dp = dict_of(getref(dict));
    if (dp->ispackage) {
        dp->autoloading++;
        ee->autoload++;
    }

    adj_ostack(-1);
    JUMP_OLD;
}

static int
endautoload_prim(ee)
    register struct execution_environment *ee;
{
    struct object *dict;
    DICT *dp;

    check_ostackunderflow(1);

    dict = ee->ostack_ptr - 1;

    if (dict->type != dictionary_type) {
	declare_error(typecheck);
    }

    /*
     * If this isn't a package then we're done. This
     * allows autoload to be used on ordinary dictionaries.
     * It's not clear that this is useful but I'm leaving it
     * in for now.
     */
    dp = dict_of(getref(dict));
    if (dp->ispackage) {
	assert(dp->autoloading > 0);
	assert(ee->autoload > 0);
        dp->autoloading--;
        ee->autoload--;
    }

    adj_ostack(-1);
    JUMP_OLD;
}



static void
package_push_procs(ee, name)
    struct execution_environment *ee;
    struct object name;
{
    struct dstack_ent *ds;
    DICT *d;
    struct object *obj;

    for (ds = ee->dstack_base;
		(ds < ee->dstack_ptr) && (ds < ee->dstack_userdict);
		ds++) {
	d = dict_of(ds->dict);
	if (d->ispackage) {
	    obj = FindObjectInDict(name, d);
	    if (obj != NULL) {
                /* estack_ptr points to top element */
		if (ee->estack_ptr + 2 > ee->estack_limit) {
		    if (handle_estackoverflow(ee, 2)) {
			return;
		    }
		}
                /* ostack_ptr points above top element */
		if (ee->ostack_ptr + 1 > ee->ostack_limit) {
		    if (handle_ostackoverflow(ee, 1)) {
			return;
		    }
		}

		ee->estack_ptr++;
		estack_p = object_exec;
		estack_cnt = 1;
		estack_ob1 = *obj;
		object_incref(obj);

		set_object_from_ref(ee->ostack_ptr, ds->dict);
		object_incref(ee->ostack_ptr);
		ee->ostack_ptr++;
	    }
	}
    }
}


/*
 * External, non operator, packages interface
 */

void
package_push_beginpackage_procs(ee)
    struct execution_environment *ee;
{
    /* Called from fork_prim, estack points one above top element */
    ee->estack_ptr--;
    assert(ee->estack_ptr < ee->estack_limit);
    package_push_procs(ee, BeginPackageProc);
    assert(ee->estack_ptr < ee->estack_limit);
    ee->estack_ptr++;
}


void
package_push_endpackage_procs(ee)
    struct execution_environment *ee;
{
    /* Called from end_exec, estack points to current element */
    assert(ee->estack_ptr < ee->estack_limit);
    package_push_procs(ee, EndPackageProc);
    assert(ee->estack_ptr < ee->estack_limit);
}


struct object *
find_package(name, majornum, minornum)
    struct object name;
    int majornum, minornum;
{
    struct object *package;
    int warn;

    if (name.type != name_type)
        return NULL;

    package = find_package_in_PackageDirectory(&name,
        majornum, minornum, &warn);

#ifdef DEBUG
    if (package && warn) {
	package_version_warning(NULL, &name, majornum, minornum);
    }
#endif

    return package;
}



void
initialize_package()
{
    struct object o;

    /*
     * Initialize package stuff.
     */
    MajorVersion = new_name_from_str("MajorVersion");
    MinorVersion = new_name_from_str("MinorVersion");
    PackageType = new_name_from_str("PackageType");
    PackageName = new_name_from_str("PackageName");
    BeginPackageProc = new_name_from_str("BeginPackageProc");
    EndPackageProc = new_name_from_str("EndPackageProc");

    PackageDirectory = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 30000, (char *) NULL);
    PackageDirectory->access = readonly_access;
    define_object(system_dictionary, "PackageDirectory", o);
    object_incref(&o);

    shareddict = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 30000, (char *) NULL);
    define_object(system_dictionary, "shareddict", o);
    object_incref(&o);

    /*
     * Add the package-related operators.
     */
    define_operator("beginpackage", beginpackage_prim);
    define_operator("clearpackagestack", clearpackagestack_prim);
    define_operator("countpackagestack", countpackagestack_prim);
    define_operator("currentpackage", currentpackage_prim);
    define_operator("definepackage", definepackage_prim);
    define_operator("endpackage", endpackage_prim);
    define_operator("findpackage", findpackage_prim);
    define_operator("knownpackage", knownpackage_prim);
    define_operator("packagestack", packagestack_prim);
    define_operator("undefinepackage", undefinepackage_prim);

    define_debug_operator(".beginpackage_cont", beginpackage_cont);
    define_debug_operator(".findpackage_cont", findpackage_cont);
}


dno_ps_package(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("ispackage?", ispackage_prim, NeWSPackage);
    define_package_operator("beginautoload", beginautoload_prim, NeWSPackage);
    define_package_operator("endautoload", endautoload_prim, NeWSPackage);
}

