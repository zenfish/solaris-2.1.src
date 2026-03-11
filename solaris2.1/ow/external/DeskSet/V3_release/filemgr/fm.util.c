#ifndef lint
static char sccsid[]="@(#)fm.util.c	4.18 08 Aug 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif
 
/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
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

#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <pwd.h>
#include <grp.h>

#ifdef __STDC__
#include <stdarg.h>	/* for variable length declarations */
#endif /* __STDC__ */

#ifdef SVR4
#include <libelf.h>
#else /* SVR4 */
#include <a.out.h>
#endif /*SVR4*/

#include <link.h>
#include <sys/file.h>
#include <ctype.h>

#ifdef SVR4
#  include <pixrect/rasterfile.h>
#else /* SVR4 */
#  include <rasterfile.h>
#endif /*SVR4*/

#include <rpc/rpc.h>
#include <rpc/pmap_clnt.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/errno.h>
#include <nfs/nfs.h>
#include <rpcsvc/mount.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/tty.h>
#include <xview/textsw.h>
#include <xview/canvas.h>
#include <xview/alert.h>
#include <xview/scrollbar.h>
#include <xview/cursor.h>
#include <xview/svrimage.h>
#include <xview/server.h>
#include <xview/notify.h>
#include <xview/font.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "fm.h"
#include "fm.extern.h"
#include "xpm.h"
#include "ds_colors.h"

static Boolean Message;      /* Message displayed on footer? */
static Drawable compress_image() ;
static GC igc = NULL ;
static int Err_fd;      /* error files fd */

/* next 5 defines used for rasterfile content viewing code */
#define  DST_HT     64         /* Height of the compressed image. */
#define  DST_WD     64         /* Width of the compressed image. */
#define  ESCAPE     128
#define  HALFSCALE  512 
#define  SCALE      1024

/*  256-byte table for quickly reversing the bits in an unsigned 8-bit char,
 *  used to convert between MSBFirst and LSBFirst image formats.
 */
 
static char revtable[256] = {
        0, -128,   64,  -64,   32,  -96,   96,  -32,
       16, -112,   80,  -48,   48,  -80,  112,  -16,
        8, -120,   72,  -56,   40,  -88,  104,  -24,
       24, -104,   88,  -40,   56,  -72,  120,   -8,
        4, -124,   68,  -60,   36,  -92,  100,  -28,
       20, -108,   84,  -44,   52,  -76,  116,  -12,
       12, -116,   76,  -52,   44,  -84,  108,  -20,
       28, -100,   92,  -36,   60,  -68,  124,   -4,
        2, -126,   66,  -62,   34,  -94,   98,  -30,
       18, -110,   82,  -46,   50,  -78,  114,  -14,
       10, -118,   74,  -54,   42,  -86,  106,  -22,
       26, -102,   90,  -38,   58,  -70,  122,   -6,
        6, -122,   70,  -58,   38,  -90,  102,  -26,
       22, -106,   86,  -42,   54,  -74,  118,  -10,
       14, -114,   78,  -50,   46,  -82,  110,  -18,
       30,  -98,   94,  -34,   62,  -66,  126,   -2,
        1, -127,   65,  -63,   33,  -95,   97,  -31,
       17, -111,   81,  -47,   49,  -79,  113,  -15,
        9, -119,   73,  -55,   41,  -87,  105,  -23,
       25, -103,   89,  -39,   57,  -71,  121,   -7,
        5, -123,   69,  -59,   37,  -91,  101,  -27,
       21, -107,   85,  -43,   53,  -75,  117,  -11,
       13, -115,   77,  -51,   45,  -83,  109,  -19,
       29,  -99,   93,  -35,   61,  -67,  125,   -3,
        3, -125,   67,  -61,   35,  -93,   99,  -29,
       19, -109,   83,  -45,   51,  -77,  115,  -13,
       11, -117,   75,  -53,   43,  -85,  107,  -21,
       27, -101,   91,  -37,   59,  -69,  123,   -5,
        7, -121,   71,  -57,   39,  -89,  103,  -25,
       23, -105,   87,  -41,   55,  -73,  119,   -9,
       15, -113,   79,  -49,   47,  -81,  111,  -17,
       31,  -97,   95,  -33,   63,  -65,  127,   -1,
} ;

static Drawable compress_image P((unsigned char *, int, int, int, int)) ;
 
#ifdef SVR4
static Notify_value run_child  P((Notify_client, int, int *, struct rusage *)) ;
#else
static Notify_value run_child  P((Notify_client, int, union wait *,
                                  struct rusage *)) ;
#endif /*SVR4*/
 
static int draw                P((BYTE [][], Drawable, int,
                                  register int, register int)) ;

#ifdef UI_STUDY

#	include <sys/types.h>
#	include <sys/time.h>
#	include <sys/timeb.h>

#	define UI_FILE	".fmlog"	  /* UI study file name */

	static FILE *ui_filep = stderr ;  /* file pointer to UI study file */
	static char ui_file[128] ;	  /* full pathname of ui study file */
	static struct timeb ui_tm ;	  /* UI time mark */
	static int ui_pid = -1 ;	  /* filemgr pid */
	int ui_key ;			  /* identifies UI client data */
	Boolean ui_panel_pressed=FALSE ;  /* panel button just pressed? */
	static char ui_selns[4096] ;	  /* currently selected files */

	/*
	 *  These routines keep track of how many times the user activates 
	 *  some portion of the filemgr.
	 *
	 *  Since these routines will never go out with a fcs release, no 
	 *  attempt has been made to internationalize the output.
	 */

/* VARARGS */
#ifdef __STDC__
ui_output_time(char *fmt, ...)
#else /* __STDC__ */
ui_output_time(fmt, va_alist)     /* Display message on footer */
  char *fmt;
  va_dcl
#endif /* __STDC__ */
{
	  va_list args ;
	  char buf[MAXPATH+80] ;

	  /* open UI file */
/*
	  if ((ui_filep = fopen(ui_file, "a")) == NULL)
	    FPRINTF(stderr, "Unable to open %s, using stderr", ui_file) ;
*/
	  

#ifdef __STDC__
  	  va_start(args, fmt);
#else /* __STDC__ */
  	  va_start(args);
#endif /* __STDC__ */

	  VSPRINTF(buf, fmt, args) ;

	  (void) ftime(&ui_tm) ;

          if (*buf)
	    FPRINTF(ui_filep, "%u.%u\t%dFM\t%s", 
	      ui_tm.time, ui_tm.millitm, ui_pid, buf) ;

	  va_end(args);

/*
	  fclose(ui_filep) ;
*/
}

/* VARARGS */
#ifdef __STDC__
ui_output(char *fmt, ...)
#else /* __STDC__ */
ui_output(fmt, va_alist)     /* Display message on footer */
  char *fmt;
  va_dcl
#endif /* __STDC__ */
{
	  va_list args ;
	  char buf[MAXPATH+80] ;

	  /* open UI file */
/*
	  if ((ui_filep = fopen(ui_file, "a")) == NULL)
	    FPRINTF(stderr, "Unable to open %s, using stderr", ui_file) ;
*/
	  

#ifdef __STDC__
  	  va_start(args, fmt);
#else /* __STDC__ */
  	  va_start(args);
#endif /* __STDC__ */

	  VSPRINTF(buf, fmt, args) ;

          if (*buf)
	    FPRINTF(ui_filep, "%s", buf) ;

	  va_end(args);

/*
	  fclose(ui_filep) ;
*/
}

void
init_ui_study()
{
	  ui_pid = getpid() ;
	  ui_key = xv_unique_key() ;
	  sprintf(ui_file, "%s/%s", Fm.home, UI_FILE) ;
	  ui_output_time("started\n") ;
	}

	void
	exit_ui_study()
	{
	  ui_output_time("exited\n") ;
	}

	void
	panel_pressed(pi, event)
	Panel_item pi ;
	Event *event ;
	{
	  if (!pi) return ;

	  /* check for text line event */
	  if (event_action(event) == 13) {	/* Carriage Return */
	    ui_output_time("%s\t%s\n", "Goto Line", xv_get(pi, PANEL_VALUE)) ;
	    return ;
	  }

	  /* check for button event */
	  if (event_action(event) == ACTION_SELECT && event_is_down(event)) {
	    Menu m ;
	    Menu_item mi ;

	   /*
	    *  If the panel button was pressed, then check to see if the
	    *  default action associated with the button is active.
	    *
	    *  If active, then menu_pressed() will be called and finish
	    *  printing the default action used message.  Setting the
	    *  toggle will make menu_pressed() aware of this.
	    *
	    *  If inactive, print out the default action as grayed out,
	    *  since menu_pressed() will not be called.
	    *
	    *  One problem, dynamic menus may not have an item label yet,
	    *  and will not be inactive yet.  Let menu_pressed() handle
	    *  this case by setting the toggle to TRUE.
	    */
  
	    m  = (Menu)xv_get(pi, PANEL_ITEM_MENU) ;
	    mi = (Menu_item)xv_get(m, MENU_DEFAULT_ITEM) ;

	    ui_output_time("%s\tbutton, ", xv_get(pi, PANEL_LABEL_STRING));

	    if (xv_get(mi, MENU_INACTIVE))
	      ui_output("default \"%s\" grayed out\n", 
	             (char *)xv_get(mi, MENU_STRING)) ;
	    else
	      ui_panel_pressed = TRUE ;
	  }
}

