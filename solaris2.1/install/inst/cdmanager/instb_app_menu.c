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

/*
 * instb_app_menu.c - Crerate and handle application menu
 * and its submenus
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/cms.h>
#include <xview/openmenu.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xview/notify.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_info_file.h"
#include "instb_ui.h"
#include "instb_xview.h"
#include "instb_xview_extern.h"
#include "instb_extern.h"
#include "instb_strings.h"
#include "instb_errs.h"

Xv_opaque
instb_app_menu_create(ip, owner)
	instb_app_menu_objects	*ip;
	Xv_opaque	owner;
{
	extern void	app_prop_hdlr();
	extern Menu	text_submenu_hdlr();
	extern Menu	run_submenu_hdlr();
	extern Menu	inst_submenu_hdlr();
	
	instb_app_menus->app_opt_menu  = xv_create(owner, MENU_COMMAND_MENU, 0);
	instb_app_menus->prop_item = xv_create(NULL, MENUITEM,
			MENU_STRING, CNVSAPP_PROP,
			MENU_NOTIFY_PROC, app_prop_hdlr,
			MENU_INACTIVE, TRUE,
			0);
	instb_app_menus->text_item = xv_create(NULL, MENUITEM,
			MENU_STRING, TEXT_ITEM,
			MENU_GEN_PULLRIGHT, text_submenu_hdlr,
			MENU_INACTIVE, TRUE,
			0);
	instb_app_menus->run_item = xv_create(NULL, MENUITEM,
			MENU_STRING, RUN_ITEM,
			MENU_GEN_PULLRIGHT, run_submenu_hdlr,
			MENU_INACTIVE, TRUE,
			0);
	instb_app_menus->inst_item = xv_create(NULL, MENUITEM,
			MENU_STRING, INSTALL_ITEM,
			MENU_GEN_PULLRIGHT, inst_submenu_hdlr,
			MENU_INACTIVE, TRUE,
			0);
	xv_set(instb_app_menus->app_opt_menu,
		MENU_APPEND_ITEM, instb_app_menus->prop_item,
		MENU_APPEND_ITEM, instb_app_menus->text_item,
		MENU_APPEND_ITEM, instb_app_menus->run_item,
		MENU_APPEND_ITEM, instb_app_menus->inst_item,
		0);
	instb_app_menus->text_submenu = XV_NULL;
	instb_app_menus->run_submenu = XV_NULL;
	instb_app_menus->inst_submenu = XV_NULL;

	return (instb_app_menus->app_opt_menu);
}
void
instb_app_cnvs_menu_create()
{
	extern void	app_prop_hdlr();
	extern void	text_item_hdlr();
	extern void	run_item_hdlr();
	
	instb_app_menus->app_cnvs_menu = xv_create(NULL, MENU_COMMAND_MENU,
	    MENU_TITLE_ITEM, APP_MENU_TITLE,
	    0);
	xv_set(instb_app_menus->app_cnvs_menu,
		MENU_APPEND_ITEM, instb_app_menus->prop_item,
		MENU_APPEND_ITEM, instb_app_menus->text_item,
		MENU_APPEND_ITEM, instb_app_menus->run_item,
		MENU_APPEND_ITEM, instb_app_menus->inst_item,
		0);

	return;
}

/*
 * Create object `inst_submenu' 
 */
