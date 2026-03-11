#ifndef lint
static char sccsid[]="@(#)fm.find.c	4.12 16 Sep 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef SVR4
#include <sys/filio.h>
#endif
#include <pwd.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>

#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

#define FINDPROG   "/usr/bin/find"
#define MAXFIND    512
#define FM_EMPTY  (-1)
#define FLDR   1
#define DOC    2
#define APP    4

static Frame Find_frame;
static Panel_item Nameitem, Owneritem, Beforeitem, Afteritem, Patternitem;
static Panel_item Nametoggle, Ownertoggle, Typeitem, Casetoggle, Fromitem;
static Find_button, Stop_button, Open_button;
static Panel_item Find_list;

static FILE *fpout, *fperr;
static int Pid = 0;
static int pstdout[2], pstderr[2];  /* For pipes to find process. */

static int fout_eol, ferr_eol ;
static char fout_fname[MAXPATHLEN], *fout_ptr ;
static char ferr_fname[MAXPATHLEN], *ferr_ptr ;

static int Nfound;
static char *Found_chosen = NULL;
static u_char Type;

static void find_button(), open_button(), stop_button();
static Notify_value find_interpose() ;

static int calc_days           P((char *)) ;
static int error               P((int, char *, char *)) ;
static int get_days            P((register int, int, register int)) ;
static int getunum             P((char *)) ;
static int make_popup          P(()) ;
static int today_in_days       P(()) ;

static Notify_value find_stdout    P((Notify_client, int)) ;
static Notify_value find_stderr    P((Notify_client, int)) ;
static Notify_value find_interpose P((Frame, Event *,
                                      Notify_arg, Notify_event_type)) ;

static void activate_pattern   P((Panel_item, int)) ;
static void find_button        P((Panel_item, Event *)) ;
static void list_notify        P((Panel_item, char *, Xv_opaque,
                                  Panel_list_op, Event *)) ;
static void open_button        P((Panel_item, Event *)) ;
static void stop_button        P((Panel_item, Event *)) ;


/*ARGSUSED*/
int
fm_find_object(m, mi)
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;		/* for usability studies */

  if (!Find_frame)
  {
    make_popup();
    ds_position_popup(Fm.frame[0], Find_frame, DS_POPUP_RIGHT);
  }
  else if (Pid == 0)            /* Fin operation already in progress? */
    {
      XV_SET(Fromitem,    PANEL_VALUE, Fm.file[0]->path, 0) ;
      XV_SET(Nameitem,    PANEL_VALUE, "", 0) ;
      XV_SET(Nametoggle,  PANEL_VALUE, 0, 0) ;
      XV_SET(Owneritem,   PANEL_VALUE, "", 0) ;
      XV_SET(Ownertoggle, PANEL_VALUE, 0, 0) ;
      XV_SET(Afteritem,   PANEL_VALUE, "", 0) ;
      XV_SET(Beforeitem,  PANEL_VALUE, "", 0) ;
      XV_SET(Typeitem,    PANEL_VALUE, FLDR + DOC + APP, 0) ;
      XV_SET(Patternitem, PANEL_VALUE, "", 0) ;
      XV_SET(Casetoggle,  PANEL_VALUE, 0, 0) ;
    }

  XV_SET(Find_frame, XV_SHOW, TRUE, 0);
}


/*ARGSUSED*/
static void
activate_pattern(item, value)
  Panel_item item;
  int value;
{
  XV_SET(Patternitem, PANEL_INACTIVE, (value & FLDR) || (value & APP), 0);
  XV_SET(Casetoggle, PANEL_INACTIVE, (value & FLDR) || (value & APP), 0);
}