void
menu_pressed(m, mi)
Menu m ;
Menu_item mi ;
{
	  char *label ;

	  if (!mi) return ;

	  /* get selected files */
          (void)get_selections(ALL_WINDOWS, ui_selns, FALSE) ;

	  if (ui_panel_pressed) {
	    /* finish panel pressed output */
	    ui_panel_pressed = FALSE ;

	    /* find out which default action was done */
	    label = (char *)xv_get(mi, MENU_STRING) ;

	    if (label && *label)
	      ui_output("default \"%s\"\t%s\n", label, ui_selns) ;
	    else
	      ui_output("default grayed out\n") ;
	  }
	  else {
	    ui_output_time("%s\t", xv_get(mi, MENU_STRING));

	    /* find out which button it was attached to */
	    label = (char *)xv_get(m, XV_KEY_DATA, ui_key) ;
	  
	    ui_output("%s\t%s\n", label, ui_selns);
	  }
}


void
menu_generated(mi, op)
Menu_item mi ;
Menu_generate op ;
{
	  if (op == MENU_DISPLAY) {
	    ui_output_time("%s\tdisplayed\n", xv_get(mi, MENU_STRING)) ;
	  }
	}


	void
	key_pressed(i)
	int i ;
	{
	  static char *key[] = { "Unknown", "Stop", "Again", 
	                         "Props", "Undo", "Front", 
	                         "Copy", "Open", "Paste", 
		                 "Find", "Cut" } ;

	  ui_output_time("%s\tfunction key pressed\n", key[i] );
}  

#endif /* UI_STUDY */


/*  Check to see if this is a double click. Returns TRUE if the time and
 *  distance between 2 events are close enough to constitute a double
 *  click. The following X resources are used to determine the thresholds
 *  for time and distances:
 *
 *  OpenWindows.MultiClickTimeout
 *  OpenWindows.DragThreshold
 *
 *  This code was taken from the following document
 *  and slightly modified:
 *
 *  "Detecting and handling mouse double click with XView"
 *  Jim Becker -- Feb 8, 1991
 *
 *  Note: It is assummed that this routine is being called with parameters
 *        generated from two SELECT down events.
 *
 *  Returns:  TRUE  - Double click
 *            FALSE - Not a double click
 */

int
fm_is_double_click(old_sec, old_usec, sec, usec, old_x, old_y, x, y)
long old_sec, old_usec, sec, usec ;
int old_x, old_y, x, y ;
{
  static int time_threshold ;
  static int dist_threshold ;
  static short first_time = TRUE ;
         short ret_value  = FALSE ;
  int delta_time ;
  int delta_x, delta_y ;

/* Don't bother to calculate if old values are null */

  if ( old_sec == 0 && old_usec == 0 )
    return ret_value ;

/* First time this is called init the thresholds */

  if (first_time)
    {

/* Get time threshold in milliseconds */

      time_threshold  = 100 *
                        defaults_get_integer("OpenWindows.MultiClickTimeout",
                                             "OpenWindows.MultiClickTimeout",
                                             4) ;
      dist_threshold  = defaults_get_integer("OpenWindows.DragThreshold",
                                             "OpenWindows.DragThreshold", 4) ;

      first_time      = FALSE ;
    }

  delta_time  = (sec - old_sec) * 1000 ;
  delta_time += usec     / 1000 ;
  delta_time -= old_usec / 1000 ;

/* Is the time within bounds? */

  if (delta_time <= time_threshold)
    {

/* Check to see if the distance is ok */

      delta_x = (old_x > x ? old_x - x : x - old_x) ;
      delta_y = (old_y > y ? old_y - y : y - old_y) ;

      if (delta_x <= dist_threshold && delta_y <= dist_threshold)
        ret_value = TRUE ;
    }
  return(ret_value) ;
}


/*
 *  Check to see if file exists in a given directory
 */

int
file_exists(name, dir)
char *name ;	/* should be filename only */
char *dir ;	/* directory to check in */
{
  char *s = name, buf[MAXPATHLEN] ;

  if ( s && *s == '/' )		/* if full pathname */
  {
    s = strrchr(name, '/') ;	/* get last portion of pathname */
    s++ ;			/* skip past slash */
  }

  sprintf(buf, "%s/%s", dir, s) ;

  if ( access(buf, F_OK) != 0 )
    return(FALSE) ;
  else
    return(TRUE) ;
}


/*
 *  Check for $FILE in string and expand it.  If not there, append 
 *  filename to end of string
 */
char *
expand_filename(str, files)
char *str ;	/* string to check */
char *files ;	/* file(s) to add in */
{
  Boolean found = FALSE ;
  char buf[MAXPATH+32] ;
  char *r_p, *s_p ;

  r_p = str ;
  for (s_p = str; *s_p; s_p++)
    if (*s_p == '$' && strncmp(s_p+1, "FILE", 4) == 0)
    {
      found = TRUE ;
      STRNCPY(buf, r_p, s_p - r_p) ;
      buf[s_p - r_p] = '\0' ;
      STRCAT(buf, files) ;
      if (s_p + 1 && s_p + 5) STRCAT(buf, s_p + 5) ;
    }

  if (found == FALSE) SPRINTF(buf, "%s %s", str, files) ;
  STRCPY(str, buf) ;
  return(str) ;
}


/*
 *  Check to see if string is empty (except for white space)
 */
int
isempty(s)
WCHAR *s ;
{
  int len = strlen((char *)s), i ;
 
  for (i=0; i<len; i++)
    if (!isspace(s[i])) return(0) ;
 
  return(1) ;
}
 

static char *nullstr  = "(null)" ;
static char *lowerhex = "0123456789abcdef" ;

#define  EMITCHAR(c)  *op++ = c
#define  MAXDIGS      11
#define  MSGBUFSIZE   6000
 
/* VARARGS */
#ifdef __STDC__
fm_msg(Boolean bell, char *fmt, ...)
#else /* __STDC__ */
fm_msg(bell, fmt, va_alist)     /* Display message on footer */
  Boolean bell;
  char *fmt;
  va_dcl
#endif /* __STDC__ */
{
  va_list args;
  char buf[1000], output[MSGBUFSIZE], c, *ip, *op, *p ;
  register char *bp ;
  register unsigned long val ;

#ifdef __STDC__
  va_start(args, fmt);
#else /* __STDC__ */
  va_start(args);
#endif /* __STDC__ */

  op = output ;
  for (ip = fmt; *ip; ip++)
    {
      if (*ip != '%')
        {
          EMITCHAR(*ip) ;
          continue ;
        }
      switch (*++ip)
        {
          case 'c' : c = va_arg(args, int) ;
                     EMITCHAR(c) ;
                     break ;
          case 'd' : val = va_arg(args, int) ;
                     if ((long) val < 0)
                       {
                         EMITCHAR('-') ;
                         val = -val ;
                       }
                     goto udcommon ;
          case 's' : bp = va_arg(args, char *) ;
                     if (bp == NULL) bp = nullstr ;
                     while (c = *bp++) EMITCHAR(c) ;
                     break ;
          case 'u' : val = va_arg(args, unsigned) ;
          udcommon : {
                       register char *stringp = lowerhex ;
                       bp = buf + MAXDIGS ;
                       stringp = lowerhex ;
                       do
                         {
                           *--bp = stringp[val % 10] ;
                           val /= 10 ;
                         }
                       while (val) ;
                     }
                     p = buf + MAXDIGS ;
                     while (bp < p)
                       {
                         c = *bp++ ;
                         EMITCHAR(c) ;
                       }
                     break ;
          default  : EMITCHAR(*ip) ;
                     break ;
        }
    }
  *op = NULL ;

  if (Fm.running)
  {
    XV_SET(Fm.frame[0], FRAME_LEFT_FOOTER, output, 0);
    if (bell) window_bell(Fm.frame[0]);
    Message = TRUE;
  }
  else if (*output)
    FPRINTF(stderr, EGET("filemgr: %s\n"), output);

  va_end(args);
}


/* VARARGS */
#ifdef __STDC__
err_exit(char *file, int line, char *fmt, ...)
#else /* __STDC__ */
err_exit(file, line, fmt, va_alist)  /* send a msg to stderr and exit */
  char *file;
  int line;
  char *fmt;    
  va_dcl
