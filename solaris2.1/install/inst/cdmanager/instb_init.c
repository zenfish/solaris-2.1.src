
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

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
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

void
main(argc, argv)
	int		argc;
	char		**argv;
{
	extern FILE *Outfile;
	FILE *fopen();
	extern char *getenv();
#ifndef SVR4
	extern char *getwd();
#endif
	char *cptr;
	int i;
	extern void app_repaint_hdlr();


	if (openwin_check(argc, argv) != INSTB_OK) {
		fprintf(stderr, INSTB_NO_OPENWINDOWS);
		exit(1);
	}
	Forcenotoc = 0;
	Inst_pid = 0;
	Init_done = 0;
	setbuf(stdout, 0);
	fprintf(stdout, "%s %s ", argv[0], INITIALIZE_START);
#ifdef DEBUG
	if ((Outfile = fopen(DEBUGFILE, "a")) == NULL) {
		perror("fopen of debug file");
		exit(1);
	}
	setbuf(Outfile, 0);
	fprintf(Outfile, "****************New Run**************\n");
#endif DEBUG
	/*
	 * Get the necessary environment variables, including the
	 * default application directory, if it is set
	 */
	cptr = getenv(INSTALLAPPDIR);

	Installtooldir = getenv(INSTALLDIR);
	/*
	 *
	 * Allocate and initialize the application and category arrays
	 */
	init_structs();

	/*
	 * Initialize XView.
	 */
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0);

	/*
	 * Parse the remaining argv parameters
	 * Determine the current application directory based on the
	 * argv parameters provided and the environment variables set
	 *
	 */
	i = 1;
	while (i < argc) {
		if (strncmp(FORCENOTOC, argv[i], strlen(FORCENOTOC)) == 0) {
			Forcenotoc = 1;
		}
		else if(strncmp(DIRECTORYARG, argv[i], strlen(DIRECTORYARG))
		    == 0) {
#ifdef SVR4
			if ((int)strlen(argv[i]) > (int)strlen(DIRECTORYARG)) {
#else
			if (strlen(argv[i]) > strlen(DIRECTORYARG)) {
#endif
				cptr = &(argv[i][strlen(DIRECTORYARG)]);
			}
			else {
				i++;
				if (i < argc)
					cptr = argv[i];
				else {
					usage();
					exit(1);
				}
			}
		}
		else  {
			usage();
			exit(1);
		}
		i++;
	}

	/*
	 * Initialize user interface components.
	 */

	instb_xview_setup();
	

#ifdef SVR4
	if(getcwd(Startdir, MAXPATHLEN) == NULL) {
#else
	if(getwd(Startdir) == 0) {
#endif
		perror("instb_init: cannot get working directory");
		exit(1);
	}
	if (cptr == NULL) {
		cptr = Startdir;
	}
	/* Handle situation where initial directory is invalid */
	if(change_cad(cptr) != INSTB_OK) {
		fprintf(stderr, INSTB_INIT_DIR_INVALID);
		fprintf(stderr, INSTB_NEWLINE_STRING);
		if (strcmp(cptr, Startdir) != 0) {
			if (change_cad(Startdir) != INSTB_OK) {
			    	fprintf(stderr, INSTB_CWD_INVALID);
				fprintf(stderr, INSTB_NEWLINE_STRING);
			    exit(1);
			}
		}
		else {
			fprintf(stderr, INSTB_CWD_INVALID);
			fprintf(stderr, INSTB_NEWLINE_STRING);
			exit(1);
		}
	}
		
				
	
#ifdef BIGDEBUG
	dump_cat_list();
	dump_app_list();
	fprintf(Outfile, "Repaint proc is %x\n", xv_get(instb_base->app_cnvs,
	    CANVAS_REPAINT_PROC));
#endif BIGDEBUG
	/*
	 * Display copyright
	 */
	display_footer(INSTB_COPYRIGHT);
	/*
	 * Turn control over to XView.
	 */

	Init_done = 1;
	fprintf(stdout, "%s\n", INITIALIZE_DONE);
	xv_main_loop(instb_base->base);
	exit(0);
}
init_structs()
{
	init_app_array();
	init_cat_array();
	init_curapp();
	init_disp_array();

	Uid = geteuid();
	Gid = getegid();

}

instb_xview_setup()
{
	
	int rc;
	/*
	 * Initialize user interface components.
	 */
	instb_base = &Instb_base;
	instb_curapp_pu = &Instb_curapp_pu;
	instb_genprop_pu = &Instb_genprop_pu;
	instb_text_pu = &Instb_text_pu;
	instb_cat_popup = &Instb_cat_popup;
	instb_app_menus = &Instb_app_menus;

	instb_base_objects_initialize(instb_base, NULL);
	instb_curapp_pu_objects_initialize(instb_curapp_pu, instb_base->base);
	instb_genprop_pu_objects_initialize(instb_genprop_pu, instb_base->base);
	instb_cat_popup_objects_initialize(instb_cat_popup, instb_base->base);
	instb_text_pu_objects_initialize(instb_text_pu, instb_base->base);
#ifdef DEBUG
	fprintf(Outfile, "Exiting Xview initialization\n");
#endif DEBUG

}

/*
 * Initialize an instance of object `base'.
 */
void
instb_base_objects_initialize(ip, owner)
	instb_base_objects	*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_objects_initialize\n");
#endif DEBUG
	instb_base_create(ip, owner);
	instb_base_mncntrl_create(ip, ip->base);
	instb_base_app_opt_bt_create(ip, ip->mncntrl);
	instb_base_prop_bt_create(ip, ip->mncntrl);
	instb_base_cat_bt_create(ip, ip->mncntrl);
	instb_base_drctry_bt_create(ip, ip->mncntrl);
	instb_base_drctry_text_create(ip, ip->mncntrl);
	instb_base_curcat_msg_create(ip, ip->mncntrl);
	instb_base_app_msg_create(ip, ip->mncntrl);
	instb_base_curdrctry_msg_create(ip, ip->mncntrl);
	instb_base_app_cnvs_create(ip, ip->base);


	return;
}

/*
 * Create object `base' in the specified instance.
 */
void
instb_base_create(ip, owner)
	instb_base_objects	*ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_create\n");
#endif DEBUG
	ip->base = xv_create(owner, FRAME,
		XV_WIDTH, 690,
		XV_HEIGHT, 560,
		XV_LABEL, TOOL_TITLE,
		FRAME_CLOSED, FALSE,
		FRAME_SHOW_FOOTER, TRUE,
		FRAME_SHOW_RESIZE_CORNER, TRUE,
		0);
	/*
	 * Determine color capabilities early on
	 */
	Instb_color = ((int) xv_get(ip->base, WIN_DEPTH) > 1) ? 1 : 0;

	return;
}
