#ifndef lint
static	char sccsid[] = "@(#)sundiag.c 2.70 92/08/14 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#include <signal.h>
#include <sys/ioctl.h>
#include <sys/file.h>

#ifdef	SVR4
#include <unistd.h>
#include <sys/termios.h>
#include <sys/fbio.h>
#include <sys/fcntl.h>
#else	SVR4
#include <sun/fbio.h>
#endif	SVR4

#include <sys/wait.h>
#include "sundiag.h"
#include "struct.h"
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifndef	SVR4
#include <vfork.h>
#else	SVR4
#include <sys/suntty.h>
#endif	SVR4

#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/notice.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <xview/font.h>
#include <xview/screen.h>
#include <xview/server.h>
#include <xview/svrimage.h>
#include <xview/icon.h>
#include "../../lib/include/libonline.h"
#include "../../lib/include/probe_sundiag.h"
#include "../include/testnames.h"
#include "sundiag_rpcnums.h"
#include "sundiag_msg.h"

/*
 * frame's origin
 */
#define SUNDIAG_X		0	/* origin(fixed) */
#define SUNDIAG_Y		120
#define	SUNDIAG_PID		"/tmp/sundiag.pid"
#define MAXHOSTNAMELEN		64

/*
 * icon definitions
 */
static u_short    icon_image[] = {
#include "sundiag.icon"
};
static u_short    failed_icon_image[] = {
#include "failed.icon"
};
static u_short    mask_icon_image[] = {
#include "sundiag.mask.icon"
};

/*
 * window object handles
 */
Frame           sundiag_frame;
Panel		sundiag_control;
Panel		sundiag_control_top;
Tty		sundiag_console;
Panel		sundiag_status;
Panel		sundiag_status_top;
Panel_item	sundiag_panel;
Canvas		sundiag_perfmon;
Server_image	sundiag_image;
Server_image	failed_image;
Server_image	mask_image;
Scrollbar	status_bar, control_bar;
Icon		sundiag_icon;
Xv_Font		sundiag_font; 

/*
 * miscellaneous globals
 */
int	tty_mode=FALSE;		/* will be set to 1 if running in TTY mode */
int	pty_fd;			/* pseudo TTY for console in TTY mode */
int	sundiag_done=0;		/* quiting flag */
char	option_fname[82];
char	printer_name[52];	/* to keep the printer name(for screen dump) */
int	tty_fd;			/* the file descriptor of the terminal device */
int	frame_width;
int	frame_height;
char	*info_file;		/* sundiag information file name */
char	*error_file;		/* sundiag error file name */
char	*conf_file;		/* sundiag configuration file name */
FILE	*info_fp;		/* info_file's file pointer */
FILE	*error_fp;		/* error_file's file pointer */
int	ats_nohost=FALSE;	/* "standalone in ATS mode" flag */
char	*version=VERSION;	/* version number of the Sundiag */
int	config_file_only=FALSE;	/* create the sundiag.conf file only */	
int	not_done=TRUE;		/* probe's done flag */
int	update_perfmon=TRUE;	/* flag to indicate time to update perfmon */
int	subtestid=999;	

extern	char *ttyname();	/* to get the device name of console */
extern	FILE *fopen();

#ifndef	SVR4
extern	char *malloc();
extern	char *sprintf();
#endif	SVR4

extern	char *getenv();
extern	char *mktemp();
extern	char *strcpy();
extern	char *strncpy();
extern	char *strtok();
extern	char *strrchr();
extern	char *fgets();
extern	time_t	time();
extern	Notify_value	foreground_proc();
extern	Notify_value	handle_input();
extern	Notify_value	console_input();
extern	void		sd_send_mail();
extern  FILE *conf_open(), *batch_fp;           /* declared in batch.c */
extern  int  batch_ready;                       /* declared in batch.c */
extern	meter_paint();
extern	perfmon_update();
/*
 * static variables
 */

static	int	tmp_argc=2;		/* to change the default font */
static	char	*tmp_argv[]={"-Wt", NULL, NULL};
static	int	become_console=0;
			/* flag for making console window UNIX console or not */
static	int	makedevice=0;		/* flag for making device file or not */
static	char	*hostname=NULL;		/* ATS hostname */
#define	USEC_INC	0		/* update once every two seconds. */
#define	SEC_INC		2
static	struct itimerval notify_timeout = { {SEC_INC,USEC_INC},
					    {SEC_INC,USEC_INC} };
static	int	client_object;
static	int	*client_handle = &client_object;
static	int	verbose=TRUE;		/* default to verbose */
static	int	probe_flag=TRUE;	/* default to probing the kernel */
static  int     auto_quit=FALSE;        /* default to not auto-quitting */
static	int	null_fd;		/* fd of /dev/null */
static	int	no_perfmon=FALSE;