static int
make_popup()
{
  static void list_notify();
  Panel panel;
  Panel_item after_date_pi, before_date_pi, blank_button ;
  extern int sb_width() ;
  int row=0, tab, sb_wid, text_line_width=20, toggle_offset=5 ;

  if ((Find_frame = xv_create(Fm.frame[0], FRAME_CMD,
    FRAME_SHOW_FOOTER, TRUE,
    FRAME_CMD_PUSHPIN_IN, TRUE,
    FRAME_SHOW_RESIZE_CORNER, TRUE,
    WIN_IS_CLIENT_PANE,
    XV_LABEL,  LGET("File Manager: Find"),
    FRAME_SHOW_LABEL, TRUE,
    FRAME_NO_CONFIRM, TRUE,
    0)) == NULL)
  {
    fm_msg(TRUE, Fm.msg[MEWIN]);
    return;
  }

  if ((panel = xv_get(Find_frame, FRAME_CMD_PANEL)) == NULL)
  {
    xv_destroy_safe(Find_frame);
    fm_msg(TRUE, Fm.msg[MEWIN]);
    return;
  }
  
  XV_SET(panel, XV_HELP_DATA, "filemgr:Find_Panel", 
		WIN_CMS, Fm.cmd_cms, 0) ;

  Fromitem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Find files in and below folder:"),
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_VALUE_STORED_LENGTH, 255,
    PANEL_LABEL_BOLD, TRUE,
    PANEL_VALUE, Fm.file[0]->path,
    PANEL_ITEM_Y, xv_row(panel, row++),
    XV_HELP_DATA,  "filemgr:Findfrom",
    0);

  Nameitem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Filename:"),
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_LABEL_BOLD, TRUE,
    PANEL_ITEM_Y, xv_row(panel, row),
    XV_HELP_DATA,  "filemgr:Findname",
    0);
  Nametoggle = xv_create(panel, PANEL_CHOICE,
    PANEL_CHOICE_STRINGS, LGET("Included"), LGET("Excluded"), 0,
    PANEL_ITEM_Y, xv_row(panel, row++)-toggle_offset,
    XV_HELP_DATA,  "filemgr:Findnametoggle",
    0);

  Owneritem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Owner:"),
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_LABEL_BOLD, TRUE,
    PANEL_ITEM_Y, xv_row(panel, row),
    XV_HELP_DATA,  "filemgr:Findowner",
    0);
  Ownertoggle = xv_create(panel, PANEL_CHOICE,
    PANEL_CHOICE_STRINGS,  LGET("Included"),  LGET("Excluded"), 0,
    PANEL_ITEM_Y, xv_row(panel, row++)-toggle_offset,
    XV_HELP_DATA,  "filemgr:Findownertoggle",
    0);

  Afteritem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Modified After:"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_VALUE_STORED_LENGTH, 16,
    PANEL_ITEM_Y, xv_row(panel, row),
    XV_HELP_DATA,  "filemgr:Findafter",
    0);
  after_date_pi = (Panel_item)xv_create(panel, PANEL_MESSAGE,
    PANEL_LABEL_STRING,  LGET("(mm/dd/yy)"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_ITEM_Y, xv_row(panel, row++),
    XV_HELP_DATA,  "filemgr:Findafter",
    0);

  Beforeitem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Modified Before:"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_VALUE_STORED_LENGTH, 16,
    PANEL_ITEM_Y, xv_row(panel, row),
    XV_HELP_DATA,  "filemgr:Findbefore",
    0);
  before_date_pi = (Panel_item)xv_create(panel, PANEL_MESSAGE,
    PANEL_LABEL_STRING,  LGET("(mm/dd/yy)"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_ITEM_Y, xv_row(panel, row++),
    XV_HELP_DATA,  "filemgr:Findbefore",
    0);

  Typeitem = xv_create(panel, PANEL_TOGGLE,
    PANEL_LABEL_STRING, LGET("File Type:"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_ITEM_Y, xv_row(panel, row++),
    PANEL_CHOICE_IMAGES, 
      fm_server_image(FT_DIR),
      fm_server_image(FT_DOC),
      fm_server_image(FT_APP),
      0,
    PANEL_VALUE,       FLDR + DOC + APP,               /* All options on. */
    PANEL_NOTIFY_PROC, activate_pattern,
    XV_HELP_DATA,  "filemgr:Findtype",
    0);

  Patternitem = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Search Files Containing String:"),
    PANEL_LABEL_BOLD, TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, text_line_width,
    PANEL_ITEM_Y, xv_row(panel, row),
    PANEL_INACTIVE, TRUE,
    XV_HELP_DATA,  "filemgr:Findpattern",
    0);
  Casetoggle = xv_create(panel, PANEL_TOGGLE,
    PANEL_CHOICE_STRINGS,  LGET("Ignore Case"), 0,
    PANEL_ITEM_Y, xv_row(panel, row++)-toggle_offset,
    PANEL_INACTIVE, TRUE,
    XV_HELP_DATA,  "filemgr:Findcase",
    0);

  Find_button = xv_create(panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  LGET("Find"),
    PANEL_ITEM_Y,        xv_row(panel, row++),
    PANEL_NOTIFY_PROC, find_button,
/* set to zero so window_fit() will work properly */
    XV_X,		0,
    XV_HELP_DATA,  "filemgr:Findfind",
    0);
  Stop_button = xv_create(panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  LGET("Stop"),
    PANEL_NOTIFY_PROC, stop_button, 
    PANEL_INACTIVE, TRUE,
    XV_HELP_DATA,  "filemgr:Findstop",
    0);
/* 
 * Make a blank button as a separator between the open button 
 * and the other buttons 
 */
  blank_button = xv_create(panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  LGET("Blank"),
    XV_SHOW, FALSE,
    0) ;
  Open_button = xv_create(panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  LGET("Open"),
    PANEL_NOTIFY_PROC, open_button, 
    PANEL_INACTIVE, TRUE,
    XV_HELP_DATA,  "filemgr:Findopen",
    0);

/* center items around the colon ":" */

  ds_justify_items(panel, FALSE) ;

/* do this after ds_justify_items() above */

  Find_list = (Panel_item) xv_create(panel, PANEL_LIST,
    PANEL_LIST_DISPLAY_ROWS, 7,
    PANEL_CHOOSE_ONE,  TRUE,
    PANEL_CHOOSE_NONE,  TRUE,
    PANEL_NOTIFY_PROC,  list_notify,
    XV_X,            0,
    PANEL_ITEM_Y,    xv_row(panel, row),
    0);

/* position those items which are to the right of the text items */

  tab = (int)xv_get(Nameitem, XV_X) + (int)xv_get(Nameitem, XV_WIDTH) +
        (int)xv_get(panel, PANEL_ITEM_X_GAP) ;
  XV_SET(Nametoggle, XV_X, tab, 0) ;
  XV_SET(Ownertoggle, XV_X, tab, 0) ;
  XV_SET(after_date_pi, XV_X, tab, 0) ;
  XV_SET(before_date_pi, XV_X, tab, 0) ;
  XV_SET(Casetoggle, XV_X, tab, 0) ;

  window_fit(panel);
  window_fit(Find_frame);

  ds_center_items(panel, row-1, 
                  Find_button, Stop_button, blank_button, Open_button, 0) ;
  ds_resize_text_item(panel, Fromitem) ;

/* set the width of the scrolling list as wide as the panel */
  sb_wid = sb_width(Fm.file[FM_WIN]->canvas) ;
  xv_set(Find_list, PANEL_LIST_WIDTH, (int)xv_get(panel, XV_WIDTH)-sb_wid, NULL);
  (void) notify_interpose_event_func(Find_frame, find_interpose, NOTIFY_SAFE) ;
}


