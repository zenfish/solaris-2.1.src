/* LINTLIBRARY */

#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif

#ident SW_HDR_IDENT(cb_enter.h 15.13 92/03/02)

/*
 *	Copyright (c) 1989-1992 Sun Microsystems, Inc.  All Rights Reserved.
 *	Sun considers its source code as an unpublished, proprietary
 *	trade secret, and it is available only under strict license
 *	provisions.  This copyright notice is placed here only to protect
 *	Sun in the event the source is deemed a published work.  Dissassembly,
 *	decompilation, or other means of reducing the object code to human
 *	readable form is prohibited by the license agreement under which
 *	this code is provided to the user or company in possession of this
 *	copy.
 *	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *	Government is subject to restrictions as set forth in subparagraph
 *	(c)(1)(ii) of the Rights in Technical Data and Computer Software
 *	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *	NASA FAR Supplement.
 */




#ifndef cb_enter_h_INCLUDED
#define	cb_enter_h_INCLUDED

#ifndef cb_ex_aux_h_INCLUDED
#include "cb_ex_aux.h"
#endif

#ifndef cb_frontend_h_INCLUDED
#include "cb_frontend.h"
#endif

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef cb_rw_h_INCLUDED
#include "cb_rw.h"
#endif



/*
 * The name of the env var passed from the compiler driver to the frontend
 */
#define SB_OBJECT_FILE_NAME "SB_OBJECT_FILE_NAME"



/*
 * Misc macros
 */
#define	cb_enter_get_cb_file() cb_enter_state.file
#define	cb_enter_set_cb_file(file) cb_enter_get_cb_file() = (file)
#define	cb_enter_get_file_number() \
	((cb_enter_get_cb_file() == NULL) ? \
		-1 : cb_enter_get_cb_file()->file_number)
#define cb_enter_no_language_focus() \
	cb_enter_state.do_not_enter_language_focus = 1


/*
 * Macros to handle obsolete functions
 */

/*
 * cb_enter_start()
 *	Ignore the lang & versions passed in and use the current language
 *	instead.
 */
#define cb_enter_start(lineno_addr, language, major_version, minor_version) \
	(void)cb_enter_start2(lineno_addr, &CB_CURRENT_LANG)

/*
 * cb_enter_start_push_state()
 *	Ignore the lang & versions passed in and use the current language
 *	instead.
 */
#define cb_enter_start_push_state(lineno_addr, language, major_version, minor_version) \
	(*cb_enter_start2(lineno_addr, &CB_CURRENT_LANG))

/*
 * cb_enter_push_file()
 */
#define cb_enter_push_file(file_name, enter_src_name) \
	cb_enter_push_file2(file_name, -1, enter_src_name, \
			    CB_CURRENT_AUX.Source_File_aux, \
			    CB_CURRENT_AUX.Object_File_aux, \
			    CB_CURRENT_AUX.Directory_aux, \
			    CB_CURRENT_AUX.Src_Src_edge, \
			    CB_CURRENT_AUX.Obj_Src_edge)


/*
 * cb_enter_function_start()
 */
#define cb_enter_function_start(name, start_line_number) \
	cb_enter_focus_item_start((name), \
				  (start_line_number), \
				  CB_CURRENT_AUX.Function_aux)

/*
 * cb_enter_function_end()
 */
#define cb_enter_function_end(end_line_number) \
	cb_enter_focus_item_end((end_line_number), \
				CB_CURRENT_AUX.Function_aux)

/*
 * cb_enter_focus_unit()
 */
#define cb_enter_focus_unit(unit_name, start_lineno, end_lineno, descr) \
	cb_enter_focus_item((unit_name), (start_lineno), (end_lineno), (descr))


/*
 * cb_enter_pound_line()
 */
#define cb_enter_pound_line_seen() \
	cb_enter_pound_line_seen2("", 0)


struct Cb_enter_state_tag {
	int		*lineno_addr;
	Cb_ex_language_descr language;
	int		flag;
	Array		file_stack;
	Cb_source_type	top_source_type;
	Cb_file_write	file;
	Array		write_files;
	Array		queue;
	short		old_do_callback;
	short		old_check_root_file;
	short		do_not_enter_language_focus;
};



extern	Cb_enter_state_rec	cb_enter_state;

PORT_EXTERN(Cb_file_write	cb_enter_pop_file_delayed(PORT_0ARG));
PORT_EXTERN(void		cb_enter_pop_file_delayed2(PORT_0ARG));
PORT_EXTERN(void		cb_enter_close(PORT_1ARG(Cb_file_write)));

#endif
