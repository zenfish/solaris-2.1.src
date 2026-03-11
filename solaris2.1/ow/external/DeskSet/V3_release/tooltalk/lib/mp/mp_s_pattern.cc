/*
 *
 * mp_s_pattern.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_message.h>
#include <mp/mp_node.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>
#include <util/tt_enumname.h>
#include <util/tt_trace.h>
#include <util/tt_global_env.h>

/* 
 * Creates a pattern from a signature object. 
 */
_Tt_pattern::
_Tt_pattern(_Tt_signature_ptr &sig)
{
	base_constructor();
	set_id(_tt_mp->initial_session->id());
	set_category(sig->category());
	add_scope(sig->scope());
	add_op(sig->op());
	if (sig->opnum() != -1) {
		add_opnum(sig->opnum());
	}
	add_handler_ptype(sig->ptid());
	if (sig->otid().len() > 0) {
		add_otype(sig->otid());
		add_paradigm(TT_OTYPE);
		add_paradigm(TT_OBJECT);
	} else {
		add_paradigm(TT_PROCEDURE);
	}
	add_reliability(sig->reliability());
	add_message_class(sig->message_class());
}



/* 
 * Matches a pattern with a message and returns a number indicating
 * how well the pattern matches the message. 0 indicates no match
 * whereas a positive number indicates some level of matching. The
 * greater the level, the "better" the pattern matches the message.
 * A level of 1 indicates all the pattern fields are wildcards so
 * this is the minimum level of matching. Any level greater than 1
 * is controlled by the number returned from each field match. Thus
 * twiddling these numbers gives some control as to what field matches
 * are to be considered more important than others.
 */
int _Tt_pattern::
match(const _Tt_message_ptr &mptr)
{
	int			tm = 1;
	_Tt_trace		t(_tt_global->tstream,
				  "* BEGIN PATTERN_MATCH\n",
				  "* END PATTERN_MATCH\n",
				  _tt_s_mp->trace_on);
	_Tt_s_message		*message = (_Tt_s_message *)(mptr.c_pointer());


	if (_tt_s_mp->trace_on) {
		print(_tt_global->tstream);
		fprintf(_tt_global->tstream,"\n");
	}
	// The code for this method is quite repetitive. For each
	// field, the list is checked to see if there are any values. If
	// there are and the appropiate match method returns 0 then the
	// pattern fails to match. The only exception is match_scopes
	// which defaults to not matching if there are no values specified.


	// Note that this function doesn't match the op field of the
	// message. The reason is that it assumes that patterns are
	// hashed on the basis of the op field so it would be
	// redundant to check the op field here.

	if (_reliabilities != 0) {
		if (!(_reliabilities&(1<<message->reliability()))) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: reliability mismatch\n");
			}
			return(0);
		}
		tm++;
	}

	if (_states != 0) {
		if (!(_states&(1<<message->state()))) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: state mismatch\n");
			}
			return(0);
		}
		tm++;
	}
	if (_classes != 0) {
		if (!(_classes&(1<<TT_CLASS_UNDEFINED))
		    && !(_classes&(1<< message->message_class()))) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: class mismatch\n");
			}
				 
			return(0);
		}
		tm++;
	}
	if (_paradigms != 0) {
		if (!(_paradigms&(1<<message->paradigm()))) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: paradigm mismatch\n");
			}
			return(0);
		}
		tm++;
	}


	if (_handlers->count()) {
		_Tt_string		h;

		if (! message->handler().is_null()) {
			h = message->handler()->id();
		}
		if (! match_field(h, _handlers, tm, _tt_s_mp->trace_on,
				  "--> failed: handler mismatch\n")) {
			return(0);
		}
	}
	if (message->paradigm() == TT_HANDLER && _handlers->count()==0) {
		if (_tt_s_mp->trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: handler mismatch\n");
		}
		return(0);
	}
	if (_handler_ptypes->count() &&
	    ! match_field(message->handler_ptype(), _handler_ptypes,
			  tm, _tt_s_mp->trace_on,
			  "--> failed: handler_ptype mismatch\n" )) {
		return(0);
	}


	if (! match_scopes(message, tm, _tt_s_mp->trace_on)) {
		return(0);
	}
	if (message->scope() == TT_SESSION) {
		if (_files->count() &&
		    ! match_field(message->file(), _files,
				  tm, _tt_s_mp->trace_on,
				  "--> failed: file mismatch\n")) {
			return(0);
		}
	}
	if (_objects->count() &&
	    ! match_field(message->object(), _objects,
			  tm, _tt_s_mp->trace_on,
			  "--> failed: object mismatch\n")) {
		return(0);
	}

	if (_otypes->count() &&
	    ! match_field(message->otype(), _otypes,
			  tm, _tt_s_mp->trace_on,
			  "--> failed: otype mismatch\n")) {
		return(0);
	}
	if (_senders->count() &&
	    ! match_field(message->sender()->id(), _senders,
			  tm, _tt_s_mp->trace_on,
			  "--> failed: sender mismatch\n")) {
		return(0);
	}

	if (_sender_ptypes->count() &&
	    ! match_field(message->sender_ptype(), _sender_ptypes,
			  tm, _tt_s_mp->trace_on,
			  "--> failed: sender_ptype mismatch\n")) {
		return(0);
	}


	if (_args->count() &&  ! match_args(mptr, tm, _tt_s_mp->trace_on)) {
		return(0);
	}

	if (_tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream, "--> succeeded: score=%d\n", tm);
	}
	return(tm);
}




