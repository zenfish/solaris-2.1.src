/*
 *  Tool Talk Message Passer (MP) - mp_signature.cc
 *
 *  Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  Implementation of the _Tt_signature class representing a signature
 *  of a method or 
 *  a procedure.
 */
#include <util/tt_global_env.h>
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <mp/mp_mp.h>
#include <mp/mp_signature.h>
#include <mp/mp_ce_attrs.h>
#include <util/tt_enumname.h>
#include <util/tt_trace.h>

/* 
 * Signatures are used in both otype and ptype descriptions. They are
 * composed of a matching component together with a field-setting
 * component. The matching component, which is the scope, class, op, and
 * args, is matched against a message whereas the field-setting
 * component, which is the opnum, ptype, and reliability settings, sets
 * fields in the message.
 */


_Tt_signature::
_Tt_signature()
{
	_scope = TT_BOTH;
	_args = new _Tt_arg_list();
	_message_class = TT_CLASS_UNDEFINED;
	_pattern_category = TT_CATEGORY_UNDEFINED;
	_reliability = TT_DISCARD;
	_opnum = -1;
	_op = 0;
	_ptid = 0;
	_otid = 0;
	_super_otid = 0;
	_mangled_args = 0;
	ce_entry = 0;
}

_Tt_signature::
_Tt_signature(_Tt_signature_ptr sig)
{
	_scope = sig->_scope;
	_args = sig->_args;
	_mangled_args = sig->_mangled_args;
	_message_class = sig->_message_class;
	_pattern_category = sig->_pattern_category;
	_op = sig->_op;
	_reliability = sig->_reliability;
	_opnum = sig->_opnum;
	_ptid = sig->_ptid;
	_otid = sig->_otid;
	_super_otid = sig->_super_otid;
}

bool_t _Tt_signature::
xdr(XDR *xdrs)
{
	if (! xdr_int(xdrs, (int *)&_scope)) {
		return(0);
	}
	if (! _args.xdr(xdrs)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_message_class)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_pattern_category)) {
		return(0);
	}
	if (! _op.xdr(xdrs)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_reliability)) {
		return(0);
	}
	if (! xdr_int(xdrs, &_opnum)) {
		return(0);
	}
	if (! _ptid.xdr(xdrs)) {
		return(0);
	}
	if (! _otid.xdr(xdrs)) {
		return(0);
	}
	if (! _super_otid.xdr(xdrs)) {
		return(0);
	}
	return(1);
}

_Tt_signature::
~_Tt_signature()
{
}

Tt_scope _Tt_signature::
scope() const
{
	return(_scope);
}

_Tt_arg_list_ptr & _Tt_signature::
args()
{
	return(_args);
}

Tt_class _Tt_signature::
message_class() const
{
	return(_message_class);
}

Tt_category _Tt_signature::
category() const
{
	return(_pattern_category);
}



_Tt_string _Tt_signature::
op()
{
	return(_op);
}

int _Tt_signature::
opnum() const
{
	return(_opnum);
}

Tt_disposition _Tt_signature::
reliability() const
{
	return(_reliability);
}

_Tt_string _Tt_signature::
ptid()
{
	return(_ptid);
}


_Tt_string  _Tt_signature::
otid()
{
	return(_otid);
}

_Tt_string _Tt_signature::
super_otid()
{
	return(_super_otid);
}

void _Tt_signature::
set_scope(Tt_scope s)
{
	_scope = s;
}

void _Tt_signature::
set_message_class(Tt_class mclass)
{
	_message_class = mclass;
}

void _Tt_signature::
set_op(_Tt_string op)
{
	_op = op;
}

void _Tt_signature::
set_opnum(int num)
{
	_opnum = num;
}

void _Tt_signature::
set_pattern_category(Tt_category k)
{
	_pattern_category = k;
}

void _Tt_signature::
set_ptid(_Tt_string ptid)
{
	_ptid = ptid;
}
	
void _Tt_signature::
set_otid(_Tt_string otid)
{
	_otid = otid;
}
	
