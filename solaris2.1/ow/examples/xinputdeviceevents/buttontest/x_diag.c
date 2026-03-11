#ident	"@(#)x_diag.c 1.2 92/02/26 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include "buttontest.h"

#define BD_OK		 0
#define BD_OPEN_ERR	-1
#define BD_IOCTL_ERR	-2
#define BD_WRITE_ERR	-3
#define BD_READ_ERR	-4
#define BD_COMP_ERR	-5

#define message(s)  fprintf(stderr, (s))

void
diag_notify()
{
	switch(diag_test()) 
	{

	case BD_OK:
		message("OK.\n");
		break;

	case BD_OPEN_ERR:
		message("Cannot open device.\n");
		break;

	case BD_IOCTL_ERR:
		message("Ioctl failed.\n");
		break;

	case BD_WRITE_ERR:
		message("Write Error.\n");
		break;

	case BD_READ_ERR:
		message("No Response from buttonbox.\n");
		break;

	case BD_COMP_ERR:
		message("Selftest Failed.\n");
		break;

	default:
		message("Weird unknown kind of error.\n");
		break;
	}
}

int
diag_test()
{
	int bd_fd, c, err, i;

	/* 0x20 for no error, 0x21 for fail */
	static unsigned char expected_response_ok[] = {0x20};
	static unsigned char expected_response_er[] = {0x21};
	static unsigned char response[sizeof (expected_response_ok)];
	static unsigned char reset_cmd[] = {0x20};

	err = BD_OK;
	if ((bd_fd = open("/dev/bd", O_RDWR)) == -1)
	{
		perror("open");
		return(BD_OPEN_ERR);
	}
	
	vuid_format = VUID_NATIVE;
	/* 
	 * Do the VUIDSFORMAT ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 * The rest of the structure is initialized by main().
	 */
	strioctl_vuid_format.ic_len = sizeof(vuid_format);
#ifdef BUTTONTEST_DEBUG
	printf("doing VUIDSFORMAT: format: 0x%x\n", *(&vuid_format));
#endif BUTTONTEST_DEBUG
	if(ioctl(bd_fd, I_STR, &strioctl_vuid_format) == -1)
	{
		perror("ioctl(VUIDSFORMAT, VUID_NATIVE)");
		err = BD_IOCTL_ERR;
	}

	/* Set up for "non-blocking" reads */
	if (fcntl(bd_fd, F_SETFL,
		fcntl(bd_fd, F_GETFL, 0) | O_NDELAY) == -1)
	{
		perror("fctntl()");
		err = BD_IOCTL_ERR;
	}

	while (read(bd_fd, response, 1) > 0)
	{
	  ; /* just flush */
	}

	sleep(1);

	if (write(bd_fd, reset_cmd, sizeof (reset_cmd)) !=
		sizeof (reset_cmd))
	{
		perror("write()");
		err = BD_WRITE_ERR;
	}
	else
	{
		sleep(1);
		if ((c = read(bd_fd, response, 1)) != 1)
		{
			err = BD_READ_ERR;
		}
		else if (response[0] == expected_response_er[0])
		{
			err = BD_COMP_ERR;
		}
		else if (response[0] == expected_response_ok[0])
		{
			; /* OK */
		}
	}
	
	/* reinitialize */
	led_mask = 0;
	/* 
	 * Do the BDIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_bdiobutlite.ic_len = sizeof(led_mask);
#ifdef BUTTONTEST_DEBUG
	printf("doing BDIOBUTLITE: led_mask: 0x%x\n", *(&led_mask));
	debug_bdiobutlite();
#endif BUTTONTEST_DEBUG
	if(ioctl(bd_fd, I_STR, &strioctl_bdiobutlite) == -1)
	{
		perror ("Ioctl(BDIOBUTLITE)");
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
#ifdef BUTTONTEST_DEBUG
	printf("doing VUIDSFORMAT: format: 0x%x\n", *(&vuid_format));
#endif BUTTONTEST_DEBUG
	if(ioctl(bd_fd, I_STR, &strioctl_vuid_format) == -1)
	{
		perror("ioctl (VUIDSFORMAT, VUID_FIRM_EVENT)");
		err = BD_IOCTL_ERR;
	}

	while (read(bd_fd, response, 1) > 0)
	{
		; /* just flush (again) */
	}
	
	close(bd_fd);
	return(err);
}
