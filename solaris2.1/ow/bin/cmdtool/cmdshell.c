#pragma ident "@(#)cmdshell.c	1.3 92/06/08	SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * cmdshell - run a process in a terminal emulator window
 */

#include <stdio.h>
#include <stdlib.h>

#ifndef SVR4
#include <strings.h>
#else
#include <string.h>
#endif	/* SVR4 */

#include <sys/types.h>
#include <xview/attr.h>
#include <xview/defaults.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview/tty2.h>
#include <xview/textsw2.h>

#define	TEXTDOMAIN	"cmdtool"
#define	MSG(msg)	dgettext(TEXTDOMAIN, msg)

extern char    *getenv();
extern char    *dgettext();

static unsigned short cmd_image[258] = {
#include <images/cmdtool.icon>
};

static unsigned short cmd_mask_image[258] = {
#include <images/cmdtool_mask.icon>
};

static unsigned short console_image[258] = {
#include <images/console.icon>
};

static unsigned short console_mask_image[258] = {
#include <images/console_mask.icon>
};


print_usage(toolname)
    char           *toolname;
{
    char           *mode_spec = MSG("-P frequency");

    (void) fprintf(stderr,
	    MSG("syntax: %s [-C] [-I initial_cmd] [%s] [program [args]]\n"),
		   toolname, mode_spec);
    (void) fprintf(stderr,
	    MSG("-C	redirect console output to this instance of %s\n"),
		   toolname);
    (void) fprintf(stderr,
	MSG("-I	'initial_cmd' is first command 'program' executes\n"));
    (void) fprintf(stderr,
    MSG("-L	run the .login file when starting the shell subprocess\n"));
    (void) fprintf(stderr,
		   MSG("\
-P	checkpoint frequency for this %s, where 'frequency' is number\n\
	of edits between checkpoints; a value of 0 means no checkpointing.\n"),
		   toolname);
}

