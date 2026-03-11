/*
 *  @(#)fm.h	4.22 28 Aug 1992
 *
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

#include <sys/param.h>
#include <netdb.h>
#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/cms.h>
#include <xview/panel.h>
#include <xview/font.h>
#include <xview/canvas.h>
#include <xview/cursor.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/dragdrop.h>
#include "../ce/ce.h"
#include "../ce/ce_err.h"

/* Use to compile special filemgr with Internationalization features */

#ifdef OW_I18N
#  	include <locale.h>
#  	include <widec.h>
#  	include <wctype.h>
#  	include <stdlib.h>
#  	include <xview/xv_i18n.h>
#  	define XDRAWSTRING(disp, d, font_set, gc, x, y, str, num_bytes) \
	       XmbDrawString(disp, d, font_set, gc, x, y, str, num_bytes)
#else
#  	define XDRAWSTRING(disp, d, font_set, gc, x, y, str, num_bytes) \
	       XDrawString(disp, d, gc, x, y, str, num_bytes)
#endif /*OW_I18N*/

/* Use to compile special filemgr with usability counters for UI studies */

#ifdef UI_STUDY
#       define INIT_UI_STUDY()      	init_ui_study()
#       define EXIT_UI_STUDY()      	exit_ui_study()
#       define PANEL_PRESSED(pi, event) panel_pressed(pi, event)
#       define MENU_PRESSED(m, mi)      menu_pressed(m, mi)
#       define MENU_GENERATED(mi, op)   menu_generated(mi, op)
#       define KEY_PRESSED(key)         key_pressed(key)
#else
#       define INIT_UI_STUDY()
#       define EXIT_UI_STUDY()
#       define PANEL_PRESSED(pi, event)
#       define MENU_PRESSED(m, mi)
#       define MENU_GENERATED(mi, op)
#       define KEY_PRESSED(key)
#endif

/* ??? what is this for */

#ifdef OS3
#	define mpr_static_static       	mpr_static
#	define dirent      		direct
#endif

/* defined to stop some lint errors */

#ifndef  LINT_CAST
#	ifdef   lint
#		define  LINT_CAST(arg)   (arg ? 0 : 0)
#	else
#		define  LINT_CAST(arg)   (arg)
#	endif /*lint*/
#endif /*LINT_CAST*/

/* For all function declarations, if ANSI then use a prototype. */
 
#if  defined(__STDC__)
#define P(args)  args
#else  /* ! __STDC__ */
#define P(args)  ()
#endif  /* STDC */

#ifdef XGETTEXT
#define  ERRFILE   "fm.error"
#define  LABELFILE "fm.label"
#define  MSGFILE   "fm.message"
#else
extern char *ERRFILE;
extern char *LABELFILE;
extern char *MSGFILE;
#endif

#define  DGET(s)   s
#define  EGET(s)   (char *) dgettext(ERRFILE, s)
#define  LGET(s)   (char *) dgettext(LABELFILE, s)
#define  MGET(s)   (char *) dgettext(MSGFILE, s)

#ifdef SVR4
#  define  FREE(ptr) free(ptr)
#else  /* SVR4 */
#  define  FREE(ptr) if ( !free(ptr) ) perror("FREE memory error")
#endif /* SVR4 */

#define  EQUAL(a, b)      (*a == *b && !strcmp(a, b))
#define  EQUALN(a, b)     (*a == *b && !strncmp(a, b, strlen(b)))

#define  INC              argc-- ; argv++ 

/* Indices into folder icon server image array. */

enum tsv_type { BASICICON, BASICMASK, UNEXPICON, UNEXPMASK,
                OPENICON,  OPENMASK } ;

/* private event codes used in canvas event procs */

#define MY_ASCII    -101        /* private event code for ascii key event */
#define MY_FKEY     -102        /* private event code for funct. key event */

/* defined & used to stop "unused return value" warnings from lint */

#define CHDIR		(void) chdir
#define CLOSE           (void) close
#define CLOSEDIR        (void) closedir
#define DUP2            (void) dup2
#define ENDMNTENT       (void) endmntent
#define EXECVE          (void) execve
#define FCLOSE          (void) fclose
#define FGETS           (void) fgets
#define FPRINTF         (void) fprintf
#define FPUTS           (void) fputs
#define FSEEK           (void) fseek
#define FSTAT           (void) fstat
#define GETHOSTNAME     (void) gethostname
#define KILL            (void) kill
#define MEMCPY          (void) memcpy
#define MKDIR           (void) mkdir
#define READDIR         (void) readdir
#define RENAME          (void) rename
#define SETEUID         (void) seteuid
#define SPRINTF         (void) sprintf
#define SSCANF          (void) sscanf
#define STRCAT          (void) strcat
#define STRCPY          (void) strcpy
#define STRNCPY         (void) strncpy
#define UNLINK          (void) unlink
#define VSPRINTF        (void) vsprintf
#define WRITE           (void) write
#define YP_GET_DEFAULT_DOMAIN   (void) yp_get_default_domain

#define ICON_SET        (void) icon_set     /* XView linting. */
#define NOTIFY_VETO_DESTROY     (void) notify_veto_destroy
#define SELN_QUERY      (void) seln_query
#define TEXTSW_DEFAULT_NOTIFY   (void) textsw_default_notify
#define XV_CREATE       (void) xv_create
#define XV_DESTROY      (void) xv_destroy
#define XV_SET          (void) xv_set

#define ADD_CHILDREN    (void) add_children
#define FM_GETCWD       (void) fm_getcwd
#define FM_REALPATH     (void) fm_realpath
#define FM_SET_PRIMARY_SELECTION  (void) fm_set_primary_selection
#define FM_SHOWERR      (void) fm_showerr
#define SET_SHELF_SELECTION  (void) set_shelf_selection


/* For debugging purposes */

#define LINENO 		printf("--%s[%d]\n",__FILE__, __LINE__);
#define FILE_LINE    	__FILE__, __LINE__
#define ERR_EXIT(s)    	err_exit(FILE_LINE, s)


/*  Messages (error or otherwise) have been set into an array which can
 *  be initialized (and internationalized) later.
 *
 *  These are indices into the message array.
 */