Menu
inst_submenu_hdlr(item, op)
	Menu_item	item;
	Menu_generate	op;
{
	extern void inst_submenu_notify();
	int		i;
	Menu_item	mi;
	
#ifdef DEBUG
		fprintf(Outfile, "SubMenu Handler in Install\n");
#endif DEBUG
	
	switch (op) {
	case MENU_DISPLAY:
#ifdef DEBUG
		fprintf(Outfile, "Menu Display in Install\n");
#endif DEBUG
		/*
		 * Check if menu has already been
		 * displayed for current application
		 * if so, no need to display again
		 */
		if (instb_app_menus->inst_submenu == XV_NULL) {
			instb_app_menus->inst_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMINSTALL; i++) {
				if (strlen(Curapp.instlist[i].menuname) != 0) {
					    mi = xv_create (NULL,
					    MENUITEM, MENU_STRING,
					    Curapp.instlist[i].menuname,
					    MENU_NOTIFY_PROC, inst_submenu_notify,
					    MENU_RELEASE,
				 	    0);
				xv_set(instb_app_menus->inst_submenu,
				    MENU_APPEND_ITEM,
				    mi, 0);
				}
			}
			xv_set(instb_app_menus->inst_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;

	case MENU_DISPLAY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "Menu Display Done in Install\n");
#endif DEBUG
/* If can't save the fact that the current menu
 * can be redisplayed, must destroy it here
 */
		break;

	case MENU_NOTIFY:
#ifdef DEBUG
		fprintf(Outfile, "Menu Notify in Install\n");
#endif DEBUG
		/*
		 * Check if menu has already been
		 * displayed for current application
		 * if so, no need to display again
		 */
		if (instb_app_menus->inst_submenu == XV_NULL) {
			instb_app_menus->inst_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMINSTALL; i++) {
				if (strlen(Curapp.instlist[i].menuname) != 0) {
					    mi = xv_create (NULL,
					    MENUITEM, MENU_STRING,
					    Curapp.instlist[i].menuname,
					    MENU_NOTIFY_PROC, inst_submenu_notify,
					    MENU_RELEASE,
				 	    0);
				xv_set(instb_app_menus->inst_submenu,
				    MENU_APPEND_ITEM,
				    mi, 0);
				}
			}
			xv_set(instb_app_menus->inst_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;

/*
 *
 * In this case, determine the installation script chosen
 * Create a Commandtool type window and execute this script in it.
 */

	case MENU_NOTIFY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "Menu Notify Done in Install\n");
#endif DEBUG
		break;
	}
	return(instb_app_menus->inst_submenu);
}

void
inst_submenu_notify(menu, menu_item)
Menu		menu;
Menu_item	menu_item;
{
	char i;
	char *menu_choice;
#ifdef DEBUG
	fprintf(Outfile, "Inst submenu notify called\n");
#endif DEBUG

	menu_choice = (char *) xv_get(menu_item, MENU_STRING);
	for(i = 0; i < NUMINSTALL; i++) {
		if (strlen(Curapp.instlist[i].menuname) == 0)
			continue;
		/*
		 * Have We found the item chosen
		 */
		if (strcmp(Curapp.instlist[i].menuname,
		    menu_choice) == 0) {
			if (Curapp.instlist[i].useshelltool == INSTB_NS)
				inst_noshelltool_app(i);
			else
				inst_app(i);
			break;
		}
	}
}

/*
 * Create object `run_submenu' 
 */
Menu
run_submenu_hdlr(item, op)
	Menu_item	item;
	Menu_generate	op;
{
	
	extern void run_submenu_notify();
	int		i;
	Menu_item	mi;

	switch (op) {
	case MENU_DISPLAY:
#ifdef DEBUG
		fprintf(Outfile, "MENU_DISPLAY\n");
#endif DEBUG
		/*
		 * Check if menu has already been
		 * displayed for current application
		 * if so, no need to display again
		 */
		if (instb_app_menus->run_submenu == XV_NULL) {
			instb_app_menus->run_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMRUN; i++) {
				if (strlen(Curapp.runlist[i].menuname) != 0) {
					mi = xv_create (NULL,
					   MENUITEM, MENU_STRING,
					   Curapp.runlist[i].menuname,
					   MENU_NOTIFY_PROC, run_submenu_notify,
					   MENU_RELEASE,
				 	   0);
				xv_set(instb_app_menus->run_submenu,
				    MENU_APPEND_ITEM,
				    mi, 0);
				}
			}
			xv_set(instb_app_menus->run_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;

	case MENU_DISPLAY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "MENU_DISPLAY_DONE\n");
#endif DEBUG
/* If can't save the fact that the current menu
 * can be redisplayed, must destroy it here
 */
		break;

	case MENU_NOTIFY:
#ifdef DEBUG
		fprintf(Outfile, "MENU_NOTIFY\n");
#endif DEBUG
		if (instb_app_menus->run_submenu == XV_NULL) {
			instb_app_menus->run_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMRUN; i++) {
				if (strlen(Curapp.runlist[i].menuname) != 0) {
					mi = xv_create (NULL,
					   MENUITEM, MENU_STRING,
					   Curapp.runlist[i].menuname,
					   MENU_NOTIFY_PROC, run_submenu_notify,
					   MENU_RELEASE,
				 	   0);
				xv_set(instb_app_menus->run_submenu,
				    MENU_APPEND_ITEM,
				    mi, 0);
				}
			}
			xv_set(instb_app_menus->run_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;

	case MENU_NOTIFY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "MENU_NOTIFY_DONE\n");
#endif DEBUG
		break;
	}
	return((Menu) instb_app_menus->run_submenu);
}
void
run_submenu_notify(menu, menu_item)
Menu	menu;
Menu_item	menu_item;
{
	extern void run_item_hdlr();
	char *menu_choice;
	char i;

	menu_choice = (char *) xv_get(menu_item, MENU_STRING);
	for(i = 0; i < NUMRUN; i++) {
		if (strlen(Curapp.runlist[i].menuname) == 0)
			continue;
		/*
		 * We've found the item chosen
		 */
		if (strcmp(Curapp.runlist[i].menuname,
		    menu_choice) == 0) {
			if(Curapp.runlist[i].rollingdemo == INSTB_RD)
				run_rollingdemo(i);
			else
				run_app(i);
			break;
		}
	}

}
/*
 * Create object `text_submenu' 
 */
