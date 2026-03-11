/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _USERS_GLOBALS_H
#define _USERS_GLOBALS_H

#pragma	ident	"@(#)user_globals.h	1.3	92/06/22 SMI"

#ifdef  __cplusplus
extern "C" {
#endif


/*
 * Change this definition to "1" if the grow/shrink feature of the
 * modify window is to be used. This definition affects code in
 * modules user_globals.h, user_stubs.c, user_util.c
 */
#define USE_TWO_SIZE_MODIFY_WINDOW  0


typedef char numstr     [8];
typedef char shortstr  [14];
typedef char labelstr  [80];
typedef char medstr   [258];
typedef char longstr [1026];

typedef struct {
	shortstr	uname;
	numstr		uid;
	longstr		ucomment;
	} basic_data;

typedef struct {
	shortstr	uname;
	numstr		uid;
	longstr		ucomment;
	medstr		uprimgrp;
	longstr		usecgrps;
	shortstr	udefshellname;
	medstr		udefshellpath;
	shortstr	upassword;
	numstr		uminchange;
	numstr		umaxchange;
	numstr		umaxinactive;
	shortstr	uexpire;
	numstr		uwarning;
	int		ucreatehomedir;
	medstr		uhomepath;
	medstr		uhomeserver;
	medstr		uskelpath;
	int		usetupautohome;
	int		uhomepermis;
	medstr		umailserver;
	int		usetupcredtable;
	} full_data;



extern	user_basewin_objects		*User_basewin;
extern	user_NameService_popup_objects	*User_NameService_popup;
extern	user_FindUser_popup_objects	*User_FindUser_popup;
extern	user_ModifyUser_popup_objects	*User_ModifyUser_popup;
extern	user_AddUser_popup_objects	*User_AddUser_popup;
extern	user_SetPassword_popup_objects	*User_SetPassword_popup;
extern	user_DeleteUser_popup_objects	*User_DeleteUser_popup;


extern	int	FirstLoad;
extern	int	BaseOrigWinHeight;
extern	int	BaseOrigWinWidth;
extern	int	ModOrigWinHeight;
extern	int	ModOrigWinWidth;
extern	int	BaseOrigListHeight;
extern	int	BaseOrigListWidth;
extern	int	BaseOrigListX;
extern	int	BaseOrigListY;
extern	int	BaseHeightK;
extern	int	BaseWidthK;
extern	int	BaseRowHeight;
extern	int	BaseMinWidth;
extern	int	BaseMinHeight;
extern	int	DefaultFontSize;
extern	int	MonoCharWidth;
extern	int	NamingService;
extern	int	HowManyEntries;
extern	int	DispColumnsAvail;
extern	int	SelectedRowNum;
extern	int	ShowWhat;
#if USE_TWO_SIZE_MODIFY_WINDOW
extern	int	ModifyWinIsFull;
#endif
extern	int	UserEnteredPassword;
extern	int	UsersOrigPassSetting;
extern	char	DefDomain[SYS_NMLN];
extern	char	DefHost[SYS_NMLN];
extern	Menu	EditMenuObj;
extern	Xv_Font	DefaultFont;
extern	Xv_Font	MonoFont;
extern	Xv_Font	MonoFontBold;
extern	longstr		DomainHostName;
extern	labelstr	OriginalMenuModifyString;
extern	labelstr	OriginalModifyWinHeader;
extern	labelstr	nameserv_names[3];
extern	shortstr	CleartextPassword;
extern	shortstr	DeleteCusername;
extern	shortstr	ModifyCusername;
extern	numstr		DeleteCuid;
extern	numstr		ModifyCuid;
extern	basic_data *	datap;
extern	Menu_item	AddMenuItem;
extern	Menu_item	ModifyMenuItem;
extern	Menu_item	CopyMenuItem;
extern	Menu_item	DeleteMenuItem;
extern	Menu_item	RefreshMenuItem;


extern	Attr_attribute	INSTANCE;
extern	Attr_attribute	ADD_IS_COPY;



/*
 * The following definitions must correspond with the menu layout 
 * described in DevGuide.
 */
/* In pinable menu, pin is ...  1  */
#define ADD_MENU_ITEM_NUM	2
#define MODIFY_MENU_ITEM_NUM	3
#define COPY_MENU_ITEM_NUM	4
#define DELETE_MENU_ITEM_NUM	5
/* the gap is ...		6  */
#define REFRESH_MENU_ITEM_NUM	7


/*
 * The following definitions must correspond with the setting item
 * definition in DevGuide.
 */
#define NS_NISPLUS  0
#define NS_NIS      1
#define NS_ETC      2

/*
 * The following definitions must correspond with the Show setting item
 * values defined in DevGuide.
 */
#define SHOW_ALL   0
#define SHOW_SOME  1
#define SHOW_NONE  2


/*
 * The following definitions must correspond with the password item
 * settings item values defined in DevGuide.
 */
#define PASSWD_IS_CLEARED_UNTIL_LOGIN  0
#define PASSWD_IS_ACCT_LOCKED          1
#define PASSWD_IS_SETUID_ACCESS_ONLY   2
#define PASSWD_IS_NORMAL_ENCRYPTED     3


/*
 * The following definitions must correspond with the shell setting 
 * item values defined in DevGuide.
 */
#define SHELL_IS_C       0
#define SHELL_IS_BOURNE  1
#define SHELL_IS_KORN    2
#define SHELL_IS_OTHER   3
#define SHELL_C_PATH       "/bin/csh"
#define SHELL_BOURNE_PATH  "/bin/sh"
#define SHELL_KORN_PATH    "/bin/ksh"
#define SHELL_OTHER_PATH   "/bin/"

#define DEFAULT_HOME_DIRECTORY_MODE	0755


#ifdef  __cplusplus
}
#endif

#endif	/* !_USERS_GLOBALS_H */