static	char *ptynames[] =
{
    "/dev/ptyrf", "/dev/ptyre", "/dev/ptyqf", "/dev/ptyqe",
    "/dev/ptypf", "/dev/ptype", "/dev/ptyp7", "/dev/ptyp6"
};
#define NPTYS (sizeof(ptynames)/sizeof(*ptynames))

static	char *ttynames[] =
{
    "/dev/ttyrf", "/dev/ttyre", "/dev/ttyqf", "/dev/ttyqe",
    "/dev/ttypf", "/dev/ttype", "/dev/ttyp7", "/dev/ttyp6"
};

/*
 * forward declarations
 */
extern	Notify_value	kill_proc();
static	int		check_exe();
static	void		check_arg();
static	Notify_value	stop_notifier_proc();
static	Notify_value	notify_proc();
static	int		check_sundiag();
static  int		perfmon_width,perfmon_height,status_width,status_height;

typedef void	(*void_func)();		/* used to shut up lint */


/******************************************************************************
 * Main program starts here.						      *
 ******************************************************************************/
main(argc, argv)
int argc;
char *argv[];
{
  char	cmd[132], *tmp, *tmp1;
  int	i, remote_openwin=FALSE;
  FILE	*fp;
  struct f_devs	fake_devs;
  extern char	*optarg;

	if (getuid())
	{
	  (void)fprintf(stderr,
			"Sundiag: must be a super user run Sundiag.\n");
	  exit(-1);
	}

	/* check whether sundiag is already running */
	if (check_sundiag())
	{
	  (void)fprintf(stderr, "Sundiag: Sundiag is already running.\n");
	  exit(-1);
	}

	if ((tmp=strrchr(argv[0], '/')) != NULL)
	/* running from other directories */
	{
	  *tmp = '\0';		/* NULL-terminated */
	  (void)chdir(argv[0]);	/* change current working directory */
	}
	else if (check_exe(argv[0]) == -1)	/* from command path */
	{
	  if ((tmp1=getenv("PATH")) != NULL)
	    if ((tmp=malloc((unsigned)strlen(tmp1)+2)) != NULL)
	    {
	      (void)strcpy(tmp, tmp1);
	      tmp1=tmp;		/* so we can free it later */
	      if (strtok(tmp, ": ,\n") != NULL)
	      {
	        do
	        {
		  (void)sprintf(cmd, "%s/%s", tmp, argv[0]);
		  if (check_exe(cmd) == 0)	/* find it */
		  {
		    (void)chdir(tmp);	/* change current working directory */
		    break;
		  }
	        } while ((tmp=strtok((char *)NULL, ": ,\n")) != NULL);
	      }
	      free(tmp1);
	    }
	}

	init_env();	/* initialize the global Sundiag environment */

	/* check command line for remote execution/TTY mode */
	for (i=0; i<argc; i++)
	  if (strcmp(argv[i], "-display") == 0 || strcmp(argv[i], "-Wr") == 0)
	  {
	    remote_openwin = TRUE;
	    break;
	  }
	  else if (strncmp(argv[i], "-t", 2) == 0)
	  {
	    tty_mode = TRUE;
	    break;
	  }

	/* check whether it should be forced to run in TTY mode */
	if (!tty_mode && !remote_openwin &&
		getenv("DISPLAY") == NULL && getenv("WINDOW_PARENT") == NULL)
	  tty_mode = TRUE;		/* yes, should be run in TTY mode */

	if (!tty_mode)
	{
	  /* Open connection to server, init notifier & resource database */
	  xv_init(XV_INIT_ARGS, tmp_argc, tmp_argv, 
	    		XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);

	  sundiag_image = (Server_image)xv_create(NULL, SERVER_IMAGE,
	       XV_WIDTH,               64,
	       XV_HEIGHT,              64,
	       SERVER_IMAGE_BITS,      icon_image,
	       NULL);

	  failed_image = (Server_image)xv_create(NULL, SERVER_IMAGE,
	       XV_WIDTH,               64,
	       XV_HEIGHT,              64,
	       SERVER_IMAGE_BITS,      failed_icon_image,
	       NULL);

	  mask_image = (Server_image)xv_create(NULL, SERVER_IMAGE,
	       XV_WIDTH,               64,
	       XV_HEIGHT,              64,
	       SERVER_IMAGE_BITS,      mask_icon_image,
	       NULL);

   	  sundiag_frame = xv_create((Frame)NULL, FRAME,
	    WIN_IS_CLIENT_PANE,	
      	    XV_LABEL,			NULL,
	    FRAME_INHERIT_COLORS,	TRUE,
	    FRAME_NO_CONFIRM,		FALSE,
      	    WIN_ERROR_MSG,    "sundiag: cannot create base sundiag frame",
      	    0);

	  sundiag_icon = (Icon)xv_create(sundiag_frame, ICON,
	       ICON_MASK_IMAGE,		mask_image,
	       ICON_TRANSPARENT,	TRUE,
	       NULL);

	  (void)xv_set(sundiag_frame, FRAME_ICON, sundiag_icon, 0);

	  init_size();		/* initialize the SunDiag frame size */

	  (void)check_arg(argc, argv);
	}
	else			/* TTY mode */
	  (void)check_arg(argc, argv);	/* options for TTY mode all checked */

	init_misc();		/* initialize misc. data */

	init_rpc();		/* start rpc server */

	if (probe_flag)
	  conf_probe();		/* probe the hardware configuration */
	else
	{
	  fake_devs.cputype = 0;
	  fake_devs.cpuname = "Unknown";
	  fake_devs.num = 0;	/* none found */
	  fake_devs.found_dev = NULL;
	  init_tests(&fake_devs);	/* initialize the test data base */
	}

	if (config_file_only) exit(0);

	if (!ats_nohost) init_client(hostname);

	if (option_fname[0] != NULL)
	  if (!load_option(option_fname, 0))
	    option_fname[0] = NULL;

	(void)notify_set_itimer_func((Notify_client)client_handle,
		notify_proc, ITIMER_REAL, &notify_timeout ,
		(struct itimerval *)0);
	(void)notify_set_signal_func((Notify_client)client_handle,
		kill_proc, SIGINT, NOTIFY_ASYNC);

	if (!tty_mode)
	{
	  (void)gethostname(&cmd[50], 80); /* get the sundiag host name */
	  (void)xv_set(sundiag_icon, XV_LABEL, &cmd[50], 0);
	  /* If XV_LABEL wasn't set by command line argument, set it */
	  if ((char *)xv_get(sundiag_frame, XV_LABEL) == NULL)
	  {
	    if (number_processors == 1)
	      (void)sprintf(cmd,
		"*** SunDiag Version: %s   Hostname: %s   Model: %s ***",
				version, &cmd[50], cpuname);
	    else
	      (void)sprintf(cmd,
	"*** SunDiag Version: %s   Hostname: %s   Model: %s(%d processors) ***",
				version, &cmd[50], cpuname, number_processors);

   	    (void)xv_set(sundiag_frame, XV_LABEL, cmd, 0);
	  }

	  fp = fopen(SUNDIAG_PID, "w");	/* write out the PID */
	  (void)fprintf(fp, "%d\nXView\n", getpid());
	  (void)fclose(fp);

	  status_height = STATUS_HEIGHT*frame_height;
	  status_width = STATUS_WIDTH*frame_width;
	  perfmon_width = PERFMON_WIDTH*frame_width;
	  create_status_top(sundiag_frame);
	  init_status();			/* create status message item */
	  window_fit_height(sundiag_status_top);
	  create_status(sundiag_frame);
	  create_console(sundiag_frame);
	  create_perfmon(sundiag_frame);
	  create_control_top(sundiag_frame);
	  init_control(sundiag_control_top);
	  window_fit_height(sundiag_control_top);
	  create_control(sundiag_frame);

	  window_fit(sundiag_frame);

	  (void)notify_set_signal_func((Notify_client)client_handle,
		kill_proc, SIGHUP, NOTIFY_ASYNC);
	  (void)notify_interpose_destroy_func(sundiag_frame,stop_notifier_proc);

	  /* initialize the perfmon subwindow */
	  /*
	  */
	  if (!no_perfmon) perfmon_main();
	  test_items();     /* display test-related items on control window */
	  print_status();   /* print the initial status information */
	}
	else
	{
	  switch ((i=fork()))
	  {
	    case -1:
		perror("fork background");
		break;
	    case 0:
		break;
	    default:
		execlp("./sundiagup", "./sundiagup", "sd", (char *)0);
		perror("execlp sundiagup");
		(void)kill(i, SIGKILL);
		exit(-1);
	  }
	  tty_ppid = getppid();

	  fp = fopen(SUNDIAG_PID, "w");	/* write out the PID */
	  (void)fprintf(fp, "%d\nTTY\n", getpid());
	  (void)fclose(fp);

	  (void)notify_set_signal_func((Notify_client)client_handle,
		kill_proc, SIGTERM, NOTIFY_ASYNC);
	  (void)notify_set_signal_func((Notify_client)client_handle,
		foreground_proc, SIGUSR1, NOTIFY_ASYNC);

	  test_items();			/* display the control screen */
	  init_ttys();			/* initialize the TTY screens */
	  print_status();		/* display the status screen */

	  (void)signal(SIGHUP, (void_func)kill_proc);	/* catch SIGHUP */
	  (void)notify_set_input_func((Notify_client)client_handle,
		handle_input, 0);	/* call "handle_input" when needed */
#ifndef	SVR4
	  if (become_console)
	    (void)notify_set_input_func((Notify_client)client_handle,
		console_input, pty_fd);	/* call "console_input" when needed */
#endif	SVR4
	}

	create_config_dir();  /* create the config dir if it does not exist */

	if (auto_start) start_proc();	/* automatically start testing */

	if (batch_mode) batch();        /* start batch testing */

	if (!tty_mode)
	{
	  notify_enable_rpc_svc(TRUE);
	  xv_main_loop(sundiag_frame);	/* start XView */
	}
	else
	{
	  notify_enable_rpc_svc(TRUE);
	  notify_start();		/* start notifier */
	  if (!sundiag_done) sundiag_exit(-1);	/* abnormal exit */
	}
                        for (i = 0; i < exist_tests; i++)       /*  Checking for test errors. */
                        {
                           if (tests[i]->error != 0)       /* If any test ever had a error, exit with */
	   exit (1);                      /*  status of 1. */ 
                        }
	exit(0);
}

