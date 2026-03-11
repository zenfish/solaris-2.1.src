#ifndef lint
static char sccsid[]="@(#)fm.main.c	4.31 11 Sep 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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
#include <unistd.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/param.h>
#include <sys/stat.h>
#ifndef SVR4
#include <mntent.h>
#include <sun/dkio.h>
#endif /*SVR4*/

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/icon.h>
#include <xview/win_screen.h>
#include <xview/alert.h>
#include <X11/Xlib.h>
#include <X11/Xresource.h>

#include "fm.h"
#include "fm.extern.h"
#include "patchlevel.h"
#include "tree.h"

static Boolean sdir_given = FALSE; /* Set if sort direction set on cmd. line */
int nochars;     /* number of chars in a tree icon row, read from .Xdefaults */
static char *appname = NULL ;      /* Application name to use for resources. */
static char *iconlabel = NULL ;    /* User supplied icon label (if any). */
char *display_name = NULL ;     /* Possible X11 display information. */
char *Progname ;		/* program name */

/*  Filemgr rc file definition information. */
#define  DEF_VARIOUS  0    /* Various flags. */
#define  DEF_PSCRIPT  1    /* Print script to use. */
#define  DEF_FILTER   2    /* Filter to use. */
#define  DEF_EDITOR   3    /* Other editor to use. */
#define  DEF_COLOR    4    /* Filemgr color definitions. */
#define  DEF_SHTYPE   5    /* Shell "tool" type name. */
#define  DEF_WASTE    6    /* Filemgr waste basket information. */
#define  MAXDEFS      7    /* Maximum number of rc definition lines. */

/* Variables and definitions associated with X resource handling. */

static char *fm_res[] = {
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL, (char *) NULL,
  (char *) NULL, (char *) NULL, (char *) NULL
} ;

enum res_type { 

/* custom view properties */

  R_DISPMODE, R_SORTBY, R_SEEDOT, R_STYLE, R_DISPDIR,

/* tool properties */

  R_PRINT, R_FILTER, R_NAMEWID, R_DELETE, R_EDITOR, R_OTHERED,

/* misc properties */

  R_CENGINE, R_TREEVIEW, R_DCOLOR, R_FCOLOR,
  R_ACOLOR, R_WSTATE,   R_WIXPOS, R_WIYPOS,
  R_WWXPOS, R_WWYPOS,   R_WWIDTH, R_WHEIGHT,
  R_SHTYPE, R_MAXWIN,   R_SYMLINKS, R_SEPTREE,
  R_CEBUFN
} ;

static XrmDatabase desksetDB ;           /* Deskset resources database. */
static XrmDatabase rDB ;                 /* Combined resources database. */

static char *acolor_res, *dcolor_res, *fcolor_res ;

extern char *sys_errlist[];
extern char *defaults_get_string() ;
extern Boolean DND_BY_BITS ;    /* dnd by bits only? for debugging */

char *ERRFILE = "fm.error";
char *LABELFILE = "fm.label";
char *MSGFILE = "fm.message";

static char *get_resource       P((enum res_type)) ;

static int get_bool_resource    P((enum res_type, int *)) ;
static int get_int_resource     P((enum res_type, int *)) ;
static int get_str_resource     P((enum res_type, char *)) ;
static int set_default          P((int)) ;

static Notify_value quit_proc   P((Frame, Destroy_status)) ;

static void itimer_system_check P(()) ;
static void load_deskset_defs   P(()) ;
static void load_resources      P(()) ;
static void put_resource        P((enum res_type, const char *)) ;
static void read_resources      P(()) ;
static void save_resources      P(()) ;


int
main(argc, argv)
  int argc;
  char **argv;
{
  int xview_error_proc(), x_error_proc();
  Notify_value Fm_frame_event();
#ifdef SEPTREE
  static Notify_value destroy_tree();
#endif /*SEPTREE*/
  static Notify_value quit_proc();
  void fm_create_folder_canvas(), fm_switch_tree();
  void init_filemgr(), set_global_vars(), create_frame_drop_site() ;
  Icon  create_frame_icon(), frame_icon;
  extern int init_atoms() ;
  char domain_path[512], *ptr, *tempstr ;
  int i ;
  extern int wno_key ;

  ds_expand_pathname("$OPENWINHOME/lib/locale", domain_path);
  
  bindtextdomain(MSGFILE, domain_path);
  bindtextdomain(LABELFILE, domain_path);
  bindtextdomain(ERRFILE, domain_path);

  if ((ptr = strrchr(argv[0], '/')) != NULL)
    read_str(&appname, ptr+1) ;
  else read_str(&appname, argv[0]) ;

/*  Search through all the command line arguments, looking for -name.
 *  If it's present, then this name with be used, when looking for X resources
 *  for this application. When the rest of the command line arguments are
 *  checked later on, then the -name argument (if found) is ignored.
 */

  for (i = 0; i < argc; i++)
    if (EQUAL(argv[i], "-name"))
      {
        if ((i+1) > argc) usage(appname) ;
        read_str(&appname, argv[i+1]) ;
        break ;
      }

  xv_init(XV_USE_LOCALE, TRUE,
	  XV_INIT_ARGC_PTR_ARGV, &argc, argv, 
	  XV_ERROR_PROC, xview_error_proc,
	  XV_X_ERROR_PROC, x_error_proc,
	  0);

/* malloc & initialize the filemgr object structure */
  init_filemgr(&Fm);

  for (i = 0; i < MAXDEFS; i++) set_default(i) ;

  load_resources() ;          /* Get resources from various places. */
  read_resources() ;          /* Read resources from merged database. */
  get_options(argc, argv) ;   /* Extract command line options. */

  make_arrays() ;             /* Make dynamic arrays, create main frame ... */

  /* 
   * Create baseframe, control panel, tree canvas, folder canvas 
   */

  frame_icon = create_frame_icon() ;

  if ( wno_key == -1 )
    wno_key = xv_unique_key() ;	/* init key to associate wno with */

  XV_SET(Fm.frame[0],
    FRAME_SHOW_FOOTER, TRUE,
    FRAME_NO_CONFIRM, TRUE,
    WIN_CONSUME_PICK_EVENTS,
      ACTION_PROPS, 
      ACTION_COPY, 
      ACTION_PASTE,
      ACTION_FIND_FORWARD, 
      ACTION_FIND_BACKWARD, 
      ACTION_CUT, 
      0,
    XV_KEY_DATA, wno_key,  FM_WIN,
    0);

  if (!defaults_exists("icon.pixmap", "Icon.Pixmap"))
    XV_SET(Fm.frame[0], FRAME_ICON, frame_icon, 0) ;
  else
    {
      tempstr = (char *) defaults_get_string("icon.pixmap",
                                             "Icon.Pixmap", "") ;
      if (tempstr == NULL || *tempstr == '\0' || access(tempstr, R_OK) == -1)
        {
          fm_msg(TRUE, MGET("cannot read icon filename (%s)\n"), tempstr) ;
          xv_usage(LGET("filemgr")) ;
          exit(1) ;
        }
    }
  if (!Fm.frame[0]) ERR_EXIT(Fm.msg[XV_CREATE_ERROR]);

  /* setup the global variables, do immediately after frame creation */
  set_global_vars();
 
  INIT_UI_STUDY();		/* for usability studies */

  Fm.panel = xv_create(Fm.frame[0], PANEL,
    OPENWIN_SHOW_BORDERS, FALSE,
/* 
 *  XXX XView bug 1064373 -- need to set xv_help_data before 
 *  win_is_client_pane, or xv_help_data will be reset to "xview:panel".
 */
    XV_HELP_DATA, "filemgr:Control_Panel",
    WIN_IS_CLIENT_PANE,
    WIN_CONSUME_PICK_EVENT, 
      ACTION_PROPS,
      0,
    0);

  if (!Fm.panel) ERR_EXIT(Fm.msg[XV_CREATE_ERROR]);
  /*
   * Save the corrent panel's Cms.
   */
  Fm.cmd_cms = xv_get(Fm.panel, WIN_CMS); 
 
  fm_create_panel(Fm.panel);
 
  init_ce(Fm.use_ce) ;		/* connect with the classing engine */
  create_frame_drop_site(Fm.frame[FM_WIN], FM_WIN) ;
  fm_create_tree_canvas();
  init_atoms() ;	/* for new dnd events */
  fm_create_folder_canvas(Fm.frame[FM_WIN], FM_WIN);
  if (Fm.dirpath)         STRCPY((char *) Fm.file[0]->path, Fm.dirpath) ;
  else if (getenv("PWD")) STRCPY((char *) Fm.file[0]->path, getenv("PWD")) ;
  else                    STRCPY((char *) Fm.file[0]->path, (char *) Fm.home) ;


#ifdef SEPTREE
  if (Fm.septree == TRUE)
    XV_SET(Fm.file[FM_WIN]->canvas, WIN_BELOW, Fm.panel, 0) ;
#endif /*SEPTREE*/
  fm_init_font();
  fm_init_tree();
  if ( Fm.confirm_delete )
    (void) fm_create_wastebasket();	/* only create if user wants it */

/*
 *  If we are to display in tree mode initially, then we pretend we are in
 *  path mode, and switch.
 */

  if ( Fm.treeview ) 
  {
    Fm.treeview = FALSE;
    fm_switch_tree(NULL, NULL);
  }
 
  Fm.automount = fm_init_automount();
  Fm.running = TRUE;
  fm_display_folder((BYTE) FM_NEW_FOLDER, 0);
  fm_name_icon(Fm.frame[FM_WIN], (char *) Fm.file[FM_WIN]->path) ;
 
/* Catch events on the baseframe and attempts to quit */
  notify_interpose_event_func(Fm.frame[0], Fm_frame_event, NOTIFY_SAFE);
  notify_interpose_event_func(Fm.frame[0], Fm_frame_event, NOTIFY_IMMEDIATE);
  notify_interpose_destroy_func(Fm.frame[0], quit_proc);
 
#ifdef SEPTREE
  if (Fm.septree == TRUE)
    notify_interpose_destroy_func(Fm.tree.frame, destroy_tree);
#endif /*SEPTREE*/

  write_cmdline();
  window_fit_width(Fm.frame[0]);
  window_main_loop(Fm.frame[0]);
 

/* erase the temporary error file */
  UNLINK(Fm.err_file);

  yield_shelf();

  EXIT_UI_STUDY();		/* for usability studies */
  exit(0);
}


