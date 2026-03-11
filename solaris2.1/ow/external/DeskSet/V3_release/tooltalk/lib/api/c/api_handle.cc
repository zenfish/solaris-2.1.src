/*
 *
 * api_handle.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Handle functions.  Messages and patterns are passed over the
 * API layer by referring to "opaque handles".  These opaque
 * handles are, abstractly, indexes into a list of "real"
 * _Tt_message_ptr and _Tt_pattern_ptr values.  
 */

#include "mp/mp.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"

/*
 * construct a new _Tt_api_handle_table.  This is only done once per
 * process, when tt_open() is called.
 */



_Tt_api_handle_table::
_Tt_api_handle_table()
{	
	content = new _Tt_api_handle_list;
}

/*
 * Look up a _Tt_message given its API handle.  Since the handle is
 * really the address of the _Tt_api_handle instance for the message,
 * this is quick, but obscure.
 */
_Tt_message_ptr _Tt_api_handle_table::
lookup_msg(Tt_message h)
{
	if ((Tt_message)0 == h) {
		return 0;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		return t->mptr();
	}
}


/*
 * Look up a _Tt_pattern given its API handle.  Since the handle is
 * really the address of the _Tt_api_handle instance for the pattern,
 * this is quick, but obscure.
 */
_Tt_pattern_ptr _Tt_api_handle_table::
lookup_pat(Tt_pattern h)
{
	if ((Tt_pattern)0 == h) {
		return 0;
	} else {
		_Tt_api_handle_ptr t = (_Tt_api_handle *)h;
		return t->pptr();
	}
}

/*
 * Look up a _Tt_pattern given its pattern id.
 */
_Tt_pattern_ptr _Tt_api_handle_table::
lookup_pat_by_id(_Tt_string pat_id)
{
	_Tt_api_handle_list_cursor c(content);
	_Tt_pattern_ptr x;
	_Tt_string x_id;

	while (c.next()) {
		if (!c->pptr().is_null()) {
			x = c->pptr();
			x_id = x->id();
			if (pat_id == x_id) {
				return x;
			}
		}
	}
        return 0;
}

/*
 * Look up a _Ls_link_filter given its API handle.  Since the handle is
 * really the address of the _Tt_api_handle instance for the filter,
 * this is quick, but obscure.
 */
#ifdef LINK_MANAGER
_Ls_link_filter_ptr _Tt_api_handle_table::
lookup_filter(Ls_filter h)
{
	if ((Ls_filter)0 == h) {
		return 0;
	} else {
		_Tt_api_handle_ptr t = (_Tt_api_handle *)h;
		return t->fptr();
	}
}
#endif /* LINK_MANAGER */


/*
 * Look up a handle for the given _Tt_message.  Since the MP
 * layer may give us back a different instance of its _Tt_message
 * for a reply, we have to compare using the _Tt_message::is_equal()
 * method to compare the messages by id, not address.  If the incoming
 * message_ptr is found, replace the mptr in the handle with the
 * new version, which may have updated values (e.g. out args filled
 * in.)
 */
Tt_message _Tt_api_handle_table::
lookup_mhandle(_Tt_message_ptr m)
{
	// keep a cache of our last hit to avoid lookups
	if (! last_mhandle.is_null()) {
		if (m->is_equal(last_mhandle->mptr())) {
			last_mhandle->mptr()->update_message(m);
			return((Tt_message)last_mhandle.c_pointer());
		}
	}

	_Tt_api_handle_list_cursor c(content);
	_Tt_message_ptr x;

	while (c.next()) {
		x = c->mptr();
		if (!x.is_null()) {
			if (x->is_equal(m)) {
				x->update_message(m);
				last_mhandle = *c;
				return (Tt_message)last_mhandle.c_pointer();
			}
		}
	}
	// not found, add an entry
	if (((_Tt_c_message *)m.c_pointer())->is_a_diff()) {
		return((Tt_message)0);
	}
	_Tt_api_handle_ptr n = new _Tt_api_handle;
	n->ptr_set(m);
	content->push(n);
	last_mhandle = n;
	return (Tt_message)last_mhandle.c_pointer();
}

