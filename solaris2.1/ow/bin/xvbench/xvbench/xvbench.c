#include "xvbench.h"
 
static struct nlist nl[] = {
#define X_MBDINIT   0
    { "_mbdinit" },
#define X_CPUTYPE   1
    { "_cpu" },
#define X_PHYSMEM   2
    { "_physmem" },
#define X_VERSION   3
    { "_version" },
#define X_SQZMEM    4
    { "_sqz_total" },
#define X_PAGE_START    5
#define X_HANDSPREAD    10
    { "_minfree" }, { "_slowscan" }, { "_maxpgio" },
    { "_desfree" }, { "_fastscan" }, { "_handspread" },
    { "_lotsfree" },
#define X_PAGE_END  11
#define X_PAGES     12
    { "_pages" },
#define X_EPAGES    13
    { "_epages" },
#define X_MAXMEM    14
    { "_maxmem" },
    { "" }
};

#define SUNW 1

#define FETCH(index, description, variable) \
	kvm_fetch(index, description, (char *)&variable, sizeof (variable))
	 
#define FETCHA(index, description, variable) \
		 kvm_fetch(index, description, (char *)variable, sizeof (variable))
		  

char  *kmemf, nlistf[40];
static kvm_t    *kvm_des;

static struct timeval starttime;
static struct	    rusage buse, ause;

extern int _doprnt();

static float totalTime;
static float rate;

static int FindCrOpt();
static int  retained=0;

static FILE *fptr;

static int   hz, phz, mf;

/* data structures for reading /dev/kmem */
static struct nlist nl2[] = {
	{ "_hz" },
#define	X_HZ		0
	{ "_phz" },
#define	X_PHZ		1
	{ "_cp_time" },
#define X_CP_TIME	2
	{ "_dk_xfer" },
#define	X_DK_XFER	3
	{ "_sum" },
#define X_SUM		4
	{ 0 },
};


static struct 
{
    long     cp_time[CPUSTATES];
    long     dk_xfer[DK_NDRIVE];
    struct   vmmeter  sum;
} atot, btot;

    
static void CanvasProc();
static void MyEventProc();
static void MenuProc();
static Notify_value CursorPoser();
static Notify_value IconInterposer();
static Notify_value FrameProc();

int mapped=0;
int isItem=0;
int count=DEFAULT_COUNT;

static short I_image[] =
{
#include  "xvbench.icon"
};
mpr_static( xvIconPtr, 64, 64, 1, I_image );    


static short C_image[] =
{
#include  "xvbench.cursor"
};
mpr_static( xvCursorPtr, 16, 16, 1, C_image );    


static  char *cmdName;
void PrintTime();
extern char *xv_version;


main( argc, argv )
int  argc;
char **argv;
{
    int  i=0;

    cmdName = argv[0];
    if ( argc == 1 )  {
	(void) fprintf(stderr,"WARNING: No benchmark specified.\n");
	Usage();
	exit(1);
    }
    /* Output command line to results file */
    (void) fprintf( stdout,"\n\n" );
    (void) fprintf( stdout,"Command line: ");
    for ( i=0; i < argc; i++ )  
	(void) fprintf( stdout,"%s ", argv[i] );
    (void) fprintf( stdout,"\n\n");
    
    ParseArgs( argc, argv );
    (void) fprintf(stdout,"%s Benchmark.\n\n", xv_version);

#ifdef SERVER_USAGE
    if ( ps_open_PostScript() == 0 )  
	XvBenchError("ps_open_PostScript: Cannot connect to server.\n");
#endif SERVER_USAGE    

    PrintTime();
    PrintConfig();
    InitBench();
    GetServerName();
    for ( i=0; i<MAX_NUM_ARG; i++ )  {
	if ( optArr[i] ) 
	    switch ( i )  {
	      case  CREATE :  Create();
	                      break;
	      case CREATE_ALL:CreateAll();
	                      break;
	      case PANELS :   Panels();
			      break;
	      case TEXTSWS :  Txtsw();
			      break;
	      case  MAP    :  ObjectMapping();
	                      break;
	      case  MAP_ALL:  ObjectMapping();
	                      break;	
            }
    }
#ifdef SERVER_USAGE
    ps_close_PostScript();
#endif SERVER_USAGE
}

InitBench()
{
    parms.panel = NULL;
    parms.frame = NULL;
    map.panel = NULL;
    map.frame = NULL;

    if ((parms.frame = (Frame) xv_create( NULL, FRAME, 0 )) == NULL ) 
	XvBenchError("xv_create: Failed.\nUnable to create a frame.\n");

    if ( optArr[ELAPSED_T] )
        SetUpKmem();

    if ((parms.panel = (Panel) xv_create( parms.frame, PANEL, 0 )) == NULL ) 
	XvBenchError("Unable to create panel!!\n");

    if ( optArr[DISPLAY] )
        Open_Display( display );
    else
        parms.display = (Display *) xv_get( parms.frame, XV_DISPLAY );
}

