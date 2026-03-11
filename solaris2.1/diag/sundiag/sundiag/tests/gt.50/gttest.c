#ifndef lint
static  char sccsid[] = "@(#)gttest.c 1.36 92/10/26 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc. *
 */

/**********************************************************************/
/* Include files */
/**********************************************************************/

#include <stdio.h>


#ifdef SVR4
#define _NO_LONGLONG
#include <sys/fbio.h>
#include <sys/filio.h>
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#include <sun/fbio.h>
#include <sys/ioctl.h>
#endif

#include <sys/fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/timeb.h>
#include <signal.h>
#include <dirent.h>

        /* Shapes stuff */
#include <shapes.h>

        /* Sundiag stuff */
#include <sdrtns.h>
#include <libonline.h>

        /* GT Sundiag */
#include <gttest.h>
#include <errmsg.h>
#include <gt.h>	/* includes c_varieties.h, server/osi.h, gtreg.h, gt planes */

#define NUM_HARD 5
#define LIGHTPEN_TEST 0x100000

/**********************************************************************/
/* External variables */
/**********************************************************************/

#ifndef SVR4
extern
char			*sprintf();
#endif SVR4

extern
struct test		subtests[];

extern
char			*routine_msg,
			*routine_msg1,
			*routine_msg2,
			*routine_msg3,
			*routine_msg4,
			*test_usage_msg;

/**********************************************************************/
/*  Global variables */
/**********************************************************************/

char			*program_name;
char			testdata_filename[MAXNAMLEN];
char			device_buffer[DEVICE_NAME_SIZE];
int			chksum_gen = 0;	/* flag for test images */
int			test_debug = 0;	/* debug mode */
int			use_random = 1;
unsigned long           pattern = 0x55555555;
u_int			lock_screen = 1;	/* Enable window locking */
RASTER                  device_raster = (RASTER) NULL;

/**********************************************************************/
/* Static variables */
/**********************************************************************/

static
char	usage_msg[] = "";


static
char			textbuf[512];

static
int			sub = 0x7ffff,
			sl = 1,
			bl = 1;

static
char			status[512];

/* pointer of current subtest */
static
struct test		*tl = (struct test *)NULL;
 
/**********************************************************************/
void open_device_raster(envp)
/**********************************************************************/
char *envp[];
/* This function initializes shapes, opens the screen device and creates
   a screen raster called device_raster (a global variable which will be
   the parent of all other rasters created later). If there is
   an error, the program is terminated.  Therefore, there is no need to
   return an error message.  */
{

    extern char         *getenv();

    int hard_wid_bits, fd, i;
    char *widenv = "XNEWS_WID_PLANES";

    func_name = "open_device_raster";
    TRACE_IN

    fd = open(device_name, O_RDWR);
    if (fd < 0)
    {
        dump_status();
        (void)send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_OPEN, device_name);
    }
 
    /* The 10 WID planes can be allocated in any combination between
       hardware and software clipped.  This program only works when
       that split is at the default value, 5 */
    if (ioctl(fd, FB_GETWPART, &hard_wid_bits) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_GETWPART);
    }

    if (hard_wid_bits != 5)
    {
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_5HWWIDS);
    }
    if (((char *)getenv(widenv) != (char *) NULL) && (strcmp(getenv(widenv),"5") != 0))
    {
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_WID_ENV);
    }
 
    sh_init_shapes();
 
    device_raster = Create_Raster(RAS_SCREEN, (char *) device_name);
    if (device_raster == NULL)
    {
        dump_status();
        (void)send_message(HAWK_FATAL_ERROR, FATAL, ERROR_CREATE_RASTER, device_name);
    }

    TRACE_OUT
}
 