static create_status_top(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_status_top = xv_create(sundiag_frame, PANEL,
	    XV_X,			0,
	    XV_Y,			0,
	    XV_WIDTH,			status_width,
	    WIN_ROW_GAP,		0,
	    OPENWIN_SHOW_BORDERS, 	TRUE,
	    XV_HELP_DATA,		"sundiag:StatusWindowTop",
	    0);
}

static create_status(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_status = (Panel)xv_create(sundiag_frame, SCROLLABLE_PANEL,
	    WIN_BELOW,			sundiag_status_top,
	    XV_X,			0,
	    XV_WIDTH,			status_width,
	    XV_HEIGHT,			status_height,
	    WIN_ROW_GAP,		0,
	    OPENWIN_SHOW_BORDERS, 	TRUE,
	    XV_HELP_DATA,		"sundiag:StatusWindow",
	    0);

	status_bar = (Scrollbar)xv_create(sundiag_status, SCROLLBAR, 
		SCROLLBAR_DIRECTION,	SCROLLBAR_VERTICAL,
		SCROLLBAR_PIXELS_PER_UNIT,
		xv_row(sundiag_status, 1)-xv_row(sundiag_status, 0), /* ha! */
		SCROLLBAR_VIEW_LENGTH,	(int)xv_get(sundiag_status, WIN_ROWS),
		SCROLLBAR_PAGE_LENGTH,	(int)xv_get(sundiag_status, WIN_ROWS),
		NULL);
}