/* 
 * Matching functions. Each matching function returns 0 if the list of
 * fields is empty (ie. wildcard matching) or there was a value but it
 * didn't match. A value greater than 0 is returned if there was a
 * value that matched.
 * 
 * The only exception to this is match_scopes which doesn't allow
 * wildcard matching.
 */
int _Tt_pattern::
match_field(int val, _Tt_int_rec_list_ptr &pvals, int &tm,
	    int trace_on, const char *ts)
{
	_Tt_int_rec_list_cursor c(pvals);

	while (c.next()) {
		if (val == c->val) {
			tm++;
			return(1);
		}
	}
	if (trace_on) {
		fprintf(_tt_global->tstream, ts);
	}
	return(0);
}



     
int _Tt_pattern::
match_field(_Tt_string &val, _Tt_string_list_ptr &pvals,
	    int &tm, int trace_on, const char *ts)
{
	_Tt_string_list_cursor c(pvals);

	if (val.len() != 0) {
		while (c.next()) {
			if (val == *c) {
				tm++;
				return(1);
			}
		}
	}
	if (trace_on) {
		fprintf(_tt_global->tstream, ts);
	}
	return(0);
}


int _Tt_pattern::
match_scopes(const _Tt_message_ptr &m, int &tm, int trace_on)
{
	Tt_scope	s = m->scope();
	int		rval;

	switch (s) {
	      case TT_FILE:
		if (    (! (_scopes & (1<<TT_FILE)))
		     && (! (_scopes & (1<<TT_BOTH))))
		{
			if (trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: scope mismatch\n");
			}
		}
		break;
	      case TT_FILE_IN_SESSION:
		if (! (_scopes & (1<<TT_FILE_IN_SESSION))) {
			if (trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: scope mismatch\n");
			}
		}
		break;
	      case TT_SESSION:
		if (    (! (_scopes & (1<<TT_SESSION)))
		     && (! (_scopes & (1<<TT_BOTH))))
		{
			if (trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: scope mismatch\n");
			}
		}
		break;
	      case TT_BOTH:
		if (    (! (_scopes & ((1<<TT_SESSION) + (1<<TT_FILE))))
		     && (! (_scopes & ((1<<TT_BOTH)))))
		{
			if (trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: scope mismatch\n");
			}
			return 0;
		}
		break;
	}

	if (s != TT_FILE &&
	    (m->session().is_null() || _sessions->count() == 0)) {
		// if no session, can't match
		if (trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: scope mismatch(pattern doesn't match session id)\n");
		}
		return 0;
	}

	switch (s) {
	      case TT_FILE:
		return(match_field(m->file(), _files,
				   tm, trace_on,
				   "--> failed: file mismatch\n"));
	      case TT_FILE_IN_SESSION:
		if (match_field(m->session()->id(), _sessions,
				tm, trace_on,
				"--> failed: session mismatch\n")) {
			return(match_field(m->file(), _files,
					   tm, trace_on,
					   "--> failed: file mismatch\n"));
		} else {
			return(0);
		}
	      case TT_SESSION:
		if (in_session()) {
			return(1);
		} else 	if (trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: session mismatch");
		}
		return(0);
	      case TT_BOTH:
		rval = (match_field(m->session()->id(), _sessions, tm, 0,  "")
			+
			match_field(m->file(), _files, tm, 0, ""));
		if (rval == 0 && trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: file and session mismatch\n");
		}
		return(rval);
	      case TT_SCOPE_NONE:
	      default:
		if (trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: bad scope specifier\n");
		}
		return(0);
	}
}


int _Tt_pattern::
match_args(const _Tt_message_ptr &m, int &tm, int trace_on)
{
	if (m->args()->count() == 0) {
		// arg matching was specified but the
		// message doesn't contain any args.
		if (trace_on) {
			fprintf(_tt_global->tstream,
				"--> failed: args mismatch\n");
		}
		return(0);
	}

	_Tt_arg_list_cursor p_args(_args);
	_Tt_arg_list_cursor m_args(m->args());


	while (p_args.next() && m_args.next()) {
		if (! p_args->is_match(*m_args)) {
			if (trace_on) {
				fprintf(_tt_global->tstream,
					"--> failed: args mismatch\n");
			}
			return(0);
		}
	}
	tm++;	
	return(1);
}


/*
 * methods and functions associated with printing patterns
 */
static const char *
int_to_class(int r)
{
	return(_tt_enumname((Tt_class)r));
}

static const char *
int_to_paradigm(int r)
{
	return(_tt_enumname((Tt_address) r));
}

static const char *
int_to_state(int r)
{
	return(_tt_enumname((Tt_state) r));
}

static const char *
int_to_scope(int r)
{
	return(_tt_enumname((Tt_scope) r));
}


static void
print_enum_mask(FILE *fs, int start, int end, int mask,
		const char *(*ppfn)(int a))
{
	int	i;

	for (i=start;i<end;i++) {
		if (mask&(1<<i)) {
			fprintf(fs,"%s ", (*ppfn)(i));
		}
	}
	fprintf(fs,"\n");
}

void
_tt_int_rec_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_int_rec *)obj)->print(fs);
}