main(argc, argv)
    int             argc;
    char          **argv;
{
    Frame           base_frame;
    Tty             ttysw;
    Icon            tool_icon;
    char           *tool_name = argv[0];
    char           *cmd_label;
    char           *console_label;
    char            frame_label[150];
    char            icon_label[30];
    char           *tmp_label1, *tmp_label2;
    int             become_console = 0;
    int             run_login = 0;
    char           *bold_name = 0;
    char           *sh_argv[2];
    char           *init_cmd = 0;
    int             len;
    char           *filename = (char *) strrchr(argv[0], '/');
    int             checkpoint = 0;
    int             edit_log_wraps_at = TEXTSW_INFINITY;
    char           *cmdline[100];
    int             cmdline_count = 0;
    char            cmdline2[50];
    Server_image    cmd_pixmap, cmd_mask_pixmap;


#ifdef GPROF
    if (argc > 1 && strcmp(argv[argc - 1], "-gprof") == 0) {
	moncontrol(1);
	/* Pull the -gprof out of argc/v */
	argc--;
	argv[argc] = (char *) 0;
    } else {
	moncontrol(0);
    }
#endif

    /* This is required to initialize correctly */
    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv,
	    XV_USE_LOCALE, TRUE,
	    0);

    cmd_label = MSG("cmdshell");
    console_label = MSG(" (CONSOLE) - ");

    if (filename)
	filename++;
    else
	filename = argv[0];

    /*
     * Send the icon attr before argc, argv to give commandline argument a
     * chance to override. A waste of space & time if commandline argument is
     * present.
     */
    icon_label[0] = 0177;	/* del, highly unlikely as cmd arg */
    icon_label[1] = '\0';

    cmd_pixmap = (Server_image) xv_create(NULL, SERVER_IMAGE,
					  XV_WIDTH, 64,
					  XV_HEIGHT, 64,
					  SERVER_IMAGE_BITS,
					  become_console ? console_image :
					  cmd_image,
					  NULL);

    cmd_mask_pixmap = (Server_image) xv_create(NULL, SERVER_IMAGE,
					       XV_WIDTH, 64,
					       XV_HEIGHT, 64,
					       SERVER_IMAGE_BITS,
				       become_console ? console_mask_image :
					       cmd_mask_image,
					       NULL);

    tool_icon = (Icon) xv_create(NULL, ICON,
				 WIN_RETAINED, TRUE,
				 ICON_IMAGE, cmd_pixmap,
				 ICON_MASK_IMAGE, cmd_mask_pixmap,
				 ICON_LABEL, icon_label,
				 ICON_TRANSPARENT, TRUE,
				 NULL);

    base_frame = xv_create((Xv_window) NULL, FRAME,
			   FRAME_ICON, tool_icon,
			HELP_STRING_FILENAME, "manpage_synopsis_help_index",
			   0);

    if (base_frame == NULL) {
	fprintf(stderr, MSG("Cannot create base frame.  Process aborted.\n"));
	exit(1);
    }

    /* Get ttysw related args */
    sh_argv[0] = NULL;
    sh_argv[1] = NULL;
    argv++;
    argc--;
    checkpoint =
	defaults_get_integer_check("cmdtool.checkpointFrequency",
		   "Term.CheckpointFrequency", 0, 0, (int) TEXTSW_INFINITY);
    edit_log_wraps_at =
	defaults_get_integer_check("cmdtool.maxLogFileSize",
				   "Term.MaxLogFileSize",
			   (int) TEXTSW_INFINITY, 0, (int) TEXTSW_INFINITY);
    while (argc > 0 && **argv == '-') {
	switch (argv[0][1]) {
	  case 'C':
	    become_console = 1;
	    cmdline[cmdline_count++] = "-C";
	    break;
	  case 'h':
	  case '-':
	  case 'H':
	  case '?':
	    print_usage(tool_name);
	    (void) xv_usage(tool_name);
	    exit(1);
	  case 'B':
	    if (argc > 1) {
		argv++;
		argc--;
		bold_name = *argv;
		cmdline[cmdline_count++] = "-B";
		cmdline[cmdline_count++] = bold_name;
	    }
	    break;
	  case 'I':
	    if (argc > 1) {
		argv++;
		argc--;
		init_cmd = *argv;
	    }
	    break;
	  case 'P':
	    checkpoint = atoi(argv[1]);
	    cmdline[cmdline_count++] = "-P";
	    cmdline[cmdline_count++] = argv[1];
	    argc--, argv++;
	    break;
	  case 'M':
	    edit_log_wraps_at = atoi(argv[1]);
	    cmdline[cmdline_count++] = "-M";
	    cmdline[cmdline_count++] = argv[1];
	    argc--, argv++;
	    break;
	  case 'L':		/* jcb 5/10/90 runs .login on startup */
	    run_login++;
	    cmdline[cmdline_count++] = "-L";
	    break;
	  default:
	    ;
	}
	argv++;
	argc--;
    }

    if ((cmdline_count > 0) || init_cmd) {
	if (init_cmd) {
	    cmdline[cmdline_count++] = "-I";
	    cmdline[cmdline_count++] = init_cmd;
	}
	xv_set(base_frame, FRAME_WM_COMMAND_ARGC_ARGV,
	       cmdline_count, cmdline, NULL);
    }
    if (argc == 0) {
	argv = sh_argv;
	if ((argv[0] = getenv("SHELL")) == NULL)
	    argv[0] = "/bin/sh";
    }
    /* if the user wants to run .login format shell, prefix '-' to name */
    if (run_login && argv != NULL) {	/* jcb 5/10/90 */
	strcpy(cmdline2, "-");
	strcat(cmdline2, argv[0]);
	argv[0] = cmdline2;
    }
    /* If FRAME_LABEL wasn't set by cmdline argument, set it */
    if ((tmp_label1 = (char *) xv_get(base_frame, FRAME_LABEL)) == NULL) {
	(void) strncpy(frame_label,
		       cmd_label, sizeof(frame_label));
	if (become_console) {
	    (void) strncat(frame_label, console_label,
			   sizeof(frame_label));
	} else {
	    (void) strncat(frame_label, " - ", sizeof(frame_label));
	}
	(void) strncat(frame_label, *argv, sizeof(frame_label));
	(void) xv_set(base_frame, FRAME_LABEL, frame_label, 0);
    }
    tool_icon = (Icon) xv_get(base_frame, FRAME_ICON);
    if (((tmp_label2 = (char *) xv_get(tool_icon, ICON_LABEL)) == NULL) ||
	*tmp_label2 == 0177) {
	if (tmp_label1) {
	    (void) strncpy(icon_label, tmp_label1, sizeof(icon_label));
	} else if (become_console) {
	    (void) strncpy(icon_label, MSG("Console"), sizeof(icon_label));
	} else {
	    (void) strncpy(icon_label, *argv, sizeof(icon_label));
	}
	(void) xv_set(tool_icon, ICON_LABEL, icon_label, 0);
	xv_set(tool_icon, ICON_LABEL, icon_label, NULL);
    }

    /*
     * Create the Terminal Emulator (Tty) Window
     */
    ttysw = xv_create(base_frame, TERMSW,
		      OPENWIN_ADJUST_FOR_VERTICAL_SCROLLBAR, FALSE,
			  /* ... have WIN_{COLUMNS,ROWS} set the view window
			   * instead of the textsw (openwin).
			   */
		      TEXTSW_CHECKPOINT_FREQUENCY, checkpoint,
		      TEXTSW_WRAPAROUND_SIZE, edit_log_wraps_at,
		      TTY_ARGV, argv,
		      TTY_CONSOLE, become_console,
		      TTY_QUIT_ON_CHILD_DEATH, TRUE,
		      WIN_IS_CLIENT_PANE,
		      0);
    if (ttysw == NULL) {
	xv_error(NULL,
	    ERROR_LAYER, ERROR_PROGRAM,
	    ERROR_SEVERITY, ERROR_NON_RECOVERABLE,
	    ERROR_STRING, "Unable to create Terminal Emulator (TTY) window",
	    0);
    }


    if (!(defaults_exists("window.width", "Window.Width") ||
	  defaults_exists("window.height", "window.height") ||
	  defaults_exists("window.geometry", "Window.Geometry"))) {
	int             cols, rows;

	cols = defaults_get_integer_check("window.columns",
					  "Window.Columns",
					  80, 1, 999);
	rows = defaults_get_integer_check("window.rows",
					  "Window.Rows",
					  35, 1, 999);
	/* Note: WIN_COLUMNS and WIN_ROWS must be set separately from
	 * the xv_create so that it is based on the fixed-width font
	 * being used in the textsw.
	 */
	xv_set(ttysw,
	       WIN_COLUMNS, cols,
	       WIN_ROWS, rows,
	       0);
	window_fit(base_frame);
    }
    if (init_cmd && ((len = strlen(init_cmd)) > 0)) {
	if (init_cmd[len - 1] != '\n') {
	    init_cmd[len] = '\n';
	    len++;
	}
	(void) ttysw_input(ttysw, init_cmd, len);
    }
    xv_main_loop(base_frame);

    exit(0);
}