/*ARGSUSED*/
static void
find_button(pi, event)
Panel_item pi ;
Event *event ;
{
  static Notify_value find_child();
  int i, pid, after_days, before_days, today;
  WCHAR *from, *name, *owner, *after, *before, *pattern;
  WCHAR *av[30], dir[MAXPATHLEN], buf[10], buf1[10];
  struct rlimit rlp;

  PANEL_PRESSED(pi, event) ;		/* for usability studies */
  fout_eol = ferr_eol = FALSE ;
  fout_ptr = fout_fname ;
  ferr_ptr = ferr_fname ;

/* Make sure the user has selected at least one file type to find. */

  if ((int) xv_get(Typeitem, PANEL_VALUE) == 0)
    {
      notice_prompt(Find_frame, NULL,
                    NOTICE_MESSAGE_STRINGS,
                      LGET("At least one file type, must be specified."),
                      0,
                    NOTICE_BUTTON_NO, LGET("Continue"),
                    0) ;
      return ;
    }

/* Get and check name, owner, modify time, and pattern parameters */

  from    = (WCHAR *)xv_get(Fromitem, PANEL_VALUE);
  name    = (WCHAR *)xv_get(Nameitem, PANEL_VALUE);
  owner   = (WCHAR *)xv_get(Owneritem, PANEL_VALUE);
  after   = (WCHAR *)xv_get(Afteritem, PANEL_VALUE);
  before  = (WCHAR *)xv_get(Beforeitem, PANEL_VALUE);
  pattern = (WCHAR *)xv_get(Patternitem, PANEL_VALUE);

  if (*from == 0)
  {
    error(FALSE, (char *) Fm.msg[MSEARCH], (char *) Fm.file[0]->path) ;
    from = Fm.file[0]->path ;
  }

  ds_expand_pathname(from, dir) ;

  if (*name == 0 && *owner == 0 && *after == 0 && *before == 0 && 
    *pattern == 0)
  {
    /* Supply default parameter */
    *name = '*';
    *(name+1) = 0;
  }

  if (*after && (after_days = calc_days((char *) after)) == -1)
  {
    error(TRUE, (char *) Fm.msg[MEDATE],  MGET("After")) ;
    return;
  }
  if (*before && (before_days = calc_days((char *) before)) == -1)
  {
    error(TRUE, (char *) Fm.msg[MEDATE],  MGET("Before")) ;
    return;
  }
  today = today_in_days();

  if (*owner && getunum((char *) owner) == -1)
  {
    error(TRUE, (char *) Fm.msg[MEOWNER], (char *) owner);
    return;
  }

  /* Get canvas ready for find's output... */

/* WANTED ? does not buy us any performance
  XV_SET(Find_list, XV_SHOW, FALSE, NULL);
*/
  for (i = xv_get(Find_list, PANEL_LIST_NROWS)-1; i >= 0; i--)
    XV_SET(Find_list, PANEL_LIST_DELETE, i, NULL);

  Nfound = 0;
  if ( Found_chosen != NULL ) {
	free(Found_chosen);
  }
  Found_chosen = NULL;

  /* Fork off the find... */

  if (pipe(pstdout) < 0 || pipe(pstderr) < 0) {
    error(TRUE, (char *) Fm.msg[MEPTY], (char *) 0);
    return;
  }

  if ((pid = vfork()) < 0) {
    error(TRUE, sys_errlist[errno], (char *) 0);
    return;
  }
  if (pid == 0) {    /* child */
    DUP2(pstdout[1], 1);
    DUP2(pstderr[1], 2);

    getrlimit(RLIMIT_NOFILE, &rlp);

    for (i = rlp.rlim_cur - 1; i >= 3; i--)
      CLOSE(i);
    i = 0;
    av[i++] = (WCHAR *) "find";
    av[i++] = dir ;

    if (name[0]) {
      if (xv_get(Nametoggle, PANEL_VALUE))
        av[i++] = (WCHAR *) "!";
      av[i++] = (WCHAR *) "-name";
      av[i++] = name;
    }
    if (owner[0]) {
      if (xv_get(Ownertoggle, PANEL_VALUE))
        av[i++] = (WCHAR *) "!";
      av[i++] = (WCHAR *) "-user";
      av[i++] = owner;
    }
    if (after[0]) {
      av[i++] = (WCHAR *) "-mtime";
      SPRINTF((char *)buf, "-%d", today-after_days);
      av[i++] = buf;
    }
    if (before[0]) {
      av[i++] = (WCHAR *) "!";
      av[i++] = (WCHAR *) "-mtime";
      SPRINTF((char *)buf1, "-%d", today-before_days+1);
      av[i++] = buf1;
    }
    if (pattern[0]) {
      av[i++] = (WCHAR *) "-exec";
      av[i++] = (WCHAR *) "egrep";
      av[i++] = (WCHAR *) "-l";
      if (xv_get(Casetoggle, PANEL_VALUE))
        av[i++] = (WCHAR *) "-i";
      av[i++] = pattern;
      av[i++] = (WCHAR *) "{}";
      av[i++] = (WCHAR *) ";";
    }
    else
      av[i++] = (WCHAR *) "-print";
    av[i++] = (WCHAR *) "-follow" ;
    av[i++] = NULL;

    EXECVE(FINDPROG, av, (char **)0);
    FPRINTF(stderr,  EGET("find exec failed\n")) ;
    EXIT_UI_STUDY();            /* for usability studies */
    exit(1);
  }

  if ((fpout = fdopen(pstdout[0], "r")) == NULL ||
      (fperr = fdopen(pstderr[0], "r")) == NULL)
    error(TRUE, (char *) Fm.msg[MEREAD], (char *) 0);
  else
  {
    Pid = pid;
    notify_set_input_func((Notify_client) &Pid, find_stdout, pstdout[0]);
    notify_set_input_func((Notify_client) &Pid, find_stderr, pstderr[0]);
    notify_set_wait3_func(Find_frame, find_child, pid);
    error(FALSE, (char *) Fm.msg[MSEARCHING], (char *) 0);
    XV_SET(Find_button, PANEL_INACTIVE, TRUE, 0);
    XV_SET(Stop_button, PANEL_INACTIVE, FALSE, 0);
    XV_SET(Open_button, PANEL_INACTIVE, TRUE, 0);
  }
}


