/*
 *  Tool Talk Message Passer (MP) - mp_ptype.cc
 *
 *  Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  Implementation of the _Tt_ptype class representing an in-memory
 *  process type definition.
 */
#include <util/tt_global_env.h>
#include <mp/mp_ce_attrs.h>
#include <mp/mp_signature.h>
#include <mp/mp_ptype.h>
#include <mp/mp_mp.h>
#include <mp/mp_message.h>
#include <mp/mp_procid.h>
#include <mp/mp_session.h>
#include <mp/mp_signature.h>
#include <util/tt_enumname.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdlib.h>



#include <sysent.h>

#if defined(SVR4)
extern char **environ;
#endif /* SVR4 */


/*
 *  _Tt_ptype_prop
 */

_Tt_ptype_prop::
_Tt_ptype_prop()
{
}


_Tt_ptype_prop::
_Tt_ptype_prop(_Tt_string aname, _Tt_string avalue)
{
	_name = aname;	/* shared */
	_value = avalue;
}

_Tt_ptype_prop::
~_Tt_ptype_prop()
{
}

bool_t _Tt_ptype_prop::
xdr(XDR *xdrs)
{
	return(_name.xdr(xdrs) && _value.xdr(xdrs));
}

_Tt_string _Tt_ptype_prop::
name()
{
	return _name;
}

_Tt_string  _Tt_ptype_prop::
value()
{
	return _value;
}

void _Tt_ptype_prop::
print(FILE *fs) const
{
	fprintf(fs, "\t\t(%s,string,<%s>)\n",(char *)_name, (char *)_value);
}


void _Tt_ptype_prop::
pretty_print(FILE *fs) const
{
	if (_name == "start") {
		if (_value[_value.len() - 1] == '\"') {
			fprintf(fs,"%s   \"%s;\n",
				(char *)_name, (char *)_value);
		} else {
			fprintf(fs,"%s   \"%s\";\n",
				(char *)_name, (char *)_value);
		}
	} else {
		fprintf(fs,"%s   %s;\n", (char *)_name, (char *)_value);
	}
}


/*
 *  _Tt_ptype
 */

_Tt_ptype::
_Tt_ptype()
{
	if (_tt_mp && _tt_mp->in_server()) {
		_queued_messages = new _Tt_message_list();
	}
	_props =  new _Tt_ptype_prop_list();
	_osigs = new _Tt_signature_list();
	_hsigs = new _Tt_signature_list();
	_start_pid = 0;
	_launching = 0;
	ce_entry = 0;
	_token = (char *)0;
	_fhint = (char *)0;
	_start_a = (char *)0;
	_start_s = (char *)0;
	_display = (char *)0;
}


_Tt_ptype::
~_Tt_ptype()
{
}


_Tt_string _Tt_ptype::
ptid()
{
	return (_ptid);
}

int  _Tt_ptype::
getprop(_Tt_string propname, _Tt_string &value)
{
	_Tt_ptype_prop_list_cursor	propc;

	propc.reset(_props);
	while (propc.next()) {
		if (propc->name() == propname) {
			value = propc->value();
			return(1);
		}
	}
	return(0);
}