#define MEWIN                    0
#define MENOMEMORY               1
#define MECHDIR                  2
#define MPRINT                   3
#define MECREAT                  4
#define MEDELETE                 5
#define MESELFIRST               6
#define MLINK                    7
#define MPASTECLIPBOARD          8
#define MMOV                     9
#define MSUCCEED                10
#define MCOPY                   11
#define MMOVE                   12
#define MEREAD                  13
#define MCONFIRMDEL             14
#define MEDELFAILED             15
#define MEEXIST                 16
#define MRENAME                 17
#define MERENAMEPERM            18
#define ME2MANYFILES            19
#define MEFIND                  20
#define MERENAME                21
#define MEDATE                  22
#define MEOWNER                 23
#define MSEARCH                 24
#define MEPTY                   25
#define MESELN                  26
#define MHOWTOPASTE             27
#define MENOSELN                28
#define MEHIDDEN                29
#define MECMD                   30
#define MEXEC                   31
#define MEXPANDALL_1            32
#define MEXPANDALL_2            33
#define MYES                    34
#define MNO                     35
#define MLINKEDTO               36
#define MSEARCHING              37
#define MNFILESFOUND            38
#define MNOTHINGFOUND           39
#define MEPROPSSYNTAX           40
#define MMAILAPPEND             41
#define MAPPINSHELLTOOL         42
#define MUNSAVEDEDITS           43
#define MSAVEEDITS              44
#define MDISCARDEDITS           45
#define MCANCEL                 46
#define MMULTSELNS              47
#define MUNKNOWNOWNER           48
#define MUNKNOWNGROUP           49
#define MENTRY                  50
#define DELETE_WASTEBASKET      51
#define NEED_HOME_VAR           52
#define BAD_START_DIR           53
#define DEBUGGING_ON            54
#define BAD_INTERVAL            55
#define NO_INTERVAL             56
#define USAGE                   57
#define XV_CREATE_ERROR         58
#define X_ERROR                 59
#define BAD_TERMINATE           60
#define FILEMGR_VER             61

/*  Be sure to increment this number as you add indices into the message
 *  array above (last entry+1).
 */
#define MAX_MESSAGES    	62	/* Max number of status messages */

/* USEFUL CONSTANTS */

#define DQUOTE                  '"'     /* Double quote. */
#define FM_SUCCESS   		0  	/* Function succeeded */
#define FAILURE      		1  	/* Function failed */
#define FM_EMPTY    		(-1) 	/* indicates an empty array */
#define ALL_WINDOWS    		(-2) 	/* search all windows */
#define N3D_COLORS    		6  	/* Reserved 3D colors */
#define UPDATE_INTERVAL  	5  	/* secs between folder stat */
#define FM_DOC_COLOR  		(Fm.folder_color+1)
#define FM_APP_COLOR  		(Fm.folder_color+2)
#define SB_SIZE                 23      /* Size of scrollbar+gap (panning). */
#define SCREEN_WIDTH  		1158	/* Sun terminal width */
#define SCREEN_HEIGHT  		 898	/* Sun terminal height */
#define NULL_X 			-1 	/* undefined X coord */
#define NULL_Y 			-1 	/* undefined Y coord */

#define FM_SHELL_APP    	0
#define FM_BIN_APP    		1
#define FM_SUNVIEW_APP    	2
#define FM_X_APP    		3

/* X LIB DRAWING CONSTANTS */
#define STIPPLED    		0  	/* FillStippled */
#define O_STIPPLED    		1  	/* FillOpaqueStippled */

/* Window Array Indices */
#define WNO_TREE		-1	/* tree pane window index */
#define FM_WIN      		0  	/* main file pane window index */
#define WASTE      		1  	/* wastebasket window index */
#define WIN_SPECIAL             1       /* last of the "special" windows. */

#ifdef DISKETTE_SUPPORT
#define DISKETTE    		2   	/* diskette window number */
#undef WIN_SPECIAL
#define WIN_SPECIAL             2       /* last of the "special" windows. */
#endif DISKETTE_SUPPORT

#ifdef CD_SUPPORT
#define CDISK                   3       /* compact disk window number. */
#undef WIN_SPECIAL
#define WIN_SPECIAL             3       /* last of the "special" windows. */
#endif CD_SUPPORT

/* View by content types. */

#define CON_MONO_ICON           0x1
#define CON_MONO_IMAGE          0x2
#define CON_COLOR_ICON          0x4

/* MAXIMUMS: */

#define MAXBIND     		128
#define MAXLINE                 120     /* Number of chars in a string. */
#define MAXPATH      		1024  	/* Max number of path characters */
#define MAXFILES    		1024
#define MAXCOLORMAPSIZE     	255
#define FM_MAXHISTORY      	10  	/* Max number of remembered folders */
#define MAXSPLITS               4       /* Max no. splits in a folder pane. */
#define MAXWIN         		8       /* Default max. no. of windows. */
#define MAX_CMD_LEN		512 	/* Max length of UNIX command */



/* MARGINS & GAPS & SCREEN DIMENSIONS: */

#define MARGIN       		3
#define TOP_MARGIN    		10
#define POPUP_COLS    		40  	/* popup frame width */
#define POPUP_ROWS    		18  	/* popup frame height */
#define SCROLLBAR_WIDTH    	20
#define SCROLLBAR_HEIGHT   	14
#define GLYPH_WIDTH    		32
#define GLYPH_HEIGHT    	32
#define PROTO_TOP_MARGIN  	28
#define LIST_HEIGHT       	20  	/* Height of lines in List mode */

/*KEYS: using sun4 keyboard names */

#define K_UNKNOWN      	0
#define K_STOP       	1
#define K_AGAIN       	2
#define K_PROPS       	3
#define K_UNDO       	4
#define K_FRONT       	5
#define K_COPY       	6
#define K_OPEN       	7
#define K_PASTE       	8
#define K_FIND       	9
#define K_CUT      	10

/* OBJECTS: */

#define FT_DIR    		0  /* Tree folder */
#define FT_DOC    		1  /* Generic document */
#define FT_APP    		2  /* Executable */
#define FT_SYS    		3  /* Pipe, socket, /dev stuff... */
#define FT_BAD_LINK    		4  /* Broken symbolic link */
#define FT_DIR_UNEXPLORED  	5  /* Explored folder */
#define FT_DIR_OPEN    		6  /* Open folder */
#define FT_UNCHECKED    	7  /* Unchecked file type */
#define FT_MAX_TYPES    	8

