
static char     sccsid[] = "@(#)fbtest.c 1.8 8/14/92 Copyright 1984 Sun Micro";

#include <stdio.h>
#include <sys/types.h>
#include <sys/timeb.h>
#include <di/shapes.h>
#include <di/mpg.h>
#include <sh_RAS.h>
#include <sh_draw.h>
#include <sh_PATH.h>
#include <sh_CT.h>
/*#include <gtRas.h>*/

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#define CHUNK_WIDTH			64
#define CHUNK_HEIGHT			64
#define FRAME_BUFFER_DEVICE_NAME        "/dev/fb"
#define ERROR_CREATE_RASTER		"Create_Raster() failed for %s\n"
#define ERROR_CREATE_CHILD_RASTER	"Create_Raster() failed for type RAS_CHILD\n"
#define ERROR_ARGUMENT_COUNT		"usage: %s [device_name]\n"
#define	ERROR_MALLOC_FAILED		"Malloc failed.\n"
#define ERROR_DATA			"Video memory error at 0x%X, expect 0x%X, see 0x%X\n"

static char *test_usage_msg = "D=<device name>";
int	lock_screen = TRUE;

static
long rand_state[32]  =  {
                   3,  0x9a319039,  0x8999220b,       0x27fb47b9,
          0x32d9c024,  0x9b663182,  0x5da1f342,       0x7449e56b,
          0xbeb1dbb0,  0xab5c5918,  0x946554fd,       0x8c2e680f,
          0xeb3d799f,  0xb11ee0b7,  0x2d436b86,       0xda672e2a,
          0x1588ca88,  0xe369735d,  0x904f35f7,       0xd7158fd6,
          0x6fa6f051,  0x616e6b96,  0xac94efdc,       0xde3b81e0,
          0xdf0a6fb5,  0xf103bc02,  0x48f340fb,       0x36413f93,
          0xc622c298,  0xf5a42ab8,  0x8a88d77b,       0xf5ad9d0e, };

RASTER frame_buffer_raster;

/**********************************************************************/
main (argc, argv)
/**********************************************************************/
int argc;
char *argv[];
{
    char *video_mem_test();

    char *errmsg = NULL ;
    unsigned int mask;
    int locked, err = 0;
    int process_color_args();
    void routine_usage();

    test_init(argc,argv, process_color_args,routine_usage, test_usage_msg);
    sh_init_shapes();

    frame_buffer_raster = Create_Raster(RAS_SCREEN, device_name);
    if (frame_buffer_raster == NULL) {
	send_message(1,ERROR,ERROR_CREATE_RASTER, device_name);
    }

    send_message(0,VERBOSE,"Started on %s.",device_name);
    if ( fblock() < 0 ) 
    {
	send_message(0,VERBOSE,"openwin server not running");
	locked = 0 ;
    }
    else
	locked = 1 ;
    mask = 0xffffffff;
    errmsg = video_mem_test(frame_buffer_raster, mask);

    /*if ( llmap(device_name) == -1 ) err++ ;*/

    if (errmsg) {
	send_message(-3,ERROR,errmsg);
	err++;
    }

    Destroy_Raster(frame_buffer_raster);
    if ( locked ) fbunlock();

    if (err) {
	exit(-1);
    }
    else {
	exit(0);
    }
}

long hai ;
static char errtxt[256];

/**********************************************************************/
char *
video_mem_test(raster, mask)
/**********************************************************************/
RASTER raster;
register unsigned int mask;

