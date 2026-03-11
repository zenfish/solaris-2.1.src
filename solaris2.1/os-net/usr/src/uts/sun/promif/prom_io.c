/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_io.c	1.5	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

/*
 *  Returns 0 on error. Otherwise returns a handle.
 */
int
prom_open(char *path)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		return (0);

	case OBP_V0_ROMVEC_VERSION:
		return (OBP_V0_OPEN(path));

	default:
		return (OBP_V2_OPEN(path));
	}
}


int
prom_seek(int fd, int high, int low)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		PROMIF_DPRINTF(("prom_seek on a SUNMON?\n"));
		return (-1);

	case OBP_V0_ROMVEC_VERSION:
		return (-1);
#ifdef notdef
		return ((int)(OBP_V0_SEEK(fd, low, high)));
#endif

	default:
		return (OBP_V2_SEEK((ihandle_t)fd, (u_int)high, (u_int)low));
	}
}


int
prom_read(ihandle_t fd, caddr_t buf, u_int len, u_int startblk, char devtype)
{
	int i;

	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		PROMIF_DPRINTF(("prom_read on a SUNMON?\n"));
		return (-1);

	case OBP_V0_ROMVEC_VERSION:
		switch (devtype) {
		case BLOCK:
			if ((i = (int)(OBP_V0_READ_BLOCKS((int) fd,
			    len/512, startblk, buf))) == 0)
				return (-1);
			return (i);

		case NETWORK:
			return ((int)(OBP_V0_POLL_PACKET((int)fd, len, buf)));

		case BYTE:
			if ((i = (int)(OBP_V0_READ_BYTES((int)fd, len, 0,
			    buf))) < 0)
				return (-1);
			return (i);

		default:
			PROMIF_DPRINTF(("prom_read: bad device type!\n"));
			return (-1);
		}
		/* NOTREACHED */

	default:
		return (OBP_V2_READ(fd, buf, len));
	}
}


int
prom_write(ihandle_t fd, caddr_t buf, u_int len, u_int startblk, char devtype)
{
	int i;

	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		PROMIF_DPRINTF(("prom_write on a SUNMON?\n"));
		return (-1);

	case OBP_V0_ROMVEC_VERSION:
		switch (devtype) {
		case BLOCK:
			if ((i = (int)(OBP_V0_WRITE_BLOCKS((int)fd,
			    len/512, startblk, buf))) == 0)
				return (-1);
			return (i);

		case NETWORK:
			return ((int)(OBP_V0_XMIT_PACKET((int)fd, len, buf)));

		case BYTE:
			if ((i = (int)(OBP_V0_WRITE_BYTES((int)fd,
			    len, 0, buf))) < 0)
				return (-1);
			return (i);

		default:
			PROMIF_DPRINTF(("prom_write: bad device type!\n"));
			return (-1);
		}
		/* NOTREACHED */

	default:
		return (OBP_V2_WRITE(fd, buf, len));
	}
}


int
prom_close(int fd)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		PROMIF_DPRINTF(("prom_close on a SUNMON?\n"));
		return (-1);

	case OBP_V0_ROMVEC_VERSION:
		return ((int)(OBP_V0_CLOSE(fd)));

	default:
		return ((int)(OBP_V2_CLOSE((ihandle_t)fd)));
	}
}
