/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DBSTRUCTS_DEFINED
#define _DBSTRUCTS_DEFINED

#pragma	ident	"@(#)db_structs.h	1.5	92/05/21 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

typedef char	fieldstr[1030];
typedef char	namestr[60];
typedef char	longstr[260];
typedef char	dispstr[210];


typedef struct {
	namestr		choice_text;
	namestr		database_value;
	int		choice_is_default;
	} choice_def;

typedef struct {
	namestr		entry_label;
	int		num_chars_displayed;
	int		db_field_size;
	namestr		column_label;
	int		column_width;
	int		column_is_fixed_width;
	namestr		menu_label;
	namestr		method_param_name;
	int		field_is_primary_key;
	int		field_is_alternate_key;
	int		field_is_shown_in_list;
	int		field_is_numeric;
	namestr		help_tag;
	int		field_is_choice_item;
	int		num_choices;
	choice_def *	choice_array;
	namestr		example_format;
	int		item_x;
	int		item_y;
	Xv_opaque	item_obj;
	namestr		preceding_text_delimiter;
	int		textfile_sequence_num;
	int		field_followed_by_unused_field;
	} field_def;

typedef struct {
	namestr		scroll_list_name;
	namestr		window_header;
	namestr		add_popup_title;
	namestr		modify_popup_title;
	namestr		view_popup_title;
	longstr		delete_confirm_msg;
	namestr		delete_yes_button;
	namestr		delete_no_button;
	int		num_db_fields;
	field_def *	field_def_array;
	namestr		set_method;
	namestr		list_method;
	namestr		remove_method;
	namestr		get_method;
	int		data_window_def_rows;
	int		addmod_window_x_pos;
	int		addmod_window_y_pos;
	int		addmod_apply_button_x;
	int		addmod_apply_button_y;
	int		addmod_reset_button_x;
	int		addmod_reset_button_y;
	int		addmod_help_button_x;
	int		addmod_help_button_y;
	namestr		add_apply_button_label;
	namestr		add_reset_button_label;
	namestr		modify_apply_button_label;
	namestr		modify_reset_button_label;
	} dbdef;

/*
 * The following definitions MUST correspond to the order of the 
 * naming services in the panel item, as defined in DevGuide.
 */
#define NS_NISPLUS	0
#define NS_NIS		1
#define NS_ETC		2


#define MAX_DISP_FIELDS  3

typedef struct {
	dispstr		disp_field[MAX_DISP_FIELDS];
	} db_entry;


#ifdef  __cplusplus
}
#endif

#endif	/* !_DBSTRUCTS_DEFINED */