GetServerName()
{
    char    hostName[100];

#ifndef VMS
    gethostname (hostName, 100);

    (void) printf ("\n%s server on %s from %s\n",
	    ServerVendor(parms.display),DisplayString(parms.display),hostName);
#else
    (void) printf ("%s server on %s\n",
	    ServerVendor (parms.display), DisplayString (parms.display));
#endif

    /* Get mouse pointer out of the way of the performance window.  On
       software cursor machines it will slow graphics performance.  On
       all current MIT-derived servers it will slow window
       creation/configuration performance. */

    XWarpPointer(parms.display, None, 
		 DefaultRootWindow(parms.display), 0,0,0,0,0,0);
}


void PrintTime()
{
	time_t t;

	t = time((long *)NULL);
	(void) fprintf(stdout, "%s\n", ctime(&t));
}


CheckArg( arg )
char  *arg;
{
	if ( !arg ) {
	    (void) fprintf(stderr,"%s: Illegal argument \"%s\"\n",cmdName,arg);
	    Usage();
	}		  
}

Open_Display( displayName )
char   *displayName;
{
	if ( displayName[0] == '-' ) {
	    (void) fprintf(stderr,"%s: Illegal argument \"%s\"\n",cmdName,displayName);
	    Usage();
	}		  
	if ((parms.display = XOpenDisplay( displayName ) ) == NULL ) {
	    (void) fprintf(stderr,"%s: Unable to open display '%s'\n",cmdName,
		    XDisplayName ( displayName ));
	    Usage();
	}
	xv_set( parms.frame, XV_DISPLAY, parms.display, 0 );
}

ParseArgs( argc, argv )
int  argc;
char **argv;
{
    int  numArg, i=1, j;
    ArgName   argName;
    register cmdLineFlag *slot;
    char     inFileName[STR_SIZE];
    int      noBenchmark=1;
    
    numArg = argc;
    nlistf[0] = '\0';
    bzero((char *) optArr, sizeof optArr );
    while ( (--argc) && (i < numArg) )  {
	slot = FindCmd( argv[i++] );
	argName = (ArgName) ( slot - cmdLineFlags);
	switch ( argName )  {
	case ELAPSED_T :
	    optArr[ELAPSED_T] = 1;
	    CheckArg( argv[i] );
	    strcpy( nlistf, argv[i++] );
	    break;
	case DISPLAY :
	    optArr[DISPLAY] = 1;
	    CheckArg( argv[i] );
	    strcpy( display, argv[i++] );
	    break;
  	case RETAINED : 
	    retained = 1;
       	    break;
  	case  XDRAW :
  	    optArr[XDRAW] = 1;
       	    break;
  	case NUM_EXEC :
	    CheckArg( argv[i] );
  	    count = atoi( argv[i++] );
       	    if ( count < 0 || count > MAX_LOOP_COUNT ) {
		(void) fprintf(stderr,"Bad argument passed to -x.\n");
		(void) fprintf(stderr,"Max number of loops is %d.\n",MAX_LOOP_COUNT);
		exit(1);
	    }
       	    break;
  	case  CREATE : 
      	    optArr[CREATE] = 1;
	    CheckArg( argv[i] );
	    if ( !FindCrOpt( argv[i++], crArr ) ) {
		(void) fprintf(stderr,"%s: Illegal argument \"%s\"\n",
			argv[0],argv[i-1]);
		Usage();
	    }		  
	    noBenchmark = 0;
	    break;
  	case  MAP : 
      	    optArr[MAP] = 1;
	    CheckArg( argv[i] );
	    if ( !FindCrOpt( argv[i++], mapOpArr ) ) {
		(void) fprintf(stderr,"%s: Illegal argument \"%s\"\n",
			argv[0],argv[i-1]);
		Usage();
	    }		  
	    noBenchmark = 0;
	    break;
	case MAP_ALL :
      	    optArr[MAP_ALL] = 1;
	    for (j=0; j < NUM_CR_OPTIONS; j++ )
	        mapOpArr[j] = 1;
	    noBenchmark = 0;
	    break;
  	case ALL :  
  	    optArr[ALL] = 1;
       	    optArr[CREATE_ALL] = 1;
       	    optArr[XDRAW] = 1;
       	    optArr[VECTORS] = 1;
       	    optArr[MAP_ALL] = 1;
	    for (j=0; j < NUM_CR_OPTIONS; j++ )
	        mapOpArr[j] = 1;
	    noBenchmark = 0;
	    break;
 	case CREATE_ALL:
  	    optArr[CREATE_ALL] = 1;
	    noBenchmark = 0;
       	    break;
  	case VECTORS :
  	    optArr[VECTORS] = 1;
       	    break;
  	case TEXTS :
  	    optArr[TEXTS] = 1;
	    noBenchmark = 0;
       	    break;
  	case SCROLL :
  	    optArr[SCROLL] = 1;
	    noBenchmark = 0;
       	    break;
  	case IN_FILE :
	    CheckArg( argv[i] );
  	    strcpy( inFileName, argv[i++] );
       	    if ( (fptr = fopen( inFileName, "r" ) ) == NULL )  {
		perror("fopen");
		(void) fprintf( stderr,"Unable to open %s ......\n\n", inFileName );
		Usage();
	    }
       	    optArr[IN_FILE] =1;
       	    break;
 	case FRAMES :
  	    optArr[FRAMES] = 1;
	    noBenchmark = 0;
       	    break;
  	case CANVASES:
  	    optArr[CANVASES] = 1;
	    noBenchmark = 0;
       	    break;
 	case PANELS:
  	    optArr[PANELS] = 1;
	    noBenchmark = 0;
     	    break;
  	case MENUES:
 	    optArr[MENUES] = 1;
	    noBenchmark = 0;
       	    break;
  	case CURSORS:
  	    optArr[CURSORS] = 1;
	    noBenchmark = 0;
       	    break;
  	case SCROLLBARS:
  	    optArr[SCROLLBARS] = 1;
	    noBenchmark = 0;
       	    break;
 	case TEXTSWS:
  	    optArr[TEXTSWS] = 1;
	    noBenchmark = 0;
       	    break;
  	case TTYS:
  	    optArr[TTYS] = 1;
       	    break;
  	case WINDOWS:
  	    optArr[WINDOWS] = 1;
	    noBenchmark = 0;
       	    break;
  	case ICONS:
  	    optArr[ICONS] = 1;
	    noBenchmark = 0;
       	    break;
  	default :
  	    (void) fprintf(stderr,"%s: Illegal argument \"%s\"\n",argv[0],argv[i-1]);
       	    Usage();
        } /* switch */
    }    
    if ( noBenchmark )  {
	(void) fprintf(stderr,"WARNING: No benchmark specified.\n");
	Usage();
    }
}


