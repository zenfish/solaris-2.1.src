/*
 *
 * tt_trace.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <util/tt_trace.h>

_Tt_trace::
_Tt_trace(FILE *f, const char *begin_msg, const char *end_msg, int do_print)
{
	_do_print = do_print;
	if (_do_print) {
		fprintf(f, begin_msg);
		_trace_file = f;
		_end_msg = end_msg;
	}
}

_Tt_trace::
~_Tt_trace()
{
	if (_do_print) {
		fprintf(_trace_file, _end_msg);
	}
}