void
write_cmdline()        /* Write out user supplied command line options. */
{
  int argc ;
  char *argv[9], buf[MAXLINE] ;

  argc = 0 ;
  if (Fm.check_all == TRUE)            argv[argc++] = "-a" ;
  if (Fm.use_ce    == FALSE)           argv[argc++] = "-C" ;
  if (Fm.dispdir   == FM_DISP_BY_COLS) argv[argc++] = "-c" ;
  if (Fm.dispdir   == FM_DISP_BY_ROWS) argv[argc++] = "-r" ;
  if (Fm.debug     == TRUE)            argv[argc++] = "-D" ;
 
  if (Fm.dirpath != NULL)
    {
      argv[argc++] = "-d" ;
      argv[argc++] = Fm.dirpath ;
    }

  argv[argc++] = "-i" ;
  SPRINTF(buf, "%1d", Fm.interval) ;
  argv[argc++] = buf ;

  XV_SET(Fm.frame[0], FRAME_WM_COMMAND_ARGC_ARGV, argc, argv, 0) ;
}


/*
 * Create the filemgr frame drop site
 */
void
create_frame_drop_site(frame, wno)
Frame frame ;
int wno ;
{
  Xv_drop_site ds = NULL ;
  Rect *r ;
 
  r = (Rect *)xv_get( (Icon)xv_get(Fm.frame[wno], FRAME_ICON), 
                      ICON_IMAGE_RECT) ;

/* When iconic, a dnd drop will be forwarded to this drop site 
 * (the file pane drop site cannot be used since the window manager
 * delivers improper X & Y locations on iconic drops).  Since the
 * drop site is created with the frame as a parent, the event will
 * be delivered to the frame_event proc, which will in turn send
 * it to the canvas_event (file pane event) proc.
 */

  ds = (Xv_drop_site)xv_create(frame, DROP_SITE_ITEM,
    DROP_SITE_ID, 	    	wno,
    DROP_SITE_EVENT_MASK,   	DND_MOTION | DND_ENTERLEAVE,
    DROP_SITE_DEFAULT,		TRUE,
    DROP_SITE_DELETE_REGION,	NULL,
/* some region must be set for this to work */
    DROP_SITE_REGION,		&r,
    0) ;

  if ( !ds )
    fprintf(stderr,
            EGET("filemgr: unable to create frame(%d) icon drop site\n"),
            wno) ;
}


/*
 * Create the filemgr frame icon
 */
Icon
create_frame_icon()
{
  char *tempstr ;
  Icon icon = NULL ;
  Server_image image, mask ;
  static unsigned short icon_bits[] = {
#   include "FileMgr.icon"
  };
  static unsigned short mask_bits[] = {
#   include "FileMgr_mask.icon"
  };

  image = xv_create(0, SERVER_IMAGE,
    SERVER_IMAGE_BITS,  icon_bits,
    SERVER_IMAGE_DEPTH,  1,
    XV_WIDTH,      	64,
    XV_HEIGHT,     	64,
    0);
 
  mask = xv_create(0, SERVER_IMAGE,
    SERVER_IMAGE_BITS,  mask_bits,
    SERVER_IMAGE_DEPTH,  1,
    XV_WIDTH,      	64,
    XV_HEIGHT,     	64,
    0);

  icon = (Icon)xv_create(NULL, ICON, 
    ICON_IMAGE, 	image,
    ICON_MASK_IMAGE, 	mask,
    XV_WIDTH,      	64,
    XV_HEIGHT,     	64,
    WIN_RETAINED,	TRUE,
    ICON_TRANSPARENT,	TRUE,
    0);

  if ( !icon ) ERR_EXIT("Unable to create filemgr frame icon") ;

  if (defaults_exists("icon.footer", "Icon.Footer"))
    {
      tempstr = (char *) defaults_get_string("icon.footer", "Icon.Footer", "") ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      read_str(&iconlabel, tempstr) ;
      XV_SET(icon, XV_LABEL, iconlabel, 0) ;
    }
  return(icon) ;
}


/* 
 *  Intercept XView error calls.
 *
 *  Note: you cannot use the name "xv_error_proc"
 */

/*ARGSUSED*/
int
xview_error_proc(object, avlist)
Xv_object object ;
Attr_avlist avlist ;
{
  Attr_avlist attrs ;
  Error_severity severity = ERROR_RECOVERABLE ;

  if (Fm.debug)
    FPRINTF(stderr, "\nXView Error (Intercepted)\n") ;

  for (attrs = avlist; *attrs ; attrs = attr_next(attrs))
  {
    switch((int)attrs[0]) 
    {
      case ERROR_BAD_ATTR:
        if (Fm.debug)
          FPRINTF(stderr, "Bad Attribute:%s\n", attr_name(attrs[1])) ;
        break ;

      case ERROR_BAD_VALUE:
        if (Fm.debug)
          FPRINTF(stderr, "Bad Value (0x%x) for attribute: %s\n", 
                          attrs[1], attr_name(attrs[2])) ;
        break ;

      case ERROR_INVALID_OBJECT:
        if (Fm.debug)
          FPRINTF(stderr, "Invalid Object: %s\n", (char *)attrs[1]) ;
        break ;

      case ERROR_STRING:
        {
          char *c = (char *)attrs[1] ;

          if ( c[strlen(c)] == '\n' )
            c[strlen(c)] = NULL ;
            FPRINTF(stderr, "Error: %s\n", (char *)attrs[1]) ;
        }
        break ;

      case ERROR_PKG:
        if (Fm.debug)
          FPRINTF(stderr, "Package: %s\n", ((Xv_pkg *)attrs[1])->name) ;
        break ;

      case ERROR_SEVERITY:
        severity = attrs[1] ;
        break ;

      default:
        if (Fm.debug)
          FPRINTF(stderr, "Unknown XView error Attribute (%s)\n",
                          (char *)attrs[1]) ;
    }
  }

/* if a critical error or debugging, then core dump */

  if ( severity == ERROR_NON_RECOVERABLE || Fm.debug )
  {
    char *cwd ;		/* current working directory */

    if (!Fm.debug) exit(1) ;
    if ( severity == ERROR_NON_RECOVERABLE )
      FPRINTF(stderr, "Non-recoverable Error: \ndumping core file") ;
    else
      FPRINTF(stderr, "Debug mode: Recoverable Error: \ndumping core file") ;

    cwd = (char *)getcwd(NULL, MAXPATHLEN) ;
    if ( cwd )
      FPRINTF(stderr, " in %s\n", cwd ) ;
    else
      FPRINTF(stderr, "...\n") ;

    abort() ;
  }
  else
  {
    if (Fm.debug)
      FPRINTF(stderr, "Recoverable Error: continuing...\n") ;
    return XV_OK ;
  }
/*NOTREACHED*/
}