Create()
{
    int  i;

    (void) fprintf( stdout,"Create/Destroy Benchmark.\n\n" );
    InitBench();
    XWarpPointer(parms.display, None, 
		 DefaultRootWindow(parms.display), 0,0,0,0,0,0);
    for ( i=0; i<NUM_CR_OPTIONS; i++ )  {
	if ( crArr[i] ) 
    	    switch ( i )  {
	      	  case CREATE_FRAMES :
		    CreateDestroy( CREATE_FRAMES, crOptions ); 
		    break;
	      	  case CREATE_CANVASES:
		    CreateDestroy( CREATE_CANVASES, crOptions ); 
		    break;
	      	  case CREATE_PANELS:    
		    isItem = 0;
		    CreateDestroy( CREATE_PANELS, crOptions ); 
		    break;
	      	  case CREATE_MENUES:   
		    CreateDestroy( CREATE_MENUES, crOptions ); 
		    break;
	      	  case CREATE_CURSORS:  
		    CreateDestroy( CREATE_CURSORS, crOptions ); 
		    break;
	      	  case CREATE_SCROLLBARS:
		    CreateDestroy( CREATE_SCROLLBARS,crOptions ); 
		    break;
	      	  case CREATE_TEXTSWS:
		    CreateDestroy( CREATE_TEXTSWS, crOptions ); 
		    break;
	      	  case CREATE_WINDOWS:  
		    CreateDestroy( CREATE_WINDOWS, crOptions ); 
		    break;
	      	  case CREATE_ICONS:  
		    CreateDestroy( CREATE_ICONS, crOptions ); 
		    break;
	    }	
    }
    CloseBench();
}     

CloseBench()
{
    if ( parms.panel != NULL )
        xv_destroy_immediate( parms.panel );
    if ( parms.frame != NULL )
        xv_destroy_immediate( parms.frame );
    if ( map.panel != NULL )
        xv_destroy_immediate( map.panel );
    if ( map.frame != NULL )
        xv_destroy_immediate( map.frame );
    parms.panel = NULL;
    parms.frame = NULL;
    map.panel = NULL;
    map.frame = NULL;
    fflush( stdout );
    fflush( stderr );
}    