/*
 * Look up a handle for the given _Tt_pattern.  Since the MP
 * layer may give us back a different instance of its _Tt_pattern
 * after a match, we have to
 * compare the patterns by id, not address.
 */
Tt_pattern _Tt_api_handle_table::
lookup_phandle(_Tt_pattern_ptr p)
{
	_Tt_api_handle_list_cursor c(content);
	_Tt_pattern_ptr x;

	while (c.next()) {
		x = c->pptr();
		if (!x.is_null()) {
			if (p->id() == x->id()) {
				c->ptr_set(p);
				return (Tt_pattern)((*c).c_pointer());
			}
		}
	}

	// not found, add an entry
	
	_Tt_api_handle_ptr n = new _Tt_api_handle;
	n->ptr_set(p);
	content->push(n);
        return (Tt_pattern)n.c_pointer();

}

/*
 * Look up a handle for the given _Ls_link_filter.  
 */
#ifdef LINK_MANAGER
Ls_filter _Tt_api_handle_table::
lookup_fhandle(_Ls_link_filter_ptr f)
{
	_Tt_api_handle_list_cursor c(content);
	_Ls_link_filter_ptr x;

	while (c.next()) {
		x = c->fptr();
		if (!x.is_null()) {
			if (f.is_eq(x)) {
				return (Ls_filter)((*c).c_pointer());
			}
		}
	}

	// not found, add an entry
	
	_Tt_api_handle_ptr n = new _Tt_api_handle;
	n->ptr_set(f);
	content->push(n);
        return (Ls_filter)n.c_pointer();

}
#endif /* LINK_MANAGER */

/*
 * Remove the handle for the given _Tt_message_ptr.  Use the is_equal
 * method, as in lookup.
 */
void _Tt_api_handle_table::
clear(_Tt_message_ptr m)
{
	_Tt_api_handle_list_cursor	c(content);
	_Tt_message_ptr			x;

	while (c.next()) {
		x = c->mptr();
		if (!x.is_null()) {
			if (x->is_equal(m)) {
				c.remove();
			}
		}
	}
}


/*
 * Remove the handle for the given _Tt_pattern_ptr.  Use the is_equal
 * method, as in lookup.
 */
void _Tt_api_handle_table::
clear(_Tt_pattern_ptr p)
{
	_Tt_api_handle_list_cursor 	c(content);
	_Tt_pattern_ptr			pc;
	
	while (c.next()) {
		pc = c->pptr();
		if (!pc.is_null()) {
			if (p->id() == pc->id()) {
				c.remove();
			}
		}
	}
}

/*
 * Remove the handle for the given _Tt_pattern_ptr.  Use pointer comparison.
 */
#ifdef LINK_MANAGER
void _Tt_api_handle_table::
clear(_Ls_link_filter_ptr p)
{
	_Tt_api_handle_list_cursor c(content);
	_Ls_link_filter_ptr x;
	
	while (c.next()) {
		x = c->fptr();
		if (!x.is_null()) {
			if (p.is_eq(x)) {
				c.remove();
			}
		}
	}
}
#endif /* LINK_MANAGER */

/*
 * Remove the handle for the given Tt_message.  By hackish casting
 * we can get directly to the _Tt_api_handle element, but to delete
 * it we have to scan the whole list, as there is no cursor "GOTO".
 */
void _Tt_api_handle_table::
clear(Tt_message p)
{
	_Tt_api_handle_list_cursor c(content);
	
	while (c.next()) {
		if ((void *)((*c).c_pointer()) == (void *)p) {
			if ((*c).is_eq(last_mhandle)) {
				last_mhandle = (_Tt_api_handle *)0;
			}
			c.remove();
		}
	}
}
 
/*
 * Remove the handle for the given Tt_pattern.  By hackish casting
 * we can get directly to the _Tt_api_handle element, but to delete
 * it we have to scan the whole list, as there is no cursor "GOTO".
 */