/* 
 * Prints out a pattern object. Used only for debugging.
 */
void _Tt_pattern::
print(FILE *fs) const
{
	fprintf(fs, "_Tt_pattern {\n");
	fprintf(fs, "id:\t\t");
	_pattern_id.print(fs);
	fprintf(fs, "\n\ncategory:\t%s",_tt_enumname(_category));
	if (_classes != 0) {
		fprintf(fs, "\nclasses:\t\t");
		print_enum_mask(fs,(int)TT_CLASS_UNDEFINED,(int)TT_CLASS_LAST,
				_classes, int_to_class);

	}
	if (_states != 0) {
		fprintf(fs, "\nstates:\t\t");
		print_enum_mask(fs,(int)TT_CREATED, (int)TT_STATE_LAST,
				_states, int_to_state);
	}
	if (_paradigms != 0) {
		fprintf(fs, "\nparadigms:\t");
		print_enum_mask(fs,(int)TT_PROCEDURE,(int)TT_HANDLER,
				_paradigms, int_to_paradigm);
	}
	if (_scopes != 0) {
		fprintf(fs, "\nscopes:\t\t");
		print_enum_mask(fs,(int)TT_SCOPE_NONE,(int)TT_FILE_IN_SESSION,
				_scopes, int_to_scope);
	}
	if (_files->count()) {
		fprintf(fs, "\nfiles:\t\t");
		_files->print(_tt_string_print, fs);
	}
	if (_sessions->count()) {
		fprintf(fs, "\nsessions:\t");
		_sessions->print(_tt_string_print, fs);
	}
	if (_ops->count()) {
		fprintf(fs, "\nops:\t\t");
		_ops->print(_tt_string_print, fs);
	}
	if (_args->count()) {
		fprintf(fs,"\nargs:\t\t");
		_args->print(_tt_arg_print, fs);
	}
	if (_opnums->count()) {
		fprintf(fs, "\nopnums:\t");
		_opnums->print(_tt_int_rec_print, fs);
	}
	if (_otypes->count()) {
		fprintf(fs, "\notypes:\t");
		_otypes->print(_tt_string_print, fs);
	}
	if (_senders->count()) {
		fprintf(fs, "\nsenders:\t");
		_senders->print(_tt_string_print, fs);
	}
	if (_handlers->count()) {
		fprintf(fs, "\nhandlers:\t");
		_handlers->print(_tt_string_print, fs);
	}
	if (_sender_ptypes->count()) {
		fprintf(fs, "\nsender_ptypes:\t");
		_sender_ptypes->print(_tt_string_print, fs);
	}
	if (_handler_ptypes->count()) {
		fprintf(fs, "\nhandler_ptypes:\t");
		_handler_ptypes->print(_tt_string_print, fs);
	}
	fprintf(fs,"\n}\n");
}
