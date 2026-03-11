/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DB_DEFS_DEFINED
#define _DB_DEFS_DEFINED

#pragma	ident	"@(#)database_definitions.h	1.10	92/09/04 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * NOTE WELL:
 * A change to data structure db_entry to reduce memory consumption
 * means that the disp_field array in that structure is now doing double
 * duty: It not only records the fields displayed in the scrolling list,
 * it also records which fields are the primary and alternate key fields.
 * This double use places the following restrictions on database
 * definitions in the file database_definitions.h:
 *
 * 1. The primary key (attribute field_is_primary_key set TRUE) must be
 *    shown in the scrolling list (attribute field_is_shown_in_list must be
 *    TRUE).
 *
 * 2. If there is an alternate key (attribute field_is_alternate_key),
 *    it must be shown in the scrolling list.
 *
 * 3. No fields may be defined ahead of the primary or alt keys that
 *    are NOT shown in the scrolling list.
 *
 * 4. The primary key must be one of the first three fields defined.
 *    (Three is currently the upper limit on the number of fields shown in
 *    the scrolling list.)
 *
 * 5. If there is an alternate key, it must be one of the first three
 *    fields defined.
 */

#define FALSE 0
#define TRUE  1

/*
 *	Autohome definitions
 */

field_def	autohome_fields[2] = {
	{		/* field 0 */
	"User Name:",			/* entry_label */
	15,				/* num_chars_displayed */
	256,				/* db_field_size */
	"User Name",			/* column_label */
	15,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by User Name",		/* menu_label */
	DB_USERNAME_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:username",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	99,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Path:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Path",				/* column_label */
	40,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Path",			/* menu_label */
	DB_PATH_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:autohome_path",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	99,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	autohome_db = {
	"Auto_home",			/* scroll_list_name */
	"Database Manager - Auto_home Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	2,				/* num_db_fields */
	autohome_fields,		/* field_def_array */
	DB_SET_AUTO_HOME_MTHD,		/* set_method */
	DB_LIST_AUTO_HOME_MTHD,		/* list_method */
	DB_REMOVE_AUTO_HOME_MTHD,	/* remove_method */
	DB_GET_AUTO_HOME_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	89,				/* addmod_apply_button_x */
	82,				/* addmod_apply_button_y */
	144,				/* addmod_reset_button_x */
	82,				/* addmod_reset_button_y */
	199,				/* addmod_help_button_x */
	82,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Bootparams definitions
 */

field_def	bootparams_fields[2] = {
	{		/* field 0 */
	"Host Name:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Host Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Host Name",		/* menu_label */
	DB_HOSTNAME_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:bootparams_hostname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	111,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"File Systems:",		/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"20",				/* menu_label */
	DB_FS_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:bootparams_filesystems", /* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	111,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	bootparam_db = {
	"Bootparams",			/* scroll_list_name */
	"Database Manager - Bootparams Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	2,				/* num_db_fields */
	bootparams_fields,		/* field_def_array */
	DB_SET_BOOTPARAMS_MTHD,		/* set_method */
	DB_LIST_BOOTPARAMS_MTHD,	/* list_method */
	DB_REMOVE_BOOTPARAMS_MTHD,	/* remove_method */
	DB_GET_BOOTPARAMS_MTHD,		/* get_method */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	75,				/* addmod_apply_button_x */
	82,				/* addmod_apply_button_y */
	130,				/* addmod_reset_button_x */
	82,				/* addmod_reset_button_y */
	185,				/* addmod_help_button_x */
	82,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};
/*
 *	Ethers definitions
 */

field_def	ethers_fields[3] = {
	{		/* field 0 */
	"Host Name:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Host Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Host Name",		/* menu_label */
	DB_HOSTNAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:ethers_hostname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	141,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Ethernet Address:",		/* entry_label */
	20,				/* num_chars_displayed */
	20,				/* db_field_size */
	"Ethernet Address",		/* column_label */
	17,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Ethernet Address",	/* menu_label */
	DB_ETHERADDR_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:ethers_ethaddr",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	141,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Comment:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	141,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	ethers_db = {
	"Ethers",			/* scroll_list_name */
	"Database Manager - Ethers Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	3,				/* num_db_fields */
	ethers_fields,			/* field_def_array */
	DB_SET_ETHERS_MTHD,		/* set_method */
	DB_LIST_ETHERS_MTHD,		/* list_method */
	DB_REMOVE_ETHERS_MTHD,		/* remove_method */
	DB_GET_ETHERS_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	110,				/* addmod_apply_button_x */
	110,				/* addmod_apply_button_y */
	165,				/* addmod_reset_button_x */
	110,				/* addmod_reset_button_y */
	220,				/* addmod_help_button_x */
	110,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Group definitions
 */

field_def	group_fields[3] = {
	{		/* field 0 */
	"Group Name:",			/* entry_label */
	10,				/* num_chars_displayed */
	10,				/* db_field_size */
	"Group Name",			/* column_label */
	10,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Group Name",		/* menu_label */
	DB_GROUPNAME_PAR ,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:group_name",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	118,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	TRUE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Group ID:",			/* entry_label */
	10,				/* num_chars_displayed */
	10,				/* db_field_size */
	"Group ID",			/* column_label */
	8,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Group ID",		/* menu_label */
	DB_GID_PAR,			/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:group_id",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	118,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	"::",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Members List:",		/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_MEMBERS_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:group_members_list",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	118,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	group_db = {
	"Group",			/* scroll_list_name */
	"Database Manager - Group Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry ", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	3,				/* num_db_fields */
	group_fields,			/* field_def_array */
	DB_SET_GROUPS_MTHD,		/* set_method */
	DB_LIST_GROUPS_MTHD,		/* list_method */
	DB_REMOVE_GROUPS_MTHD,		/* remove_method */
	DB_GET_GROUPS_MTHD,		/* get_method */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	78,				/* addmod_apply_button_x */
	110,				/* addmod_apply_button_y */
	133,				/* addmod_reset_button_x */
	110,				/* addmod_reset_button_y */
	188,				/* addmod_help_button_x */
	110,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Hosts definitions
 */

field_def	hosts_fields[4] = {
	{		/* field 0 */
	"Host Name:",			/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Host Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Host Name",		/* menu_label */
	DB_HOSTNAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:hosts_hostname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	102,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"IP Address:",			/* entry_label */
	20,				/* num_chars_displayed */
	20,				/* db_field_size */
	"IP Address",			/* column_label */
	17,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by IP Address",		/* menu_label */
	DB_IPADDR_PAR,			/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:hosts_ip_addr",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	102,				/* item_x */
	38,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Aliases:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_ALIASES_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:hosts_aliases",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	102,				/* item_x */
	63,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Comment:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	102,				/* item_x */
	88,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	hosts_db = {
	"Hosts",			/* scroll_list_name */
	"Database Manager - Hosts Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	4,				/* num_db_fields */
	hosts_fields,			/* field_def_array */
	DB_SET_HOSTS_MTHD,		/* set_method */
	DB_LIST_HOSTS_MTHD,		/* list_method */
	DB_REMOVE_HOSTS_MTHD,		/* remove_method */
	DB_GET_HOSTS_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	92,				/* addmod_apply_button_x */
	129,				/* addmod_apply_button_y */
	144,				/* addmod_reset_button_x */
	129,				/* addmod_reset_button_y */
	196,				/* addmod_help_button_x */
	129,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Netgroup definitions
 */

field_def	netgroups_fields[2] = {
	{		/* field 0 */
	"Net Group:",			/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Net Group",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Net Group",		/* menu_label */
	DB_NETGROUP_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:netgroup_group",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	118,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Members List:",		/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_MEMBERS_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:netgroup_members_list", /* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	118,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	netgroup_db = {
	"Netgroup",			/* scroll_list_name */
	"Database Manager - Netgroup Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	2,				/* num_db_fields */
	netgroups_fields,		/* field_def_array */
	DB_SET_NETGROUP_MTHD,		/* set method */
	DB_LIST_NETGROUP_MTHD,		/* list_method */
	DB_REMOVE_NETGROUP_MTHD,	/* remove_method */
	DB_GET_NETGROUP_MTHD,		/* get_method */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	78,				/* addmod_apply_button_x */
	82,				/* addmod_apply_button_y */
	133,				/* addmod_reset_button_x */
	82,				/* addmod_reset_button_y */
	188,				/* addmod_help_button_x */
	82,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Netmasks definitions
 */

field_def	netmasks_fields[3] = {
	{		/* field 0 */
	"Network Number:",		/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Network Number",		/* column_label */
	15,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Network Number",	/* menu_label */
	DB_NETNUM_PAR,			/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:netmasks_network_number", /* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	136,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Subnet Mask:",			/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Subnet Mask",			/* column_label */
	15,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Subnet Mask",		/* menu_label */
	DB_NETMASK_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:netmasks_subnet_mask",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	136,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	136,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	netmasks_db = {
	"Netmasks",			/* scroll_list_name */
	"Database Manager - Netmasks Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	3,				/* num_db_fields */
	netmasks_fields,		/* field_def_array */
	DB_SET_NETMASKS_MTHD,		/* set_method */
	DB_LIST_NETMASKS_MTHD,		/* list_method */
	DB_REMOVE_NETMASKS_MTHD,	/* remove_method */
	DB_GET_NETMASKS_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	87,				/* addmod_apply_button_x */
	110,				/* addmod_apply_button_y */
	142,				/* addmod_reset_button_x */
	110,				/* addmod_reset_button_y */
	197,				/* addmod_help_button_x */
	110,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Network definitions
 */

field_def	network_fields[4] = {
	{		/* field 0 */
	"Net Name:",			/* entry_label */
	20,				/* ??? num_chars_displayed */
	1024,				/* db_field_size */
	"Net Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Net Name",		/* menu_label */
	DB_NETNAME_PAR,			/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:networks_netname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	106,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Net Number:",			/* entry_label */
	15,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Net Number",			/* column_label */
	15,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Net Number",		/* menu_label */
	DB_NETNUM_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:networks_netnumber",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	106,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Aliases:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_ALIASES_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:networks_aliases",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	106,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	106,				/* item_x */
	97,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	networks_db = {
	"Networks",			/* scroll_list_name */
	"Database Manager - Networks Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	4,				/* num_db_fields */
	network_fields,			/* field_def_array */
	DB_SET_NETWORKS_MTHD,		/* set_method */
	DB_LIST_NETWORKS_MTHD,		/* list_method */
	DB_REMOVE_NETWORKS_MTHD,	/* remove_method */
	DB_GET_NETWORKS_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	72,				/* addmod_apply_button_x */
	138,				/* addmod_apply_button_y */
	127,				/* addmod_reset_button_x */
	138,				/* addmod_reset_button_y */
	182,				/* addmod_help_button_x */
	138,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Password definitions
 */

choice_def	passwd_choices[4] = {
	{
	"Password is cleared until first login.",	/* choice_text */
	"",						/* database_value */
	TRUE						/* choice_is_default */
	},
	{ 
	"Account is locked.",				/* choice_text */
	"*LK*",						/* database_value */
	FALSE						/* choice_is_default */
	},
	{ 
	"No password - root setuid access only.",	/* choice_text */
	"NP",						/* database_value */
	FALSE						/* choice_is_default */
	},
	{ 
	"Normal password is set.",			/* choice_text */
	"--",						/* database_value */
	FALSE						/* choice_is_default */
	}
	};

field_def	passwd_fields[13] = {
	{		/* field 0 */
	"User Name:",			/* entry_label */
	15,				/* num_chars_displayed */
	256,				/* db_field_size */
	"User Name",			/* column_label */
	15,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by User Name",		/* menu_label */
	DB_USERNAME_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:username",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	148,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"User ID:",			/* entry_label */
	5,				/* num_chars_displayed */
	5,				/* db_field_size */
	"User ID",			/* column_label */
	7,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by User ID",		/* menu_label */
	DB_UID_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:user_id",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Password Status:",		/* entry_label */
	0,				/* num_chars_displayed */
	0,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_PASSWD_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:password",		/* help_tag */
	TRUE,				/* field_is_choice_item */
	4,				/* num_choices */
	passwd_choices,			/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Comment (GCOS):",		/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment (GCOS)",		/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_GCOS_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_gcos",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	105,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	5,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 4 */
	"Home Path:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_PATH_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_homepath",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	133,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	6,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 5 */
	"Shell:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_SHELL_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_shell",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	161,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	7,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 6 */
	"Group ID:",			/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_GID_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:passwd_groupid",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	189,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 7 */
	"Max Days Valid:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_MAXIMUM_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_max_days",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	217,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	10,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 8 */
	"Days Warning:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_WARN_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_days_warning",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	245,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	11,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 9 */
	"Last Mod Date:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_LASTCHANGED_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_last_mod_date",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	273,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	8,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 10 */
	"Expiration Date:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_EXPIRE_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_expire_date",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	301,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	13,				/* textfile_sequence_num */
	TRUE				/* field_followed_by_unused_field */
	},
	{		/* field 11 */
	"Min Change Days:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_MINIMUM_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_min_days",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	329,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	9,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 12 */
	"Max Inactive Days:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_INACTIVE_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:passwd_max_inactive_days", /* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	148,				/* item_x */
	357,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	12,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	passwd_db = {
	"Passwd",			/* scroll_list_name */
	"Database Manager - Passwd Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry ", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	13,				/* num_db_fields */
	passwd_fields,			/* field_def_array */
	DB_SET_PASSWD_MTHD,		/* set_method */
	DB_LIST_PASSWD_MTHD,		/* list_method */
	DB_REMOVE_PASSWD_MTHD,		/* remove_method */
	DB_GET_PASSWD_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	108,				/* addmod_apply_button_x */
	398,				/* addmod_apply_button_y */
	163,				/* addmod_reset_button_x */
	398,				/* addmod_reset_button_y */
	218,				/* addmod_help_button_x */
	398,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Protocol definitions
 */

field_def	protocols_fields[4] = {
	{		/* field 0 */
	"Protocol Name:",		/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Protocol Name",		/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Protocol Name",	/* menu_label */
	DB_PROTOCOL_NAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:protocols_protoname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	138,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Protocol Number:",		/* entry_label */
	5,				/* num_chars_displayed */
	8,				/* db_field_size */
	"Proto #",			/* column_label */
	7,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Protocol Number",	/* menu_label */
	DB_PROTOCOL_NUM_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:protocols_protonum",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	138,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Aliases:",			/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_ALIASES_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:protocols_aliases",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	138,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	138,				/* item_x */
	97,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	protocol_db = {
	"Protocols",			/* scroll_list_name */
	"Database Manager - Protocols Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	4,				/* num_db_fields */
	protocols_fields,		/* field_def_array */
	DB_SET_PROTOCOLS_MTHD,		/* set_method */
	DB_LIST_PROTOCOLS_MTHD,		/* list_method */
	DB_REMOVE_PROTOCOLS_MTHD,	/* remove_method */
	DB_GET_PROTOCOLS_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	88,				/* addmod_apply_button_x */
	138,				/* addmod_apply_button_y */
	143,				/* addmod_reset_button_x */
	138,				/* addmod_reset_button_y */
	198,				/* addmod_help_button_x */
	138,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	RPC definitions
 */

field_def	rpc_fields[4] = {
	{		/* field 0 */
	"RPC Name:",			/* entry_label */
	20,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"RPC Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by RPC Name",		/* menu_label */
	DB_RPC_NAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:rpc_name",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	109,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"RPC Number:",			/* entry_label */
	20,				/* num_chars_displayed */
	20,				/* db_field_size */
	"RPC #",			/* column_label */
	6,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by RPC Number",		/* menu_label */
	DB_RPC_NUM_PAR,			/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:rpc_number",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	109,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Aliases:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_ALIASES_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:rpc_aliases",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	109,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	109,				/* item_x */
	97,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	rpc_db = {
	"RPC",				/* scroll_list_name */
	"Database Manager - RPC Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	4,				/* num_db_fields */
	rpc_fields,			/* field_def_array */
	DB_SET_RPC_MTHD,		/* set_method */
	DB_LIST_RPC_MTHD,		/* list_method */
	DB_REMOVE_RPC_MTHD,		/* remove_method */
	DB_GET_RPC_MTHD,		/* get_method */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	74,				/* addmod_apply_button_x */
	138,				/* addmod_apply_button_y */
	129,				/* addmod_reset_button_x */
	138,				/* addmod_reset_button_y */
	184,				/* addmod_help_button_x */
	138,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Services definitions
 */

field_def	services_fields[5] = {
	{		/* field 0 */
	"Service Name:",		/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Service Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Service Name",		/* menu_label */
	DB_SERVICE_NAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:services_servicename",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	122,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Port Number:",			/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"Port #",			/* column_label */
	6,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Port Number",		/* menu_label */
	DB_SERVICE_PORT_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	TRUE,				/* field_is_numeric */
	"db_item:services_portnum",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	122,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Protocol Name:",		/* entry_label */
	8,				/* num_chars_displayed */
	8,				/* db_field_size */
	"Protocol",			/* column_label */
	8,				/* column_width */
	TRUE,				/* column_is_fixed_width */
	"List by Protocol Name",	/* menu_label */
	DB_PROTOCOL_NAME_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	TRUE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:services_protoname",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	122,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	"/",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Aliases:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"",				/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_ALIASES_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:services_aliases",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	122,				/* item_x */
	97,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 4 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	122,				/* item_x */
	125,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	5,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	services_db = {
	"Services",			/* scroll_list_name */
	"Database Manager - Services Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	5,				/* num_db_fields */
	services_fields,		/* field_def_array */
	DB_SET_SERVICES_MTHD,		/* set_method */
	DB_LIST_SERVICES_MTHD,		/* list_method */
	DB_REMOVE_SERVICES_MTHD,	/* remove_method */
	DB_GET_SERVICES_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	80,				/* addmod_apply_button_x */
	166,				/* addmod_apply_button_y */
	135,				/* addmod_reset_button_x */
	166,				/* addmod_reset_button_y */
	190,				/* addmod_help_button_x */
	166,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Timezone definitions
 */

field_def	timezone_fields[3] = {
	{		/* field 0 */
	"Host Name:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Host Name",			/* column_label */
	20,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Host Name",		/* menu_label */
	DB_HOSTNAME_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:tzhostname",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	134,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	" ",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Timezone Name:",		/* entry_label */
	15,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Timezone",			/* column_label */
	15,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Timezone Name",	/* menu_label */
	DB_TIMEZONE_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:timezonename",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	134,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Comment:",			/* entry_label */
	25,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	18,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Comment",		/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	134,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	timezone_db = {
	"Timezone",			/* scroll_list_name */
	"Database Manager - Timezone Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	3,				/* num_db_fields */
	timezone_fields,		/* field_def_array */
	DB_SET_TIMEZONE_MTHD,		/* set_method */
	DB_LIST_TIMEZONE_MTHD,		/* list_method */
	DB_REMOVE_TIMEZONE_MTHD,	/* remove_method */
	DB_GET_TIMEZONE_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */
	86,				/* addmod_apply_button_x */
	110,				/* addmod_apply_button_y */
	141,				/* addmod_reset_button_x */
	110,				/* addmod_reset_button_y */
	196,				/* addmod_help_button_x */
	110,				/* addmod_help_button_y */
	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};

/*
 *	Aliases definitions
 */

field_def	aliases_fields[4] = {
	{		/* field 0 */
	"Alias:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Alias",			/* column_label */
	25,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"List by Alias",		/* menu_label */
	DB_ALIAS_NAME_PAR,		/* method_param_name */
	TRUE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	TRUE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:alias_name",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"(string)",			/* example_format: not used */
	95,				/* item_x */
	13,				/* item_y */
	NULL,				/* item_obj */
	"",				/* preceding_text_delimiter */
	1,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 1 */
	"Expansion:",		/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Expansion",			/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_EXPANSION_PAR,		/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:alias_expansion",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	95,				/* item_x */
	41,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	2,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 2 */
	"Comment:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_COMMENT_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:comment",		/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	95,				/* item_x */
	69,				/* item_y */
	NULL,				/* item_obj */
	" #",				/* preceding_text_delimiter */
	4,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	},
	{		/* field 3 */
	"Options:",			/* entry_label */
	30,				/* num_chars_displayed */
	1024,				/* db_field_size */
	"Comment",			/* column_label */
	0,				/* column_width */
	FALSE,				/* column_is_fixed_width */
	"",				/* menu_label */
	DB_OPTIONS_PAR,			/* method_param_name */
	FALSE,				/* field_is_primary_key */
	FALSE,				/* field_is_alternate_key */
	FALSE,				/* field_is_shown_in_list */
	FALSE,				/* field_is_numeric */
	"db_item:alias_options",	/* help_tag */
	FALSE,				/* field_is_choice_item */
	0,				/* num_choices */
	NULL,				/* choice_array */
	"",				/* example_format */
	95,				/* item_x */
	97,				/* item_y */
	NULL,				/* item_obj */
	":",				/* preceding_text_delimiter */
	3,				/* textfile_sequence_num */
	FALSE				/* field_followed_by_unused_field */
	}
	};

dbdef	aliases_db = {
	"Aliases",			/* scroll_list_name */
	"Database Manager - Aliases Database", /* window_header */
	"Database Manager: Add Entry",	/* add_popup_title */
	"Database Manager: Modify Entry", /* modify_popup_title */
	"Database Manager: View Entry", /* view_popup_title */
	"Do you really want to delete this entry?", /* delete_confirm_msg */
	"Delete",			/* delete_yes_button */
	"Cancel",			/* delete_no_button */
	4,				/* num_db_fields */
	aliases_fields,			/* field_def_array */
	DB_SET_ALIASES_MTHD,		/* set_method */
	DB_LIST_ALIASES_MTHD,		/* list_method */
	DB_REMOVE_ALIASES_MTHD,		/* remove_method */
	DB_GET_ALIASES_MTHD,		/* get_method - XXX check this! */
	5,				/* data_window_def_rows */
	300,				/* addmod_window_x_pos */
	200,				/* addmod_window_y_pos */

	78,				/* addmod_apply_button_x */
	129,				/* addmod_apply_button_y */

	151,				/* addmod_reset_button_x */
	129,				/* addmod_reset_button_y */

	215,				/* addmod_help_button_x */
	129,				/* addmod_help_button_y */

	"Add",				/* add_apply_button_label */
	"Reset",			/* add_reset_button_label */
	"Modify",			/* modify_apply_button_label */
	"Reset"				/* modify_reset_button_label */
	};


#define MAX_NUM_DATABASES	14

int		num_databases = MAX_NUM_DATABASES;

dbdef *		(databases[MAX_NUM_DATABASES]) = {
		&aliases_db,		/*  0 */
		&autohome_db,		/*  1 */
		&bootparam_db,		/*  2 */
		&ethers_db,		/*  3 */
		&group_db,		/*  4 */
		&hosts_db,		/*  5 */
		&netgroup_db,		/*  6 */
		&netmasks_db,		/*  7 */
		&networks_db,		/*  8 */
		&passwd_db,		/*  9 */
		&protocol_db,		/* 10 */
		&rpc_db,		/* 11 */
		&services_db,		/* 12 */
		&timezone_db		/* 13 */
		};


#ifdef  __cplusplus
}
#endif

#endif	/* !_DB_DEFS_DEFINED */