CreateDestroy( objType, option )
int  objType;
crOption *option;
{
    Xv_opaque  data, objects[CDHEAVY+1], *objPtr;
    char  objName[MAX_NAME_SIZE];
    int  i;
    
    data = option[objType].data;
    if ( isItem ) 
	(void) sprintf( objName,"panel_%s", option[objType].name );
    else
        strcpy( objName, option[objType].name );

#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    (void) fprintf( stdout,"Create %d %s objects\n", count, objName ); 
    for (i=0, objPtr = objects; i <= count; i++, objPtr++ ) {
	if ( data == (Xv_opaque) SERVER_IMAGE )
	    *objPtr = xv_create( NULL, SERVER_IMAGE,
				XV_HEIGHT, 1,
				XV_WIDTH, 1,
				SERVER_IMAGE_DEPTH, 1,
				0 );
	else
	    if ((data == (Xv_opaque) MENU) || (data == (Xv_opaque) CURSOR) ||
		(data == (Xv_opaque) SCROLLBAR))
	        *objPtr = xv_create( NULL, data, 0 );
	    else
	        if ( data == (Xv_opaque) ICON )
		    *objPtr = xv_create( NULL, ICON,
					ICON_IMAGE, &xvIconPtr,
					0 );
		else 
		    if ( !data )
		        *objPtr = xv_create( parms.panel, PANEL_TOGGLE, 0 );
		    else
		        *objPtr = xv_create( isItem ? parms.panel : parms.frame, data, 0 );


	if ( *objPtr == 0 )
	    (void) fprintf(stderr, "Object creation failed!!\n" );
	
	if ( i == 0 )
	    StartTimer();
    }
    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
    PrintRates(count, "creation rate   :   (%s/sec)", objName );
    PrintUsage( count,"create %s", objName );

    /* Destroy */
    (void) fprintf(stdout,"Destroy %d %s objects\n",count, objName );
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    for ( i=0, objPtr = objects; i <= count; i++, objPtr++ )  {
	xv_destroy_immediate( *objPtr );
	if ( i == 0 )
	    StartTimer();
    }
    ProcessInputQueue();
    StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
    PrintRates( count,"destruction rate:   (%s/sec)",  objName );
    if ( optArr[ELAPSED_T] )
        PrintUsage( count,"destroy %s",  objName );
}    
	
/*
 * This procedure calculates and prints rates in operations/second.
 * Input -- number of operations, tag args
 */
/*VARARGS*/
PrintRates(va_alist)
va_dcl
{
	va_list ap;
	int number;
	char *fmt;
	float rmin = 0.0, rmax = 0.0;

	va_start(ap);
	number = va_arg(ap, int);
	if (fmt = va_arg(ap, char *))
		(void) vprintf(fmt, ap);
	va_end(ap);

	rate = 0.0;

	if (totalTime > 0.0) {
		rmin = number / (totalTime + ERR);
		rate = number / totalTime;

		if (totalTime > ERR)
			rmax = number / (totalTime - ERR);
	}

	(void) printf(" %.1f (%.1f-%.1f)\n", rate, rmin, rmax);
	if ( !optArr[ELAPSED_T] )
	    (void) fprintf( stdout,"total_time      :   (sec) %f\n\n", totalTime );
}



/*
 *  print_usage outputs the elapsed wall-clock time and key statistics from
 *  the process's rusage data structure.
 */
/*VARARGS*/
PrintUsage(va_alist)
va_dcl
{
    va_list 	ap;
    int 		number, i;
    char 		*fmt;
    char 		tag[256];
    float		user, sys, io;

    if ( !optArr[ELAPSED_T] ) 
        return;
    
    va_start(ap);
    number = va_arg(ap, int);
    if (fmt = va_arg(ap, char *))
        (void) vsprintf(tag, fmt, ap);
    else
        tag[0] = 0;
    va_end(ap);

    (void) printf("count=              %d ops\n", number);
    (void) printf("total_time=         %f sec\n", totalTime);
    user =  1000.0 / number * TIMEDIFF(buse.ru_utime, ause.ru_utime);
    sys =   1000.0 / number * TIMEDIFF(buse.ru_stime, ause.ru_stime);
    (void) printf("response=           %f millisec/op\n", 1000.0 / number * totalTime);
    (void) printf("user=               %f millisec\n", user);
    (void) printf("system=             %f millisec/op\n", sys);
    (void) printf("cpu=                %f millisec/op\n", user + sys);	
    (void) printf("major_faults=       %f faults/100_ops\n", 
	   100.0 / number * (ause.ru_majflt - buse.ru_majflt));
    (void) printf("minor_faults=       %f faults/100_ops\n",
	   100.0 / number * (ause.ru_minflt - buse.ru_minflt));
    (void) printf("reads=              %f reads/100_ops\n",
	   100.0 / number * (ause.ru_inblock - buse.ru_inblock));
    (void) printf("writes=             %f writes/100_ops\n",
	   100.0 / number * (ause.ru_oublock - buse.ru_oublock));
    (void) printf("vol_ctxt_swtches=   %f switches/1000_ops\n", 
	   1000.0 / number * (ause.ru_nvcsw - buse.ru_nvcsw));
    (void) printf("invol_ctxt_swtches= %f switches/1000_ops\n",
	   1000.0 / number * (ause.ru_nivcsw - buse.ru_nivcsw));

    if ( optArr[ELAPSED_T] )  {
	user = 1000.0 / number * 
	(atot.cp_time[CP_USER] + atot.cp_time[CP_NICE] -
	 btot.cp_time[CP_USER] - btot.cp_time[CP_NICE]) / hz;
	sys =  1000.0 / number * 
	(atot.cp_time[CP_SYS] - btot.cp_time[CP_SYS]) / hz;
	(void) printf("total_user=         %f millisec/op\n", user);
	(void) printf("total_system=       %f millisec/op\n", sys);
	(void) printf("total_cpu=          %f millisec/op\n", user + sys);
	io = 0.0;
	for (i = 0; i < DK_NDRIVE; i++)
	    io += atot.dk_xfer[i] - btot.dk_xfer[i];
	(void) printf("total_io=           %f ios/100_ops\n",
		      100.0 / number * io);
	(void) printf("total_pg_ins=       %f page_ins/100_ops\n", 
		      100.0 / number * (atot.sum.v_pgin - btot.sum.v_pgin));
	(void) printf("total_ctxt_swtches= %f switches/1000_ops\n",
		      1000.0 / number * (atot.sum.v_swtch - btot.sum.v_swtch));
	(void) printf("total_syscalls=     %f syscalls/1000_ops\n", 
		      1000.0 / number * (atot.sum.v_syscall - btot.sum.v_syscall));

    }
    (void) printf("\n");
    fflush(stdout);
}