/* 
 * Launches a new instance of this ptype. The message that caused the
 * start is also given so that selected fields from the message can be
 * defined as environment variables.
 * 
 * The design of the starting mechanism is biased towards starting the
 * fewest number of applications per message. This is done as follows:
 *  
 * - If there are no messages queued on this ptype then a new instance of
 * the ptype is launched and the message is put on the queue of messages
 * for this ptype. If not done already, a start token is assigned to this
 * ptype. 
 * 
 * - If there are messages queued on this ptype then the message is
 * simply added to the end of the queue. 
 * 
 * The messages get dequeued as follows:
 * 
 * - When the procid that was started joins this session, it will send us
 * the start token back. This tells us which procid corresponds to the
 * ptype instance that we just started. We then take the first message on
 * the ptype queue and send it to the procid (without pattern-matching!).
 * 
 * - Eventually, the procid will reply to this message. At this point we
 * know all the patterns that this procid will register in order to
 * further accept messages queued for its ptype. So we proceed to attempt
 * delivery of the rest of the queued messages on this ptype. This is
 * done by trying the first message, if it is delivered then we continue
 * with the next message. If the message causes another start then it is
 * put at the front of the queue and things proceed the same way as for
 * the first message that caused a start. None of the other messages are
 * dequeued. 
 * 
 * What this algorithm accomplishes is starting the minimum amount of
 * ptype instances per queue of messages. However, it doesn't handle the
 * case that before the ptype instance that we started, another instance
 * gets started (perhaps by the user) and registers patterns before the
 * one we are waiting on.
 * 
 * Cycle detection
 * 
 * If a newly-started ptype fails (ie. it core-dumps while starting or
 * else gets aborted) then we have to be careful not to keep starting the
 * same ptype. There is the danger that if we're too conservative and
 * just immediately fail all the messages, then some messages won't end
 * up getting sent. On the other hand if we keep trying to deliver the
 * messages we may end up in a cycle continually trying to fork a bad
 * application.  
 * 
 * The position taken here leans towards the conservative side:
 * 
 * - messages are re-delivered against the current patterns but they are
 * tagged so that they won't cause any more starts of this ptype.
 * 
 * The idea behind this compromise is that either an app died abnormally
 * in which case the safest option is to not try to start it again or
 * else it was terminated by the user in which case we should also not
 * start another instance. For requests, the sender will get a TT_FAILED
 * state back along with a status field indicating the app was
 * terminated. In these cases the sender can take appropiate action.
 * Notifications that are important (such as a "content_changed" message
 * for LinkService) should be queued in any case so that they will
 * eventually get delivered.
 */
Tt_status _Tt_ptype::
start(_Tt_message_ptr &m)
{
	Tt_status		status;

	_queued_messages->append(m);
	if ((! launching()) && _queued_messages->count() == 1) {
		// m was the first message for this ptype, launch a
		// new instance
		status = launch(m);
		if (status != TT_OK) {
			// launching the ptype failed. dequeue the
			// message from this ptype since it is going
			// to get failed at a higher-layer.

			(void)_queued_messages->pop();
			return(status);
		}
	}

	return(TT_OK);
}


/* 
 * Launches an instance of this ptype. Sets up the environment to have
 * TT_FILE and TT_START_TOKEN set to their proper values.
 */
