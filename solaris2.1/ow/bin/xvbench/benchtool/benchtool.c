
#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#define MAX_STR_SIZE  100

static void		XvSlider();
static void		LogText();
static void		KernelText();
static void            BenchPanel();
static void            All();
static void            BenchTextsw();
static void            Create();
static void            MapObject();
static Menu     RunCreate();
static Menu     StartUp();
static Menu     CreatePulldown();

static int  count=100;      /* default loop value */
 
static char coreName[MAX_STR_SIZE];
static char logName[MAX_STR_SIZE];
extern char *xv_version;

typedef struct {
    Frame   frame;
    Panel   panel;
    Textsw  textsw;
    Menu    menu;
    Icon    icon;
    Display *display;
    Panel_button_item   button;
    Panel_message_item  message;
    Panel_slider_item   slide;
    Panel_text_item     kernelText;
    Panel_text_item     logText;
    Panel_slider_item     slider;
} UI;

UI  ui;

static short I_image[] =
{
#include "benchtool.icon"
};

static short I_mask_image[] =
{
#include "benchtool_mask.icon"
};


static void
KernelText( item, event )
Panel_item  item;
Event       *event;
{
    strcpy( coreName, (char *)xv_get( item, PANEL_VALUE) );
    if ( !strcmp( coreName,"NULL" ) || !strcmp( coreName,"") )
        coreName[0] = '\0';
}

static void
LogText( item, event )
Panel_item  item;
Event       *event;
{
    strcpy( logName, (char *)xv_get( item, PANEL_VALUE) );
}

static void
XvSlider( item, value, event )
Panel_item  item;
int         value;
Event       *event;
{
    count = value;
}

main( argc, argv )
int  argc;
char **argv;
{
    Menu_item   tmpItem;
    char  str[MAX_STR_SIZE];
    Server_image   bench_image, bench_mask_image;
    
    coreName[0] = '\0';
    logName[0] = '\0';
    sprintf( str,"%s", xv_version);
    
    
    /*
     * Initialize XView.
     */
    xv_init(XV_INIT_ARGS, argc, argv, 0);



    bench_image = (Server_image)xv_create(NULL, SERVER_IMAGE,
					 XV_WIDTH,               64,
					 XV_HEIGHT,              64,
					 SERVER_IMAGE_BITS,      I_image,
					 NULL);

    bench_mask_image = (Server_image)xv_create(NULL, SERVER_IMAGE,
					XV_WIDTH,               64,
					XV_HEIGHT,              64,
					SERVER_IMAGE_BITS,      I_mask_image,
					NULL);

    ui.icon = xv_create( (Xv_window) NULL, ICON,
		       ICON_IMAGE,       bench_image,
		       ICON_MASK_IMAGE,  bench_mask_image,
		       0 );

    ui.frame = xv_create( NULL, FRAME,
			 XV_WIDTH, 600,
			 XV_HEIGHT, 460,
			 XV_LABEL, "XView Benchmark",
			 XV_SHOW, TRUE,
			 FRAME_ICON,    ui.icon,
			 FRAME_LEFT_FOOTER, "Please do not move the mouse while benchmark is running.",
			 FRAME_SHOW_FOOTER, TRUE,
			 0);
    ui.display = (Display *) xv_get( ui.frame, XV_DISPLAY );
    ui.panel = xv_create(ui.frame, PANEL, 
			 XV_X, 0,
			 XV_Y, 0,
			 XV_WIDTH, WIN_EXTEND_TO_EDGE,
			 XV_HEIGHT, 124,
			 OPENWIN_SHOW_BORDERS, FALSE,
			 0);
    ui.logText = xv_create(ui.panel, PANEL_TEXT,
			   XV_X, 20,
			   XV_Y, 12,
			   XV_WIDTH, 117,
			   XV_HEIGHT, 15,
			   PANEL_LABEL_STRING, "log file",
			   PANEL_VALUE, "./logfile",
			   PANEL_LAYOUT, PANEL_HORIZONTAL,
			   PANEL_VALUE_DISPLAY_LENGTH, 8,
			   PANEL_MAX_VALUE, 0,
			   PANEL_MIN_VALUE, 0,
			   PANEL_READ_ONLY, FALSE,
			   PANEL_NOTIFY_PROC, LogText,
			   0);
    ui.menu = CreatePulldown();  
    ui.button = xv_create( ui.panel, PANEL_BUTTON,
			  XV_X, 340,
			  XV_Y, 12,
			  XV_WIDTH, 84,
			  XV_HEIGHT, 25,
			  PANEL_LABEL_STRING, "Benchmarks",
			  PANEL_ITEM_MENU, ui.menu,
			  0);
    ui.slider = xv_create(ui.panel, PANEL_SLIDER,
			  XV_X, 20,
			  XV_Y, 42,
			  XV_WIDTH, 272,
			  XV_HEIGHT, 15,
			  PANEL_VALUE, 100,
			  PANEL_SLIDER_WIDTH, 100,
			  PANEL_LABEL_STRING, "Count",
			  PANEL_LAYOUT, PANEL_HORIZONTAL,
			  PANEL_SHOW_RANGE, TRUE,
			  PANEL_SHOW_VALUE, TRUE,
			  PANEL_MIN_VALUE, 1,
			  PANEL_MAX_VALUE, 1000,
			  PANEL_NOTIFY_PROC, XvSlider,
			  0);
    ui.kernelText = xv_create(ui.panel, PANEL_TEXT,
			      XV_X, 20,
			      XV_Y, 72,
			      XV_WIDTH, 117,
			      XV_HEIGHT, 15,
			      PANEL_LABEL_STRING, "Kernel",
			      PANEL_VALUE, "NULL",
			      PANEL_LAYOUT, PANEL_HORIZONTAL,
			      PANEL_VALUE_DISPLAY_LENGTH, 8,
			      PANEL_MAX_VALUE, 0,
			      PANEL_MIN_VALUE, 0,
			      PANEL_READ_ONLY, FALSE,
			      PANEL_NOTIFY_PROC, KernelText,
			      0);
    ui.message = xv_create(ui.panel, PANEL_MESSAGE,
			   XV_X, 20,
			   XV_Y, 102,
			   XV_WIDTH, 41,
			   XV_HEIGHT, 13,
			   PANEL_LABEL_STRING, str,
			   PANEL_LABEL_BOLD, TRUE,
			   0);
    ui.textsw = xv_create(ui.frame, TEXTSW,
			  XV_X, 0,
			  XV_Y, 124,
			  XV_WIDTH, WIN_EXTEND_TO_EDGE,
			  XV_HEIGHT, WIN_EXTEND_TO_EDGE,
			  OPENWIN_SHOW_BORDERS, TRUE,
			  0);
    xv_main_loop( ui.frame );
}


