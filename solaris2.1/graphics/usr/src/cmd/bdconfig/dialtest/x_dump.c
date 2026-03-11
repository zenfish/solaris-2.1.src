#ident	"@(#)x_dump.c 1.1 92/09/23 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include "dialtest.h"

#define RD_OK			-10
#define RD_OPEN_ERR		-20
#define RD_WRITE_ERR		-30
#define RD_READ_ERR		-40
#define RD_IOCTL_ERR		-50

#define message(s)  fprintf(stderr, (s))

void
dump_notify()
{
	switch(dump_test()) 
	{

	case RD_OK:
		message("OK.\n");
		break;

	case RD_OPEN_ERR:
		message("Cannot open device.\n");
		break;

	case RD_WRITE_ERR:
		message("Write failed.\n");
		break;

	case RD_READ_ERR:
		message("Read failed.\n");
		break;

	case RD_IOCTL_ERR:
		message("ioctl error.\n");
		break;

	default:
		message("Weird unknown kind of error.\n");
		break;
	}
}

/*
 * getdtablesize is implemented on top of getrlimit's
 * RLIMIT_NOFILE feature. The current (Soft) limit is
 * returned.
 */
int
getdtablesize()
{
	int	 nds;
	int	 error;
	struct  rlimit  rip;

	error = getrlimit(RLIMIT_NOFILE, &rip);
	if ( error < 0 )
	{
		return (-1);
	}
	else
	{
		return (rip.rlim_cur);
	}
}

int
dump_test()
{
	int		 bd_fd, c, err, j, k;
	FILE		*fp, *fopen();
	static unsigned char dump_cmd[] = {0xA5};
	static unsigned char reset_cmd[] = {0x1F, 0, 0};
	static unsigned char response[257];
	static unsigned char dummy[257];

	err = RD_OK;
	if ((bd_fd = open("/dev/bd", O_RDWR)) == -1) 
	{
		perror("open");
		return(RD_OPEN_ERR);
	}
	
	/* set to "native mode" */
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
		err = RD_IOCTL_ERR;
	}

	/* Set up for "non-blocking" reads */
	if (fcntl(bd_fd, F_SETFL,
		fcntl(bd_fd, F_GETFL, 0) | O_NDELAY) == -1)
	{
		perror("fctntl()");
		err = RD_IOCTL_ERR;
	}

	while (read(bd_fd, dummy, 1) > 0)
	{
		; /* just flush */
	}

	if (write(bd_fd, dump_cmd, sizeof (dump_cmd)) != 
		sizeof (dump_cmd))
	{
		perror("write()");
		err = RD_WRITE_ERR;
	} 
	else
	{
		fd_set fdset;
		int r, i;
		struct timeval timeout; 

		i =0;
		for ( k = 0;k < 257; k++)
		{
			response[k] = 0;
		}
	
		FD_ZERO(&fdset);
		FD_SET(bd_fd, &fdset);
		{
			int len = 257, nfds ;
			while( len > 0 )
			{
				timeout.tv_sec = 0 ;
				/* 1/4 Second timeout */
				timeout.tv_usec = 250000;  
				nfds = select(getdtablesize(), 
					&fdset, NULL,NULL, &timeout);
				switch( nfds )
				{
				case -1:
					perror("select");
					len = 0;
					break;

				case 0:
					fprintf(stderr,
						"select timed out\n");
					len = 0;
					break;

				default:
					if( (r = read(bd_fd,
						&response[i],
						len)) < 0 )
					{
						if( errno !=
							EWOULDBLOCK )
						{
							perror("read");
							len = 0;
						}
					}
					else
					{
						i += r ;
						len -= r ;
					}
				}
			}
		}
	}

	fp = fopen("ram_dump.dat", "w");
	for (j=0; j<257; j++)
	{
		fprintf(fp, "Byte %d = %x\n", j+1, response[j]);
	}
	(void)fclose(fp);

	if (write(bd_fd, reset_cmd, sizeof (reset_cmd)) !=
		sizeof (reset_cmd))
	{
		perror("write()");
		err = RD_WRITE_ERR;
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
	if(ioctl(bd_fd, I_STR, &strioctl_vuid_format) == -1)
	{
		perror("ioctl (VUIDSFORMAT, VUID_FIRM_EVENT)");
		err = RD_IOCTL_ERR;
	}

	while (read(bd_fd, dummy, 1) > 0) 
	{
		; /* just flush (again) */
	}
	
	close(bd_fd);
	return(err);
}