CreateAll()
{
    crArr[CREATE_FRAMES] = 1;     crArr[CREATE_CANVASES] = 1;
    crArr[CREATE_MENUES] = 1;     crArr[CREATE_CURSORS] = 1;
    crArr[CREATE_SCROLLBARS] = 1; crArr[CREATE_TEXTSWS] = 1;
    crArr[CREATE_WINDOWS] = 1;    crArr[CREATE_ICONS] = 1;
    crArr[CREATE_PANELS] = 1;
    Create();
    itemArr[PANEL_BUTTONS] = 1;
    itemArr[PANEL_MESSAGES] = 1;  itemArr[PANEL_CHOICES] = 1;
    itemArr[PANEL_TOGGLES] = 1;   itemArr[PANEL_LISTS] = 1;
    itemArr[PANEL_SLIDERS] = 1;   itemArr[PANEL_TEXTS] = 1;
    isItem = 1;
    InitBench();
    CreateDestroy( PANEL_BUTTONS, panelItems ); 
    CreateDestroy( PANEL_MESSAGES, panelItems ); 
    CreateDestroy( PANEL_CHOICES, panelItems ); 
    CreateDestroy( PANEL_TOGGLES, panelItems ); 
    CreateDestroy( PANEL_LISTS, panelItems ); 
    CreateDestroy( PANEL_SLIDERS, panelItems ); 
    CreateDestroy( PANEL_TEXTS, panelItems ); 
    CloseBench();
}     

static cmdLineFlag *
FindCmd( key )
     register  char  *key;
{
    register  cmdLineFlag *slot = cmdLineFlags;
    
    for ( slot = cmdLineFlags; slot->name; slot++ )
        if ( (strcmp( key, slot->name) == 0 ) || (strcmp(key,slot->longName) == 0 ) )
	    return slot;
         return 0;
}

/*
static int
FindItem( key, flgArr )
     register  char  *key;
     register  int   flgArr[];
{
    register  crOption *slot = panelItems;
    register  int i, flg=0;
    
    bzero((char *) flgArr, sizeof flgArr );
    for ( i = 0,slot = panelItems; slot->name; slot++, i++ ) {
        if ( !strcmp( key, slot->name) ) {
	    	flgArr[i] = 1;
			flg = 1;
		}
	}
	if ( flg )
		return 1;
    return 0;
}
*/
static int
FindCrOpt( key, flgArr )
register  char  *key;
register  int   flgArr[];
{
    register  crOption *slot;
    register  int i, flg=0;
    
    bzero((char *) flgArr, sizeof flgArr );
    for ( i = 0,slot = crOptions; slot->name; slot++, i++ ) {
        if ( !strcmp( key, slot->name) ) {
	    	flgArr[i] = 1;
			flg = 1;
		}
	}
	if ( flg )
		return 1;
    return 0;
}

StartTimer()
{
    /* Flush to pre-warm the server */
    ProcessInputQueue();
    
    getrusage(RUSAGE_SELF, &buse);
    gettimeofday(&starttime, (struct timezone *) 0);

    if ( optArr[ELAPSED_T] )  {
	lseek(mf, (long) nl2[X_CP_TIME].n_value, L_SET);
	read(mf, btot.cp_time, sizeof btot.cp_time);
 	lseek(mf, (long)nl2[X_DK_XFER].n_value, L_SET);
 	read(mf, btot.dk_xfer, sizeof btot.dk_xfer);
 	lseek(mf, (long)nl2[X_SUM].n_value, L_SET);
 	read(mf, &btot.sum, sizeof btot.sum);
    }
}


StopTimer()
{
    struct timeval stoptime;

    gettimeofday(&stoptime, (struct timezone *) 0);
    getrusage(RUSAGE_SELF, &ause);
    totalTime = TIMEDIFF(starttime, stoptime);

    if ( optArr[ELAPSED_T] )  {
	lseek(mf, (long) nl2[X_CP_TIME].n_value, L_SET);
	read(mf, atot.cp_time, sizeof atot.cp_time);
 	lseek(mf, (long)nl2[X_DK_XFER].n_value, L_SET);
 	read(mf, atot.dk_xfer, sizeof atot.dk_xfer);
 	lseek(mf, (long)nl2[X_SUM].n_value, L_SET);
 	read(mf, &atot.sum, sizeof atot.sum);
    }
}