/* TREE STATUS: */

#define PRUNE      		01  /* Pruned? */
#define SYMLINK      		02  /* Symlink? */
#define TEXPLORE    		04  /* Explored this folder? */

/* DISPLAY MODE STYLE */		/* correspond to panel item values */

#define VIEW_BY_ICON    	0  	/* view by icon */
#define VIEW_BY_LIST    	1  	/* view by list */
#define VIEW_BY_CONTENT    	2  	/* view by content */

/* DISPLAY SORT METHOD */		/* correspond to panel item values */

#define SORT_BY_NAME    	0  	/* Sort alphabetically */
#define SORT_BY_TYPE   		1  	/* Sort name within type */
#define SORT_BY_SIZE    	2  	/* Sort by file size */
#define SORT_BY_TIME    	3  	/* Sort by modification time */

/* LIST OPTIONS */

#define LS_PERMS 		0001  /* Display permissions */
#define LS_LINKS   		0002  /* Display links */
#define LS_OWNER    		0004  /* Display owner */
#define LS_GROUP    		0010  /* Display group */
#define LS_SIZE    		0020  /* Display size */
#define LS_DATE    		0040  /* Display date */

#define FM_TEXTEDIT    		0  /* Use textedit editor */
#define FM_OTHER_EDITOR    	1  /* or other */
#define OTHER_EDITOR  "shelltool sh -c \042sleep 3; vi $FILE\042"

#define FM_DISP_BY_ROWS   	0  /* Display list by rows. */
#define FM_DISP_BY_COLS    	1  /* Display list by columns. */

#define FM_NEW_FOLDER    	1  /* display dir in new frame */
#define FM_BUILD_FOLDER    	2  /* display dir in current frame */
#define FM_STYLE_FOLDER    	3  /* Display options have changed */
#define FM_DISPLAY_FOLDER  	4  /* Just display it */
#define FM_SMALLER_FOLDER  	5  /* Smaller folder */

#define FM_COPYCURSOR    	1  /* Copy cursor */
#define FM_MOVECURSOR    	2  /* Move cursor */

#define NTYPES  4         /* Number of operand types */

#define LONG    0
#define STR     1
#define ABYTE   2
#define SHORT   3

#define NOPS    5         /* Number of operators */

#define EQ      0
#define GT      1
#define LT      2
#define STRC    3         /* ...string compare */
#define ANY     4
#define SUB     64        /* ...or'ed in */


/* Folder cursor types. */

#define  OLC_FOLDER_MOVE_DRAG   0
#define  OLC_FOLDER_MOVE_DROP   1
#define  OLC_FOLDERS_MOVE_DRAG  2
#define  OLC_FOLDERS_MOVE_DROP  3
#define  OLC_FOLDER_COPY_DRAG   4
#define  OLC_FOLDER_COPY_DROP   5
#define  OLC_FOLDERS_COPY_DRAG  6
#define  OLC_FOLDERS_COPY_DROP  7

/* Defined Types */

typedef unsigned char WCHAR ;	/* for Internationalization */
typedef unsigned char Boolean ;	/* either TRUE or FALSE */
typedef int (*ROUTINE)() ;    	/* Generic function definition */
typedef unsigned long XPixel ;	/* Xlib color element */
typedef unsigned long XGCMask ;	/* mask used to setup an Xlib gc */
typedef unsigned char BYTE ;
typedef char          SBYTE ;


/* Data Structures */

enum state_type {
  MAYBE_DRAG,           /* possible drag in progress */
  MAYBE_PAN,            /* possible pan in progress */
  MAYBE_MARQUIS,        /* possible marquis selection in progress */
  PAN,                  /* pan in progress */
  MARQUIS,              /* marquis selection in progress */
  INCR_SEL,             /* incremental selection in progress */
  RENAMING,             /* rename in progress */
  RESIZING,             /* canvas resize in progress */
  DND_OVER_ITEM,        /* dragging over an item in progress */
  OPENING,		/* opening an item in progress */
  CLEAR                 /* clear state */
} ;      
 

typedef struct
{
  /* Color group needed for 3d design */

  XPixel white;     /* white color */
  XPixel bg1;       /* background color 1 */
  XPixel bg2;       /* background color 2 */
  XPixel bg3;       /* background color 3 */
  XPixel black;     /* black color */

} Colors3D;


typedef struct
{
  GC      image;    /* GC for image drawing (rop ops) */
  GC      line;     /* GC for line drawing (3d shading) */
  GC      ttext;    /* GC for Tree text and stencil drawing */
  GC      ftext;    /* GC for File text and stencil drawing */
  GC      pangc;    /* GC for panning in tree and folder pane[s]. */
  GC      margc;    /* GC for marquis selection in the folder pane[s]. */
  GC      cursor;   /* GC for drawing images on the cursor */

  XGCValues val;    /* GC values for drawing */
  XGCMask   mask;   /* function mask for GC values */

} GCS;


typedef struct Tree_node	/* Tree Object Structure */
{
  unsigned char *name;          /* Folder name */
  struct Tree_node *parent;     /* Who owns it */
  struct Tree_node *child;      /* Who it owns */
  struct Tree_node *sibling;    /* Peers */
  time_t mtime;                 /* Modified time (when expl'd) */
  short x, y;                   /* Display coord */
  BYTE stack;                   /* Display stack depth */
  BYTE status;                  /* Status; pruned, symlink, etc */

} Tree_Pane_Object ;


typedef struct 			/* Tree Pane Structure */
{
  Frame frame;			/* Frame */
  Canvas canvas;   		/* Canvas */
  Xv_Window pw;    		/* Paintwindow */
  Rect r;          		/* Visible canvas dimensions */
  Tree_Pane_Object *root;       /* Real root of tree '/' */
  Tree_Pane_Object *head;       /* Current root of tree */
  Tree_Pane_Object *sibling;    /* Current root's sibling */
  Tree_Pane_Object *current;    /* Current tree node */
  Tree_Pane_Object *last;       /* Last current tree node */
  Tree_Pane_Object *selected;   /* Selected tree node */

} Tree_Pane ;