/**********************************************************************/
void close_device_raster()
/**********************************************************************/
/* This function closes the screen raster, the parent to all other
   Rasters */
{    
    int fd;
 
    func_name = "close_device_raster";
    TRACE_IN
     
    if (device_raster) Destroy_Raster(device_raster);
 
    TRACE_OUT
}

 
/**********************************************************************/
main (argc, argv, envp)
/**********************************************************************/
int argc;
char *argv[];
char *envp[];
{
    extern int process_test_args();
    extern int routine_usage();

#ifdef SVR4
    extern void sigalrm_handler();
    extern void sigterm_handler(int);
#else
    extern void sigalrm_handler();
    extern void sigterm_handler();
#endif SVR4


    program_name = argv[0];
    test_name = argv[0];
    device_name = FRAME_BUFFER_DEVICE_NAME;

    func_name = "main";
    TRACE_IN

    /* Start with test_init to enter sundiag environment */
    test_init(argc, argv, process_test_args, routine_usage, test_usage_msg);

    /* catch signal 14 due to bug ID  1058927 */
    /* Installing sigterm handler to catch device driver
     * signal when FE dies 
     */
#ifdef SVR4
    (void)sigset(SIGALRM, sigalrm_handler);
    (void)sigset(SIGTERM, sigterm_handler);
#else
    (void)signal(SIGALRM, sigalrm_handler);
    (void)signal(SIGTERM, sigterm_handler);
#endif SVR4


    /* Set up path to data file */
    (void)strcpy(testdata_filename, GTTEST_DATA);
    if (!file_exist(testdata_filename)) {
	(void)strcpy(testdata_filename, SUNDIAG_PATH);
	(void)strcat(testdata_filename, GTTEST_DATA);
	if (!file_exist(testdata_filename)) {
	    send_message(SKIP_ERROR, WARNING, GTTEST_DATA_MISSING, testdata_filename);
	}
    }

    open_device_raster(envp);
    /* Start test */
    (void)run_tests(sub, sl, bl);
    close_device_raster();

    /* Leave sundiag */
    test_end();
}

/**********************************************************************/
pmessage(inftext)
/**********************************************************************/
char *inftext;

{
    func_name = "pmessage";
    TRACE_IN

    if (verbose) {
	send_message(SKIP_ERROR, VERBOSE, inftext);
    }
    TRACE_OUT
}

/**********************************************************************/
error_report(errtxt)
/**********************************************************************/
char *errtxt;

{
    func_name = "error_report";
    TRACE_IN

    send_message(SKIP_ERROR, ERROR, "Error in %s test", tl->testname);
    send_message(HAWK_FATAL_ERROR, ERROR, errtxt);

    TRACE_OUT
}

/**********************************************************************/
fatal_error_exit(errtxt)
/**********************************************************************/
char *errtxt;
{
    func_name = "fatal_error_exit";
    TRACE_IN

    (void)clean_up();
    dump_status();
    send_message(HAWK_FATAL_ERROR, FATAL, errtxt);

    TRACE_OUT
}