/*ARGSUSED*/
static
Notify_value
find_child(frame, pid, status, rusage)
  Notify_client frame;
  int pid;

#ifdef SVR4
  int *status;
#else
  union wait *status;
#endif

  struct rusage *rusage; 
{
  if (WIFEXITED(*status)) {
    Pid = 0;
    stop_button(NULL, NULL);
    return(NOTIFY_DONE);
  }
  else 
    return(NOTIFY_IGNORED) ;
}


/*ARGSUSED*/
static Notify_value        /* Stick find's output into canvas... */
find_stdout(me, fd)
Notify_client me ;
int fd ;
{
  char buf[512] ;
  char *sptr ;
  int bytes ;              /* Total number of bytes to read. */
  int n ;                  /* Count of number of bytes read. */
  struct stat fstatus ;
  int type_val = (int) xv_get(Typeitem, PANEL_VALUE) ;
 
  if (ioctl(fd, FIONREAD, &bytes) == 0)
    while (bytes > 0)
      {
        if ((n = read(fd, buf, sizeof(buf))) > 0)
          {
            if (Nfound == MAXFIND)
              {
                stop_button(NULL, NULL) ;
                error(FALSE,
                      (char *) Fm.msg[ME2MANYFILES], (char *) (MAXFIND))
;
                return(NOTIFY_DONE) ;
              }
 
            sptr = buf ;
            while (n > 0)
              {
                while (*sptr != '\0' && *sptr != '\n')
                  {
                    *fout_ptr++ = *sptr++ ;
                    bytes-- ;
                    n-- ;
                  }
                if (*sptr == '\n') fout_eol = TRUE ;
                *fout_ptr = '\0' ;
 
                if (fout_eol == TRUE)
                  {
                    if (stat(fout_fname, &fstatus) == -1)
                      Type = FT_DOC ;
                    else
                      {
                        if ((fstatus.st_mode & S_IFMT) == S_IFDIR)
                          Type = FT_DIR ;
                        else if ((fstatus.st_mode & S_IFMT) == S_IFREG &&
                                 (fstatus.st_mode & S_IEXEC))
                          Type = FT_APP ;
                        else
                          Type = FT_DOC ;
                      }

/* Check file type */

                    if (type_val & (1 << Type))
                      {
                        XV_SET(Find_list, PANEL_LIST_INSERT, Nfound, NULL) ;
                        XV_SET(Find_list,
                               PANEL_LIST_STRING, Nfound, fout_fname, NULL) ;
                        XV_SET(Find_list, PANEL_LIST_GLYPH, Nfound,
                               fm_server_image((SBYTE) Type), NULL) ;

                        Nfound++ ;
                      }
                    sptr++ ;
                    bytes-- ;
                    n-- ;
                    fout_ptr = fout_fname ;
                    fout_eol = FALSE ;
                  }
              }
          }
      }
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value        /* Stick find's error messages into footer... */
find_stderr(me, fd)
Notify_client me ;
int fd ;
{
  char buf[512] ;
  char *sptr ;
  int bytes ;              /* Total number of bytes to read. */
  int n ;                  /* Count of number of bytes read. */

  if (ioctl(fd, FIONREAD, &bytes) == 0)
    while (bytes > 0)
      {
        if ((n = read(fd, buf, sizeof(buf))) > 0)
          {
            sptr = buf ;
            while (n > 0)
              {
                while (*sptr != '\0' && *sptr != '\n')
                  {
                    *ferr_ptr++ = *sptr++ ;
                    bytes-- ;
                    n-- ;
                  }
                if (*sptr == '\n') ferr_eol = TRUE ;
                *ferr_ptr = '\0' ;

                if (ferr_eol == TRUE)
                  {
                    error(FALSE, ferr_fname, (char *) 0) ;
                    sptr++ ;
                    bytes-- ;
                    n-- ;
                    ferr_ptr = ferr_fname ;
                    ferr_eol = FALSE ;
                  }
              }
          }
      }
  return(NOTIFY_DONE) ;
}


static Notify_value
find_interpose(frame, event, arg, type)
Frame frame ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  Notify_value rc ;

  rc = notify_next_event_func(frame, (Notify_event) event, arg, type) ;
  if (event_action(event) == WIN_RESIZE)
  {
    extern int sb_width() ;
    int w, sb_w, rows, footer_h ;

/* Resize the scrolling list */

/* XXX XView kludge: no way to find the footer height, so kludge it */

    sb_w = sb_width(Fm.file[FM_WIN]->canvas) ;
    footer_h = sb_w + 3 ;			/* estimate */

    w = (int) xv_get(frame, XV_WIDTH) - sb_w ;
    if (w <= 0) w = 1;

/*
 * The scrolling list height can only be set via PANEL_LIST_DISPLAY_ROWS,
 * so estimate the number of rows based on frame height and scrolling
 * list position.
 */

    rows = (int)xv_get(frame, XV_HEIGHT) - 
	   (int)xv_get(Find_list, XV_Y) -	/* top of list */
           (int)xv_get(Find_list, XV_X) - 	/* border if any */
	   footer_h ;

    rows /= (int)xv_get(Find_list, PANEL_LIST_ROW_HEIGHT);
    if (rows <= 0) rows = 1;

    XV_SET(Find_list, 
	PANEL_LIST_WIDTH, 		w,
	PANEL_LIST_DISPLAY_ROWS, 	rows,
	0) ;
  }
  return(rc) ;
}