/******************************************************************************
 * check_arg(), checks the command line arguments.			      *
 * Input: argc, argv.							      *
 * Output: exit if errors were encountered.				      *
 ******************************************************************************/
static	void	check_arg(argc, argv)
int	argc;
char	*argv[];
{
  int	i;
  char	c, *tmp;

	/* check command line options */
	i = 0;				/* initialize the error flag */
	while ((c=getopt(argc, argv, "Cmtpqvwo:b:a:k:i:")) != EOF)
	{
	  switch(c)
	  {
	    case 'a':
		hostname = optarg;
		break;
	    case 'C':
		become_console = 1;
		break;
	    case 'm':
		makedevice = 1;
		break;
	    case 'o':
		(void)strcpy(option_fname, optarg);
		break;
	    case 't':
		tty_mode = TRUE;	/* forced into TTY mode */
		break;
	    case 'p':
		probe_flag = FALSE;	/* don't probe the kernel */
		break;
	    case 'q':
		auto_quit = TRUE;       /* auto quit when stopped */
		break;
	    case 'v':
		verbose = FALSE;
		/* don't print any message before sundiag screen is up */
		break;
	    case 'i':
		max_instances = atoi(optarg);
		break;
	    case 'k':
		tmp = malloc((unsigned)strlen(optarg)+32);
		sprintf(tmp, "KERNELNAME=%s", optarg);
		putenv(tmp);
		no_perfmon = TRUE;
		break;
	    case '?':			/* illegal command line argument */
		i = 1;
		break;
	    case 'b':
		if ( (batch_fp = conf_open(optarg)) == (FILE *)0 )
			i = 1;
		else
			batch_mode = TRUE;       /* batch testing mode */
		break;
	    case 'w':
		config_file_only = TRUE;       /* write sundiag.conf file */
		break;
	  }
	}

	if (i != 0)
	{
	    (void)fprintf(stderr,
		"Usage: sundiag [-Cmpqtvw][-a hostname][-o option_file][-b batch_file][-i #_of_instances][-k kernel_name]\n");
	    exit(-1);
	}
	else if (hostname == NULL)
	    ats_nohost = TRUE;
}

/******************************************************************************
 * check_exe(), checks whether the file is executable or not.		      *
 * Input: filename, path of the file to be check.			      *
 * Output; 0, if yes; -1, otherweise.					      *
 ******************************************************************************/
static	int check_exe(filename)
char	*filename;
{
    struct stat f_stat;

    if ((stat(filename, &f_stat) == -1) || (f_stat.st_size == 0))
        return(-1);

    if ((f_stat.st_mode & S_IFMT) != S_IFREG ||
        (f_stat.st_mode & S_IEXEC) != S_IEXEC)
        return(-1);

    return(0);
}