#endif /* __STDC__ */
{
  va_list args;
  char  buffer[MAXPATH+80];

#ifdef __STDC__
  va_start(args, fmt);
#else /* __STDC__ */
  va_start(args);
#endif /* __STDC__ */

  VSPRINTF(buffer, fmt, args);

  if (*buffer)
    FPRINTF(stderr, EGET("filemgr: %s(%d) %s\n"), file, line, buffer);

  va_end(args);

  EXIT_UI_STUDY();            /* for usability studies */
  exit(1);
}


/* VARARGS */
#ifdef __STDC__
err(char *file, int line, char *fmt, ...)
#else /* __STDC__ */
err(file, line, fmt, va_alist)  /* send a msg to stderr and exit */
  char *file;
  int line;
  char *fmt;    
  va_dcl
#endif /* __STDC__ */
{
  va_list args;
  char  buffer[MAXPATH+80];

#ifdef __STDC__
  va_start(args, fmt);
#else /* __STDC__ */
  va_start(args);
#endif /* __STDC__ */

  VSPRINTF(buffer, fmt, args);

  if (*buffer)
    FPRINTF(stderr, EGET("filemgr: %s(%d) %s\n"), file, line, buffer) ;

  va_end(args);
}


int
fm_clrmsg()        /* Clear footer message */
{
  if (Message)
  {
    XV_SET(Fm.frame[FM_WIN], FRAME_LEFT_FOOTER, "", 0);
    Message = FALSE;
  }
}


char *
fm_showerr()        /* Display stderr message */
{
  FILE *fp;
  static char buf[256];

  SPRINTF(buf, EGET("filemgr: unable to open error file %s\n"), Fm.err_file) ;
  if ((fp = fopen(Fm.err_file, "r")) != NULL)
  {
    if (fgets(buf, 255, fp)==NULL)
      STRCPY(buf, (char *)Fm.msg[MECMD]);
    FCLOSE(fp);
    fm_msg(TRUE, buf);
  }
  return buf;
}


int
notice(msg, yes, no)      	/* put up notice */
char *msg ;
char *yes ;			/* yes prompt */
char *no ;			/* no prompt */
{
  if ( no )
    return ( notice_prompt(Fm.frame[0], NULL,
		   NOTICE_MESSAGE_STRINGS, 	msg, 0,
		   NOTICE_BUTTON_YES, 		yes,
		   NOTICE_BUTTON_NO,  		no,
		   0) == NOTICE_YES ) ;
  else
    return ( notice_prompt(Fm.frame[0], NULL,
		   NOTICE_MESSAGE_STRINGS, 	msg, 0,
		   NOTICE_BUTTON_YES, 		yes,
		   0) == NOTICE_YES ) ;
}


int
fm_alert(frame, msg)      /* Prompt user for confirmation */
  Frame frame;
  char *msg;
{
  return(notice_prompt(frame, NULL, 
    ALERT_MESSAGE_STRINGS, msg, 0,
    ALERT_BUTTON_YES, Fm.msg[MYES],
    ALERT_BUTTON_NO, Fm.msg[MNO],
    0)==ALERT_YES);
}


int
fm_busy_cursor(on, wno)      /* Turn busy cursor on/off */
  Boolean on;
  int wno;
{
  XV_SET(Fm.frame[wno], FRAME_BUSY, on, 0);
}


int
fm_devno2wno(devno)
  int devno;
{
  register int i;

  /* In case someone refers to icon... */
  if (Fm.frame[WASTE] &&
    devno == (int)window_get(Fm.frame[WASTE], WIN_DEVICE_NUMBER))
    return(WASTE);

#ifdef CD_SUPPORT
  if (Fm.frame[CDISK] != NULL &&
      devno == (int) xv_get(Fm.frame[CDISK], WIN_DEVICE_NUMBER))
    return(CDISK) ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  if (Fm.frame[DISKETTE] != NULL &&
      devno == (int) xv_get(Fm.frame[DISKETTE], WIN_DEVICE_NUMBER))
    return(DISKETTE) ;
#endif /*DISKETTE_SUPPORT*/

  for (i=0; i<Fm.num_win; i++)
    if (Fm.frame[i] &&
      devno == (int) window_get(Fm.file[i]->canvas, WIN_DEVICE_NUMBER))
      return(i);
  return(FM_EMPTY);
}


int
fm_xid2wno(xid)
  XID xid;
{
  register int i;
 
  /* In case someone refers to the open or closed wastebasket... */
  if (Fm.frame[WASTE] &&
    (
    xid == (int) xv_get(Fm.frame[WASTE], XV_XID) ||
    xid == (int) xv_get((Icon)xv_get(Fm.frame[WASTE],FRAME_ICON),XV_XID)
    )
     )
      return(WASTE);

#ifdef CD_SUPPORT
  if (Fm.frame[CDISK] != NULL &&
      xid == (int) xv_get(Fm.frame[CDISK], XV_XID))
    return(CDISK) ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  if (Fm.frame[DISKETTE] != NULL &&
      xid == (int) xv_get(Fm.frame[DISKETTE], XV_XID))
    return(DISKETTE) ;
#endif /*DISKETTE_SUPPORT*/

  for (i=0; i<Fm.num_win; i++)
    if (Fm.frame[i] &&
      xid == (int) xv_get(Fm.file[i]->pw, XV_XID))
      return(i);
  return(FM_EMPTY);
}


int
fm_namestripe(wno)        /* Update the frame label */
  int wno;
{
  extern char *defaults_get_string(), *ds_hostname(), *ds_relname();
  char buffer[MAXPATH], *tempstr ;

  if (wno == FM_WIN && defaults_exists("window.header", "Window.Header"))
    {
      tempstr = (char *) defaults_get_string("window.header",
                                             "Window.Header", "") ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      STRCPY(buffer, tempstr) ;
    }
  else
    {
      SPRINTF(buffer, LGET("File Manager %s %s %s:%s%s %s"),
              ds_relname(),
              ds_hostname((Display *) xv_get(Fm.frame[0], XV_DISPLAY)),
              wno == WASTE   ? (WCHAR *) LGET(" Wastebasket") : (WCHAR *) "",
              Fm.filter[wno] ? (WCHAR *) LGET(" filter: ")    : (WCHAR *) "",
              Fm.filter[wno] ? Fm.filter : (WCHAR *) "", Fm.file[wno]->path);
    }
  XV_SET(Fm.frame[wno], XV_LABEL, buffer, 0);
}


char *
fm_malloc(size)        /* Malloc check */
  unsigned int size;
{
  char *m_p = calloc(1, size);

  /* XXX See if we can grab memory from someplace else if we fail */

  if (m_p == NULL)
    fm_msg(TRUE, (char *) Fm.msg[MENOMEMORY]);
  
  return(m_p);
}


int
fm_regex_in_string(s_p)      /* Regular expression in string? */
  register char *s_p;
{
  while (*s_p)
  {
    if (*s_p == '*' || *s_p == '[' || *s_p == ']' ||
      *s_p == '{' || *s_p == '}' || *s_p == '?')
      break;
    s_p++;
  }
  return(*s_p);
}


#define  TIMEBUFLEN  30

char *
make_time(val)
time_t *val ;
{
  struct tm *tm ;
  static char timebuf[TIMEBUFLEN] ;

  tm = localtime(val) ;
  strftime(timebuf, TIMEBUFLEN, "%c %Z\n", tm) ;
  return(timebuf) ;
}


/* The following three routines (do_move, do_fastcopy and do_copy) are
 * based on the BSD 4.4 mv program, which has the following copyright.
 *
 * Copyright (c) 1989 The Regents of the University of California.
 * All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Ken Smith of The State University of New York at Buffalo.
 *
 * Redistribution and use in source and binary forms are permitted provided
 * that: (1) source distributions retain this entire copyright notice and
 * comment, and (2) distributions including binaries display the following
 * acknowledgement:  ``This product includes software developed by the
 * University of California, Berkeley and its contributors'' in the
 * documentation or other materials provided with the distribution and in
 * all advertising materials mentioning features or use of this software.
 * Neither the name of the University nor the names of its contributors may
 * be used to endorse or promote products derived from this software without
 * specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

int
do_move(from, to)
char *from, *to ;
{
  char buf[MAXPATHLEN+100] ;    /* For constructing error messages. */
  struct stat sbuf ;

  if (!rename(from, to)) return(0) ;
  if (errno != EXDEV)
    {
      SPRINTF(buf, "mv: %s %s %s %s: %s",
              LGET("rename"), from, LGET("to"), to, sys_errlist[errno]) ;
      fm_msg(TRUE, buf) ;
      return(1) ;
    }

/*  If rename fails, and it's a regular file, do the copy internally;
 *  otherwise, use cp and rm.
 */

  if (stat(from, &sbuf))
    {
      SPRINTF(buf, "mv: %s: %s", from, sys_errlist[errno]) ;
      fm_msg(TRUE, buf) ;
      return(1) ;
    }
  return(S_ISREG(sbuf.st_mode) ? do_fastcopy(from, to, &sbuf)
                               : do_copy(from, to)) ;
}


