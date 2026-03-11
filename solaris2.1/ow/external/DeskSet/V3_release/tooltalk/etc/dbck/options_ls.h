/* -*-C++-*-
 *
 * options_ls.h
 *
 * Class definitions for classes to parse and hold options from
 * the command lines.
 *
 * Part of the ToolTalk/Link Service data base inspect and repair tool.
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _OPTIONS_LS_H
#define _OPTIONS_LS_H
#include "util/tt_string.h"

#include "options.h"

class Dbck_linkoptions : public Dbck_options {

      public:
	Dbck_linkoptions();

	// Diagnosis options

	virtual int		diagnosing_p()	const{
		return Dbck_options::diagnosing_p() |
		       _diag_check_p | _diag_rep_p;
	};
	int			diag_check_p()	const{return _diag_check_p;};
	int			diag_rep_p()	const{return _diag_rep_p;};

	// Display options

	virtual int		displaying_p()	const{
		return Dbck_options::displaying_p() |
		       _disp_ends_p;
	};
	int			disp_ends_p()	const{return _disp_ends_p;};

	// Repair options

	virtual int		repairing_p() 	const{
		return Dbck_options::repairing_p() |
		       _repair_exist_p | _repair_push_p | _repair_pull_p;
	};
	int			repair_exist_p()const{return _repair_exist_p;};
	int			repair_push_p()	const{return _repair_push_p;};
	int			repair_pull_p()	const{return _repair_pull_p;};
	virtual char * 		type_string() const {
		return "Dbck_linkoptions";
	};
	virtual void		print(FILE *f = stdout) const;		

      protected:
	// Diagnosis options

	int			_diag_check_p;
	int			_diag_rep_p;

	// Display options

	int			_disp_ends_p;

	// Repair options

	int			_repair_exist_p;
	int			_repair_push_p;
	int			_repair_pull_p;
	virtual	char *		optstring();
	virtual int		set_option(int optchar, const char *optval);
};	
#endif
