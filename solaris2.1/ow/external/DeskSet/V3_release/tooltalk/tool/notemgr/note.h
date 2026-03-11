/*
 * note.h - Inter-module communication for the note pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_NOTE_H
#define	_NOTE_H

#include <xview/xview.h>
#include "notemgr_status.h"
#include "note_ui.H"

#define LINK_MENU_END_LINK_ITEM		4

class note_module : public note_win_objects {
    public:

	note_module( Xv_opaque owner );
	~note_module();

	note_module    *next;

	Nm_status	init_as_new_note();
	Nm_status	init_as_extant_note( char *spec_id, char *filename );
	Nm_status	destroy();
	Nm_status	prepare_for_delete();
	void		activate();
	Nm_status	update_label( char *new_label );
	void		can_end_link_set( bool_t can_end_link );
	char	       *spec_id()	{ return _spec_id; }
	char	       *label()		{ return _label; }

    private:
	char	       *_spec_id;
	char	       *_label;
	char	       *_pathname;
	char	       *_filename;

	Nm_status	_init();
};

#endif /* _NOTE_H */