Menu
text_submenu_hdlr(item, op)
	Menu	item;
	Menu_generate	op;
{
	extern void	text_submenu_notify();
	int i;
	Menu_item	mi;
	Menu_item	itemno;

	switch (op) {
	case MENU_DISPLAY:
#ifdef DEBUG
		fprintf(Outfile, "MENU_DISPLAY\n");
#endif DEBUG
		/*
		 * Check if menu has already been
		 * displayed for current application
		 * if so, no need to display again
		 */
		if (instb_app_menus->text_submenu == XV_NULL) {
			instb_app_menus->text_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMTEXT; i++) {
				if (strlen(Curapp.textlist[i].menuname) != 0) {
					    mi = (Menu_item) xv_create (NULL,
					    MENUITEM, MENU_STRING,
					    Curapp.textlist[i].menuname,
					    MENU_NOTIFY_PROC,
					    text_submenu_notify,
					    MENU_RELEASE,
				 	    0);
					xv_set(instb_app_menus->text_submenu,
					    MENU_APPEND_ITEM, mi, 0);
				}
			}
			xv_set(instb_app_menus->text_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;
			
	case MENU_DISPLAY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "MENU_DISPLAY_DONE\n");
#endif DEBUG
		break;

	case MENU_NOTIFY:
#ifdef DEBUG
		fprintf(Outfile, "MENU_NOTIFY\n");
#endif DEBUG
		if (instb_app_menus->text_submenu == XV_NULL) {
			instb_app_menus->text_submenu =
			    (Xv_opaque) xv_create(NULL, MENU, 0);

			for( i = 0; i < NUMTEXT; i++) {
				if (strlen(Curapp.textlist[i].menuname) != 0) {
					    mi = (Menu_item) xv_create (NULL,
					    MENUITEM, MENU_STRING,
					    Curapp.textlist[i].menuname,
					    MENU_NOTIFY_PROC,
					    text_submenu_notify,
					    MENU_RELEASE,
				 	    0);
					xv_set(instb_app_menus->text_submenu,
					    MENU_APPEND_ITEM, mi, 0);
				}
			}
			xv_set(instb_app_menus->text_submenu,
			    MENU_DEFAULT, 1, 0);
		}
		break;

	case MENU_NOTIFY_DONE:
#ifdef DEBUG
		fprintf(Outfile, "MENU_NOTIFY_DONE\n");
#endif DEBUG
		break;
	}
	return(instb_app_menus->text_submenu);
}
void
text_submenu_notify(menu, menu_item)
Menu		menu;
Menu_item	menu_item;
{
	short i;
	char *menu_choice;
#ifdef DEBUG
	fprintf(Outfile, "Text submenu notify\n");
#endif DEBUG
/*
 * In this case, determine the text item chosen,
 * display the text corresponding to that item as required.
 * If simple cat is required, create a popup window and cat text into the
 * window.
 * If postscript is required, ?
 */
	menu_choice = (char *) xv_get(menu_item, MENU_STRING);
	for(i = 0; i < NUMTEXT; i++) {
		if (strlen(Curapp.textlist[i].menuname) == 0)
			continue;
		/*
		 * We've found the item chosen
		 */
		if (strcmp(Curapp.textlist[i].menuname,
		    menu_choice) == 0) {
			if (Curapp.textlist[i].type == INSTB_PT)  {
					run_postview(i);
					break;
			}
			else if (Curapp.textlist[i].type == INSTB_AT) {
			/*
			 * If the item is ascii text, set the contents
			 * of the text window to the specified file, and
			 * set XV_SHOW for the window to TRUE
			 */
				if(check_read(Curapp.textlist[i].name)
				    != INSTB_OK) {
#ifdef DEBUG
					fprintf(Outfile,
					    "Can't read ascii file\n");
#endif DEBUG
					display_error(INSTB_FILE_ERROR);
					return;
				}
				if (i != Curapp.curtext) {
					xv_set(instb_text_pu->text_win,
					    TEXTSW_FILE,
					    Curapp.textlist[i].name, 0);
				}
				/* Reset to the first line in the file */
				xv_set(instb_text_pu->text_win,
				    TEXTSW_FIRST_LINE, 0, 0);
				xv_set(instb_text_pu->text_pu,
				    XV_SHOW, TRUE, 0);
				Curapp.curtext = i;
				break;
			}
		}
	}
}
/*
 * Script to execute postscript viewing
 */