/*ARGSUSED*/
static void
stop_button(pi, event)
Panel_item pi ;
Event *event ;
{
  PANEL_PRESSED(pi, event) ;		/* for usability studies */

/* XXX Must find a way of flushing Find's buffer */

  if (Pid > 0)
    KILL(Pid, SIGTERM);   /* Kill find in progress. */

  if (Nfound) error(TRUE, (char *) Fm.msg[MNFILESFOUND], (char *) Nfound);
  else  error(TRUE, (char *) Fm.msg[MNOTHINGFOUND], (char *) 0);

  Pid = 0;
  CLOSE(pstdout[0]);
  CLOSE(pstderr[0]);
  CLOSE(pstdout[1]);
  CLOSE(pstderr[1]);
  notify_set_input_func((Notify_client) &Pid, NOTIFY_FUNC_NULL, pstdout[0]);
  notify_set_input_func((Notify_client) &Pid, NOTIFY_FUNC_NULL, pstderr[0]);

/* WANTED ? does not buy us any performance
  XV_SET(Find_list, XV_SHOW, TRUE, NULL);
*/
  XV_SET(Find_button, PANEL_INACTIVE, FALSE, 0);
  XV_SET(Stop_button, PANEL_INACTIVE, TRUE, 0);
}


/*ARGSUSED*/
static void
open_button(pi, event)
Panel_item pi ;
Event *event ;
{
  PANEL_PRESSED(pi, event) ;		/* for usability studies */

  if (Found_chosen != NULL)
    fm_openfile(Found_chosen, (char *)xv_get(Patternitem, PANEL_VALUE), FALSE, 0);
  else
    error(TRUE, (char *) Fm.msg[MESELFIRST], (char *) 0);
}


