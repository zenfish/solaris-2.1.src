/*
 * error.h - Inter-module communication for the error (hygiene) pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_ERROR_H
#define	_LS_UI_ERROR_H

#include <util/tt_list.h>
#include <util/tt_string.h>
#include "ui_status.h"
#include "error_ui.H"
#include "luis_expandpath.h"



class error_module : public error_win_objects {
      public:
	
	error_module( Xv_opaque owner );
	~error_module();

	void		activate();
	void 		clear_footer();
	_Tt_string	oldpath() { return _oldpath; }
	void		oldpath_set( _Tt_string path );

      private:
	_Tt_string	_oldpath;
	_Tt_string	_dirname;
	_Tt_string	_filename;
};




#endif _LS_UI_ERROR_H