int
x_error_proc(display, error)
Display *display;
XErrorEvent *error;
{
  char msg[80];
  char *cwd ;		/* current working directory */

/*  There are two types of error handlers in Xlib; one to handle fatal
 *  conditions, and one to handle error events from the event server.
 *  This function handles the latter, and aborts with a core dump so
 *  we can determine where the X Error really occurred.
 *
 *  Also: you cannot directly or indirectly perform any operations on the
 *  server while in this error handler.  This means no updating the status
 *  line of the filemgr;  instead send messages to stderr.
 */

  XGetErrorText(display, error->error_code, msg, 80);
  FPRINTF(stderr, DGET("\nX Error (intercepted): %s\n"), msg) ;
  FPRINTF(stderr, DGET("Major Request Code   : %d\n"), error->request_code) ;
  FPRINTF(stderr, DGET("Minor Request Code   : %d\n"), error->minor_code) ;
  FPRINTF(stderr, DGET("Resource ID (XID)    : %u\n"), error->resourceid) ;
  FPRINTF(stderr, DGET("Error Serial Number  : %u\n"), error->serial) ;

  if ( Fm.debug )
  {
    FPRINTF(stderr, "Debug mode: dumping core file") ;

    cwd = (char *)getcwd(NULL, MAXPATHLEN) ;
    if ( cwd )
      FPRINTF(stderr, " in %s\n", cwd ) ;
    else
      FPRINTF(stderr, "...\n") ;

    abort() ;
  }
  else
    FPRINTF(stderr, "Ignoring X error...\n") ;

/*NOTREACHED*/
}


/*  Get the resource databases. These are looked for in the following ways:
 *
 *  Classname file in the app-defaults directory. In this case, Classname
 *  is Deskset.
 *
 *  Classname file in the directory specified by the XUSERFILESEARCHPATH
 *  or XAPPLRESDIR environment variable.
 *
 *  Property set using xrdb, accessible through the XResourceManagerString
 *  macro or, if that is empty, the ~/.Xdefaults file.
 *
 *  XENVIRONMENT environment variable or, if not set, .Xdefaults-hostname
 *  file.
 *
 *  DESKSETDEFAULTS environment variable or, if not set, the
 *  ~/.desksetdefaults file
 */

static void
load_resources()
{
  XrmDatabase db ;
  char name[MAXPATHLEN] ;
  char *owhome, *ptr ;
  char *classname = "Deskset" ;
  int len ;

  XrmInitialize() ;
  if ((owhome = getenv("OPENWINHOME")) != NULL)
	{
	  SPRINTF(name, "%s/lib/app-defaults/%s", owhome, classname) ;

/* Get applications defaults file, if any. */

      db = XrmGetFileDatabase(name) ;
      XrmMergeDatabases(db, &rDB) ;
    }

/* Merge server defaults, created by xrdb. If nor defined, use ~/.Xdefaults. */

  if (XResourceManagerString(Fm.display) != NULL)
    db = XrmGetStringDatabase(XResourceManagerString(Fm.display)) ;
  else
    { 
      SPRINTF(name, "%s/.Xdefaults", Fm.home) ;
      db = XrmGetFileDatabase(name) ;
    }
  XrmMergeDatabases(db, &rDB) ;

/*  Open XENVIRONMENT file or, if not defined, the .Xdefaults, and merge
 *  into existing database.
 */

  if ((ptr = getenv("XENVIRONMENT")) == NULL)
    {
      SPRINTF(name, "%s/.Xdefaults-", Fm.home) ;
      len = strlen(name) ;
      GETHOSTNAME(name+len, MAXPATHLEN-len) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &rDB) ;

/*  Finally merge in Deskset defaults via DESKSETDEFAULTS or, if not
 *  defined, the ~/.desksetdefaults file.
 */

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", Fm.home) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &rDB) ;
}


static void
read_resources()    /* Read all possible resources from the database. */
{
  XColor ccol ;
  int boolval, intval ;
  char str[MAXLINE] ;
  Colormap cmap ;

/* Note the resources should not be localized */

/* get custom view properties */

  if (get_str_resource(R_DISPMODE, str))
  {
         if (EQUAL(str, "icon"))    Fm.display_mode = VIEW_BY_ICON ;
    else if (EQUAL(str, "list"))    Fm.display_mode = VIEW_BY_LIST  ;
    else if (EQUAL(str, "content")) Fm.display_mode = VIEW_BY_CONTENT ;
  }
  if (get_str_resource(R_SORTBY, str))
  {
         if (EQUAL(str, "name")) Fm.sortby = SORT_BY_NAME ;
    else if (EQUAL(str, "type")) Fm.sortby = SORT_BY_TYPE ;
    else if (EQUAL(str, "size")) Fm.sortby = SORT_BY_SIZE ;
    else if (EQUAL(str, "date")) Fm.sortby = SORT_BY_TIME ;
  }
  if (get_bool_resource(R_SEEDOT, &boolval)) Fm.see_dot = boolval ; 
  if (get_int_resource(R_STYLE, &intval))  Fm.listopts = intval ;
  /* 
   * we are only interested in the last 6 bits for 6 list options.  
   * Clear all other bits just in case (bug 1061766).
   */
  Fm.listopts = Fm.listopts & 077 ;
  if (get_bool_resource(R_DISPDIR,  &boolval)) Fm.dispdir = !boolval ;

/* get tool properties */

  if (get_int_resource(R_CEBUFN, &intval))
    if (intval >= 0 && intval <= 4096) Fm.ce_bufsize = intval ;

  if (get_str_resource(R_PRINT,   str)) STRCPY((char *)Fm.print_script, str) ;
  if (get_str_resource(R_FILTER,  str)) STRCPY((char *)Fm.filter,       str) ;
  if (get_int_resource(R_NAMEWID, &intval))  Fm.num_file_chars = intval ;
  if (get_bool_resource(R_DELETE, &boolval)) Fm.confirm_delete =  boolval ;
  if (get_bool_resource(R_EDITOR, &boolval)) Fm.editor         = !boolval ;
  if (get_bool_resource(R_SYMLINKS, &boolval)) Fm.follow_links =  boolval ;
  if (get_str_resource(R_OTHERED, str))
    read_str((char **) &Fm.other_editor, str) ;

  if (Fm.other_editor && Fm.other_editor[0] == '\0') set_default(DEF_EDITOR) ;

/* misc values */

  /* The DefaultColormap macro can give the wrong value back.
   * Used CMS_CMAP_ID instead for the information.
   */
  cmap = (Colormap)xv_get((Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), CMS_CMAP_ID) ;

  if (get_bool_resource(R_CENGINE,  &boolval)) Fm.use_ce         =  boolval ;
  if (get_bool_resource(R_TREEVIEW, &boolval)) Fm.treeview       =  boolval ; 
#ifdef SEPTREE
  if (get_bool_resource(R_SEPTREE,  &boolval)) Fm.septree        =  boolval ;
#endif /*SEPTREE*/
  if (get_str_resource(R_DCOLOR, str))
    {
      read_str(&dcolor_res, str) ;
      if (XParseColor(Fm.display, cmap, str, &ccol) != 0)
        {
          Fm.red  [Fm.folder_color + 0] = (ccol.red   >> 8) ;
          Fm.green[Fm.folder_color + 0] = (ccol.green >> 8) ;
          Fm.blue [Fm.folder_color + 0] = (ccol.blue  >> 8) ;
        }
    }

  if (get_str_resource(R_FCOLOR, str))
    {
      read_str(&fcolor_res, str) ;
      if (XParseColor(Fm.display, cmap, str, &ccol) != 0)
        {
          Fm.red  [Fm.folder_color + 1] = (ccol.red   >> 8) ;
          Fm.green[Fm.folder_color + 1] = (ccol.green >> 8) ;
          Fm.blue [Fm.folder_color + 1] = (ccol.blue  >> 8) ;
        }
    }

  if (get_str_resource(R_ACOLOR, str))
    {
      read_str(&acolor_res, str) ;
      if (XParseColor(Fm.display, cmap, str, &ccol) != 0)
        {
          Fm.red  [Fm.folder_color + 2] = (ccol.red   >> 8) ;
          Fm.green[Fm.folder_color + 2] = (ccol.green >> 8) ;
          Fm.blue [Fm.folder_color + 2] = (ccol.blue  >> 8) ;
        }
    }

  if (get_bool_resource(R_WSTATE, &boolval)) 
    Fm.waste_info[0] = ( boolval ? 1 : 0 ) ;
  if (get_int_resource(R_WIXPOS,  &intval))  Fm.waste_info[1] = intval ;
  if (get_int_resource(R_WIYPOS,  &intval))  Fm.waste_info[2] = intval ;
  if (get_int_resource(R_WWXPOS,  &intval))  Fm.waste_info[3] = intval ;
  if (get_int_resource(R_WWYPOS,  &intval))  Fm.waste_info[4] = intval ;
  if (get_int_resource(R_WWIDTH,  &intval))  Fm.waste_info[5] = intval ;
  if (get_int_resource(R_WHEIGHT, &intval))  Fm.waste_info[6] = intval ;
  if (get_str_resource(R_SHTYPE,  str)) read_str(&Fm.shellname, str) ;

  if (get_int_resource(R_MAXWIN,  &intval))  Fm.maxwin = intval ;
  if (Fm.maxwin < 1 || Fm.maxwin > 1000)     Fm.maxwin = MAXWIN ;
}