/*ARGSUSED*/
static void
list_notify(item, string, client_data, op, event)
  Panel_item item;
  char *string;
  Xv_opaque client_data;
  Panel_list_op op;
  Event *event;
{
  if (op == PANEL_LIST_OP_SELECT) {
    Found_chosen = (char *)strdup(string);
    fm_filedeselect(ALL_WINDOWS);       /* Deselect any selected objects. */
    if (xv_get(Open_button, PANEL_INACTIVE))
      XV_SET(Open_button, PANEL_INACTIVE, FALSE, 0);
  }
}


static int
getunum(s)
  char  *s;
{
  register i;
  struct  passwd  *getpwnam(), *pw;

  i = -1;
  if ((pw = getpwnam(s)) != NULL) i = pw->pw_uid ;
  return(i);
}

static short Month_days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};

/* Returns number of days since start of century; no error checking */

static int
get_days(month, day, year)
  register int month;
  int day;
  register int year;
{
  register int days = 0;
  short leap;

  year += 1900;
  leap = year%4 == 0 && year%100 != 0 || year%400 == 0;
  year--;
  while (year >= 1900)
  {
    days += 365 + (year%4 == 0 && year%100 || year%400 == 0);
    year--;
  }

  if (leap && month > 2)
    days++;
  month -= 2;
  while (month >= 0)
    days += Month_days[month--];
  days += day;

  return(days);
}