/*
 * Flush the output buffer and wait for all events to be processed
 * by the server.
 */
ProcessInputQueue()
{
    XSync(parms.display,0);
}


Usage()
{
    XvBenchError("Usage: %s [-map [frame canvas panel menu cursor]]\n               [-create [frame canvas cursor textsw icon scrollbar menu panel]\n               [-e [kernel_name]]\n               [-count [loop_number]]\n               [-panel]\n               [-textsw]\n\n", cmdName );
}    

static
SetUpKmem()
{
    nlist( nlistf, nl2);
    mf = open("/dev/kmem", 0 );
    if (mf < 0 )  
	XvBenchError("Cannont open /dev/kmem\n");

    lseek( mf, (long)nl2[X_HZ].n_value, L_SET);
    read( mf, &hz, sizeof hz);
    lseek( mf, (long)nl2[X_PHZ].n_value, L_SET);
    read( mf, &phz, sizeof phz);
    if (phz)
        hz = phz;
}    
	
/*
 * This procedure calculates and prints the total time in seconds.
 * Input -- tag args
 */
/*VARARGS*/
PrintTotalTime(va_alist)
va_dcl
{
    va_list ap;
    char *fmt;

    va_start(ap);
    if (fmt = va_arg(ap, char *))
        (void) vprintf(fmt, ap);
    va_end(ap);

    (void) fprintf( stdout,"  (sec) %f\n\n", totalTime );
}

Notify_value
Interposer( frame, event, arg, type )
     Frame              frame;
     Event              *event;
     Notify_arg         arg;
     Notify_event_type  type;
{
    switch ( event_action( event ) )  {
      case WIN_MAP_NOTIFY:
      case ACTION_OPEN :
        mapped = 1;
        break;
    }    
    notify_next_event_func( frame, event, arg, type );
	return( NOTIFY_DONE );
}

MapFrame()
{
    (void) fprintf( stdout,"Painting and mapping frames....\n");

    xv_set( map.frame, WIN_EVENT_PROC, FrameProc, 0 );
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    (void) notify_interpose_event_func( map.frame, Interposer, NOTIFY_SAFE );
    xv_main_loop( map.frame );
}

static Notify_value
FrameProc( frame, event, arg )
     Frame              frame;
     Event              *event;
     Notify_arg         arg;
{
    switch ( event_id( event ) )  {
      case WIN_REPAINT :
	if ( mapped )  {
	    ProcessInputQueue();
            StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	    PrintTotalTime("Frame startup time:");
	    if ( optArr[ELAPSED_T] )
	        PrintUsage( 1 ,"Startup frame" );
	    xv_destroy_safe( map.frame );
        }
        break;
    }
	return( NOTIFY_DONE );
}

MapCanvas()
{
    (void) fprintf( stdout,"Painting and mapping canvas....\n");
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
    StartTimer();
    if ((map.canvas = (Canvas) xv_create( map.frame, CANVAS, 
				WIN_CONSUME_EVENTS, 
				WIN_MAP_NOTIFY, WIN_REPAINT, 0,
				WIN_EVENT_PROC, CanvasProc,
				CANVAS_RETAINED, retained ? TRUE : FALSE,
			       0 )) == NULL ) 
	XvBenchError("Unable to create panel.\n" );

    (void) notify_interpose_event_func( map.frame, Interposer, NOTIFY_SAFE );
    xv_main_loop( map.frame );
}

static void
CanvasProc( canvas, event )
     Canvas    canvas;
     Event     *event;
{
    if ( mapped )  {
	ProcessInputQueue();
	StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	PrintTotalTime("Canvas startup time:");
	    if ( optArr[ELAPSED_T] )
	        PrintUsage( 1 ,"Startup canvas" );
	xv_destroy_immediate(map.canvas );
	xv_destroy_immediate( map.frame );
    }
}

MapIcon()
{
    (void) fprintf( stdout,"Painting and mapping icon....\n");

    xv_set( map.frame, FRAME_CLOSED, TRUE , 0 );
    	if ((map.icon = (Icon) xv_create( map.frame, ICON, 
			      ICON_IMAGE, &xvIconPtr,
			      0 )) == NULL ) 
	    XvBenchError("Unable to create canvas.\n" );
    xv_set(map.frame, FRAME_ICON, map.icon, 0 );

    (void) notify_interpose_event_func( map.frame, IconInterposer, NOTIFY_SAFE );

    xv_main_loop( map.frame );
}