Tt_status _Tt_ptype::
launch(_Tt_message_ptr &m)
{
	_Tt_string			start_string_prop("start");
	_Tt_string			start_cmd = (char *)0;
	_Tt_ptype_prop_list_cursor	propc;
	char				*cargv[4];
	int				maxfds;
	pid_t				pid;

	// 
	// Establish the environment for the new process. This
	// consists of setting TT_FILE_HINT to the file of the
	// message, TT_START_TOKEN to the ptid of this ptype, and
	// TT_XATOM_NAME to the session id (this effectively makes the
	// started process think it is joining a process-tree
	// session). 
	//
	if (m->file().len()) {
		// in order for putenv to work, we must not reuse
		// the old environment string storage until after
		// the putenv.  So we introduce a local variable
		// to hold the old value; we never really use that
		// local variable -- we're just using it to get
		// the reference count incremented temporarily.

		_Tt_string save_fhint(_fhint);
		
		_fhint = TT_FILE_HINT;
		_fhint = _fhint.cat("=").cat(m->file());
		if (putenv((char *)_fhint) != 0) {
			return(TT_ERR_INTERNAL);
		}
		save_fhint = (char *)0; // now it's OK to free the old fhint
	}
	if (_token.len() == 0) {
		_token = TT_START_TOKEN;
		_token = _token.cat("=").cat(_ptid);
	}
	if (putenv((char *)_token) != 0) {
		return(TT_ERR_INTERNAL);
	}
	if (_start_a.len() == 0) {
		_start_a = TT_XATOM_NAME;
		_start_a = _start_a.cat("=").cat(_tt_mp->initial_session->address_string());
		if (putenv((char *)_start_a) != 0) {
			return(TT_ERR_INTERNAL);
		}
	}
	if (_start_s.len() == 0) {
		_start_s = TT_START_SID;
		_start_s = _start_s.cat("=").cat(_tt_mp->initial_session->id());
		if (putenv((char *)_start_s) != 0) {
			return(TT_ERR_INTERNAL);
		}
	}
	// set up DISPLAY variable
	if (_tt_mp->initial_session->displayname().len()) {
		if (_display.len() == 0) {
			_display = "DISPLAY";
			_display = _display.cat("=").cat(_tt_mp->initial_session->displayname());
			if (putenv((char *)_display) != 0) {
				return(TT_ERR_INTERNAL);
			}
		}
	}
	//
	// Find out what the start string for this ptype is.
	//
	if (! getprop(start_string_prop, start_cmd)) {
		// no start string specified in ptype
		// XXX:  should the type compiler catch this
		// condition? 
		return(TT_ERR_PTYPE);
	}
	
	_launching = 1;
	switch ((pid = fork())) {
	      case -1:
		return(TT_ERR_INTERNAL);
	      case 0:
		maxfds = _tt_global->maxfds();
		int i;
		for (i = 3; i < maxfds; i++) {
			// fcntl(i, F_SETFD, 1);
			close(i);
		}
		cargv[0] = "/bin/sh";
		cargv[1] = "-c";
		cargv[2] = (char *)start_cmd;
		cargv[3] = (char *)0;
		execv("/bin/sh", cargv);
		exit(1);
	      default:
		_start_pid = pid;
		return(TT_OK);
	}
}

int _Tt_ptype::
launching() const
{
	return(_launching);
}

pid_t _Tt_ptype::
start_pid() const
{
	return(_start_pid);
}

/* 
 * Called to notify this ptype that the procid that corresponds to the
 * start instance of this ptype replied to its start message.
 */
void _Tt_ptype::
proc_replied()
{
	_Tt_message_list_cursor		qmsgs;
	_Tt_s_message			*sm;

	_startmsg = (_Tt_message *)0;
	_launching = 0;
	// re-deliver the rest of the messages until one of them fails
	// to get delivered.
	qmsgs.reset(_queued_messages);
	while (qmsgs.next()) {
		sm = (_Tt_s_message *)(*qmsgs).c_pointer();
		sm->set_state(TT_SENT);
		if (! sm->deliver()) {
			// msg couldn't be delivered without causing
			// another start, so launch another instance
			// of this ptype to handle the rest of the
			// messages.
			(void)launch(*qmsgs);
			_launching = 1;
			return;
		}
		qmsgs.remove();
	}
}


/* 
 * Called to notify this ptype what the procid is that corresponds to the
 * started instance of this ptype.
 */
void _Tt_ptype::
proc_started(_Tt_procid_ptr &pr)
{
	if (_queued_messages->count() == 0) {
		return;
	}
	_startmsg = _queued_messages->top();
	(void) _queued_messages->pop();

	if (_tt_global->xdr_version() == 1) {
		// FCS 1.0 library always expects handler to be set
		_startmsg->set_handler_procid(pr);
	} else {
		// Only set handler_procid if pr is meant to
		// be a handler. This is true if _startmsg doesn't
		// have a static observer set.
		if (((_Tt_s_message *)_startmsg.c_pointer())->is_handler_copy()) {
			_startmsg->set_handler_procid(pr);
		}
	}
	_startmsg->set_start_message();
	if (((_Tt_s_procid *)pr.c_pointer())->add_message(_startmsg)) {
		// clear _startmsg since it's been sent already
		_startmsg = (_Tt_message *)0;
		return;
	} else {
		// send failed for startmsg, fail all messages. We
		// can't try to launch again because the ptype we're
		// trying to start may be coming up and crashing right
		// away. If so, then we would cause an infinite loop
		// trying to restart it every time. Our only choice
		// is to be pessimistic and just faill all the
		// messages. 
		launch_failed();
		return;
	}
}