/******************************************************************************
 * Creates and initializes the console subwindow.			      *
 ******************************************************************************/
static create_console(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_console = xv_create(sundiag_frame, TTY,
	    WIN_BELOW,			sundiag_status,
	    XV_X,			0,
	    XV_WIDTH,			status_width+perfmon_width,
	    XV_HEIGHT,			frame_height-status_height-
					(int)xv_get(sundiag_status, XV_Y),
	    XV_HELP_DATA,		"sundiag:ConsoleWindow",
	    0);

	tty_fd = null_fd;

	if (become_console)
	  (void)xv_set(sundiag_console, TTY_CONSOLE, TRUE, 0);
}

static create_perfmon(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_perfmon = 		xv_create(sundiag_frame, CANVAS,
	    WIN_RIGHT_OF,		sundiag_status_top,
	    XV_Y,			0,
	    XV_WIDTH,			perfmon_width,
	    XV_HEIGHT,			(int)xv_get(sundiag_console, XV_Y),
	    XV_HELP_DATA,               "sundiag:PerformanceMeter",
	    0);
	perfmon_height = (int)xv_get(sundiag_perfmon, XV_HEIGHT);  /*- JCH- */
	/* maybe a XView bug, perfmon's height needs to be set again later */

	if (!no_perfmon)
	  (void)xv_set(sundiag_perfmon,
	    CANVAS_RETAINED,		FALSE,
	    CANVAS_REPAINT_PROC, 	meter_paint,
	    WIN_CONSUME_X_EVENT_MASK,   VisibilityChangeMask,
	  0);
}

static create_control_top(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_control_top = (Panel)xv_create(sundiag_frame, PANEL, 
	    WIN_RIGHT_OF,		sundiag_perfmon,
	    XV_Y,			0,
	    XV_WIDTH,			frame_width-status_width-perfmon_width,
	    WIN_ROW_GAP,		6,
	    OPENWIN_SHOW_BORDERS, 	TRUE,
	    XV_HELP_DATA,		"sundiag:ControlPanelTop",
	    0);
}

static create_control(sundiag_frame)
Frame	sundiag_frame;
{
	sundiag_control = xv_create(sundiag_frame, SCROLLABLE_PANEL,
	    WIN_RIGHT_OF,		sundiag_perfmon,
	    WIN_BELOW,			sundiag_control_top,
	    WIN_ROW_GAP,		6,
	    OPENWIN_SHOW_BORDERS, 	TRUE,
	    XV_HELP_DATA,		"sundiag:ControlPanel",
	    0);

	control_bar = (Scrollbar)xv_create(sundiag_control, SCROLLBAR, 
		SCROLLBAR_DIRECTION,	SCROLLBAR_VERTICAL,
		SCROLLBAR_PIXELS_PER_UNIT,
		xv_row(sundiag_control, 1)-xv_row(sundiag_control, 0), /* ha! */
		SCROLLBAR_VIEW_LENGTH,	(int)xv_get(sundiag_control, WIN_ROWS),
		SCROLLBAR_PAGE_LENGTH,	(int)xv_get(sundiag_control, WIN_ROWS),
		NULL);
}

/******************************************************************************
 * Initializes misc. variables and data structures.			      *
 ******************************************************************************/