static Notify_value
IconInterposer( frame, event, arg, type )
     Frame              frame;
     Event              *event;
     Notify_arg         arg;
     Notify_event_type  type;
{
    switch ( event_action( event ) )  {
      case WIN_MAP_NOTIFY:
      case ACTION_OPEN :
        (void) printf("Got action open..\n");
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
	StartTimer();
	if ((map.icon = (Icon) xv_create( map.frame, ICON, 
			      ICON_IMAGE, &xvIconPtr,
			      0 )) == NULL ) 
	    XvBenchError("Unable to create canvas.\n" );

	xv_set(map.frame, FRAME_ICON, map.icon, 0 );
	ProcessInputQueue();
        StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	PrintTotalTime("Icon startup time:");
	if ( optArr[ELAPSED_T] )
	    PrintUsage( 1 ,"Startup icon" );
        break;
    }    
    notify_next_event_func( frame, event, arg, type );
	return( NOTIFY_DONE );
}

MapMenu()
{
    (void) fprintf( stdout,"Painting and mapping menu....\n");

    if ((map.canvas = (Canvas) xv_create( map.frame, CANVAS, 
				WIN_CONSUME_EVENTS, WIN_MAP_NOTIFY, WIN_REPAINT,0,
				WIN_EVENT_PROC,MyEventProc,
				0 )) == NULL ) 
	XvBenchError("Unable to create panel.\n" );

    map.canvaspw=(Xv_window) canvas_paint_window( map.canvas );
    xv_set(map.canvaspw,
	   0);
    (void) notify_interpose_event_func( map.frame, Interposer, NOTIFY_SAFE );
    xv_main_loop( map.frame );
    sleep(1);
}

static void
MyEventProc( canvas, event )
Canvas	canvas;
Event *event;
{	
    if( mapped )   {
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
	StartTimer();
	map.menu = (Menu) xv_create( XV_NULL,MENU_COMMAND_MENU,
		       MENU_GEN_PIN_WINDOW,map.frame,"Test Menu",
		       MENU_ITEM,
		           MENU_STRING,"Greate",
		           MENU_ACTION_PROC,MenuProc,
		           0,
		       MENU_ITEM,
		           MENU_STRING,"XView",
		           MENU_ACTION_PROC,MenuProc,
		           0,
		       MENU_ITEM,
		           MENU_STRING,"Benchmark",
		           MENU_ACTION_PROC,MenuProc,
		           0,
		       0);
	menu_show( map.menu, map.canvas, event, 0 );
	ProcessInputQueue();	
	StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	PrintTotalTime("Menu startup time:");
	if ( optArr[ELAPSED_T] )
	    PrintUsage( 1 ,"Startup menu" );
	sleep(1);
	xv_destroy_immediate(map.menu );
	xv_destroy_immediate(map.canvaspw );
	xv_destroy_immediate(map.canvas );
	xv_destroy_immediate( map.frame );        
    }
}

static void
MenuProc( menu, menu_item )
Menu	menu;
Menu_item	menu_item;
{
	char	my_string[81];

	(void) sprintf(my_string,"selection is %s      ",
		(char *)menu_get(menu_item,MENU_STRING));
	xv_text( map.canvaspw, 100,100,PIX_SRC,0,my_string,strlen(my_string));
}

MapCursor()
{
    (void) fprintf( stdout,"Painting and mapping cursor....\n");

    (void) notify_interpose_event_func( map.frame, CursorPoser, NOTIFY_SAFE );
    xv_main_loop( map.frame );
}

static Notify_value
CursorPoser( frame, event, arg, type )
     Frame              frame;
     Event              *event;
     Notify_arg         arg;
     Notify_event_type  type;
{
    int  x,y;
    
    switch ( event_action( event ) )  {
      case WIN_MAP_NOTIFY:
      case ACTION_OPEN :
        x = (int) xv_get( frame, XV_X );
        y = (int) xv_get( frame, XV_Y );
        xv_set( frame, WIN_MOUSE_XY, x+20 , y+20, 0 );
#ifdef SERVER_USAGE
    GetServerVmStatus( &stAvail, &stUsed, &stSize );
#endif SERVER_USAGE    
        StartTimer();
	if ((map.cursor = (Xv_cursor) xv_create( frame, CURSOR, 
				    CURSOR_IMAGE, &xvCursorPtr,
				    CURSOR_XHOT, 4,
				    CURSOR_YHOT, 4,
				    CURSOR_OP,  PIX_SRC | PIX_DST,
				    0 )) == NULL ) 
	    XvBenchError("Unable to create panel.\n" );

	xv_set( frame, WIN_CURSOR, map.cursor, 0 );
	ProcessInputQueue();
	StopTimer();
#ifdef SERVER_USAGE
    GetServerVmStatus( &enAvail, &enUsed, &enSize );
    PrintServerUsage();
#endif SERVER_USAGE    
	PrintTotalTime("Cursor startup time:");
	if ( optArr[ELAPSED_T] )
	    PrintUsage( 1 ,"Startup cursor" );
	sleep(1);
	xv_destroy_immediate(map.cursor );
	xv_destroy_immediate( map.frame );        
	break;
    }    
    notify_next_event_func( frame, event, arg, type );
	return( NOTIFY_DONE );
}

