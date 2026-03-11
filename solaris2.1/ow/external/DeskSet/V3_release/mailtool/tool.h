/*      @(#)tool.h 2.36 IEI SMI      */

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */

/*
 * Mailtool - tool global variables
 */

#include <xview/xv_c_types.h>
#include <xview/tty.h>

extern Frame    mt_frame;	/* the mailtool frame */

extern Icon mt_current_icon;
extern Icon mt_unknown_icon;

extern Xv_Font	mt_font;	/* the default font */

extern int	charheight, charwidth;
extern int	mt_popuplines;
extern int	mt_idle;		/* closed, not processing mail */
extern int      mt_iconic;	/* specifies whether tool is to be created
				 * out iconic or not */
extern int      mt_destroying;	/* true if tool is in process of being
				 * destroyed */
extern int	mt_debugging;
extern int	mt_use_alerts;
extern int	mt_bells;	/* number of bells */
extern int	mt_flashes;	/* number of flashes */
extern int	mt_nomail;		/* no mail in current folder */
extern struct folder_obj *current_folder;	/* current folder */
extern int      mt_system_mail_box;	/* true if current folder is system
					 * mail box */
extern char    *mt_load_from_folder;
extern char    *mt_namestripe_right;


struct reply_panel_data {
	Frame		frame;
	Panel		reply_panel;
	Textsw		replysw;
	Textsw          replysw_view;   /* first view of replysw */
	Tty		rpd_ttysw;
	struct attach_list	*rpd_al;
	Menu		header_menu;
	Panel_item	deliver_item;
#ifdef EDITOR
	Panel_item	edit_item;
#endif
	Panel_item	clear_item;
	Panel_item	address_item;
#ifdef	COMPOSE_ADDR
	Menu		addr_menu;
	Panel_item	to_item;
#endif	COMPOSE_ADDR
	Panel_item	dest_fillin;
	Panel_item	subject_fillin;
	Panel_item	cc_fillin;
	Panel_item	bcc_fillin;
	Panel_item	rpd_record_item;
	int		base_fillin_y;
	int		incr_fillin_y;
	Icon		composing_icon;
	struct reply_panel_data	*next_ptr;
	void		(*rpd_old_notify_proc)();
	struct msg	*reply_msg;	/* the sending message */
	char		*rpd_dead_letter;
	char		inuse;		/* 0 = available, 1 = inuse */
	char		rpd_modified;
	char		rpd_checkpt;	/* set to TRUE if rpd_modified is set */
	char		rpd_rmdead;	/* rm dead letter if delivery success */
	char            itimer_started; /* set to TRUE when itimermax started */
#ifdef EDITOR
	char		rpd_editor_inuse;
	char		*rpd_editor_file;
#endif
};


struct view_window_list {
	Frame		vwl_frame;
	Frame		vwl_headerframe;
	Textsw		vwl_textsw;
	struct view_window_list	*vwl_next;
	struct attach_list	*vwl_al;
	struct msg     *vwl_msg;	/* the message */
	char		vwl_garbage;	/* 0 = good, 1 = garbage */
	char		vwl_modified;	/* TRUE if window was changed */
	char		vwl_only_attach_modified; /* TRUE if only attachment
						   * part was changed
						   */
};

struct inactivation_list {
	Xv_opaque	handle;
	int		panel_item;
	struct	inactivation_list	*next_ptr;
};

/*
 * a pointer to a struct of this type is the value returned by the menus
 * behind the buttons on the  mailtool control panel. The generic panel event
 * proc then calls the appropriate procedure after setting the shift mask. 
 */


/* Mailtool notify procs and event procs */

EXTERN_FUNCTION(void mt_commit_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_comp_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_copy_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_del_proc, (Menu menu, Menu_item menu_item, Event *ie));
EXTERN_FUNCTION(void mt_menu_done_proc, (Menu menu, Menu_item menu_item, Event *ie));
EXTERN_FUNCTION(void mt_deliver_proc, (Menu menu, Menu_item menu_item));
#ifdef PEM
EXTERN_FUNCTION(void mt_pem_proc, (Menu menu, Menu_item menu_item));
#endif PEM
EXTERN_FUNCTION(void mt_done_proc, (Panel_item item, Event *ie));
EXTERN_FUNCTION(void mt_include_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_next_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_new_mail_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_prev_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_print_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_reply_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_save_proc, (Menu menu, Menu_item menu_item));
EXTERN_FUNCTION(void mt_sort_proc, (Menu menu, Menu_item menu_item));


/* generate procs */

EXTERN_FUNCTION(Menu mt_get_folder_menu,
	(Menu m, char *path_string, char *item_string));

EXTERN_FUNCTION(Menu mt_folder_menu_gen_proc,(Menu m, Menu_generate operation));


/* miscellaneous routines shared by several modules */


void	mt_init_mailtool_defaults(), mt_parse_tool_args();
void	mt_create_compose_textsw();

struct reply_panel_data		*mt_create_compose_panel();
struct reply_panel_data		*mt_get_compose_frame();

void	mt_init_tool_storage(), mt_start_tool();
void	mt_add_menu_item();
void	mt_start_timer(), mt_load_headers(), mt_append_headers();
void	mt_update_headersw(), mt_update_msgsw();
void	mt_save_curmsgs();
void	mt_restore_namestripe();
void	mt_announce_mail();
void	mt_new_folder();
void	mt_stop_reply(), mt_display_reply();
void	mt_undel_list_init();
void	mt_busy();

FILE	*mt_fopen();

extern char	*mt_strip_leading_blanks();
extern char  	*mt_strip_trailing_blanks();

EXTERN_FUNCTION(void mt_vs_warn, (Frame frame, char *fmt, ...));
EXTERN_FUNCTION(int mt_vs_confirm,
	(Frame frame, int optional, char *button1, char *button2, char *fmt,
	...));

#include "../maillib/obj.h"
#define m_msgnum mo_msg_number
EXTERN_FUNCTION(struct msg *LINE_TO_MSG, (int line));
EXTERN_FUNCTION(struct msg *NUM_TO_MSG, (int num));
EXTERN_FUNCTION(void CLEAR_MSGS, (_VOID_));
EXTERN_FUNCTION(struct msg *FIRST_NDMSG, (struct folder_obj *folder));
EXTERN_FUNCTION(struct msg *NEXT_NDMSG, (struct msg *mg));
EXTERN_FUNCTION(struct msg *LAST_NDMSG, (struct folder_obj *folder));
EXTERN_FUNCTION(struct msg *PREV_NDMSG, (struct msg *msg));