static int
calc_days(mdy)      /* Validate and return # of days from string */
  char *mdy;    /* Month, day, year */
{
  int scanned;
  int month, day, year;
  short leap;

  scanned = sscanf(mdy, "%d/%d/%d", &month, &day, &year);
  if (scanned==2)
  {
    /* Complete the year for the user */
    struct tm *today;

    year = (int)time((time_t *)0);
    today = localtime((long *)&year);
    year = today->tm_year;
  }
  else if (scanned!=3)
    return(-1);

  /* Do we have a valid date? */

  year += 1900;
  leap = year%4 == 0 && year%100 != 0 || year%400 == 0;
  year -= 1900;
  if (month<1 || month>12 || day < 1 || year < 0 || year > 99)
    return(-1);
  if (leap && month==2 && day>29)
    return(-1);
  if (day > Month_days[month-1])
    return(-1);

  /* We do indeed have a valid date, now calculate the number
   * of days from today...
   */

  return(get_days(month, day, year));
}


static int
today_in_days()  /* Return the number of days from century start 'til today */
{
  time_t time_p;
  struct tm *ltime;

  time_p = time((time_t *)0);
  ltime = localtime(&time_p);

  return(get_days(ltime->tm_mon+1, ltime->tm_mday, ltime->tm_year));
}


static int
error(bell, msg, arg)
  char bell;
  char *msg;
  char *arg;
{
  char buffer[256];

  if (arg)
  {
    SPRINTF(buffer, msg, arg);
    msg = buffer;
  }

  XV_SET(Find_frame, FRAME_LEFT_FOOTER, msg, 0);
  if (bell)
    window_bell(Find_frame);
}


char *
fm_return_find_selns()
{
  if (Found_chosen != NULL)
    return(Found_chosen);
  else
    return(NULL);
}



