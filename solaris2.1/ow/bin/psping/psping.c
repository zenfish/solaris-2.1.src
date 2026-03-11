#ifndef lint
static char sccsid[] = "@(#)psping.c	1.0 (Sun) 1/28/91";
#endif

/* psping - NeWS Server version of ping:
**
**	compiles statistics on roundtrip packets to NeWS server
**      pings the NeWS server with typedprint/tagprint
**
**	Martha Zimet
**	29 January 1991
*/

#include <stdio.h>
#include <signal.h>
#include <sys/time.h>
#include <setjmp.h>
#include <sys/param.h>
#include <netdb.h>
#include <NeWS/psmacros.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/xv_xrect.h>
#include "psping_cps.h"

#define WIDTH 600
#define HEIGHT 675
#define DEFAULT_DISPLAY		":0.0"

static short iconImage[] = {
#include "psping.icon"
};
mpr_static(iconPixrect, 64, 64, 1, iconImage);

/* Format_version=1, Width=64, Height=64, Depth=1, Valid_bits_per_item=16
 */

int		seconds = 1; 
int		tmin = 999999;
int		tmax = 0;
int		tsum = 0;
int		niter = 0;
int 		triptime, v; 
struct timeval 	t0, t1;
static struct itimerval	value;
extern  	char *getenv();
extern		int gethostname();
char 		newsserver[128];
char    	host[128];
char		hostname[MAXHOSTNAMELEN +1];
char    	*ProgramName;
char       	*xdisplay = NULL;    
static  char	message_string[128];
struct hostent 	*hp;

Display		*dsp;
Frame		frame; 
Panel		panel;
Panel_item 	messageItem, startItem, stopItem, quitItem;

void		message(), startProc(), stopProc(), quitProc(), Usage(), ScanArgs(); 
struct hostent *HostName();
Notify_value	destroy_func(), itimer_func(); 
PSFILE          *psping_open_PostScript();

/*
** -----------------------------------------------------------------------
** destroy_func()		Interposing destroy function
** -----------------------------------------------------------------------
*/
Notify_value
destroy_func(client, status)
Destroy_status status;
{
  switch(status) {
	case DESTROY_CHECKING: 
		ps_flush_PostScript(); 
		exit(0);
		break;
  }
  return NOTIFY_DONE;  
} 
/*
**--------------------------------------------------------------------
** itimer_func - gathers psping stats on roundtrip to sever
**--------------------------------------------------------------------
*/
/*ARGSUSED*/
Notify_value
itimer_func()
{	
	v = niter;
	gettimeofday(&t0, (struct timezone *)0);
	/* defined in psping.cps - roundtrip to the server */
	ps_ping(v, &v); 
       	gettimeofday(&t1, (struct timezone *)0);
	niter++;
	t1.tv_sec -= t0.tv_sec;
	t1.tv_usec -= t0.tv_usec;
	if (t1.tv_usec < 0)
		t1.tv_sec--, t1.tv_usec += 1000000;

	triptime = t1.tv_sec*1000+(t1.tv_usec/1000);
	sprintf(message_string, "%s: received %d,  time = %d. ms", 
		host, v, triptime );
	message(message_string);

	tsum += triptime;
	if (triptime < tmin )
		tmin = triptime;
	if (triptime > tmax )
		tmax = triptime;
 
    return NOTIFY_DONE;
}

/*
** -----------------------------------------------------------------------
** message()		Updates the panel message string
** -----------------------------------------------------------------------
*/
void
message(s)
char	*s;
{
	xv_set(messageItem,
		PANEL_LABEL_STRING, s,
		0);
}