void
read_str(str, value)
char **str, *value ;
{
  if (*str != NULL) (void) free(*str) ;
  if (value != NULL && strlen(value))
    {
      *str = (char *) malloc((unsigned) (strlen(value) + 1)) ;
      STRCPY(*str, value) ;
    }
  else *str = NULL ;
}


static int
get_bool_resource(rtype, boolval)   /* Get boolean resource from database. */
enum res_type rtype ;
int *boolval ;
{
  char *val, tempstr[MAXLINE] ;
  int len, n ;

  if ((val = get_resource(rtype)) == NULL) return(0) ;
  STRCPY(tempstr, val) ;
  len = strlen(tempstr) ;
  for (n = 0; n < len; n++)
    if (isupper(tempstr[n])) tempstr[n] = tolower(tempstr[n]) ;
  if (EQUAL(tempstr, "true")) *boolval = TRUE ;
  else                        *boolval = FALSE ;
  return(1) ;
}


static int
get_int_resource(rtype, intval)   /* Get integer resource from database. */
enum res_type rtype ;
int *intval ;
{
  char *val ;

  if ((val = get_resource(rtype)) == NULL) return(0) ;
  *intval = atoi(val) ;
  return(1) ;
}


static char *
get_resource(rtype)      /* Get filemgr resource from merged database. */
enum res_type rtype ;
{
  char cstr[MAXLINE], nstr[MAXLINE], str[MAXLINE] ;
  char *str_type[20] ;
  XrmValue value ;

  STRCPY(str, fm_res[(int) rtype]) ;

  if (isupper(appname[0])) appname[0] = tolower(appname[0]) ;
  SPRINTF(nstr, "deskset.%s.%s", appname, str) ;

  if (islower(str[0])) str[0] = toupper(str[0]) ;
  if (islower(appname[0])) appname[0] = toupper(appname[0]) ;
  SPRINTF(cstr, "Deskset.%s.%s", appname, str) ;

  if (XrmGetResource(rDB, nstr, cstr, str_type, &value) == NULL)
    return((char *) NULL) ;
  else return(value.addr) ;
}


static int
get_str_resource(rtype, strval)   /* Get a string resource from database. */
enum res_type rtype ;
char *strval ;
{
  char *val ;

  if ((val = get_resource(rtype)) == NULL) return(0) ;
  STRCPY(strval, val) ;
  return(1) ;
}


int
get_options(argc, argv)
int argc ;
char *argv[] ;
{
  char dir[MAXPATHLEN];  /* -d option directory pathname. */
  void version(), usage() ;

  Progname = *argv ;
  argc-- ;
  argv++ ;
  while (argc > 0)
  {
    if (argv[0][0] == '-')
    {
      switch(argv[0][1])
      {
      case 'a' : Fm.check_all = TRUE ;
           break ;

      case 'C' : Fm.use_ce = FALSE ;
                 break ;

      case 'c' : Fm.dispdir = FM_DISP_BY_COLS ;  /* Display by columns. */
           sdir_given = TRUE;
           break ;

      case 'd' : argc-- ;
           argv++ ;
           if (*argv != NULL && argv[0][0] != '-')
           {
             ds_expand_pathname(*argv, dir);
             if (chdir(dir) == -1)
               /* unable to change directory */
               fm_msg(TRUE, Fm.msg[BAD_START_DIR], dir);
             else
               {
                 Fm.dirpath = (char *) malloc((unsigned int) (strlen(dir) + 1)) ;
                 STRCPY(Fm.dirpath, dir) ;
               }
           }
           else
             /* bad starting directory */
             fm_msg(TRUE, Fm.msg[BAD_START_DIR], dir);
           break ;

      case 'D' : 
           fm_msg(FALSE, Fm.msg[DEBUGGING_ON] ) ;
           Fm.debug = TRUE ;    /* Turn on debugging. */
           break ;

/*
 *	XXX: This case has been added to debug dnd.  It forces filemgr to 
 *	dnd by bits only, and not use mv or cp operations.  This should
 *	be removed for V3.0.1 fcs.
 */
      case 'b' : 
           if ( EQUAL((char *)*argv, "-bybits") )
             DND_BY_BITS = TRUE ;    /* allow dnd by bits only */
           break ;

      case 'i' : argc-- ;
           argv++ ;
           Fm.interval = UPDATE_INTERVAL ;
           if (*argv != NULL && argv[0][0] != '-')
           {
             Fm.interval = atoi(*argv) ;  /* New interval. */
             if (Fm.interval <= 0 || Fm.interval > 600)
             {
               /* invalid interval found */
               fm_msg(TRUE, Fm.msg[BAD_INTERVAL], 
                 Fm.interval, UPDATE_INTERVAL) ;
               Fm.interval = UPDATE_INTERVAL ;
             }
           }
           else
             /* no interval found */
             fm_msg(TRUE, Fm.msg[NO_INTERVAL], Fm.interval);
           break ;

      case 'r' : Fm.dispdir = FM_DISP_BY_ROWS ;   /* Display by rows. */
           sdir_given = TRUE;
           break ;

      case 'v' : version(Progname) ;	/* Display version information */
      case '?' : usage(appname) ;       /* Display usage message. */
      default  : usage(appname) ;       /* Display usage message. */
      }
    }
    argc-- ;
    argv++ ;
  }
}


void
version(progname)
char *progname ;
{
  
  unsigned short cvn, rvn ;     /* compiled & runtime version number */
  char *rvs ;             	/* compiled & runtime version string */
  int cmajor, cminor, cdot, cpatch ;
  int rmajor, rminor, rdot, rpatch ;
  char buf[16] ;
 
  cvn = XV_VERSION_NUMBER ;
  sprintf(buf, "%d", cvn) ;
  cmajor = (int)(buf[0]-48) ;   /* subtract 48 to get from ascii to int */
  cminor = (int)(buf[1]-48) ;
  cdot   = (int)(buf[2]-48) ;
  cpatch = (int)(buf[3]-48) ;
 
  rvn = xv_version_number ;     
  sprintf(buf, "%d", rvn) ;
  rmajor = (int)(buf[0]-48) ;   /* subtract 48 to get from ascii to int */
  rminor = (int)(buf[1]-48) ;
  rdot   = (int)(buf[2]-48) ;
  rpatch = (int)(buf[3]-48) ;
 
  rvs = strdup(xv_version_string) ;

  FPRINTF(stderr, "%s version %d.%d.%d rev %d running on %s\n", 
	  progname, cmajor, cminor, cdot, PATCHLEVEL, rvs ? rvs : "ERROR") ;
  if ( cvn != rvn )
  {
    FPRINTF(stderr, "warning: compiled under %d.%d.%d.%d", 
            cmajor, cminor, cdot, cpatch) ;
    FPRINTF(stderr, ", running under %d.%d.%d.%d\n", 
            rmajor, rminor, rdot, rpatch) ;
  }
  EXIT_UI_STUDY();		/* for usability studies */
  exit(0) ;
}


void
usage(progname)
char *progname ;
{
  /* unrecognised arguments were found; give user a usage statement */
  fm_msg(TRUE, Fm.msg[USAGE], progname);
  EXIT_UI_STUDY();		/* for usability studies */
  exit(0) ;
}


/* 
 *  Initialize the Fm_Object struct variables 
 */
