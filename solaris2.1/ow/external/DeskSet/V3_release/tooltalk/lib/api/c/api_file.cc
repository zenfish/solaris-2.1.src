/*
 *
 * api_file.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include "mp/mp.h"
#include "dm/dm.h"
#include "dm/dm_oid.h"
#include "dm/dm_path.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"

static Tt_filter_action _tt_gather_specs(const char *spec_id,
					 void * /*context*/, void *specs );
static Tt_filter_action _tt_filter_callback(Tt_filter_function fn,
					    _Tt_string nodeid,
					    void *context,
					    void *accumulator);


/************************************************************************
* File Functions (FSpec A.3)						*
************************************************************************/

Tt_status 
tt_file_join(const char *filepath)
{
	return _tt_file_join(filepath);
}

Tt_status 
tt_file_objects_query(const char *filepath, Tt_filter_function filter,
		    void *context, void *accumulator)
{
	return _tt_file_objects_query(filepath, filter,
				   context, accumulator);
}	

Tt_status 
tt_file_quit(const char *filepath)
{
	return _tt_file_quit(filepath);
}

Tt_status 
tt_file_copy(const char *oldfilepath, const char *newfilepath)
{
	return _tt_file_copy(oldfilepath, newfilepath);
}

Tt_status 
tt_file_move(const char *oldfilepath, const char *newfilepath)
{
	return _tt_file_move(oldfilepath, newfilepath);
}

Tt_status 
tt_file_destroy(const char *filepath)
{
	return _tt_file_destroy(filepath);
}




/* 
 * Joins the given file. This causes the file to be the default file and,
 * if a session has been joined, modifies the file scope patterns to
 * include this file explicitly.
 */
Tt_status
_tt_file_join(const char *filepath)
{
 	_Tt_file_ptr	f;
  	Tt_status	status;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(filepath)) {
		return TT_ERR_POINTER;
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	// if we've already joined the file we don't need
	// to do a create. We know we've joined the file
	// because it's already in the file cache
	if (! _tt_mp->find_file(abspath, f, 1)) {
		return(TT_ERR_FILE);
	}
	status = f->c_join(_tt_mp->default_procid());
 
  	if (status == TT_OK) {
  		_tt_mp->default_c_procid()->set_default_file(abspath);
 	}
  	return(status);
}

/* 
 * Quits the file named by filepath. Any currently registered patterns
 * with file scope have the file removed from their file values. If the
 * named file is the default file, the file default is nulled.
 */
Tt_status
_tt_file_quit(const char *filepath)
{
 	_Tt_file_ptr	f;
  	Tt_status	status;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(filepath)) {
		return TT_ERR_POINTER;
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	if (!_tt_mp->find_file(abspath, f, 0)) {
		return(TT_ERR_FILE);
	}
	status = f->c_quit(_tt_mp->default_procid());
  	if (status == TT_OK) {
		if (_tt_mp->default_c_procid()->default_file() == abspath) {
			_tt_mp->default_c_procid()->set_default_file((char *)0);
		}
 	}
  	return(status);
}

/* 
 * Tells TT the filetree rooted at filepath is gone.
 * All specs of objects in the filetree are destroyed.
 */
Tt_status
_tt_file_destroy(const char *filepath)
{
 	_Tt_file_ptr	f;
  	Tt_status	status;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(filepath)) {
		return TT_ERR_POINTER;
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	if (!_tt_mp->find_file(abspath, f, 1)) {
		return(TT_ERR_FILE);
	}
	status = f->destroy_recursive();
  	return(status);
}

/* 
 * Tells TT the filetree rooted at filepath has been moved.
 * All specs of objects in the filetree are moved.
 * Destroys the objects in the destination filetree,
 * since a spec-merging facility would be dangerous to use,
 * and no fun to write.
 */
