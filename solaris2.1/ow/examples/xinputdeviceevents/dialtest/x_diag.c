#ident	"@(#)x_diag.c 1.2 92/02/26 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include "dialtest.h"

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
	int bd_fd, c, err, dial, dial_units;

	static unsigned char diag_cmd[] = {0x10, 0, 0};
	static unsigned char expected_response[] = {0x1, 0x2};
	static unsigned char response[sizeof (expected_response)];
	static unsigned char reset_cmd[] = {0x1F, 0, 0};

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

	if (write(bd_fd, diag_cmd, sizeof (diag_cmd)) !=
		sizeof (diag_cmd)) 
	{
		perror("write()");
		err = BD_WRITE_ERR;
	}
	else
	{
		sleep(1);
		if ((c = read(bd_fd, response, 2)) != 2) 
		{
			err = BD_READ_ERR;
		}
		else if(strncmp((char *)response,
			(char *)expected_response,
			sizeof(expected_response)))
		{
			err = BD_COMP_ERR;
		} 
		else
		{
			; /* OK */
		}
	}

	if (write(bd_fd, reset_cmd, sizeof (reset_cmd)) !=
		sizeof (reset_cmd))
	{
		perror("write()");
		err = BD_WRITE_ERR;
	}

	/*
	 * This part is a demo only. It does not talk to the dialbox.
	 * Paint each dial in order on the screen and reset them.
	 */
	for(dial = 0; dial < NDIALS; dial++)
	{
		float	angle = M_PI;	/* straight up */
		int	demo_speed = 1; /* how fast dials go around */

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
