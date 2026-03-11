#ident "@(#)main.c	24.44 92/01/28 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <NeWS/PostScript.h>
#include <nucleus/account.h>
#ifdef	OVERSCAN
#define	OVERSCANINIT
#include <nucleus/overscan.h>
#endif	/* OVERSCAN */
#include <X11server/misc.h>		/* MAXSCREENS */
#include <cscript/cs_visual.h>
#include <nucleus/keyboard.h>

extern char *getenv();

/*
 * Server Global
 */

struct object rootcanvases_obj;
struct object devicedict_obj;

unsigned    interpreter_family = -1;
char        srvr_pool_name[] = "X11/NeWS server pool";
char       *openwinhome;	/* directory where X11/NeWS is installed. */
char       *serverpath;		/* pathname server was invoked by	  */
char       *servername;		/* basename of argv[0], name of server	  */
int         connection_number;
int         static_defvis[MAXSCREENS];
int         direct_defvis[MAXSCREENS];
int         grayscale[MAXSCREENS];
int	    default_depth[MAXSCREENS];
int	    nodev;
int	    io_buf_size = -1;
unsigned    char *defaultFontPath;
#ifdef NEWSPLATE 
int	    recorddev;
#ifdef DEBUG
int	    recordscreen;
#endif /* DEBUG */
#endif /* NEWSPLATE */
#ifdef OVERSCAN /* REMIND - hack for overscan code ref to FB in cs_canvas.c */
char       *framebuffer;
#endif

typedef struct {
    int         x,
                y;
}           position;

static char *defaultframebuffer;
static char *framebuffers[MAXSCREENS];
static int  framepos[MAXSCREENS];
static position frameabs[MAXSCREENS];
static int  screens;
static int  nobanner;

extern int		FromXDM;
extern int		disableSynthetic;
extern int		cube_small;
extern int		PostScript();
extern struct object	defaulterrordict;
extern int		favor_news_cube;
extern int		UseSunwindow;
extern short		sun_cursor_zone;
extern char	       *sh_shared_retained_path;
extern unsigned int	sh_shared_retained_port;
extern int		news_inherit_from_parent[];
#ifdef OWGX_OPTO_DAMAGE
extern int		minimize_exposure;
#endif

#define RIGHT 0
#define LEFT 1
#define TOP 2
#define BOTTOM 3
#define ABS 4

extern int escape_sequence[];

static char *server_usage_message =
"usage: %s [serveroptions] [ [devspec [deviceoptions]] ... ]\n";

static char *serveropt_usage_message =
    "    serveroptions:\n"
    "      :[display]\n"
    "      -help\n"
    "      -init \"NeWS code\"\n"
    "      -cubesize [ small | large ]\n"
    "      -favorstatic\n"
    "      -fp path[,path[,...]]\n"
    "      -escape\n"
    "      -defeateventsecurity\n"
    "      -auth [operand]\n"
#ifdef PRIVATE
    "      -smoothscrollymax [value]\n"
    "      -fromxdm\n"
#endif
#if defined AUDIOHOME
    "      -bellfile [filename.au]\n"
#endif
    "      -nobanner\n"
    "      -banner\n"
#ifndef SYSV
    "      -nosunview\n"
#endif	SYSV
    "      -sunview\n"
    "      -sunview_border_width [width in pixels]\n"
    "      -iobuffersize [size in Kb]\n"
    "      -sharedretainedpath [path]\n"
#if defined OVERSCAN
    "      -overscan [percent]\n"
    "      -oscanrect [Left Top Width Height]\n"
#endif
#if defined OWGX_OPTO_DAMAGE
    "      -nominexp\n"
#endif
#ifdef GPROF_HOOKS
    "      -gprofinit\n"
#endif
    "";

static char *devspec_usage_message =
    "    devspec:\n"
    "      [-dev framebuffer | -nodev"
#if defined NEWSPLATE
    " | -recorddev"
#endif
    "]\n"