void _Tt_signature::
set_super_otid(_Tt_string super_otid)
{
	_super_otid = super_otid;
}
	
void _Tt_signature::
set_reliability(Tt_disposition r)
{
	_reliability = (Tt_disposition)(_reliability | r);
}

void _Tt_signature::
append_arg(_Tt_arg_ptr &arg)
{
	_Tt_arg_list_ptr	argc;

	_args->append(arg);
	if (_mangled_args.len() == 0) {
		_mangled_args = "_";
	}
	_mangled_args = _mangled_args.cat(_tt_enumname(arg->mode())).cat(arg->type()).cat("_");
}


/* 
 * Matches a signature against a scope, class, op, and arglist. If the
 * match succeeds then the caller determines which fields in the
 * signature to use.
 */
int _Tt_signature::
match(Tt_scope s, Tt_class c, _Tt_string o,
      _Tt_arg_list_ptr &args, _Tt_string otype)
{
	_Tt_trace	t(_tt_global->tstream,
			  "* BEGIN MATCH_SIGNATURE\n",
			  "* END MATCH_SIGNATURE\n",
			  _tt_s_mp && _tt_s_mp->trace_on);

	if (_tt_s_mp && _tt_s_mp->trace_on) {
		if (_otid.len()) {
			fputs("otype ", _tt_global->tstream);
			_otid.print(_tt_global->tstream);
			fprintf(_tt_global->tstream," {\n%s:\n...\n",
				(_pattern_category == TT_HANDLE) ? "handle" :
				"observe");
		} else {
			fputs("ptype ", _tt_global->tstream);
			_ptid.print(_tt_global->tstream);
			fprintf(_tt_global->tstream," {\n%s:\n...\n",
				(_pattern_category == TT_HANDLE) ? "handle" :
				"observe");
		}
		pretty_print(_tt_global->tstream);
		fprintf(_tt_global->tstream,"...\n}\n");
		fprintf(_tt_global->tstream,"\n-->");
	}
	if (_otid.len() > 0) {
		if (otype != _otid) {
			if (_tt_s_mp && _tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream, "otype mismatch\n");
			}
			return(0);
		}
	}
	tt_class mclass = message_class();
	if (_otid.len() == 0 && (scope() != s)) {
		if (_tt_s_mp && _tt_s_mp->trace_on) {
			fprintf(_tt_global->tstream,"scope mismatch\n");
		}
		return 0;
	}
	if (mclass == TT_CLASS_UNDEFINED || mclass == c) {
		if (match_op_args(o, args)) {
			if (_tt_s_mp && _tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,"match succeeded\n");
			}
			return 1;
		} else if (_tt_s_mp && _tt_s_mp->trace_on) {
			fprintf(_tt_global->tstream,"arg mismatch\n");
		}
	} else if (_tt_s_mp && _tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream,"message class mismatch\n");
	}
	return 0;
}

int _Tt_signature::
match(_Tt_signature_ptr s)
{
	return(match(s->scope(), s->message_class(), s->op(),
		     s->args(), s->otid()));
}

int _Tt_signature::
match_op_args(_Tt_string op, _Tt_arg_list_ptr args)
{
	if (_op != op) {
		return 0;
	}
	/* according to the spec if there are no arguments in */
	/* the signature then args should be ignored in the   */
	/* match. (see p.22)				      */
	if (_args->count() == 0) {
		return(1);
	}
	/* for each arg in args match arg_kind and type */
	/* against corresponding arg in signature.      */
	int			mc;

	if (args.is_null()) {
		return(0);
	} else {
		mc = args->count();
		if (mc != _args->count()) {
			return(0);
		}
	}
		

	_Tt_arg_list_cursor	margc(args);
	_Tt_arg_list_cursor	argc(_args);
	Tt_mode			amode;

	while (argc.next() && margc.next()) {
		amode = argc->mode();
		if (amode == margc->mode()) {
			_Tt_string		atype(argc->type());
			if (atype != margc->type()) {
				return(0);
			}
		} else {
			return(0);
		}
	}
	return(1);
}

