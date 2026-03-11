#include "xvbench.h"
#include <sys/time.h>

#define ITIMER_NULL ((struct itimerval *)0)

extern int mapped;
extern int isItem;

static void PanelRepaintProc();
static Notify_value TimerFunc();

typedef struct {
    char   *itemName;
    Xv_opaque itemType;
} panels;

static  panels pItems[] =  {
    "panel_button", (Xv_opaque) PANEL_BUTTON,
    "panel_message", (Xv_opaque) PANEL_MESSAGE,
    "panel_choice", (Xv_opaque) PANEL_CHOICE,
    "panel_slider", (Xv_opaque) PANEL_SLIDER,
    "panel_text", (Xv_opaque) PANEL_TEXT,
    "panel_toggle", (Xv_opaque) 0,
    "panel_list",   (Xv_opaque) PANEL_LIST,
    NULL, 0,
};

MapPanelItems()
{
    struct itimerval panelTimer;
    
    panelTimer.it_interval.tv_usec = 0;
    panelTimer.it_interval.tv_sec = 0;
    panelTimer.it_value.tv_usec = 0;
    panelTimer.it_value.tv_sec = 8;
    
    (void) fprintf( stdout,"Painting and mapping panel items....\n");
    if ((map.frame = (Frame) xv_create( NULL, FRAME, 0 )) == NULL ) 
	XvBenchError("Unable to frame panel.\n" );

    if ((map.panel = (Panel) xv_create( map.frame, PANEL, 0 )) == NULL ) 
	XvBenchError("Unable to create panel.\n" );

    (void) notify_set_itimer_func( map.frame, TimerFunc, ITIMER_REAL, &panelTimer,
				       ITIMER_NULL);
    xv_main_loop( map.frame );
}

static Notify_value
TimerFunc( frame, which )
     Notify_client  frame;
     int            which;
{
    Xv_opaque  objects[8];
    int  i=0, y_coor=12;


    while( pItems[i].itemName != NULL )  {
	y_coor += 30;
	if ( (pItems[i].itemType == (Xv_opaque) PANEL_CHOICE ))  {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
	    StartTimer();
	    if (( objects[i] = (Xv_opaque) xv_create( map.panel, pItems[i].itemType, 
					 XV_X, 20,
					 XV_Y, y_coor,
					 XV_WIDTH, 117,
					 XV_HEIGHT, 15,
					 PANEL_LABEL_BOLD, FALSE,
					 PANEL_LABEL_STRING, pItems[i].itemName,
					 PANEL_CHOICE_STRINGS, "Red","Green","Blue",0,
					 0 )) == NULL ) 
		XvBenchError("Unable to create panel button item.\n" );
	}
	else  {
	    if (pItems[i].itemType == (Xv_opaque) 0 )  {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
		StartTimer();
		if (( objects[i] = (Xv_opaque) xv_create( map.panel, PANEL_TOGGLE,
					     XV_X, 20,
					     XV_Y, y_coor,
					     XV_WIDTH, 117,
					     XV_HEIGHT, 15,
					     PANEL_LABEL_BOLD, FALSE,
					     PANEL_LABEL_STRING, pItems[i].itemName,
					     PANEL_CHOICE_STRINGS, "Red","Green","Blue",0,
					     0 )) == NULL ) 
		    XvBenchError("Unable to create panel button item.\n" );

	    }
	    else  {
		if ( (pItems[i].itemType == (Xv_opaque) PANEL_LIST ) )  {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
		    StartTimer();
		    if (( objects[i] = (Xv_opaque) xv_create( map.panel, pItems[i].itemType, 
						 XV_X, 20,
						 XV_Y, y_coor,
						 XV_WIDTH, 117,
						 XV_HEIGHT, 15,
						 PANEL_LABEL_BOLD, FALSE,
						 PANEL_LABEL_STRING, pItems[i].itemName,
						 PANEL_LIST_STRINGS, "Red","Green","Blue",0,
						 0 )) == NULL ) 
			XvBenchError("Unable to create panel button item.\n" );
		}
		else  {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
		    StartTimer();
		    if (( objects[i] = (Xv_opaque) xv_create( map.panel, pItems[i].itemType, 
						 XV_X, 20,
						 XV_Y, y_coor,
						 XV_WIDTH, 117,
						 XV_HEIGHT, 15,
						 PANEL_LABEL_BOLD, FALSE,
						 PANEL_LABEL_STRING, pItems[i].itemName,
						 0 )) == NULL ) 
			XvBenchError("Unable to create panel button item.\n" );
		}
	    }
	}
	ProcessInputQueue();
	StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	PrintTotalTime("%s startup time:", pItems[i++].itemName );
	PrintUsage( 1 ,"Startup Panel_item" );
	sleep(2);
    } /* end while */
    i=0;
    while( pItems[i].itemType )  
        xv_destroy_immediate( objects[i++] );
    xv_destroy_immediate( map.panel );
    xv_destroy_immediate( map.frame );
    return( NOTIFY_DONE );
}

Panels()
{
    XWarpPointer(parms.display,None,DefaultRootWindow(parms.display), 0,0,0,0,0,0);
    StartUpTime();
    DoCrDestroy();
}

DoCrDestroy()
{
    isItem = 0;
    InitBench();
    CreateDestroy( CREATE_PANELS, crOptions ); 
 
    isItem = 1;

    CreateDestroy( PANEL_BUTTONS, panelItems ); 
    CreateDestroy( PANEL_MESSAGES, panelItems ); 
    CreateDestroy( PANEL_CHOICES, panelItems ); 
    CreateDestroy( PANEL_TOGGLES, panelItems ); 
    CreateDestroy( PANEL_LISTS, panelItems ); 
    CreateDestroy( PANEL_SLIDERS, panelItems ); 
    CreateDestroy( PANEL_TEXTS, panelItems ); 

    CloseBench();
}

StartUpTime()
{
    mapOpArr[MAP_PANELS] = 1;
    ObjectMapping();
}

MapPanel()
{
    (void) fprintf( stdout,"Painting and mapping panels....\n");
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    if ((map.panel = (Panel) xv_create( map.frame, PANEL, 
			       WIN_CONSUME_EVENTS, 
			       WIN_MAP_NOTIFY, WIN_REPAINT, 0,
			       PANEL_REPAINT_PROC, PanelRepaintProc, 
			       0 )) == NULL ) 
	XvBenchError("Unable to create panel.\n" );

    (void) notify_interpose_event_func( map.frame, Interposer, NOTIFY_SAFE );
    xv_main_loop( map.frame );
}

static void
PanelRepaintProc( panel, pw )
     Panel  panel;
     Xv_Window pw;
{
	if ( mapped )  {
	    ProcessInputQueue();
            StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	    PrintTotalTime("Panel startup time:");
	    if ( optArr[ELAPSED_T] )
	        PrintUsage( 1 ,"Startup Panel" );
	    xv_destroy_safe(map.panel );
	    xv_destroy_safe( map.frame );
        }
}










