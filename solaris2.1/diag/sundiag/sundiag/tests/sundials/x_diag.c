#ifndef	lint
static char sccsid[] = "@(#)x_diag.c 1.3 92/03/03 Copyright 1991 Sun Micro";
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <stdio.h>
#include <fcntl.h>
#include <math.h>
#include <sys/time.h>
#ifdef SVR4
#include <sys/vuid_event.h>
#else
#include <sundev/vuid_event.h>
#endif SVR4
#include <sys/ioctl.h>
#include <sys/stropts.h>
#include <errno.h>
#include "../../include/sdrtns.h"		/* sundiag standard include */
#include "../../../lib/include/libonline.h"   /* online library include */


#define DB_OK	      	 0
#define DB_OPEN_ERR  	-1
#define DB_IOCTL_ERR 	-2
#define DB_WRITE_ERR 	-3
#define DB_READ_ERR  	-4
#define DB_COMP_ERR  	-5

#define message(s)  fprintf(stderr, (s))

#define DIAL_UNITS_PER_CYCLE (64*360)
#define NDIALS 8 
					/* converts dial units (64th of degrees) to radians */
#define DIAL_TO_RADIANS(n) \
	((float)(n) * 2.0 * M_PI) / (float) DIAL_UNITS_PER_CYCLE

#define BLACK 0 
#define WHITE 255 

extern int SpecialFlag;
extern struct strioctl   strioctl_vuid_format;

#define DEV_NOT_OPEN		3
#define SUNDIAL_ERROR		7
#define SIGBUS_ERROR		8
#define SIGSEGV_ERROR		9
#define SCREEN_NOT_OPEN		10
#define END_ERROR		11
#define SYNC_ERROR		12


int
diag_notify()
{
    switch(diag_test()) {
	case DB_OK:
	    if (SpecialFlag)
	      message("Sundials O.K.\n");
	    send_message(0, VERBOSE, "Sundials O.K.");
	    return(0);
	    break;
	case DB_OPEN_ERR:
	    if (SpecialFlag)
              message("Sundials : Cannot open device.\n");
            else
#ifdef SVR4
	      send_message(-DEV_NOT_OPEN, ERROR, "Cannot open device /dev/bd.");
#else
	      send_message(-DEV_NOT_OPEN, ERROR, "Cannot open device /dev/dialbox.");
#endif SVR4
	    return(-1);
	    break;
	case DB_IOCTL_ERR:
	   if (SpecialFlag)
              message("Sundials : Ioctl failed.\n");
	   else
#ifdef SVR4
              send_message(-SUNDIAL_ERROR, ERROR, "ioctl(VUIDSFORMAT, VUID_NATIVE)--you may need to run bdconfig"); 
#else
              send_message(-SUNDIAL_ERROR, ERROR, "ioctl(VUIDSFORMAT, VUID_NATIVE)--you may need to run dbconfig"); 
#endif SVR4
	    return(-1);
	    break;
	case DB_WRITE_ERR:
	    if (SpecialFlag)
              message("Sundials : Write Error.\n");
            else
	      send_message(-SUNDIAL_ERROR, ERROR, "Writing Diag Command Failed.");
	    return(-1);
	    break;
	case DB_READ_ERR:
	    if (SpecialFlag)
              message("Sundials : No Response from buttonbox.\n");
	    else
	      send_message(-SUNDIAL_ERROR, ERROR, "No Response from Dialbox.");
	    return(-1);
	    break;
	case DB_COMP_ERR:
	    if (SpecialFlag) 
              message("Sundials : Selftest Failed.\n");
	    else
	      send_message(-SUNDIAL_ERROR, ERROR, "Selftest Failed."); 
	    return(-1);
	    break;
	default:
	    if (SpecialFlag)  
              message("Sundials : Weird unknown kind of error.\n");
	    else 
	      send_message(-SUNDIAL_ERROR, ERROR, "Weird unknown kind of error.");
            return(-1);
	    break;
    }
}

int
diag_test()
{
    int             db_fd, c, err, dial, dial_units, vuid_format;

    static unsigned char diag_cmd[] = {0x10, 0, 0};
    static unsigned char expected_response[] = {0x1, 0x2};
    static unsigned char response[sizeof (expected_response)];
    static unsigned char reset_cmd[] = {0x1F, 0, 0};

    err = DB_OK;

#ifdef SVR4
    if ((db_fd = open("/dev/bd", O_RDWR)) == -1) 
#else
    if ((db_fd = open("/dev/dialbox", O_RDWR)) == -1) 
#endif SVR4
    {
		perror("open");
		return(DB_OPEN_ERR);
    }
    
    
    vuid_format = VUID_NATIVE;
    /*
     * Do the VUIDSFORMAT ioctl:
     * The ic_len member needs to be setup before every
     * call because it is reset to 0 by the streams module.
     * The rest of the structure is initialized by main().
     */
    strioctl_vuid_format.ic_len = sizeof(vuid_format);
    if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) 
    {
		perror("ioctl(VUIDSFORMAT, VUID_NATIVE)");
		err = DB_IOCTL_ERR;
    }

    /* Set up for "non-blocking" reads */
    if (fcntl(db_fd, F_SETFL, 
	    fcntl(db_fd, F_GETFL, 0) | O_NDELAY) == -1) 
    {
		perror("fctntl()");
		err = DB_IOCTL_ERR;
    }
    while (read(db_fd, response, 1) > 0) 
    {
		; /* just flush */
    }

    if (write(db_fd, diag_cmd, sizeof (diag_cmd)) != 
	    sizeof (diag_cmd)) 
    {
		perror("write()");
		err = DB_WRITE_ERR;
    }
    else 
    {
		sleep(1);
		if ((c = read(db_fd, response, 2)) != 2) 
		{
			err = DB_READ_ERR;
		}
		else if(strncmp((char *)response, 
			(char *)expected_response,
			sizeof(expected_response))) 
		{
			err = DB_COMP_ERR;
		} 
		else 
		{
			; /* OK */
		}
    }
    if (write(db_fd, reset_cmd, sizeof (reset_cmd)) != 
	    sizeof (reset_cmd)) 
    {
		perror("write()");
		err = DB_WRITE_ERR;
    }

    /* 
     * This part is a demo only. It does not talk to the dialbox.  
     * paint each dial in order on the screen and reset them.  
     */ 
     for(dial = 0; dial < NDIALS; dial++) 
     {
	float 	angle = M_PI;	/* straight up */
	int	demo_speed = 6; /* how fast dials go around */

	for(dial_units = 0; dial_units < DIAL_UNITS_PER_CYCLE; 
		dial_units += demo_speed) 
	{
		if(dial_units) 
		{
			draw_dial(dial, angle, BLACK);
		}
		angle += DIAL_TO_RADIANS(demo_speed);
		draw_dial(dial, angle, WHITE);
	}
	draw_dial(dial, angle, BLACK);
    }
    draw_dials();

    /* back to VUID mode */
    vuid_format = VUID_FIRM_EVENT;
    /*
     * Do the VUIDSFORMAT ioctl:
     * The ic_len member needs to be setup before every
     * call because it is reset to 0 by the streams module.
     * The rest of the structure is initialized by main().
     */

    strioctl_vuid_format.ic_len = sizeof(vuid_format);
    if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) 
    {
		perror("ioctl (VUIDSFORMAT, VUID_FIRM_EVENT)");
		err = DB_IOCTL_ERR;
    }
    while (read(db_fd, response, 1) > 0) 
    {
		; /* just flush (again) */
    }

    /* re install device to window system */
    
    close(db_fd);
    return(err);
}
