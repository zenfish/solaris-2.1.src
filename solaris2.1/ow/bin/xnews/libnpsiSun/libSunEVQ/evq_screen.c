#ident "@(#)evq_screen.c	1.9 91/07/11 LIBSUNEVQ SMI"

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

#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <graphics/shapes.h>
#include <cscript/cscript.h>

#ifdef SYSV
#include <stdio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#include <sys/fbio.h>

#include <sys/evq_input.h>
#include <sys/evq_data.h>
#include <sys/evq_ioctl.h>

#include <npsiSun/sunevq.h>
#include <npsiSun/sungeneric.h>
#else
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#include <sun/fbio.h>

#include <npsiSun/evq_input.h>
#include <npsiSun/evq_data.h>
#include <npsiSun/evq_ioctl.h>

#include <npsiSun/sunevq.h>
#include <npsiSun/sungeneric.h>
#endif


Evq_shared_eventqueue *evp;		/* the shared event queue */
SCREENINFO WorkingScreen;
extern fd_set selectable_readfd_set;	/* Readable & selectable descriptors */

extern char *getenv();
extern void    evq_enable_kbd_input();
extern void    evq_enable_pick_input();

#define DEFAULTKBDDEV   "/dev/kbd"
#define DEFAULTMSDEV    "/dev/mouse"
#define DEFAULTEVQDEV	"/dev/evq"

/* initialized in startkeyboardandmouse, used elsewhere */
static char 	*keyboard_name = "";
static char 	*mouse_name = "";
static char 	*evqdev = "";


int	kbdev = -1;
int	msdev = -1;
int	vsdev = -1;

struct object	motion_keyword,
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
		down_keyword;

int
evq_setscreenposition(neighbor, bourghs)
int neighbor[SCR_POSITIONS];
struct pos_struct bourghs;
{
#ifdef SYSV
    return;
#else
    struct neighbor nbr;
    int j;

    nbr.id = bourghs.fd;
    for (j = 0; j < SCR_POSITIONS; j++) {
        nbr.neighbors[j] = neighbor[j];
    }
    if (ioctl(vsdev, EVQSETSCREEN, &nbr) == -1) {
               perror("ioctl: EVQSETSCREEN");
               return;
    }		
#endif
}

void
evq_lockdevice(screene)
    SCREENE screene;
{
}

void
evq_unlockdevice(screene) 
    SCREENE screene;
{
}


