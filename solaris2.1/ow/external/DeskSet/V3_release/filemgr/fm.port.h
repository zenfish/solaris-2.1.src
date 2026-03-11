/*
 *  @(#)fm.port.h	4.1 8/13/91
 *
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

/* Keep lint quiet */
extern time_t time();
extern char *sprintf();
extern char *getwd();
extern char *strcpy();
extern char *strncpy();
extern char *strcat();
extern char *strchr();
extern char *strrchr();
extern char *strtok();
extern char *sys_errlist[];
extern int errno;
extern char *getenv(); 
extern char *malloc(), *fm_malloc();

#ifndef  LINT_CAST
#ifdef   lint
#define  LINT_CAST(arg)         (arg ? 0 : 0)
#else
#define  LINT_CAST(arg)         (arg)
#endif /*lint*/
#endif /*LINT_CAST*/

#ifdef OS3
#define mpr_static_static	mpr_static
#define dirent			direct
#endif

#define Window			Xv_Window
#define Cursor			Xv_Cursor
#define pf_textwidth		xv_pf_textwidth
#define MY_MENU(M)		PANEL_BUTTON, PANEL_ITEM_MENU, M
#define MY_BUTTON_IMAGE(P,S)	PANEL_LABEL_STRING, S
#define SCROLL_VIEW_START	SCROLLBAR_VIEW_START
#define SCROLL_PIXELS_PER_UNIT	SCROLLBAR_PIXELS_PER_UNIT
#define SCROLL_RECT		SCROLLBAR_RECT
#define SCROLL_REQUEST		SCROLLBAR_REQUEST
#define STANDALONE		0
#define CHOICE_OFFSET		0
#define CHECK_OFFSET		5
#define MENU_TITLE		MENU_TITLE_ITEM
#define FRAME_SHOW		WIN_SHOW
#ifndef FRAME_LABEL
# define FRAME_LABEL		XV_LABEL
#endif
#ifndef PANEL_SHOW_ITEM
# define PANEL_SHOW_ITEM	XV_SHOW
#endif
#ifndef WIN_SHOW
# define WIN_SHOW		XV_SHOW
#endif
