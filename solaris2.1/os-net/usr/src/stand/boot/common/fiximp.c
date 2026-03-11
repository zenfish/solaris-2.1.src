#ident	"@(#)fiximp.c	1.17	92/07/14 SMI" /* From SunOS 4.1.1 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/cpu.h>
#include <sys/mmu.h>
#include <sys/idprom.h>
#include <sys/promif.h>

/*
 * The following variables are machine-dependent, and are used by boot
 * and kadb. They may also be used by other standalones. Modify with caution!
 */

/*
 * The following default values are appropriate for the SS1. Other OBP-based
 * machines will use getprop() to modify the defaults if necessary,
 * and sunmon machines will set them from tables.
 * A specific arch only needs to dork with these if its values are
 * DIFFERENT from these defaults.
 *
 */
#define	NWINDOWS_DEFAULT	8
#define	NPMGRPS_DEFAULT		128
#define	VAC_DEFAULT		1
#define	VACSIZE_DEFAULT		0x10000
#define	VACLINESIZE_DEFAULT	16
#define	SEGMASK_DEFAULT		0x7f
#define	PAGESHIFT_DEFAULT	12
#define	PAGESIZE_DEFAULT	(1 << PAGESHIFT_DEFAULT)
#define	HOLE_START 		((caddr_t)((NPMGRPPERCTX/2) * PMGRPSIZE))
#define	HOLE_END		((caddr_t)((caddr_t)0 - HOLE_START))
#define	NPMGPERCTX_DEFAULT	4096

/*
 *  XXX: this is already declared in mmu.h
 */
int vac_nlines = 0;

short cputype;
int nwindows = NWINDOWS_DEFAULT;
u_int npmgrps = NPMGRPS_DEFAULT;
int vac = VAC_DEFAULT;
int vac_size = VACSIZE_DEFAULT;
int vac_linesize = VACLINESIZE_DEFAULT;
int mmu_3level = 0;		/* assume 2-level until proven otherwise */
u_int segmask = SEGMASK_DEFAULT;
int pagesize = PAGESIZE_DEFAULT;
caddr_t	hole_start = HOLE_START;
caddr_t	hole_end = HOLE_END;
u_int pageshift = PAGESHIFT_DEFAULT;
u_int npmgrpperctx = NPMGPERCTX_DEFAULT;

int debug_prop = 0;		/* Turn on to enable debugging message */


void
fiximp(void)
{
	struct idprom idp;

	/* So we can use prom* funcs */
	prom_init("boot");

	/* Don't bother testing the IDFORM.  Who really cares? */
	if (prom_getidprom((caddr_t) &idp, sizeof (idp)) != 0)
		prom_panic("Could not read IDprom.  Exiting.");

	cputype = idp.id_machine;

	switch (cputype & CPU_ARCH) {

	case SUN4_ARCH:
		fiximp_sun4(cputype);
		break;
	case SUN4C_ARCH:
		fiximp_sun4c(cputype);
		break;
	case SUN4E_ARCH:
		fiximp_sun4e(cputype);
		break;
	case SUN4M_ARCH:
		fiximp_sun4m(cputype);
		break;
	case SUN4D_ARCH:
		vac = 0;
		break;
	default:
		break;
	}
}
