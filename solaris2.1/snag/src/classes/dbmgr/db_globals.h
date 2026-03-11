/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DB_GLOBALS_DEFINED
#define _DB_GLOBALS_DEFINED

#pragma	ident	"@(#)db_globals.h	1.9	92/09/04 SMI"

#ifdef  __cplusplus
extern "C" {
#endif


extern	dbmgr_Basewin_objects *		Dbmgr_Basewin;
extern	dbmgr_LoadPopup_objects *	Dbmgr_LoadPopup;
extern	dbmgr_ShowMatchPopup_objects *	Dbmgr_ShowMatchPopup;
extern	dbmgr_FindPopup_objects	 *	Dbmgr_FindPopup;

extern	Attr_attribute	INSTANCE;
extern	Attr_attribute	ADDMOD_IS_MODIFY;
extern	Attr_attribute	FIELD_NUM;

extern	dbdef *		(databases[]);

extern	Xv_Font		monofont;
extern	Xv_Font		monofontbold;
extern	int		current_database;
extern	longstr		current_match_spec;
extern	int		naming_service;
extern	longstr		domain_host_name;
extern	int		sort_field;
extern	char		def_domain[SYS_NMLN];
extern	char		def_host[SYS_NMLN];
extern	Xv_opaque	addmod_obj;
extern	Xv_opaque	addmod_apply_button_obj;
extern	Xv_opaque	addmod_reset_button_obj;
extern	Xv_opaque	addmod_help_button_obj;
extern	fieldstr	olddatafield[];
extern	fieldstr	newdatafield[];
extern	namestr		nameserv_footer_label[];
extern	Menu		ViewMenu_obj;
extern	Menu		EditMenu_obj;
extern	int		num_ListBy_items;
extern	int		ListByItemNum;
extern	db_entry *	datap;
extern	int		HowManyEntries;
extern	int		PrimaryKeyFieldNum;
extern	int		DispFieldNum[];
extern	int		SortDispField;
extern	int		RowsRead;
extern	int		DispColumnsAvail;
extern	dispstr		SelectedEntryPrimaryKey;
extern	dispstr		SelectedEntryAltKey;
extern	int		AltKeyFieldNum;
extern	namestr		OriginalMenuModifyString;
extern	int		FirstLoad;
extern	int		mono_char_width;
extern	int		BaseWidthK;
extern	int		BaseOrigListX;


#define  ALL_FIELDS        TRUE
#define  DISPLAYED_FIELDS  FALSE

/*
 * The following definitions must correspond with the menu layout 
 * described in DevGuide.
 */
#define ADD_MENU_ITEM_NUM	2
#define MODIFY_MENU_ITEM_NUM	3
#define DELETE_MENU_ITEM_NUM	4

#define MODIFY_MENU_NIS_TEXT	dgettext("dbmgr_labels", "View Entry...")

/* Used to translate from libadmdb to dbmgr constants */
/* These are the offsets in the array of databases in dbmgr */
#define ALIASES_DB_INDEX	0
#define	AUTOHOME_DB_INDEX	1
#define	BOOTPARAM_DB_INDEX	2
#define ETHERS_DB_INDEX		3
#define	GROUP_DB_INDEX		4
#define	HOSTS_DB_INDEX		5
#define	NETGROUP_DB_INDEX	6
#define	NETMASKS_DB_INDEX	7
#define	NETWORKS_DB_INDEX	8
#define	PASSWD_DB_INDEX		9
#define	PROTOCOL_DB_INDEX	10
#define	RPC_DB_INDEX		11
#define SERVICES_DB_INDEX	12
#define	TIMEZONE_DB_INDEX	13


#ifdef  __cplusplus
}
#endif

#endif	/* !_DB_GLOBALS_DEFINED */