typedef struct			/* Tree Pane Attributes */
{
  int icon[FT_MAX_TYPES];      /* Tree icons as server images */
  int mask[FT_MAX_TYPES];      /* Tree Inverted icons */
  int lock;                     /* Locked folder tree icon */

} Tree_Attrs ;


typedef struct
{
  long off;           /* Byte offset into file */
  char type;          /* String, byte, short, int... */
  long mask;          /* If non-zero, mask value */
  char opcode;        /* Test magic value */
  union {
    long    num;      /* if a numeric type */
    char    *str;     /* if a string type */
  } value;
  char *str;          /* Magic number description */
}
FM_MAGIC;
 
typedef struct
{
  char *application ; 		/* Object's action */
  char *iconfile ; 		/* Icon filename */
  Server_image icon ; 		/* Icon */
  char *rgb ; 			/* RGB value */
  u_char color ; 		/* Icon foreground color */
  char *print_method ; 		/* Print method */
  char *color_string ;		/* color string in tns */
} Bind_Object;


typedef struct                  /* Folder Object Structure */
{
  unsigned char *name;          /* File name */
  /* XXX change Pixrect to Drawable */
  Pixrect *image;               /* Contents image */
  BYTE image_depth;             /* Depth of the contents image. */
  short x;                      /* X coordinate */
  short width;                  /* Width of string in pixels */
  BYTE type;                    /* Document, folder, etc */
  Bind_Object *fpo_icon;        /* Ptr into bind database */
  BYTE selected;                /* Selected? */
  SBYTE color;                  /* Icon color */
  u_short mode;                 /* Permissions */
  short nlink;                  /* Number of links */
  int uid;                    /* Owner id */
  int gid;                    /* Group id */
  long size;                    /* file size */
  time_t mtime;                 /* Modify time */
  time_t ctime ;                /* Last changed time. */

/* binding information */

  CE_ENTRY tns_entry ;		/* index to CE type namespace */
  XPixel icon_fg_index ;	/* icon foreground color */
  XPixel icon_bg_index ;	/* icon foreground color */

} File_Pane_Object ;


typedef struct                  /* File Pane Structure (for array) */
{
  Frame frame;			/* Frame */
  Canvas canvas;   		/* Canvas */
  Xv_Window pw;    		/* Paintwindow */
  Drawable xid;                 /* Xlib drawing handle. */
  File_Pane_Object *object[MAXFILES]; /* array of folder objects */
  Rect r ;                      /* Position/size of viewable canvas. */
  int num_objects ;             /* # of objects in folder */
  WCHAR *path ;			/* Current path */

} File_Pane ;


typedef struct			/* File Pane Attributes */
{
  Pixfont *pix_font ;           /* (old XV version) current file pane font */
  Xv_font font ;                /* (new XV version) current file pane font */
  short font_width[96] ;        /* current font character widths */
  struct pr_size font_size ;    /* width & height of standard character */
 
  int icon[FT_MAX_TYPES];      /* Icons as server images */
  int mask[FT_MAX_TYPES];      /* Inverted icons */
  int list_icon[FT_MAX_TYPES]; /* List icons */
  int list_mask[FT_MAX_TYPES]; /* List icons */
  Pixrect *lock;                /* Locked folder icon */

} File_Attrs ;