ObjectMapping()
{
    int  i;
    
    /* destroy all the previously created windows */
    BenchHeader( "Startup Time Benchmark.\n\n" );
    if ((map.frame = (Frame) xv_create( NULL, FRAME,
			       WIN_CONSUME_EVENTS, 
			       WIN_MAP_NOTIFY, WIN_REPAINT, 0,
			       0 )) == NULL ) 
	XvBenchError("Unable to frame panel.\n" );

    for ( i=0; i<NUM_CR_OPTIONS; i++ )  {
	mapped = 0;
	if ( mapOpArr[i] )  {
	    /* if MAP_ALL keep cqreating the base frame */
	    if ( optArr[MAP_ALL] && i != 0 )  {
		if (map.frame != NULL )
	        xv_destroy_immediate( map.frame );
		if ((map.frame = (Frame) xv_create( NULL, FRAME,
					   WIN_CONSUME_EVENTS, 
					   WIN_MAP_NOTIFY, WIN_REPAINT, 0,
					   0 )) == NULL ) 
		    XvBenchError("Unable to frame panel.\n" );
	    }
    	    switch ( i )  {
	          case MAP_FRAMES :   MapFrame();
		                      break;
	      	  case MAP_CANVASES:  MapCanvas();
		                      break;
	      	  case MAP_PANELS:    MapPanel();
		                      MapPanelItems();
		                      break;
/*	      	  case MAP_CURSORS:   MapCursor();
		                      break;
	      	  case MAP_MENUES:    MapMenu();
		                      break;
		  case MAP_ICONS:     MapIcon(); 
				      break;
*/

	    }
	}	
    }
    CloseBench();
}     

PrintConfig()
{
    kvm_des = kvm_open( nlistf[0] == '\0' ? NULL : nlistf ,
		       kmemf, (char *)NULL, O_RDONLY, cmdName);
    if (kvm_des == NULL) 
	XvBenchError("%s: Can't get at kernel VM\n", cmdName );

    if (kvm_nlist(kvm_des, nl) < 0) 
        XvBenchError("%s: Can't get at kernel namelist\n", cmdName );
    ShowConfig();
}
    
ShowConfig()
{
	char  version[256+1];
	char  *nlPtr;
	int   physmem, maxmem;
	int   sqzmem;

    (void)FETCHA(X_VERSION, "OS version", version);
    version[256] = '\0';    /* forcibly null terminate it */
    /*
     * Stop at newline, so we don't print any copyright stuff.
     */
    nlPtr = index(version, '\n');
    if (nlPtr != NULL)
        *nlPtr = '\0';
    (void) printf("Running %s\n", version);

    (void)FETCH(X_PHYSMEM, "amount of physical memory", physmem);
    (void)FETCH(X_MAXMEM, "amount of user available memory", maxmem);
    if (FETCH(X_SQZMEM, (char *)0, sqzmem) == 0)
        sqzmem = 0;

    (void) printf("Memory(KB):  %s: %d  %s: %d  %s: %d  %s: %d\n",
        "Physical", ctob(physmem)/1024,
        "Reserved", ctob(sqzmem)/1024,
        "Apparent", ctob(physmem - sqzmem)/1024,
        "Startup", ctob(physmem - maxmem)/1024,
        0);
}

/* retreive current values from the kernel; return true iff successful */
/* note: will exit if expected fetch unsuccessful */
int
kvm_fetch(index, desc, target, size)
    int index;          /* nlist index */
    char *desc;         /* pithy description */
    caddr_t target;         /* address of result */
    u_int size;         /* size of result */
{
    char *name = nl[index].n_name;
    int value = nl[index].n_value;

    if (value == 0) {
        if (desc) 
            XvBenchError("%s: missing symbol '%s' (%s) -- aborting\n",cmdName,name,desc);
        else
            return (0);
    }
    if (kvm_read(kvm_des, (u_long)value, target, size) < 0) 
        XvBenchError("%s: can't read %s (%s) at 0x%x -- aborting\n",cmdName,name,desc,
		     value);
    return (1);
}

#ifdef SERVER_USAGE
PrintServerUsage()
{
    (void) fprintf( stdout,"Server Memory Change: %7.3f kb\n", (enUsed - stUsed) / 1000 );
}
#endif SERVER_USAGE    

XvBenchError(va_alist)
va_dcl
{
    va_list ap;
    char *fmt;

    va_start(ap);
    fmt = va_arg(ap, char *);
    (void) vfprintf(stderr, fmt, ap);
    (void) putc('\n', stderr);
    va_end(ap);

    exit(1);
}

BenchHeader(va_alist)
va_dcl
{
    va_list ap;
    char *fmt;
    
    va_start(ap);
    fmt = va_arg(ap, char *);
    (void) vfprintf(stdout, fmt, ap);
    (void) putc('\n', stderr);
    va_end(ap);
    CloseBench();
    (void) printf("---------------------------------------\n");
}