void
init_filemgr(fm)
Fm_Object *fm;
{
  char dispenv[MAXLINE] ;
  void setup_messages() ;
  char *buf;
  int i;

  fm->ce_bufsize = 64 ;
  Fm.ce_bufsize  = 64 ;

  fm->dirpath = NULL ;
  fm->other_editor = NULL ;

  fm->maxwin = MAXWIN ;
  Fm.frame = (Frame *)
              LINT_CAST(fm_malloc((unsigned) sizeof(Frame *) * MAXWIN)) ;

  fm->num_win = 2 ;		/* Baseframe, wastebasket */
  setup_messages(fm->msg);	/* setup messages (error, etc.) */
  fm->num_colors = 5 ;
  fm->folder_color = 2 ;
  fm->interval = UPDATE_INTERVAL ;
  fm->interval_timer_off = FALSE ;
#ifdef SEPTREE
  fm->septree      = FALSE ;
  fm->sep_theight  = 300 ;
#endif /*SEPTREE*/
  fm->screen_width = SCREEN_WIDTH ;
  fm->screen_height = SCREEN_HEIGHT ;
  fm->fprops_showing = FALSE ;
  fm->follow_links   = TRUE ;
  fm->use_ce         = TRUE ;

#ifdef DISKETTE_SUPPORT
  fm->num_win++ ;
  fm->frame[DISKETTE]  = NULL ;
  fm->check_diskette   = FALSE ;
  fm->diskette_mounted = FALSE ;
  fm->diskette_fd      = -1 ;
  STRCPY(Fm.diskette_name, "fd0c") ;
#endif /*DISKETTE_SUPPORT*/

#ifdef CD_SUPPORT
  fm->num_win++ ;
  fm->frame[CDISK]     = NULL ;
  fm->check_cd         = FALSE ;
  fm->cd_mounted       = FALSE ;
  fm->cd_fd            = -1 ;
  STRCPY(Fm.cd_name, "sr0") ;
#endif /*CD_SUPPORT*/

  for (i=0; i<7; i++)
    fm->waste_info[i] = -1 ;

  fm->panpix = NULL ;           /* Setup panning variables. */
  fm->panning = FALSE ;
  fm->panx1 = fm->pany1 = fm->panx2 = fm->pany2 = 0 ;

  fm->frame[0] = xv_create(XV_NULL, FRAME_BASE, 
    FRAME_INHERIT_COLORS, TRUE, 0) ;
 
  fm->display = (Display *) xv_get(fm->frame[0], XV_DISPLAY) ;
  SPRINTF(dispenv, "DISPLAY=%s", fm->display->display_name) ;
  read_str(&display_name, dispenv) ;
  putenv(display_name) ;

/* Store value of $HOME; we use it often enough! */
 
  if ((buf = getenv("HOME")) && (i = strlen(buf)))
  {
    fm->home = (WCHAR *) fm_malloc((unsigned)i+1);
    STRCPY((char *)fm->home, buf);

/* First slot in history array always contains the home folder*/
    fm->history[0] = fm->home;
    fm->nhistory++;
  }
  else
  {
    fm_msg(TRUE, Fm.msg[NEED_HOME_VAR]);
    EXIT_UI_STUDY();            /* for usability studies */
    exit(1);
  }

/* Is this a color monitor? */
  i = (int)xv_get(Fm.frame[FM_WIN], WIN_DEPTH) ;
  if ( i < 8)
    Fm.color = FALSE;
  else
    Fm.color = TRUE;

/* Check for 3d appearance - have to get from .Xdefaults */
  Fm.three_d = FALSE;
  if (Fm.color)
  {
    buf = defaults_get_string("openwindows.3dlook.color",
                              "OpenWindows.3DLook.Color", "True");
    if ((*buf == 'T') || (*buf == 't'))
    Fm.three_d = TRUE;
  }

/* Need to read in colors before creating canvas */
  if (Fm.three_d) {
    Fm.folder_color += N3D_COLORS;
    Fm.num_colors += N3D_COLORS;
  }

/* Initialise X resource strings. */

  acolor_res = NULL ;
  dcolor_res = NULL ;
  fcolor_res = NULL ;

/* custom view properties */

  fm_res[(int) R_DISPMODE] = DGET("viewType") ;
  fm_res[(int) R_SORTBY]   = DGET("sortType") ;
  fm_res[(int) R_SEEDOT]   = DGET("showHidden") ;
  fm_res[(int) R_STYLE]    = DGET("iconListStyle") ;
  fm_res[(int) R_DISPDIR]  = DGET("iconDirectionVertical") ;

/* tool properties */

  fm_res[(int) R_PRINT]    = DGET("printScript") ;
  fm_res[(int) R_FILTER]   = DGET("filterScript") ;
  fm_res[(int) R_NAMEWID]  = DGET("filenameWidth") ;
  fm_res[(int) R_DELETE]   = DGET("confirmDelete") ;
  fm_res[(int) R_EDITOR]   = DGET("useTextedit") ;
  fm_res[(int) R_OTHERED]  = DGET("otherEditor") ;

/* misc properties */

  fm_res[(int) R_CENGINE]  = DGET("useClassingEngine") ;
  fm_res[(int) R_TREEVIEW] = DGET("treeView") ;
  fm_res[(int) R_DCOLOR]   = DGET("documentColor") ;
  fm_res[(int) R_FCOLOR]   = DGET("folderColor") ;
  fm_res[(int) R_ACOLOR]   = DGET("applicationColor") ;
  fm_res[(int) R_WSTATE]   = DGET("wastebasketClosed") ;
  fm_res[(int) R_WIXPOS]   = DGET("wastebasketIconXPosition") ;
  fm_res[(int) R_WIYPOS]   = DGET("wastebasketIconYPosition") ;
  fm_res[(int) R_WWXPOS]   = DGET("wastebasketWindowXPosition") ;
  fm_res[(int) R_WWYPOS]   = DGET("wastebasketWindowYPosition") ;
  fm_res[(int) R_WWIDTH]   = DGET("wastebasketWidth") ;
  fm_res[(int) R_WHEIGHT]  = DGET("wastebasketHeight") ;
  fm_res[(int) R_SHTYPE]   = DGET("shellToolName") ;
  fm_res[(int) R_CEBUFN]   = DGET("classingEngineBufferSize");
  fm_res[(int) R_MAXWIN]   = DGET("maxSubWindows") ;
  fm_res[(int) R_SYMLINKS] = DGET("followSymbolicLinks") ;
#ifdef SEPTREE
  fm_res[(int) R_SEPTREE]  = DGET("separateTreePane") ;
#endif /*SEPTREE*/
}

void
set_global_vars()
{
  char *buf;
  int i;
  extern Rb_tree *IconTree ;
  extern caddr_t get_icon_name() ;
  extern Comparison compare_str() ;

/* Check for placement of scrollbar */
  buf = defaults_get_string("openwindows.scrollbarplacement", 
                            "OpenWindows.ScrollbarPlacement", "right"); 
  if ((*buf == 'L') || (*buf == 'l'))
    Fm.left_scrollbar = TRUE;
  else
    Fm.left_scrollbar = FALSE;

/* Set Fm.black to the value of this screenr's foreground. */
  Fm.black = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                             CMS_FOREGROUND_PIXEL ) ;

/* get the screen display's dimentions */
  i = (int)xv_get(XV_SCREEN_FROM_WINDOW(Fm.frame[0]), SCREEN_NUMBER);
  Fm.screen_width  = XDisplayWidth(Fm.display, i);
  Fm.screen_height = XDisplayHeight(Fm.display, i);

/* setup an error file to write into */
  SPRINTF(Fm.err_file, "/tmp/.FM%d", getpid());

/* read number of characters per icon on tree folder from .Xdefaults */
  nochars = defaults_get_integer_check(
    "deskset.filemanager.numberofcharacters.tree",
    "Deskset.Filemanager.NumberOfCharacters.Tree", 
    3, 1, 255);

/* save the name of the host we are on */
  gethostname(Fm.hostname, MAXHOSTNAMELEN) ;

/* create the global icon tree pointer */
  IconTree = rb_create(get_icon_name, compare_str) ;
}


static Notify_value
quit_proc(frame, status)
Frame frame;
Destroy_status status;
{
  extern void quit_waste() ;
#ifdef CD_SUPPORT
  void cd_quit() ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  void diskette_quit() ;
#endif /*DISKETTE_SUPPORT*/

  switch (status) 
  { 
    case DESTROY_SAVE_YOURSELF:	        /* save current state */
      write_resources();               /* Save .filemgrrc values. */
      break;

    case DESTROY_CHECKING:              /* use to veto a termination request */
      /* do nothing */  
      break;   

    case DESTROY_PROCESS_DEATH:         /* really dying, so save state info */
      /* do nothing */  
      break;   

    case DESTROY_CLEANUP:               /* terminate request; clean up self */ 

#ifdef CD_SUPPORT
      cd_quit() ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
      diskette_quit() ;
#endif /*DISKETTE_SUPPORT*/

/*
 * Since the WB is created with a NULL parent, it will not get destroyed
 * when the main frame is destroyed, so destroy it explicitly.
 */
      if (Fm.frame[WASTE])
        quit_waste() ;

      return(notify_next_destroy_func(frame, status));
  }
  return( NOTIFY_DONE ) ;
}


