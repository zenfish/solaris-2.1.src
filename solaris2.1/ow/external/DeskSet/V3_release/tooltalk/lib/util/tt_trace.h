/*
 *
 * tt_trace.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef TT_TRACE_H
#define TT_TRACE_H
#include <stdio.h>
#include <util/tt_object.h>

class _Tt_trace : public _Tt_allocated {
      public:
	_Tt_trace(FILE *f,
		  const char *begin_msg,
		  const char *end_msg,
		  int do_print = 1);
	~_Tt_trace();
      private:
	FILE		*_trace_file;
	const char	*_end_msg;
	int		_do_print;
};
#endif				/* TT_TRACE_H */