int _Tt_signature::
match_op_args(_Tt_signature_ptr s)
{
	return(match_op_args(s->op(), s->args()));
}

int _Tt_signature::
is_equal(_Tt_signature_ptr &st)
{
	_Tt_arg_list_cursor	argc;

	if (_op != st->_op) {
		return(0);
	}
	if (_otid != st->_otid) {
		return(0);
	}
	Tt_mode		md;
	if (_mangled_args.len() == 0) {
		_mangled_args = "_";
		argc.reset(_args);
		while (argc.next()) {
			md = argc->mode();
			_mangled_args = _mangled_args.cat(_tt_enumname(md)).cat(argc->type()).cat("_");
		}
	}
	if (st->_mangled_args.len() == 0) {
		st->_mangled_args = "_";
		argc.reset(st->_args);
		while (argc.next()) {
			md = argc->mode();
			st->_mangled_args = st->_mangled_args.cat(_tt_enumname(md)).cat(argc->type()).cat("_");
		}
	}

	return(_mangled_args == st->_mangled_args);
}


	

void _Tt_signature::
print(FILE *fs) const
{
	_Tt_arg_list_cursor	argc;

	fprintf(fs,"(\n");
	fprintf(fs,"\t\t(%s,%s,<",
		_tt_ce_attr_string(_TYPE_NAME),
		_tt_ce_attr_string(_TT_TOOLTALK_TYPE));
	if (_otid.len()) {
		_otid.print(fs);
	} else {
		_ptid.print(fs);
	}
	fputs("::", fs);
	_op.print(fs);
	if (0==_mangled_args.len()) {
		fputc('_',fs);
	} else {
		_mangled_args.print(fs);
	}
	fputs(">)\n", fs);
	fprintf(fs,"\t\t(%s,string,<%s>)\n",
		_tt_ce_attr_string(_TT_TOOLTALK_TYPE),
		_tt_ce_attr_string(_TT_TOOLTALK_SIGNATURE));
	fprintf(fs,"\t\t(%s,string,<", _tt_ce_attr_string(_TT_OP));
	_op.print(fs);
	fputs(">)\n", fs);
	fprintf(fs,"\t\t(%s,string,<%s>)\n",
		_tt_ce_attr_string(_TT_CATEGORY),
		_tt_enumname(_pattern_category));
	argc.reset(_args);
	int argn=0;
	while (argc.next()) {
		fprintf(fs,"\t\t(%s%d,string,<%s ",
			_tt_ce_attr_string(_TT_ARG), argn,
			_tt_enumname(argc->mode()));
		argc->type().print(fs);
		fputs(" ", fs);
		argc->name().print(fs);
		fputs(">)\n", fs);
		argn++;
	}
	fprintf(fs,"\t\t(%s,string,<%s>)\n",
		(_otid.len()) ? _tt_ce_attr_string(_TT_MSET_SCOPE) :
		_tt_ce_attr_string(_TT_SCOPE),
		_tt_enumname(_scope));
	fprintf(fs,"\t\t(%s,string,<%s>)\n",
		_tt_ce_attr_string(_TT_CLASS),
		_tt_enumname(_message_class));
	switch (_reliability) {
	    case TT_START+TT_QUEUE:
#ifdef NOT_BACKWARD_COMPATIBLE
		fprintf(fs,"\t\t(%s,string,<TT_START+TT_QUEUE>)\n",
			_tt_ce_attr_string(_TT_MSET_DISPOSITION));
#else
		//
		// Version 1.0 can't deal with start+queue, so we
		// hide it in the typename, which version 1.0 doesn't
		// check.
		//
		fprintf(fs,"\t\t(%s,string:TT_START+TT_QUEUE,<TT_START>)\n",
			_tt_ce_attr_string(_TT_MSET_DISPOSITION));
#endif NOT_BACKWARD_COMPATIBLE
		break;
	    case TT_QUEUE:
		fprintf(fs,"\t\t(%s,string,<TT_QUEUE>)\n",
			_tt_ce_attr_string(_TT_MSET_DISPOSITION));
		break;
	    case TT_START:
		fprintf(fs,"\t\t(%s,string,<TT_START>)\n",
			_tt_ce_attr_string(_TT_MSET_DISPOSITION));
		break;
	    case TT_DISCARD:
	    default:
		fprintf(fs,"\t\t(%s,string,<TT_DISCARD>)\n",
			_tt_ce_attr_string(_TT_MSET_DISPOSITION));
		break;
	}
	fprintf(fs,"\t\t(%s,string,<%d>)\n",
		_tt_ce_attr_string(_TT_MSET_OPNUM), _opnum);
	fprintf(fs,"\t\t(%s,string,<",
		_tt_ce_attr_string(_TT_MSET_HANDLER_PTYPE));
	_ptid.print(fs);
	fputs(">)\n", fs);
	if (_otid.len()) {
		fprintf(fs,"\t\t(%s,string,<",
			_tt_ce_attr_string(_TT_MSET_OTYPE));
		_otid.print(fs);
		fputs(">)\n", fs);
	}
	fprintf(fs,"\t)");
}


