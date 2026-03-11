/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma       ident   "@(#)user_util.c 1.2     92/06/19 SMI"

/* users_util.c */


#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <xview/scrollbar.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <admin/adm_fw.h>
#include "group.h"
#include "cl_user_parms.h"
#include "user_ui.h"
#include "user_strings.h"
#include "user_globals.h"
#include "admusr.h"


#define FIX(string) (string ? string : "<null>")


void display_method_errmsg (
	int	err_code,
	int	err_clean, 
	char * const errmsg);

#if USE_TWO_SIZE_MODIFY_WINDOW
int set_modify_values (char * how_much_detail);
#else
int set_modify_values();
#endif

void set_modify_items_readonly (int set_readonly);

void format_the_date (
	int	day, 
	int	month, 
	int	year, 
	char *	result_p);

void parse_formatted_date (
	char *		str,
	Xv_opaque	day_item,
	Xv_opaque	month_item,
	Xv_opaque	year_item);



const int	day_limit[13] = {
	 0,  /* None      */
	31,  /* January   */
	28,  /* February  */
	31,  /* March     */
	30,  /* April     */
	31,  /* May       */
	30,  /* June      */
	31,  /* July      */
	31,  /* August    */
	30,  /* September */
	31,  /* October   */
	30,  /* November  */
	31   /* December  */
	};

/*
 * The arrays day_choices and year_choices must correspond exactly with
 * the choices defined for expiration day and expiration year in DevGuide.
 * The result of the funny order of choices in day_choices is that the
 * day numbers will increase from left to right in the item, rather than
 * increasing from top to bottom. Note that zero is the "None" case.
 */

#define		NUM_DAY_CHOICES  32 
const int	num_day_choices = NUM_DAY_CHOICES;
int		day_choices[NUM_DAY_CHOICES] = {
		0,  8, 16, 24,
		1,  9, 17, 25,
		2, 10, 18, 26,
		3, 11, 19, 27,
		4, 12, 20, 28,
		5, 13, 21, 29,
		6, 14, 22, 30,
		7, 15, 23, 31 };

#define		NUM_YEAR_CHOICES  11
const int	num_year_choices = NUM_YEAR_CHOICES;
int		year_choices[NUM_YEAR_CHOICES] = {
		0, 1992, 1993, 1994, 1995, 1996, 1997, 1998, 1999, 2000, 2001};


int
max2 (
	int a, 
	int b)
{
return (a > b ? a : b);
}





int
min2 (
	int a, 
	int b)
{
return (a < b ? a : b);
}





#define EQSTR(A,B)  (strcmp((A),(B)) == 0)





void
stringcopy (
	char * dest, 
	char * src, 
	int maxlen)
{
if (dest == NULL)
	{
	fprintf (stderr, 
		"Attempt to copy a string into a null pointer. Aborting.\n");
	abort();
	}
if (src == NULL)
	{
	dest[0] = NULL;
	}
else
	{
	strncpy (dest, src, maxlen);
	dest[maxlen-1] = NULL;
	}
}





void
set_frames_busy()
{
xv_set (User_basewin->basewin,                     FRAME_BUSY, TRUE, NULL);
xv_set (User_NameService_popup->NameService_popup, FRAME_BUSY, TRUE, NULL);
xv_set (User_ModifyUser_popup->ModifyUser_popup,   FRAME_BUSY, TRUE, NULL);
xv_set (User_AddUser_popup->AddUser_popup,         FRAME_BUSY, TRUE, NULL);
xv_set (User_DeleteUser_popup->DeleteUser_popup,   FRAME_BUSY, TRUE, NULL);
}





void
set_frames_unbusy()
{
xv_set (User_basewin->basewin,                     FRAME_BUSY, FALSE, NULL);
xv_set (User_NameService_popup->NameService_popup, FRAME_BUSY, FALSE, NULL);
xv_set (User_ModifyUser_popup->ModifyUser_popup,   FRAME_BUSY, FALSE, NULL);
xv_set (User_AddUser_popup->AddUser_popup,         FRAME_BUSY, FALSE, NULL);
xv_set (User_DeleteUser_popup->DeleteUser_popup,   FRAME_BUSY, FALSE, NULL);
}





int
contains_wildcard (const char * input)
{
int	len;

len = strlen(input);
if (len == 0)
	return FALSE;
return ((strcspn (input, "*[]\\") == len) ? FALSE : TRUE);
}





#if USE_TWO_SIZE_MODIFY_WINDOW
void
grow_modify_window()
{
int		owner_read;
int		owner_write;
int		owner_exec;
int		group_read;
int		group_write;
int		group_exec;
int		world_read;
int		world_write;
int		world_exec;
full_data	userdata;
char *		cusername;
char *		cuid;
int		err_code;
int		err_clean;
char		err_msg[USR_MAX_ERR_SIZE];
int		status;
int		password_item_value;
shortstr	sp_passwd;
shortstr	epasswd;
shortstr	permis_str;
shortstr	auto_home_str;
shortstr	cred_str;


if (!ModifyWinIsFull)
	{
	status = set_modify_values (USR_VAL_VIEW_ALL);
	/* If the method fails, don't grow the window. */
	if (status != 0)
		return;
	ModifyWinIsFull = TRUE;
	}

/* Make the lower panel visible. */
xv_set (User_ModifyUser_popup->ModifyUser_bottom_controls,
	XV_SHOW, TRUE,
	NULL);

/* Resize the frame to show the lower panel. */
xv_set (User_ModifyUser_popup->ModifyUser_popup,
	XV_HEIGHT, ModOrigWinHeight,
	XV_WIDTH,  ModOrigWinWidth,
	NULL);

/* Hide the "Grow" button and the top Apply/Reset/Help buttons. */
xv_set (User_ModifyUser_popup->ModGrowWindow_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Apply_top_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Reset_top_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Help_top_button,  XV_SHOW, FALSE, NULL);

window_fit (User_ModifyUser_popup->ModifyUser_top_controls);
}
#endif





#if USE_TWO_SIZE_MODIFY_WINDOW
void
shrink_modify_window()
{
/* Make the botton panel invisible. */
xv_set (User_ModifyUser_popup->ModifyUser_bottom_controls,
	XV_SHOW, FALSE,
	NULL);

/* Show the "Grow" button and the top Apply/Reset/Help buttons. */
xv_set (User_ModifyUser_popup->ModGrowWindow_button, XV_SHOW, TRUE, NULL);
xv_set (User_ModifyUser_popup->Mod_Help_top_button,  XV_SHOW, TRUE, NULL);
if (NamingService == NS_NIS)
    {
    xv_set (User_ModifyUser_popup->Mod_Apply_top_button, XV_SHOW, FALSE, NULL);
    xv_set (User_ModifyUser_popup->Mod_Reset_top_button, XV_SHOW, FALSE, NULL);
    }
else
    {
    xv_set (User_ModifyUser_popup->Mod_Apply_top_button, XV_SHOW, TRUE, NULL);
    xv_set (User_ModifyUser_popup->Mod_Reset_top_button, XV_SHOW, TRUE, NULL);
    }

/* Resize the frame to hold just the top panel. */
window_fit (User_ModifyUser_popup->ModifyUser_top_controls);
window_fit (User_ModifyUser_popup->ModifyUser_popup);
}
#endif





/*
 * Do initialization things that are necessary before we turn control
 * over to XView.
 */
void
user_init()
{

xv_set (User_SetPassword_popup->password1_text,
	PANEL_MASK_CHAR, '*',
	NULL);
xv_set (User_SetPassword_popup->password2_text,
	PANEL_MASK_CHAR, '*',
	NULL);

BaseOrigWinHeight  = (int) xv_get (User_basewin->basewin,       XV_HEIGHT);
BaseOrigWinWidth   = (int) xv_get (User_basewin->basewin,       XV_WIDTH);
ModOrigWinHeight   = (int) xv_get (User_ModifyUser_popup->ModifyUser_popup,
								XV_HEIGHT);
ModOrigWinWidth    = (int) xv_get (User_ModifyUser_popup->ModifyUser_popup,
								XV_WIDTH);
BaseOrigListHeight = (int) xv_get (User_basewin->UserList_list, XV_HEIGHT);
BaseOrigListWidth  = (int) xv_get (User_basewin->UserList_list, 
							      PANEL_LIST_WIDTH);
BaseOrigListX      = (int) xv_get (User_basewin->UserList_list, XV_X);
BaseOrigListY      = (int) xv_get (User_basewin->UserList_list, XV_Y);
BaseHeightK        = BaseOrigWinHeight - BaseOrigListHeight - BaseOrigListY;
BaseWidthK         = BaseOrigWinWidth  - BaseOrigListWidth  - BaseOrigListX;
BaseRowHeight      = (int) xv_get (User_basewin->UserList_list, 
							PANEL_LIST_ROW_HEIGHT);
BaseMinWidth       = 420;  /* empirically derived constant */
BaseMinHeight      = 3 * BaseRowHeight + BaseOrigListY + BaseHeightK;

/* Get the default font so we can find out its size */
DefaultFont = (Xv_Font) xv_get (User_basewin->BasewinControls, XV_FONT);
DefaultFontSize = (int) xv_get (DefaultFont, FONT_SIZE);

/* Use that font size to get the monospaced normal and bold fonts. */
MonoFont = (Xv_Font) xv_find (User_basewin->basewin, FONT, 
	FONT_FAMILY, FONT_FAMILY_DEFAULT_FIXEDWIDTH,
	FONT_SIZE, DefaultFontSize,
	NULL);
MonoFontBold = (Xv_Font) xv_find (User_basewin->basewin, FONT, 
	FONT_FAMILY, FONT_FAMILY_DEFAULT_FIXEDWIDTH,
	FONT_SIZE, DefaultFontSize,
	FONT_STYLE, FONT_STYLE_BOLD,
	NULL);

MonoCharWidth = (int) xv_get (MonoFont, FONT_DEFAULT_CHAR_WIDTH);

/* Enforce a minimum size for this resizeable window. */
xv_set (User_basewin->basewin,
	FRAME_MIN_SIZE, BaseMinWidth, BaseMinHeight,
	NULL);

/*
 * Get the default domain and host names, save them for later use, 
 * and put them in the popup text fields.
 */
sysinfo (SI_SRPC_DOMAIN, DefDomain, sizeof(DefDomain));
sysinfo (SI_HOSTNAME,    DefHost,   sizeof(DefHost));
xv_set (User_NameService_popup->NISplusDomainName_text,
	PANEL_VALUE, DefDomain,
	NULL);
xv_set (User_NameService_popup->NISDomainName_text,
	PANEL_VALUE, DefDomain,
	NULL);
xv_set (User_NameService_popup->EtcFileName_text,
	PANEL_VALUE, DefHost,
	NULL);

/* put strings in arrays for later easy use */
stringcopy (nameserv_names[NS_NISPLUS], USR_VAL_NS_NIS_PLUS,
	sizeof(nameserv_names[0]));
stringcopy (nameserv_names[NS_NIS],     USR_VAL_NS_NIS,
	sizeof(nameserv_names[0]));
stringcopy (nameserv_names[NS_ETC],     USR_VAL_NS_UFS,
	sizeof(nameserv_names[0]));

EditMenuObj = (Menu) xv_get (User_basewin->BasewinEdit_button,
				PANEL_ITEM_MENU);
AddMenuItem    = (Menu_item) xv_get (EditMenuObj, MENU_NTH_ITEM, 
	ADD_MENU_ITEM_NUM);
ModifyMenuItem = (Menu_item) xv_get (EditMenuObj, MENU_NTH_ITEM, 
	MODIFY_MENU_ITEM_NUM);
CopyMenuItem   = (Menu_item) xv_get (EditMenuObj, MENU_NTH_ITEM,
	COPY_MENU_ITEM_NUM);
DeleteMenuItem = (Menu_item) xv_get (EditMenuObj, MENU_NTH_ITEM, 
	DELETE_MENU_ITEM_NUM);
RefreshMenuItem= (Menu_item) xv_get (EditMenuObj, MENU_NTH_ITEM,
	REFRESH_MENU_ITEM_NUM);

stringcopy (OriginalMenuModifyString, 
	(char *) xv_get (ModifyMenuItem, MENU_STRING),
	sizeof(OriginalMenuModifyString));

stringcopy (OriginalModifyWinHeader,
	(char *) xv_get (User_ModifyUser_popup->ModifyUser_popup, FRAME_LABEL),
	sizeof(OriginalModifyWinHeader));


#if USE_TWO_SIZE_MODIFY_WINDOW
/* Set the modify window to be small/shrunk initially. */
shrink_modify_window();
#else
/* Make the lower panel visible. */
xv_set (User_ModifyUser_popup->ModifyUser_bottom_controls,
	XV_SHOW, TRUE,
	NULL);

/* Hide the "Grow" button and the top Apply/Reset/Help buttons. */
xv_set (User_ModifyUser_popup->ModGrowWindow_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Apply_top_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Reset_top_button, XV_SHOW, FALSE, NULL);
xv_set (User_ModifyUser_popup->Mod_Help_top_button,  XV_SHOW, FALSE, NULL);

/* Hide the "Shrink button too. */
xv_set (User_ModifyUser_popup->ModShrinkWindow_button, XV_SHOW, FALSE, NULL);

window_fit (User_ModifyUser_popup->ModifyUser_top_controls);
#endif


/* Pick up the current (default) settings (as defined in DevGuide). */
NamingService = (int) xv_get (User_NameService_popup->NameService_setting,
	PANEL_VALUE);
ShowWhat = (int) xv_get (User_NameService_popup->ShowSomeAllUsers_setting,
	PANEL_VALUE);

return;
}