typedef struct 
{

/* Main Frame and Panel Variables */

  Frame       *frame ;          /* Set of frames including command frame */
  Panel       panel ;           /* main command panel */

  Tree_Pane   tree ;            /* tree pane object */
  Tree_Attrs  treev ;		/* var's affecting all File_Pane objects */

  File_Pane  **file ;           /* Array of File pane objects */
  File_Attrs  filev ;		/* var's affecting all File_Pane objects */

/* Xlib Objects */

  Display *display ;            /* Display id of frame */
  GCS gcs ;

/* Color Variables */

  u_char red[MAXCOLORMAPSIZE] ;
  u_char green[MAXCOLORMAPSIZE] ;
  u_char blue[MAXCOLORMAPSIZE] ;
  Xv_Singlecolor colors[MAXCOLORMAPSIZE] ;
  XPixel xcolors[MAXCOLORMAPSIZE] ;
  Cms cms ;
  Cms cmd_cms ;
  int num_colors ;
  int folder_color ;

/* Variables associated with panning. */

  Pixmap panpix ;               /* Offscreen copy of the panned pane. */
  Xv_Cursor def_cursor ;        /* Default cursor for the panned pane. */
  Xv_Cursor pan_cursor ;        /* Cursor displayed whilst panning. */
  int BRx ;                     /* Bottom-right limits for panning pane. */
  int BRy ;
  int panning ;                 /* Set TRUE when we have to scroll pane. */
  int pansx ;                   /* Current offset of vissible pane portion. */
  int pansy ;
  int TLx ;                     /* Top-left limits for panning pane. */
  int TLy ;
  int panx1 ;                   /* Previous position of the mouse. */
  int pany1 ;
  int panx2 ;                   /* Current position of the mouse. */
  int pany2 ;
  int panw ;                    /* Width of visible pane portion. */
  int panh ;                    /* Height of visible pane portion. */

/* Misc */

  char *cebuf ;          /* Buffer for first n bytes of each file for CE. */
  int ce_bufsize ;       /* Number of chars to read from each file for CE. */

  time_t *mtime ;               /* Array of last modified times. */
  char *dirpath ;               /* Initial directory game on cmdline? */
  char err_file[32] ;
  char *shellname ;             /* Name of the shell "tool" to exec. */
  int maxwin ;         /* Max. no. of frames: main + waste + (n x popups). */
  int num_win ;			/* # of frames: main=1, wastebasket=2 */
  int interval ;
  int interval_timer_off ;      /* Set if interval timer is turned off. */
  int screen_width ;
  int screen_height ; 
#ifdef SEPTREE
  int sep_theight ;             /* Height of the separate tree frame. */
#endif /*SEPTREE*/

/* View popup options */

  short display_mode ;		/* View by [icon|list|content] */
  short sortby ;		/* Sort by [name|type|size|date] */
  Boolean see_dot ;             /* see dot (invisible) files? */
  int listopts ;		/* list options */
  int dispdir ;			/* Display direction. */
  int content_types ;		/* Types of files to view by content */

/* tool props popup options */

  WCHAR print_script[80] ;	/* print script to use */
  WCHAR filter[81] ;		/* Folder filter */
  int num_file_chars ;		/* number of filename chars on the screen */
  Boolean confirm_delete ;      /* confirm deletions */
  short editor ;		/* Which document editor to use */
  WCHAR *other_editor ;         /* other editor to use. */

#ifdef CD_SUPPORT
  Boolean check_cd ;            /* Automatically check compact disk. */
  Boolean cd_mounted ;          /* CD mounted by filemgr? */
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  Boolean check_diskette ;      /* Automatically check diskette. */
  Boolean diskette_mounted ;    /* Diskette mounted by filemgr? */
#endif /*DISKETTE_SUPPORT*/
 

/*  Messages (error or otherwise) will be set into an array which can
 *  be initialized (and internationalized) later.
 */
  WCHAR *msg[MAX_MESSAGES] ;

/*  Wastebasket information. Filemgr tries to extract this information
 *  from the users .filemgrrc file. It is used to position the icon and
 *  the open window for the wastebasket.
 *
 *  [0] - set if wastebasket is closed to an icon.
 *  [1] - x position of the wastebasket icon.
 *  [2] - y position of the wastebasket icon.
 *  [3] - x position of the open wastebasket window.
 *  [4] - y position of the open wastebasket window.
 *  [5] - width of the open wastebasket window.
 *  [6] - height of the open wastebasket window.
 */
  int waste_info[7] ;

  int curr_wno;         /* index to current window in Fm.file[] */
  int system_pid;          /* fm_system() procees id; 0 is no process */
  WCHAR hostname[MAXHOSTNAMELEN] ;		/* name of our host */

  WCHAR *home;                     /* Home folder environment variable */
  int black;                  /* The value of this screens black pixel. */

  WCHAR *history[FM_MAXHISTORY];
  short nhistory;

#ifdef CD_SUPPORT
  WCHAR cd_name[20] ;           /* Compact disk device name. */
  int cd_fd ;                   /* File descriptor for compact disk open. */
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  WCHAR diskette_name[20] ;     /* Diskette device name. */
  int diskette_fd ;             /* File descriptor for diskette open. */
#endif /*DISKETTE_SUPPORT*/

/* State Variables: either TRUE or FALSE */

  Boolean debug ;               /* debugging mode? */
  Boolean check_all ;           /* check dir & file modification times? */
#ifdef SEPTREE
  Boolean septree ;             /* show path/tree in a separate pane? */
#endif /*SEPTREE*/
  Boolean follow_links ;        /* Follow symbolic links? */
  Boolean redraw_tree ;         /* Set if tree view needs redrawing */
  Boolean stopped ;             /* has the Stop key been pressed? */
  Boolean treeview ;            /* showing tree (vs. path) view? */
  Boolean use_ce ;              /* Use classing engine? */
  Boolean running ;             /* filegr in window main loop? */
  Boolean dont_paint ;          /* delay executing full repaint proc? */
  Boolean fixed_font ;          /* fixed width fonts? */
  Boolean fprops_showing ;      /* file properties popup displayed? */
  Boolean color ;               /* color monitor? */
  Boolean three_d ;             /* 3D? (Color inheritance off baseframe) */
  Boolean automount ;           /* automounter running? */
  Boolean writable ;            /* write in current directory? */
  Boolean link ;                /* link rather than copy files? */
  Boolean left_scrollbar ;      /* scrollbar on left? */

} Fm_Object ;


typedef struct
{
  int wno ;               /* window index event occurred in */
  int id ;                /* event id, usually equals event_action(event) */
  int x , y ;             /* x & y coord of event */
  int old_x, old_y ;      /* x & y coord of last event */
  int start_x, start_y ;  /* x & y coord of last down, button press */
  long sec ;              /* time in secs button click occurred */
  long old_sec ;          /* time in secs last button click occurred */
  long usec ;             /* time in usecs button click occurred */
  long old_usec ;         /* time in usecs last button click occurred */

/* The event context is used for both file and tree panes.  The 
 * appropiate pair of fields are set respectively.
 */
  int item ;              /* index number of item selected */
  int old_item ;          /* index number of last item selected */
  Tree_Pane_Object *tree_item ;       /* selected tree item */
  Tree_Pane_Object *old_tree_item ;   /* last selected tree item */

  Event *event ;          /* actual event */
  Boolean down ;          /* button is down? */
  Boolean control ;       /* control key is down? */
  Boolean meta ;          /* meta key is down? */
  Boolean over_item ;     /* over an item in the pane? */
  Boolean over_name ;     /* over an item's filename in the pane? */
  enum state_type state ; /* state of tool when event arrived */
} Event_Context_Object, *Event_Context ;


/* context structure for describing the current drag/drop SEND action */

typedef struct Pitch_File_Struct {
  char *name ;			/* full pathname of file */
  char *data_label ;		/* filename only */
  int   size ;			/* size of file */
  int   wno ;			/* index into Fm.file[wno] array */
  int   index ;			/* index into Fm.file[wno].object array */
  BYTE  type ;			/* same type as in File Pane Objects */
  Atom  type_name_atom ;	/* SUN_TYPE_<tns type name> atom */
} Pitch_File_Object ;

/* Temp buffer size for managing INCR transfers thru
   the selection service */

#define XFER_BUFSIZ   64*1024	/* 64k byte transfer size */

typedef struct Dnd_Send_Struct {
  char hostname[MAXHOSTNAMELEN];/* hostname of sender */
  Selection sel ;
  int item ;                    /* index to filename we are working on */
  int num_items ;               /* number of items */
  Pitch_File_Object *files ;    /* ptr to array of file structs */
  char xfer_buf[XFER_BUFSIZ] ;  /* buffer used to transfer data */
  FILE *fp ;                    /* used to read & transfer file bits */
  Boolean bitsending ;          /* are we transferring bits? */
  Boolean link_copy ;           /* Are we linking in the case of a copy? */
  Boolean cut_to_clipboard ;    /* Are the files in this pitch to be deleted
                                   when the selection is lost? */
} Dnd_Send_Object;

typedef struct Dnd_Send_Struct *Pitch ;

