#include <sys/types.h>
#include <sys/stat.h>

#include "xvbench.h"

#define FILE_TO_LOAD  "text_file"
#define NUM_ROWS      40
#define NUM_COLUMNS   80

extern int mapped;
extern int isItem;
extern int count;

static void EventProc();
static void LoadFileProc();

static XVParmRec  text;

Txtsw()
{

    XWarpPointer(parms.display,None,DefaultRootWindow(parms.display), 0,0,0,0,0,0);
    BenchHeader("\nTextsw Benchmark\n" );     
    TxtswCrDs();
    LoadFile();
    InsertDelete();
}

LoadFile()
{
    if ((text.frame = (Frame) xv_create( NULL, FRAME,
			   WIN_CONSUME_EVENTS,
			   WIN_RESIZE, WIN_REPAINT, 0,
			   WIN_EVENT_PROC, LoadFileProc,
			   0 )) == NULL ) 
	XvBenchError("Unable to create frame.\n" );

    if (( text.txtsw = (Textsw) xv_create( text.frame, TEXTSW, 
				      TEXTSW_BLINK_CARET,  FALSE,
				      TEXTSW_CONTENTS, "This textsw intentionally left blank..",
				      TEXTSW_MEMORY_MAXIMUM, TEXTSW_INFINITY,
				      WIN_VERTICAL_SCROLLBAR,  NULL,
				    0 )) == NULL ) 
	XvBenchError("Unable to create textsw.\n" );

    (void) notify_interpose_event_func( text.frame, Interposer, NOTIFY_SAFE );    
    xv_main_loop( text.frame );
}    

static void
LoadFileProc()
{
    int  i=0;
    struct stat buf;
    
    if ( !mapped )
        return;

    if ( stat ( FILE_TO_LOAD, &buf ) == -1 )  {
	perror( "stat" );
	return;
    }

    (void) fprintf( stdout,"Loading %s into textsw\n", FILE_TO_LOAD );     
    (void) fprintf( stdout,"file size:    %ld bytes\n", buf.st_size );
    
    for (i=0; i <= count; i++ ) {
	textsw_reset( text.txtsw,0,0);
	xv_set( text.txtsw, TEXTSW_FILE, FILE_TO_LOAD, 0 );
	if ( i == 0 )  {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
	    StartTimer();	
        }
    }
    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
    PrintRates(count, "Loading rate  :   (file/sec)" );
    PrintUsage( count,"" );
    xv_destroy_immediate( text.txtsw );
    xv_destroy_immediate( text.frame );
    mapped = 0;
    CloseBench();
}

TxtswCrDs()
{
    isItem = 0;
    crArr[CREATE_TEXTSWS] = 1;
    
    Create(); 
    CloseBench();
}

InsertDelete()
{
    BenchHeader("");
    if ((text.frame = (Frame) xv_create( NULL, FRAME,
			   WIN_CONSUME_EVENTS,
			   WIN_RESIZE, WIN_REPAINT, 0,
			   WIN_EVENT_PROC, EventProc,
			   0 )) == NULL ) 
	XvBenchError("Unable to create frame.\n" );

    if (( text.txtsw = (Textsw) xv_create( text.frame, TEXTSW, 
				      TEXTSW_BLINK_CARET,  FALSE,
				      TEXTSW_CONTENTS, "This textsw intentionally left blank..",
				      TEXTSW_MEMORY_MAXIMUM, TEXTSW_INFINITY,
				      WIN_VERTICAL_SCROLLBAR,  NULL,
				    0 )) == NULL ) 
	XvBenchError("Unable to create textsw.\n" );

    (void) notify_interpose_event_func( text.frame, Interposer, NOTIFY_SAFE );    
    xv_main_loop( text.frame );
}    


static void
EventProc( win, event )
Xv_Window  win;
Event   *event;
{
    if ( mapped ) 
        TextBench();
}


TextBench()
{
    int    i, j, numChar;
    static char *line = "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ \n";
    
    (void) fprintf( stdout, "Character Insertion Benchmark.\n" );
    
    textsw_normalize_view( text.txtsw, 0 );
    textsw_reset( text.txtsw,0,0);
    
    /*  Insertion One Character at time */
    CursorOff( (Xv_window) text.txtsw );
    (void) fprintf( stdout, "Inserting %d char at a time\n", 1 );    
    if ( textsw_insert( text.txtsw, "X", 1 ) != 1 )
        XvBenchError( "textsw_insert failed.\n");
    textsw_reset( text.txtsw, 0, 0 );
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    for( i = 0; i < NUM_ROWS; i++ )  {
	for( j=0; j < NUM_COLUMNS; j++ )  {
	    if ( textsw_insert( text.txtsw, "X", 1 ) != 1 )
                XvBenchError( "textsw_insert failed.\n");
	}
	if ( textsw_insert( text.txtsw, "\n", 1 ) != 1 )
	    XvBenchError( "textsw_insert failed.\n");
    }
    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE     
    numChar = NUM_ROWS * NUM_COLUMNS;
    (void) fprintf( stdout,"%d characters\n", numChar );
    PrintRates( numChar,"character rate (chars/sec)" );
    PrintUsage( numChar,"Insert %d",  1 );    

    /*  Insertion 80 Character at time */
    numChar = strlen( line );
    (void) fprintf( stdout, "Inserting %d char at a time\n", numChar );    
    textsw_reset( text.txtsw, 0, 0 );
    if ( textsw_insert( text.txtsw, line, numChar ) != numChar )
        XvBenchError( "textsw_insert failed.\n");
    textsw_reset( text.txtsw, 0, 0 );
    textsw_normalize_view( text.txtsw, 0 );
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    for( i = 0; i < NUM_ROWS; i++ ) 
	if ( textsw_insert( text.txtsw, line, numChar ) != numChar )
                XvBenchError( "textsw_insert failed.\n");

    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE     

    (void) fprintf( stdout,"%d lines\n", NUM_ROWS );
    PrintRates( NUM_ROWS,"lines rate (lines/sec)" );
    PrintUsage( numChar,"Insert %d", numChar );    

    /*  Deletion 80 Character at time */
    textsw_normalize_view( text.txtsw, 0 );
    ProcessInputQueue();
    (void) fprintf( stdout, "Character Deletion Benchmark.\n" );
    (void) fprintf( stdout, "Deleting  %d char at a time\n", numChar ); 
    if ( textsw_insert( text.txtsw, line, numChar ) != numChar )
        XvBenchError( "textsw_insert failed.\n");
    if ( textsw_erase( text.txtsw, 0, numChar ) != numChar )
        XvBenchError( "textsw_erase failed.\n");
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    for ( i=0; i < NUM_ROWS; i++ )
	if ( textsw_erase( text.txtsw, 0, numChar ) != numChar )
                XvBenchError( "textsw_erase failed.\n");
    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE     
    textsw_reset( text.txtsw, 0, 0 );
    (void) fprintf( stdout,"%d lines\n", NUM_ROWS );
    PrintRates( NUM_ROWS,"lines rate (lines/sec)" );
    PrintUsage( numChar,"Delete %d", numChar );    

    xv_destroy_immediate( text.txtsw );
    xv_destroy_immediate( text.frame );
    CloseBench();
}

static
CursorOff( win )
Xv_window  win;
{
    Xv_cursor cur;
    
    cur = (Xv_cursor) xv_get( win, WIN_CURSOR );
    cursor_set( cur, CURSOR_SHOW_CURSOR, FALSE, 0 );
    xv_set( win, WIN_CURSOR, cur, 0 );
}


