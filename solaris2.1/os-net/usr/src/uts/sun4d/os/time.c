/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)time.c	1.19	92/09/26 SMI"

/*
 * This whole concept is bogus!
 * For sun4d/SuperSPARC we really should have POST provide us with a
 * "calibration" value which can be then put in an OBP/forth property.
 *
 * Also, as far as I can tell, the only use of this is busy-wait,
 * which could be done equally well by reading the hi-res timer.
 */

extern int Cpudelay;	/* delay loop count/usec */
extern int cpudelay;	/* for compatibility with old macros */

/*
 * delay ~= (usecs * (Cpudelay * 2 + 3) + 8) / mips
 */
static
setdelay(mips)
	int mips;
{
	Cpudelay = 0;
	if (mips > 3) {
		Cpudelay = (mips - 2) >> 1;
	}
}

#if	defined(NOBOOT) || defined(SAS) || defined(MPSAS) || defined(SUN4D_SAS)
#define	MIPS_RATING	1
#else
#define	BRINGUP
#ifdef BRINGUP
#define	MIPS_RATING	10
#else
#define	MIPS_RATING	70
#endif
#endif
/*
 * set delay constant for usec_delay()
 */
void
setcpudelay()
{
	setdelay(MIPS_RATING);
	cpudelay = Cpudelay;	/* is this legit? */
}
