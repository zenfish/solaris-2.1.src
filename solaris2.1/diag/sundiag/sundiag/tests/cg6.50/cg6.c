#ifndef lint
static  char sccsid[] = "@(#)cg6.c 1.31 92/10/01 Copyr 1990 Sun Micro";
#endif

#include <shapes.h>
#include <sys/types.h>
#include <stdio.h>
#include <sys/file.h>
#include <fcntl.h>
#include <sys/filio.h>
#include "fbio.h"
#include <signal.h>
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <stdio.h>
#include "sdrtns.h"

#define ERROR	3
#define FALSE	0
#define COLOR_FD_OPEN_ERR 10
#define POINTER_GRAB_ERR 11
#define RASTER_OPEN_ERR 12
#define GET_CMAP_ERR 13
#define CREATE_CTX_ERR 14

cs_cmapgrab_sunwindows(){}
connection_number(){}
osi_server_message(){}
osi_server_shutdown(){}
sh_smc_open(){}
sh_init_smc(){}
xnewscopy(){}
sh_init_gp(){}
sh_init_cg2(){}
sh_init_cg5(){}

char	device_buffer[36];
int	needs_clean_up;
int	lock_screen = TRUE;
Bool    iskeyboard() ;
XEvent    event;
Display *dsp = NULL ;
Window  w, root ;
int             len = 0, i = 0, done = FALSE, grabflag;
char             ch;
int              failed = 0;
static char msg[80];
CMAP cmap;
char *mwrite = (char *)NULL;
char *mread = (char *)NULL;
Cursor mycursor ;

#ifdef SVR4
char    display[80] ;
#else
char    *display = NULL ;
int colorfb_fd=NULL;    /* file descriptor for frame buffer device */
unsigned char *colorfb_addr = NULL;
#endif SVR4

#define DEFAULT_DISPLAY ":0.0"
static  Pixmap  lockc ;
static  Pixmap  lockm ;         /* pixmaps for cursor and mask */
XColor  dummy ;
static  char    no_bits[] = {0} ;
char    keystr  [5] ;

RASTER cg6_raster;
char                    *test_usage_msg= "[D=device name]";
char                    *routine_msg="Routine ";
char                    *program_name;

routine_usage()
{

    func_name = "routine_usage";
    TRACE_IN

	(void)send_message(SKIP_ERROR, CONSOLE, routine_msg, test_name);

    TRACE_OUT
}

process_test_args(argv, arrcount)
char    *argv[];
int     arrcount;
{
    func_name = "process_test_args";
    TRACE_IN

    if (strncmp(argv[arrcount], "D=", 2) == 0) {
      if (strncmp(argv[arrcount], "D=fb", 4) == 0)
        device_name = "/dev/fbs/cgsix0"; 
      else
      {
	strcpy(device_buffer, "/dev/fbs/");
        device_name = (char *)strcat(device_buffer, argv[arrcount]+2); 
      }
      TRACE_OUT
      return(TRUE);
    }
    else if (strcmp(argv[arrcount], "L") == 0) {
	lock_screen = FALSE;
	TRACE_OUT
	return(TRUE);
    }
    else 		{
		TRACE_OUT
		return(FALSE);
		}
}

grab()
{
   Status       status ;

    func_name = "grab";
    TRACE_IN
    XGrabKeyboard(dsp, w, True,
                  GrabModeAsync, GrabModeAsync, CurrentTime);
 
    status = XGrabPointer(dsp, w, False, ResizeRedirectMask,
                  GrabModeAsync, GrabModeAsync, None, mycursor,
                  CurrentTime);
    if (status != GrabSuccess)
        printf("grab of pointer unsucessful\n");
    else grabflag = TRUE;
    TRACE_OUT
}

CONTEXT cg6_ctx;
main(argc,argv)
	int argc;
	char *argv[];
{
	int cg6_depth;
	PATTERN pat;
   	XSetWindowAttributes xswa ;
   	Status       status ;
   	Cursor       mycursor ;
	

	device_name = "/dev/fbs/cgsix0";

	cg6_raster = (RASTER) 0;
	cg6_ctx = (CONTEXT) 0;
	grabflag = 0;

test_init(argc, argv, process_test_args, routine_usage, test_usage_msg) ;
	colorfb_fd = open(device_name, O_RDWR, 0666);
	if(!colorfb_fd) {
		sprintf(msg, "\nError in opening device %s", device_name);
    (void)send_message(COLOR_FD_OPEN_ERR, ERROR, msg);
		}
   /*************************************************************/
   /*                                                           */
   /*  The following code lockup the window system so that      */
   /*  test code can write/read the framebuffer                 */
   /*                                                           */
   /*************************************************************/

	sh_init_shapes();
	
	cg6_raster = Create_Raster( RAS_SCREEN, device_name);
	if(!cg6_raster) { 
		sprintf(msg, "Failed to create raster. \n"); 
		(void) send_message(RASTER_OPEN_ERR, FATAL, msg); 
		}
	cmap = Get_Raster(cg6_raster, RAS_CMAP);
	if(!cmap) { 
		sprintf(msg, "Failed to get cmap. \n"); 
		(void) send_message(GET_CMAP_ERR, FATAL, msg); 
		}
	cg6_depth = Get_Raster(cg6_raster, RAS_DEPTH);

	cg6_ctx = Create_Context(CTX_GENERIC, cg6_raster);
	if (!cg6_ctx) {
                sprintf(msg, "Failed to create context. \n");
                (void) send_message(CREATE_CTX_ERR, FATAL, msg);
                }

   	savecmap();
   if ( fblock(device_name) < 0 )
    {
        send_message(0,VERBOSE,"Openwindow server not running");
  }
   else ;
	Clear_Context(cg6_ctx);

	exec_diag(cg6_ctx, cg6_raster); 
 if( exec_by_sundiag)
	test_end();
}