run_postview(index)
char index;
{
	int kidpid;
	extern Notify_func notify_set_wait3_func();
	extern Notify_value  notify_default_wait3();
	char postviewpath[MAXPATHLEN];


	strcpy(postviewpath, POSTVIEW);
#ifdef DEBUG
	fprintf(Outfile, "Path to postview is %s\n", postviewpath);
	fprintf(Outfile, "name of file to display is %s\n",
	    Curapp.textlist[index].name);
#endif DEBUG
	if(check_read(Curapp.textlist[index].name) != INSTB_OK) {
#ifdef DEBUG
		fprintf(Outfile, "Can't read postscript file\n");
#endif DEBUG
		display_error(INSTB_FILE_ERROR);
		return;
	}
	
	display_footer(INSTB_POSTSCRIPT_DISPLAY);

	if ((kidpid = fork()) == 0) {
	/* Child process */
		if(execlp(postviewpath, POSTVIEW, Curapp.textlist[index].name,
		    (char *) 0) < 0) {
#ifdef DEBUG
			perror("Return from execl");
#endif DEBUG
			display_error(INSTB_NOPOSTSCRIPT);
			exit(0);
		}
	}
	else {
		notify_set_wait3_func(instb_base->base, notify_default_wait3,
		kidpid);
	}
}
run_rollingdemo(index)
char index;
{
	char rdpath[MAXPATHLEN];
	char argpath[MAXPATHLEN];
	int kidpid;
	extern Notify_func notify_set_wait3_func();
	extern Notify_value  notify_default_wait3();
	int i;
	int foundslash;
	char needpath;
	needpath = 1;


	if (Installtooldir != NULL) {
		strcpy(rdpath, Installtooldir);
		strncat(rdpath, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(rdpath) - 1);
		strncat(rdpath, SUN_ROLLINGDEMO_TOOL,
		    MAXPATHLEN - strlen(rdpath) - 1);
		if (check_exec(rdpath) == INSTB_OK) {
				needpath = 0;
		}
	}

	if (needpath == 1) {
		strcpy(rdpath, Cad);
		strncat(rdpath, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(rdpath) - 1);
		strncat(rdpath, BIN, MAXPATHLEN - strlen(rdpath) - 1);
		strncat(rdpath, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(rdpath) - 1);
		strncat(rdpath, SUN_ROLLINGDEMO_TOOL, MAXPATHLEN -
		    strlen(rdpath) - 1);
	}
#ifdef DEBUG
	fprintf(Outfile, "Path to rolling demo tool is %s\n", rdpath);
	fprintf(Outfile, "name of file to display is %s\n",
	    Curapp.runlist[index].name);
#endif DEBUG
	if (check_exec(rdpath) != INSTB_OK) {
		display_error(INSTB_BAD_RD_TOOL);
		return;
	}
	if(check_read(Curapp.runlist[index].name) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
	
	/* Get path to argument, so we can chdir there */
	foundslash = -1;
	for(i = 0; Curapp.runlist[index].name[i] != NULL; i++) {
		argpath[i] = Curapp.runlist[index].name[i];
		if (argpath[i] == INSTB_SLASH_CHAR)
			foundslash = i;
	}
	argpath[i] = NULL;
	if (foundslash >= 0) {
		argpath[foundslash] = NULL;
	}
#ifdef DEBUG
	fprintf(Outfile, "Path found to executable is %s\n", argpath);
#endif DEBUG

	display_footer(INSTB_DEMO_DISPLAY);
	if ((kidpid = fork()) == 0) {
	/* Child process */
		chdir(argpath);
		if(execl(rdpath, SUN_ROLLINGDEMO_TOOL,
		    Curapp.runlist[index].name, (char *) 0) < 0) {
#ifdef DEBUG
			perror ("Return from execl");
#endif DEBUG
			display_error(INSTB_BAD_RD_TOOL);
			exit(0);
		}
	}
	else {
		notify_set_wait3_func(instb_base->base, notify_default_wait3,
		kidpid);
	}
}
run_app(index)
int index;
{
	int kidpid;
	extern Notify_func notify_set_wait3_func();
	extern Notify_value  notify_default_wait3();
	char app_path[MAXPATHLEN];
	char needpath;
	char args[INSTB_MAXARGS][CHARS_PER_ARG + 1];
	char *argptr[INSTB_MAXARGS];
	int cindex;
	int i, j;
	char newname[CHARS_PER_ARG + 1];
	char argpath[MAXPATHLEN];
	int foundslash;


	cindex = 0;
	if (check_exec(Curapp.runlist[index].name) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
	for(i = 0, j = 0; j < CHARS_PER_ARG &&
	    Curapp.runlist[index].name[i] != NULL; i++) {
		if(Curapp.runlist[index].name[i] != INSTB_SLASH_CHAR) {
			newname[j] = Curapp.runlist[index].name[i];
			j++;
		}
		else {
			j = 0;
		}
	}
	newname[j] = NULL;
	strcpy(&(args[0][0]), newname);
	for (i = 1; i < INSTB_MAXARGS - 1; i++) {
		if ((cindex = getfield(&(args[i][0]),
		    Curapp.runlist[index].commandargs, cindex, INSTB_BLANK,
		    CHARS_PER_ARG)) < 0)
			break;
	}
	if (i == INSTB_MAXARGS - 1)
		args[i][0] = 0;
	for(i = 0; i < INSTB_MAXARGS - 1; i++) {
		if (strlen(&(args[i][0])) != 0)
			argptr[i] = &(args[i][0]);
		else {
			argptr[i] = NULL;
			break;
		}
	}
#ifdef DEBUG
	fprintf(Outfile, "run_app, app dirname is %s app name is %s, number of command args are %d\n", Curapp.runlist[index].name, &(args[0][0]), i);
	for(i = 0; argptr[i] != NULL; i++) {
		fprintf(Outfile, "argument %d is %s\n", i, argptr[i]);
	}
#endif DEBUG
	
	/* Get path to argument, so we can chdir there */
	foundslash = -1;
	for(i = 0; Curapp.runlist[index].name[i] != NULL; i++) {
		argpath[i] = Curapp.runlist[index].name[i];
		if (argpath[i] == INSTB_SLASH_CHAR)
			foundslash = i;
	}
	argpath[i] = NULL;
	if (foundslash >= 0) {
		argpath[foundslash] = NULL;
	}
#ifdef DEBUG
	fprintf(Outfile, "Path found to executable is %s\n", argpath);
#endif DEBUG

	display_footer(INSTB_APP_DISPLAY);
	if ((kidpid = fork()) == 0) {
	/* Child process */
		chdir(argpath);
		if (execv(Curapp.runlist[index].name, argptr) < 0) {
#ifdef DEBUG
			perror("Return from execv");
#endif DEBUG
			display_error(INSTB_FILE_ERROR);
			exit(0);
		}
	}
	else {
		notify_set_wait3_func(instb_base->base, notify_default_wait3,
		kidpid);
	}
}
inst_app(index)
int index;
{
	int kidpid;
	extern Notify_func notify_set_wait3_func();
	extern Notify_value  force_seq_inst();
	char inst_command[(4 * MAXPATHLEN) + 10];
	char shelltoolpath[MAXPATHLEN];
	char inst_icon_path[MAXPATHLEN];
	char needpath;
	char argpath[MAXPATHLEN];
	int i;
	int foundslash;
	int maxstrlen;

	if (Inst_pid != 0) {
		display_error(INSTB_SEQ_INST);
		return;
	}

	needpath = 1;
	maxstrlen = (4 * MAXPATHLEN) + 10 - 1;
#ifdef DEBUG
		fprintf(Outfile, "Inst App Called\n");
#endif DEBUG

	if (check_exec(Curapp.instlist[index].name) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
	/* Build installation command */
#ifdef TESTIT
	strcpy(inst_command, "/home/dobbs/jdk/octopus/CDmanager/testdir/bin/cdruninstall ");
#else
	strcpy(inst_command, Cad);
	strncat(inst_command, INSTB_SLASH_STRING,
	    MAXPATHLEN - strlen(inst_command) - 1);
	strncat(inst_command, CDRUNINSTALLPATH,
	    MAXPATHLEN - strlen(inst_command) - 1);
	if (check_exec(inst_command) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
	strncat(inst_command, INSTB_BLANK_STRING, maxstrlen -
	    strlen(inst_command));
#endif
	/*
	 * Should be no errors here, since each of the paths listed
	 * here must be less than 1K)
	 */
	strncat(inst_command, Curapp.instlist[index].name,
	    maxstrlen - strlen(inst_command));
	strncat(inst_command, INSTB_MP,
	    maxstrlen + 10 - strlen(inst_command));
	strncat(inst_command, Cad,
	    maxstrlen + 10 - strlen(inst_command));
	strncat(inst_command, INSTB_PROD,
	    maxstrlen + 10 - strlen(inst_command));
	strncat(inst_command, Apps[Curapp.index].dirname,
	    maxstrlen + 10 - strlen(inst_command));
	
	strcpy(shelltoolpath, INSTB_SHELLTOOL);
	if (check_exec(INSTB_SHELL) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
#ifdef DEBUG
	fprintf(Outfile, "Installation command = %s, shelltool = %s\n", inst_command, shelltoolpath);
#endif DEBUG


	if (Installtooldir != NULL) {
		strcpy(inst_icon_path, Installtooldir);
		strncat(inst_icon_path, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(inst_icon_path) - 1);
		strncat(inst_icon_path, SESSION_ICON,
		    MAXPATHLEN - strlen(inst_icon_path) - 1);
		if (check_read(inst_icon_path) == INSTB_OK) {
				needpath = 0;
		}
	}
	if(needpath == 1) {
		strcpy(inst_icon_path, Cad);
		strncat(inst_icon_path, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(inst_icon_path) - 1);
		strncat(inst_icon_path, INSTB_SESSION_ICON_PATH,
		    MAXPATHLEN - strlen(inst_icon_path) - 1);
	}
	/* Get path to argument, so we can chdir there */
	foundslash = -1;
	for(i = 0; Curapp.instlist[index].name[i] != NULL; i++) {
		argpath[i] = Curapp.instlist[index].name[i];
		if (argpath[i] == INSTB_SLASH_CHAR)
			foundslash = i;
	}
	argpath[i] = NULL;
	if (foundslash >= 0) {
		argpath[foundslash] = NULL;
	}
	display_footer(INSTB_INST_DISPLAY);

	if ((kidpid = fork()) == 0) {
	/* Child process */
		if (execlp(shelltoolpath, INSTB_SHELLTOOL,
		    ADD_ICON, inst_icon_path,
		    ADD_FRAME_LABEL, INSTALLATION_SESSION_TITLE,
		    ADD_ICON_LABEL, INSTALLATION_SESSION_ICON_LABEL,
		    INSTB_SHELL, INSTB_CMD, inst_command, 0) < 0) {
#ifdef DEBUG
			perror("Return from execl");
#endif DEBUG
			display_error(INSTB_SHELLTOOL_ERR);
			exit(0);
		}
	}
	else {
		Inst_pid = kidpid;
		notify_set_wait3_func(instb_base->base, force_seq_inst,
		kidpid);
	}
}
inst_noshelltool_app(index)
int index;
{
	int kidpid;
	extern Notify_func notify_set_wait3_func();
	extern Notify_value  notify_default_wait3();
	char inst_command[2 * MAXPATHLEN];
	char shelltoolpath[MAXPATHLEN];
	char inst_icon_path[MAXPATHLEN];
	char newname[CHARS_PER_ARG + 1];
	char needpath;
	char argpath[MAXPATHLEN];
	char arg_mp[4 + MAXPATHLEN];
	char arg_prod[4 + MAXPATHLEN];
	int i, j;
	int foundslash;

	needpath = 1;
#ifdef DEBUG
		fprintf(Outfile, "Inst App Called\n");
#endif DEBUG

	if (check_exec(Curapp.instlist[index].name) != INSTB_OK) {
		display_error(INSTB_FILE_ERROR);
		return;
	}
	/*
	 * Get name of installation file
	 */
	for(i = 0, j = 0; j < CHARS_PER_ARG &&
	    Curapp.instlist[index].name[i] != NULL; i++) {
		if(Curapp.instlist[index].name[i] != INSTB_SLASH_CHAR) {
			newname[j] = Curapp.instlist[index].name[i];
			j++;
		}
		else {
			j = 0;
		}
	}
	newname[j] = NULL;

	/* Get path component of installation file argument,
	 * so we can chdir there
	 */
	foundslash = -1;
	for(i = 0; Curapp.instlist[index].name[i] != NULL; i++) {
		argpath[i] = Curapp.instlist[index].name[i];
		if (argpath[i] == INSTB_SLASH_CHAR)
			foundslash = i;
	}
	argpath[i] = NULL;
	if (foundslash >= 0) {
		argpath[foundslash] = NULL;
	}
	strcpy(arg_mp, INSTB_MP);
	strcat(arg_mp, Cad);
	strcpy(arg_prod, INSTB_PROD);
	strcat(arg_prod, Apps[Curapp.index].dirname);
	display_footer(INSTB_INST_DISPLAY);

	if ((kidpid = fork()) == 0) {
	/* Child process */
		chdir(argpath);
		if (execl(Curapp.instlist[index].name, newname,
		    arg_mp, arg_prod, 0)
		    < 0) {
#ifdef DEBUG
			perror("Return from execl");
#endif DEBUG
			display_error(INSTB_FILE_ERROR);
			exit(0);
		}
	}
	else {
		notify_set_wait3_func(instb_base->base, notify_default_wait3,
		kidpid);
	}
}

/*
 * Destroys the submenu items for the current application
 */

destroy_curapp_menus()
{
	/*
	 * Eliminate all submenus from previous application
	 * Since the submenu items were set as MENU_RELEASE, there
	 * is no need to free them explicitely.
	 */
	if(instb_app_menus->text_submenu != NULL) {
		xv_destroy(instb_app_menus->text_submenu);
		instb_app_menus->text_submenu = XV_NULL;
	}
	if(instb_app_menus->run_submenu != NULL) {
		xv_destroy(instb_app_menus->run_submenu);
		instb_app_menus->run_submenu = XV_NULL;
	}
	if(instb_app_menus->inst_submenu != NULL) {
		xv_destroy(instb_app_menus->inst_submenu);
		instb_app_menus->inst_submenu = XV_NULL;
	}
}
Notify_value
force_seq_inst(nclient, pid, retwait, rusage)
Notify_client nclient;
int pid;
#ifdef SVR4
int	*retwait;
#else
union 	wait *retwait;
#endif
struct rusage *rusage;
{
	if(WIFSIGNALED(*retwait) || WIFEXITED(*retwait)) {
		/*
		 * Is this the pid we are looking for
		 */
		if (pid == Inst_pid) {
			Inst_pid = 0;
		}
		return(NOTIFY_DONE);
	}
	return(NOTIFY_IGNORED);
}