/*
** -----------------------------------------------------------------------
** startProc()		Notify proc for startItem button
** -----------------------------------------------------------------------
*/
void
startProc(item, event)
Panel_item 	item;
Event 		*event;
{

/* Interval is amount of time between calls of the proc. */

	value.it_interval.tv_usec=0;
	value.it_interval.tv_sec=seconds;

/* Value is how long to wait before calling it the first time. */

	value.it_value.tv_usec=0;
	value.it_value.tv_sec=1;

	notify_set_itimer_func(frame, itimer_func, ITIMER_REAL, &value, 0);

}
/*
** -----------------------------------------------------------------------
** stopProc()		Notify proc for stopItem button
** -----------------------------------------------------------------------
*/
void
stopProc(item, event)
Panel_item 	item;
Event 		*event;
{
	if (niter) {
		sprintf(message_string, 
		    "%s statistics: %d messages, round-trip (ms) min/avg/max = %d/%d/%d",			
			host,
			niter, 
			tmin,
			tsum / niter,
			tmax );
		message(message_string);
        } else {
		sprintf(message_string, "%s statistics: %d messages", 
			host, niter);
		message(message_string);
        } 

	/* turn off timer -- reset vars */

        notify_set_itimer_func(frame, NOTIFY_FUNC_NULL,
            ITIMER_REAL, NULL, NULL);

	niter = 0; 
	tmax = 0;
	tsum = 0;
	niter = 0;
}

/*
** -----------------------------------------------------------------------
** quitProc()		Notify proc for quitItem button
** -----------------------------------------------------------------------
*/
void
quitProc(item, event)
Panel_item 	item;
Event 		*event;
{
	if (xv_destroy_safe(frame) == XV_OK)	
	    exit(0);   
}

/*
** -----------------------------------------------------------------------
** main()		The Big Cheese
** -----------------------------------------------------------------------
*/

main(argc, argv)
	int argc;
	char *argv[];
{
	
    	u_int       	port;
	char		*auth;
	
    	ProgramName = argv[0];
        if (argc == 1) {
	   Usage();
        } 
	if(!(strcmp(argv[1], "usage")) || !(strcmp(argv[1], "-usage")) ) {
	    Usage();
        }
	strcpy(hostname, argv[1]);
	ScanArgs(argc, argv);

	if(xdisplay == NULL)
	    xdisplay = getenv("DISPLAY");
	if(xdisplay == NULL)
	    xdisplay =  DEFAULT_DISPLAY;
	    
	if (XOpenDisplay(xdisplay) == NULL) {
                psio_fprintf(psio_stderr, "%s: Cannot open X display: %s\n", 
		    ProgramName, xdisplay);
		exit(1); 
         } 
	 
        hp = HostName(strcpy(host, hostname) );
    	port += 2000; 
    	sprintf(newsserver, "%lu.%u;%s\n",
	    ntohl(*(u_long *) hp->h_addr), port, host);

    	/* psio_fprintf(psio_stderr, "%s connections:\n\tX:\t%s\n\tNeWS:\t%s\n",
	 *	ProgramName, xdisplay, newsserver);
	 */
        if (psping_open_PostScript() == 0) {
             psio_fprintf(psio_stderr, "%s: Cannot contact NeWS server: %s\n", 
	    	ProgramName, newsserver);
            exit(1);
        } 
        /* Try to read PostScript tag back from the server */
	ps_init(); 
	ps_flush_PostScript();
	if(psio_eof(PostScriptInput) ) {
            psio_fprintf(psio_stderr, "%s: Network access denied by: %s\n", 
		ProgramName, newsserver); 
	    exit(1); 
	}
         		
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);
	
     	frame = xv_create(NULL, FRAME, 
		FRAME_LABEL, "psping", 
                FRAME_ICON, icon_create(ICON_IMAGE, &iconPixrect, 0), 
		NULL);

        notify_interpose_destroy_func(frame, destroy_func);

	panel = window_create(frame, 	PANEL, 
                OPENWIN_SHOW_BORDERS, 	TRUE,
		WIN_ROW_GAP,		25,
		WIN_COLUMN_GAP,		50, 
		NULL); 

	startItem = xv_create(panel, PANEL_BUTTON,
		XV_X,			xv_col(panel, 0),
		XV_Y,			xv_row(panel, 0),
		PANEL_LABEL_STRING, 	"Start ",
		PANEL_NOTIFY_PROC, 	startProc,
	0);

	stopItem = xv_create(panel, PANEL_BUTTON,
		XV_X,			xv_col(panel, 1),
		XV_Y,			xv_row(panel, 0),
		PANEL_LABEL_STRING, 	"Stop",
		PANEL_NOTIFY_PROC, 	stopProc,
	0);

	quitItem = xv_create(panel, PANEL_BUTTON,
		XV_X,			xv_col(panel, 9),
		XV_Y,			xv_row(panel, 0),
		PANEL_LABEL_STRING, 	"Quit",
		PANEL_NOTIFY_PROC, 	quitProc,
	0);

	messageItem = xv_create(panel, PANEL_MESSAGE,
		PANEL_ITEM_X,		xv_cols(panel,1),
		PANEL_ITEM_Y,		xv_rows(panel,1),
		PANEL_LABEL_BOLD,	TRUE, 
		PANEL_LABEL_STRING,	"", 
		0);

	window_fit_height(panel); 
	window_fit_width(panel);
	xv_set(panel, WIN_HEIGHT, (int)xv_get(panel, WIN_HEIGHT), NULL);
	xv_set(panel, WIN_WIDTH, WIDTH, NULL);  
        
	sprintf(message_string, "NeWS connection: \t%s", newsserver);
	message(message_string);

        window_fit(frame);
        window_main_loop(frame);
}