int
do_fastcopy(from, to, sbp)     /* Copy file (in same partition). */
char *from, *to ;
struct stat *sbp ;
{
  char buf[MAXPATHLEN+100] ;   /* For constructing error messages. */
  struct timeval tval[2] ;
  static u_int blen ;
  static char *bp ;
  register int nread, from_fd, to_fd ;
         
  if ((from_fd = open(from, O_RDONLY, 0)) < 0)
    {
      SPRINTF(buf, "mv: %s: %s", from, sys_errlist[errno]) ;
      fm_msg(TRUE, buf) ;
      return(1) ;
    }
  if ((to_fd = open(to, O_WRONLY | O_CREAT | O_TRUNC, sbp->st_mode)) < 0)
    {
      SPRINTF(buf, "mv: %s: %s", to, sys_errlist[errno]) ;
      fm_msg(TRUE, buf) ;
      CLOSE(from_fd) ;
      return(1) ;
    }
  if (!blen && !(bp = malloc(blen = sbp->st_blksize)))
    {
      SPRINTF(buf, "mv: %s: %s", from, LGET("out of memory")) ;
      fm_msg(TRUE, buf) ;
      return(1) ;
    }
  while ((nread = read(from_fd, bp, blen)) > 0)
    if (write(to_fd, bp, nread) != nread)
      {
        SPRINTF("mv: %s: %s", to, sys_errlist[errno]) ;
        fm_msg(TRUE, buf) ;
        goto err ;
      }

  if (nread < 0)
    {
      SPRINTF(buf, "mv: %s: %s", from, sys_errlist[errno]) ;
      fm_msg(TRUE, buf) ;

err:  UNLINK(to) ;
      CLOSE(from_fd) ;
      CLOSE(to_fd) ;
      return(1) ;
    }
  (void) fchown(to_fd, sbp->st_uid, sbp->st_gid) ;
  (void) fchmod(to_fd, sbp->st_mode) ;

  CLOSE(from_fd) ;
  CLOSE(to_fd) ;

  tval[0].tv_sec  = sbp->st_atime ;
  tval[1].tv_sec  = sbp->st_mtime ;
  tval[0].tv_usec = tval[1].tv_usec = 0 ;
  (void) utimes(to, tval) ;
  UNLINK(from) ;
  return(0) ;
}


int
do_copy(from, to)         /* Copy file recursively (across partitions). */
char *from, *to ;
{
  char buf[MAXPATHLEN+100] ;   /* For constructing error messages. */
  int error ;
         
  SPRINTF(buf, "cp -pr \"%s\" \"%s\"", from, to) ;
  if (fm_run_str(buf, TRUE))
    {
      FM_SHOWERR() ;
      return(FALSE) ;
    }  
       
  SPRINTF(buf, "rm -rf \"%s\"", from) ;
  if ((error = fm_run_str(buf, TRUE))) FM_SHOWERR() ;
  return(error) ;
}


int
fm_name_icon(frame, fname)      /* Place label on icon */
  Frame frame;
  char *fname;
{
  Icon edit_icon;

  if (defaults_exists("icon.footer", "Icon.Footer")) return ;

  if (*fname == '/' && fname[1])
    fname = (char *)strrchr(fname, '/')+1;

  edit_icon = window_get(frame, FRAME_ICON);

  XV_SET(edit_icon, ICON_TRANSPARENT_LABEL, fname, 0);

  /* Window_set actually makes a copy of all the icon fields */
  XV_SET(frame, FRAME_ICON, edit_icon, 0);
}


int
fm_init_automount()      /* Is automounter running? */
{
  char hostName[MAXPATH], testPathName[MAXPATH];
  struct stat sbuf1, sbuf2;

  GETHOSTNAME(hostName, MAXPATH);
  if (!hostName[0])
    return(FALSE);

  SPRINTF(testPathName, "/net/%s/tmp", hostName);

  if ((stat("/tmp", &sbuf1) == -1) ||
    (stat(testPathName, &sbuf2) == -1))
    return(FALSE);

  return(sbuf1.st_ino == sbuf2.st_ino);
}


int
fm_getgid(name)        /* Get group id */
  char *name;
{
  struct group *gr;
  if ((gr = getgrnam(name)) == NULL)
    return(-1);
  return(gr->gr_gid);
}


int
fm_getuid(name)        /* Get owner id */
  char *name;
{
  struct passwd *pw;
  if ((pw = getpwnam(name)) == NULL)
    return(-1);
  return(pw->pw_uid);
}


char *
fm_getcwd(buf, size)
char *buf ;
int size ;
{
  char *newdir ;

  if (Fm.follow_links || buf == NULL) newdir = getcwd(buf, size) ;
  else                                newdir = buf ;
  return(newdir) ;
}


/* Code shamelessly stolen from .../lib/libc/gen/common/realpath.c */

char *
fm_realpath(raw, canon)
char *raw, *canon ;
{
  char *d, *modcanon, *s ;
  char *limit = canon + MAXPATHLEN ;

  if (Fm.follow_links) return((char *) realpath(raw, canon)) ;

/* Do a bit of sanity checking.  */

  if (raw == NULL || canon == NULL)
    {
      errno = EINVAL ;
      return(NULL) ;
    }

/*  If the path in raw is not already absolute, convert it to that form.
 *  In any case, initialize canon with the absolute form of raw.  Make
 *  sure that none of the operations overflow the corresponding buffers.
 *  The code below does the copy operations by hand so that it can easily
 *  keep track of whether overflow is about to occur.
 */

  s = raw ;
  d = canon ;
  modcanon = canon ;
  while (d < limit && *s) *d++ = *s++ ;

/* Add a trailing slash to simplify the code below. */

  s = "/" ;
  while (d < limit && (*d++ = *s++)) continue ;

/*  Canonicalize the path.  The strategy is to update in place, with
 *  d pointing to the end of the canonicalized portion and s to the
 *  current spot from which we're copying.  This works because
 *  canonicalization doesn't increase path length, except as discussed
 *  below.  Note also that the path has had a slash added at its end.
 *  This greatly simplifies the treatment of boundary conditions.
 */

  d = s = modcanon ;
  while (d < limit && *s)
    {
      if ((*d++ = *s++) == '/' && d > canon + 1)
        {
          char *t = d - 2 ;

          switch (*t)
            {
              case '/' : d-- ;                   /* Found // in the name. */
                         continue ;
              case '.' : switch (*--t)
                           {
                             case '/' : d -= 2 ; /* Found /./ in the name. */
                                        continue ;
                             case '.' : if (*--t == '/')
                                          {
                                                 /* Found /../ in the name. */
                                            while (t > canon && *--t != '/')
                                              continue ;
                                            d = t + 1 ;
                                          }
                                        continue ;
                             default  : break ;
                           }
                         break ;
              default  : break ;
            }
        }
    }

/* Remove the trailing slash that was added above. */

  if (*(d - 1) == '/' && d > canon + 1) d-- ;
  *d = '\0' ;
  return(canon) ;
}


void
fm_stop()
{
  if (!Fm.stopped) {
    Fm.stopped = TRUE;
    fm_msg(FALSE, (char *) Fm.msg[MEXPANDALL_2]);
  }
  if (Fm.system_pid) {
    WRITE(Err_fd, Fm.msg[MEXPANDALL_2],
      strlen((char *)Fm.msg[MEXPANDALL_2]));
    KILL(Fm.system_pid, SIGKILL);
  }
}


int
fm_writable(fname)
  char *fname;
{
  if (geteuid() == 0)
    return(0);
  else
    return(access(fname, W_OK));
}


int
fm_strlen(str)        /* Return pixel width of string */
  register char *str;
{
  Font_string_dims  dims;

  /* get and store widths of chars in font */

  xv_get(Fm.filev.font, FONT_STRING_DIMS, str, &dims);
  return(dims.width);
}


int
fm_get_app_type(fname)    /* 0=shellscript 1=binary 2=sunview 3=X */
  char *fname;
{
  FILE *fp = NULL;
  int type = FM_BIN_APP;

#ifdef SVR4
  char buf[10];
  Elf *elf;
  int filedes;

  filedes = open(fname, O_RDONLY);
  if (filedes == -1)
    return(type);

  elf_version(EV_CURRENT);
  elf = elf_begin(filedes, ELF_C_READ, (Elf *)0);
  if (elf_kind(elf) != ELF_K_ELF)
  {
    if ( (fp = fopen(fname, "r")) == NULL)
    {
      elf_end (elf);
      close(filedes);
      return(type);
    }

    (void) fread(buf, sizeof(buf), 1, fp);
    /* Not a binary; is it a shell script? */
    if (!strncmp(buf, "#!", 2))
    {
      type = FM_SHELL_APP;
    }
  }
  elf_end (elf);
  close(filedes);
#else /* SVR4 */
  struct exec a;
  if ( (fp = fopen(fname, "r")) == NULL)
    return(type);

  (void) fread((char *) &a, sizeof(a), 1, fp);
  if (a.a_magic != NMAGIC)
  {
    /* Not a binary; is it a shell script? */
    if (a.a_toolversion == '#' && a.a_machtype == '!')
    {
      type = FM_SHELL_APP;
    }
  }
#endif /* SVR4 */

  if (fp)
    FCLOSE(fp);
  return(type);
}