/**********************************************************************/
clean_up()
/**********************************************************************/
{
    static int clean = 0;

    func_name = "clean_up";
    TRACE_IN

    if (clean) { /* prevent recursive calling of cleap_up */
        TRACE_OUT
	return;
    }

    clean = 1;
    (void)restore_fb();

    (void)unlock_desktop();

    if (exec_by_sundiag) {
	sleep(5);		/* allow user to hit stop button */
    }

    (void)close_hawk();

    TRACE_OUT
}
/**********************************************************************/
process_test_args(argv, arrcount)
/**********************************************************************/
char    **argv;
int     arrcount;
{
    char *cptr;
    func_name = "process_test_args";
    TRACE_IN

#ifdef SVR4
    if (strncmp(argv[arrcount], "D=", 2) == 0) {
      	if (strncmp(argv[arrcount], "D=gt0", 5) == 0)
       	    device_name = FRAME_BUFFER_DEVICE_NAME;
      	else {
            strcpy(device_buffer, ROOT_DEVICE_NAME);
            device_name = (char *)strcat(device_buffer, argv[arrcount]+2);
      	}
      	TRACE_OUT
      	return(TRUE);
#else
    if (strncmp(argv[arrcount], "D=", 2) == 0) {
	device_name = argv[arrcount]+2;
	TRACE_OUT
	return TRUE;
#endif SVR4
    } else if (strncmp(argv[arrcount], "S=", 2) == 0) {
	cptr = (char *)argv[arrcount]+2;
	if (*cptr++ == '0' && (*cptr == 'x' || *cptr == 'X')) {
	    sscanf(argv[arrcount]+4, "%X", &sub);
	} else {
	    sub = atoi(argv[arrcount]+2);
	    /* Lightpen no longer supported */
	    if (sub & LIGHTPEN_TEST) {
		TRACE_OUT
		return(FALSE);
	    }
	}
	if (sub == -1) {
	    sub = 0x7ffff;
	}
	TRACE_OUT
	return TRUE;
    } else if (strcmp(argv[arrcount], "L") == 0) {
        lock_screen = 0;
        TRACE_OUT
        return(TRUE);
    } else if (strncmp(argv[arrcount], "F=", 2) == 0) {
	sl = atoi(argv[arrcount]+2);
	TRACE_OUT
	return TRUE;
    } else if (strncmp(argv[arrcount], "B=", 2) == 0) {
	bl = atoi(argv[arrcount]+2);
	TRACE_OUT
	return TRUE;
    } else if (strncmp(argv[arrcount], "P=", 2) == 0) {
	switch(argv[arrcount][2]) {
         case '3' :
            pattern = 0x33333333;
	    use_random = 0;
            break;
         case '5' :
            pattern = 0x55555555;
	    use_random = 0;
            break;
         case '9' :
            pattern = 0x99999999;
	    use_random = 0;
            break;
         case 'r' :
	    use_random = 1;	/* default option */
            break;
         default :
	    TRACE_OUT
            return(FALSE);
        }
	TRACE_OUT
	return TRUE;
    } else if (strncmp(argv[arrcount], "write", 5) == 0) {
	chksum_gen = 1;
	TRACE_OUT
	return TRUE;
    } else if (strncmp(argv[arrcount], "debug", 5) == 0) {
	test_debug = 1;
	TRACE_OUT
	return TRUE;
    } else {
	TRACE_OUT
	return FALSE;
    }

}

/**********************************************************************/
routine_usage()
/**********************************************************************/
{
    
    func_name = "routine_usage";
    TRACE_IN

    send_message(SKIP_ERROR, CONSOLE, routine_msg, test_name);
    send_message(SKIP_ERROR, CONSOLE, routine_msg1);
    send_message(SKIP_ERROR, CONSOLE, routine_msg2);
    send_message(SKIP_ERROR, CONSOLE, routine_msg3);
    send_message(SKIP_ERROR, CONSOLE, routine_msg4);

    TRACE_OUT
}

/**********************************************************************/
run_tests(tconfig, flc, blc)
/**********************************************************************/
int tconfig; /* 0x7ffff */
int flc;     /* 1 */
int blc;     /* 1 */

{
    int it;
    int sc;
    int bc;
    int lock;
    char *errmsg;

    func_name = "run_tests";
    TRACE_IN

    lock = lock_desktop(device_name);

    for(bc = blc ; bc ; bc--) {
	for (tl = subtests, it = 1; tl ; tl = tl->nexttest, it *=2) {
	    if (it & tconfig) {
		for(sc = flc ; sc ; sc--) {

		    (void)sprintf(textbuf, "%s: ", tl->testname);
		    (void)strcat(textbuf, "started.\n");
		    pmessage(textbuf);

		    if (tl->acc_port) {
			/* Initialize accelerator port */
			if (!open_hawk()) {
			    sprintf(errmsg, DLXERR_SYSTEM_INITIALIZATION);
	 		    error_report(errmsg);
			}
		    }

		    errmsg = (tl->proc)();

		    if (errmsg) {
			error_report(errmsg);
		    } else {
		        (void)sprintf(textbuf, "%s: ", tl->testname);
			(void)strcat(textbuf, "OK.\n");
			pmessage(textbuf);
		    }

		}
	    }
	}
    }

    unlock_desktop();

    /* close system */
    (void)close_hawk();

    TRACE_OUT
}

/**********************************************************************/
file_exist(filename)
/**********************************************************************/
char *filename;
{

    FILE *fd;

    fd = fopen(filename, "r");
    if (fd == NULL) {
	return 0;
    } else {
	fclose(fd);
	return 1;
    }
}

/**********************************************************************/
dump_status()
/**********************************************************************/
{
    extern long time();
    extern char *ctime();
    extern char func_name_buf[];
    extern int trace_level;
    extern int trace;

    int i;
    int trace_save;
    int trace_level_save;

    if (tl) {
	send_message(SKIP_ERROR, CONSOLE, "Current Subtest: %s\n", tl->testname);
	send_message(SKIP_ERROR, ERROR, "Current Subtest: %s\n", tl->testname);
    }

    if (trace_level > 0) {
	send_message(SKIP_ERROR, CONSOLE, "Nested subroutines on trace stack (most recent call on top):\n");
	trace_save = trace;
	trace_level_save = trace_level;
	trace = 1;
    }
    while (trace_level > 0) {
	trace_after((char *)NULL);
    }
	trace = trace_save;
	trace_level = trace_level_save;

}


/**********************************************************************/
void sigalrm_handler()
/**********************************************************************/
{
    /* Why am I getting signal 14 here ??? */
    send_message(SKIP_ERROR, WARNING, "signal 14 (ALARM) error.\n");
    sleep(5);
}


#ifdef SVR4
void sigterm_handler(sig)
int sig;
#else
/**********************************************************************/
void sigterm_handler(sig, code, scp, addr)
/**********************************************************************/
/* If we get SIGTERM it means that the gt driver has detected that the FE
   has died, so we simply log this error to log files - see bugid 1072183 */

int sig;
int code;
struct sigcontext *scp;
char *addr;
#endif SVR4

{
    send_message(SKIP_ERROR, ERROR, "Error in %s test", tl->testname);
    send_message(SKIP_ERROR, ERROR, DLXERR_FE_TIMEOUT);
    exit(HAWK_FATAL_ERROR);	/* make sure we exit here */
}
