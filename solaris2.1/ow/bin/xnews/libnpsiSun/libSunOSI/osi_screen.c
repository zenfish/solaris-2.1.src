#ident "@(#)osi_screen.c	1.34 92/01/27 LIBSUNOSI SMI"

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

#include <stdio.h>
#include <dlfcn.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <netdb.h>
#include <sys/time.h>
#include <sys/signal.h>
#include <values.h>
#include <ctype.h>
#include <cscript/cscript.h>
#include <cscript/cs_screene.h>

#if defined(SYSV) && defined(sun)
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>

#include <fcntl.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>

#include <sys/ttycom.h>
#endif

#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

#include <npsiSun/sunosi.h>
#include <npsiSun/dlutil.h>

#define LINE_LENGTH 256
static fract       scene_clipping_matrix[3][2];
int                neighbor[SCR_POSITIONS];
RCANVAS            GlobalRoot;
int                news_pid;		/* process id of NeWS server */
short              sun_cursor_zone = 11;
					/* - Zone around any SunWindow -
    				 	* 16 is safest, but 11 is pragmatic.
				 	* The 11 comes from 16 (max cursor
				 	* height) minus 5 (tool border width)
				 	*/
char               my_hostname[40];
struct hostent    *hlist_pntr;
extern int         host_cache_next;
struct hosts_entry hosts_cache[MAX_ENTRIES];

int  UseSunwindow;
#ifdef SYSV
char *SunwindowSharedLib = "libSunWIN.so.1";
char *EvqSharedLib       = "libSunEVQ.so.1";
#else
char *SunwindowSharedLib = "libSunWIN.so.1.0";
char *EvqSharedLib       = "libSunEVQ.so.1.0";
#endif /* SYSV */

char	devtable[]       = "XNeWSDevTbl";

extern struct object    motion_keyword,
			but1_keyword,
			but2_keyword,
			but3_keyword,
			but4_keyword,
			but5_keyword,
			raw_motion_keyword,
			raw_but1_keyword,
			raw_but2_keyword,
			raw_but3_keyword,
			up_keyword,
			down_keyword,
			sunwindowenter,
			sunwindowexit;

/* routines that we'll dlsym in from our shared library */
void (*ringbell)();
int  (*svenv_get)();
void (*svenv_setserver)();
void (*lockdevice)();
void (*unlockdevice)();
void (*update_colors)();
void (*window_acquire)();
int  (*setscreenposition)();
void (*setmouseposition)();
int  (*setmstranslation)();
void (*startkbdandms)();
void (*enable_kbd_input)();
void (*enable_pick_input)();
void (*get_seg_info)();

void       load_drivers();
void       initialize_dynamic_libs();
extern int init_sunwin_library();
extern int init_sunevq_library();

extern char *getenv();
extern void reaper();
extern void SIGTERMHandler();
extern void SIGHUPHandler();
extern void CatastrophicSignalHandler();

extern int osi_getnamefromaddr();
extern int osi_getaddrfromname();


set_neighbors()
{
    int i, j, max_screens;
    int north, east, south, west;
    struct pos_struct  bourghs[10];
    REF cv;

    max_screens = 0;
    for(cv = GlobalRoot->topchild; !is_ref_zero(cv);
        cv = ((RCANVAS) entity_addr(cv))->prev) {
	bourghs[max_screens].x = cs_xrelpos(cv);
	bourghs[max_screens].y = cs_yrelpos(cv);
	bourghs[max_screens].fd = osprivate(cs_screeninfo(cv))->fd;
	max_screens++;
    }

    for (i = 0; i < max_screens; i++) {
   	north = east = south = west = -1;
	for (j = 0; j < SCR_POSITIONS; j++) {
	    neighbor[j] = -1;
	}
        j = 0;
	while (j < max_screens) {
	/*
	 * Skip this screen.
	 */
            if (i == j) {
                j++;
                continue;
            }
            /*
             * Figure out West / East Positions
             */
            if (bourghs[i].x < bourghs[j].x) {
		if (east != -1) {
		    if (bourghs[east].x > bourghs[j].x) {
			neighbor[SCR_EAST] = bourghs[j].fd;
			east = j;
	    	    }
		} else {
		    neighbor[SCR_EAST] = bourghs[j].fd;
		    east = j;
		}
            } else if (bourghs[i].x != bourghs[j].x) {
		if (west != -1) {
		    if (bourghs[j].x > bourghs[west].x) {
			neighbor[SCR_WEST] = bourghs[j].fd;
			west = j;
		    }
		} else {
		    neighbor[SCR_WEST] = bourghs[j].fd;
		    west = j;
		}
            }

            /*
             * Figure out North / South Positions
             */
            if (bourghs[i].y < bourghs[j].y) {
		if (north != -1) {
		    if (bourghs[j].y > bourghs[north].y) {
			neighbor[SCR_NORTH] = bourghs[j].fd;
			north = j;
		    }
		} else {
	            neighbor[SCR_NORTH] = bourghs[j].fd;
		    north = j;
		}
            } else if (bourghs[i].y != bourghs[j].y) {
		if (south != -1) {
		    if (bourghs[j].y < bourghs[south].y) {
			neighbor[SCR_SOUTH] = bourghs[j].fd;
			south = j;
		    }
		} else {
	            neighbor[SCR_SOUTH] = bourghs[j].fd;
		    south = j;
		}
            }
            j++;
	}
	if (bourghs[i].fd != -1) {
	    (*setscreenposition)(neighbor, &bourghs[i]);
	}
    }
}