{
    extern time_t time();
    extern char *initstate();
    extern char *setstate();
    extern char *malloc();

    static time_t ltime;

    RASTER child_raster;
    char *save = (char *)NULL;
    char *mwrite = (char *)NULL;
    char *mread = (char *)NULL;
    COORD_2D dim;
    COORD_2D org;
    int chunk_width = CHUNK_WIDTH;
    int chunk_height = CHUNK_HEIGHT;
    int chunk_width_rest;
    int chunk_height_rest;
    int frame_buff_width = (int)Get_Raster(raster, RAS_WIDTH);
    int frame_buff_height = (int)Get_Raster(raster, RAS_HEIGHT);
    int ras_depth = (int)Get_Raster(raster, RAS_DEPTH);
    int format;
    int nx;
    int ny;
    register int pps;
    register int rest;
    register int i;
    register int j;
    register int k;
    register int *wptr;
    register int *rptr;

    org.x = 0;
    org.y = 0;
    dim.x = CHUNK_WIDTH;
    dim.y = CHUNK_HEIGHT;

    /* initialize state of the random generator */
    ltime = time((time_t *)0);
#   ifdef SVR4
    srand48(ltime);
#   else
    (void)initstate((unsigned int)ltime, (char *)rand_state, 128);
    (void)setstate((char *)rand_state);
#   endif


    /* create a small "child raster" to move around on the screen */
    child_raster = Create_Raster(RAS_CHILD, raster);
    if (child_raster == NULL) {
	(void)sprintf(errtxt, ERROR_CREATE_CHILD_RASTER);
	goto error_return;
    }
    Set_Raster(child_raster, RAS_DIM, &dim);

    /* Read and  Write format */
    switch ((int)Get_Raster(child_raster, RAS_DEPTH)) {
	case 1:
		format = RAS_ALIGN_32|RAS_DEPTH_1;
		break;
	case 8:
		format = RAS_ALIGN_32|RAS_DEPTH_8;
		break;
	case 32:
		format = RAS_ALIGN_32|RAS_DEPTH_32;
		break;
	defautl:
		format = RAS_ALIGN_32;

    }
    
    /* NO NEED TO DO THAT NOW SINCE FBLOCK(), FBUNLOCK() EXIST 
       create memory to save the original screen 
    save = malloc((chunk_width * chunk_height * ras_depth)/8 );
    if (save == NULL) {
	(void)sprintf(errtxt, ERROR_MALLOC_FAILED);
	goto error_return;
    }
    */

    /* create memory to write random pattern */
    mwrite = malloc((chunk_width * chunk_height * ras_depth)/8 );
    if (mwrite== NULL) {
	(void)sprintf(errtxt, ERROR_MALLOC_FAILED);
	goto error_return;
    }

    /* create memory to read from frame buffer */
    mread = malloc((chunk_width * chunk_height * ras_depth)/8 );
    if (mread == NULL) {
	(void)sprintf(errtxt, ERROR_MALLOC_FAILED);
	goto error_return;
    }

    pps = (chunk_width * chunk_height * ras_depth) / (sizeof(int) << 3);
    /* randomize the write patterns */
    wptr = (int *)mwrite;
    for (i = 0 ; i < pps - 1 ; i++) {
#	ifdef SVR4
        *wptr++ = hai = lrand48();
#	else
        *wptr++ = random();
#	endif
    }
    if ((rest = pps % sizeof(int))) {
        char *cp = (char *)wptr;
        for (i = rest ; i > 0 ; i--) {
#	    ifdef SVR4
            *cp++ = (char)lrand48();
#	    else
            *cp++ = (char)random();
#	    endif
        }
    } else {
#	ifdef SVR4
        *wptr = lrand48() & mask;
#	else
        *wptr = random() & mask;
#	endif
    }

    /* calculate number of loops */
    nx = frame_buff_width / chunk_width;
    chunk_width_rest = frame_buff_width % chunk_width;
    if (chunk_width_rest)
        nx++;
    else
        chunk_width_rest = chunk_width;
    ny = frame_buff_height / chunk_height;
    chunk_height_rest = frame_buff_height % chunk_height;
    if (chunk_height_rest)
        ny++;
    else
        chunk_height_rest = chunk_height;
    for (i = 0 ; i < ny ; i++) {
	org.y = i*chunk_height;
        if (i == ny-1) chunk_height = chunk_height_rest;
        for (j = 0 ; j < nx ; j++) {
            org.x = j*chunk_width;
            if (j == nx-1) chunk_width = chunk_width_rest;

	    /* set the child raster to current test position */
	    Set_Raster(child_raster, RAS_ORG, &org);

	    /* save the original screen NO NEED TO DO THAT NOW 
	    Read_Raster(child_raster, save, format); 
	    */

	    /* write pattern into the child raster */
	    Write_Raster(child_raster, mwrite, format);

	    /* read from child raster */
	    Read_Raster(child_raster, mread, format);

	    /* restore the original screen 
	    Write_Raster(child_raster, save, format);
	    */

	    wptr = (int *)mwrite;
	    rptr = (int *)mread;
            if ((rest= pps % sizeof(int))) pps--;
            for (k = 0 ; k < pps ; k++) {
                if ((*wptr ^ *rptr) & mask) {
                    (void)sprintf(errtxt, ERROR_DATA, (unsigned int)wptr-(unsigned int)mwrite, *wptr, *rptr);
		    goto error_return;
                }        
                wptr++;  
		rptr++;
            }            
                         
            if (rest) {  
                char *wpc = (char *)wptr;
                char *rpc = (char *)rptr;
                for (k = rest ; k > 0 ; k--) {
                    if ((*wpc ^ *rpc) & mask) {
			(void)sprintf(errtxt, ERROR_DATA, (unsigned int)wptr-(unsigned int)mwrite, *wptr, *rptr);
			goto error_return;
                    }    
                    wpc++;
                    rpc++;
                }        
            }            
	    if ( check4abort() ) goto break_return ;
	}
	sleep(1);
    }
    return(NULL);

break_return:
    (void)free(mwrite);
    (void)free(mread);
    /*(void)free(save);*/
    (void)Destroy_Raster(child_raster);
    finish();

error_return:
    if (mwrite) {
	(void)free(mwrite);
    }
    if (mread) {
	(void)free(mread);
    }
    if (save) {
	(void)free(save);
    }
    (void)Destroy_Raster(child_raster);

    return errtxt;
}
process_color_args(argv, arrcount)
char    *argv[];
int     arrcount;
{

    if (strncmp(argv[arrcount], "D=", 2) == 0)
	sprintf(device_name,"/dev/fbs/%s",&argv[arrcount][2]);
    else if (strcmp(argv[arrcount], "L") == 0)
	lock_screen = FALSE;
    else
	return (FALSE);

    return (TRUE);
}

void
routine_usage()
{
    (void) printf("Routine specific arguments [defaults]:\n");
    (void) printf("/dev/<device name> = name of color device(required)\n");
}

clean_up()
{
    	Destroy_Raster(frame_buffer_raster);
	fbunlock();
}

/*
 *	The following references are stubs for shape library
 *	unresolved references
 */
int connection_number ;
osi_server_message() { }
osi_server_shutdown() { }
sh_init_gt(){}
sh_init_cg12(){}
gp1_sync(){}
sh_smc_open(){}
sh_init_smc(){}
sh_init_gp(){}
/*
sh_init_cg2(){}
*/
sh_init_cg5(){}
xnewscopy(){}
sh_fillrect_mem8(){}