Notify_value
Fm_frame_event(frame, event, arg, type)  /* Catch key events */
  Frame frame;
  Event *event;
  Notify_arg arg;
  Notify_event_type type;
{
#ifdef UI_STUDY
  static Rect old_pos ;
  Rect new_pos ;
  Boolean no_change = FALSE, moved = FALSE, resized = FALSE ;
  extern ui_output_time(), ui_output() ;
#endif UI_STUDY

  switch(event_action(event))
  {
    case ACTION_CLOSE :
      if ( frame == Fm.frame[WASTE] )
      {
        /* turn off the timer if main frame is closed */
        if ( (int)xv_get(Fm.frame[FM_WIN], FRAME_CLOSED))
          set_timer(0);
      }
      else if (frame == Fm.frame[FM_WIN]) 
      {
        /* turn off the timer if no WB around, or it closed */
        if ( !Fm.frame[WASTE] || (int)xv_get(Fm.frame[WASTE], FRAME_CLOSED))
          set_timer(0);

        /* update the icon label */
        fm_name_icon(frame, (char *) Fm.file[0]->path) ;
      }
      break ;

    case ACTION_OPEN :
      /* turn on timer for any opened window */
      set_timer(Fm.interval) ;
      break ;

    case ACTION_DRAG_COPY :       /* new style dnd drop event */
    case ACTION_DRAG_MOVE :       /* new style dnd drop event */
    {
      Event_Context ec, setup_event_context() ;

      /* create/initialize event context */
      ec = setup_event_context(frame, event) ;

      /* set x & y so next routine will not accidentally find the
       * drop was over some item.
       */
      ec->x = ec->y = -1 ;
      do_new_dnd_drop(ec) ;
      break ;
    }

    case ACTION_DRAG_PREVIEW :    /* new style dnd preview events */
      break ;			  /* ignore */

    case ACTION_DRAG_LOAD :       /* old style dnd drop event */
      break ;			  /* ignore */


    case WIN_RESIZE :
    /* if not a synthetic resize event */
    if ( event_xevent(event)->xconfigure.send_event == 0 )
      ds_resize_text_item(Fm.panel, Path_item) ;

#ifdef UI_STUDY_MAYBE /* need to get only user moves, catches todo now */
      frame_get_rect(frame, &new_pos) ;
      if (old_pos.r_width  != new_pos.r_width ||
          old_pos.r_height != new_pos.r_height)
        resized = TRUE ;
      else if (old_pos.r_left != new_pos.r_left ||
               old_pos.r_top  != new_pos.r_top)
        moved = TRUE ;
      else 
        no_change = TRUE ;

      if (moved) {
        ui_output_time("move\tfrom x=%d, y=%d to x=%D, y=%d\n", 
	old_pos.r_left, old_pos.r_top, new_pos.r_left, new_pos.r_top);
      }

      if (resized) {
        ui_output_time("resize\tfrom w=%d, h=%d to w=%d, h=%d\n", 
	old_pos.r_width, old_pos.r_height, new_pos.r_width, new_pos.r_height);
      }

      /*  keeping this around statically saves a trip to the server */
      old_pos = new_pos ;
#endif UI_STUDY

      break ;

    default :
      if (event_is_up(event)) fm_check_keys(event) ;
  } 
  return(notify_next_event_func(frame, (Notify_event) event, arg, type));
}


int
fm_check_keys(event)     /* PROPS, COPY, PASTE, FIND & CUT keys */
  Event *event;
{
  void fm_cut_to_wastebasket();
  Event_Context ec, setup_event_context() ;
 
  switch (event_action(event))
  {
  case ACTION_STOP :
    KEY_PRESSED(K_STOP) ;	/* for usability studies */
    break ;

  case ACTION_AGAIN :
    KEY_PRESSED(K_AGAIN) ;	/* for usability studies */
    break ;

  case ACTION_PROPS :
    KEY_PRESSED(K_PROPS) ;	/* for usability studies */
    if ( (Boolean)get_first_selection(ALL_WINDOWS) || Fm.tree.selected )
      file_info_popup((Menu)NULL, (Menu_item)NULL);
    else
      fm_props(NULL, NULL);
    break;
 
  case ACTION_REDO :
  case ACTION_UNDO :
    KEY_PRESSED(K_UNDO) ;	/* for usability studies */
    break ;

  case ACTION_FRONT :
    KEY_PRESSED(K_FRONT) ;	/* for usability studies */
    break ;

  case ACTION_COPY :       	/* Clipboard cut: put on shelf */
    KEY_PRESSED(K_COPY) ;	/* for usability studies */
    /* create/initialize event context */
    ec = setup_event_context(event_window(event), event) ;

    /* set x & y so next routine will not accidentally find the
     * drop was over some item.
     */
    ec->x = ec->y = -1 ;
    copy_like_dnd(ec, FALSE);
    break;

  case ACTION_PASTE:
    KEY_PRESSED(K_PASTE) ;	/* for usability studies */

    /* create/initialize event context */
    ec = setup_event_context(event_window(event), event) ;

    /* set x & y so next routine will not accidentally find the
     * drop was over some item.
     */
    ec->x = ec->y = -1 ;
    paste_like_dnd(ec);
    break;
 
  case ACTION_OPEN :
    KEY_PRESSED(K_OPEN) ;	/* for usability studies */
    break ;
 
  case ACTION_FIND_FORWARD  :   /* Find object */
  case ACTION_FIND_BACKWARD :   /* Find object */
    KEY_PRESSED(K_FIND) ;	/* for usability studies */
    fm_find_object(NULL, NULL);
    break;
 
  case ACTION_CUT :    		/* Delete object */
    KEY_PRESSED(K_CUT) ;	/* for usability studies */
    if (Fm.confirm_delete)
      fm_cut_to_wastebasket(NULL, NULL) ;
    else
      fm_delete_selected();     /* Really delete all selected files. */
    break;

  default :
    KEY_PRESSED(K_UNKNOWN) ;
    break ;
  }
}


static void
load_deskset_defs()     /* Load current deskset resource database. */
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if (desksetDB != NULL) XrmDestroyDatabase(desksetDB) ;
  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", Fm.home) ;
      desksetDB = XrmGetFileDatabase(name) ;
    }
  else desksetDB = XrmGetFileDatabase(ptr) ;
}


static void
put_resource(rtype, value)   /* Put filemgr resource into deskset database. */
enum res_type rtype ;
const char *value ;
{
  char resource[MAXLINE] ;

/* Note the resource should not be localized */

  if (isupper(appname[0])) appname[0] = tolower(appname[0]) ;
  SPRINTF(resource, "deskset.%s.%s", appname, fm_res[(int) rtype]) ;
  XrmPutStringResource(&desksetDB, resource, value) ;
}


int
write_resources()     /* Write various X resources to ~/.desksetdefaults. */
{
  Rect wrect ;        /* Position and size of wastebasket */
  int ilocx, ilocy ;
  Xv_Window child ;
  char intval[16], *value ; 
  const char *true = "true" ;
  const char *false = "false" ; 

/* 
 *  Note: resource properties should not be localized 
 */

  load_deskset_defs() ;

/* save custom view properties */

       if (Fm.display_mode == VIEW_BY_ICON)    value = "icon" ;
  else if (Fm.display_mode == VIEW_BY_LIST)    value = "list" ;
  else if (Fm.display_mode == VIEW_BY_CONTENT) value = "content" ;
  put_resource(R_DISPMODE, value) ;
       if (Fm.sortby == SORT_BY_NAME) value = "name" ;
  else if (Fm.sortby == SORT_BY_TYPE) value = "type" ;
  else if (Fm.sortby == SORT_BY_SIZE) value = "size" ;
  else if (Fm.sortby == SORT_BY_TIME) value = "date" ;
  put_resource(R_SORTBY, value) ;
  put_resource(R_SEEDOT,   (Fm.see_dot == TRUE)  ? true : false) ;
  SPRINTF(intval, "%d", Fm.listopts) ;
  put_resource(R_STYLE, intval) ;
  put_resource(R_DISPDIR,  (Fm.dispdir == FALSE) ? true : false) ;

  SPRINTF(intval, "%d", Fm.maxwin) ;
  put_resource(R_MAXWIN,  intval) ;

/* save tool properties */

  SPRINTF(intval, "%d", Fm.ce_bufsize) ;
  put_resource(R_CEBUFN, intval) ;

  if (Fm.print_script != NULL)
    put_resource(R_PRINT, (char *) Fm.print_script) ;
  if (Fm.filter != NULL)
    put_resource(R_FILTER, (char *) Fm.filter) ;
  SPRINTF(intval, "%d", Fm.num_file_chars) ;
  put_resource(R_NAMEWID, intval) ;
  put_resource(R_DELETE,   (Fm.confirm_delete == TRUE)  ? true : false) ;
  put_resource(R_EDITOR,   (Fm.editor         == FALSE) ? true : false) ;
  if (Fm.other_editor != NULL)
    {
      if (Fm.other_editor[0] == '\0') set_default(DEF_EDITOR) ;
      put_resource(R_OTHERED, (char *) Fm.other_editor) ;
    }

/* save misc properties */

  put_resource(R_CENGINE,  (Fm.use_ce   == TRUE)  ? true : false) ;
  put_resource(R_TREEVIEW, (Fm.treeview == TRUE)  ? true : false) ;
  put_resource(R_SYMLINKS, (Fm.follow_links == TRUE) ? true : false) ;
#ifdef SEPTREE
  put_resource(R_SEPTREE,  (Fm.septree  == TRUE)  ? true : false) ;
#endif /*SEPTREE*/

  if (acolor_res != NULL) put_resource(R_ACOLOR, acolor_res) ;
  if (dcolor_res != NULL) put_resource(R_DCOLOR, dcolor_res) ;
  if (fcolor_res != NULL) put_resource(R_FCOLOR, fcolor_res) ;

  if (Fm.shellname != NULL) put_resource(R_SHTYPE, Fm.shellname) ;

  if (Fm.frame[WASTE] != NULL)
    {
      int closed = 0 ;

/*  Note: there is a bug with the frame_get_rect() call on iconic
 *  objects, and it returns incorrect values.  This code should
 *  work once they fix that bug.
 */
      frame_get_rect(Fm.frame[WASTE], &wrect) ;

      XTranslateCoordinates(Fm.display,
        xv_get(xv_get(Fm.frame[WASTE], FRAME_ICON), XV_XID),
        xv_get(xv_get(xv_get(Fm.frame[WASTE], FRAME_ICON), XV_ROOT), XV_XID),
        0, 0, &ilocx, &ilocy, &child) ;

      closed = (int)xv_get(Fm.frame[WASTE], FRAME_CLOSED) ;
      put_resource(R_WSTATE, (closed ? true : false) ) ;

      SPRINTF(intval, "%d", ilocx) ;
      put_resource(R_WIXPOS, intval) ;

      SPRINTF(intval, "%d", ilocy) ;
      put_resource(R_WIYPOS, intval) ;

      SPRINTF(intval, "%d", wrect.r_left) ;
      put_resource(R_WWXPOS, intval) ;

      SPRINTF(intval, "%d", wrect.r_top) ;
      put_resource(R_WWYPOS, intval) ;

      SPRINTF(intval, "%d", wrect.r_width) ;
      put_resource(R_WWIDTH, intval) ;

      SPRINTF(intval, "%d", wrect.r_height) ;
      put_resource(R_WHEIGHT, intval) ;
    }
  save_resources() ;
}