int
fm_make_panpix(width, height)       /* Create offscreen panning pixmap. */
int width, height ;
{
  int depth = (int)xv_get(Fm.frame[FM_WIN], WIN_DEPTH) ;

  Fm.panpix = XCreatePixmap(Fm.display,
                          RootWindow(Fm.display, DefaultScreen(Fm.display)),
                          width, height, depth) ;
  Fm.panw = width ;
  Fm.panh = height ;
}


int
fm_pane_to_pixmap(xid, x, y)
Drawable xid ;
int x, y ;
{
  if (Fm.color)
    XCopyArea(Fm.display, xid, Fm.panpix, Fm.gcs.pangc,
              x, y, Fm.panw, Fm.panh, 0, 0) ;
  else
    XCopyPlane(Fm.display, xid, Fm.panpix, Fm.gcs.pangc,
               x, y, Fm.panw, Fm.panh, 0, 0, 1L) ;
  Fm.pansx = x ;
  Fm.pansy = y ;
}


int
fm_set_pan_cursor(pw, state)
Xv_Window pw ;
int state ;
{
  if (state == TRUE) XV_SET(pw, WIN_CURSOR, Fm.pan_cursor, 0) ;
  else               XV_SET(pw, WIN_CURSOR, Fm.def_cursor, 0) ;
}


int
fm_update_pan(xid)
Drawable xid ;
{
  int dx, dy ;

  dx = abs(Fm.panx2 - Fm.panx1) ;
  dy = abs(Fm.pany2 - Fm.pany1) ;

  if (Fm.color)
    XCopyArea(Fm.display, Fm.panpix, xid, Fm.gcs.pangc, 0, 0, Fm.panw, Fm.panh,
              Fm.pansx + Fm.panx2, Fm.pansy + Fm.pany2) ;
  else
    XCopyPlane(Fm.display, Fm.panpix, xid, Fm.gcs.pangc, 0, 0, Fm.panw, Fm.panh,
               Fm.pansx + Fm.panx2, Fm.pansy + Fm.pany2, 1L) ;

  if (Fm.panx1 <= Fm.panx2)
    {
      XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                     Fm.pansx + Fm.panx1, Fm.pansy + Fm.pany1,
                     dx, Fm.panh) ;
      if (Fm.pany1 <= Fm.pany2)
        XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                       Fm.pansx + Fm.panx2, Fm.pansy + Fm.pany1,
                       Fm.panw - dx, dy) ;
      else
        XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                       Fm.pansx + Fm.panx2, Fm.pansy + Fm.pany2 + Fm.panh,
                       Fm.panw - dx, dy) ;
    }
  else
    {
      XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                     Fm.pansx + Fm.panx2 + Fm.panw, Fm.pansy + Fm.pany1,
                     dx, Fm.panh) ;
      if (Fm.pany1 <= Fm.pany2)
        XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                       Fm.pansx + Fm.panx1, Fm.pansy + Fm.pany1,
                       Fm.panw - dx, dy) ;
      else
        XFillRectangle(Fm.display, xid, Fm.gcs.pangc,
                       Fm.pansx + Fm.panx1, Fm.pansy + Fm.pany2 + Fm.panh,
                       Fm.panw - dx, dy) ;
    }
}


int
fm_draw_shadow(pw, type, x, y, icon)  /* 3D icon edge tracing */
  Xv_Window pw;
  BYTE type;      /* File type */
  int x, y;      /* Coordinates */
  Boolean icon;      /* Icon or List? */
{
  static BYTE d_offset[3][2] = {2, 30, 2, 0, 22, 0};
  static BYTE dl_offset[3][2] = {9, 0, 1, 0, 1, 15};
  static BYTE f_offset[5][2] = {0, 30, 0, 9, 16, 9, 19, 6, 26, 6};
  static BYTE fl_offset[5][2] = {0, 15, 0, 5, 8, 5, 10, 3, 13, 3};
  static BYTE s_offset[6][2] = {27, 1, 3, 1, 3, 21, 4, 24, 0, 28, 0, 32};
  static BYTE sl_offset[5][2] = {12, 0, 2, 0, 2, 9, 3, 11, 0, 14};
  static BYTE o_offset[3][2] = {0, 30, 0, 0, 29, 0};
  static BYTE ol_offset[3][2] = {0, 15, 0, 0, 14, 0};

  Drawable xid = (Drawable)xv_get(pw, XV_XID);

  if (type == FT_DOC)
    draw(icon ? d_offset : dl_offset, xid, 3, x, y);
  else if (type == FT_DIR)
    draw(icon ? f_offset : fl_offset, xid, 5, x, y);
  else if (type == FT_SYS)
    draw(icon ? s_offset : sl_offset, xid, icon?6:5, x, y);
  else
    draw(icon ? o_offset : ol_offset, xid, 3, x, y);
}


static int
draw(edge, xid, n_edge, x, y)    /* Draw 3D edges */
  BYTE edge[][2];
  Drawable xid;
  int n_edge;
  register int x, y;
{
  register int i;
  XPoint arc[6];

  for (i = 0; i<n_edge; i++)
  {
    arc[i].x = x+(int)edge[i][0];
    arc[i].y = y+(int)edge[i][1];
  }
  
  XDrawLines(Fm.display, xid, Fm.gcs.line, arc, n_edge, CoordModeOrigin);
}


int
fm_init_colormap()     /* Build colormap on color monitor */
{
  if (Fm.color)
  {
    struct xv_singlecolor *color;

    /* Use the main frames background & foreground colors */

    if ((color = (struct xv_singlecolor *)
        xv_get(Fm.frame[0], FRAME_BACKGROUND_COLOR)) != NULL)
    {
      /* position 0 holds the background color */
      Fm.red[0]   = color->red;
      Fm.green[0] = color->green;
      Fm.blue[0]  = color->blue;

      /* 
       * If Background color is white, turn off 3d effects,
       * or else you will screw up icon rendering later.
       */
      if (color->red>230 && color->green>230 && color->blue>230)
        Fm.three_d = FALSE;
    }
    else ERR_EXIT(EGET("Unable to get background color")) ;
 
    if ((color = (struct xv_singlecolor *)
        xv_get(Fm.frame[0], FRAME_FOREGROUND_COLOR)) != NULL)
    {
      /* position 1 holds the forground color */
      Fm.red[1]   = color->red;
      Fm.green[1] = color->green;
      Fm.blue[1]  = color->blue;
    }
    else ERR_EXIT(EGET("Unable to get forground color")) ;
  }
}


int
fm_set_colormap(win)      /* Create/Update colormap */
  Xv_Window win;
{
  XPixel fg, bg ;

  if ( !Fm.cms )
  {
/* Note this assumes the frame cms has not been gimmicked by the program */
    Fm.cms = ds_cms_create( Fm.frame[0] ) ;

    if ( !Fm.cms ) 
      ERR_EXIT(EGET("Unable to create color map segment")) ;

    XV_SET(Fm.cms, CMS_NAME, "filemgr_cms", 0);
  }
  (void)ds_set_colormap(win, Fm.cms,
                        (unsigned long) DS_NULL_CMS_INDEX,
                        (unsigned long) DS_NULL_CMS_INDEX) ;

  /* reset gcs to draw in proper color */
  fg = (XPixel)xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;
  bg = (XPixel)xv_get(Fm.cms, CMS_BACKGROUND_PIXEL) ;

  Fm.gcs.val.foreground = fg ;
  Fm.gcs.val.background = bg ;
  Fm.gcs.mask = GCForeground | GCBackground ;
  XChangeGC(Fm.display, Fm.gcs.ftext, Fm.gcs.mask, &Fm.gcs.val);
}


unsigned char
get_hex(c)
unsigned char c ;
{
       if (c >= '0' && c <= '9') return(c - '0') ;
  else if (c >= 'A' && c <= 'F') return(c - 'A' + 10) ;
  else if (c >= 'a' && c <= 'f') return(c - 'a' + 10) ;
}


/*  Read in the contents of a 8bit deep XPM pixmap file, converting it to
 *  a drawable. Currently this is only setup fot XPM files that are 64x64
 *  pixels or less.
 */