void _Tt_api_handle_table::
clear(Tt_pattern p)
{
	_Tt_api_handle_list_cursor c(content);
	
	while (c.next()) {
		if ((void *)((*c).c_pointer()) == (void *)p) {
			c.remove();
		}
	}
}

/*
 * Remove the handle for the given Ls_filter.  By hackish casting
 * we can get directly to the _Tt_api_handle element, but to delete
 * it we have to scan the whole list, as there is no cursor "GOTO".
 */
#ifdef LINK_MANAGER
void _Tt_api_handle_table::
clear(Ls_filter f)
{
	_Tt_api_handle_list_cursor c(content);
	
	while (c.next()) {
		if ((void *)((*c).c_pointer()) == (void *)f) {
			c.remove();
		}
	}
}
#endif /* LINK_MANAGER */


/*
 * Store userdata for a _Tt_message given its API handle.  
 */
void _Tt_api_handle_table::
store(Tt_message h, int key, void *userdata)
{
	if ((Tt_message)0 == h) {
		return;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		t->store(key, userdata);
	}
}

/*
 * Store userdata for a _Tt_pattern given its API handle.  
 */
void _Tt_api_handle_table::
store(Tt_pattern h, int key, void *userdata)
{
	if ((Tt_pattern)0 == h) {
		return;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		t->store(key, userdata);
	}
}


/*
 * Fetch userdata for a _Tt_message given its API handle.  
 */
void *  _Tt_api_handle_table::
fetch(Tt_message h, int key)
{
	if ((Tt_message)0 == h) {
		return 0;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		return t->fetch(key);
	}
}

/*
 * Fetch userdata for a _Tt_pattern given its API handle.  
 */
void *  _Tt_api_handle_table::
fetch(Tt_pattern h, int key)
{
	if ((Tt_pattern)0 == h) {
		return 0;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		return t->fetch(key);
	}
}

/*
 * Store callback for a _Tt_message given its API handle.  
 */
void _Tt_api_handle_table::
add_callback(Tt_message h, Tt_message_callback cb)
{
	if ((Tt_message)0 == h) {
		return;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		t->add_callback(cb);
	}
}

/*
 * Store callback for a _Tt_pattern given its API handle.  
 */
void _Tt_api_handle_table::
add_callback(Tt_pattern h, Tt_message_callback cb)
{
	if ((Tt_pattern)0 == h) {
		return;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		t->add_callback(cb);
	}
}

/*
 * Run callbacks for a Tt_message given its API handle and the handle
 * of the pattern it matched
 */
Tt_callback_action _Tt_api_handle_table::
run_message_callbacks(Tt_message h, Tt_pattern ph)
{
	if ((Tt_message)0 == h) {
		return TT_CALLBACK_CONTINUE;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		return t->run_callbacks(h,ph);
	}
}

/*
 * Run callbacks for a Tt_pattern given its API handle and the API handle
 * of the message that matched it.
 */
Tt_callback_action _Tt_api_handle_table::
run_pattern_callbacks(Tt_pattern h, Tt_message mh)
{
	if ((Tt_pattern)0 == h) {
		return TT_CALLBACK_CONTINUE;
	} else {
		_Tt_api_handle_ptr	t = (_Tt_api_handle *)h;
		return t->run_callbacks(mh,h);
	}
}


void 
_tt_api_handle_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_api_handle *)obj)->print(fs);
}

/*
 * Print the whole table
 */
void _Tt_api_handle_table::
print(FILE *f) const
{
	(void)fprintf(f,"_Tt_api_handle_table at %x <\n",(int)this);
	content->print(_tt_api_handle_print, f);
	(void)fprintf(f,">\n");
}


//----------------------------------------------------------------------
//
// _Tt_api_handle methods
//
//----------------------------------------------------------------------

/*
 * Construct a _Tt_api_handle
 */
_Tt_api_handle::
_Tt_api_handle()
{
	udlp = new _Tt_api_userdata_list;
	cblp = new _Tt_api_callback_list;
}


_Tt_api_handle::
~_Tt_api_handle()
{
}


/*
 * Set to point to a message
 */