Tt_status
_tt_file_move(const char * oldfilepath, const char *newfilepath)
{
 	_Tt_file_ptr	f;
  	Tt_status	status;

	INITCHECK;

	Tt_status err = _tt_file_destroy( newfilepath );
	if (tt_is_err(err)) {
		return err;
	}

	if (TT_OK!=tt_ptr_error(oldfilepath)) {
		return TT_ERR_POINTER;
	}
	_Tt_string old_abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(oldfilepath, old_abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	if (!_tt_mp->find_file(old_abspath, f, 1)) {
		return(TT_ERR_FILE);
	}
	_Tt_string new_abspath;
	dmerr = _tt_abs_path_of(newfilepath, new_abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	_Tt_oid_ptr what_for;
	status = f->move( new_abspath, what_for );
  	return(status);
}

/* 
 * Tells TT the file named by filepath has been copied.
 * All specs of objects in the file are copied.  (But not links?)
 */
Tt_status
_tt_file_copy(const char *oldfilepath, const char *newfilepath)
{
	_Tt_string_list_ptr    *specs;
	Tt_status		err;
	Tt_status		worst_err = TT_OK;

#define CONTINUE_ON_ERR(the_err)	\
	if (TT_WRN_LAST < the_err) {	\
		worst_err = the_err;	\
		continue;		\
	}

	INITCHECK;
	if (TT_OK != tt_ptr_error(oldfilepath)) {
		return TT_ERR_POINTER;
	}
	if (TT_OK != tt_ptr_error(newfilepath)) {
		return TT_ERR_POINTER;
	}

	specs = new _Tt_string_list_ptr( new _Tt_string_list );
	err = tt_file_objects_query( oldfilepath, _tt_gather_specs,
				     NULL, specs );
	if (TT_WRN_LAST < err) {
		return err;
	}
	_Tt_string_list_cursor spec_cursor( *specs );
	while (spec_cursor.next()) {
		_Tt_string _old_spec = *spec_cursor;
		char *old_spec = (char *)_old_spec;
		char *new_spec = tt_spec_create( newfilepath );
		err = tt_ptr_error( new_spec );
		CONTINUE_ON_ERR(err);
		char *spec_type = tt_spec_type( old_spec );
		err = tt_ptr_error( spec_type );
		CONTINUE_ON_ERR(err);
		err = tt_spec_type_set( new_spec, spec_type );
		CONTINUE_ON_ERR(err);
		int num_props = tt_spec_propnames_count( old_spec );
		err = tt_int_error( num_props );
		CONTINUE_ON_ERR(err);
		for (int p = 0; p < num_props; p++) {
			char *pname = tt_spec_propname( old_spec, p );
			err = tt_ptr_error( pname );
			CONTINUE_ON_ERR(err);
			int num_vals = tt_spec_prop_count( old_spec, pname );
			err = tt_int_error( num_vals );
			CONTINUE_ON_ERR(err);
			for (int v = 0; v < num_vals; v++) {
				unsigned char  *prop_val;
				int		val_len;

				err = tt_spec_bprop( old_spec, pname, v,
						     &prop_val, &val_len );
				CONTINUE_ON_ERR(err);
				err = tt_spec_bprop_add( new_spec, pname,
							 prop_val, val_len );
				CONTINUE_ON_ERR(err);
			}
		}
		err = tt_spec_write( new_spec );
		CONTINUE_ON_ERR(err);
	}
	delete specs;
	return worst_err;
#undef CONTINUE_ON_ERR
}

/* 
 * Invokes filter on all the nodes contained in filepath until all the
 * nodes have been visited or filter returns "TT_FILTER_STOP". `context'
 * and `accumulator' can be used to pass in context information to the
 * filter and accumulate results.
 */
Tt_status
_tt_file_objects_query(const char * filepath, Tt_filter_function filter,
		     void * context, void * accumulator)
{
 	_Tt_file_ptr	f;
  	Tt_status	status;

	INITCHECK;
	if (TT_OK!=tt_ptr_error(filepath)) {
		return TT_ERR_POINTER;
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	if (! _tt_mp->find_file(abspath, f, 1)) {
		return(TT_ERR_FILE);
	}
	status = f->query(_tt_filter_callback, filter, context, accumulator);
	return status;
}

Tt_filter_action
_tt_filter_callback(Tt_filter_function fn, _Tt_string nodeid,
		    void *context, void *accumulator)
{
	char *temp_nodeid = _tt_strdup(nodeid);
	Tt_filter_action ret_val = (*fn)(temp_nodeid, context, accumulator);
	_tt_free(temp_nodeid);
	return ret_val;
}

/*
 * _tt_gather_specs() - Service routine for tt_file_copy()
 */
static Tt_filter_action
_tt_gather_specs( const char *spec_id, void * /*context*/, void *specs )
{
	_Tt_string id = spec_id;
	(*(_Tt_string_list_ptr *)specs)->push( id );
	return TT_FILTER_CONTINUE;
}