Drawable
get_xpm_content(path, image_depth)
char *path ;
BYTE *image_depth ;
{
  int screen ;
  unsigned int npixels, pheight, pwidth ;
  unsigned long *pixels ;
  ColorSymbol symbols[2] ;
  Display *dpy ;
  Pixmap pix ;
  XpmInfo infos ;
  int depth ;
  Visual *visual ;
  Colormap cmap ;

  dpy    = Fm.display ;
  screen = DefaultScreen(Fm.display) ;

  /* DefaultDepth, DefaultVisual & DefaultColormap macros can give the wrong 
   * values back.  Used WIN_DEPTH, XV_VISUAL & CMS_CMAP_ID instead.
   */
  depth = (int)xv_get(Fm.frame[FM_WIN], WIN_DEPTH) ;
  visual = (Visual *)xv_get(Fm.frame[FM_WIN], XV_VISUAL) ;
  cmap = (Colormap)xv_get((Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), CMS_CMAP_ID) ;

  if (XReadPixmapFile(dpy, visual,
                      RootWindow(dpy, screen), cmap,
                      path, depth, &pix, &pwidth, &pheight,
                      &pixels, &npixels, symbols, 0, &infos))
    return((Drawable) NULL) ;

/*  XXX: Current limitation. If the image is greater then 64x64, then just
 *       return NULL.
 */

  if (pwidth > 64 || pheight > 64) return((Drawable) NULL) ;

  *image_depth = depth ;

  return((Drawable) pix) ;
}

/*  Read in the contents of a 1bit deep X bitmap file, converting it to
 *  drawable, and reducing it in size, to be less then 64x64 pixels.
 */

Drawable
get_bitmap_content(path)
char *path ;
{
  FILE *fp ;
  char nextline[MAXPATH] ;
  int count ;                  /* Number of items to read from bitmap file. */
  int height = -1 ;
  int value ;
  int width = -1 ;
  int slength ;                /* Length in bytes of a scan line. */
  int srcsize ;                /* Complete image size in bytes. */
  char c, *cptr ;
  unsigned char c1, c2 ;       /* Temporary locations for latest 8 bits. */
  unsigned char *src, vbuf[512] ;

  if ((fp = fopen(path, "r")) == NULL) return((Drawable) NULL) ;
  for (;;)
    {
      if (fgets(nextline, MAXPATH, fp) == NULL) goto err_end ;

      if (sscanf(nextline, "#define %s %d", vbuf, &value) == 2)
        {
          if ((cptr = strrchr((char *) vbuf, '_')) == NULL) cptr = (char *)vbuf ;
          else                                              cptr++ ;
          if (!strcmp(cptr, "height")) height = value ;
          if (!strcmp(cptr, "width"))  width  = value ;
        }

      if (sscanf(nextline, "static %s %*[^{]%c", vbuf, &c) == 2)
        {
          if (width == -1 || height == -1) return((Drawable) NULL) ;
          if (strcmp((char *) vbuf, "char") == 0)
            {
              slength = (width + 7) / 8 ;
              srcsize = slength * height ;
              if ((src = (unsigned char *) malloc((unsigned) srcsize)) == NULL)
                {
                  if (fp) FCLOSE(fp) ;
                  return((Drawable) NULL) ;
                } 
              memset((char *) src, 0, srcsize) ;

              count = 0 ;
              while (count < srcsize)
                {
                  c = fscanf(fp, " 0x%c%c,", &c1, &c2) ;
                  if (c == 0 || c == EOF) break ;
                  src[count++] = (unsigned char)
                                 revtable[get_hex(c1)*16 + get_hex(c2)] ;
                }  
              FCLOSE(fp) ;
              return(compress_image(src, srcsize, width, height, slength)) ;
            }
        }
    }

err_end:

  FCLOSE(fp) ;
  return((Drawable) NULL) ;
}


/*  Read in the contents of a 1bit deep Sun icon file, converting it to
 *  drawable, and reducing it in size, to be less then 64x64 pixels.
 */

Drawable
get_icon_content(path)
char *path ;
{
  unsigned char *src ;
  FILE *fp ;
  char htype[MAXPATH] ;        /* Current header comment parameter. */
  int c ;                      /* Count of items found from fscanf call. */
  int comment = TRUE ;         /* Set if more initial comment to read. */
  int count ;                  /* Number of items to read from icon file. */
  int idepth  = -1 ;           /* Depth of this icon. */
  int iheight = -1 ;           /* Height of this icon. */
  int iwidth  = -1 ;           /* Width of this icon. */
  int ivbpi   = -1 ;           /* Number of valid bits per item. */
  int slength ;                /* Length in bytes of a scan line. */
  int srcsize ;                /* Complete image size in bytes. */
  int start_comment = FALSE ;  /* Sanity check attempt. */
  unsigned char c1, c2, c3, c4 ;  /* Temporary locations for latest 16 bits. */

  if ((fp = fopen(path, "r")) == NULL) 
    return((Drawable) NULL) ;

  if (fgetc(fp) != '/') 
    {
      FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }
  ungetc('/', fp) ;

/*  Start_comment is an attempt at sanity checking, for when you pass
 *  get_icon_content binary files. It is assumed that with a valid icon
 *  file, you will find an '*' (part of the start of comment) first, before
 *  you get a W, H, D or V parameter. If this doesn't happen, return NULL.
 */

  while (comment == TRUE)
    {
      if (fscanf(fp, "%*[^WHDV*]%s", htype) == EOF) break ;
      switch (htype[0])
        {
          case 'W' : if (!start_comment) 
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     if (sscanf(htype, "Width=%d", &iwidth) != 1) break ;
                     break ;
          case 'H' : if (!start_comment)
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     if (sscanf(htype, "Height=%d", &iheight) != 1) break ;
                     break ;
          case 'D' : if (!start_comment)
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     if (sscanf(htype, "Depth=%d", &idepth) != 1) break ;
                     if (idepth != 1)
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     break ;
          case 'V' : if (!start_comment)
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     if (sscanf(htype, "Valid_bits_per_item=%d", &ivbpi) != 1)
                       break ;
                     if (ivbpi != 16)
                       {
                         FCLOSE(fp) ;
                         return((Drawable) NULL) ;
                       }
                     break ;
          case '*' : start_comment = TRUE ;
                     if (htype[1] == '/') comment = FALSE ;
        }
    }    

  if (idepth == -1 || iheight == -1 || iwidth == -1 || ivbpi == -1) 
    {
      FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }

  slength = ((iwidth + 15) >> 3) &~ 1 ;
  srcsize = slength * iheight ;
  if ((src = (unsigned char *) malloc((unsigned) srcsize)) == NULL)
    {
      FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }
  memset((char *) src, 0, srcsize) ;

  count = 0 ;
  while (count < srcsize)
    {
      c = fscanf(fp, " 0x%c%c%c%c,", &c1, &c2, &c3, &c4) ;
      if (c == 0 || c == EOF) break ;
      src[count++] = (unsigned char) (get_hex(c1)*16 + get_hex(c2)) ;
      src[count++] = (unsigned char) (get_hex(c3)*16 + get_hex(c4)) ;
    }
  FCLOSE(fp) ;
  return(compress_image(src, srcsize, iwidth, iheight, slength)) ;
}


/*  Read in the contents of a 1bit deep Sun raster file, converting it to
 *  drawable, and reducing it in size, to be less then 64x64 pixels.
 */

Drawable
get_raster_content(path)
char *path ;
{
  unsigned char *src ;
  int i, slength, srcsize ;
  FILE *fp ;
  struct rasterfile r ;      /* Sun rasterfile header. */

  if ((fp = fopen(path, "r")) == NULL)              
    return((Drawable) NULL) ;

  if (fread((char *) &r, 1, sizeof(r), fp) == NULL)
    {
      if (fp) FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }

  if (r.ras_magic != RAS_MAGIC || r.ras_depth != 1)
    {
      if (fp) FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }

/*  Skip possible colormap. Yes I know, why is there a colormap associated
 *  with a monochrome image?
 */

  for (i = 0; i < r.ras_maplength; i++) fgetc(fp) ;

  slength = ((r.ras_width + 15) >> 3) &~ 1 ;
  srcsize = slength * r.ras_height ;
  if ((src = (unsigned char *) malloc((unsigned) srcsize)) == NULL)
    {
      if (fp) FCLOSE(fp) ;
      return((Drawable) NULL) ;
    }

  switch (r.ras_type)
    {
      case RT_OLD           :
      case RT_STANDARD      :             /* standard sun raster files */
                              if (fread(src, 1, srcsize, fp) != srcsize)
                                {
                                  if (fp) FCLOSE(fp) ;
                                  return((Drawable) NULL) ;
                                }
                              break ;

      case RT_BYTE_ENCODED :             /* encoded sun raster file */
                             if (read_encoded(fp, r.ras_length, src, srcsize))
                               {
                                 if (fp) FCLOSE(fp) ;
                                 return((Drawable) NULL) ;
                               }
                             break ;

      default              :            /* unreadable sun raster file */
                             if (fp) FCLOSE(fp) ;
                             return((Drawable) NULL) ;
    }

  FCLOSE(fp) ;	/* no more need for the file ptr so close it */

  return(compress_image(src, srcsize, r.ras_width, r.ras_height, slength)) ;
}