static void
save_resources()
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", Fm.home) ;
      XrmPutFileDatabase(desksetDB, name) ;
    }
  else XrmPutFileDatabase(desksetDB, ptr) ;
}


static int
set_default(def)    /* Nothing or obsolete; set defaults... */
  int def;
{
  register int i;
  static u_char r[3] = {171, 161, 214};
  static u_char g[3] = {160, 214, 161};
  static u_char b[3] = {255, 214, 205};

  switch (def)
  {
    case DEF_VARIOUS : 
      Fm.display_mode = VIEW_BY_ICON;
      Fm.content_types = CON_MONO_ICON | CON_MONO_IMAGE;
      if (Fm.color) Fm.content_types |= CON_COLOR_ICON;
      Fm.sortby = SORT_BY_NAME;
      Fm.see_dot  = FALSE;
      Fm.listopts = 0 ;			/* set list options to nothing */
      Fm.dispdir = FM_DISP_BY_ROWS;
      Fm.editor = FM_TEXTEDIT;
      Fm.confirm_delete = TRUE;
      Fm.num_file_chars = 15;
      Fm.treeview = FALSE;
      break;

    case DEF_PSCRIPT : 

#ifdef SVR4
      STRCPY((char *)Fm.print_script, "cat $FILE | mp -lo | lp");
#else /* SVR4 */
      STRCPY((char *)Fm.print_script, "cat $FILE | mp -lo | lpr");
#endif /* SVR4 */
      break;

    case DEF_FILTER : 
      Fm.filter[0] = 0;
      break;

    case DEF_EDITOR : 

/*  KLUDGE: this value is hardcoded to get around a race condition
 *  in shelltool which does not give vi the proper width and height values
 *  when it is invoked.  The following command will force shelltool to 
 *  sleep for 3 seconds before invoking vi.
 */
      read_str((char **) &Fm.other_editor,
                        "shelltool sh -c \"sleep 3;vi $FILE\"") ;
      break;

    case DEF_COLOR : 
      for (i = 0; i < 3; i++) {
        Fm.red[Fm.folder_color+i] = r[i];
        Fm.green[Fm.folder_color+i] = g[i];
        Fm.blue[Fm.folder_color+i] = b[i];
       }
       break;

    case DEF_SHTYPE :
      read_str(&Fm.shellname, "cmdtool") ;
      break ;

    case DEF_WASTE : 
      Fm.waste_info[0] = 1;	/* iconic WB */
      for (i = 1; i < 7; i++)
        Fm.waste_info[i] = -1;
  }
}


/*
 * Sets an itimer to check for system changes every n seconds,  n=0 disables
 */

int
set_timer(n)
int n;
{
  struct itimerval period;  /* Itimer interval */
  static void itimer_system_check();

  period.it_interval.tv_sec = n;
  period.it_interval.tv_usec = 0;
  period.it_value.tv_sec = n;
  period.it_value.tv_usec = 0;
  (void) notify_set_itimer_func(Fm.frame[FM_WIN], 
                                n > 0 ? (Notify_func) itimer_system_check : 
                                        NOTIFY_FUNC_NULL,
                                ITIMER_REAL, &period, 0);
}


/*
 * itimer notifier proc to check for changed system information
 */
static void
itimer_system_check()   /* ARGS IGNORED */
{
  char curdir[MAXPATHLEN], *fptr, oldcurdir[MAXPATHLEN] ;
  Tree_Pane_Object *tnode ;
  struct stat fstatus;
  register int i ;

#ifdef DISKETTE_SUPPORT
  int chgd ;
#endif /*DISKETTE_SUPPORT*/

#ifdef CD_SUPPORT
  char dname[20] ;
#endif /*CD_SUPPORT*/
 
#ifdef DISKETTE_SUPPORT
  if (Fm.diskette_fd != -1 && Fm.check_diskette)
    if ((ioctl(Fm.diskette_fd, FDKGETCHANGE, &chgd) == 0) &&
        ((chgd & FDKGC_CURRENT) == 0))
      {
        set_timer(0) ;			/* turn timer repaint check off */
        fm_busy_cursor(TRUE, 0) ;
        mount_diskette() ;
        fm_busy_cursor(FALSE, 0) ;
        set_timer(Fm.interval) ;	/* turn timer repaint check back on */
      }
#endif /*DISKETTE_SUPPORT*/

#ifdef CD_SUPPORT
  if (Fm.check_cd == TRUE)
    if (Fm.cd_fd == -1 && Fm.frame[CDISK] == NULL)
      {
        SPRINTF(dname, "/dev/r%s", Fm.cd_name) ;
        if ((Fm.cd_fd = open(dname, O_RDONLY | O_NDELAY)) != -1)
          {
            set_timer(0) ;		/* turn timer repaint check off */
            fm_busy_cursor(TRUE, 0) ;
            mount_cd() ;
            fm_busy_cursor(FALSE, 0) ;
            set_timer(Fm.interval) ;	/* turn timer repaint check back on */
          }
      }
#endif /*CD_SUPPORT*/

/* Loop thru windows and check for changed stat() times.  Note the itimer 
 * should be running always if a Wastebasket exists, in order to change the icon.
 */
  for (i=0; i<Fm.num_win; i++)
  {
    if ( Fm.frame[i] && 
        (i == WASTE || !(int)xv_get(Fm.frame[i], FRAME_CLOSED)) )
    {
      if ( Fm.check_all )
        check_all_files(i) ; 
      else if (stat((char *) Fm.file[i]->path, &fstatus) == 0 )
      {
        if ( fstatus.st_mtime > Fm.mtime[i] )
        {
          fm_display_folder((BYTE) FM_BUILD_FOLDER, i);

/*  If there is a tree view showing, then check to see if the change was the
 *  creation or deletion of any folders, and adjust the tree accordingly.
 */
          if (Fm.treeview) adjust_tree(i);
 
/*  Tree might be out of date; check for new subfolders when you
 *  re-open current folder in tree.
 */
          if (i==0)
            Fm.tree.current->status &= ~TEXPLORE;
        }
      }
      else
        {

/*  The fstat for this directory has failed. Two possible things could have
 *  happened:
 *
 *  1/ The user has moved this directory somewhere else, by some other
 *     process than filemgr. If so, then adjust tree/path view and update
 *     window header.
 *
 *  2/ The user has deleted this directory, by some other process than
 *     filemgr. If so, then tough. S/he'll have to grin and bear it. Having
 *     said that, it's should be possible to improve on this in a future
 *     release; perhaps popping up a notice to state what's happened.
 */

          if (fm_getcwd(curdir, MAXPATHLEN) != NULL)
            {
              STRCPY(oldcurdir, (char *) Fm.file[i]->path) ;
              fm_busy_cursor(TRUE, FM_WIN) ;
              fm_treedeselect() ;
              if (fm_openfile(curdir, (char *) 0, TRUE, i))
                {
                  if (Fm.treeview)
                    {
                      if ((fptr = strrchr(oldcurdir, '/')) != NULL)
                        *fptr++ = NULL ;
                      tnode = path_to_node((WCHAR *)oldcurdir) ;
                      remove_tree_entry(tnode, (WCHAR *)fptr) ;
                      fm_drawtree(TRUE) ;
                    }
                }
              fm_busy_cursor(FALSE, FM_WIN) ;
            }
        }

    }
  }
}


