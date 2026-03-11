#ident	"@(#)devio.c	1.4	92/07/14 SMI"
/*
 * from @(#)devio.c 1.5 90/07/12
 * Copyright (c) 1985-1991 by Sun Microsystems, Inc.
 */

/*
 * Device interface code for standalone I/O system.
 *
 * Most simply indirect thru the table to call the "right" routine.
 */

#include <sys/param.h>
#include <sys/saio.h>
#include <sys/comvec.h>

extern caddr_t devalloc(enum MAPTYPES type, caddr_t addr, u_int sz);
extern caddr_t resalloc(enum RESOURCES restype, u_int sz);
extern int prom_type;
extern union sunromvec *romp;
static int romdev;

int
devread(struct saioreq *sip)
{
	if (prom_type == OBP_V0_ROMVEC_VERSION) {
		return (((*romp->obp.v_read_blocks)(romdev,
		    sip->si_cc >> DEV_BSHIFT,
		    sip->si_bn, sip->si_ma)) << DEV_BSHIFT);
	}
	return ((*sip->si_boottab->b_strategy)(sip, READ));
}

/*
 * unsigned int to hex/ascii
 */
static int
utox(char *p, register u_int n)
{
	char buf [32];
	register char *cp = buf;
	register char *bp = p;

	do {
		*cp++ = "0123456789abcdef"[n & 0xf];
		n >>= 4;
	} while (n);

	do {
		*bp++ = *--cp;
	} while (cp > buf);

	*bp = (char)0;
	return (bp - p);
}

int
devopen(register struct saioreq *sip)
{
	register struct devinfo *dp;
	register caddr_t a;

	if (prom_type == OBP_V0_ROMVEC_VERSION) {
		char name[32] = "sd(0,";
		register char *p = &name[5];

		p += utox(p, (u_int)(sip->si_unit));
		*p++ = ',';
		p += utox(p, (u_int)(sip->si_boff));
		*p++ = ')';
		*p = (char)0;

		return ((romdev = (*romp->obp.v_open)(name)) == 0);
	}

	sip->si_devaddr = sip->si_devdata = sip->si_dmaaddr = (char *)0;
	dp = sip->si_boottab->b_devinfo;
	if (dp) {
		/* Map controller number into controller address */
		if (sip->si_ctlr < dp->d_stdcount) {
			sip->si_ctlr = (int)((dp->d_stdaddrs)[sip->si_ctlr]);
		}
		/* Map in device itself */
		if (dp->d_devbytes) {
			if ((a = (caddr_t)devalloc(dp->d_devtype, 
			(caddr_t)sip->si_ctlr, (u_int)dp->d_devbytes)) == 0)
				return (-1);
			sip->si_devaddr = a;
		}
		if (dp->d_dmabytes) {
			if ((a = resalloc(RES_DMAMEM, dp->d_dmabytes)) == 0)
				return (-1);
			sip->si_dmaaddr = a;
		}
		if (dp->d_localbytes) {
			if ((a = resalloc(RES_MAINMEM, dp->d_localbytes)) == 0)
				return (-1);
			sip->si_devdata = a;
		}
	}
	return ((sip->si_boottab->b_open)(sip));
}

devclose(struct saioreq *sip)
{
	if (prom_type == OBP_V0_ROMVEC_VERSION)
		return ((*romp->obp.v_close)(romdev));

	return ((sip->si_boottab->b_close)(sip));
}