static init_misc()
{
  char	*path, *tmp;
  int	len, i, rty_fd, dummy=0, height, width;
  FILE	*version_fp;
  char	version_tmp[50];
  static char	version_buf[22];

	/* get number of processors and processsors mask */
	processors_mask = get_processors_mask();
	number_processors = get_number_processors(processors_mask);

	if (number_processors > 1)
	  init_cpu_num();	/* shuffle the CPU number to be displayed */
	else
	  number_processors = 1;	/* in case number_processors == 0 ! */

	if ((null_fd=open("/dev/null", O_WRONLY)) < 0)
	{
	  perror("/dev/null");
	  exit(-1);
	}
	tty_fd = null_fd;

	if (!tty_mode)
	{
	  if (verbose)
	    tty_fd = 2;		/* stderr until console window is up */
	}
	else				/* open the message pipe */
	{
#ifndef	SVR4
	  if (become_console)
	  {
	    for( i = 0; i < NPTYS; i++)		/* find an open pty */
		if ((pty_fd = open(ptynames[i], O_RDWR)) >= 0)
		  break;
	    if (i == NPTYS)
	    {
		perror("init_misc: can't get a pty");
		exit(-1);
	    }
	    if ((rty_fd = open(ttynames[i], O_RDWR)) < 0)  /* open the slave */
	    {
		perror("init_misc: can't open slave tty"); 
		exit(-1);
	    }

	    if (ioctl(rty_fd, TIOCCONS, &dummy) != 0) /* redirect the console */
	    {
		perror("init_misc: can't redirect the console");
		exit(-1);
	    }
	  }
#endif	SVR4

	  init_tty_windows();
	}

	path = malloc((unsigned)(strlen(LOG_DIR)+strlen(INFO_FILE)+
				strlen(ERROR_FILE)+ strlen(CONF_FILE)+2));

	if (access(LOG_DIR, F_OK) != 0)
	  if (mkdir(LOG_DIR, 0755) != 0)
	  {
	    (void)sprintf(path, "mkdir %s", LOG_DIR);
	    perror(path);
	    exit(-1);
	  }
	(void)sprintf(path, "%s/%s", LOG_DIR, INFO_FILE);
	if ((info_fp=fopen(path, "a")) == NULL)
	{
	  perror("Open sundiag.info");
	  exit(-1);
	}

	info_file = malloc((unsigned)strlen(path)+2);
	(void)strcpy(info_file, path);	/* keep a copy of it */

	(void)sprintf(path, "%s/%s", LOG_DIR, ERROR_FILE);
	if ((error_fp=fopen(path, "a")) == NULL)
	{
	  perror("Open sundiag.err");
	  exit(-1);
	}

	error_file = malloc((unsigned)strlen(path)+2);
	(void)strcpy(error_file, path);	/* keep a copy of it */

	(void)sprintf(path, "%s/%s", LOG_DIR, CONF_FILE);
	conf_file = malloc((unsigned)strlen(path)+2);
	(void)strcpy(conf_file, path);

	if ( prp_avail() == 0 ) system("./prp s");
	free(path);

	if ((tmp=getenv("PRINTER")) != NULL)
	{
	  (void)strncpy(printer_name, tmp, 50);
	  printer_name[50] = '\0';	/* to be safe */
	}
	else
	  (void)strcpy(printer_name, "lp");	/* default printer name */

	if ((version_fp=fopen(VERSION_FILE, "r")) != NULL)
	{
	  version_buf[0] = '\0';
	  version = fgets(version_buf, 20, version_fp);
	  len = strlen(version) - 1;
	  if (len >= 0 && *(version+len) == '\n')
	    *(version+len) = '\0';
	  fclose(version_fp);
	}

        strncpy(version_buf, version, 4);
	subtestid = get_version_id(version_buf);
	sprintf(version_tmp, start_sundiag_info, version);
	logmsg(version_tmp, 1, START_SUNDIAG_INFO);
						/* *** Start sundiag *** */
}

/******************************************************************************
 * initialize rpc server and fork probing routine.			      *
 ******************************************************************************/
static	conf_probe()
{
  int	childpid;
  char	myhostname[MAXHOSTNAMELEN];

	childpid = vfork();	/* fork the probing routine */

	if (childpid == 0)	/* in child process */
	{
	  if (makedevice)
            execlp("./probe", "./probe", "-m", 0);
	    /* start the probing routine, make the device file if missing */
	  else
            execlp("./probe", "./probe", 0);	/* start the probing routine */

	  perror("execlp(probe)");
	  _exit(-1);
    	}

	if (verbose)
	  (void)fprintf(stderr,
		"\nSunDiag: Starting probing routine, please wait...\n");

	while (waitpid(childpid, NULL, WNOHANG) == 0)
	  (void)svc_dispatch(TRUE);	/* check/dispatch RPC request */

	if (not_done)
	{
	  (void)fprintf(stderr,
		"Sundiag: failed probing system configuration!\n");
	  exit(-1);
	}
}

/******************************************************************************
 * Initializes the global Sundiag environment.				      *
 ******************************************************************************/
static	init_env()
{
  int	tmpfd;
  struct fbtype	fb_type;
  char *helppath, buf[1024], *tmp1, *tmp2;

  if (!tty_mode)
  {
    if ((tmp1=getenv("HELPPATH")) == NULL) tmp2 = "HELPPATH=.";
    else
    {
	tmp2 = malloc(strlen(tmp1) + 14);
	sprintf(tmp2, "HELPPATH=.:%s", tmp1);
    }
    putenv(tmp2);

    tmp_argv[1] = STANDARD_FONT;	/* set default font */
    frame_width = 1152;
    frame_height = 900;			/* default dimensions */

    if ((tmpfd=open("/dev/fb", O_RDWR)) != -1)
    {
      (void)ioctl(tmpfd, FBIOGTYPE, &fb_type);
      frame_width = fb_type.fb_width;
      frame_height = fb_type.fb_height;

      if (frame_width > 1500)
	  tmp_argv[1] = BOLD_FONT;	/* must be on hi-res monitor */

      (void)close(tmpfd);
    }
  }

  /* check if .sundiag exists */
  (void)sprintf(option_fname, "%s/%s", OPTION_DIR, OPT_FILE);
  if (access(option_fname, R_OK) == 0)
	(void)strcpy(option_fname, OPT_FILE);
  else	
	option_fname[0]=NULL;
}