void
init_scene_clipping_matrix()
{				/* {fracti(1), 0, 0, fracti(1), 0, 0} */
    fract *ptr = &scene_clipping_matrix[0][0];

    *ptr++ = fracti(1);
    *ptr++ = 0;
    *ptr++ = 0;
    *ptr++ = fracti(1);
    *ptr++ = 0;
    *ptr   = 0;
}


int
osi_isscreen(fn)
        char *fn;
{
	int fd;
	char name[SCR_NAMESIZE+1];
	struct fbtype fbt;
	char *sp, *dp, *ep;

	for (sp=fn, dp=name, ep=name+SCR_NAMESIZE; *sp && dp<ep; ) {
	    if (*sp == ' ' || *sp == '\t')
		break;
	    *dp++ = *sp++;
	}
	*dp = '\0';

	if (!strcmp(name, "nullframebuffer"))
	    return 1;

#ifdef NEWSPLATE
	if (!strcmp(name, "recordframebuffer"))
	    return 1;
#endif /* NEWSPLATE */

	if ((fd = open(name, O_RDONLY, 0)) >= 0) {
	    /* only framebuffers respond to this ioctl */
	    if (ioctl(fd, FBIOGTYPE, &fbt) >= 0) {
		(void) close(fd);
		return 1;
	    }
	    (void) close(fd);
	}    
 
	return 0;
}


void
osi_blankfb(name, blank)
    char *name;
    int blank;
{
    int fd;
    int command;

    fd = open(name, O_RDWR, 0);
    if (fd < 0) {
	osi_server_message(MESSAGE_WARNING, "osi_blankfb: %m");
	return;
    }

    if (blank)
	command = FBVIDEO_OFF;
    else
	command = FBVIDEO_ON;

    if (ioctl(fd, FBIOSVIDEO, &command) < 0) {
	osi_server_message(MESSAGE_WARNING, "osi_blankfb: %m");
    }
    (void) close(fd);
    return;
}



osi_initscreen(scr)
SCREENINFO scr;
{
    scr->ospriv = (char *) palloc(server_pool, sizeof(struct sunwin));
    bzero(scr->ospriv, sizeof(struct sunwin));
    osprivate(scr)->fd = -1;
}


/* will decide which driver to load based on UseSunwindow */
void
load_drivers()
{
  int status = 0;

    if (UseSunwindow) {
	/* jw -
		For 4.1.X, we can assume that sunwindows will always
		be there.  For future releases, add some conditional
		here.
	 */
	if (status == 0)
	    return;
	else {
	    osi_server_message(MESSAGE_ERROR, "Unable to access SunView system software.");
	    osi_server_message(MESSAGE_ERROR, "Either check your system\ninstallation or ");
	    osi_server_message(MESSAGE_ERROR, "specify the -nosunview option to openwindows.");
	    exit (1);
	}
    } 
#ifndef SYSV
    else {
    	status = system ("/usr/etc/modstat | egrep evq > /dev/null");
    	if (status == 0)
            return;
        else {
#ifdef DEBUG
            Printf ("loading evq module...\n");
#endif DEBUG
	    /* jw - changed `/bin/arch -k` to `/bin/uname -m` so as not
	       to use bcp in SVr4.  this has the unfortunate affect of
	       breaking the -nosunview option on SunOS 4.1 but works ok
	       on SunOS 4.1.1.
	     */
            status = system (
	      "loadmodule evqmod-`/bin/uname -m`.o evqload >/dev/null");
            if (status != 0) {
                osi_server_message(MESSAGE_ERROR, "Unable to load evq module.\n");
                osi_server_message(MESSAGE_ERROR, "Check your installation.\n");
		exit (1);
	    }

            /* check one last time! ... just to be sure */
            status = system ("/usr/etc/modstat | egrep evq > /dev/null");
            if (status != 0) {
                osi_server_message(MESSAGE_ERROR, "Unable to load evq module.\n");
                osi_server_message(MESSAGE_ERROR, "Check your installation.\n");
		exit (1);
	    }
        } /* else */
    } /* else */
#endif /* !SYSV */
}