void
set_add_defaults()
{

/* Set the first text item to have the caret. */
xv_set (User_AddUser_popup->AddUser_controls,
	PANEL_CARET_ITEM, User_AddUser_popup->AddLoginName_text,
	NULL);

#define IP  User_AddUser_popup
/* set popup title and button names */
xv_set (IP->AddUser_popup,  XV_LABEL, ADD_USER_TITLE,  NULL);
xv_set (IP->Add_Add_button, XV_LABEL, ADD_USER_BUTTON, NULL);

/* set default values in fields */
xv_set (IP->AddLoginName_text,        PANEL_VALUE, "", NULL);
xv_set (IP->AddUserID_text,           PANEL_VALUE, "", NULL);
xv_set (IP->AddPrimaryGroup_text,     PANEL_VALUE, "other", NULL);
xv_set (IP->AddSecondaryGroups_text,  PANEL_VALUE, "", NULL);
xv_set (IP->AddComment_text,          PANEL_VALUE, "", NULL);
xv_set (IP->AddDefaultShell_setting,  PANEL_VALUE, SHELL_IS_BOURNE,   NULL);
xv_set (IP->AddDefaultShell_text,     
	PANEL_VALUE, SHELL_BOURNE_PATH, 
	PANEL_READ_ONLY, TRUE,
	PANEL_VALUE_UNDERLINED, FALSE,
	NULL);
xv_set (IP->AddPassword_setting,
	PANEL_VALUE, PASSWD_IS_CLEARED_UNTIL_LOGIN, NULL);
xv_set (IP->AddMinChange_text,          PANEL_VALUE, "0", NULL);
xv_set (IP->AddMaxChange_text,          PANEL_VALUE, "", NULL);
xv_set (IP->AddMaxInactive_text,        PANEL_VALUE, "", NULL);
xv_set (IP->AddExpireDateDay_setting,   PANEL_VALUE,  0, NULL);
xv_set (IP->AddExpireDateMonth_setting, PANEL_VALUE,  0, NULL);
xv_set (IP->AddExpireDateYear_setting,  PANEL_VALUE,  0, NULL);
xv_set (IP->AddWarning_text,            PANEL_VALUE, "", NULL);

/*
 * Set the default to NOT create a home directory, and disable the
 * appropriate items.
 */
#define HOME_DIR_DEFAULT_SETTING  0
xv_set (IP->AddCreateHomeDir_setting, 
	PANEL_VALUE, HOME_DIR_DEFAULT_SETTING, 
	NULL);
user_AddUser_popup_AddCreateHomeDir_setting_notify_callback (
	IP->AddCreateHomeDir_setting, 
	HOME_DIR_DEFAULT_SETTING, NULL);

xv_set (IP->AddHomeDirPath_text,         PANEL_VALUE, "", NULL);
xv_set (IP->AddHomeDirServer_text,       PANEL_VALUE, "", NULL);
xv_set (IP->AddHomeDirSkelPath_text,     PANEL_VALUE, "", NULL);
xv_set (IP->AddAutoHomeSetup_setting,    PANEL_VALUE,  0, NULL);

#define MD  DEFAULT_HOME_DIRECTORY_MODE
xv_set (IP->AddPermisOwnerRead_setting,  PANEL_VALUE, MD & 0400 ? 1 : 0, NULL);
xv_set (IP->AddPermisOwnerWrite_setting, PANEL_VALUE, MD & 0200 ? 1 : 0, NULL);
xv_set (IP->AddPermisOwnerExec_setting,  PANEL_VALUE, MD & 0100 ? 1 : 0, NULL);

xv_set (IP->AddPermisGroupRead_setting,  PANEL_VALUE, MD & 0040 ? 1 : 0, NULL);
xv_set (IP->AddPermisGroupWrite_setting, PANEL_VALUE, MD & 0020 ? 1 : 0, NULL);
xv_set (IP->AddPermisGroupExec_setting,  PANEL_VALUE, MD & 0010 ? 1 : 0, NULL);

xv_set (IP->AddPermisWorldRead_setting,  PANEL_VALUE, MD & 0004 ? 1 : 0, NULL);
xv_set (IP->AddPermisWorldWrite_setting, PANEL_VALUE, MD & 0002 ? 1 : 0, NULL);
xv_set (IP->AddPermisWorldExec_setting,  PANEL_VALUE, MD & 0001 ? 1 : 0, NULL);
#undef MD

xv_set (IP->AddMailServer_text,          PANEL_VALUE, "", NULL);
xv_set (IP->AddCredTableSetup_setting,   PANEL_VALUE, 1, NULL);
#undef IP

/* window will be displayed by our caller */

}