static Menu
CreatePulldown()
{
    Menu_item   tmpItem;
    
    ui.menu = xv_create( XV_NULL, MENU, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Panel", BenchPanel,
			0);
    xv_set( ui.menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_PULLRIGHT_ITEM, "Create/Destroy", RunCreate(),
			0);
    xv_set( ui.menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_PULLRIGHT_ITEM, "Startup", StartUp(),
			0);
    xv_set( ui.menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Textsw", BenchTextsw,
			0);
    xv_set( ui.menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "All", All,
			0);
    xv_set( ui.menu, MENU_APPEND_ITEM, tmpItem, 0 );
    xv_set( ui.menu, MENU_GEN_PIN_WINDOW, ui.frame,"BenchMarks...", 0 );
    return( ui.menu );
}

static Menu
RunCreate()
{
    Menu_item   tmpItem;
    Menu        menu;
    
    menu = (Menu) xv_create( XV_NULL, MENU, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Canvas", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Textsw", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Frame", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Menu", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Icon", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Cursor", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Scrollbar", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Panel", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "CreateAll", Create,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    xv_set( menu, MENU_GEN_PIN_WINDOW, ui.frame,"Create/Destroy", 0 );
    return( menu );
}

static Menu
StartUp()
{
    Menu_item   tmpItem;
    Menu        menu;
    
    menu = (Menu) xv_create( XV_NULL, MENU, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Panel", MapObject,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Frame", MapObject,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "Canvas", MapObject,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    tmpItem = xv_create( XV_NULL, MENUITEM,
			MENU_ACTION_ITEM, "MapAll", MapObject,
			0);
    xv_set( menu, MENU_APPEND_ITEM, tmpItem, 0 );
    xv_set( menu, MENU_GEN_PIN_WINDOW, ui.frame,"Startup", 0 );
    return( menu );
}

static void
BenchPanel()
{
    char cmd[100];

    sprintf( cmd,"xvbench -panel -count %d", count );
    xv_set( ui.frame, FRAME_RIGHT_FOOTER, "Panel Benchmark.", 0 );
    ExecCmd( cmd );
}


static void
All()
{
    char cmd[100];

    sprintf( cmd,"xvbench -all -count %d", count );
    xv_set( ui.frame, FRAME_RIGHT_FOOTER, "All Benchmarks.", 0 );
    ExecCmd( cmd );
}

static void
BenchTextsw()
{
    char cmd[100];

    sprintf( cmd,"xvbench -textsw -count %d", count );
    xv_set( ui.frame, FRAME_RIGHT_FOOTER, "Textsw Benchmark.", 0 );
    ExecCmd( cmd );
}

static void
Create( menu, menuItem )
Menu       menu;
Menu_item  menuItem;
{
    char cmd[100], object[40];

    strcpy( object, (char *) xv_get( menuItem, MENU_STRING ) );
    xv_set( ui.frame, FRAME_RIGHT_FOOTER, "Create/Destroy Benchmark.", 0 );

    if ( !strcmp( object, "Frame" ) )
        sprintf( cmd,"xvbench -create frame -count %d", count );
    else
        if ( !strcmp( object, "Canvas" ) )
            sprintf( cmd,"xvbench -create canvas -count %d", count );
        else
            if ( !strcmp( object, "Menu" ) )
                sprintf( cmd,"xvbench -create menu -count %d", count );
            else
                if ( !strcmp( object, "Textsw" ) )
                    sprintf( cmd,"xvbench -create textsw -count %d", count );
                else
                    if ( !strcmp( object, "Cursor" ) )
                        sprintf( cmd,"xvbench -create cursor -count %d", count );
                    else
                        if ( !strcmp( object, "Icon" ) )
                            sprintf( cmd,"xvbench -create icon -count %d", count );
                        else
                            if ( !strcmp( object, "Scrollbar" ) )
                                sprintf( cmd,"xvbench -create scrollbar -count %d", count );
                            else
                                if ( !strcmp( object, "Panel" ) )
                                    sprintf( cmd,"xvbench -create panel -count %d", count );
                                else
                                    if ( !strcmp( object, "CreateAll" ) )
                                        sprintf( cmd,"xvbench -createall -count %d", count );

    ExecCmd( cmd );
}



static void
MapObject( menu, menuItem )
Menu       menu;
Menu_item  menuItem;
{
    char cmd[100], object[40];

    strcpy( object, (char *) xv_get( menuItem, MENU_STRING ) );
    xv_set( ui.frame, FRAME_RIGHT_FOOTER, "Startup Benchmark.", 0 );

    if ( !strcmp( object, "Frame" ) ) 
	sprintf( cmd,"xvbench -map frame -count %d", count );
    else  
        if ( !strcmp( object, "Canvas" ) )  
	    sprintf( cmd,"xvbench -map canvas -count %d", count );
        else 
            if ( !strcmp( object, "Panel" ) )  
	        sprintf( cmd,"xvbench -map panel -count %d", count );
            else 
                if ( !strcmp( object, "MapAll" ) ) 
	            sprintf( cmd,"xvbench -mapall -count %d", count );
    ExecCmd( cmd );
}

ExecCmd( cmd )
char  *cmd;
{
    int   pid, len;
    char  str[40];
    union wait status;
    struct stat buf;
    
    if ( coreName[0] != '\0' ) {
        sprintf( str," -e %s", coreName );
	strcat( cmd, str );
    }
    if ( logName[0] == '\0' )  
	strcpy( logName,"logfile" );

    sprintf( str," >> %s", logName );

    strcat( cmd, str );
    xv_set( ui.message, PANEL_LABEL_STRING, cmd, 0 );
    ProcessInputQueue();

    /* what size is the log file? */
    if ( stat ( logName, &buf ) == -1 ) 
	/* Assume the file does not exists. Set size to zero. */
	buf.st_size = 0;

    if ((pid = fork()) == -1 )  {
	(void) perror( "fork");
	return;
    }
    else
	if ( pid == 0 )  {  /* child */
	    xv_set( ui.frame, FRAME_BUSY, TRUE, 0 );
	    ProcessInputQueue();
	    (void) execlp( "/bin/sh", "sh", "-c", cmd, (char *)0);
	    fprintf( stderr,"Warning, cannot execute benchmark.\n");
	    (void) perror ("execvp");
	    return;
	}
    /* parent */
    if ( wait ( &status) == -1 )
        (void) perror( "wait");
    xv_set( ui.textsw, TEXTSW_FILE, logName, 0 );
    textsw_normalize_view( ui.textsw, buf.st_size );
    xv_set( ui.message, PANEL_LABEL_STRING, "Benchmark completed.", 0 );
/*
    xv_set( ui.frame, WIN_ALARM, 0 );
*/
    xv_set( ui.frame, FRAME_BUSY, TRUE, 0 );
    xv_set( ui.frame, FRAME_BUSY, FALSE, 0 );
    ProcessInputQueue();
}


/*
 * Keep calling the XView scheduler until there is no more event waiting
 * to be processed.  This is necessary in XView to make sure that we have serviced 
 * all events and all the events that get generated as a result of processing
 * those very events.
 */
ProcessInputQueue()
{
	XSync(ui.display);
	do {
		xv_input_pending(ui.display, XConnectionNumber(ui.display));
		XSync(ui.display, 0);
	} while (QLength(ui.display) != 0);
}