int ret;
my_putcolormap(fd, index, count, red, green, blue)
int fd;
int index, count;
unsigned char *red, *green, *blue;
{
    struct fbcmap Cmap;

    func_name="my_putcolormap";
    TRACE_IN
	colorfb_fd = open(device_name, O_RDWR, 0666);
	if(!colorfb_fd) {
		sprintf(msg, "\nError in opening device %s", device_name);
    (void)send_message(COLOR_FD_OPEN_ERR, ERROR, msg);
		}
    Cmap.index = index; 
    Cmap.count = count; 
    Cmap.red = red;
    Cmap.blue = blue;
    Cmap.green = green;

    ret = ioctl(colorfb_fd, FBIOPUTCMAP, &Cmap);      
    TRACE_OUT
}

my_getcolormap(fd, index, count, red, green, blue)
int fd;
int index, count;
unsigned char *red, *green, *blue;
{
    struct fbcmap Cmap;
 
    func_name="my_getcolormap";
    TRACE_IN
    Cmap.index = index; 
    Cmap.count = count; 
    Cmap.red = red;
    Cmap.green = green;
    Cmap.blue = blue;

    ret= ioctl(fd, FBIOGETCMAP, &Cmap);   
    TRACE_OUT

}

unsigned char rmapsav[256], gmapsav[256], bmapsav[256] ;
savecmap()
{
	func_name="savecmap";
	TRACE_IN
	if(colorfb_fd)
        my_getcolormap(colorfb_fd, 0, 256, rmapsav, gmapsav, bmapsav);
	TRACE_OUT
}

restorecmap()
{
	func_name="restore";
	TRACE_IN
	if(colorfb_fd!=NULL)
        my_putcolormap(colorfb_fd, 0, 256, rmapsav, gmapsav, bmapsav);
	TRACE_OUT
}

extern clear_screen();
extern errno; 

exec_diag(cg6_ctx, ras)
CONTEXT cg6_ctx;
RASTER ras;
{
	extern test_boat();
	extern test_cmap();
	extern test_cursor();
	extern test_polygon();
	extern test_fb();
	extern test_font();
	extern test_lines();
	extern test_rop();
	extern test1();
	extern test2();

	func_name = "exec_diag";
	TRACE_IN

	run_sine();
	if ( check4abort() ) goto break_return ;
	test_fb(cg6_ctx);
	if ( check4abort() ) goto break_return ;
	test_polygon(cg6_ctx,ras);
	if ( check4abort() ) goto break_return ;
	test_cmap(cg6_ctx);
	if ( check4abort() ) goto break_return ;
	test_db(cg6_ctx, ras);
	if ( check4abort() ) goto break_return ;
	test_font(cg6_ctx);
	if ( check4abort() ) goto break_return ;
	test_lines(cg6_ctx, ras);
	if ( check4abort() ) goto break_return ;
	test_cursor(ras,cg6_ctx);
	if ( check4abort() ) goto break_return ;
break_return:
	clean_up(cg6_ctx);
	if (exec_by_sundiag) test_end();
	TRACE_OUT
	exit(0);
}

clean_up(cg6_ctx)
CONTEXT cg6_ctx;
{
	
    func_name = "clean_up";
    TRACE_IN
	restorecmap();
	if(mread!=NULL) free(mread);
	if(mwrite!=NULL) free(mwrite);
/*
	if (cg6_ctx!=NULL) Destroy_Context(cg6_ctx);
        if (cg6_raster!=NULL) Destroy_Raster(cg6_raster);
*/
	TRACE_OUT
}

enable_vid(name)
char    *name;
{
        int fd;
        int vid;
 
	func_name = "enable_vid";
	TRACE_IN

        vid = FBVIDEO_ON;
 
        fd = open(name, O_RDWR);
        if (fd > 0) {
                ioctl(fd, FBIOSVIDEO, &vid);
                close(fd);
        } else   {
                sprintf(msg, "warning, could not turn on video\n");
		(void) send_message(SKIP_ERROR, INFO, msg);
		}
	TRACE_OUT
        return(0);
}
sh_init_gt(){}
sh_init_cg12(){}
gp1_sync(){}
sh_fillrect_mem8(){}