/*  compress_image() uses a reduction algorithm based on:
 *
 *  pbmreduce.c - read a portable bitmap and reduce it N times
 *
 *  Copyright (C) 1989 by Jef Poskanzer.
 *
 *  Permission to use, copy, modify, and distribute this software and its
 *  documentation for any purpose and without fee is hereby granted, provided
 *  that the above copyright notice appear in all copies and that both that
 *  copyright notice and this permission notice appear in supporting
 *  documentation.  This software is provided "as is" without express or
 *  implied warranty.
 */


/*ARGSUSED*/
static Drawable
compress_image(src, srcsize, swidth, sheight, slength)
unsigned char *src ;
int swidth, sheight, slength, srcsize ;
{
  register unsigned char **bitslice, *newbitrow, *nbP ;
  unsigned char *bP, *dptr, *dst, item, *sptr ;
  int bitshift, c, col, cols, count ;
  int dheight, direction, dlength, dstsize, dwidth ;
  int limitcol, n, newcols, newrows, resid, row, rows ;
  int subrow, subcol ;
  long sum, *thiserr, *nexterr, *temperr ;

  unsigned long gmask ;
  Pixmap pixmap ;
  Visual *visual ;
  XGCValues gval ;
  XImage *image ;

  dheight = DST_HT ;
  dwidth = DST_WD ;
  dlength = (dwidth + 7) / 8 ;
  dstsize = dlength * dheight ;
  if ((dst = (unsigned char *) malloc((unsigned) dstsize)) == NULL)
    return((Drawable) NULL) ;

  memset((char *) dst, 0, dstsize) ;

  cols = swidth ;
  rows = sheight ;
  slength *= 8 ;                /* Scanline length in bits. */

  if (cols > rows)              /* Determine reduction factor. */
    {
      n = cols / dwidth ;
      if ((n * dwidth) < cols) n++ ;
    }
  else
    {
      n = rows / dheight ;
      if ((n * dheight) < rows) n++ ;
    }

  bitslice = (unsigned char **)
             LINT_CAST(malloc((unsigned) (n * sizeof(char *)))) ;
  if (bitslice == (unsigned char **) NULL) return((Drawable) NULL) ;
  bitslice[0] = (unsigned char *) malloc((unsigned) (n * slength)) ;
  if (bitslice[0] == (unsigned char *) NULL) return((Drawable) NULL) ;
  for (c = 1; c < n; c++) bitslice[c] = &(bitslice[0][c * slength]) ;

  newrows = rows / n ;
  newcols = cols / n ;
  resid = (newcols + 7) / 8 ;
  newbitrow = (unsigned char *) malloc((unsigned) newcols) ;
  if (newbitrow == (unsigned char *) NULL) return((Drawable) NULL) ;

/* Initialize Floyd-Steinberg. (random errors in [-SCALE/8 .. SCALE/8]) */

  thiserr = (long *)
            LINT_CAST(malloc((unsigned) ((newcols + 2) * sizeof(long)))) ;
  nexterr = (long *)
            LINT_CAST(malloc((unsigned) ((newcols + 2) * sizeof(long)))) ;
  if (thiserr == NULL || nexterr == NULL) return((Drawable) NULL) ;

  srand((int) time((time_t *) 0)) ;
  for (col = 0; col < newcols + 2; col++)
    thiserr[col] = (rand() % SCALE - HALFSCALE) / 4 ;

  direction = 1 ;

  sptr = src ;
  dptr = dst ;
  for (row = 0; row < newrows; row++)
    {
      for (subrow = 0; subrow < n; subrow++)
        {
          bitshift = -1 ;
          for (c = 0, bP = bitslice[subrow]; c < slength; c++, bP++)
            {
              if (bitshift == -1)
                {
                  item = *sptr++ ;
                  bitshift = 7 ;
                }
              *bP = (item >> bitshift) & 1 ;
              bitshift-- ;
            }
        }

      for (col = 0; col < newcols + 2; col++) nexterr[col] = 0 ;
      if (direction)
        {
          col = 0 ;
          limitcol = newcols ;
          nbP = newbitrow ;
        }
      else
        { 
          col = newcols - 1 ;
          limitcol = -1 ;
          nbP = &(newbitrow[col]) ;
        }      
         
      do       
        {     
          sum = 0 ;
          count = 0 ;
          for (subrow = 0; subrow < n; subrow++)
            for (subcol = 0; subcol < n; subcol++)
              if (row * n + subrow < rows && col * n + subcol < cols)
                {
                  count += 1 ;
                  if (bitslice[subrow][col * n + subcol] == 0)  /* White? */
                    sum += 1 ;
                }

          sum = (sum * SCALE) / count ;
          sum += thiserr[col + 1] ;
 
          if (sum >= HALFSCALE)
            {
              *nbP = 0 ;       /* White. */
              sum -= SCALE ;
            }
          else *nbP = 1 ;      /* Black. */

          if (direction)
            {
              thiserr[col + 2] += (sum * 7) / 16 ;
              nexterr[col    ] += (sum * 3) / 16 ;
              nexterr[col + 1] += (sum * 5) / 16 ;
              nexterr[col + 2] += (sum    ) / 16 ;
            }
          else
            { 
              thiserr[col    ] += (sum * 7) / 16 ;
              nexterr[col + 2] += (sum * 3) / 16 ;
              nexterr[col + 1] += (sum * 5) / 16 ;
              nexterr[col    ] += (sum    ) / 16 ;
            }
          if (direction)
            {
              col++ ;
              nbP++ ;
            }
          else
            { 
              col-- ;
              nbP-- ;
            }
        }    
      while (col != limitcol) ;

      bitshift = 7 ;
      item = 0 ;
      for (c = 0, bP = newbitrow; c < newcols; c++, bP++)
        {
          if (*bP) item += 1 << bitshift ;
          bitshift-- ;
          if (bitshift == -1)
            {
              *dptr++ = item ;
              bitshift = 7 ;
              item = 0 ;
            }
        }    
      if (bitshift != 7) *dptr++ = item ;
      if (resid < 8) dptr += (8 - resid) ;

      temperr = thiserr ;
      thiserr = nexterr ;
      nexterr = temperr ;
      direction = !direction ;
    }

  pixmap = XCreatePixmap(Fm.display, Fm.file[0]->xid, dwidth, dheight, 1) ;
  if (igc == NULL)
    {
      gmask = GCForeground | GCBackground | GCGraphicsExposures ;
      gval.foreground = BlackPixel(Fm.display, DefaultScreen(Fm.display)) ;
      gval.background = WhitePixel(Fm.display, DefaultScreen(Fm.display)) ;
      gval.graphics_exposures = False ;
      igc = XCreateGC(Fm.display, pixmap, gmask, &gval) ;
    }
  visual = (Visual *) xv_get(Fm.frame[FM_WIN], XV_VISUAL) ;
  image  = XCreateImage(Fm.display, visual, 1, XYPixmap, 0, (char *) dst,
                        dwidth, dheight, BitmapPad(Fm.display), 0) ;
  XPutImage(Fm.display, pixmap, igc, image, 0, 0, 0, 0, dwidth, dheight) ;
  XDestroyImage(image) ;

/* Free up as much memory as possible. */

  (void) free((char *) src) ;
  (void) free((char *) dst) ;
  (void) free((char *) bitslice[0]) ;
  (void) free((char *) bitslice) ;
  (void) free((char *) newbitrow) ;
  (void) free((char *) thiserr) ;
  (void) free((char *) nexterr) ;
  return((Drawable) pixmap) ;
}


/*
 *  Decode functions for RT_BYTE_ENCODED images (taken from pr/pr_io.c):
 *
 *  The "run-length encoding" is of the form
 *
 *       <byte><byte>...<ESC><0>...<byte><ESC><count><byte>...
 *
 *  where the counts are in the range 0..255 and the actual number of
 *  instances of <byte> is <count>+1 (i.e. actual is 1..256). One- or
 *  two-character sequences are left unencoded; three-or-more character
 *  sequences are encoded as <ESC><count><byte>.  <ESC> is the character
 *  code 128.  Each single <ESC> in the input data stream is encoded as
 *  <ESC><0>, because the <count> in this scheme can never be 0 (actual
 *  count can never be 1).  <ESC><ESC> is encoded as <ESC><1><ESC>.
 *
 *  This algorithm will fail (make the "compressed" data bigger than the
 *  original data) only if the input stream contains an excessive number of
 *  one- and two-character sequences of the <ESC> character.
 */

int
read_encoded(fp, icnt, src, ocnt)
register FILE *fp ;
register int icnt ;
register u_char *src ;
register int ocnt ;
{
  register u_char c ;
  register int repeat ;

  while (1)
    {
      while (--icnt >= 0 && --ocnt >= 0 && (c = getc(fp)) != ESCAPE)
        *src++ = c ;

      if (ocnt < 0 || --icnt < 0) break ;
 
      if ((repeat = getc(fp)) == 0) *src++ = c ;
      else
        {
          if ((ocnt -= repeat) < 0 || --icnt < 0) break ;
          c = getc(fp) ;
          do
            {
              *src++ = c ;
            }
          while (--repeat != -1) ;
        }
    }

       if (ocnt < 0)  icnt-- ;
  else if (icnt < -1) ocnt-- ;
  if ((icnt += 2) > 0) return(icnt) ;
  return(-(++ocnt)) ;
}