/******************************************************************************
 * Initializes the global Sundiag environment.				      *
 ******************************************************************************/
static	init_size()
{
  int	width, height;
  int	default_x, default_y;
  Xv_Font default_font;

    if (!tty_mode)
    {
      sundiag_font = (Xv_Font)xv_get(sundiag_frame, XV_FONT);
      width = (int)xv_get(sundiag_font, FONT_DEFAULT_CHAR_WIDTH);
      height = (int)xv_get(sundiag_font, FONT_DEFAULT_CHAR_HEIGHT);

      default_font = (Xv_Font)xv_find(NULL, FONT, FONT_NAME, tmp_argv[1], NULL);
      if (default_font)
      {
	default_x = (int)xv_get(default_font, FONT_DEFAULT_CHAR_WIDTH);
	default_y = (int)xv_get(default_font, FONT_DEFAULT_CHAR_HEIGHT);

	if (width != default_x)
	  frame_width = (frame_width*width)/default_x;
	if (height != default_y)
	  frame_height = (frame_height*height)/default_y;
      }
	  	
      frame_height -= SUNDIAG_Y;
      frame_width -= SUNDIAG_X+10;	/* account for the border */
    }
}

/******************************************************************************
 * sundiag_exit() is to be called to exit Sundiag abnormally.		      *
 ******************************************************************************/
/*ARGSUSED*/
sundiag_exit(code)
int	code;
{
	  (void)notify_stop();
	  sundiag_done = 1;
	  logmsg(quit_abnorm_info, 1, QUIT_ABNORM_INFO);

	  if (running == GO || running == SUSPEND || running == KILL)
	  {
	    kill_all_tests();
	    log_status();
	  }

	  write_log("\n\n", info_fp);		/* delimiter */
	  write_log("\n\n", error_fp);		/* delimiter */

	  if (tty_mode)
	  {
	    if (tty_ppid != 0)
	      (void)kill(tty_ppid, SIGTERM);
	    restore_term_tty_state();         /* clean up curses remnates */
	  }

	  (void)unlink(SUNDIAG_PID);
	  exit(code);
}

/******************************************************************************
 * The SIGHUP and SIGINT signal handlers(set by notify_set_signal_func()).    *
 ******************************************************************************/
Notify_value	kill_proc()
{
	(void)notify_stop();
	sundiag_done = 1;
	logmsg(quit_sundiag_info, 1, QUIT_SUNDIAG_INFO);

	if (running == GO || running == SUSPEND || running == KILL)
	{
	  kill_all_tests();
	  log_status();
	}

	write_log("\n\n", info_fp);	/* delimiter */
	write_log("\n\n", error_fp);	/* delimiter */

	if (tty_mode)
	{
	  term_tty();		/* clean up curses routines */
	  if (tty_ppid != 0)
	    (void)kill(tty_ppid, SIGTERM);
	}

	(void)unlink(SUNDIAG_PID);

	exit(0);
}

/******************************************************************************
 * The "notify_interpose_destroy_func()" procedure for the Sundiag frame.     *
 * Its purpose is to clean up the mess before exits.			      *
 ******************************************************************************/
static Notify_value	stop_notifier_proc(frame, status)
Frame		frame;
Destroy_status	status;
{
	if (status != DESTROY_CHECKING)
	{
	  sundiag_done = 1;
	  logmsg(quit_sundiag_info, 1, QUIT_SUNDIAG_INFO);

	  if (running == GO || running == SUSPEND || running == KILL)
	  {
	    kill_all_tests();
	    log_status();
	  }

	  write_log("\n\n", info_fp);		/* delimiter */
	  write_log("\n\n", error_fp);		/* delimiter */
	  (void)unlink(SUNDIAG_PID);
	  return(notify_next_destroy_func(frame, status));
	}
	else
	{
	  if (notice_prompt(frame, NULL,
	    NOTICE_MESSAGE_STRINGS, "Do you really want to quit SunDiag?", NULL,
	    NOTICE_BUTTON_YES,		"No",
	    NOTICE_BUTTON_NO,		"Yes",
	    NULL) == NOTICE_YES) notify_veto_destroy(frame);
	  return(NOTIFY_DONE);
	}
}

/******************************************************************************
 * notify_proc(), the periodic timer function to handle backgroud tasks.      *
 ******************************************************************************/