static void Usage ()
{
    static char *options[] = {
"",
"    [-display host:dpy]         	display application on `host:dpy'",
"    [-sleep seconds]            	sleep `seconds' between pings",
"    [-usage]            		print help information",
"",
NULL};

    char **cpp;
    psio_fprintf(psio_stderr, "Usage:  %s hostname [-options]  \n\n",
             ProgramName);  
    psio_fprintf(psio_stderr, "where options include:\n");
    for (cpp = options; *cpp; cpp++) {
        psio_fprintf(psio_stderr, "%s\n", *cpp);
    }

    exit (0);
    /* NOTREACHED */
}

void
ScanArgs(argc, argv)
    int         argc;
    char       *argv[];
{
    int         i, n;
    char       *s;

    for (i = 2; i < argc; i++) {
        s = argv[i];
        n = strlen(s);
        if (!strncmp("-display", s, n)) {
            if (++i >= argc)
                Usage();
            xdisplay = argv[i];
	    xdisplay = XDisplayName( xdisplay );
 	    if (XOpenDisplay(xdisplay) == NULL) {
                psio_fprintf(psio_stderr, "%s: Cannot open X display: %s\n", 
		ProgramName, xdisplay);
		exit(1);  
	    } 
 	} else if (!strncmp("-sleep", s, n)) {
            if (++i >= argc)
                Usage();
            seconds = atoi(argv[i]);
        } else if (!strncmp("-help", s, n)) {
            Usage();
	   exit(0); 
        } else {
	    psio_fprintf(psio_stderr, "%s: Illegal switch `%s'\n", 
		ProgramName, s);	
            Usage(); 
        }
    }  
}

struct hostent *HostName(name)
char *name;
{
   struct hostent *HostEntry;
   
    HostEntry = gethostbyname(name);
    if (HostEntry == NULL) { 
      	psio_fprintf(psio_stderr, "Cannot connect to network host: %s\n", name);
	exit(1);
     } else {
  	return(HostEntry);
    }
}

PSFILE *
psping_open_PostScript()
{
    extern PSFILE *ps_open_server();

    if (PostScriptInput == 0) {
	PostScriptInput = ps_open_server(newsserver);

	if (PostScriptInput != 0)
	    PostScript = psio_getassoc(PostScriptInput);
    }

    return (PostScriptInput);
}