/* context structure for recording display list after dnd action */

typedef struct Dnd_Display_Struct {
  char          *dir_name;
  char          *justify;
  struct Dnd_Display_Struct    *next;
} Dnd_Display_List;


/* context structure for describing the current drag/drop RECEIVE action */

typedef struct Dnd_Receive_Struct {
  Atom *target_list;
  int  num_targets;
  Atom *transport_list;
  int  num_transports;
  char *data_label;
  int  num_items;
  char *src_hostname;           /* name of sender's host */
  char *src_filename;           /* full pathname of file being sent */
  Atom chosen_target;
  Atom chosen_transport;
  int  transfer_state;
  int  processing_stream;
  int  state_mask;
  int  stop_hit;
  int  items_caught;
  char tmpfile[MAXPATHLEN] ;    /* temporary file to store rec'd bits in */
  FILE *fp ;			/* tmpfile pipe/file pointer */
  char destdir[MAXPATHLEN] ;    /* destination dir to send dropped files */

/* These next 2 fields only set if we are dropping onto an object which
 * accepts dnd drops.
 */
  char *over_file ;		/* destination file to send dropped files */
  char *drop_method;            /* drop method to use on destination file */
  int stop_state ;		/* KLUDGE to interrupt the dnd catch */
  Boolean copying ;		/* are we copying or moving the catch */
  Boolean executable ;		/* true if file is executable */
  struct Dnd_Display_Struct *display_list; /* redisplay list for after dnd has finished. */

} Dnd_Receive_Object;
 
typedef struct Dnd_Receive_Struct *Catch ;
 
Boolean another_messed_up_resize P((Event_Context)) ;
Boolean copy_by_filename         P((char *, char *, Catch, int)) ;
Boolean create_server_images     P(()) ;
Boolean exec_drop_method         P((char *, char *, char *, char *, int)) ;
Boolean is_dnd_target            P((File_Pane_Object *)) ;
Boolean move_by_filename         P((char *, char *, Catch)) ;

caddr_t get_icon_name            P((caddr_t)) ;

Catch create_catch               P((Event_Context)) ;

CE_ENTRY get_tns_entry           P((File_Pane_Object *, char *)) ;
CE_ENTRY get_tns_entry_by_bits   P((char *, int)) ;

char *ckalloc                  P((unsigned int)) ;
char *expand_filename          P((char *, char *)) ;
char *expand_keywords          P((char *, char *, char *, char *)) ;
char *fio_get_group            P((int)) ;
char *fio_get_name             P((int)) ;
char *fm_getcwd                P((char *, int)) ;
char *fm_malloc                P((unsigned int)) ;
char *fm_realpath              P((char *, char *)) ;
char *fm_showerr               P(()) ;
char *fm_return_find_selns     P(()) ;
char *get_default_drop_method  P((int)) ;
char *get_default_open_method  P((File_Pane_Object *, int)) ;
char *get_default_print_method P(()) ;
char *get_default_type_name    P((int)) ;
char *get_drop_method          P((File_Pane_Object *)) ;
char *get_file_template        P((File_Pane_Object *, char *)) ;
char *get_open_method          P((File_Pane_Object *)) ;
char *get_print_method         P((File_Pane_Object *)) ;
char *get_tns_attr             P((CE_ENTRY, CE_ATTRIBUTE)) ;
char *get_type_name            P((File_Pane_Object *)) ;
char *make_time                P((time_t *)) ;
char *typed_dir                P((char *)) ;
char *unique_filename          P((char *)) ;

Dnd create_dnd_object          P((Event_Context)) ;

Drawable get_bitmap_content    P((char *)) ;
Drawable get_icon_content      P((char *)) ;
Drawable get_raster_content    P((char *)) ;
Drawable get_xpm_content       P((char *, BYTE *)) ;

Event_Context check_if_over_item      P((Event_Context)) ;
Event_Context setup_event_context     P((Canvas, Event *)) ;

File_Pane_Object *get_first_selection P((int)) ;

Icon create_frame_icon          P(()) ;

int atom_in_list                P((Atom, Atom *, int)) ;
int begin_item_transfer         P((Selection_requestor)) ;
int change_all_list_options     P((int)) ;
int check_all_files             P((int)) ;
int clear_context               P((Catch, int)) ;
int create_drop_site            P((int, Xv_Window)) ;
int cvo_done_proc               P(()) ;
int delete                      P((Menu, Menu_item)) ;
int dnd_catch_proc              P((Selection_requestor, Atom, Atom,
                                   Xv_opaque, unsigned long, int)) ;
int dnd_convert                 P((Selection_owner, Atom *, Xv_opaque *,
                                   long *, int *)) ;
int do_copy                     P((char *, char *)) ;
int do_fastcopy                 P((char *, char *, struct stat *)) ;
int do_marquis_selection        P((Event_Context)) ;
int do_move                     P((char *, char *)) ;
int do_panning                  P((Event_Context)) ;
int draw_ith                    P((register int, register int)) ;
int file_exists                 P((char *, char *)) ;
int file_pane_menu              P((Xv_Window, Event *, int)) ;
int file_text                   P((int, int, int, char *)) ;
int fm_alert                    P((Frame, char *)) ;
int fm_busy_cursor              P((int, int)) ;
int fm_chdir                    P((int)) ;
int fm_check_keys               P((Event *)) ;
int fm_clrmsg                   P(()) ;
int fm_create_panel             P((register Panel)) ;
int fm_create_tree_canvas       P(()) ;
int fm_create_wastebasket       P(()) ;
int fm_cut_node                 P((register Tree_Pane_Object *)) ;
int fm_delete_by_pane           P((int)) ;
int fm_delete_object            P((Menu, Menu_item)) ;
int fm_delete_selected          P(()) ;
int fm_descendant               P((Tree_Pane_Object *, Tree_Pane_Object *)) ;
int fm_destroy_tree             P((register Tree_Pane_Object *)) ;
int fm_devno2wno                P((int))  ;
int fm_display_folder           P((int, int)) ;
int fm_draw_shadow              P((Xv_Window, int, int, int, int)) ;
int fm_drawtree                 P((int)) ;
int fm_duplicate                P((register int, int)) ;
int fm_edit                     P((char *, char *, int, int)) ;
int fm_expand_all_nodes         P((Menu, Menu_item)) ;
int fm_filedeselect             P((int)) ;
int fm_file_scroll_height       P((int)) ;
int fm_find_object              P((Menu, Menu_item)) ;
int fm_get_app_type             P((char *)) ;
int fm_getgid                   P((char *)) ;
int fm_getmyselns               P((char *, int, int, int)) ;
int fm_getpath                  P((register Tree_Pane_Object *, WCHAR *)) ;
int fm_getuid                   P((char *)) ;
int fm_hide_node                P((Menu, Menu_item)) ;
int fm_increment_copy_number    P((char *, char *)) ;
int fm_init_automount           P(()) ;
int fm_init_colormap            P(()) ;
int fm_init_font                P(()) ;
int fm_init_seln                P(()) ;
int fm_init_tree                P(()) ;
int fm_is_double_click          P((long, long, long, long,
                                   int, int, int, int)) ;