static	Notify_value	notify_proc()
{
  long		current_time;
  static long	previous_time=0;
  static int	rpc_check=0;
  static int	heart_count=0;
  static int    elapse_secs=0;
  static unsigned  last_log=0;


	current_time = (long)time((time_t *)0);/* get current time of the day */
        if (previous_time == 0)		/* must be the initial pass */
	{
          elapse_secs = 1;
#ifndef	SVR4
	  if (!tty_mode)
	    (void)xv_set(sundiag_perfmon,XV_HEIGHT,perfmon_height,0);/* -JCH- */
#endif	SVR4
	}
        else				/* get the elapse seconds */
           elapse_secs = current_time - previous_time;
        previous_time = current_time;	/* save the current time */

	if (sundiag_done)
		return(NOTIFY_DONE);	/* quiting... */

	if (!tty_mode && !no_perfmon)
	{
	  update_perfmon = (update_perfmon == 0) ? 1 : 0 ;
	  if (update_perfmon)
	    perfmon_update();
	}

	if (running == GO)
	{
	  elapse_count += current_time - last_elapse;
		/* increment the elapsed seconds */
	  last_elapse = current_time;
	  if (log_period != 0)	/* if periodical status log required */
	  {
	    if (last_log > elapse_count) last_log = elapse_count;
	    if ((elapse_count - last_log) >= (log_period*60) ) /* time to log */
	    {
	      last_log += (log_period*60);
	      logmsg(period_log_info, 0, PERIOD_LOG_INFO);
	      log_status();
	      if (send_email==2 || send_email==3)
		sd_send_mail();
	    }
	  }
	  else	
	  {
		last_log = elapse_count-1;
          }

	  (void)time_display();	/* display elapse time on status sunwindow */
	  (void)invoke_tests();	/* periodically start enabled tests */
	}
	else if (running == KILL) 
	     {
		(void)check_term(); /* check whether all tests are terminated */
		if (auto_quit && running == IDLE)    /* all tests are killed */
		  kill_proc();                       /* quit from here */
		if (batch_mode && running == IDLE)
                {
                        if (batch_ready) { /* time to load next batch entry */
                                heart_count = 0;
                                batch_ready = FALSE;
                                batch();
                        }
                }
	     }

	if ( schedule_file == TRUE )
		sched_proc(elapse_count, current_time);

	 if ( (ats_nohost == 0) || batch_mode )
		heart_count += elapse_secs;
	if (!ats_nohost)
	{
	  if (++rpc_check == 10)
	  {
	    rpc_check = 0;
	    amp_elapsed_time();	/* check the message queue for un-ack'ed msg */
	  }
	  if (heart_count >= 60)
	  {
	    heart_count = 0;
	    send_pong();	/* send SUNDIAG_ATS_PONG to ATS */
	  }
	}
	if ( batch_mode )
        {
          if (heart_count >= 60)
          {
            batch_pong(heart_count/60);       /* batch timer */
            heart_count = 0;
          }
        }

	return(NOTIFY_DONE);
}

/******************************************************************************
 * set_input_notify, to be called to register input-pending event.	      *
 ******************************************************************************/
set_input_notify()
{
	  (void)notify_set_input_func((Notify_client)client_handle,
		handle_input, 0);	/* call "handle_input" when needed */
}

/******************************************************************************
 * unset_input_notify, to be called to unregister input-pending event.	      *
 ******************************************************************************/
unset_input_notify()
{
	(void)notify_set_input_func((Notify_client)client_handle,
		NOTIFY_FUNC_NULL, 0);
}

/******************************************************************************
 * check_sundiag(), check whether sundiag is already running.		      *
 * return: TRUE, if there is already a copy of Sundiag running.		      *
 *	   FALSE, if no Sundiag running.				      *
 ******************************************************************************/
static int check_sundiag()
{
  int	pid;
  FILE	*fp;
  char	tmp[22];

    fp = fopen(SUNDIAG_PID, "r");

    if (fp == (FILE *)0) return(FALSE);
    else
    {
	pid = atoi(fgets(tmp, 20, fp));
	(void)fclose(fp);

	if (kill(pid, 0) == 0) return(TRUE);	/* if it is a valid pid */

	(void)unlink(SUNDIAG_PID);		/* remove it for safty sake */
	return(FALSE);
    }
}

/******************************************************************************
 * sd_send_mail() sends the INFO. Sundiag message file to the specified user( *
 * defaulted to be "root"). 						      *
 ******************************************************************************/
void	sd_send_mail()
{
  char	buff[162];
  int	pid;

#ifdef	SVR4
  (void)sprintf(buff,"tail -60 /var/adm/sundiaglog/sundiag.info | /usr/bin/mailx -s \"Sundiag status\" %s", eaddress);
#else	SVR4
  (void)sprintf(buff,"tail -60 /var/adm/sundiaglog/sundiag.info | /usr/ucb/mail -s \"Sundiag status\" %s", eaddress);
#endif	SVR4

  if ((pid=vfork()) == 0)		/* child */
  {
    (void)execl("/bin/csh", "csh", "-c", buff, (char *)0);
    _exit(127);
  }

  if (pid != -1)			/* succeeded */
    (void)notify_set_wait3_func((Notify_client)client_handle,
			notify_default_wait3, pid);
}
