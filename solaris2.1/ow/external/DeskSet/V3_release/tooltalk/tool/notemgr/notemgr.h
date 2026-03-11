/*
 * notemgr.h - Inter-module communication for the Note Manager.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_NOTEMGR_H
#define	_NOTEMGR_H

#include <xview/xview.h>
#include "notemgr_status.h"
#include "note.h"
#include "notemgr_ui.H"

class notemgr_module : public notemgr_win_objects {
    public:
	notemgr_module( Xv_opaque owner );

	Nm_status	init();
	void		deiconify();
	char	       *dir() { return _dir; }
	bool_t		can_end_link() { return _can_end_link; }
	void		can_end_link_set( bool_t can_end_link );
	void		add_note( note_module *note );
	Nm_status	destroy_note( int note2destroy );
	Nm_status	destroy_note( note_module *note2delete );
	Nm_status	delete_note( note_module *note2delete );
	Nm_status	open_note( char *spec_id );
	Nm_status	open_note( int note2open );
	void		update_label( char *spec_id );
	Nm_status	linkmgr_nodes_op( char *spec_id, char *op,
					  Tt_class msg_class,
					  Tt_message_callback callback_func,
					  void *callback_context );
	int		num_notes();

    private:
	note_module    *_first_note;
	note_module    *_last_note;
	char	       *_dir;
	bool_t		_can_end_link;

	void		_update_list_label();
};

#endif /* _NOTEMGR_H */