void
initialize_dynamic_libs()
{
#ifdef USE_DYNAMIC_LOADING
  FILE *fp;
  void  (*init)();
  char filebuf[LINE_LENGTH];
  int  status;

    /* Initialize our core devices */
    InputDevice[InputDevCount].dlhandle = NULL;

    if (UseSunwindow) {	/* binary compatibility */
#ifdef SYSV
/***
	HACKALERT:  Using RTLD_NOW is a workaround an SVR4 ld.so bug.
	See bug# 1074193 for more info.
***/
    	InputDevice[InputDevCount].dlhandle = osi_dlopen(SunwindowSharedLib, RTLD_NOW);
#else
    	InputDevice[InputDevCount].dlhandle = osi_dlopen(SunwindowSharedLib, RTLD_LAZY);
#endif /* SYSV */
	if (InputDevice[InputDevCount].dlhandle) {
	    /* call the WIN initialization routine init_sunwin_library() */
    	    init = osi_dlsym(InputDevice[InputDevCount].dlhandle,
     	    SYMSTR("init_sunwin_library"));
    	    (*init)(InputDevice[InputDevCount].dlhandle);
	} else {
	    osi_server_message(MESSAGE_ERROR, "Can't find shared library %s\n",
	      SunwindowSharedLib);
            osi_server_message(MESSAGE_ERROR, "Check your installation.\n");
	    exit (1);
	}
    } else {		/* no binary compatibility */
/***
	HACKALERT:  Using RTLD_NOW is a workaround an SVR4 ld.so bug.
	See bug# 1074193 for more info.
***/
#ifdef SYSV
    	InputDevice[InputDevCount].dlhandle = osi_dlopen(EvqSharedLib, RTLD_NOW);
#else
    	InputDevice[InputDevCount].dlhandle = osi_dlopen(EvqSharedLib, RTLD_LAZY);
#endif /* SYSV */
    	if (InputDevice[InputDevCount].dlhandle) {
	    /* call the EVQ initialization routine init_sunevq_library() */
    	    init = osi_dlsym(InputDevice[InputDevCount].dlhandle,
     	    SYMSTR("init_sunevq_library"));
    	    (*init)(InputDevice[InputDevCount].dlhandle);
	} else {
    	    /* Give up, no core devices found.  We can't continue like this! */
	    osi_server_message(MESSAGE_ERROR, "\nProblem finding device shared libraries.\n");
	    osi_server_message(MESSAGE_ERROR, "Check your installation.\n");
	    exit (1);
	}
    } /* else */

    InputDevCount++;

    /* Initialize any other devices that we add dynamically */
    fp = osi_opentbl(devtable);

    if (fp) {	/* a table exists! */
	while (fgets(filebuf, LINE_LENGTH, fp) != (char *)NULL) {

	    if (InputDevCount >= MAXINPUTDEVS) {
		osi_server_message(MESSAGE_WARNING, "Limit of %d input devices\n", MAXINPUTDEVS);
		break;
	    }

	    if (filebuf[0] == '#')	/* lines starting with # are ignored */
		continue;

	    /* read an entry from the table */
	    if ((status = sscanf(filebuf, "%s%s",
	     InputDevice[InputDevCount].devname,
	     InputDevice[InputDevCount].libname)) < 2) {
	        osi_server_message(MESSAGE_WARNING, "Problem reading %s entry from %s\n",
	          InputDevice[InputDevCount].devname, devtable);
		continue;
	    }
		      
	    /* open the library */
     	    if (!(InputDevice[InputDevCount].dlhandle =
/***
        HACKALERT:  Using RTLD_NOW is a workaround an SVR4 ld.so bug.
***/
#ifdef SYSV
     	     osi_dlopen(InputDevice[InputDevCount].libname, RTLD_NOW))) {
#else
     	     osi_dlopen(InputDevice[InputDevCount].libname, RTLD_LAZY))) {
#endif /* SYSV */
	        osi_server_message(MESSAGE_WARNING, "Problem opening library %s\n",
	         InputDevice[InputDevCount].libname);
		continue;
	    }

	    /* run the initialization routine for the device library */
     	    init = osi_dlsym(InputDevice[InputDevCount].dlhandle,
     	     SYMSTR("init_device_library"));
	    if (init) {
     		(*init)(InputDevice[InputDevCount].dlhandle);
		/* jw - we should validate before accepting the device */
     		InputDevCount++;
	    }

	} /* while */
	fclose (fp);
    } /* if */