#if defined NEWSPLATE && defined DEBUG
    "      -recordscreen\n"
#endif
    "";

static char *deviceopt_usage_message =
    "    deviceoptions:\n"
    "      [ left | right | top | bottom | pos x y]\n"
    "      staticvis\n"
    "      grayvis\n"
    "      directvis\n"
#ifdef PRIVATE
    "      nifp\n"
#endif
    "      defdepth [depth]\n"
    "\n";

static char *initstr = "						\
	[								\
		(NeWS/init.ps)						\
		($HOME/NeWS/init.ps)					\
		($OPENWINHOME/etc/NeWS/init.ps)				\
	] {								\
		{ (r) file } stopped {					\
			pop pop						\
		} {							\
			cvx exec					\
			quit						\
		} ifelse						\
	} forall							\
	(xnews: couldn't find init.ps - Exiting\n) print		\
";


#ifdef DEBUG

/*
 * Supports server-specific assert functions (see assert_defs.h):
 *
 * assert(expr)		: abort if expr not true 
 * errorif(expr)	: abort if expr true
 * badarg(expr)		: abort if expr true
 * warningif(expr)	: warning if expr true
 */

/*
 * assert and abort
 */

int
assert_abort(type, x, exprstring, filename, lineno)
    int type, x, lineno;
    char *exprstring, *filename;
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_FAILED:  typestring = "Assertion failed"; break;
	    case ASSERT_ERRORIF: typestring = "Error";            break;
	    case ASSERT_BADARG:  typestring = "Bad argument";     break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)osi_server_shutdown(SHUTDOWN_ABORT, buf, "assert_abort");
    }
    return(0);
}

/*
 * assert and continue
 */

int
assert_cont(type, x, exprstring, filename, lineno)
    int type, x, lineno;
    char *exprstring, *filename;
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_WARNINGIF: typestring = "Warning"; break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)osi_server_message(MESSAGE_WARNING, buf, "assert_cont");
    }
    return(0);
}

#endif /* DEBUG */

void
usage()
{
	osi_server_message(MESSAGE_INFO, server_usage_message, servername);
	osi_server_message(MESSAGE_INFO, serveropt_usage_message);
	osi_server_message(MESSAGE_INFO, devspec_usage_message);
	osi_server_message(MESSAGE_INFO, deviceopt_usage_message);

	osi_server_shutdown(SHUTDOWN_FATAL, "Incorrect command line argument",
			"libnucleus/main.c: usage()");
	exit(1);
}


/*VARARGS1*/
void
Usage(const char *s)
{
    osi_server_message(MESSAGE_ERROR, "%s: %s\n", servername, s);
    usage();
}