#ifdef CD_SUPPORT
static
mount_cd()
{
 
/*  We have a cd in the player.  If it hasn't been mounted, we'll mount
 *  it on /cd (taking care to create and chmod 755 on this directory)
 *  and display the iconic cd window.
 */
 
  char *av[10] ;
  Boolean already_mounted = FALSE ;        /* By someone else */
  Boolean read_only = FALSE ;
  FILE *fp ;
  char buf[512] ;
  struct stat fstatus ;
  int argc ;
  static char *cddir = "/cdrom" ;
  struct mntent *mnt ;
  char dname[20] ;
  char *mntpnt[MAXPATHLEN] ;
  char support_pgm[256] ;
 
/* Check to see if the cd is mounted by scanning the /dev/mtab file */
 
  STRCPY(mntpnt, cddir) ;
  if (!Fm.cd_mounted)
    if ((fp = setmntent("/etc/mtab", "r")) != NULL)
      {
        SPRINTF(dname, "/dev/%s", Fm.cd_name) ;
        while ((mnt = getmntent(fp)) != NULL)
          if (EQUAL(mnt->mnt_fsname, dname))
            {
              STRCPY(mntpnt, mnt->mnt_dir) ;
              already_mounted = TRUE ;
              break ;
            }
        (void) endmntent(fp) ;
      }

  if (!already_mounted && !Fm.cd_mounted)
    {
      fm_msg(FALSE, "Reading Compact Disk...") ;

/* Setup absolute path the root support program */

      SPRINTF(support_pgm, "%s/bin/xview/fm_mount", getenv("OPENWINHOME")) ;

/* Make directory "/cdrom" if it does not exist */

      if (access(cddir, F_OK) == -1)
        {
          SPRINTF(buf, "%s %s %s", support_pgm, "directory", cddir) ;
          if (fm_run_str(buf, TRUE))
            {

/*  System() puts the exit status of wait in the lower 8 bits, & the exit
 *  status of the shell in the upper 8 bits. Shift over to get the real
 *  status, unless return of 127 which indicates shell could not run.
 */

              if (errno != 127) errno >>= 8 ;
              fm_msg(TRUE,"Unable to make cd directory: %s", sys_errlist[errno]) ;
              return ;
            }
        }    

/* Now mount read-only on /cdrom */
 
      SPRINTF(buf, "%s mountr %s %s", support_pgm, Fm.cd_name, cddir) ;
      if (fm_run_str(buf, TRUE))
        {
 
/* See comment about about system() */
 
          if (errno != 127) errno >>= 8 ;
          fm_msg(TRUE,"Unable to mount compact disk: %s", sys_errlist[errno]) ;
          return ;
        }
      Fm.cd_mounted = TRUE ;
 
/* Clear out status line */
 
      fm_msg(FALSE, "") ;
    }

  fm_create_cd(mntpnt) ;
  CLOSE(Fm.cd_fd) ;
  Fm.cd_fd = -1 ;
}
#endif /*CD_SUPPORT*/


#ifdef DISKETTE_SUPPORT
static
mount_diskette()
{

/*  We have a diskette in the drive.  If it hasn't been mounted, we'll mount
 *  it on /diskette (taking care to create and chmod 755 on this directory)
 *  and display the iconic diskette window.
 */

  Boolean already_mounted = FALSE ;        /* By someone else */
  Boolean read_only = FALSE ;
  FILE *fp ;
  struct stat fstatus ;
  static char *diskette = "/diskette" ;
  struct mntent *mnt ;
  char buf[512], dname[20], *mntpnt[MAXPATHLEN], support_pgm[256] ;

/* Check to see if diskette mounted by scanning the /dev/mtab file */

  STRCPY(mntpnt, diskette) ;
  if (!Fm.diskette_mounted)
    if ((fp = setmntent("/etc/mtab", "r")) != NULL)
      {
        SPRINTF(dname, "/dev/%s", Fm.diskette_name) ;
        while ((mnt = getmntent(fp)) != NULL)
          if (EQUAL(mnt->mnt_fsname, dname))
            {
              STRCPY(mntpnt, mnt->mnt_dir) ;
              already_mounted = TRUE ;
              break ;
            }
        (void) endmntent(fp) ;
      }

  if (!already_mounted && !Fm.diskette_mounted)
    {
      fm_msg(FALSE, "Reading Diskette...") ;

/* Setup absolute path the root support program */

      SPRINTF(support_pgm, "%s/bin/xview/fm_mount", getenv("OPENWINHOME")) ;

/* Make directory "/diskette" if it does not exist */

      if (access(diskette, F_OK) == -1)
        {
          SPRINTF(buf, "%s %s %s", support_pgm, "directory", diskette) ;
          if (fm_run_str(buf, TRUE))
            {
              if (errno != 127) errno >>= 8 ;
              fm_msg(TRUE,"Unable to make directory: %s", sys_errlist[errno]) ;
              return ;
            }
        }

/* Check to see if need to be formatted */

      if ((read(Fm.diskette_fd, buf, 512) < 0) &&
          fm_alert(Fm.frame[0], "This diskette is unformatted.  Format?"))
        {

/*  Not formatted; close device to avoid busy error. We might as well create
 *  a file system at this point.
 */

          CLOSE(Fm.diskette_fd) ;
          SPRINTF(buf, "/bin/fdformat -f /dev/r%s", Fm.diskette_name) ;
          if (fm_run_str(buf, TRUE))
            {
              fm_msg(TRUE,"Unable to format: %s", sys_errlist[errno]) ;
              return ;
            }
          Fm.diskette_fd = open(dname, O_RDONLY | O_NDELAY) ;
          if (create_filesystem(dname)) return ;
        }

/* Need to check if file system exists */

/* Now mount read-write on /diskette */

      SPRINTF(buf, "%s mount %s %s", support_pgm, Fm.diskette_name, diskette) ;
      if (fm_run_str(buf, TRUE))
        {
          SPRINTF(buf, "%s mountr %s %s",
                  support_pgm, Fm.diskette_name, diskette) ;
          if (fm_run_str(buf, TRUE))
            {
              if (errno != 127) errno >>= 8 ;
              fm_msg(TRUE,"Unable to mount diskette: %s", sys_errlist[errno]) ;
              return ;
            }
          read_only = TRUE ;
        }
      Fm.diskette_mounted = TRUE ;

/* Clear out status line */

      fm_msg(FALSE, "") ;
    }

  fm_create_diskette(mntpnt, read_only) ;
  CLOSE(Fm.diskette_fd) ;
  Fm.diskette_fd = -1 ;
}


static
create_filesystem(device)
char *device ;
{
  char buf[MAXPATHLEN] ;
 
  SPRINTF(buf, "/etc/newfs %s", device) ;
  if (fm_run_str(buf, TRUE))
    {
      (void) fm_showerr() ;
      return(-1) ;
    }
  return(0) ;
}
#endif /*DISKETTE_SUPPORT*/


int
check_all_files(wno)    /* Check the status of all files in this window. */
int wno ;
{
  File_Pane_Object **f_p, **l_p ;
  struct stat fstatus ;
  char buf[256] ;

  if (Fm.frame[wno] == NULL) return ;

  if (stat((char *) Fm.file[wno]->path, &fstatus) == 0)
    if (fstatus.st_mtime > Fm.mtime[wno])
      {
        fm_display_folder((BYTE) FM_BUILD_FOLDER, wno) ;
        if (Fm.treeview) adjust_tree(wno) ;
        if (wno == 0) Fm.tree.current->status &= ~TEXPLORE ;
        return ;
      }

  l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects ;
  for (f_p = Fm.file[wno]->object; f_p < l_p; f_p++)
    {
      SPRINTF(buf, "%s/%s", Fm.file[wno]->path, (*f_p)->name) ;
      if (stat(buf, &fstatus) == 0)
        {
          if (fstatus.st_mtime > (*f_p)->mtime ||
              fstatus.st_ctime > (*f_p)->ctime) 
            {

/* Existing file has changed, update the display. */

              fm_display_folder((BYTE) FM_BUILD_FOLDER, wno) ;
              if (Fm.treeview) adjust_tree(wno) ;
              if (wno == 0) Fm.tree.current->status &= ~TEXPLORE ;
              return ;
            }
        }
    }
}