int
evq_add_screen(screen)
SCREENINFO screen;
{
  struct screen     evqscreen;
  struct usrdesktop udtop;
  struct fbtype     fbtype;
  int		    ldisc;
#ifdef SYSV
  int		    ioctl_data;
#endif SYSV

    if ((osprivate(screen)->fd = open(screen->fbname, O_RDWR, 0)) < 0)
	goto NoWin;
#ifndef SYSV
    evqscreen.scrfd = osprivate(screen)->fd;
    if (screen->scrLeft == 0 && screen->scrTop == 0 &&
        screen->scrWidth == 0 && screen->scrHeight == 0) {
 	if (ioctl(evqscreen.scrfd, FBIOGTYPE, (caddr_t)&fbtype)) {
	    perror("ioctl: FBIOGTYPE");
	    return(0);
	}	
	screen->scrWidth = fbtype.fb_width;
  	screen->scrHeight = fbtype.fb_height;
    }
#else
    if (screen->scrLeft == 0 && screen->scrTop == 0 &&
        screen->scrWidth == 0 && screen->scrHeight == 0) {
 	if (ioctl(osprivate(screen)->fd, FBIOGTYPE, (caddr_t)&fbtype)) {
	    perror("ioctl: FBIOGTYPE");
	    return(0);
	}	
	screen->scrWidth = fbtype.fb_width;
  	screen->scrHeight = fbtype.fb_height;
    }
#endif /*SYSV*/
    rect_construct(&evqscreen.scr_rect, screen->scrLeft, screen->scrTop,
		   screen->scrWidth, screen->scrHeight); 
    udtop.udt_scr = evqscreen;
    if (screen->myNum == 0)
    	cs_movecursor(screen->scrWidth/2, screen->scrHeight/2);

    /* If the shared event queue is already open, this is a neighbor screen,
     * so just add a new screen to the workstation.
     */
#ifndef SYSV
    if (vsdev != -1) {
	if (ioctl(vsdev, EVQADDSCREEN, &udtop) == -1) {
	    perror("ioctl: EVQADDSCREEN");
	    return(0);
    	}
	set_neighbors();
	return(1);
    }
#endif
    WorkingScreen = screen;

    /* Open the mouse device. */
    if (msdev <= 0) {
	char *ms = getenv("MOUSE");
	mouse_name = ms ? ms : DEFAULTMSDEV;

#ifdef SYSV
    	(void)strncpy(udtop.udt_scr.scr_msname, mouse_name, SCR_NAMESIZE);
	if ((msdev = open(mouse_name, O_RDONLY, 0)) < 0) {
                perror("open: msdev");
		return(0);
        }
#else
    	(void)strncpy(udtop.udt_ms.name, mouse_name, SCR_NAMESIZE);
	if ((msdev = open(udtop.udt_ms.name, O_RDONLY, 0)) < 0) {
                perror("open: msdev");
		return(0);
        }
#endif
#ifndef SYSV
	ldisc = MOUSELDISC;
	if (ioctl(msdev, TIOCSETD, (caddr_t)&ldisc) < 0) {
                perror("ioctl: msdev TIOCSETD");
		return(0);
        }
#endif
    }
#ifdef SYSV
    udtop.udt_msfd = msdev;
#else
    udtop.udt_ms.id = msdev;
#endif

    /* Open the keyboard device. */
    if (kbdev <= 0)  {
	char *kb = getenv("KEYBOARD");
	keyboard_name = kb ? kb : DEFAULTKBDDEV;
	
#ifdef SYSV
	(void)strncpy(udtop.udt_scr.scr_kbdname, keyboard_name, SCR_NAMESIZE);
	if ((kbdev = open(keyboard_name, O_RDONLY, 0)) < 0) {
                perror("open: kbdev");
		return(0);
        }
#else
	(void)strncpy(udtop.udt_kbd.name, keyboard_name, SCR_NAMESIZE);
	if ((kbdev = open(udtop.udt_kbd.name, O_RDONLY, 0)) < 0) {
                perror("open: kbdev");
		return(0);
        }
#endif
#ifndef SYSV
	ldisc = KBDLDISC; 
        if (ioctl(kbdev, TIOCSETD, (caddr_t)&ldisc) < 0) {
                perror("fcntl: kbdev TIOCSETD");
		return(0);
        }
#endif
    }
#ifdef SYSV
    udtop.udt_kbdfd = kbdev;
#else
    udtop.udt_kbd.id = kbdev;
#endif

    /* Open the shared event queue. */
    if (vsdev <= 0) {
	char *evq = getenv("EVQDEV");
	evqdev = evq ? evq : DEFAULTEVQDEV;

	if ((vsdev = open(evqdev, O_RDWR, 0)) < 0) {
	    perror("evq: error opening device:");
	    return(0);
	}
    }

    if (ioctl(vsdev, EVQSETQUEUE, &udtop) == -1) {
        perror("evq: ioctl EVQSETQUEUE:");
	return(0);
    }

    /* Map in the shared event queue. */
#ifdef SYSV
    if ((evp = (Evq_shared_eventqueue *)mmap((caddr_t)0, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE,
#else
    if ((evp = (Evq_shared_eventqueue *)mmap((caddr_t)0, getpagesize(), PROT_READ|PROT_WRITE,
#endif
	MAP_SHARED, vsdev, (off_t)0)) == (Evq_shared_eventqueue *)-1) {
	perror("mmap: evq");
        return(0);
    }
	
    close(kbdev);
    close(msdev);
    
    add_selectable_filebit(vsdev, &selectable_readfd_set);
    if (vsdev >= maximum_fd)
        maximum_fd = vsdev + 1;

#ifdef SYSV
    ioctl_data = 1;
    ioctl(vsdev, FIONBIO, &ioctl_data);
    ioctl_data = 1;
    ioctl(vsdev, FIOASYNC, &ioctl_data);
#else
    make_async(vsdev);
#endif

    if (fcntl(vsdev, F_SETFD, 1) < 0) {
	perror("fcntl: vsdev");
        return(0);
    }

    /* Set kbd mask */
    evq_enable_kbd_input();

    /* Set pick mask */ 
    evq_enable_pick_input();

    set_neighbors();

    return(1);

NoWin:
    (void) fprintf(stderr, "Couldn't get root window\n");
    exit(1);
}


/*
** Load new colormap values into the interface beneath server colormaps,
** namely, the Colormap Translation object and Sunwindows (if appropriate).
*/

void
evq_update_colors (cmap)
COLORMAP        cmap;

{
    SCREENINFO  	pScreen = cmap->pScreen;
    unsigned char       red[MAX_CMAP_SIZE];
    unsigned char       green[MAX_CMAP_SIZE];
    unsigned char       blue[MAX_CMAP_SIZE];
    unsigned char       allocated[3*MAX_CMAP_SIZE];


    /* extract allocated pixels from colormap */
    cs_cmap_resolve_contents(pScreen, cmap, red, green, blue, allocated);

    /*
    ** Inform Shapes of the new colormap values.  Shapes will take care
    ** of the details of how to get this values into the hardware:
    ** MHC, Colormap Grabber, indexed cursor update, Sunview Binary
    ** Compatibility, etc.
    **
    ** Shapes will load these colormap values into the hardware if
    ** the CT is currently installed.
    */
    Load_Ct(cs_cmap_ct(cmap), red, green, blue, allocated);

}

void
evq_acquire()
{
}


int
evq_svenv_get (screen, str, length)
SCREENINFO      screen;
char            **str;
int             *length;
{
	*str = NULL;
        return 1;
}


void
evq_svenv_setserver (envdata)
char    *envdata;
{
}