void _Tt_ptype::
launch_failed()
{
	_Tt_message_list_cursor		qmsgs;
	_Tt_s_message			*sm;

	if (! _startmsg.is_null()) {
		sm = (_Tt_s_message *)_startmsg.c_pointer();
		// XXX: need TT_ERR_START_FAILED code
		sm->set_status((int)TT_ERR_PTYPE_START);
		sm->change_state(TT_FAILED);
	}
	// fail the rest of the messages
	qmsgs.reset(_queued_messages);
	while (qmsgs.next()) {
		sm = (_Tt_s_message *)(*qmsgs).c_pointer();
		// XXX: need TT_ERR_START_FAILED code
		sm->set_status((int)TT_ERR_PTYPE_START);
		sm->change_state(TT_FAILED);
		qmsgs.remove();
	}
	_launching = 0;
}

_Tt_string
_tt_ptype_ptid(_Tt_object_ptr &o)
{
	return(((_Tt_ptype *)o.c_pointer())->ptid());
}


void _Tt_ptype::
set_ptid(_Tt_string ptid)
{
	_ptid = ptid;
}

_Tt_signature_list_ptr & _Tt_ptype::
osigs()
{
	return(_osigs);
}


_Tt_signature_list_ptr & _Tt_ptype::
hsigs()
{
	return(_hsigs);
}


void _Tt_ptype::
append_osigs(_Tt_signature_list_ptr &sigs)
{
	_Tt_signature_list_cursor	sc(sigs);

	while (sc.next()) {
		sc->set_pattern_category(TT_OBSERVE);
	}
	if (_osigs.is_null()) {
		_osigs = sigs;
	} else {
		_osigs->append_destructive(sigs);
	}
}

void _Tt_ptype::
append_hsigs(_Tt_signature_list_ptr &sigs)
{
	_Tt_signature_list_cursor	sc(sigs);

	while (sc.next()) {
		sc->set_pattern_category(TT_HANDLE);
	}
	if (_hsigs.is_null()) {
		_hsigs = sigs;
	} else {
		_hsigs->append_destructive(sigs);
	}
}


void _Tt_ptype::
append_osig(_Tt_signature_ptr sig)
{
	_Tt_signature_list_cursor	obsigs;

	sig->set_pattern_category(TT_OBSERVE);
	obsigs.reset(_osigs);
	while (obsigs.next()) {
		if (obsigs->match(sig)) {
			return;
		}
	}
	_osigs->append(sig);
}

void _Tt_ptype::
append_hsig(_Tt_signature_ptr sig)
{
	_Tt_signature_list_cursor	obsigs;

	sig->set_pattern_category(TT_HANDLE);
	obsigs.reset(_hsigs);
	while (obsigs.next()) {
		if (obsigs->match(sig)) {
			return;
		}
	}
	_hsigs->append(sig);
}

void _Tt_ptype::
appendprop(_Tt_string name, _Tt_string value)
{
	_props->append(new _Tt_ptype_prop(name, value));
}

void _Tt_ptype::
pretty_print(FILE *fs) const
{
	_Tt_ptype_prop_list_cursor	props;
	_Tt_signature_list_cursor	sigs;
	int				print_header;

	fprintf(fs,"ptype %s {\n", (char *)_ptid);
	props.reset(_props);
	while (props.next()) {
		props->pretty_print(fs);
	}
	if (_hsigs->count()) {
		print_header = 1;
		sigs.reset(_hsigs);
		while (sigs.next()) {
			if (sigs->otid().len()) {
				continue;
			}
			if (print_header) {
				print_header = 0;
				fprintf(fs,"handle:\n");
			}
			fprintf(fs,"\t");
			sigs->pretty_print(fs);
		}
	}
	if (_osigs->count()) {
		print_header = 1;
		sigs.reset(_osigs);
		while (sigs.next()) {
			if (sigs->otid().len()) {
				continue;
			}
			if (print_header) {
				print_header = 0;
				fprintf(fs,"observe:\n");
			}
			fprintf(fs,"\t");
			sigs->pretty_print(fs);
		}
	}
	fprintf(fs,"};\n");
}

