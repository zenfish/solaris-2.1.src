
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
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
        NASA FAR Supplement.
 */

#ifndef	instb_HEADER
#define	instb_HEADER

/*
 * instb_ui.h - User interface object and function declarations.
 */

extern Xv_opaque	instb_prop_menu_create();

extern Xv_opaque	instb_drctry_menu_create();

extern Xv_opaque	instb_app_menu_create();

extern Menu		text_submenu_hdlr();
extern Menu		inst_submenu_hdlr();
extern Menu		run_submenu_hdlr();

#ifndef SVR4
extern Xv_opaque	xv_create();
#endif

typedef struct {
	Xv_opaque	base;
	Xv_opaque	mncntrl;
	Xv_opaque	prop_bt;
	Xv_opaque	prop_menu;
	Xv_opaque	prop_menu_genitem;
	Xv_opaque	prop_menu_curappitem;
	Xv_opaque	cat_bt;
	Xv_opaque	drctry_bt;
	Xv_opaque	drctry_text;
	Xv_opaque	drctry_item[NUMDIR];
	Xv_opaque	drctry_menu;
	Xv_opaque	curcat_msg;
	Xv_opaque	app_msg;
	Xv_opaque	curdrctry_msg;
	Xv_opaque	app_opt_bt;
	Xv_opaque	app_cnvs;
	Xv_window	app_cnvs_pw;
	Window		app_cnvs_xid;
	Xv_opaque	app_scroll_h;
	Xv_opaque	app_scroll_v;
} instb_base_objects;
extern void	instb_base_objects_initialize();
extern void	instb_base_create();

extern void	instb_base_mncntrl_create();

extern void	instb_base_app_opt_bt_create();

extern void	instb_base_prop_bt_create();

extern void	instb_base_cat_bt_create();

extern void	instb_base_drctry_bt_create();

extern void	instb_base_drctry_text_create();

extern void	instb_base_curcat_msg_create();
extern void	instb_base_app_msg_create();

extern void	instb_base_curdrctry_msg_create();

extern void	instb_base_app_cnvs_create();

typedef struct {
	Xv_opaque	curapp_pu;
	Xv_opaque	curapp_cntrl;
	Xv_opaque	curapp_name;
	Xv_opaque	curapp_version;
	Xv_opaque	curapp_co;
	Xv_opaque	curapp_arch;
	Xv_opaque	curapp_os;
	Xv_opaque	curapp_demo_text;
} instb_curapp_pu_objects;
extern void	instb_curapp_pu_objects_initialize();
extern void	instb_curapp_pu_create();

extern void	instb_curapp_cntrl_create();

extern void	instb_curapp_name_create();

extern void	instb_curapp_version_create();

extern void	instb_curapp_co_create();

extern void	instb_curapp_arch_create();

extern void	instb_curapp_os_create();

extern void	instb_curapp_demo_text_create();

typedef struct {
	Xv_opaque	genprop_pu;
	Xv_opaque	genprop_cntrl;
	Xv_opaque	tool_version;
	Xv_opaque	drctry_cur;
} instb_genprop_pu_objects;
extern void	instb_genprop_pu_objects_initialize();
extern void	instb_genprop_pu_create();

extern void	instb_genprop_pu_cntrl_create();
extern void	instb_genprop_pu_tool_version_create();
extern void	instb_genprop_pu_drctry_cur_create();

typedef struct {
	Xv_opaque	cat_popup;
	Xv_opaque	cat_cntrl;
	Xv_opaque	cat_list;
	Xv_opaque	cat_apply_bt;
} instb_cat_popup_objects;
extern void	instb_cat_popup_objects_initialize();
extern void	instb_cat_popup_create();

extern void	instb_cat_cntrl_create();

extern void	instb_cat_list_create();

extern void	instb_cat_apply_bt_create();

typedef struct {
	Xv_opaque	text_pu;
	Xv_opaque	text_win;
	Xv_opaque	text_pu_cntrl;
	Xv_opaque	text_print_bt;
} instb_text_pu_objects;
extern void	instb_text_pu_objects_initialize();
extern void	instb_text_pu_create();
extern void	instb_text_pu_cntrl_create();
extern void	instb_text_print_bt_create();

extern void	instb_text_win_create();

typedef struct {
	Xv_opaque	app_opt_menu;
	Xv_opaque	app_cnvs_menu;
	Xv_opaque	prop_item;
	Xv_opaque	text_item;
	Xv_opaque	inst_item;
	Xv_opaque	run_item;
	Xv_opaque	text_submenu;
	Xv_opaque	run_submenu;
	Xv_opaque	inst_submenu;
} instb_app_menu_objects;
#endif