int fm_make_panpix              P((int, int)) ;
int fm_match                    P((register char *, register char *)) ;
int fm_match_files              P((int, char *, int)) ;
int fm_name_icon                P((Frame, char *)) ;
int fm_namestripe               P((int)) ;
int fm_new_folder_window        P((char *, char *, int, int)) ;
int fm_openfile                 P((char *, char *, int, int)) ;
int fm_open_folder              P((Menu, Menu_item)) ;
int fm_open_path                P(()) ;
int fm_over_item                P((register int, register int, int,
                                   register int)) ;
int fm_pane_to_pixmap           P((Drawable, int, int)) ;
int fm_paste                    P((Menu, Menu_item)) ;
int fm_paste_seln               P((char *, int)) ;
int fm_props                    P((Menu, Menu_item)) ;
int fm_put_text_on_folder       P((int, register Tree_Pane_Object *, XPixel)) ;
int fm_regex_in_string          P((register char *)) ;
int fm_rename                   P((int, int)) ;
int fm_run_argv                 P((char **, int)) ;
int fm_run_str                  P((char *, int)) ;
int fm_scroll_to                P((int, int)) ;
int fm_select_all               P((Menu, Menu_item)) ;
int fm_set_colormap             P((Xv_Window)) ;
int fm_set_pan_cursor           P((Xv_Window, int)) ;
int fm_set_primary_selection    P(()) ;
int fm_set_root                 P((Menu, Menu_item)) ;
int fm_set_secondary_selection  P(()) ;
int fm_showopen                 P(()) ;
int fm_sort_children            P((Tree_Pane_Object *)) ;
int fm_stopseln                 P(()) ;
int fm_string_to_argv           P((char *, char *[])) ;
int fm_strlen                   P((register char *)) ;
int fm_trans                    P((register int, register int)) ;
int fm_transfer_window          P((int, int)) ;
int fm_treedeselect             P(()) ;
int Fm_tree_feedback            P((register Tree_Pane_Object *,
                                   register Tree_Pane_Object **,
                                   register Tree_Pane_Object **,
                                   Tree_Pane_Object *, WCHAR *)) ;
int fm_update_pan               P((Drawable)) ;
int fm_visiblefolder            P((register Tree_Pane_Object *)) ;
int fm_writable                 P((char *)) ;
int fm_xid2wno                  P((XID)) ;
int gen_tree_folders            P((XFontStruct *, int, int,
                                   int *, int *, int *, int *,
                                   int *, int *, int *, int *)) ;
int get_file_contents           P((FILE *, char *, int)) ;
int get_generic_icon_xid        P((int, int)) ;
int get_icon_xid                P((File_Pane_Object *, int)) ;
int get_item_bits               P((Selection_requestor)) ;
int get_label_width             P((Panel_item)) ;
int get_options                 P((int, char *[])) ;
int get_panel_item_value_width  P((Panel_item, char *)) ;
int get_selections              P((int, char *, int)) ;
int init_atoms                  P(()) ;
int init_ce                     P(()) ;
int init_generic_icons          P(()) ;
int init_generic_list_icons     P(()) ;
int is_selection                P(()) ;
int isempty                     P((WCHAR *)) ;
int load_from_dnd               P((Selection_requestor)) ;
int main                        P((int, char **)) ;
int notice                      P((char *, char *, char *)) ;
int number_selected_items       P((int)) ;
int open_dir                    P((File_Pane_Object *, int)) ;
int open_files                  P((int, int, int, char *, int, int, int)) ;
int open_object                 P((File_Pane_Object *, char *, int, int,
                                   int, char *, int, int, int)) ;
int read_encoded                P((register FILE *, register int,
                                   register unsigned char *, register int)) ;
int really_stop_dnd             P((Selection_requestor, int)) ;
int resize_drop_site            P((Xv_Window, Xv_Window)) ;
int reverse_ith                 P((register int, register int)) ;
int run_cmd                     P((int, char *, int)) ;
int sb_width                    P((Xv_Window)) ;
int server_xid                  P((unsigned short *, int)) ;
int set_event_state             P((Event_Context, enum state_type)) ;
int set_load_state              P((int)) ;
int set_timer                   P((int)) ;
int set_view_values             P(()) ;
int set_waste_icon              P(()) ;
int tree_do_panning             P((Event_Context, Xv_Window)) ;
int tree_pane_menu              P((Xv_Window, Event *)) ;
int tree_set_event_state        P((Event_Context, enum state_type)) ;
int up                          P((Menu, Menu_item)) ;
int write_resources             P(()) ;
int x_error_proc                P((Display *, XErrorEvent *)) ;
int xview_error_proc            P((Xv_object, Attr_avlist)) ;

Menu create_edit_button_menu    P(()) ;
Menu create_file_button_menu    P(()) ;
Menu create_file_pane_menu      P(()) ;
Menu create_goto_button_menu    P(()) ;
Menu create_open_menu           P(()) ;
Menu create_path_pane_menu      P(()) ;
Menu create_props_button_menu   P(()) ;
Menu create_tree_pane_menu      P(()) ;
Menu create_view_button_menu    P(()) ;
Menu create_waste_floating_menu P(()) ;
Menu get_file_pane_menu         P((int)) ;
Menu get_path_pane_menu         P(()) ;
Menu get_tree_pane_menu         P(()) ;
Menu get_waste_pane_menu        P(()) ;