#else

    if (UseSunwindow)
    	init_sunwin_library((void *)0);
    else {
    	init_sunevq_library((void *)0);
    }
    /* jw - we should validate before accepting the device */
    InputDevCount++;

#endif USE_DYNAMIC_LOADING
}


/*  From initialize_sunOSI, we need to dlopen all of the libraries
 *  and call their init routines passing the dlhandle.
 */
#ifdef SYSV
initialize_sysVOSI()
#else
initialize_sunOSI()
#endif
{
    extern int nodev;
#ifdef	NEWSPLATE
    extern int recorddev;
#endif	/* NEWSPLATE */

    load_drivers();
    initialize_dynamic_libs();

    news_pid = getpid();
    raw_keyboard = 0;
    init_scene_clipping_matrix();

#ifndef	NEWSPLATE
    if (!nodev) {
#else
    if (!(nodev || recorddev)) {
#endif	/* NEWSPLATE */
	(*window_acquire)();
    }

    motion_keyword = new_name_from_str("MouseDragged");
    but1_keyword =   new_name_from_str("LeftMouseButton");
    but2_keyword =   new_name_from_str("MiddleMouseButton");
    but3_keyword =   new_name_from_str("RightMouseButton");
    but4_keyword =   new_name_from_str("4thMouseButton");
    but5_keyword =   new_name_from_str("5thMouseButton");
    raw_motion_keyword = new_name_from_str("RawMouseDragged");
    raw_but1_keyword =   new_name_from_str("RawLeftMouseButton");
    raw_but2_keyword =   new_name_from_str("RawMiddleMouseButton");
    raw_but3_keyword =   new_name_from_str("RawRightMouseButton");
    up_keyword =         new_name_from_str("UpTransition");
    down_keyword =       new_name_from_str("DownTransition");
    sunwindowenter =     new_name_from_str("SunWindowEnter");
    sunwindowexit =      new_name_from_str("SunWindowExit");

#ifdef SYSV
    {
        sigset_t mask;

	sigemptyset(&mask);
        sigprocmask(SIG_SETMASK, &mask, NULL);
    }
#else
    (void) sigsetmask(0); /* Some nasty shells/editors leave signals
                             blocked */
#endif

    if ((int) signal(SIGCHLD, reaper) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGCHLD: %m");
    if ((int) signal(SIGPIPE, SIG_IGN) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGPIPE: %m");
    if ((int) signal(SIGFPE, SIG_IGN) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGFPE: %m");
#ifdef SYSV
    if ((int) signal(SIGTTIN, SIG_IGN) < 0)
        osi_server_message(MESSAGE_WARNING, "signal: SIGTTIN: %m");
    if ((int) signal(SIGTTOU, SIG_IGN) < 0)
        osi_server_message(MESSAGE_WARNING, "signal: SIGTTOU: %m");
    if ((int) signal(SIGPOLL, SIG_IGN) < 0)
        osi_server_message(MESSAGE_WARNING, "signal: SIGPOLL: %m");
#endif

#ifndef DEBUG
    if ((int) signal(SIGBUS, CatastrophicSignalHandler) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGBUS: %m");
    if ((int) signal(SIGSEGV, CatastrophicSignalHandler) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGSEGV: %m");
#endif

    if ((int) signal(SIGTERM, SIGTERMHandler) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGTERM: %m");

    if ((int) signal(SIGHUP, SIGHUPHandler) < 0)
	osi_server_message(MESSAGE_WARNING, "signal: SIGHUP: %m");

    define_operator("getnamefromaddr", osi_getnamefromaddr);
    define_operator("getaddrfromname", osi_getaddrfromname);
    if (gethostname(my_hostname, sizeof my_hostname) < 0)
	osi_server_message(MESSAGE_WARNING, "gethostname: %m");
    my_hostname[sizeof my_hostname - 1] = 0;
    
    /* fill hosts <-> inet addr cache */
    {
      struct sockaddr_in addr;
      
      hlist_pntr = gethostbyname("localhost");
      if (hlist_pntr != NULL) {
        xnewscopy((char *)&addr.sin_addr, (char *) hlist_pntr->h_addr, 
	    (int)hlist_pntr->h_length);
        strcpy(hosts_cache[host_cache_next].inet_num,inet_ntoa(addr.sin_addr));
        strcpy(hosts_cache[host_cache_next++].name, hlist_pntr->h_name);
      }

      hlist_pntr = gethostbyname(my_hostname);
      if (hlist_pntr != NULL) {
	xnewscopy((char *)&addr.sin_addr, (char *) hlist_pntr->h_addr, 
	    (int)hlist_pntr->h_length);
	strcpy(hosts_cache[host_cache_next].inet_num,inet_ntoa(addr.sin_addr));
	strcpy(hosts_cache[host_cache_next++].name, hlist_pntr->h_name);
      }
    }
}


int
osi_svenv_get (screen, str, length)
SCREENINFO	screen;
char		**str;
int		*length;
{
    return((*svenv_get)(screen, str, length));
}


void
osi_svenv_setserver(envdata)
char	*envdata;
{
    (*svenv_setserver)(envdata);
}


void
osi_lockdevice(screen)
  SCREENINFO screen;
{
    (*lockdevice)(screen);
}


void
osi_unlockdevice(screen)
  SCREENINFO screen;
{
    (*unlockdevice)(screen);
}


int
sun_add_screen(screen)
  SCREENINFO screen;
{
  int i, status, screen_status, j;

    if (UseSunwindow && !CAN_USE_SUNWINDOW_DRIVER(screen)) {
	osi_server_message(MESSAGE_ERROR,
	  "Attempting to start OpenWindows with SunView binary \n");
	osi_server_message(MESSAGE_ERROR,
	  "compatibility mode on %s which does not support\n",screen->fbname);
	osi_server_message(MESSAGE_ERROR,
	  "SunView.  Use the -nosunview option to start OpenWindows on\n");
	osi_server_message(MESSAGE_ERROR,
	  "this display.\n");

	/* jw - rather than just calling exit(), we might need to close down
	   the screen and destroy the associated raster.  An exit() *should*
	   do this for us...
	 */
	exit (1);
    }

    for (i=0; i< InputDevCount; i++) {

	status = (*InputDevice[i].InitInputDev)(screen, i);

	/* kludge! - we know that the first device will be associated
	 * with the screen for now.  We need to know if this returns
	 * correctly else we're hosed
	 */
	if (i == 0) screen_status = status;

	if (!status) {
	    osi_server_message(MESSAGE_ERROR, "Error installing device %s\n",
						InputDevice[i].devname);
	    for (j = i; j < InputDevCount; j++) {
		InputDevice[j] = InputDevice[j+1];
	    }
	    InputDevCount--;
	    i--;
	}
    }

    osi_blankfb(screen->fbname, 0);	/* enable video */

    return screen_status;
}


void
osi_update_colors(cmap)
  COLORMAP        cmap;
{
    (*update_colors)(cmap);
}

void
osi_get_seg_info (screen, installed, dev_name, seg_name, seg_size)
    SCREENINFO screen;
    int     installed;
    char    *dev_name;
    char    *seg_name;
    int     *seg_size;
{

	if (get_seg_info != NULL) {
	    (*get_seg_info)(screen, installed, dev_name, seg_name, seg_size);
	} else { /* No SunView compatibility */
	    *dev_name = '\0';
	    *seg_name = '\0';
	    *seg_size = 0;
	}
}


/*
 * this sends the magic esc sequence to the console device
 * and sets the console device appropirately
 */
void
osi_normalize_console()
{

#ifdef notdef	/* REMINDSMZ: this panics kernel */
    static char resetstring[] = {033, '[', 's', 014}; /*"^[[s^L"*/
    int fd;

    fd = open("/dev/console", O_WRONLY, 0);

    if (fd < 0) {
	osi_server_message(MESSAGE_WARNING,"osi_normalize_console: open: %m");
    } else {
	if (ioctl(fd, TIOCCONS, 0) < 0)
	    osi_server_message(MESSAGE_WARNING,"osi_normalize_console: ioctl(TIOCCONS): %m");
	(void) write(fd, resetstring, sizeof(resetstring));
	(void) close(fd);
    }
#endif

    return;

}

/*
 * This is added as a quick fix for the monitor resolution problem.
 * At the time of going to press, shapes doesn't offer a device
 * database, so we give the user a chance to specify the 
 * monitor characteristics in a database implemented as the
 * /etc/monitors file.
 * The file format is :

# Comments ....
#devicename	width	height (millimeters)	gammaspec
/dev/cgsix0 	292	228			
/dev/bwtwo0	335	279			*
/dev/cgeight1 	*	*			gammastring
/dev/cgtwelve0  *       225
/dev/cgfour0    *       *
/dev/cgsix1
/dev/cgthree0	*	*			*
#Note that the gammstring syntax is unspecified, except that
#it is a string delimited by white spaces.
#See monitors(5) for more details.
# A  '*' in any field indicates that the server
# supplied default is to be used. 
# Device specifications may be incomplete, indicating
# that trailing fields should use server defaults.
# This is equivalent to specifying a '*' for the trailing fields.
# Except that if width is specified, the height must be specified.
# width & height are always specified as a pair, though
# a '*' value for either or both is legal.
# 


* Returns 0 for failure, non-zero for success
* fbname is the device name that the caller is interseted in getting
* the characteristics of.
* The caller must allocate (sufficient) memory for the return values.
* If the returns values are 0 in the case of width, and height, 
* or a null string in the case of gammaspec, the server
* supplied defaults are to be used.
* 
* Note that this routine gets called once for each screen,
* and that the file /etc/monitors is opened, scanned & closed
* each time. This is certainly not the most efficient way
* of doing it, but it localizes this code, so that it can
* be easily cleaned up once the device database kicks in in Shapes.
* Besides MAXSCREENS is always a small constant, so why bother ?
* REMINDMMP --- X Protocol requires mmWidth & height to be CARD16,
* but it's short in struct screeninfo.....
*/
/* The max size of a line in the /etc/monitors database */
#define MAXLINE 128

int 
osi_getMonitorInfo(fbname, mmWidth, mmHeight, gammaspec)
  char *fbname; 
  short *mmWidth, *mmHeight; /* RETURN */
  char *gammaspec; /* RETURN */
{
  FILE *fp;
  char *fname;
  char devname[MAXLINE];
  char line[MAXLINE];
  char wstring[MAXLINE];
  char hstring[MAXLINE];
  int found = 0;
  int nGot = 0;

#ifdef DEBUG
  /* Give the environment variable MONITORS a shot */
  if ((fname = getenv("MONITORS")) == NULL) 
#endif
    fname = "/etc/monitors";
  if ((fp = fopen(fname, "r")) == NULL) {
    return 0;
  }
  while (!found && (fgets(line,MAXLINE,fp) != NULL)) { 
    if (*line == '#' || *line == '\n') continue;
    nGot = sscanf(line, "%s %s %s %s", devname, wstring, hstring, gammaspec);
    switch (nGot) {
      case 0:
	/* Nothing  this line */
      default:
	/* huh ? */
	devname[0] = '\0';
      case 1:
	/* Definitely not significant, but may be NULL spec */
      case 2:
	/* Not legal */
	wstring[0] = '\0';
	hstring[0] = '\0';
	gammaspec[0] = '\0';
	break;
      case 3:
	/* A legal fbname, w, h spec */
	gammaspec[0] = '\0';
	break;
      case 4:
	/* Fully specified */
	break;
    }
    if (strcmp(fbname, devname) == 0) {
       /* found a match */
       if (strcmp(wstring, "*") == 0) {
	 *mmWidth = 0;
       }
       else {
	 if (sscanf(wstring, "%hi", mmWidth) != 1)
	   *mmWidth = 0;
       }
       if (strcmp(hstring, "*") == 0) {
	 *mmHeight = 0;
       }
       else {
	 if (sscanf(hstring, "%hi", mmHeight) != 1)
	   *mmHeight = 0;
       }
       if (strcmp(gammaspec, "*") == 0) {
	 gammaspec[0] = '\0';
       }
       found = 1;
    }
  }
  fclose(fp);
  return found;
}

