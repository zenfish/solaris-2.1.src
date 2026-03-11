static char sccsid[] = "@(#)x_diag.c 1.4 2/26/92 Copyright 1988 Sun Micro";
/*
 *
 * "@(#)x_diag.c 1.1 8/13/91 Copyright Sun Microsystems"
 *
 *
 * Sunbutton
 *
 * Date : 8/13/91
 * Sunbutton test is for the button box which is connected to the
 *	cpu board through the serial port.  This test verifies
 *	whether the box is functioning or not.  This test is for Xview only. 
 *
 */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/time.h>
#ifdef SVR4
#include <sys/vuid_event.h>
#include <sys/bdio.h>
#else
#include <sundev/vuid_event.h>
#include <sundev/dbio.h>
#endif SVR4
#include <sys/ioctl.h>
#include <errno.h>
#include <sys/stropts.h>
#include "../../include/sdrtns.h"		/* sundiag standard include */
#include "../../../lib/include/libonline.h"   /* online library include */

extern int SpecialFlag;
extern int win_fd;
extern long led_mask;
extern struct strioctl strioctl_dbiobutlite;
extern struct strioctl strioctl_vuid_format;
extern unsigned int    vuid_format;

#define DB_OK	      0
#define DB_OPEN_ERR  -1
#define DB_IOCTL_ERR -2
#define DB_WRITE_ERR -3
#define DB_READ_ERR  -4
#define DB_COMP_ERR  -5

#define DEV_NOT_OPEN   3
#define SUNDIAL_ERROR  7
#define SIGBUS_ERROR   8
#define SIGSEGV_ERROR  9
#define SCREEN_NOT_OPEN 10
#define END_ERROR  	11
#define SYNC_ERROR  	12
#define message(s)  fprintf(stderr, (s))

int
diag_notify()
{
    switch(diag_test()) {
	case DB_OK:
	    if (SpecialFlag)
	      message("Sunbutton O.K.\n");
	    send_message(0, VERBOSE, "Sunbutton O.K.");
	    return(0);
	    break;

	case DB_OPEN_ERR:
	    if (SpecialFlag)
              message("Sunbutton : Cannot open device.\n");
            else
	      send_message(-DEV_NOT_OPEN, ERROR, "Cannot open device /dev/dialbox.");
	    return(-1);
	    break;

	case DB_IOCTL_ERR:
	   if (SpecialFlag)
              message("Sunbutton : Ioctl failed.\n");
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
              message("Sunbutton : Write Error.\n");
            else
	      send_message(-SUNDIAL_ERROR, ERROR, "Writing Diag Command Failed.");
	    return(-1);
	    break;

	case DB_READ_ERR:
	    if (SpecialFlag)
              message("Sunbutton : No Response from buttonbox.\n");
	    else
	      send_message(-SUNDIAL_ERROR, ERROR, "No Response from Dialbox.");
	    return(-1);
	    break;

	case DB_COMP_ERR:
	    if (SpecialFlag) 
              message("Sunbutton : Selftest Failed.\n");
	    else
	      send_message(-SUNDIAL_ERROR, ERROR, "Selftest Failed."); 
	    return(-1);
	    break;

	default:
	    if (SpecialFlag)  
              message("Sunbutton : Weird unknown kind of error.\n");
	    else 
	      send_message(-SUNDIAL_ERROR, ERROR, "Weird unknown kind of error.");
            return(-1);
	    break;
    }
}


int
diag_test()
{
    int 	i, db_fd, c, err, vuid_format;

    /* 0x20 for no error, 0x21 for fail */
    static unsigned char expected_response_ok[] = {0x20};
    static unsigned char expected_response_er[] = {0x21};
    static unsigned char response[sizeof (expected_response_ok)];
    static unsigned char reset_cmd[] = {0x20};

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
    if (ioctl(db_fd, I_STR, &strioctl_vuid_format) == -1) 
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

    sleep(1);

    if (write(db_fd, reset_cmd, sizeof (reset_cmd)) != 
	    sizeof (reset_cmd)) 
    {
	  perror("write()");
	  err = DB_WRITE_ERR;
    } 
    else 
    {

    	  sleep(1);
  	  if ((c = read(db_fd, response, 1)) != 1) 
	  {
		err = DB_READ_ERR;
	  } 
	  else if (response[0] == expected_response_er[0]) 
	  {
		err = DB_COMP_ERR;
	  } 
	  else if (response[0] == expected_response_ok[0]) 
	  {
		; /* OK */
	  }
    }
	
    /* reinitialize */
    led_mask = 0;
    /* 
     * Do the DBIOBUTLITE ioctl (4.X) or (BDIOBUTLITE ioctl SVR4) call: 
     * The ic_len member needs to be setup before every 
     * call because it is reset to 0 by the streams module.  
     */ 
    strioctl_dbiobutlite.ic_len = sizeof(led_mask);
    if (ioctl (db_fd, I_STR, &strioctl_dbiobutlite) == -1) 
    {
#ifdef SVR4
	perror ("Ioctl(BDIOBUTLITE)");
#else
	perror ("Ioctl(DBIOBUTLITE)");
#endif SVR4
    }	
    draw_buttons();

    /* now toggle each button */

    for(i = 1; i < 33; i++) 
    {
	    button_on(i); 
	    sleep(1); 
	    button_off(i);
    }
    
    /* back to VUID mode */
    vuid_format = VUID_FIRM_EVENT;
    /* 
     * Do the VUIDSFORMAT ioctl: 
     * The ic_len member needs to be setup before every 
     * call because it is reset to 0 by the streams module.  
     * The rest of the structure is initialized by main().  
     */ 
     strioctl_vuid_format.ic_len = sizeof(vuid_format);

    if (ioctl(db_fd, I_STR, &strioctl_vuid_format) == -1) 
    {
	  perror("ioctl (VUIDSFORMAT, VUID_FIRM_EVENT)");
	  err = DB_IOCTL_ERR;
    }

    while (read(db_fd, response, 1) > 0) 
    {
	  ; /* just flush (again) */
    }

    close(db_fd);
    return(err);
}