/*----------------------------------------------------------------------------
 *
 *  Routines to execute Unix Commands
 *
 *--------------------------------------------------------------------------*/

void
fm_free_argv(argv)    /* Free memory associated with an argv array. */
char *argv[] ;
{
  int argc = 0 ;

  while (argv[argc] != NULL) FREE(argv[argc++]) ;
}


/*  Convert a character string into an char *argv[] array, returning the
 *  number of tokens found. Quoted tokens are handled. Memory is malloc'ed
 *  to store each token in the argv[] array.
 */

int
fm_string_to_argv(str, argv)
char *str, *argv[] ;
{
  char tsep ;                /* Token separator. */
  char *r_p, *s_p, *t_p ;    /* Pointers into the character string. */
  int argc ;                 /* Number of tokens found. */
  unsigned int len ;         /* Length of this token. */

  argc = 0 ;
  s_p = str ;
  while (s_p != NULL)
    {
 
/* Determine what the string separator is. */
 
           if (*s_p == '\'') tsep = '\'' ;
      else if (*s_p == '"')  tsep = '"' ;
      else                   tsep = ' ' ;
 
      r_p = s_p ;
      if (tsep != ' ') s_p++, r_p++ ;
      t_p = r_p ;
 
/*  Advance rear index until some separator is found. If the separator is a
 *  space, then we've also got to look out for tabs.
 */
 
      if (tsep == ' ')
        while (t_p && *t_p != ' ' && *t_p != '\t' && *t_p != '\0') t_p++ ;
      else
        while (t_p && *t_p != tsep && *t_p != '\0') t_p++ ;

      if (t_p != r_p)
        {
          len = t_p - s_p + 1 ;
          argv[argc] = (char *) fm_malloc(len) ;
          STRNCPY((char *) argv[argc], (char *)s_p, len-1) ;
          argv[argc][len-1] = '\0' ;
          argc++ ;

          if (*t_p == NULL) s_p = NULL ;
          else              s_p = t_p + 1 ;

/*  Then advance the pointer to the first character which is not a space or
 *  a tab.
 */
          while (s_p != NULL && (*s_p == ' ' || *s_p == '\t')) s_p++ ;
        }
      else s_p = NULL ;
    }
  return(argc) ;
}


/*
 *  Expand all $FILE and $ARG references within the method
 *  The parm "method" needs enough space to hold the expanded method.
 */
char *
expand_keywords(method, path, file, args)
char *method ;
char *path ;
char *file ;
char *args ;
{
  register char *cp, *bp ;         /* first ptr, current ptr, buffer ptr */
  char buf[MAXPATHLEN+1] ;
 
  if ( !method || !file ) return(NULL) ;
 
  cp = method ;
  bp = buf ;
  for ( ; *cp; cp++, bp++ )
  {
    *bp = *cp ;                         /* copy char-by-char */
    if ( *cp == '$' ) 			/* possible keyword found */
    {
      *bp = NULL ;
 
      if ( strncmp(cp+1, "FILE", 4) == 0)   /* $FILE found */
      {
        STRCAT(buf, "\"") ;               /* Start quoting the file. */
        /* only add the path if the file is not an absolute pathname */
        if ( *file != '/' && path && *path == '/' )
        {
          STRCAT(buf, path) ;             /* add pathname */
          STRCAT(buf, "/") ;
        }
        STRCAT(buf, file) ;               /* add filename */
        STRCAT(buf, "\"") ;               /* Finish quoting the file. */
        bp = buf + strlen(buf)-1 ;        /* advance buffer ptr past filename */
        if ( cp+1 && cp+4 ) cp = cp+4 ;   /* advance current ptr past $FILE */
      }
      else if ( strncmp(cp+1, "ARG", 3) == 0)   /* $ARG found */
      {
        if ( args )
          STRCAT(buf, args) ;               /* add args */

        bp = buf + strlen(buf)-1 ;        /* advance buffer ptr past args */
        if ( cp+1 && cp+3 ) cp = cp+3 ;   /* advance current ptr past $ARG */
      }
    }
  }
  *bp = NULL ;                          /* null terminate the buffer */
  STRCPY(method, buf) ;
  return(method) ;
}
 

int
fm_run_argv(argv, wait_for_child)
char *argv[] ;
int wait_for_child ;
{
  char *buf ;
  unsigned int len = 0 ;
  int i = 0 ;
  int status ;

  while (argv[i]) len += strlen(argv[i++]) + 1 ;
  if ((buf = fm_malloc(len)) != NULL)
    {
      *buf = i = 0 ;
      while (argv[i])
        {
          if (i) STRCAT(buf, " ") ;
          STRCAT(buf, argv[i++]) ;
        }
      status = fm_run_str(buf, wait_for_child) ;
      (void) free(buf) ;
      return(status) ;
    }
  return(-1) ;
}


/*  This process forks and starts processes from within filemgr. It should
 *  be the only process to do this (apart from the find popup which is
 *  handled specially.
 *
 *  The command to be run is passed in as a string, and this is run under
 *  /bin/sh -c "command", like the system(3) library call, to correctly
 *  handle any meta characters.
 *
 *  An additional parameter determines whether filemgr waits for the child
 *  process to terminate. For such commands, stdout and stderr are
 *  redirected to an error file, which in some cases is further processed
 *  by the calling routine.
 */

int
fm_run_str(s, wait_for_child)
char *s ;
int wait_for_child ;
{
  struct rlimit rlp ;
  char buf[256] ;
  int j ;
#ifdef SVR4
  int status ;
#else
  union wait status ;
#endif /*SVR4*/

/* Map stderr and stdout to error file so we can report errors . */

  if (wait_for_child)
    if ((Err_fd = open(Fm.err_file, O_RDWR | O_CREAT, 00666)) == -1)
      {
        SPRINTF(buf, EGET("filemgr: Unable to open %s"), Fm.err_file) ;
        perror(buf) ;
        return(-1) ;
      }

  if ((Fm.system_pid = vfork()) < 0)
    {
      perror(EGET("filemgr: could not fork")) ;
      return(-1) ;
    }

  if (Fm.system_pid == 0)           /* Child. */
    {
      if (wait_for_child)
        if (dup2(Err_fd, 1) == -1 || dup2(Err_fd, 2) == -1)
          FPRINTF(stderr, EGET("filemgr: dup2: %s\n"), sys_errlist[errno]) ;

      getrlimit(RLIMIT_NOFILE, &rlp) ;

      for (j = rlp.rlim_cur; j > 2; j--) CLOSE(j) ;

      (void) execl("/bin/sh", "sh", "-c", s, (char *) 0) ;
      FPRINTF(stderr,  EGET("filemgr: cannot find or start %s\n"), s) ;
      _exit(1) ;
    }
  else                                /* Parent. */
    {
      if (wait_for_child)
        {
          while ((j = wait(&status)) != Fm.system_pid)
            {

/* Break for anything bug interupted system calls. */

              if (j < 0 && errno != EINTR) break ;
            }

          if (j < 0)
            perror(EGET("filemgr: unable to fork")) ;

/*  Check status for return error code.  Just because the fork
 *  exited w/o a hitch does not mean the command worked.
 */
          if (WIFSTOPPED(status))
            {
              if (Fm.debug)
                FPRINTF(stderr, EGET("filemgr: child process stopped\n")) ;
              j = -1 ;                        /* Signal failure. */
            }

          if (WIFSIGNALED(status))
            {
              if (Fm.debug)
                FPRINTF(stderr, EGET("filemgr: child process signaled\n")) ;
              j = -1 ;                        /* Signal failure. */
            }

          if (WIFEXITED(status) && (WEXITSTATUS(status) != 0))
            {
              if (Fm.debug)
                FPRINTF(stderr,
                        EGET("filemgr: child process exited abnormally\n")) ;
              j = -1 ;                        /* Signal failure. */
            }
          CLOSE(Err_fd) ;

          if (j == Fm.system_pid) j = 0 ;         /* All ok. */
          Fm.system_pid = 0 ;

/* Zero is sucessful, non-zero indicates error. */

          return(j) ;
        }
      else
        { 
          notify_set_wait3_func(Fm.frame[0], run_child, Fm.system_pid) ;
          return(0) ;
        }
    }    
  return(j) ;
}


/*ARGSUSED*/
static Notify_value
run_child(frame, pid, status, rusage)
Notify_client frame ;
int pid ;
#ifdef SVR4
int *status ;
#else
union wait *status ;
#endif /*SVR4*/
struct rusage *rusage ;
{
  if (WIFEXITED(*status)) return(NOTIFY_DONE) ;
  else                    return(NOTIFY_IGNORED) ;
} 