void
set_copy_values()
{
int		owner_read,	owner_write,	owner_exec;
int		group_read,	group_write,	group_exec;
int		world_read,	world_write,	world_exec;
full_data	userdata;
char *		cusername;
char *		cuid;
int		err_code;
int		err_clean;
char		err_msg[USR_MAX_ERR_SIZE];
int		status;
int		password_item_value;
shortstr	sp_passwd;
shortstr	epasswd;
shortstr	permis_str;
shortstr	auto_home_str;
shortstr	cred_str;
int		day_choice;
int		month_choice;
int		year_choice;


/* Set the first text item to have the caret. */
xv_set (User_AddUser_popup->AddUser_controls,
	PANEL_CARET_ITEM, User_AddUser_popup->AddLoginName_text,
	NULL);

/* set popup title and button names */
xv_set (User_AddUser_popup->AddUser_popup,  XV_LABEL, COPY_USER_TITLE,  NULL);
xv_set (User_AddUser_popup->Add_Add_button, XV_LABEL, COPY_USER_BUTTON, NULL);

/* get field values from selected item */
cusername = datap[SelectedRowNum].uname;
cuid      = datap[SelectedRowNum].uid;

#ifdef DEBUG
printf ("set_copy_values calling usr_view_user with %s, %s\n", cusername, cuid);
#endif

set_frames_busy();
status = usr_view_user (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, 
		PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	cusername,		/* cusername	*/
	cuid,			/* cuid		*/
	USR_VAL_VIEW_ALL,	/* view		*/
	userdata.uname,		/* username	*/
	userdata.ucomment,	/* gcos		*/
	sp_passwd,		/* sp_passwd	*/
	epasswd,		/* epasswd	*/
	userdata.uid,		/* uid		*/
	userdata.uprimgrp,	/* gid		*/
	userdata.usecgrps,	/* groups	*/
	userdata.udefshellpath,	/* shell	*/
	userdata.uminchange,	/* min		*/
	userdata.umaxchange,	/* max		*/
	userdata.uwarning,	/* warn		*/
	userdata.umaxinactive,	/* inactive	*/
	userdata.uexpire,	/* expire	*/
	userdata.uhomeserver,	/* home_server	*/
	userdata.uhomepath,	/* home_path	*/
	permis_str,		/* home_mode	*/
	auto_home_str,		/* auto_home	*/
	userdata.umailserver,	/* mail_server	*/
	cred_str		/* cred		*/
	);
set_frames_unbusy();
if (status != ADM_SUCCESS)
	{
	display_method_errmsg (err_code, err_clean, err_msg);
	return;
	}

/* skeleton path is not returned by usr_view_user, so just init to blank */
userdata.uskelpath[0] = NULL;

userdata.uhomepermis = 
	(permis_str != NULL) ? strtol (permis_str, NULL, 0) : 0;
userdata.usetupcredtable = 
	(cred_str      != NULL && EQSTR(cred_str,      USR_VAL_YES));
userdata.usetupautohome =
	(auto_home_str != NULL && EQSTR(auto_home_str, USR_VAL_YES));

if (epasswd != NULL && strlen(epasswd) > (size_t) 0)
	{
	password_item_value = PASSWD_IS_CLEARED_UNTIL_LOGIN;
	}
else if (sp_passwd != NULL && strlen(sp_passwd) > (size_t) 0)
	{
	if (EQSTR(sp_passwd, USR_VAL_PASSWD_NONE))
		password_item_value = PASSWD_IS_SETUID_ACCESS_ONLY;
	else if (EQSTR(sp_passwd, USR_VAL_PASSWD_BLANK))
		password_item_value = PASSWD_IS_CLEARED_UNTIL_LOGIN;
	else if (EQSTR(sp_passwd, USR_VAL_PASSWD_LOCKED))
		password_item_value = PASSWD_IS_ACCT_LOCKED;
	else
		{
		password_item_value = PASSWD_IS_ACCT_LOCKED;
		fprintf (stderr, "set_copy_values found illegal value of"
			"sp_passwd from usr_view_user for user ->%s<-\n",
			cusername);
		}
	}
else
	{
	password_item_value = PASSWD_IS_CLEARED_UNTIL_LOGIN;
	}

#ifdef DEBUG
printf ("set_copy_values called usr_view_user. It returned\n"
	"   status = %d, err_code = %d, err_clean = %d\n"
	"   err_msg = ->%s<-\n"
	"   cusername = ->%s<-"
	"   uname = ->%s<-  uid = ->%s<-  ucomment = ->%s<-\n",
	status, err_code, err_clean, err_msg, 
	cusername, userdata.uname,
	userdata.uid, userdata.ucomment);
#endif

/* set these values into popup fields */
xv_set (User_AddUser_popup->AddLoginName_text,           PANEL_VALUE, 
	"", NULL);
xv_set (User_AddUser_popup->AddUserID_text,              PANEL_VALUE, 
	"", NULL);
xv_set (User_AddUser_popup->AddPrimaryGroup_text,        PANEL_VALUE, 
	userdata.uprimgrp, NULL);
xv_set (User_AddUser_popup->AddSecondaryGroups_text,     PANEL_VALUE, 
	userdata.usecgrps, NULL);
xv_set (User_AddUser_popup->AddComment_text,             PANEL_VALUE, 
	userdata.ucomment, NULL);
if (EQSTR(userdata.udefshellpath, SHELL_C_PATH))
	{
	xv_set (User_AddUser_popup->AddDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_C,
		NULL);
	xv_set (User_AddUser_popup->AddDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else if (EQSTR(userdata.udefshellpath, SHELL_BOURNE_PATH))
	{
	xv_set (User_AddUser_popup->AddDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_BOURNE,
		NULL);
	xv_set (User_AddUser_popup->AddDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else if (EQSTR(userdata.udefshellpath, SHELL_KORN_PATH))
	{
	xv_set (User_AddUser_popup->AddDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_KORN,
		NULL);
	xv_set (User_AddUser_popup->AddDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else
	{
	xv_set (User_AddUser_popup->AddDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_OTHER,
		NULL);
	xv_set (User_AddUser_popup->AddDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, FALSE,
		PANEL_VALUE_UNDERLINED, TRUE,
		NULL);
	}
xv_set (User_AddUser_popup->AddPassword_setting,         PANEL_VALUE, 
	password_item_value, NULL);
xv_set (User_AddUser_popup->AddMinChange_text,           PANEL_VALUE, 
	userdata.uminchange, NULL);
xv_set (User_AddUser_popup->AddMaxChange_text,           PANEL_VALUE, 
	userdata.umaxchange, NULL);
xv_set (User_AddUser_popup->AddMaxInactive_text,         PANEL_VALUE, 
	userdata.umaxinactive, NULL);

parse_formatted_date (userdata.uexpire, 
	User_AddUser_popup->AddExpireDateDay_setting,
	User_AddUser_popup->AddExpireDateMonth_setting,
	User_AddUser_popup->AddExpireDateYear_setting);

xv_set (User_AddUser_popup->AddWarning_text,             PANEL_VALUE, 
	userdata.uwarning, NULL);
/*
 * Set the default to NOT create a home directory, and disable the
 * appropriate items.
 */
#define HOME_DIR_DEFAULT_SETTING  0
xv_set (User_AddUser_popup->AddCreateHomeDir_setting, 
	PANEL_VALUE, HOME_DIR_DEFAULT_SETTING, 
	NULL);
user_AddUser_popup_AddCreateHomeDir_setting_notify_callback (
	User_AddUser_popup->AddCreateHomeDir_setting, 
	HOME_DIR_DEFAULT_SETTING, NULL);

xv_set (User_AddUser_popup->AddHomeDirPath_text,         PANEL_VALUE, 
	userdata.uhomepath, NULL);
xv_set (User_AddUser_popup->AddHomeDirServer_text,       PANEL_VALUE, 
	userdata.uhomeserver, NULL);
xv_set (User_AddUser_popup->AddHomeDirSkelPath_text,     PANEL_VALUE, 
	userdata.uskelpath, NULL);
xv_set (User_AddUser_popup->AddAutoHomeSetup_setting,    PANEL_VALUE, 
	userdata.usetupautohome, NULL);

owner_read  = ((userdata.uhomepermis & 0400) != 0);
owner_write = ((userdata.uhomepermis & 0200) != 0);
owner_exec  = ((userdata.uhomepermis & 0100) != 0);
group_read  = ((userdata.uhomepermis & 0040) != 0);
group_write = ((userdata.uhomepermis & 0020) != 0);
group_exec  = ((userdata.uhomepermis & 0010) != 0);
world_read  = ((userdata.uhomepermis & 0004) != 0);
world_write = ((userdata.uhomepermis & 0002) != 0);
world_exec  = ((userdata.uhomepermis & 0001) != 0);

xv_set (User_AddUser_popup->AddPermisOwnerRead_setting,  PANEL_VALUE, 
	owner_read, NULL);
xv_set (User_AddUser_popup->AddPermisOwnerWrite_setting, PANEL_VALUE, 
	owner_write, NULL);
xv_set (User_AddUser_popup->AddPermisOwnerExec_setting,  PANEL_VALUE, 
	owner_exec, NULL);

xv_set (User_AddUser_popup->AddPermisGroupRead_setting,  PANEL_VALUE, 
	group_read, NULL);
xv_set (User_AddUser_popup->AddPermisGroupWrite_setting, PANEL_VALUE, 
	group_write, NULL);
xv_set (User_AddUser_popup->AddPermisGroupExec_setting,  PANEL_VALUE, 
	group_exec, NULL);

xv_set (User_AddUser_popup->AddPermisWorldRead_setting,  PANEL_VALUE, 
	world_read, NULL);
xv_set (User_AddUser_popup->AddPermisWorldWrite_setting, PANEL_VALUE, 
	world_write, NULL);
xv_set (User_AddUser_popup->AddPermisWorldExec_setting,  PANEL_VALUE, 
	world_exec, NULL);

xv_set (User_AddUser_popup->AddMailServer_text,          PANEL_VALUE, 
	userdata.umailserver, NULL);
xv_set (User_AddUser_popup->AddCredTableSetup_setting,   PANEL_VALUE, 
	userdata.usetupcredtable, NULL);

/* window will be displayed by our caller */

}





void
set_delete_values()
{
/*
 * Remember the name and uid of the entry that is selected now. When we
 * do the delete operation, we want to be sure to do it on this name/uid
 * set. The user may change the selection in the scrolling list before
 * finishing the delete operation.
 */
stringcopy (DeleteCusername, datap[SelectedRowNum].uname,
						sizeof(DeleteCusername));
stringcopy (DeleteCuid, datap[SelectedRowNum].uid, sizeof(DeleteCuid));

#define IP  User_DeleteUser_popup
xv_set (IP->DelUserName_text,PANEL_VALUE, DeleteCusername, NULL);
xv_set (IP->DelUserID_text,  PANEL_VALUE, DeleteCuid,      NULL);
xv_set (IP->DelUserComment_text, 
			     PANEL_VALUE, datap[SelectedRowNum].ucomment, NULL);
xv_set (IP->DelUserDelHomeDir_setting, 0, NULL);
xv_set (IP->DelUserDelMailbox_setting, 0, NULL);
#undef IP
}





#if USE_TWO_SIZE_MODIFY_WINDOW
int
set_modify_values (char * how_much_detail)
#else
set_modify_values ()
#endif
{
int		owner_read;
int		owner_write;
int		owner_exec;
int		group_read;
int		group_write;
int		group_exec;
int		world_read;
int		world_write;
int		world_exec;
full_data	userdata;
int		err_code;
int		err_clean;
char		err_msg[USR_MAX_ERR_SIZE];
int		status;
int		password_item_value;
int		home_dir_exists;
shortstr	sp_passwd;
shortstr	epasswd;
shortstr	permis_str;
shortstr	auto_home_str;
shortstr	cred_str;
int		day_choice;
int		month_choice;
int		year_choice;
Xv_opaque	caution_notice;


UserEnteredPassword = FALSE;

/*
 * Set the first text item to have the caret (if it is editable - it is
 * not editable for NIS).
 */
if (NamingService != NS_NIS)
	xv_set (User_ModifyUser_popup->ModifyUser_top_controls,
		PANEL_CARET_ITEM, User_ModifyUser_popup->ModLoginName_text,
		NULL);

/* 
 * Remember the name and uid of the entry that is selected now. When we
 * do the modify operation, we want to be sure to do it on this name/uid
 * set. The user may change the selection in the scrolling list before
 * finishing the modify operation. The user may even delete the entry
 * before attempting to finish the modify operation (in which case the
 * modify will fail with an appropriate error notice.)
 */
stringcopy (ModifyCusername, datap[SelectedRowNum].uname, 
						sizeof(ModifyCusername));
stringcopy (ModifyCuid,      datap[SelectedRowNum].uid, 
						sizeof(ModifyCuid));

#ifdef DEBUG
printf ("set_modify_values calling usr_view_user with %s, %s\n", 
	ModifyCusername, ModifyCuid);
#endif

if (USR_IS_ROOT(ModifyCusername, ModifyCuid))
	{
	caution_notice = xv_create (User_basewin->basewin, NOTICE,
		NOTICE_MESSAGE_STRING, ROOT_MODIFY_CAUTION_MSG,
		NOTICE_BUTTON_YES, ACK_STRING,
		XV_SHOW, TRUE,
		NULL);
	xv_destroy_safe (caution_notice);
	}

#if USE_TWO_SIZE_MODIFY_WINDOW
shrink_modify_window();
ModifyWinIsFull = FALSE;
#endif

set_frames_busy();

status = usr_view_user (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, 
		PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	ModifyCusername,	/* cusername	*/
	ModifyCuid,		/* cuid		*/
#if USE_TWO_SIZE_MODIFY_WINDOW
	how_much_detail,	/* view		*/
#else
	USR_VAL_VIEW_ALL,	/* view         */
#endif
	userdata.uname,		/* username	*/
	userdata.ucomment,	/* gcos		*/
	sp_passwd,		/* sp_passwd	*/
	epasswd,		/* epasswd	*/
	userdata.uid,		/* uid		*/
	userdata.uprimgrp,	/* gid		*/
	userdata.usecgrps,	/* groups	*/
	userdata.udefshellpath,	/* shell	*/
	userdata.uminchange,	/* min		*/
	userdata.umaxchange,	/* max		*/
	userdata.uwarning,	/* warn		*/
	userdata.umaxinactive,	/* inactive	*/
	userdata.uexpire,	/* expire	*/
	userdata.uhomeserver,	/* home_server	*/
	userdata.uhomepath,	/* home_path	*/
	permis_str,		/* home_mode	*/
	auto_home_str,		/* auto_home	*/
	userdata.umailserver,	/* mail_server	*/
	cred_str		/* cred		*/
	);
set_frames_unbusy();
if (status != ADM_SUCCESS)
	{
	display_method_errmsg (err_code, err_clean, err_msg);
	/*
	 * Clear out the username and uid now. The user may have pinned
	 * the modify window and could try to apply it again. That probably
	 * wouldn't hurt, but we really want to force them to start
	 * their modify attempt from the beginning. Note that the failure
	 * here is not a failure to modify but rather a failure to get the
	 * current data of an entry that is to be modified.
	 */
	ModifyCusername[0] = NULL;
	ModifyCuid[0]      = NULL;
	return 1;		/* indicate failure */
	}

#if USE_TWO_SIZE_MODIFY_WINDOW
/*
 * If the user is asking for all data (by pressing the "+" button to grow
 * the modify window), then we should not disturb the fields in the top
 * half of the window because the user might already have changed some
 * values.
 */
if (EQSTR(how_much_detail, USR_VAL_VIEW_ALL))
	goto do_bottom_screen;
#endif

if (epasswd != NULL && strlen(epasswd) > (size_t) 0)
	{
	stringcopy (userdata.upassword, "--", sizeof(userdata.upassword));
	password_item_value = PASSWD_IS_NORMAL_ENCRYPTED;
	}
else if (sp_passwd != NULL && strlen(sp_passwd) > (size_t) 0)
	{
	stringcopy (userdata.upassword, sp_passwd, sizeof(userdata.upassword));
	if (EQSTR(sp_passwd, USR_VAL_PASSWD_NONE))
		password_item_value = PASSWD_IS_SETUID_ACCESS_ONLY;
	else if (EQSTR(sp_passwd, USR_VAL_PASSWD_BLANK))
		password_item_value = PASSWD_IS_CLEARED_UNTIL_LOGIN;
	else if (EQSTR(sp_passwd, USR_VAL_PASSWD_LOCKED))
		password_item_value = PASSWD_IS_ACCT_LOCKED;
	else
		{
		password_item_value = PASSWD_IS_ACCT_LOCKED;
		fprintf (stderr, "set_copy_values found illegal value of"
			"sp_passwd from usr_view_user for user ->%s<-\n",
			ModifyCusername);
		}
	}
else
	{
	stringcopy (userdata.upassword, USR_VAL_PASSWD_BLANK, 
			sizeof(userdata.upassword));
#ifdef DEBUG
	fprintf (stderr, "set_modify_values found both epassed and sp_passwd "
		"blank from usr_view_user for user ->%s<-\n",
		ModifyCusername);
#endif
	password_item_value = PASSWD_IS_CLEARED_UNTIL_LOGIN;
	}

#ifdef DEBUG
printf ("set_copy_values called usr_view_user. It returned\n"
	"   status = %d, err_code = %d, err_clean = %d\n"
	"   err_msg = ->%s<-\n"
	"   cusername = ->%s<-"
	"   uname = ->%s<-  uid = ->%s<-  ucomment = ->%s<-\n"
	"   udefshellpath = ->%s<-\n",
	status, err_code, err_clean, err_msg, 
	ModifyCusername, userdata.uname,
	userdata.uid, userdata.ucomment, userdata.udefshellpath);
#endif

/* set these values into popup fields */
xv_set (User_ModifyUser_popup->ModLoginName_text,           PANEL_VALUE, 
	userdata.uname, NULL);
xv_set (User_ModifyUser_popup->ModUserID_text,              PANEL_VALUE, 
	userdata.uid, NULL);
xv_set (User_ModifyUser_popup->ModPrimaryGroup_text,        PANEL_VALUE, 
	userdata.uprimgrp, NULL);
xv_set (User_ModifyUser_popup->ModComments_text,            PANEL_VALUE, 
	userdata.ucomment, NULL);

if (EQSTR(userdata.udefshellpath, SHELL_C_PATH))
	{
	xv_set (User_ModifyUser_popup->ModDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_C,
		NULL);
	xv_set (User_ModifyUser_popup->ModDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else if (EQSTR(userdata.udefshellpath, SHELL_BOURNE_PATH))
	{
	xv_set (User_ModifyUser_popup->ModDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_BOURNE,
		NULL);
	xv_set (User_ModifyUser_popup->ModDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else if (EQSTR(userdata.udefshellpath, SHELL_KORN_PATH))
	{
	xv_set (User_ModifyUser_popup->ModDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_KORN,
		NULL);
	xv_set (User_ModifyUser_popup->ModDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	}
else
	{
	xv_set (User_ModifyUser_popup->ModDefaultShell_setting,
		PANEL_VALUE, SHELL_IS_OTHER,
		NULL);
	xv_set (User_ModifyUser_popup->ModDefaultShell_text,
		PANEL_VALUE, userdata.udefshellpath,
		PANEL_READ_ONLY, FALSE,
		PANEL_VALUE_UNDERLINED, TRUE,
		NULL);
	}
xv_set (User_ModifyUser_popup->ModPassword_setting,         PANEL_VALUE, 
	password_item_value, NULL);
UsersOrigPassSetting = password_item_value;
xv_set (User_ModifyUser_popup->ModMinChange_text,           PANEL_VALUE, 
	userdata.uminchange, NULL);
xv_set (User_ModifyUser_popup->ModMaxChange_text,           PANEL_VALUE, 
	userdata.umaxchange, NULL);
xv_set (User_ModifyUser_popup->ModMaxInactive_text,         PANEL_VALUE, 
	userdata.umaxinactive, NULL);

parse_formatted_date (userdata.uexpire, 
	User_ModifyUser_popup->ModExpireDateDay_setting,
	User_ModifyUser_popup->ModExpireDateMonth_setting,
	User_ModifyUser_popup->ModExpireDateYear_setting);

xv_set (User_ModifyUser_popup->ModWarning_text,             PANEL_VALUE, 
	userdata.uwarning, NULL);


#if USE_TWO_SIZE_MODIFY_WINDOW
do_bottom_screen:
#endif

if (strlen(permis_str) == 0)
	{
	/*
	 * This means that no home directory exists, so don't let the
	 * user modify the mode/permissions settings.
	 */
	xv_set(User_ModifyUser_popup->ModPermisOwnerRead_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisOwnerWrite_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisOwnerExec_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupRead_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupWrite_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupExec_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldRead_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldWrite_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldExec_setting, 
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModPermissions_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModRead_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModWrite_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModExecute_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModOwner_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModGroup_msg,
		PANEL_INACTIVE, TRUE, NULL);
	xv_set(User_ModifyUser_popup->ModWorld_msg,
		PANEL_INACTIVE, TRUE, NULL);
	}
else
	{
	xv_set(User_ModifyUser_popup->ModPermisOwnerRead_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisOwnerWrite_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisOwnerExec_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupRead_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupWrite_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisGroupExec_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldRead_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldWrite_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermisWorldExec_setting, 
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModPermissions_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModRead_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModWrite_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModExecute_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModOwner_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModGroup_msg,
		PANEL_INACTIVE, FALSE, NULL);
	xv_set(User_ModifyUser_popup->ModWorld_msg,
		PANEL_INACTIVE, FALSE, NULL);
	}

userdata.uhomepermis = 
	(permis_str != NULL) ? strtol (permis_str, NULL, 0) : 0;
userdata.usetupcredtable = 
	(cred_str != NULL && strcmp (cred_str, USR_VAL_YES) == 0);

#if USE_TWO_SIZE_MODIFY_WINDOW
/*
 * If we are viewing just basic data (the top half of the modify window),
 * then we should fill the items in the bottom half with blanks and nulls.
 * This probably isn't necessary, but it's cleaner.
 * Do this by clearing the appropriate fields in "userdata".
 */
if (EQSTR(how_much_detail, USR_VAL_VIEW_BASIC))
	{
	userdata.usecgrps[0]     = NULL;
	userdata.ucreatehomedir  = 0;
	userdata.uhomepath[0]    = NULL;
	userdata.uhomeserver[0]  = NULL;
	userdata.uhomepermis     = 0;
	userdata.usetupautohome  = 0;
	userdata.umailserver[0]  = NULL;
	userdata.uskelpath[0]    = NULL;
	userdata.usetupcredtable = 0;
	}
#endif

xv_set (User_ModifyUser_popup->ModSecondaryGroups_text,     PANEL_VALUE, 
	userdata.usecgrps, NULL);

xv_set (User_ModifyUser_popup->ModHomeDirPath_text,         PANEL_VALUE, 
	userdata.uhomepath, NULL);
xv_set (User_ModifyUser_popup->ModHomeDirServer_text,       PANEL_VALUE, 
	userdata.uhomeserver, NULL);

if (EQSTR (auto_home_str, USR_VAL_YES))
	xv_set (User_ModifyUser_popup->ModAutoHomeSetup_setting, 
		PANEL_VALUE, 1, NULL);
else
	xv_set (User_ModifyUser_popup->ModAutoHomeSetup_setting, 
		PANEL_VALUE, 0, NULL);

/*
 * We infer that a home directory has already been created if the home path
 * returned by the method is not null. If a home directory does not yet
 * exist, we set the default home dir permissions (mode) as we would for
 * an ADD operation.
 */
home_dir_exists = (userdata.uhomepath != NULL && 
		   strlen(userdata.uhomepath) > (size_t) 0);
if (!home_dir_exists)
	userdata.uhomepermis = DEFAULT_HOME_DIRECTORY_MODE;

owner_read  = ((userdata.uhomepermis & 0400) != 0);
owner_write = ((userdata.uhomepermis & 0200) != 0);
owner_exec  = ((userdata.uhomepermis & 0100) != 0);
group_read  = ((userdata.uhomepermis & 0040) != 0);
group_write = ((userdata.uhomepermis & 0020) != 0);
group_exec  = ((userdata.uhomepermis & 0010) != 0);
world_read  = ((userdata.uhomepermis & 0004) != 0);
world_write = ((userdata.uhomepermis & 0002) != 0);
world_exec  = ((userdata.uhomepermis & 0001) != 0);

xv_set (User_ModifyUser_popup->ModPermisOwnerRead_setting,  PANEL_VALUE, 
	owner_read, NULL);
xv_set (User_ModifyUser_popup->ModPermisOwnerWrite_setting, PANEL_VALUE, 
	owner_write, NULL);
xv_set (User_ModifyUser_popup->ModPermisOwnerExec_setting,  PANEL_VALUE, 
	owner_exec, NULL);

xv_set (User_ModifyUser_popup->ModPermisGroupRead_setting,  PANEL_VALUE, 
	group_read, NULL);
xv_set (User_ModifyUser_popup->ModPermisGroupWrite_setting, PANEL_VALUE, 
	group_write, NULL);
xv_set (User_ModifyUser_popup->ModPermisGroupExec_setting,  PANEL_VALUE, 
	group_exec, NULL);

xv_set (User_ModifyUser_popup->ModPermisWorldRead_setting,  PANEL_VALUE, 
	world_read, NULL);
xv_set (User_ModifyUser_popup->ModPermisWorldWrite_setting, PANEL_VALUE, 
	world_write, NULL);
xv_set (User_ModifyUser_popup->ModPermisWorldExec_setting,  PANEL_VALUE, 
	world_exec, NULL);

xv_set (User_ModifyUser_popup->ModMailServerPath_text,      PANEL_VALUE, 
	userdata.umailserver, NULL);
xv_set (User_ModifyUser_popup->ModCredTableSetup_setting,   PANEL_VALUE, 
	userdata.usetupcredtable, NULL);

/* window will be displayed by our caller */

return 0;  /* indicate success */
}





void
set_modify_inactive()
{
xv_set (ModifyMenuItem, MENU_INACTIVE, TRUE, NULL);
xv_set (CopyMenuItem,   MENU_INACTIVE, TRUE, NULL);
xv_set (DeleteMenuItem, MENU_INACTIVE, TRUE, NULL);
}





void
set_modify_active()
{
if (NamingService != NS_NIS)
	{
	xv_set (ModifyMenuItem, MENU_INACTIVE, FALSE, NULL);
	xv_set (CopyMenuItem,   MENU_INACTIVE, FALSE, NULL);
	xv_set (DeleteMenuItem, MENU_INACTIVE, FALSE, NULL);
	}
}





void
set_find_on_or_off()
{
if (HowManyEntries < 2)
	xv_set (User_basewin->BasewinFind_button, PANEL_INACTIVE, TRUE, NULL);
else
	xv_set (User_basewin->BasewinFind_button, PANEL_INACTIVE, FALSE, NULL);
}





void
alloc_data_space()
{
int	num_bytes;


num_bytes = HowManyEntries * sizeof (basic_data);

#ifdef DEBUG
printf ("alloc_data_space called with datap = %d, HowManyEntries = %d\n"
	"attempting to allocate %d bytes\n",
	(int) datap, HowManyEntries, num_bytes);
#endif

datap = realloc (datap, num_bytes);

#ifdef DEBUG
printf ("after call to realloc, datap = %d\n", (int) datap);
#endif

if (!datap)
	{
	fprintf (stderr, "alloc_data_space couldn't alloc memory.\n");
	adm_err_setf (ADM_NOCATS, 999, 
		"Could not allocate memory", "alloc_data_space");
	adm_err_cleanup (ADM_NOCATS, ADM_FAILCLEAN);
	exit (ADM_FAILURE);
	abort();
	}
return;
}





int
compare_basic (
	const void *	e1,
	const void *	e2)
{
return strcmp( ((basic_data *)e1)->uname, ((basic_data *)e2)->uname);
}





void
load_info()
{
int	err_code;
int	err_clean;
char	err_msg[USR_MAX_ERR_SIZE+1];
int	status;
int	nitems;
int	entrynum;
int	keptnum;
char *	who_to_show;
char *	username_ptr;
char *	gcos_ptr;
char *	sp_passwd_ptr;
char *	epasswd_ptr;
char *	uid_ptr;
char *	gid_ptr;
char *	groups_ptr;
char *	shell_ptr;
char *	min_ptr;
char *	max_ptr;
char *	warn_ptr;
char *	inactive_ptr;
char *	expire_ptr;
char *	home_server_ptr;
char *	home_path_ptr;
char *	home_mode_ptr;
char *	auto_home_ptr;
char *	mail_server_ptr;
char *	cred_ptr;
shortstr	permis_str;
shortstr	cred_str;
shortstr	auto_home_str;
shortstr	sp_passwd;
shortstr	epasswd;
full_data	alldata;
medstr		footer_message;


/* Enable all menu items to start; we may disable some of them later. */
xv_set (AddMenuItem,     MENU_INACTIVE, FALSE, NULL);
xv_set (CopyMenuItem,    MENU_INACTIVE, FALSE, NULL);
xv_set (DeleteMenuItem,  MENU_INACTIVE, FALSE, NULL);
xv_set (ModifyMenuItem,  MENU_INACTIVE, FALSE, NULL);
xv_set (RefreshMenuItem, MENU_INACTIVE, FALSE, NULL);

/* Show the chosen naming service in the base window footer. */
switch (NamingService)
    {
    case NS_NIS:
	sprintf (footer_message, RIGHT_FOOTER_MSG_NIS, 
		NAMING_SERVICE_NIS,
		(char *) xv_get 
			(User_NameService_popup->NISplusDomainName_text, 
			PANEL_VALUE));
	break;
    case NS_NISPLUS:
	sprintf (footer_message, RIGHT_FOOTER_MSG_NIS, 
		NAMING_SERVICE_NISPLUS,
		(char *) xv_get 
			(User_NameService_popup->NISplusDomainName_text, 
			PANEL_VALUE));
	break;
    case NS_ETC:
	sprintf (footer_message, RIGHT_FOOTER_MSG_ETC,
		(char *) xv_get 
			(User_NameService_popup->EtcFileName_text, 
			PANEL_VALUE));
	break;
    default:
    	stringcopy(footer_message, "Bug! NamingService bad.", 
    		sizeof(footer_message));
    	break;
    }
xv_set (User_basewin->basewin, 
	FRAME_RIGHT_FOOTER, footer_message,
	NULL);

/* If the user doesn't want to see any entries, do nothing. */
if (ShowWhat == SHOW_NONE)
	{
	HowManyEntries = 0;
	alloc_data_space();
	set_find_on_or_off();
	set_modify_inactive();
	xv_set (RefreshMenuItem, MENU_INACTIVE, TRUE, NULL);
	goto do_common_stuff;
	}

who_to_show = (char *) xv_get (User_NameService_popup->ShowSomeUsersSpec_text,
		PANEL_VALUE);

/*
 * If the user said "show some", but didn't specify a wildcard search,
 * then we can optimize and just look for the one name.
 */
if (ShowWhat == SHOW_SOME && !contains_wildcard(who_to_show))
	{
	/* Get just the one name that the user asked for. */
	HowManyEntries = 1;
	alloc_data_space();
	set_find_on_or_off();
	set_frames_busy();
	status = usr_view_user (
		&err_code,
		&err_clean,
		err_msg,
		nameserv_names[NamingService],
		(char *) xv_get 
			(User_NameService_popup->NISplusDomainName_text, 
			PANEL_VALUE),
		(char *) xv_get 
			(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
		who_to_show,		/* cusername	*/
		"",			/* cuid		*/
		USR_VAL_VIEW_MINIMAL,	/* view		*/
		datap[0].uname,		/* username	*/
		datap[0].ucomment,	/* gcos		*/
		sp_passwd,		/* sp_passwd	*/
		epasswd,		/* epasswd	*/
		datap[0].uid,		/* uid		*/
		alldata.uprimgrp,	/* gid		*/
		alldata.usecgrps,	/* groups	*/
		alldata.udefshellpath,	/* shell	*/
		alldata.uminchange,	/* min		*/
		alldata.umaxchange,	/* max		*/
		alldata.uwarning,	/* warn		*/
		alldata.umaxinactive,	/* inactive	*/
		alldata.uexpire,	/* expire	*/
		alldata.uhomeserver,	/* home_server	*/
		alldata.uhomepath,	/* home_path	*/
		permis_str,		/* home_mode	*/
		auto_home_str,		/* auto_home	*/
		alldata.umailserver,	/* mail_server	*/
		cred_str		/* cred		*/
		);
	set_frames_unbusy();
	if (status != ADM_SUCCESS)
		{
		set_modify_inactive();
		display_method_errmsg (err_code, err_clean, err_msg);
		HowManyEntries = 0;
		return;
		}
	alldata.uhomepermis = 
		(permis_str != NULL) ? strtol (permis_str, NULL, 0) : 0;
	alldata.usetupcredtable = 
		(cred_str != NULL && strcmp (cred_str, USR_VAL_YES) == 0);
#ifdef DEBUG
	printf ("load_info called usr_view_user. It returned\n"
		"   status = %d, err_code = %d, err_clean = %d\n"
		"   err_msg = ->%s<-\n"
		"   who_to_show = ->%s<-"
		"   uname = ->%s<-  uid = ->%s<-  ucomment = ->%s<-\n",
		status, err_code, err_clean, err_msg, 
		who_to_show, datap[0].uname,
		datap[0].uid, (datap[0].ucomment ? datap[0].ucomment : ""));
#endif
	goto do_common_stuff;
	}

/*
 * If we get here, we are either showing all users, or we are showing some
 * users that match a wildcard spec. We fetch all users in either case,
 * then filter them if necessary.
 */
set_frames_busy();
status = usr_list_users (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	USR_VAL_VIEW_MINIMAL,
	&nitems);
set_frames_unbusy();
if (status != ADM_SUCCESS)
	{
	HowManyEntries = 0;
	display_method_errmsg (err_code, err_clean, err_msg);
	set_find_on_or_off();
	set_modify_inactive();
	return;
	}

#ifdef DEBUG
printf ("load_info called usr_list_users. It returned:\n"
	"   status = %d, err_code = %d, err_clean = %d, nitems = %d\n"
	"   err_msg = ->%s<-\n",
	status, err_code, err_clean, nitems, err_msg);
#endif

HowManyEntries = nitems;

alloc_data_space();

set_find_on_or_off();

if (HowManyEntries == 0)
	{
	set_modify_inactive();
	xv_set (User_basewin->basewin,
		FRAME_LEFT_FOOTER, NO_ENTRIES_FOUND,
		NULL);
	return;
	}

set_modify_active();
xv_set (User_basewin->basewin,
	FRAME_LEFT_FOOTER, "",
	NULL);

set_frames_busy();
for (entrynum = 0, keptnum = 0;  entrynum < HowManyEntries;  entrynum++)
	{
	status = usr_next_user (
		&err_code,
		&err_clean,
		err_msg,
		nameserv_names[NamingService],
		(char *) xv_get (User_NameService_popup->NISplusDomainName_text,
			PANEL_VALUE),
		(char *) xv_get (User_NameService_popup->EtcFileName_text,
			PANEL_VALUE),
		USR_VAL_VIEW_MINIMAL,
		&username_ptr,
		&gcos_ptr,
		&sp_passwd_ptr,
		&epasswd_ptr,
		&uid_ptr,
		&gid_ptr,
		&groups_ptr,
		&shell_ptr,
		&min_ptr,
		&max_ptr,
		&warn_ptr,
		&inactive_ptr,
		&expire_ptr,
		&home_server_ptr,
		&home_path_ptr,
		&home_mode_ptr,
		&auto_home_ptr,
		&mail_server_ptr,
		&cred_ptr);
	if (status != ADM_SUCCESS)
		{
		display_method_errmsg (err_code, err_clean, err_msg);
		/*
		 * Now continue with the remaining code, to clean things up
		 * since we may have partial data. Even if we have no data,
		 * we can still make things look presentable.
		 */
		break;
		}
#ifdef DEBUG
	printf ("load_info called usr_next_user for entry %d. It returned\n"
		"   status = %d, err_code = %d, err_clean = %d\n"
		"   err_msg=>%s<\n"
		"   uname=>%s<  uid=>%s<  ucomment=>%s<\n"
		"   sp_passwd=>%s<, epasswd=>%s<, gid=>%s<, groups=>%s<\n"
		"   shell=>%s<, min=>%s<, max=>%s<, warn=>%s<\n"
		"   inactive=>%s<, expire=>%s<\n"
		"   homeserver=>%s<, homepath=>%s<, homemode=>%s<\n"
		"   mailserver=>%s<, cred=>%s<\n",
		entrynum, status, err_code, err_clean, err_msg, 
		username_ptr, uid_ptr, FIX(gcos_ptr), FIX(sp_passwd_ptr),
		FIX(epasswd_ptr), FIX(gid_ptr), FIX(groups_ptr),
		FIX(shell_ptr), FIX(min_ptr), FIX(max_ptr), FIX(warn_ptr),
		FIX(inactive_ptr), FIX(expire_ptr), FIX(home_server_ptr),
		FIX(home_path_ptr), FIX(home_mode_ptr), FIX(mail_server_ptr),
		FIX(cred_ptr));
#endif
	if (ShowWhat == SHOW_ALL || wildmatch(username_ptr, who_to_show))
		{
		stringcopy (datap[keptnum].uname, username_ptr,
			sizeof(datap[0].uname));
		stringcopy (datap[keptnum].uid, uid_ptr, 
			sizeof(datap[0].uid));
		stringcopy (datap[keptnum].ucomment, gcos_ptr, 
			sizeof(datap[0].ucomment));
		keptnum += 1;
		}
	}
HowManyEntries = keptnum;



do_common_stuff:

/*
 * Note that for a variety of reasons (such as method failure),
 * HowManyEntries may be zero or may be some number less than nitems.
 */
set_frames_unbusy();

if (NamingService == NS_NIS)
	{
	/*
	 * Can't change NIS data with this tool, so disable the add, copy and
	 * modify menu items, and rename the modify menu item.
	 */
	xv_set (AddMenuItem,    MENU_INACTIVE, TRUE, NULL);
	xv_set (CopyMenuItem,   MENU_INACTIVE, TRUE, NULL);
	xv_set (DeleteMenuItem, MENU_INACTIVE, TRUE, NULL);
	xv_set (ModifyMenuItem, MENU_STRING, MODIFY_MENU_NIS_TEXT, NULL);
	set_modify_items_readonly (TRUE);
	}
else
	{
	xv_set (ModifyMenuItem, MENU_STRING, OriginalMenuModifyString, NULL);
	set_modify_items_readonly (FALSE);
	}

/* Cred Table setting is meaningful only for NIS+ */
if (NamingService == NS_NISPLUS)
	{
	xv_set (User_AddUser_popup->AddCredTableSetup_setting,
		XV_SHOW, TRUE, NULL);
	xv_set (User_ModifyUser_popup->ModCredTableSetup_setting,
		XV_SHOW, TRUE, NULL);
	}
else
	{
	xv_set (User_AddUser_popup->AddCredTableSetup_setting,
		XV_SHOW, FALSE, NULL);
	xv_set (User_ModifyUser_popup->ModCredTableSetup_setting,
		XV_SHOW, FALSE, NULL);
	}

if (HowManyEntries == 0)
	set_modify_inactive();
else
	{
	/* Sort the data by username. */
	qsort (datap, HowManyEntries, sizeof(basic_data), compare_basic);
	}
}





void
redisplay_info()
{
int		old_num_rows;
Attr_attribute	at[ATTR_STANDARD_SIZE];
int		atpos;
int		new_row_num;
int		rownum;
int		strpos;
medstr		rowstr[(ATTR_STANDARD_SIZE/6) + 1];

/* delete all existing rows in the scrolling list */
old_num_rows = (int) xv_get (User_basewin->UserList_list, PANEL_LIST_NROWS);
xv_set (User_basewin->UserList_list, 
	PANEL_LIST_DELETE_ROWS, 0, old_num_rows,
	NULL);

if (HowManyEntries == 0)
	{
	SelectedRowNum = -1;
	return;
	}

/*
 * Refresh the scrolling list based on data in memory.
 * The code below creates an array of XView attributes so that multiple
 * rows may be set in one call to xv_set. This is a performance
 * optimization.
 */
set_frames_busy();
/* Hide the list while we are changing it to avoid flicker and go faster. */
xv_set (User_basewin->UserList_list, XV_SHOW, FALSE, NULL);
for (	rownum = 0, strpos = 0, atpos = 0;
	rownum < HowManyEntries;
	rownum++, strpos++)
	{
	sprintf (rowstr[strpos], ROW_FORMAT_STR, 
		datap[rownum].uname,
		datap[rownum].uid,
		datap[rownum].ucomment);
#ifdef DEBUG
	printf ("rowstr[%d] is ->%s<-\n", strpos, rowstr[strpos]);
#endif
	at[atpos]   = PANEL_LIST_STRING;
	at[atpos+1] = (Attr_attribute) rownum;
	at[atpos+2] = (Attr_attribute) rowstr[strpos];
	at[atpos+3] = PANEL_LIST_FONT;
	at[atpos+4] = (Attr_attribute) rownum;
	at[atpos+5] = (Attr_attribute) MonoFont;
	atpos += 6;
	if (atpos >= (ATTR_STANDARD_SIZE - 8))
		{
		at[atpos] = NULL;
		xv_set (User_basewin->UserList_list, ATTR_LIST, at, NULL);
		atpos = 0;
		strpos = 0;
		}
	}
/* handle the final partial buffer, if any */
if (atpos > 0)
	{
	at[atpos] = NULL;
	xv_set (User_basewin->UserList_list, ATTR_LIST, at, NULL);
	}

#define DEFAULT_SELECTED_ROW  0
xv_set (User_basewin->UserList_list,
	PANEL_LIST_SELECT, DEFAULT_SELECTED_ROW, TRUE,
	PANEL_LABEL_FONT, MonoFontBold,
	XV_SHOW, TRUE,
	NULL);
set_frames_unbusy();
SelectedRowNum = DEFAULT_SELECTED_ROW;
}





void
helpopen(item, doc_name_and_page)
	Panel_item	item;
	char		*doc_name_and_page;
{
Xv_Notice	error_notice;
int		unique_id;
int		command_return_code;
int		notice_return_code;
int		charsused;
int		charsread;
char		command_string[MAXPATHLEN + 1];
char		wrapped_command_string[MAXPATHLEN + 129];
char		errmsg_string[MAXPATHLEN + 1];
char		errmsg_details[(4*MAXPATHLEN) +1];
char		errmsg_filename[MAXPATHLEN];
FILE		*errmsg_stream;
static int	help_env_initialized = 0;

#define COMMAND "helpopen"

#ifndef MAYBE_ENVBUG
/*
 * This code copied from dbmgr.  I haven't done any experiments
 * to see whether or not it's really needed here.  It's safe,
 * and it doesn't hurt anything.  
 *
 * For now set our environment every time even though this is
 * inefficient, since it appears our environment is getting
 * overwritten somehow.
 *
 * To test without this, compile with -DMAYBE_ENVBUG=0 on the
 * command line.  If it works okay, then this code can be deleted.  
 */
#define MAYBE_ENVBUG 1
#endif
#if (MAYBE_ENVBUG)
	{
#else
if (help_env_initialized == 0) {
#endif

	char	*adm_lpath = NULL;
	char	*lc_messages = NULL;
	Display	*dpy = NULL;
	char	*newdisplayvar = NULL;
	char	*newlangvar = NULL;
	char	*oldhelppathvar = NULL;
	char	*newhelppathvar = NULL;

	if (getenv("DISPLAY") == NULL) {
		/* If DISPLAY not sent in our environment, set it before forking */
		dpy = (Display *) xv_get (User_basewin->basewin, XV_DISPLAY);
		newdisplayvar = (char *)malloc(strlen(dpy->display_name) + 10);
		sprintf(newdisplayvar, "DISPLAY=%s", dpy->display_name);
		putenv(newdisplayvar);
	}

	if ((adm_lpath = getenv("ADM_LPATH")) == NULL ) {
		adm_lpath = "/usr/snadm/classes/locale";
	}

	if ((lc_messages = getenv("LC_MESSAGES")) == NULL ) {
		if ((lc_messages = getenv("LANG")) == NULL ) {
			lc_messages = "C";
		}
	}

	if ((oldhelppathvar = getenv("HELPPATH")) != NULL) {
		newhelppathvar = (char *)malloc(strlen(oldhelppathvar)
		    + strlen(adm_lpath) + strlen(lc_messages) + 20);
		sprintf(newhelppathvar, "HELPPATH=%s/%s/help:%s", 
		    adm_lpath, lc_messages, oldhelppathvar);
		putenv(newhelppathvar);
	} else {
		newhelppathvar = (char *)malloc(strlen(adm_lpath)
		    + strlen(lc_messages) + 20);
		sprintf(newhelppathvar, "HELPPATH=%s/%s/help", 
		    adm_lpath, lc_messages);
		putenv(newhelppathvar);
	}

	help_env_initialized = 1;
}

unique_id = getpid();
sprintf(errmsg_filename,
    "/tmp/database.hh.msgs.%d", unique_id);
sprintf(command_string, "%s \"%s\"",
    COMMAND, doc_name_and_page);
sprintf(wrapped_command_string, "(%s) >%s 2>&1",
    command_string, errmsg_filename);

set_frames_busy();
command_return_code = system(wrapped_command_string);
set_frames_unbusy();

if (command_return_code == 0) {
	sprintf(errmsg_string, NO_ERROR);
	sprintf(errmsg_details, NO_ERROR_DETAILS);
    } else if (command_return_code == -1) {
	sprintf(errmsg_string, SYSTEM_ERROR, COMMAND);
	sprintf(errmsg_details, SYSTEM_ERROR_REASON, 
	    command_string, strerror(errno));
    } else if (command_return_code == 127) {
	sprintf(errmsg_string, SYSTEM_ERROR, COMMAND);
	sprintf(errmsg_details, SYSTEM_ERROR_GENERIC);
    } else if ((command_return_code > 0) && (command_return_code < 256)) {
	sprintf(errmsg_string, COMMAND_SIGNAL, COMMAND);
	sprintf(errmsg_details, COMMAND_SIGNAL_REASON,
	    command_string, command_return_code);
    } else if (command_return_code >= 256) {
	sprintf(errmsg_string, COMMAND_ERROR,
	    COMMAND, (command_return_code >>8));
	sprintf(errmsg_details, COMMAND_ERROR_DETAILS, command_string);
	charsused = strlen(errmsg_details);
	sleep(2);	/* let command complete and close errmsg file */
	/* not sure above is right amount of time, or is needed at all */
	if ((errmsg_stream = fopen(errmsg_filename, "r")) != NULL) {
		charsread = fread((errmsg_details + charsused),
		    sizeof(*errmsg_details), 
		    ((sizeof(errmsg_details) - charsused) - 1),
		    errmsg_stream);
		charsused += charsread;
		errmsg_details[charsused] = '\0';
		fclose(errmsg_stream);
	} else {
		sprintf((errmsg_details + charsused), NO_ERROR_DETAILS);
	}
    } else {
	sprintf(errmsg_string, UNKNOWN_ERROR, COMMAND);
	sprintf(errmsg_details, UNKNOWN_ERROR_REASON,
	    command_string, command_return_code); 
    }

if (command_return_code == 0) {
	return;
    } else {
	error_notice = xv_create (User_basewin->basewin, NOTICE,
	    NOTICE_MESSAGE_STRINGS, 
		errmsg_string,
		ERRMSG_DETAIL_QUERY,
		NULL,
	    NOTICE_BUTTON,      ERRMSG_DETAIL_NO, 	0,	/* default */
	    NOTICE_BUTTON,	ERRMSG_DETAIL_YES,	1,
	    NOTICE_STATUS,	&notice_return_code,
	    XV_SHOW,		TRUE,
	    NULL);
	xv_destroy_safe (error_notice);
    }

if (notice_return_code == 1)  {
	error_notice = xv_create (User_basewin->basewin, NOTICE,
	    NOTICE_MESSAGE_STRINGS, 
		errmsg_details,
		NULL,
	    NOTICE_BUTTON_YES,	ACK_STRING,
	    XV_SHOW,               TRUE,
	    NULL);
	xv_destroy_safe (error_notice);
	}

return;
}





void
do_user_find()
{
char *	name_search_str;
char *	ID_search_str;
char *	comment_search_str;
int	found_it;
int	num_list_items;
int	rows_displayed;
int	scroll_offset;
int	name_len;
int	ID_len;
int	comment_len;
int	rowcount;
int	rownum;


/* Check the obvious. */
if (HowManyEntries == 0)
	return;

/* get the find specifications from the text field */
name_search_str = (char *) xv_get 
	(User_FindUser_popup->FindUserName_text, PANEL_VALUE);
ID_search_str = (char *) xv_get 
	(User_FindUser_popup->FindUserID_text, PANEL_VALUE);
comment_search_str = (char *) xv_get 
	(User_FindUser_popup->FindUserComment_text, PANEL_VALUE);


/* search the scrolling list for an entry that matches */

found_it = FALSE;
name_len    = strlen (name_search_str);
ID_len      = strlen (ID_search_str);
comment_len = strlen (comment_search_str);
for (	rowcount = 0, rownum = SelectedRowNum + 1;
	rowcount < HowManyEntries;  
	rowcount++, rownum++)
	{
	if (rownum >= HowManyEntries)
		rownum = 0;
	if (name_len && wildmatch (datap[rownum].uname, name_search_str))
		{
		found_it = TRUE;
		break;
		}
	if (ID_len && wildmatch (datap[rownum].uid, ID_search_str))
		{
		found_it = TRUE;
		break;
		}
	if (comment_len && 
			wildmatch (datap[rownum].ucomment, comment_search_str))
		{
		found_it = TRUE;
		break;
		}
	}
if (found_it)
	{
	xv_set (User_FindUser_popup->FindUser_popup, 
		FRAME_LEFT_FOOTER, "", NULL);
	/* Select the found row. */
	xv_set (User_basewin->UserList_list,
		PANEL_LIST_SELECT, rownum, TRUE,
		NULL);
	SelectedRowNum = rownum;
	/*
	 * Choose a scroll offset so that the selected item is toward the
	 * middle of the scrolling list. However, if all current entries
	 * can be displayed in the scrolling list, be sure that all of
	 * them ARE displayed.
	 */
	num_list_items = (int) xv_get (User_basewin->UserList_list, 
						PANEL_LIST_NROWS);
	rows_displayed = (int) xv_get (User_basewin->UserList_list, 
						PANEL_LIST_DISPLAY_ROWS);
	scroll_offset = rownum - (rows_displayed / 3);
	if (scroll_offset < 0 || num_list_items <= rows_displayed )
		scroll_offset = 0;
	xv_set ((Xv_opaque) xv_get 
			(User_basewin->UserList_list, PANEL_LIST_SCROLLBAR),
		SCROLLBAR_VIEW_START, scroll_offset,
		NULL);
	}
else
	{ 
	xv_set (User_FindUser_popup->FindUser_popup, 
		FRAME_LEFT_FOOTER, NO_MATCH, NULL);
	}

return;
}





int
check_password_entry()
{
char *		password1;
char *		password2;
Xv_Notice	error_notice;

/* if password is ok, return zero; if not, return 1 */

/* get the two strings */
password1 = (char *) xv_get (User_SetPassword_popup->password1_text, 
	PANEL_VALUE);
password2 = (char *) xv_get (User_SetPassword_popup->password2_text, 
	PANEL_VALUE);

if (!EQSTR (password1, password2))
	{
	CleartextPassword[0] = NULL;
	error_notice = xv_create (User_basewin->basewin, NOTICE,
		NOTICE_MESSAGE_STRINGS, 
			PASSWORDS_DONT_MATCH,
			NULL,
		NOTICE_BUTTON_YES,	ACK_STRING,
		XV_SHOW,		TRUE,
		NULL);
	xv_destroy_safe (error_notice);

	/* Clear the two entry fields. */
	xv_set (User_SetPassword_popup->password1_text, PANEL_VALUE, "", NULL);
	xv_set (User_SetPassword_popup->password2_text, PANEL_VALUE, "", NULL);
	UserEnteredPassword = FALSE;
	CleartextPassword[0] = NULL;
	return 1;
	}

UserEnteredPassword = TRUE;
stringcopy (CleartextPassword, password1, sizeof(CleartextPassword));

/* %%%%% do other password validity checks */

return 0;
}





/*
 * Wildcard matching routine by Karl Heuer.  Public Domain.
 *
 * Test whether string s is matched by pattern p.
 * Supports "?", "*", "[", each of which may be escaped with "\";
 * Character classes may use "!" for negation and "-" for range.
 * Not yet supported: internationalization; "\" inside brackets.
 */

#define YES	1
#define	NO	0

int
wildmatch(char *s, char *p)
{
    char c;

    while ((c = *p++) != '\0') {	/* While there's still string */
	if (c == '?') {
	    if (*s++ == '\0') return (NO);
					/* Else ok so far: loop again */

	} else if (c == '[') {		/* Start of choice */
	    int wantit = YES;
	    int seenit = NO;
	    if (*p == '!') {
		wantit = NO;
		++p;
	    }
	    c = *p++;
	    do {
		if (c == '\0') return (NO);
		if (*p == '-' && p[1] != '\0') {
		    if (*s >= c && *s <= p[1]) seenit = YES;
		    p += 2;
		} else {
		    if (c == *s) seenit = YES;
		}
	    } while ((c = *p++) != ']');
	    if (wantit != seenit) return (NO);
	    ++s;

	} else if (c == '*') {			/* Wildcard */
	    if (*p == '\0') return (YES); 	/* optimize common case */
	    do {
		if (wildmatch(s, p)) return (YES);
	    } while (*s++ != '\0');
	    return (NO);

	} else if (c == '\\') {
	    if (*p == '\0' || *p++ != *s++) return (NO);
	} else {
	    if (c != *s++) return (NO);
	}
    }
    return (*s == '\0');
}





void
do_delete()
{
int		err_code;
int		err_clean;
char		err_msg[USR_MAX_ERR_SIZE];
shortstr	delete_home;
shortstr	delete_mbox;
shortstr	root_update;
int		del_home_dir;
int		del_mailbox;
int		status;
int		num_entries_to_move;
int		bytes_to_move;
int		delete_row_num;


del_home_dir = (int) xv_get (User_DeleteUser_popup->DelUserDelHomeDir_setting, 
			PANEL_VALUE);
del_mailbox  = (int) xv_get (User_DeleteUser_popup->DelUserDelMailbox_setting, 
			PANEL_VALUE);
stringcopy (delete_home, (del_home_dir ? USR_VAL_YES : USR_VAL_NO),
	sizeof(delete_home));
stringcopy (delete_mbox, (del_mailbox  ? USR_VAL_YES : USR_VAL_NO),
	sizeof(delete_mbox));

if (USR_IS_ROOT(DeleteCusername, DeleteCuid))
	{
	Xv_opaque	caution_notice;
	int		notice_result;
	caution_notice = xv_create (User_basewin->basewin, NOTICE,
		NOTICE_MESSAGE_STRING, ROOT_DELETE_NOTICE_MSG,
		/* Put cancel button first so it is the default button. */
		NOTICE_BUTTON,
			ROOT_UPDATE_CANCEL_BUTTON,  ROOT_UPDATE_NOTICE_CANCEL,
		NOTICE_BUTTON,
			ROOT_UPDATE_CONFIRM_BUTTON, ROOT_UPDATE_NOTICE_CONFIRM,
		XV_SHOW, TRUE,
		NOTICE_STATUS, &notice_result,
		NULL);
	xv_destroy_safe (caution_notice);
	if (notice_result == ROOT_UPDATE_NOTICE_CANCEL)
		return;
	stringcopy (root_update, USR_VAL_YES, sizeof(root_update));
	}
else
	{
	stringcopy (root_update, USR_VAL_NO, sizeof(root_update));	
	}

/* do the actual delete */
xv_set (User_DeleteUser_popup->DeleteUser_popup,
	FRAME_LEFT_FOOTER, DELETING_MSG, NULL);
set_frames_busy();
status = usr_delete_user (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, 
		PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	DeleteCusername,
	DeleteCuid,
	delete_home,
	delete_mbox,
	root_update);
set_frames_unbusy();
xv_set (User_DeleteUser_popup->DeleteUser_popup,
	FRAME_LEFT_FOOTER, "", NULL);
if (status != ADM_SUCCESS)
	{
	display_method_errmsg (err_code, err_clean, err_msg);
	return;
	}

/* Find this entry in the list */
delete_row_num = 0;
while ( (delete_row_num < HowManyEntries) &&
	(strcmp(DeleteCusername, datap[delete_row_num].uname) != 0))
	delete_row_num++;
/*
 * The entry has to exist, since we have successfully called usr_delete_user
 * with this username/uic pair. This means the user hasn't done something
 * else in the mean time (like a modify) that changed the username or uid.
 * If we don't find the entry, there is a program bug somewhere. Just die.
 */
if ((delete_row_num >= HowManyEntries) || 
	(strcmp(DeleteCusername, datap[delete_row_num].uname) != 0))
	abort();

/* Remove the entry from the scrolling list. */
xv_set (User_basewin->UserList_list,
	PANEL_LIST_DELETE, delete_row_num,
	NULL);

/* Remove the entry from datap. */
num_entries_to_move = HowManyEntries - delete_row_num - 1;
bytes_to_move = num_entries_to_move * sizeof(datap[0]);

/* Note that we use "memmove" because the memory areas overlap! */
memmove(&(datap[delete_row_num]), &(datap[delete_row_num + 1]), bytes_to_move);

HowManyEntries -= 1;
alloc_data_space();

set_find_on_or_off();

/*
 * We can't really do much about which row is currently selected now since
 * the user may have been diddling the scrolling list before completing
 * the delete operation. All we can do is be sure that SelectedRowNum
 * and HowManyEntries make sense relative to one another, and that
 * SelectedRowNum really reflects the state of the visible selection.
 */

if (HowManyEntries == 0)
	SelectedRowNum = -1;
/*
 * Sometimes SelectedRowNum gets out of sync with the panel list item.
 * Force them back into sync.
 */
if (SelectedRowNum > (HowManyEntries - 1))
	SelectedRowNum = HowManyEntries - 1;
if (SelectedRowNum >= 0)
	xv_set (User_basewin->UserList_list,
		PANEL_LIST_SELECT, SelectedRowNum, TRUE, NULL);
return;
}





void
do_modify()
{
char *	username_p;
char *	uid_p;
char *	gid_p;
char *	groups_p;
char *	gcos_p;
char *	shell_p;
char *	min_p;
char *	max_p;
char *	inactive_p;
char *	expire_p;
char *	warn_p;
char *	home_path_p;
char *	home_server_p;
char *	mail_server_p;
char *	passwd_text_1_p;
char *	passwd_text_2_p;
char *	autohome_p;
char *	cred_p;
char *	sp_passwd_p;
char *	passwd_p;
char *	home_mode_p;
char *	root_update_p;
int	shell_set,	passwd_set,	autohome_set;
int	cred_set;
int	Oread_set,	Owrite_set,	Oexec_set;
int	Gread_set,	Gwrite_set,	Gexec_set;
int	Wread_set,	Wwrite_set,	Wexec_set;
int	permiss_numeric;
int	num_entries_to_move;
int	bytes_to_move;
int	status;
int	err_code;
int	err_clean;
int	modify_row_num;
char	err_msg[USR_MAX_ERR_SIZE];
shortstr	sp_passwd_str;
shortstr	passwd_str;
shortstr	home_mode_str;
shortstr	autohome_str;
shortstr	cred_str;
shortstr	root_update_str;
shortstr	expire_str;
medstr		scrolling_list_str;
medstr		home_path_str;
int		expire_day_set;
int		expire_month_set;
int		expire_year_set;
int		the_day;
int		the_month;
int		the_year;
int		home_dir_does_not_exist;


/*
 * Global variables ModifyCusername and ModifyCuid are implicit inputs
 * to this routine. They are set in routine set_modify_values when
 * the modify window is put up.
 */

/*
 * Make the pointers point to their strings. Some of these pointers may
 * later be set to NULL, to satisfy the interface to usr_add_user.
 */
sp_passwd_p   = sp_passwd_str;
passwd_p      = passwd_str;
autohome_p    = autohome_str;
cred_p        = cred_str;
home_mode_p   = home_mode_str;
expire_p      = expire_str;
root_update_p = root_update_str;

/* get values from items */
#define IP  User_ModifyUser_popup
username_p    = (char *)xv_get (IP->ModLoginName_text,		 PANEL_VALUE);
uid_p         = (char *)xv_get (IP->ModUserID_text,		 PANEL_VALUE);
gid_p         = (char *)xv_get (IP->ModPrimaryGroup_text,	 PANEL_VALUE);
groups_p      = (char *)xv_get (IP->ModSecondaryGroups_text,	 PANEL_VALUE);
gcos_p        = (char *)xv_get (IP->ModComments_text,		 PANEL_VALUE);
shell_set     = (int)   xv_get (IP->ModDefaultShell_setting,	 PANEL_VALUE);
shell_p       = (char *)xv_get (IP->ModDefaultShell_text,	 PANEL_VALUE);
passwd_set    = (int)   xv_get (IP->ModPassword_setting,	 PANEL_VALUE);
min_p         = (char *)xv_get (IP->ModMinChange_text,		 PANEL_VALUE);
max_p         = (char *)xv_get (IP->ModMaxChange_text,		 PANEL_VALUE);
inactive_p    = (char *)xv_get (IP->ModMaxInactive_text,	 PANEL_VALUE);

expire_day_set   = (int)xv_get (IP->ModExpireDateDay_setting,    PANEL_VALUE);
expire_month_set = (int)xv_get (IP->ModExpireDateMonth_setting,  PANEL_VALUE);
expire_year_set  = (int)xv_get (IP->ModExpireDateYear_setting,   PANEL_VALUE);
the_day   = day_choices[min2(expire_day_set, num_day_choices)];
the_month = expire_month_set;
the_day   = min2(the_day, day_limit[the_month]);
the_year  = year_choices[min2(expire_year_set, num_year_choices)];
format_the_date (the_day, the_month, the_year, expire_p);

warn_p        = (char *)xv_get (IP->ModWarning_text,		 PANEL_VALUE);
home_path_p   = (char *)xv_get (IP->ModHomeDirPath_text,	 PANEL_VALUE);
home_server_p = (char *)xv_get (IP->ModHomeDirServer_text,	 PANEL_VALUE);
autohome_set  = (int)   xv_get (IP->ModAutoHomeSetup_setting,	 PANEL_VALUE);
Oread_set     = (int)   xv_get (IP->ModPermisOwnerRead_setting,	 PANEL_VALUE);
Owrite_set    = (int)   xv_get (IP->ModPermisOwnerWrite_setting, PANEL_VALUE);
Oexec_set     = (int)   xv_get (IP->ModPermisOwnerExec_setting,	 PANEL_VALUE);
Gread_set     = (int)   xv_get (IP->ModPermisGroupRead_setting,	 PANEL_VALUE);
Gwrite_set    = (int)   xv_get (IP->ModPermisGroupWrite_setting, PANEL_VALUE);
Gexec_set     = (int)   xv_get (IP->ModPermisGroupExec_setting,	 PANEL_VALUE);
Wread_set     = (int)   xv_get (IP->ModPermisWorldRead_setting,	 PANEL_VALUE);
Wwrite_set    = (int)   xv_get (IP->ModPermisWorldWrite_setting, PANEL_VALUE);
Wexec_set     = (int)   xv_get (IP->ModPermisWorldExec_setting,	 PANEL_VALUE);
mail_server_p = (char *)xv_get (IP->ModMailServerPath_text,	 PANEL_VALUE);
cred_set      = (int)   xv_get (IP->ModCredTableSetup_setting,	 PANEL_VALUE);
#undef IP


/*
 * We need to determine whether the user has changed anything about
 * the password field. If so, we pass appropriate parameters to 
 * usr_modify_user. If not, we must pass null parameters to usr_modify_user
 * so that it does not attempt to change the password in any way.
 * UsersOrigPassSetting was set when the modify window was put up (or when
 * it was reset). UserEnteredPassword is set to TRUE iff the user enters
 * a good password in the password entry popup.
 */
if (passwd_set == UsersOrigPassSetting)
	{
	/*
	 * The setting item has not changed. If that setting is ...NORMAL...
	 * and the user entered a valid password in the password entry popup,
	 * then send the info to usr_modify_user. Otherwise, do nothing.
	 */
	if (passwd_set == PASSWD_IS_NORMAL_ENCRYPTED && UserEnteredPassword)
		{
		sp_passwd_p = NULL;
		stringcopy (passwd_str, CleartextPassword, sizeof(passwd_str));
		}
	else
		{
		sp_passwd_p = NULL;
		passwd_p = NULL;
		}
	}
else
	{
	/* The user definitely changed something. */
	switch (passwd_set) {
	    case PASSWD_IS_CLEARED_UNTIL_LOGIN:
		stringcopy (sp_passwd_str, USR_VAL_PASSWD_BLANK, 
							sizeof(sp_passwd_str));
		passwd_p = NULL;
		break;
	    case PASSWD_IS_ACCT_LOCKED:
		stringcopy (sp_passwd_str, USR_VAL_PASSWD_LOCKED, 
							sizeof(sp_passwd_str));
		passwd_p = NULL;
		break;
	    case PASSWD_IS_SETUID_ACCESS_ONLY:
		stringcopy (sp_passwd_str, USR_VAL_PASSWD_NONE, 
							sizeof(sp_passwd_str));
		passwd_p = NULL;
		break;
	    case PASSWD_IS_NORMAL_ENCRYPTED:
		if (UserEnteredPassword)
			{
			sp_passwd_p = NULL;
			stringcopy (passwd_str, CleartextPassword, 
							sizeof(passwd_str));
			}
		else
			{
			/*
			 * Well ... the user said to change the password, but
			 * didn't enter a valid one. Do nothing.
			 */
			sp_passwd_p = NULL;
			passwd_p = NULL;
			}
		break;
	    default:
		fprintf (stderr, 
		       "do_modify found impossible password_setting value %d\n",
			passwd_set);
		sp_passwd_p = NULL;
		passwd_p = NULL;
		break;
	    }
	}

permiss_numeric =
	Oread_set * 0400  +  Owrite_set * 0200  +  Oexec_set * 0100 +
	Gread_set * 0040  +  Gwrite_set * 0020  +  Gexec_set * 0010 +
	Wread_set * 0004  +  Wwrite_set * 0002  +  Wexec_set * 0001;

sprintf (home_mode_str, "%#o", permiss_numeric);

/*
 * This is subtle: We need to know whether a home directory already exists.
 * If it does, we can pass in new permissions/mode settings.
 * If it does not, we must pass a null pointer for the mode parameter,
 * else the method will complain.
 * The existence of the home directory is indicated when the call to
 * usr_view_user returns an empty string for the mode parameter.
 * The call to usr_view_user is done in routine set_modify_values.
 * In that routine, if the mode parameter is an empty string, we disable
 * all of the widgets having to do with mode/permissions. Now we can
 * test any of these widgets to see whether it is active or inactive,
 * and infer whether the home directory exists, and thus whether we should
 * pass a mode string or a null parameter.
 */
home_dir_does_not_exist = 
	(int) xv_get(User_ModifyUser_popup->ModPermissions_msg, PANEL_INACTIVE);
if (home_dir_does_not_exist)
	home_mode_p = NULL;


/* do validity checks */
/* %%%%%%%%%%% */

stringcopy (autohome_str,
	(autohome_set ? USR_VAL_YES : USR_VAL_NO), sizeof(autohome_str));
stringcopy (cred_str,
	(cred_set     ? USR_VAL_YES : USR_VAL_NO), sizeof(cred_str));
if (strlen(home_path_p) == 0)
	{
	stringcopy (home_path_str, USR_VAL_NONE, sizeof(home_path_str));
	home_path_p     = home_path_str;
	}


#if USE_TWO_SIZE_MODIFY_WINDOW
/*
 * If the user has not looked at the lower half of the modify window, 
 * then we should not change any of the values for these fields.
 * Indicate this by setting the pointers to NULL.
 */
if (!ModifyWinIsFull)
	{
	groups_p      = NULL;
	home_server_p = NULL;
	home_path_p   = NULL;
	home_mode_p   = NULL;
	autohome_p    = NULL;
	mail_server_p = NULL;
	cred_p        = NULL;
	}
#endif

if (USR_IS_ROOT(ModifyCusername, ModifyCuid) ||
    USR_IS_ROOT(username_p,  uid_p))
	{
	Xv_opaque	caution_notice;
	int		notice_result;
	caution_notice = xv_create (User_basewin->basewin, NOTICE,
		NOTICE_MESSAGE_STRING, ROOT_MODIFY_NOTICE_MSG,
		/* Put cancel button first so it is the default button. */
		NOTICE_BUTTON,
			ROOT_UPDATE_CANCEL_BUTTON,  ROOT_UPDATE_NOTICE_CANCEL,
		NOTICE_BUTTON,
			ROOT_UPDATE_CONFIRM_BUTTON, ROOT_UPDATE_NOTICE_CONFIRM,
		XV_SHOW, TRUE,
		NOTICE_STATUS, &notice_result,
		NULL);
	xv_destroy_safe (caution_notice);
	if (notice_result == ROOT_UPDATE_NOTICE_CANCEL)
		return;
	stringcopy (root_update_p, USR_VAL_YES, sizeof(root_update_str));
	}
else
	{
	stringcopy (root_update_p, USR_VAL_NO, sizeof(root_update_str));	
	}




#ifdef DEBUG
{
char		notice_string[1000];
Xv_Notice	temp_notice;

sprintf (notice_string, "Calling usr_modify_user with:\n"
	"username = >%s<, gcos = >%s<, sp_passwd = >%s<, passwd = >%s<\n"
	"uid = >%s<, gid = >%s<, groups = >%s<, shell = >%s<, min = >%s<\n"
	"max = >%s<, warn = >%s<, inactive = >%s<, expire = >%s<\n"
	"home_server = >%s<, home_path = >%s<, home_mode = >%s<\n"
	"autohome = >%s<, mail_server = >%s<, cred = >%s<, "
	"root_update = >%s<\n",
	FIX(username_p), FIX(gcos_p), FIX(sp_passwd_p), FIX(passwd_p),
	FIX(uid_p), FIX(gid_p), FIX(groups_p), FIX(shell_p), FIX(min_p),
	FIX(max_p), FIX(warn_p), FIX(inactive_p), FIX(expire_p), 
	FIX(home_server_p), FIX(home_path_p), FIX(home_mode_p),
	FIX(autohome_p), FIX(mail_server_p), FIX(cred_p), FIX(root_update_p));
temp_notice = xv_create (User_basewin->basewin, NOTICE,
	NOTICE_MESSAGE_STRING, notice_string,
	NOTICE_BUTTON_YES, "OK",
	XV_SHOW, TRUE,
	NULL);
xv_destroy_safe (temp_notice);
}
#endif

xv_set (User_ModifyUser_popup->ModifyUser_popup,
	FRAME_LEFT_FOOTER, MODIFYING_MSG, NULL);
set_frames_busy();
status = usr_modify_user (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, 
		PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	ModifyCusername,
	ModifyCuid,
	username_p,
	gcos_p,
	sp_passwd_p,
	passwd_p,
	uid_p,
	gid_p,
	groups_p,
	shell_p,
	min_p,
	max_p,
	warn_p,
	inactive_p,
	expire_p,
	home_server_p,
	home_path_p,
	home_mode_p,
	NULL,		/* skel path can only be set on ADD, not on MODIFY */
	autohome_p,
	mail_server_p,
	cred_p,
	root_update_p
	);
set_frames_unbusy();
xv_set (User_ModifyUser_popup->ModifyUser_popup,
	FRAME_LEFT_FOOTER, "", NULL);
if (status != ADM_SUCCESS)
	{
	/*
	 * Note that the user could have deleted the entry between the
	 * time that the modify window was put up and the time when the
	 * user pressed Apply in the modify window. If the user did this,
	 * we'll get here and show an appropriate error notice.
	 * Of course, the modify could fail for quite a few other
	 * reasons too.
	 */
	display_method_errmsg (err_code, err_clean, err_msg);
	xv_set (User_ModifyUser_popup->Mod_Apply_bottom_button,
		PANEL_NOTIFY_STATUS, XV_ERROR,
		NULL);
	xv_set (User_ModifyUser_popup->Mod_Apply_top_button,
		PANEL_NOTIFY_STATUS, XV_ERROR,
		NULL);
	return;
	}

/*
 * Reset password stuff now. If the user has the modify window pinned, then
 * the user could press the Apply button again, bypassing all the stuff that
 * usually happens when the modify window is put up.
 */
UserEnteredPassword = FALSE;
UsersOrigPassSetting = passwd_set;

/*
 * Find this entry in the scrolling list (actually in datap which is parallel.)
 * We are guaranteed to find it because we have just successfully called
 * usr_modify_user with this username/uid pair. So if the search fails,
 * we have a serious program bug. Just abort.
 */
modify_row_num = 0;
while ( (modify_row_num < HowManyEntries) &&
	(strcmp (ModifyCusername, datap[modify_row_num].uname) != 0))
    modify_row_num++;
if ( (modify_row_num >= HowManyEntries) ||
     (strcmp (ModifyCusername, datap[modify_row_num].uname) != 0))
    abort();

/* Format the scrolling list string. */
sprintf (scrolling_list_str, ROW_FORMAT_STR, 
	username_p,
	uid_p,
	gcos_p);

/* Replace the old entry in the scrolling list */
xv_set (User_basewin->UserList_list,
	PANEL_LIST_STRING, modify_row_num, scrolling_list_str,
	NULL);

/* Put the new data into datap. */
stringcopy (datap[modify_row_num].uname,    username_p, sizeof(datap[0].uname));
stringcopy (datap[modify_row_num].uid,      uid_p,      sizeof(datap[0].uid));
stringcopy (datap[modify_row_num].ucomment, gcos_p,  sizeof(datap[0].ucomment));

return;
}






void
do_add (int doing_copy)
{
char *	username_p;
char *	uid_p;
char *	gid_p;
char *	groups_p;
char *	gcos_p;
char *	shell_p;
char *	min_p;
char *	max_p;
char *	inactive_p;
char *	expire_p;
char *	home_create_p;
char *	warn_p;
char *	home_path_p;
char *	home_server_p;
char *	skel_path_p;
char *	mail_server_p;
char *	passwd_text_1_p;
char *	passwd_text_2_p;
char *	autohome_p;
char *	cred_p;
char *	sp_passwd_p;
char *	passwd_p;
char *	home_mode_p;
char *	root_update_p;
int	shell_set,	passwd_set;
int	createHD_set,	autohome_set;
int	cred_set;
int	Oread_set,	Owrite_set,	Oexec_set;
int	Gread_set,	Gwrite_set,	Gexec_set;
int	Wread_set,	Wwrite_set,	Wexec_set;
int	permiss_numeric;
int	num_entries_to_move;
int	bytes_to_move;
int	status;
int	err_code;
int	err_clean;
int	rownum;
char	err_msg[USR_MAX_ERR_SIZE];
shortstr	sp_passwd_str;
shortstr	passwd_str;
shortstr	home_mode_str;
shortstr	autohome_str;
shortstr	cred_str;
shortstr	expire_str;
shortstr	home_create_str;
shortstr	root_update_str;
medstr		scrolling_list_str;
medstr		home_path_str;
int		expire_day_set;
int		expire_month_set;
int		expire_year_set;
int		the_day;
int		the_month;
int		the_year;



/*
 * Make the pointers point to their strings. Some of these pointers may
 * later be set to NULL, to satisfy the interface to usr_add_user.
 */
sp_passwd_p   = sp_passwd_str;
passwd_p      = passwd_str;
autohome_p    = autohome_str;
cred_p        = cred_str;
home_mode_p   = home_mode_str;
expire_p      = expire_str;
home_create_p = home_create_str;
root_update_p = root_update_str;

/* get values from items */
#define IP  User_AddUser_popup
username_p    = (char *)xv_get (IP->AddLoginName_text,		PANEL_VALUE);
uid_p         = (char *)xv_get (IP->AddUserID_text,		PANEL_VALUE);
gid_p         = (char *)xv_get (IP->AddPrimaryGroup_text,	PANEL_VALUE);
groups_p      = (char *)xv_get (IP->AddSecondaryGroups_text,	PANEL_VALUE);
gcos_p        = (char *)xv_get (IP->AddComment_text,		PANEL_VALUE);
shell_set     = (int)   xv_get (IP->AddDefaultShell_setting,	PANEL_VALUE);
shell_p       = (char *)xv_get (IP->AddDefaultShell_text,	PANEL_VALUE);
passwd_set    = (int)   xv_get (IP->AddPassword_setting,	PANEL_VALUE);
min_p         = (char *)xv_get (IP->AddMinChange_text,		PANEL_VALUE);
max_p         = (char *)xv_get (IP->AddMaxChange_text,		PANEL_VALUE);
inactive_p    = (char *)xv_get (IP->AddMaxInactive_text,	PANEL_VALUE);

expire_day_set   = (int)xv_get (IP->AddExpireDateDay_setting,    PANEL_VALUE);
expire_month_set = (int)xv_get (IP->AddExpireDateMonth_setting,  PANEL_VALUE);
expire_year_set  = (int)xv_get (IP->AddExpireDateYear_setting,   PANEL_VALUE);
the_day   = day_choices[min2(expire_day_set, num_day_choices)];
the_month = expire_month_set;
the_day   = min2(the_day, day_limit[the_month]);
the_year  = year_choices[min2(expire_year_set, num_year_choices)];
format_the_date (the_day, the_month, the_year, expire_p);

warn_p        = (char *)xv_get (IP->AddWarning_text,		PANEL_VALUE);
createHD_set  = (int)   xv_get (IP->AddCreateHomeDir_setting,	PANEL_VALUE);
home_path_p   = (char *)xv_get (IP->AddHomeDirPath_text,	PANEL_VALUE);
home_server_p = (char *)xv_get (IP->AddHomeDirServer_text,	PANEL_VALUE);
skel_path_p   = (char *)xv_get (IP->AddHomeDirSkelPath_text,	PANEL_VALUE);
autohome_set  = (int)   xv_get (IP->AddAutoHomeSetup_setting,	PANEL_VALUE);
Oread_set     = (int)   xv_get (IP->AddPermisOwnerRead_setting,	PANEL_VALUE);
Owrite_set    = (int)   xv_get (IP->AddPermisOwnerWrite_setting, PANEL_VALUE);
Oexec_set     = (int)   xv_get (IP->AddPermisOwnerExec_setting,	PANEL_VALUE);
Gread_set     = (int)   xv_get (IP->AddPermisGroupRead_setting,	PANEL_VALUE);
Gwrite_set    = (int)   xv_get (IP->AddPermisGroupWrite_setting, PANEL_VALUE);
Gexec_set     = (int)   xv_get (IP->AddPermisGroupExec_setting,	PANEL_VALUE);
Wread_set     = (int)   xv_get (IP->AddPermisWorldRead_setting,	PANEL_VALUE);
Wwrite_set    = (int)   xv_get (IP->AddPermisWorldWrite_setting, PANEL_VALUE);
Wexec_set     = (int)   xv_get (IP->AddPermisWorldExec_setting,	PANEL_VALUE);
mail_server_p = (char *)xv_get (IP->AddMailServer_text,	PANEL_VALUE);
cred_set      = (int)   xv_get (IP->AddCredTableSetup_setting,	PANEL_VALUE);
#undef IP

switch (passwd_set) {
    case PASSWD_IS_CLEARED_UNTIL_LOGIN:
	stringcopy (sp_passwd_str, USR_VAL_PASSWD_BLANK, sizeof(sp_passwd_str));
	passwd_p = NULL;
	break;
    case PASSWD_IS_ACCT_LOCKED:
	stringcopy (sp_passwd_str, USR_VAL_PASSWD_LOCKED, 
							sizeof(sp_passwd_str));
	passwd_p = NULL;
	break;
    case PASSWD_IS_SETUID_ACCESS_ONLY:
	stringcopy (sp_passwd_str, USR_VAL_PASSWD_NONE, sizeof(sp_passwd_str));
	passwd_p = NULL;
	break;
    case PASSWD_IS_NORMAL_ENCRYPTED:
	sp_passwd_p = NULL;
	stringcopy (passwd_str, CleartextPassword, sizeof(passwd_str));
	break;
    default:
	fprintf (stderr, "do_add found impossible password_setting value %d\n",
			passwd_set);
	sp_passwd_p = NULL;
	passwd_p = NULL;
	break;
    }

permiss_numeric =
	Oread_set * 0400  +  Owrite_set * 0200  +  Oexec_set * 0100 +
	Gread_set * 0040  +  Gwrite_set * 0020  +  Gexec_set * 0010 +
	Wread_set * 0004  +  Wwrite_set * 0002  +  Wexec_set * 0001;

sprintf (home_mode_str, "%#o", permiss_numeric);

/* do validity checks */
/* %%%%%%%%%%% */

stringcopy (autohome_str,
	(autohome_set ? USR_VAL_YES : USR_VAL_NO), sizeof(autohome_str));
stringcopy (cred_str,
	(cred_set     ? USR_VAL_YES : USR_VAL_NO), sizeof(cred_str));

if (createHD_set == 0)
	{
	/* The check-box is NOT checked. */
	/* stringcopy (home_path_str, USR_VAL_NONE, sizeof(home_path_str)); */
	/* home_path_p     = home_path_str; */
	/* autohome_set    = 0; */
	/* home_server_p   = NULL; */
	permiss_numeric = 0;
	home_mode_p     = NULL;
	/* autohome_p      = NULL; */
	/* skel_path_p     = NULL; */
	stringcopy (home_create_str, USR_VAL_NO, sizeof(home_create_str));
	}
else
	{
	stringcopy (home_create_str, USR_VAL_YES, sizeof(home_create_str));
	}

#ifdef DEBUG
printf ("Calling usr_add_user with:\n"
	"username = >%s<, gcos = >%s<, sp_passwd = >%s<, passwd = >%s<\n"
	"uid = >%s<, gid = >%s<, groups = >%s<, shell = >%s<, min = >%s<\n"
	"max = >%s<, warn = >%s<, inactive = >%s<, expire = >%s<"
	", home_create = >%s<\n"
	"home_server = >%s<, home_path = >%s<, home_mode = >%s<\n"
	"skel_path = >%s<, autohome = >%s<, mail_server = >%s<, cred = >%s<"
	", root_update = >%s<",
	FIX(username_p), FIX(gcos_p), FIX(sp_passwd_p), FIX(passwd_p),
	FIX(uid_p), FIX(gid_p), FIX(groups_p), FIX(shell_p), FIX(min_p),
	FIX(max_p), FIX(warn_p), FIX(inactive_p), FIX(expire_p), 
	FIX(home_create_p),
	FIX(home_server_p), FIX(home_path_p), FIX(home_mode_p),
	FIX(skel_path_p), FIX(autohome_p), FIX(mail_server_p), FIX(cred_p),
	FIX(root_update_p));
#endif

if (USR_IS_ROOT(username_p, uid_p))
	{
	Xv_opaque	caution_notice;
	int		notice_result;
	caution_notice = xv_create (User_basewin->basewin, NOTICE,
		NOTICE_MESSAGE_STRING, ROOT_ADD_NOTICE_MSG,
		/* Put cancel button first so it is the default button. */
		NOTICE_BUTTON,
			ROOT_UPDATE_CANCEL_BUTTON,  ROOT_UPDATE_NOTICE_CANCEL,
		NOTICE_BUTTON,
			ROOT_UPDATE_CONFIRM_BUTTON, ROOT_UPDATE_NOTICE_CONFIRM,
		XV_SHOW, TRUE,
		NOTICE_STATUS, &notice_result,
		NULL);
	xv_destroy_safe (caution_notice);
	if (notice_result == ROOT_UPDATE_NOTICE_CANCEL)
		{
		/* Prevent window from disappearing, give user another chance.*/
		xv_set (User_AddUser_popup->Add_Add_button,
			PANEL_NOTIFY_STATUS, XV_ERROR,
			NULL);
		return;
		}
	stringcopy (root_update_str, USR_VAL_YES, sizeof(root_update_str));
	}
else
	{
	stringcopy (root_update_str, USR_VAL_NO, sizeof(root_update_str));	
	}



xv_set (User_AddUser_popup->AddUser_popup,
	FRAME_LEFT_FOOTER, ADDING_MSG, NULL);
set_frames_busy();
status = usr_add_user (
	&err_code,
	&err_clean,
	err_msg,
	nameserv_names[NamingService],
	(char *) xv_get 
		(User_NameService_popup->NISplusDomainName_text, 
		PANEL_VALUE),
	(char *) xv_get 
		(User_NameService_popup->EtcFileName_text, PANEL_VALUE),
	username_p,
	gcos_p,
	sp_passwd_p,
	passwd_p,
	uid_p,
	gid_p,
	groups_p,
	shell_p,
	min_p,
	max_p,
	warn_p,
	inactive_p,
	expire_p,
	home_create_p,
	home_server_p,
	home_path_p,
	home_mode_p,
	skel_path_p,
	autohome_p,
	mail_server_p,
	cred_p,
	root_update_p
	);
set_frames_unbusy();
xv_set (User_AddUser_popup->AddUser_popup,
	FRAME_LEFT_FOOTER, "", NULL);
if (status != ADM_SUCCESS)
	{
	display_method_errmsg (err_code, err_clean, err_msg);
	/* Prevent the window from disappearing, giving user another chance. */
	xv_set (User_AddUser_popup->Add_Add_button,
		PANEL_NOTIFY_STATUS, XV_ERROR,
		NULL);
	return;
	}

/* Format the scrolling list string. */
sprintf (scrolling_list_str, ROW_FORMAT_STR, 
	username_p,
	uid_p,
	gcos_p);

/* allocate more memory */
HowManyEntries += 1;
alloc_data_space();

set_find_on_or_off();

/* Find where it should go in datap. */
rownum = 0;
/*
 * Limit the while loop to (HowManyEntries - 1) because that's how many
 * entries are in the scrolling list and the data right now. Recall that
 * we already incremented HowManyEntries before calling alloc_data_space.
 */
while (rownum < (HowManyEntries - 1) && 
       strcmp (username_p, datap[rownum].uname) >= 0)
	rownum++;

/* Insert it into the scrolling list */
xv_set (User_basewin->UserList_list,
	PANEL_LIST_INSERT, rownum,
	PANEL_LIST_STRING, rownum, scrolling_list_str,
	PANEL_LIST_FONT,   rownum, MonoFont,
	PANEL_LIST_SELECT, rownum, TRUE,
	NULL);

SelectedRowNum = rownum;

/* Make a space in the datap array by sliding high entries out of the way. */
num_entries_to_move = HowManyEntries - rownum - 1;
bytes_to_move = num_entries_to_move * sizeof(datap[0]);

/* Note well that we use "memmove" because the memory areas overlap! */
memmove (&(datap[rownum+1]), &(datap[rownum]), bytes_to_move);

/* Put the new data in. */
stringcopy (datap[rownum].uname,    username_p, sizeof(datap[rownum].uname));
stringcopy (datap[rownum].uid,      uid_p,      sizeof(datap[rownum].uid));
stringcopy (datap[rownum].ucomment, gcos_p,     sizeof(datap[rownum].ucomment));

set_modify_active();

return;
}





typedef struct {
	char * trace;
	char * text;
	} split_errmsg;




split_errmsg
filter_errmsg (char * const original_message)
{
	char *		working_pointer;
	int		working_counter;
	int		msglen;
	char *		last_pointer;
	enum		{SEARCHFOR_WHITESPACE_OR_COLON,
			   SEARCHFOR_NON_WHITESPACE} forward_state;
	static char	emptystring[] = "";
	split_errmsg	result = {emptystring, emptystring};


	/* detect and handle degenerate call */
	if ((original_message == NULL) || (strlen(original_message) == 0))
		return(result);

	/* initialize */
	working_pointer = original_message;
	msglen = strlen(original_message);
	last_pointer = original_message + msglen;
	forward_state = SEARCHFOR_WHITESPACE_OR_COLON;

	/* clear trailing line feed if any */
	if (*last_pointer == '\n')
		*last_pointer == '\0';

	/* search forward to first whitespace (except following colon) */
	/* may search all the way to end of string if no whitespace found*/
	for (working_counter = 0; working_counter < msglen;
	    ++working_counter, ++working_pointer) {
		if (forward_state == SEARCHFOR_WHITESPACE_OR_COLON) {
			if (*working_pointer == ' ' ||
			    *working_pointer == '\t' ||
			    *working_pointer == '\n')
				break;
			if (*working_pointer == ':')
				forward_state = SEARCHFOR_NON_WHITESPACE;
		} else if (forward_state == SEARCHFOR_NON_WHITESPACE) {
			if (*working_pointer != ' ' &&
			    *working_pointer != '\t' &&
			    *working_pointer != '\n')
				forward_state = SEARCHFOR_WHITESPACE_OR_COLON;
		}
	}
	/* back up to previous colon */
	/* may back up clear to beginning of string if no colon encountered */
	if (working_counter < msglen)
		for (; working_counter >= 0; 
		    --working_counter, --working_pointer) {
			if (*working_pointer == ':')
				break;
		}
	/* if we have a trace part, frame it */
	if (working_counter > 0) {
		/* zip out the colon */
		*working_pointer = '\0';
		result.trace = original_message;
	}
	/* find beginning of real text */
	for (++working_pointer, ++working_counter ; working_counter < msglen;
	    ++working_counter, ++working_pointer) {
		if (*working_pointer != ' ' &&
		    *working_pointer != '\t' &&
		    *working_pointer != '\n')
			break;
	}
	/* allow for empty text part */
	if (working_counter < msglen)
		result.text = working_pointer;
	return(result);
}





void
display_method_errmsg (
	int	err_code,
	int	err_clean, 
	char * const errmsg)
{
	split_errmsg	after;
	Xv_Notice	error_notice;
	int		notice_return_code;
	medstr		codes_text;
	shortstr	err_clean_text;


	if (err_clean == ADM_FAILCLEAN)
	    stringcopy (err_clean_text, ERR_IS_CLEAN, sizeof(err_clean_text));
	else if (err_clean == ADM_FAILDIRTY)
	    stringcopy (err_clean_text, ERR_IS_DIRTY, sizeof(err_clean_text));
	else
	    stringcopy (err_clean_text, "???",        sizeof(err_clean_text));

	sprintf (codes_text, ERR_CODES_FORMAT, err_code, err_clean_text);

	after = filter_errmsg(errmsg);

	if ((after.trace == NULL) || (strlen(after.trace) == 0)) {
		error_notice = xv_create (User_basewin->basewin, NOTICE,
		    NOTICE_MESSAGE_STRINGS, 
			METHODFAIL_1,
			METHODFAIL_2,
			codes_text,
			after.text,
			NULL,
		    NOTICE_BUTTON_YES,     ACK_STRING,
		    XV_SHOW,               TRUE,
		    NULL);
		xv_destroy_safe (error_notice);
	} else if ((after.trace != NULL) && (strlen(after.trace) != 0)) {
		error_notice = xv_create (User_basewin->basewin, NOTICE,
		    NOTICE_MESSAGE_STRINGS, 
			METHODFAIL_1,
			METHODFAIL_2,
			codes_text,
			after.text,
			ERRMSG_DETAIL_QUERY,
			NULL,
		    NOTICE_BUTTON,      ERRMSG_DETAIL_NO, 	0, /* default */
		    NOTICE_BUTTON,	ERRMSG_DETAIL_YES,	1,
		    NOTICE_STATUS,	&notice_return_code,
		    XV_SHOW,		TRUE,
		    NULL);
		xv_destroy_safe (error_notice);
		if (notice_return_code == 1)  {
			error_notice = xv_create (User_basewin->basewin, 
					NOTICE,
			    NOTICE_MESSAGE_STRINGS, 
				METHODFAIL_1,
				METHODFAIL_2,
				codes_text,
				ERRMSG_TRACE_HEADER,
				after.trace,
				ERRMSG_TEXT_HEADER,
				after.text,
				NULL,
			    NOTICE_BUTTON_YES,	ACK_STRING,
			    XV_SHOW,		TRUE,
			    NULL);
			xv_destroy_safe (error_notice);
		}
	}
	return;
}






void
set_default_shell_text (
	int		which_shell,
	Xv_opaque	shell_text_item)
{
switch (which_shell) {
    case SHELL_IS_C:
	xv_set (shell_text_item,
		PANEL_VALUE, SHELL_C_PATH,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	break;
    case SHELL_IS_BOURNE:
	xv_set (shell_text_item,
		PANEL_VALUE, SHELL_BOURNE_PATH,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	break;
    case SHELL_IS_KORN:
	xv_set (shell_text_item,
		PANEL_VALUE, SHELL_KORN_PATH,
		PANEL_READ_ONLY, TRUE,
		PANEL_VALUE_UNDERLINED, FALSE,
		NULL);
	break;
    default:
	xv_set (shell_text_item,
		PANEL_VALUE, SHELL_OTHER_PATH,
		PANEL_READ_ONLY, FALSE,
		PANEL_VALUE_UNDERLINED, TRUE,
		NULL);
	break;
    }
}






void
set_modify_items_readonly (int set_readonly)
{
/*
 * The paramter to this routine is a boolean value, with value TRUE if
 * the text items should be set to readonly status, or value FALSE if the
 * text items should be set to read-write status. The setting of underlining,
 * the setting of active or inactive for non-text items, and the setting
 * of the window's header label are all inferred from the set_readonly
 * parameter value.
 */
int	readonly   =  set_readonly;
int	underline  = !set_readonly;
int	inactive   =  set_readonly;
int	showbutton = !set_readonly;

#ifdef DEBUG
printf ("readonly=%d, underline=%d, inactive=%d, showbutton=%d\n",
	readonly, underline, inactive, showbutton);
#endif

#define IP  User_ModifyUser_popup

xv_set (IP->ModLoginName_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModUserID_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModPrimaryGroup_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
 xv_set (IP->ModSecondaryGroups_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModComments_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModDefaultShell_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModMinChange_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModMaxChange_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModMaxInactive_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModWarning_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModHomeDirPath_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModHomeDirServer_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);
xv_set (IP->ModMailServerPath_text,
	PANEL_READ_ONLY, readonly,
	PANEL_VALUE_UNDERLINED, underline,
	NULL);

xv_set (IP->ModExpireDateDay_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModExpireDateMonth_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModExpireDateYear_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModDefaultShell_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPassword_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModAutoHomeSetup_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisOwnerRead_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisOwnerWrite_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisOwnerExec_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisGroupRead_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisGroupWrite_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisGroupExec_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisWorldRead_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisWorldWrite_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModPermisWorldExec_setting,
	PANEL_INACTIVE, inactive, NULL);
xv_set (IP->ModCredTableSetup_setting,
	PANEL_INACTIVE, inactive, NULL);


#if USE_TWO_SIZE_MODIFY_WINDOW
if (ModifyWinIsFull)
	{
	xv_set (IP->Mod_Apply_bottom_button,
		XV_SHOW, showbutton, NULL);
	xv_set (IP->Mod_Reset_bottom_button,
		XV_SHOW, showbutton, NULL);
	}
else
	{
	xv_set (IP->Mod_Apply_top_button,
		XV_SHOW, showbutton, NULL);
	xv_set (IP->Mod_Reset_top_button,
		XV_SHOW, showbutton, NULL);
	}
#else
xv_set (IP->Mod_Apply_bottom_button,
	XV_SHOW, showbutton, NULL);
xv_set (IP->Mod_Reset_bottom_button,
	XV_SHOW, showbutton, NULL);
#endif

if (set_readonly)
	xv_set (IP->ModifyUser_popup, 
		FRAME_LABEL, MODIFY_WINDOW_NIS_HEADER, NULL);
else
	xv_set (IP->ModifyUser_popup,
		FRAME_LABEL, OriginalModifyWinHeader, NULL);
}





void
format_the_date (
	int	day, 
	int	month, 
	int	year, 
	char *	result_p)
{
if (day == 0 || month == 0 || year == 0)
	stringcopy (result_p, USR_VAL_NONE, 10);
else
	sprintf (result_p, "%2.2d%2.2d%4.4d", day, month, year);

#ifdef DEBUG
printf ("format_the_date input day=%d, month=%d, year=%d, output=>%s<\n",
	day, month, year, result_p);
#endif
}





void
parse_formatted_date (
	char *		str,
	Xv_opaque	day_item,
	Xv_opaque	month_item,
	Xv_opaque	year_item)
{
int	day;
int	month;
int	year;
int	status;
int	day_choice;
int	month_choice;
int	year_choice;


/* Assume that something will go wrong and set "none" as the choice. */
day_choice   = 0;
month_choice = 0;
year_choice  = 0;

if (str == NULL || strlen(str) == 0 || EQSTR(str, USR_VAL_NONE))
	goto set_them;

status = sscanf (str, "%2d%2d%4d", &day, &month, &year);
/*
 * There are three conversions in the above scan. If any fail, 
 * return "none" as set above.
 */
if (status != 3)
	goto set_them;

for (day_choice = 1; 
     day_choice <= num_day_choices  &&  day != day_choices[day_choice];
     day_choice++)
     ;
if (day_choice > num_day_choices)
	day_choice = 0;

month_choice = month;

for (year_choice = 1;
     year_choice <= num_year_choices  &&  year != year_choices[year_choice];
     year_choice++)
     ;
if (year_choice > num_year_choices)
	year_choice = 0;


set_them:

xv_set (day_item,   PANEL_VALUE, day_choice,   NULL);
xv_set (month_item, PANEL_VALUE, month_choice, NULL);
xv_set (year_item,  PANEL_VALUE, year_choice,  NULL);

#ifdef DEBUG
printf ("parse_formatted_date input=>%s<, output day_choice=%d, "
	"month_choice=%d, year_choice=%d\n",
	FIX(str), day_choice, month_choice, year_choice);
#endif
}