Notify_value Fm_frame_event               P((Frame, Event *,
                                             Notify_arg, Notify_event_type)) ;
Notify_value folder_event                 P((Canvas, register Event *,
                                             Notify_arg, Notify_event_type)) ;
Notify_value rename_panel_interpose_proc  P((Panel, Event *,
                                             Notify_arg, Notify_event_type)) ;
Notify_value wb_quit                      P((Frame, Destroy_status)) ;

Pitch create_pitch                        P((Event_Context, int)) ;

Selection_requestor create_seln_requestor P((Event_Context)) ;

Server_image fm_image                     P((int, int)) ;
Server_image fm_server_image              P((int)) ;
Server_image get_generic_icon_image       P((int, int)) ;
Server_image get_generic_list_icon_image  P((int, int)) ;
Server_image get_generic_list_icon_xid    P((int, int)) ;
Server_image get_icon_server_image        P((File_Pane_Object *, int)) ;
Server_image server_image                 P((unsigned short *, int)) ;

Tree_Pane_Object *fm_infolder             P((int, int)) ;
Tree_Pane_Object *path_to_node            P((WCHAR *)) ;

unsigned char get_hex                     P((int)) ;

unsigned short *ioff                      P((unsigned short *, int)) ;

void add_tree_entry                 P((Tree_Pane_Object *, WCHAR *)) ;
void adjust_directory_view          P((char *)) ;
void adjust_tree                    P((int)) ;
void cleanup_pitch                  P((Pitch)) ;
void close_tmp_file                 P((Catch)) ;
void create_generic_icon_entry      P((int, unsigned short *,
                                            unsigned short *)) ;
void create_generic_list_icon_entry P((int, unsigned short *,
                                            unsigned short *)) ;
void create_frame_drop_site         P((Frame, int)) ;
void custom_print_popup             P((Menu, Menu_item)) ;
void custom_view_popup              P((Menu, Menu_item)) ;
void default_print_proc             P((Menu, Menu_item)) ;
void delete_wastebasket             P((Menu, Menu_item)) ;
void destroy_dnd_object             P((Dnd)) ;
void display_all_folders            P((int, char *)) ;
void do_new_dnd_drop                P((Event_Context)) ;
void draw_icon                      P((int, int, int, int,
                                       File_Pane_Object *)) ;
void draw_list_icon                 P((int, int, int, File_Pane_Object *)) ;
void draw_selected_folder           P((Tree_Pane_Object *, int)) ;
void draw_stencil                   P((int, int, int, int, XPixel, int)) ;
void erase_folder                   P((Tree_Pane_Object *, int)) ;
void file_content                   P((int, int, int, int, Drawable, int)) ;
void file_info_popup                P((Menu, Menu_item)) ;
void file_rop                       P((int, int, int, int, int, Drawable)) ;
void file_stencil                   P((int, int, int, int, Drawable)) ;
void flush_delete_list              P(()) ;
void fio_set_panel_x_values         P(()) ;
void fm_addparent_button            P((Menu, Menu_item)) ;
void fm_copy_to_shelf               P((Menu, Menu_item)) ;
void fm_create_folder_canvas        P((Frame, register int)) ;
void fm_cut_to_shelf                P((Menu, Menu_item)) ;
void fm_cut_to_wastebasket          P((Menu, Menu_item)) ;
void fm_free_argv                   P((char *[])) ;
void fm_link_to_shelf               P((Menu, Menu_item)) ;
void fm_remote_transfer             P((Menu, Menu_item)) ;
void fm_stop                        P(()) ;
void fm_switch_tree                 P((Menu, Menu_item)) ;
void init_filemgr                   P((Fm_Object *)) ;
void init_ui_study                  P(()) ;
void incremental_selection          P((Event_Context, int)) ;
void make_arrays                    P(()) ;
void menu_generated                 P((Menu_item, Menu_generate)) ;
void menu_pressed                   P((Menu, Menu_item)) ;
void open_item                      P((Event_Context, Dnd)) ;
void out_of_memory                  P((unsigned int)) ;
void print_atom_list                P((Atom *, int)) ;
void print_delete_list              P(()) ;
void quit_waste                     P(()) ;
void read_str                       P((char **, char *)) ;
void remove_delete_path             P((WCHAR *)) ;
void remove_tree_entry              P((Tree_Pane_Object *, WCHAR *)) ;
void resize_window_drop_sites       P((int)) ;
void reverse_icon                   P((int, int, int, File_Pane_Object *)) ;
void reverse_list_icon              P((int, int, int, File_Pane_Object *)) ;
void save_delete_path               P((WCHAR *, WCHAR *)) ;
void set_edit_button_menu           P(()) ;
void set_file_button_menu           P(()) ;
void set_global_vars                P(()) ;
void set_goto_button_menu           P(()) ;
void set_pinned_menus               P(()) ;
void set_props_button_menu          P(()) ;
void set_view_button_menu           P(()) ;
void setup_file_dnd_selections      P((Event_Context, Pitch)) ;
void setup_messages                 P((WCHAR *[])) ;
void setup_tree_dnd_selections      P((Event_Context, Pitch)) ;
void start_dnd                      P((Event_Context)) ;
void stop_rename                    P(()) ;
void sys_err_func                   P((int)) ;
void tree_invert                    P((int, int, Drawable)) ;
void tree_rop                       P((int, int, XPixel, Drawable)) ;
void tree_stencil                   P((int, int, Drawable)) ;
void undelete                       P((Menu, Menu_item)) ;
void usage                          P((char *)) ;
void version                        P((char *)) ;
void write_cmdline                  P(()) ;

XPixel convert_color_string         P((char *)) ;
XPixel get_bg_index                 P((File_Pane_Object *)) ;
XPixel get_default_bg_index         P((int)) ;
XPixel get_default_fg_index         P((int)) ;
XPixel get_fg_index                 P((File_Pane_Object *)) ;

Xv_Cursor ds_get_predefined_cursor  P((int)) ;
Xv_Cursor get_drag_cursor           P((int, int, int)) ;
Xv_Cursor get_accept_cursor         P((int, int, int)) ;
Xv_Cursor get_folder_cursor         P((int)) ;