void _Tt_api_handle::
ptr_set(_Tt_message_ptr p)
{

	_mptr = p;
	_pptr = (_Tt_pattern *)0;
#ifdef LINK_MANAGER
	_fptr = (_Ls_link_filter *)0;
#endif /* LINK_MANAGER */
}

/*
 * Set to point to a pattern
 */
void _Tt_api_handle::
ptr_set(_Tt_pattern_ptr p)
{

	_pptr = p;
	_mptr = (_Tt_message *)0;
#ifdef LINK_MANAGER
	_fptr = (_Ls_link_filter *)0;
#endif /* LINK_MANAGER */
}

/*
 * Set to point to a filter
 */
#ifdef LINK_MANAGER
void _Tt_api_handle::
ptr_set(_Ls_link_filter_ptr p)
{

	_fptr = p;
	_pptr = (_Tt_pattern *)0;
	_mptr = (_Tt_message *)0;
}
#endif /* LINK_MANAGER */

/*
 * Store userdata under a key
 */
void _Tt_api_handle::
store(int key, void *userdata)
{
	_Tt_api_userdata_list_cursor c(udlp);

	while (c.next()) {
		if (c->key == key) {
			c->userdata = userdata;
			return;
		}
	}
	// No userdata list element exists for this key.
	_Tt_api_userdata_ptr n = new _Tt_api_userdata;
	n->key = key;
	n->userdata = userdata;
	udlp->push(n);
}

/*
 * Fetch userdata previously stored under a key
 */
void * _Tt_api_handle::
fetch(int key)
{
	_Tt_api_userdata_list_cursor c(udlp);

	while (c.next()) {
		if (c->key == key) {
			return c->userdata;
		}
	}
	// No userdata list element exists for this key.
	return (void *) 0;
}

/*
 * Store callback
 */
void _Tt_api_handle::
add_callback(Tt_message_callback f)
{
	// No userdata list element exists for this key.
	_Tt_api_callback_ptr n = new _Tt_api_callback;
	n->callback = f;
	cblp->push(n);
}


/*
 * Run the callbacks stored on this handle, passing the message and
 * pattern handles to each
 */
Tt_callback_action _Tt_api_handle::
run_callbacks(Tt_message mh, Tt_pattern ph)
{
	Tt_callback_action result = TT_CALLBACK_CONTINUE;
	_Tt_api_callback_list_cursor c(cblp);

	while (result==TT_CALLBACK_CONTINUE && c.next()) {
		result = (c->callback)(mh,ph);
	}
	return result;
}

// These access functions are prime candidates for inlining, but
// for now they're broken out since I need to set breakpoints
// in them.

_Tt_message_ptr _Tt_api_handle::
mptr()
{
	return _mptr;
}

_Tt_pattern_ptr _Tt_api_handle::
pptr()
{
	return _pptr;
}

#ifdef LINK_MANAGER
_Ls_link_filter_ptr _Tt_api_handle::
fptr()
{
	return _fptr;
}
#endif /* LINK_MANAGER */

void
_tt_api_userdata_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_api_userdata *)obj)->print(fs);
}


/*
 * Print a _Tt_api_handle
 */
void _Tt_api_handle::
print(FILE *f) const
{
	(void)fprintf(f,"_Tt_api_handle at %x\n",(int)this);
}

/*
 * Print userdata pairs
 */
void _Tt_api_userdata::
print(FILE *f) const
{
	(void)fprintf(f,"_Tt_api_userdata at %#x < Key: %d, Value %#x>\n",
		      (int)this, key, (int)userdata);
}

/*
 * Print callbacks
 */
void _Tt_api_callback::
print(FILE *f) const
{
	(void)fprintf(f,"_Tt_api_callback at %#x < Callback at: %#x>\n",
		      (int)this, (int)callback);
}

_Tt_api_callback::
_Tt_api_callback()
{
}

_Tt_api_callback::
~_Tt_api_callback()
{
}


_Tt_api_handle_table::
~_Tt_api_handle_table()
{
}

_Tt_api_userdata::
_Tt_api_userdata()
{
}

_Tt_api_userdata::
~_Tt_api_userdata()
{
}