void
_tt_print_ptype_prop(FILE *fs, const _Tt_object *obj)
{
	((_Tt_ptype_prop *)obj)->print(fs);
}

void
_tt_print_signature(FILE *fs, const _Tt_object *obj)
{
	((_Tt_signature *)obj)->print(fs);
}


void _Tt_ptype::
print(FILE *fs) const
{
	fprintf(fs,"\t(\n\t\t(%s,%s,<%s>)\n",
		_tt_ce_attr_string(_TYPE_NAME),
		_tt_ce_attr_string(_TT_TOOLTALK_PTYPE),
		(char *)_ptid);
	fprintf(fs,"\t\t(%s,string,<%s>)\n",
		_tt_ce_attr_string(_TT_TOOLTALK_TYPE),
		_tt_ce_attr_string(_TT_TOOLTALK_PTYPE));
	if (_props->count()) {
		_props->print(_tt_print_ptype_prop, fs);
	}
	fprintf(fs,"\t)");
	if (_hsigs->count()) {
		_hsigs->print(_tt_print_signature, fs);
	}
	if (_osigs->count()) {
		_osigs->print(_tt_print_signature, fs);
	}
}


bool_t _Tt_ptype::
xdr(XDR *xdrs)
{
	if (! _ptid.xdr(xdrs)) {
		return(0);
	}
	if (! _props.xdr(xdrs)) {
		return(0);
	}
	if (! _osigs.xdr(xdrs)) {
		return(0);
	}
	if (! _hsigs.xdr(xdrs)) {
		return(0);
	}
	return(1);
}

/*
 * Check that ptype contains no duplicate signatures.
 * Return 1 if duplicate found, else 0.
 */
int
_Tt_ptype::check_semantics()
{
	int result = 0;
	int match_sig, match_otid;
	_Tt_string	s1_otid;

	_Tt_signature_list_cursor s1(_hsigs);
	while (s1.next()) {
		_Tt_signature_list_cursor s2(s1);
		while (s2.next()) {
			match_sig = s1->match(*s2);
			s1_otid = s1->otid();
			match_otid = (s1_otid == s2->otid());
			if (match_sig && match_otid) {
				printf("Error: indistinguishable signatures found for ptype %s -\n", (char *) ptid());
				(*s1)->print();
				(*s2)->print();
				result = 1;
			}
		}
	}
	return result;
}


void _Tt_ptype::
merge_with(_Tt_ptype_ptr &pt)
{
	_Tt_ptype_prop_list_cursor	propc;
	_Tt_ptype_prop_list_cursor	oldpropc;
	_Tt_signature_list_cursor	oldsigs;
	_Tt_signature_list_cursor	newsigs;
	_Tt_string			oname;


	// merge attributes
	oldpropc.reset(_props);
	while (oldpropc.next()) {
		propc.reset(pt->_props);
		while (propc.next()) {
			oname = oldpropc->name();
			if (oname == propc->name()) {
				oldpropc.remove();
				break;
			}
		}
	}
	_props->append_destructive(pt->_props);

	// merge signatures
	oldsigs.reset(_osigs);
	while (oldsigs.next()) {
		newsigs.reset(pt->_osigs);
		while (newsigs.next()) {
			if (newsigs->is_equal(*oldsigs)) {
				oldsigs.remove();
				break;
			}
		}
	}
	_osigs->append_destructive(pt->_osigs);
	
	oldsigs.reset(_hsigs);
	while (oldsigs.next()) {
		newsigs.reset(pt->_hsigs);
		while (newsigs.next()) {
			if (newsigs->is_equal(*oldsigs)) {
				oldsigs.remove();
				break;
			}
		}
	}
	_hsigs->append_destructive(pt->_hsigs);
}

void
_tt_ptype_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_ptype *)obj)->print(fs);
}