void _Tt_signature::
pretty_print(FILE *fs) const
{
	_Tt_arg_list_cursor	argc;
	int			argn;
	Tt_mode			md;

	if (_otid.len() == 0) {
		fprintf(fs,"%s ",
			((_scope == TT_FILE) ?	 "file" :
				 ((_scope == TT_SESSION) ?  "session" :
				  ((_scope == TT_FILE_IN_SESSION) ?
				   "file_in_session" : ""))));
		_op.print(fs);
		fputs("(", fs);
		argc.reset(_args);
		argn = _args->count();

		while (argc.next()) {
			md = argc->mode();
			fprintf(fs,"%s ",
				(md == TT_IN) ? "in" :
				(md == TT_OUT) ? "out" :
				(md == TT_INOUT) ? "inout"
				: "");
			argc->type().print(fs);
			fputs(" ", fs);
			argc->name().print(fs);
			if (--argn) {
				fprintf(fs,", ");
			}
		}
		if ((_reliability&TT_START)
		    || (_reliability&TT_QUEUE)
		    || (_opnum != -1)) {
			fprintf(fs,") =>");
			if (_reliability & TT_START) {
				fprintf(fs," start");
			}
			if (_reliability & TT_QUEUE) {
				fprintf(fs," queue");
			}
			if (_opnum != -1) {
				fprintf(fs," opnum=%d", _opnum);
			}
			fprintf(fs,";\n");
		} else {
			fprintf(fs,");\n");
		}
	} else {
		_op.print(fs);
		fputs("(", fs);
		argc.reset(_args);
		argn = _args->count();
		while (argc.next()) {
			md = argc->mode();
			fprintf(fs,"%s ",
				(md == TT_IN) ? "in" :
				(md == TT_OUT) ? "out" :
				(md == TT_INOUT) ? "inout"
				: "");
			argc->type().print(fs);
			fputs(" ", fs);
			argc->name().print(fs);
			if (--argn) {
				fprintf(fs,", ");
			}
		}
		fputs(") => ", fs);
		_ptid.print(fs);
		fprintf(fs," %s",
			((_scope == TT_FILE) ?	 "file" :
			 ((_scope == TT_SESSION) ?  "session" :
			  ((_scope == TT_FILE_IN_SESSION) ?
			   "file_in_session" : ""))));

		if (_reliability & TT_START) {
			fprintf(fs," start");
		}
		if (_reliability & TT_QUEUE) {
			fprintf(fs," queue");
		}
		if (_opnum != -1) {
			fprintf(fs," opnum=%d", _opnum);
		}
		if (_super_otid.len()) {
			fputs(" from ", fs);
			_super_otid.print(fs);
		}
		fprintf(fs,";\n");
	}
}