void
ProcessCommandLine(argc, argv)
    int         argc;
    char       *argv[];
{
    int         i,
                j;
    char overlay_grid[2 * MAXSCREENS - 1][2 * MAXSCREENS - 1];
    int check_overlay_grid;
    extern char *strrchr();
    unsigned char *p;

    escape_sequence[ESCAPE_FLAG] = FALSE;
    serverpath = argv[0];
    if ((servername = strrchr(serverpath, '/')) == NULL)
	servername = serverpath;
    else
	servername++;

#ifdef	OVERSCAN
    /* Read EEPRom for OverScan setting */
    {
	int	getNVpropval();
	char	tStr[80];

	if (getNVpropval(OSCAN_PROPNAME, tStr))
	  oscan_size = DFLT_OSCAN_SHRINK;
    }

#endif	OVERSCAN
    screens = -1;
    if ((defaultframebuffer = getenv("FRAMEBUFFER")) == NULL)
	defaultframebuffer = "/dev/fb";
    framebuffers[0] = NULL;
    memset(static_defvis, 0, sizeof(static_defvis));
    framepos[0] = ABS;
    frameabs[0].x = 0;
    frameabs[0].y = 0;
    connection_number = 0;
    nobanner = TRUE;
    nodev = FALSE;
#ifdef NEWSPLATE
    recorddev = FALSE;
#ifdef DEBUG
    recordscreen = FALSE;
#endif /* DEBUG */
#endif /* NEWSPLATE */
    check_overlay_grid = TRUE;

/* REMIND - Jupiter/SunOS5.0 should NOT UseSunwindow=1 as a default! */
    UseSunwindow = 1;	/* use sunwindows input by default */

    for (i = 0; i < MAXSCREENS; i++)
        default_depth[i] = DEFDEPTH_UNSPECIFIED;

    for (i = 1; i < argc; i++) {
	register char *s = argv[i];
	register int n = strlen(s);

	if (s[0] == ':') {
	    if (s[1] >= '0' && s[1] <= '9')
		connection_number = atoi(&s[1]);
	    else
		Usage(":[display] needs a display number (default is :0).");
	} else if (!strncmp("-help", s, n)) {
	    osi_server_message(MESSAGE_INFO, server_usage_message, servername);
	    osi_server_message(MESSAGE_INFO, serveropt_usage_message);
	    osi_server_message(MESSAGE_INFO, devspec_usage_message);
	    osi_server_message(MESSAGE_INFO, deviceopt_usage_message);
	    exit(0);
#ifdef GPROF_HOOKS
	} else if (!strncmp("-gprofinit", s, n)) {
            moncontrol(1);
#endif
	} else if (!strncmp("-init", s, n)) {
	    if (++i < argc)
		initstr = argv[i];
	    else
		Usage("-init needs some NeWS code as an operand.");
	} else if (!strncmp("-smoothscrollymax", s, n)) {
	    extern int smoothy_max;

	    if (++i < argc)
		smoothy_max = atoi(argv[i]);
	    else
		Usage("smoothscrollymax needs an operand.");
	} else if (!strncmp("-cubesize", s, n)) {
	    const char *cubemessage =
			"-cubesize needs [large | small] as an operand.";
	    if (++i < argc) {
		if (!strncmp("small", argv[i], strlen(argv[i])))
		    cube_small = 1;
		else if (!strncmp("large", argv[i], strlen(argv[i])))
		    cube_small = 0;
		else
		    Usage(cubemessage);
	    } else
		Usage(cubemessage);
	} else if (!strcmp(argv[i], "-favorstatic")) {
		favor_news_cube = 1;
	} else if (!strncmp("-defeateventsecurity", s, n)) {
	    disableSynthetic = TRUE;
	} else if (!strncmp("-fromxdm", s, n)) {
	    FromXDM = TRUE;
	} else if (!strncmp("-auth", s, n)) {
	    if (++i < argc)
		InitAuthorizations(argv[i]);
	    else
	  Usage("-auth needs a filename operand.  See mkcookie for details.");
#ifdef OVERSCAN
	} else if (!strncmp("-overscan", s, n)) {
	    /*
	     * OverScan Mode Option
	     */
	    /* -overscan # : set overscan shrinkage to # % */
	    /* -overscan -#: set overscan shrinkage to default */
	    /* -overscan 0 : turn overscan off */
	    if (++i < argc) {
		int         shrink = atoi(argv[i]);
		if (shrink < 0)
		    oscan_size = DFLT_OSCAN_SHRINK;
		else if (shrink < 100)
		    oscan_size = shrink;
		else
		    Usage("overscan shrinkage too large [0..99].");
	    } else
		Usage("-overscan needs an operand.");
	} else if (!strncmp("-oscanrect", s, n)) {
	    /* Rect Option		       */
	    /* -oscanrect L T W H : set display size */
	    if (i + 4 < argc) {
		sscanf(argv[++i], "%d", &(oscan_rect.rLeft));
		sscanf(argv[++i], "%d", &(oscan_rect.rTop));
		sscanf(argv[++i], "%d", &(oscan_rect.rWidth));
		sscanf(argv[++i], "%d", &(oscan_rect.rHeight));
	    } else
	      Usage("-oscanrect needs 4 operands (Left, Top, Width & Height).");
#endif	OVERSCAN
	} else if (!strncmp("-dev", s, n)) {
	    if (++i < argc) {
		screens++;
		if (screens == MAXSCREENS) {
		    osi_server_message(MESSAGE_ERROR,"Too many devices.  A maximum of %d screens are supported.\n",
			   MAXSCREENS);
		    usage();
		}
		framebuffers[screens] = argv[i];
		if (screens > 0)
		    framepos[screens] = RIGHT;
		for (j = 0; j < screens; j++) {
		    if (!strcmp(framebuffers[j], argv[i])) {
			osi_server_message(MESSAGE_ERROR,"Duplicate device.  You already specified %s.\n",
			       argv[i]);
			usage();
		    }
		}
		for (++i; i < argc; i++) {
		    s = argv[i];
		    n = strlen(s);
		    if (s[0] == '-' || s[0] == ':') {
			--i;	/* rewind for outer loop */
			break;
		    }
		    if (!strncmp("grayvis", s, n)) {
			grayscale[screens] = 1;
		    } else if (!strncmp("staticvis", s, n)) {
			static_defvis[screens] = 1;
		    } else if (!strncmp("directvis", s, n)) {
			direct_defvis[screens] = 1;
		    } else if (!strncmp("nifp", s, n)) {
			news_inherit_from_parent[screens] = 1;
		    } else if (!strncmp("defdepth", s, n)) {
			if (i + 1 < argc) 
			    default_depth[screens] = atoi(argv[++i]);
			else
			    Usage("defdepth requires an operand.");
		    } else if (!strncmp("left", s, n)) {
			framepos[screens] = LEFT;
		    } else if (!strncmp("right", s, n)) {
			framepos[screens] = RIGHT;
		    } else if (!strncmp("top", s, n)) {
			framepos[screens] = TOP;
		    } else if (!strncmp("bottom", s, n)) {
			framepos[screens] = BOTTOM;
		    } else if (!strncmp("pos", s, n)) {
			check_overlay_grid = FALSE;
			if (i + 2 < argc) {
			    framepos[screens] = ABS;
			    frameabs[screens].x = atoi(argv[i + 1]);
			    frameabs[screens].y = atoi(argv[i + 2]);
			    i += 2;
			} else
			    Usage("pos needs two operands (X and Y).");
		    } else {
			osi_server_message(MESSAGE_ERROR, "Unknown device option \"%s\".", s);
			usage();
		    }
		}
	    } else
		Usage("-dev needs a framebuffer device name as an operand.");
	} else if (!strncmp("-nodev", s, n)) {
	    nodev = TRUE;
#ifdef NEWSPLATE
        } else if (!strncmp("-recorddev", s, n)) {
	    recorddev = TRUE;
#ifdef DEBUG
        } else if (!strncmp("-recordscreen", s, n)) {
	    recordscreen = TRUE;
#endif /* DEBUG */
#endif /* NEWSPLATE */
	} else if (!strncmp("-nobanner", s, n)) {
            nobanner = -1;
	} else if (!strncmp("-banner", s, n)) {
            nobanner = FALSE;
#ifdef AUDIOHOME
	} else if (!strncmp("-bellfile", s, n)) {
	    const char *bellmessage = "-bellfile needs an audio filename as an operand.";
	    if (++i < argc) {
		if (!osi_setbellfile(argv[i], TRUE))
		    Usage(bellmessage);
	    } else
		Usage(bellmessage);
#endif
#ifdef OWGX_OPTO_DAMAGE
	} else if (!strncmp("-nominexp", s, n)) {		
	    minimize_exposure = 0;
#endif /* OWGX_OPTO_DAMAGE */
#ifndef	SYSV
	} else if (!strncmp("-nosunview", s, n)) {		
	    UseSunwindow = 0;
#endif	SYSV
	} else if (!strncmp("-sunview", s, n)) {		
	    UseSunwindow = 1;
	} else if (!strncmp("-sunview_border_width", s, n)) {
	    if (++i < argc)
		sun_cursor_zone = (short)atoi(argv[i]);
	    else
		Usage("-sunview_border_width needs a width in the range of [0-1024].");
	} else if (!strncmp("-iobuffersize", s, n)) {
	    if (++i < argc) {
		io_buf_size = (unsigned int) atoi(argv[i]);
		if (io_buf_size > 1024) {
		    Usage("-iobuffersize: unreasonably large buffer size.  Pick something smaller than 1024.");
		}
	    } else
		Usage("-iobuffersize needs a buffer size in Kbytes [0-1024]");
	} else if (!strncmp("-sharedretainedpath", s, n)) {
	    if (++i < argc) {
		sh_shared_retained_path = argv[i];
	    } else
		Usage("-sharedretainedpath needs a file system path");
	} else if (!strncmp("-fp", s, n)) {
	    if (++i < argc) {
		defaultFontPath = (unsigned char *)argv[i];
		p = defaultFontPath;
		while (*p) {
		    if (*p == ',') *p = ':';
		    p++;
		}
	    } else
		Usage("-fp needs a list of comma-separated file system paths");
        } else if (!strncmp("-escape", s, n )) {
            escape_sequence[ESCAPE_FLAG] = TRUE;
	} else {
	    osi_server_message(MESSAGE_ERROR,"unknown argument '%s'\n",argv[i]);
	    usage();
	}
    }
    if (nodev && screens >= 0) {
	Usage("-nodev and -dev conflict - Please use only one\n");
    }
#ifdef NEWSPLATE
    if (recorddev && (nodev || (screens >= 0))) {
	Usage("-recorddev, -nodev and -dev conflict - Please use only one\n");
    }
#ifdef DEBUG
/* for debugging, I need to have a screen framebuffer to look at. */
    if (recordscreen) {
	screens = 0;
	framebuffers[screens] = "recordframebuffer";
	screens++;
	framebuffers[screens] = defaultframebuffer;
    }
#endif /* DEBUG */
    if ( !recorddev && !nodev && screens == -1) {
#else
    if ( !nodev && screens == -1) {
#endif /* NEWSPLATE */
	screens = 0;
	framebuffers[screens] = defaultframebuffer;
    }

    /*
     * Make sure the user hasn't put two framebuffers over the
     * top of one another.
     */
    if (check_overlay_grid) {
	int x,y;
	x = y = MAXSCREENS - 1;
	memset(overlay_grid, '\0', sizeof(overlay_grid));
	for (i = 0; i <= screens; i++) {
	    switch (framepos[i]) {
		case LEFT:	x--;		break;
		case RIGHT:	x++;		break;
		case TOP:	y++;		break;
		case BOTTOM:	y--;		break;
		case ABS:	assert(i == 0); break;
	    }
	    if (overlay_grid[x][y])
		Usage("-dev specifies two framebuffers at the same location");
	    overlay_grid[x][y] = TRUE;
	}
    }

#ifdef OVERSCAN
#ifdef NEWSPLATE
    if (nodev || recorddev) {
#else
    if (nodev) {
#endif /* NEWSPLATE */
	oscan_size = 0;
    }
    framebuffer = framebuffers[0];
#endif
    sh_shared_retained_port = connection_number;
}

static void
runPostScript()
{
    register struct execution_environment *ee;

    apply_initialization();

    ee = create_process();

    ee->errordict = getref(&defaulterrordict);
    incref(ee->errordict);

    (void) pset_default_pool(current_pool = ee->private_pool);

    estack_p = string_exec;
    estack_cnt = 1;
    new_composite(ee->private_pool, &estack_ob1,
        string_type, strlen(initstr), initstr);
    adj_estack(1);

    ee->autobind = 1;
    ee->detail_desired = 1;

    ee->process_state = runnable_process;
    enqueue_runnable(ee, TRUE);

    /*
     * REMIND: this is a cheat.	 We could just decref this, but we really
     * don't want anything to happen to this process.  We want it to run, and
     * then go away, so we will just set the refcount to zero (ie. it should
     * become 'dead', not 'zombie' when it quits.  This is the only process
     * that will ever need to have this hackery done to it (and only because
     * it is a bootstrap process).
     */

    ee->refcount = 0;
}

main(argc, argv)
    int         argc;
    char       *argv[];
{
#ifdef GPROF_HOOKS
    moncontrol(0);
#endif
    osi_server_is_running(0);	/* messages to stderr */
    ProcessCommandLine(argc, argv);

    server_pool = new_pool((Pool *) NULL, 0, srvr_pool_name);
    (void) pset_default_pool(current_pool = server_pool);
    MA_family(interpreter_family, num_accounting_types, "interpreter data");
    MA_describe(interpreter_family, name_data, "PS name");
    MA_describe(interpreter_family, name_overhead, "PS name overhead");
    MA_describe(interpreter_family, name_hash, "PS name hash table");
    MA_describe(interpreter_family, estack_data, "process execution stack");
    MA_describe(interpreter_family, ostack_data, "process operand stack");
    MA_describe(interpreter_family, dstack_data, "process dictionary stack");
    MA_describe(interpreter_family, parse_buffer, "PS parsing buffer");
    MA_describe(interpreter_family, interest_backptr, "interest back pointer list");
    MA_describe(interpreter_family, save_set, "save/restore record");
    MA_describe(interpreter_family, event_cons_cell, "interest cons cell");
    MA_describe(interpreter_family, x_resource, "x resource data base item");
    MA_describe(interpreter_family, x_resource_overhead, "x resource data base overhead");
    MA_describe(interpreter_family, x_property, "x property data");
    MA_describe(interpreter_family, x_atom, "x atom data");
    MA_describe(interpreter_family, x_window_optional,"x window optional data");
    MA_describe(interpreter_family, x_io_buffer,"x client io buffer");
    MA_describe(interpreter_family, x_client,"x client data");

    init_environ();

    runPostScript();
    RunScheduler();
}

initialize_main()
{
}


dno_ps_main(NeWSPackage)
    DICT *NeWSPackage;
{
    struct object obj;

    /* 
     * Some command line arguments that need to be communicated to
     * the PostScript code.
     */
    set_integer_object(&obj, connection_number);
    define_object(NeWSPackage, "ConnectionNumber", obj);

    if (nobanner == -1)
       clear_object(&obj);
    else
       set_boolean_object(&obj, nobanner);
    define_object(NeWSPackage, "NoBanner?", obj);
}


initialize_devices()
{
    int i;
    struct object obj;
    struct object devname;
    struct corpus *rootcanvases;
    DICT *devicedict;
    char *dev;
    enum error_type err;
    int x, y;
    int lastwidth, lastheight;
    RCANVAS cv;


    /*
     * Now initialize all devices.  This entails:
     *
     *	- build the /rootcanvases array
     *	- build devicedict
     *	- initialize framebuffers
     *	- initialize input devices
     */
    rootcanvases = new_composite(server_pool,
	&rootcanvases_obj, array_type, screens + 1, NULL);
    devicedict = (DICT *) new_composite(server_pool,
	&devicedict_obj, dictionary_type, 10000, NULL);

    /*
     * If the user has choosen -nodev on the command line, punt
     */
    if (nodev)
	return;

#ifdef NEWSPLATE
    /* 
     * If the user has chosen -recorddev, create the "recording
     * device" but none of the input devices.
     */
    if (recorddev) {
	extern 	short IN_RECORDING_MODE;

	IN_RECORDING_MODE = 1;
	err = createframebuffer(&obj, "recordframebuffer");
	if (err != no_error_code) {
	    Usage("Error creating recordframebuffer\n");
	}
	/* define the canvas into devicedict and rootcanvases */
	define_object(devicedict, "recordframebuffer", obj);
	rootcanvases->corpus.array.objects[0] = obj;
	object_incref(&obj);
	return;
	}
#endif /* NEWSPLATE */

    /*
     * Now initialize all framebuffer devices.  This entails:
     *
     *	- create the device
     *	- add the framebuffer to devicedict and rootcanvases
     *	- position the canvas on the global root
     */
    x = y = 0;
    lastwidth = lastheight = 0;
    for (i = 0; i <= screens; i++) {
	/* Create the device */
	if (osi_isscreen(framebuffers[i])) {
	    err = createframebuffer(&obj, framebuffers[i]);
	    if (err != no_error_code) {
		osi_server_message(MESSAGE_ERROR,"Error creating framebuffer (%s)\n", framebuffers[i]);
		usage();
	    }
	} else {
	    osi_server_message(MESSAGE_ERROR,"Illegal framebuffer name (%s)\n", framebuffers[i]);
	    usage();
	}

	/* define the canvas into devicedict and rootcanvases */
	define_object(devicedict, framebuffers[i], obj);
	rootcanvases->corpus.array.objects[i] = obj;
	object_incref(&obj);

	/* position the framebuffer */
	cv = rcv_ref(obj);
	switch (framepos[i]) {
	    case LEFT:
		x -= canvas_get_width(cv);
		break;
	    case RIGHT:
		x += lastwidth;
		break;
	    case TOP:
		y += lastheight;
		break;
	    case BOTTOM:
		y -= canvas_get_height(cv);
		break;
	    case ABS:
		x = frameabs[i].x;
		y = frameabs[i].y;
		break;
	}
#ifdef NEWSPLATE
#ifdef DEBUG
/* don't reposition, recordframebuffer should start at 0,0 */
	if (!(recordscreen))
#endif /* DEBUG */
#endif /*NEWSPLATE*/
	  cv_movecanvas(cv, cv, (float) x, (float) y);
	lastwidth = canvas_get_width(cv);
	lastheight = canvas_get_height(cv);
    }

    /*
     * Now initialize all input system devices.
     *
     * As in init.ps, this is currently hardwired to /dev/kbd and /dev/mouse
     * This needs to be cleaned up when we support arbitrary devices.
     */

    dev = "/dev/kbd";
    err = createkbdenv(&obj, dev);
    if (err != no_error_code) {
	Usage("Error initializing the keyboard device: /dev/kbd\n");
    }
    define_object(devicedict, dev, obj);

    dev = "/dev/mouse";
    err = createmouseenv(&obj, dev);
    if (err != no_error_code) {
	Usage("Error initializing the mouse device: /dev/mouse\n");
    }
    define_object(devicedict, dev, obj);

    osi_startkeyboardandmouse();

    osi_server_is_running(1);	/* messages may be redirected from stderr */

    return;
}


dno_ps_devices(NeWSPackage)
    DICT *NeWSPackage;
{
    define_object(NeWSPackage, "rootcanvases", rootcanvases_obj);
    define_object(NeWSPackage, "devicedict", devicedict_obj);
}


init_environ()
{
    char *osi_getenv();

    /* Initialize server globals which are pulled from user environment. */

    if (openwinhome == 0
	&& (openwinhome = osi_getenv("OPENWINHOME")) == 0) {
#ifdef DEFAULTOPENWINHOME
	register char *buf;
	/* DEFAULTOPENWINHOME is defined in Master.cfg */
	/*
	 * ifdef is to make lint happy.
	 * we aren't passing enough flags to lint.
	 */
	openwinhome = DEFAULTOPENWINHOME;
   	buf = (char *) palloc(server_pool, (strlen(openwinhome) + 13));
        (void) sprintf(buf, "OPENWINHOME=%s", openwinhome);
        if (putenv(buf) != 0)
            osi_server_message(MESSAGE_ERROR,"putenv(%s) failed: %m", buf);
#endif /* DEFAULTOPENWINHOME */
    }
}
