/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 *	Serial I/O driver for Z8530 chips
 */

#pragma ident	"@(#)zs_common.c	4.86	92/09/23 SMI"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/psw.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/stat.h>
#include <sys/mkdev.h>
#include <sys/cmn_err.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/cpu.h>
#include <sys/eeprom.h>
#include <sys/fault.h>
#include <sys/consdev.h>
#include <sys/zsdev.h>
#include <sys/debug.h>

#include <sys/conf.h>
#include <sys/ksynch.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/errno.h>

#define MAXZS   (40)

int zsdebug = 0;
int nzs = 0;
struct zscom *zscom;
struct zscom *zscurr;
struct zscom *zslast;
extern char  *zssoftCAR;
extern int   hz;
int	zs_watchdog_count = 10;	/* countdown to determine if tx hung */


/*
 * Driver data
 */

#define GETPROP(dip, str, defval)       \
        ddi_getprop(DDI_DEV_T_ANY, (dip), DDI_PROP_DONTPASS, (str), (defval))

int     zs_usec_delay = 2;
int	zssoftpend;
int	default_dtrlow = 3;	/* hold dtr low nearly this long on close */
static ddi_iblock_cookie_t zs_iblock;
static ddi_iblock_cookie_t zs_hi_iblock;
ddi_softintr_t zs_softintr_id;
static zs_addedsoft = 0;


/*
 * Driver information for auto-configuration stuff.
 */

static int zsidentify(dev_info_t *dev);
static int zsprobe(dev_info_t *dev);
static int zsattach(dev_info_t *dev, ddi_attach_cmd_t cmd);
void       zsopinit(struct zscom *zs, struct zsops *zso);
int	   zsmctl(struct zscom *zs, int bits, int how);

static void zsnull_intr(struct zscom *zs);
static int zsnull_softint(struct zscom *zs);

struct zsops zsops_null = {
	zsnull_intr,
	zsnull_intr,
	zsnull_intr,
	zsnull_intr,
	zsnull_softint
};

extern struct streamtab asynctab;	/* default -- from zs_async.c */
 
u_int zs_high_intr(caddr_t argzs);
u_int zsintr(caddr_t intarg);

extern int zsc_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);

extern struct streamtab zsstab;
extern kcondvar_t lbolt_cv;
int             zssoftpend;             /* soft interrupt pending */
kmutex_t        zs_soft_lock;           /* lock protecting zssoftpend */
static kmutex_t zs_curr_lock;           /* lock protecting zscurr */

#define ZSS_CONF_FLAG   (D_NEW | D_MP)
 
DDI_DEFINE_STREAM_OPS(zs_ops, \
		      zsidentify, \
		      zsprobe, \
		      zsattach, \
		      nodev, \
		      nodev, \
                      zsc_info, \
		      ZSS_CONF_FLAG, \
		      &asynctab);

#ifndef	BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */      

#include <sys/modctl.h>
         
/*       
 * Module linkage information for the kernel.
 */      

extern struct mod_ops mod_driverops;
         
static struct modldrv modldrv = {
        &mod_driverops, /* Type of module.  This one is a driver */
        "Z8530 on-board serial driver",
        &zs_ops,        /* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

int
_init(void)
{
	return (mod_install(&modlinkage));
}


static int
_fini()
{
        return (EBUSY);
}
 

_info(struct modinfo *modinfop)
{
        return (mod_info(&modlinkage, modinfop));
}
 
#endif
 
static int
zsidentify(dev_info_t *dev)
{
        if (strcmp(ddi_get_name(dev), "zs") == 0) {
                return (DDI_IDENTIFIED);
        } else
                return (DDI_NOT_IDENTIFIED);
}

static int
zsprobe(dev_info_t *dev)
{
        struct zscc_device *zsaddr;
        register int	rval;
	auto char	c;
 
        rval = DDI_PROBE_FAILURE;
 
        /*
         * temporarily map in  registers
         */
        if (ddi_map_regs(dev, 0, (caddr_t *) &zsaddr, 0, 0)) {
                printf("zsprobe: unable to map registers\n");
                return (rval);
        }
        /*
         * NON-DDI Compliant call
         */
        stop_mon_clock();
 
        /*
         * get in sync with the chip
         */
 
        if (ddi_peekc(dev, (char *)&zsaddr->zscc_control, &c) != DDI_SUCCESS) {
                goto out;
        }
        drv_usecwait(2);
         
        /*
         * The traditional test for the presence of an 8530 has been to write
         * a 15 (octal 017) to its control register address, then read it back.
         * A Z8530 will respond to this with the contents of Read-Register 15.
         * If this address were memory, or something else, we would expect to
	 * see the 15 again.  Normally, the contents of RR15 will be entirely
	 * different.  A Z8530 does not use the D0 and D2 bits of register 15,
         * so they should equal zero.  Compatable chips should do the same.
         * Beware of "enhanced" SCC's that do not guarantee this.
         */
        if (ddi_pokec(dev, (char *)&zsaddr->zscc_control, '\017')
		!= DDI_SUCCESS) {
                	goto out;
        }
        drv_usecwait(2);
        if (ddi_peekc(dev, (char *)&zsaddr->zscc_control, &c) != DDI_SUCCESS) {
                goto out;
        }
        drv_usecwait(2);
        if (c & 5) {
                goto out;
        }

        rval = DDI_PROBE_SUCCESS;
         
out:     
        /*
         * NON-DDI Compliant call
         */
        start_mon_clock();
 
        ddi_unmap_regs(dev, 0, (caddr_t *) &zsaddr, 0, 0);
        return (rval);
}

/*ARGSUSED*/
static int
zsattach(dev_info_t *dev, ddi_attach_cmd_t cmd)
{
	register struct zscom	*zs;
	register int		loops, i;
	register u_int		s;
        register int		softcd, rtsdtr_bits = 0;
	register u_char		rr;
	short			speed[2];
	int			current_chip = ddi_get_instance(dev);
	struct zscc_device	*tmpzs;		/* for mapping purposes */
	char name[16];

	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);

	if (zscom == NULL) {
                nzs = MAXZS;
                zscom = (struct zscom *)
                    kmem_zalloc (MAXZS * sizeof (struct zscom), KM_SLEEP);
                zssoftCAR = kmem_zalloc(MAXZS, KM_SLEEP);
		zscurr = &zscom[(current_chip*2) + 1];
		zslast = &zscom[current_chip*2];
                i = GETPROP(dev, "zs-usec-delay", 0);
                zs_usec_delay = (i > 0) ? i : 2;
        }

        zs = &zscom[current_chip*2];

        /*
         * map in the device registers
         */
        if (ddi_map_regs(dev, 0, (caddr_t *) &zs->zs_addr, 0, 0)) {
                printf("zs%d: unable to map registers\n", current_chip);
                return (DDI_FAILURE);
        }

        tmpzs = zs->zs_addr;

        /*
         * Non-DDI compliant Sun-Ness specfic call(s)
         */

        /*
         * Stop the monitor's polling interrupt.
         *
         * I know that this is not exactly obvious. On all sunmon PROM
         * machines, the PROM has can have a high level periodic clock
         * interrupt going at this time. It uses this periodic interrupt
         * to poll the console tty or kbd uart to check for things like
         * BREAK or L1-A (abort). While we're probing this device out we
         * have to shut that off so the PROM won't get confused by what
         * we're doing to the zs. This has caused some pretty funny bugs
         * in its time.
         *
         * For OPENPROM machines, the prom  takes level12 interrupts directly,
         * but we call this routine anyway (I forget why).
         */
        stop_mon_clock();

        /*
         * Go critical to keep uart from urking.
         */
        s = ddi_enter_critical();

        mutex_init(&zs_soft_lock, "zs_soft_lock",
                           MUTEX_DRIVER, (void *)ZS_PL_HI);
        mutex_init(&zs_curr_lock, "zs_curr_lock",
                           MUTEX_DRIVER, (void *)ZS_PL_HI);

        /*
         * We are about to issue a full reset to this chip.
         * First, now that interrupts are blocked, we will delay up to a
         * half-second, checking both channels for any stray activity.
         * Next we will preserve the time constants from both channels,
         * so that they can be restored after the reset.  This is especially
         * important for the console device.  Finally, do the reset and
         * follow it with an extended recovery while the chip settles down.
         */
	for (loops = 0; loops++ <= 500; DELAY(1000)) {
		SCC_READA(1, rr);
		if ((rr & ZSRR1_ALL_SENT) == 0) continue;
		SCC_READB(1, rr);
		if ((rr & ZSRR1_ALL_SENT) == 0) continue;
		SCC_READA(0, rr);
		if ((rr & ZSRR0_TX_READY) == 0) continue;
		SCC_READB(0, rr);
		if ((rr & ZSRR0_TX_READY) != 0) break;
	}

	SCC_READA(12, speed[0]);
	SCC_READA(13, rr);
	speed[0] |= rr << 8;
	SCC_READB(12, speed[1]);
	SCC_READB(13, rr);
	speed[1] |= rr << 8;

	SCC_WRITE(9, ZSWR9_RESET_WORLD);
	DELAY(10);

        /*
         * Set up the other components of the zscom structs for this chip.
         */
        for (i = 0; i < 2; i++) {
		/*
		 * Property for ignoring DCD.
		 * We switch between 'a' and 'b' ports for this device.
		 */
		static char *prop = "port-a-ignore-cd";

		/*
                 * For this channel, set the hardware address, allocate the
                 * high-level mutex, and update the zscurr pointer.
                 * The high-level lock is shared by both channels because
                 * 8530 register addressing is non-atomic and asymetrical.
                 * Multiple threads crossing paths during this operation
                 * could trash the chip, and thus, possibly the system console.
		 */
		if (i == 0) {           /* port A */
			zs->zs_addr = (struct zscc_device *)
			    ((int)tmpzs | ZSOFF);
                        zs->zs_excl_hi = (kmutex_t *)
                                kmem_zalloc(sizeof(kmutex_t), KM_SLEEP);
                        mutex_init(zs->zs_excl_hi, "zs_excl_hi lock",
                                   MUTEX_DRIVER, (void *)ZS_PL_HI);
                        (zs+1)->zs_excl_hi = zs->zs_excl_hi;
		} else {                /* port B */
			zs++;
			zs->zs_addr = (struct zscc_device *)
			    ((int)tmpzs & ~ZSOFF);
			zscurr = zs;
		}
		zs->zs_unit = current_chip * 2 + i;
		zs->zs_dip = dev;
                zs->zs_excl = (kmutex_t *)
                        kmem_zalloc(sizeof(kmutex_t), KM_SLEEP);
                mutex_init(zs->zs_excl, "zs_excl lock",
                           MUTEX_DRIVER, (void *)ZS_PL);

		zsopinit(zs, &zsops_null);

		prop[5] = 'a' + i;
		softcd = GETPROP((dev_info_t *)(dev), prop, 0);
		zssoftCAR[zs->zs_unit] = softcd;
		if (softcd)
			rtsdtr_bits = ZSWR5_RTS | ZSWR5_DTR;

                mutex_enter(&zs_soft_lock);

		/*
		 * Set up the default asynch modes
		 * so the monitor will still work
		 */
		SCC_WRITE(4, ZSWR4_PARITY_EVEN | ZSWR4_1_STOP | ZSWR4_X16_CLK);
		SCC_WRITE(3, ZSWR3_RX_8);
		SCC_WRITE(11, ZSWR11_TXCLK_BAUD | ZSWR11_RXCLK_BAUD);
		SCC_WRITE(12, (speed[i] & 0xff));
		SCC_WRITE(13, (speed[i] >> 8) & 0xff);
		SCC_WRITE(14, ZSWR14_BAUD_FROM_PCLK);
		SCC_WRITE(3, ZSWR3_RX_8 | ZSWR3_RX_ENABLE);
		SCC_WRITE(5, ZSWR5_TX_ENABLE | ZSWR5_TX_8 | rtsdtr_bits);
		SCC_WRITE(14, ZSWR14_BAUD_ENA | ZSWR14_BAUD_FROM_PCLK);

		/*
		 * The SYNC pin on the second SCC (keyboard & mouse) may not
                 * be connected and noise creates transitions on this line.
                 * This floods the system with interrupts, unless the
                 * Sync/Hunt Interrupt Enable is cleared.  So write
                 * register 15 with everything we need but that one.
		 */
		if (GETPROP((dev_info_t *)(zs->zs_dip), "keyboard", 0)) {
	        	SCC_WRITE(15, ZSR15_BREAK | ZSR15_TX_UNDER |
	                      	ZSR15_CTS | ZSR15_CD);
		}

		SCC_WRITE0(ZSWR0_RESET_ERRORS);
		SCC_WRITE0(ZSWR0_RESET_STATUS);
                mutex_exit(&zs_soft_lock);

        	zs->zs_dtrlow = hrestime.tv_sec - default_dtrlow;
		zsa_init(zs);
        }

	SCC_WRITE(9, ZSWR9_MASTER_IE | ZSWR9_VECTOR_INCL_STAT);
	DELAY(4000);

        /*
         * Two levels of interrupt - chip interrupts at a high level (12),
         * (which is seen below as zs_high_intr), and then as a secondary 
         * stage soft interrupt as seen in zsintr below.
         *
         * Because zs_high_intr does a window save, as well as calls to
         * other functions, we cannot install it as a "fast" interrupt
         * that would execute right out of the trap window.  Too bad...
         */
        if (ddi_add_intr(dev, (u_int) 0, &zs_hi_iblock,
            (ddi_idevice_cookie_t *) 0, zs_high_intr,
            (caddr_t) 0) != DDI_SUCCESS) {
                panic("cannot set high level zs interrupt");
                /*NOTREACHED*/
        }

	if (zs_addedsoft == 0) {
		if (ddi_add_softintr(dev, DDI_SOFTINT_HIGH, &zs_softintr_id,
		    &zs_iblock, (ddi_idevice_cookie_t *) 0,
		    zsintr, (caddr_t) 0) != DDI_SUCCESS) {
			panic("cannot set second stage zs interrupt");
			/*NOTREACHED*/
		}

		zs_addedsoft++;	/* we only need one zsintr! */
	}

        /*
         * Non-DDI compliant Sun-Ness specific call
         */
        start_mon_clock();      /* re-enable monitor's polling interrupt */

        if (zs > zslast)
		zslast = zs;

        (void) ddi_exit_critical(s);

	if (!GETPROP(zs->zs_dip, "keyboard", 0)) {

		/*
		 * Export names for channel a or b consconfig match...
		 * The names exported to the filesystem include the
		 * designated tty'a' type name and may not match the PROM
		 * pathname.  This is especially true on sun4d.  Note the
		 * special name "obp-console-name" used in these calls.
		 * This keeps the ports and devlinks programs from seeing these
		 * names. (But allows ddi_pathname_to_dev_t to see them.)
		 */
		(void) strcpy(name, "a");
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    ddi_get_instance(dev) * 2,
		    "obp-console-name", NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}
		(void) strcpy(name, "b");
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    (ddi_get_instance(dev) * 2) + 1,
		    "obp-console-name", NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}

		/*
		 * Exported device names... (This table omits the "cu" names
		 * and dev_t's).
		 *
		 * 	Arch-Mach	Inst/dev_t's		Port name
		 *	=========	============		=========
		 *
		 *	sun4/4c/4e	0 / 0,1			ttya/b
		 *	sun4/4c/4e	1 / 2,3			mouse/kbd
		 *	sun4/330 only	2 / 4,5			ttyc/ttyd
		 *
		 *	sun4d		N / 2N,2N+1		tty'a'+N/
		 *			N = 2 * sun4d_board#	tty'b'+N
		 *			N in set of {0,2,4,6,8,10,12,14,16,18}
		 *			Any 1 or more may be present.
		 *
		 *	sun4d		M / 2M,2M+1		mouse/kbd
		 *			M = 1 + (2 * sun4d_board#)
		 *			M in set of {1,3,5,7,9,11,13,15,17,19}
		 *			Any 1 or more may be present.
		 *
		 *	On sun4d, the lowest board# (by convention) includes
		 *	the system's mouse/kbd port.  Currently, mouse/kbd
		 *	ports are NOT exported. (consconfig uses the designated
		 *	mouse/kbd ports with carnal knowledge of the driver.)
		 */
		sprintf(name, "%c", (ddi_get_instance(dev) + 'a'));
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    ddi_get_instance(dev) * 2,
		    DDI_NT_SERIAL_MB, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}
		sprintf(name, "%c", (ddi_get_instance(dev) + 'b'));
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    (ddi_get_instance(dev) * 2) + 1,
		    DDI_NT_SERIAL_MB, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}
		sprintf(name, "%c,cu", (ddi_get_instance(dev) + 'a'));
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    (ddi_get_instance(dev) * 2) | OUTLINE,
		    DDI_NT_SERIAL_MB_DO, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}
		sprintf(name, "%c,cu", (ddi_get_instance(dev) + 'b'));
		if (ddi_create_minor_node(dev, name, S_IFCHR,
		    ((ddi_get_instance(dev)  * 2) + 1) | OUTLINE,
		    DDI_NT_SERIAL_MB_DO, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dev, NULL);
			return (DDI_FAILURE);
		}
	}
	ddi_report_dev(dev);
	return (DDI_SUCCESS);
}

/*
 * SCC High Level Interrupt Handler
 *
 * This routine fields the level 12 interrupts generated by the 8530 chips.
 * When the SCC interrupts the conditions that triggered it are available
 * for reference in Read Register 3 of the A channel (RR3A).  Of these, the
 * one with the highest priority will be latched as the Interrupt Under
 * Service when the system acknowledges the interrupt.  We program the SCC
 * to set status information in bits V3 to V1 of RR2B which classifies the
 * IUS as follows:
 *
 *          V3  V2  V1  Channel     Interrupt type
 *         -------------------------------------------------------------
 *           1   0   0     A     Transmit buffer empty
 *           1   0   1     A     External Status change
 *           1   1   0     A     Received character available
 *           1   1   1     A     Special Receive Condition
 *           0   0   0     B     Transmit buffer empty
 *           0   0   1     B     External Status change
 *           0   1   0     B     Received character available
 *           0   1   1     B     Special Receive Condition OR no interrupt
 *
 * We keep a pointer to the B side of the most recently interrupting chip
 * in zscurr.  If no interrupt is pending on a chip V3-V1 are guaranteed to
 * equal 011.  If we have this pattern, we read the Interrupt Pending bits
 * in RR3A.  If they are zero, this chip did not cause the interrupt so we
 * must poll the rest.
 */

/* 'argzs' actually 'struct zscom *argzs' */

/*ARGSUSED*/
u_int
zs_high_intr(caddr_t argzs)
{
	register struct zscom	*zs;
	register u_char		istat, isource;
	register int		unit;

        mutex_enter(&zs_curr_lock);
	zs = zscurr;				/* Points at Channel B */
        mutex_enter(zs->zs_excl_hi);
	SCC_READ(2, istat);			/* RR2B vector has status */
	if ((istat & 0x6) == 6) {		/* Special Receive or None */
		unit = nzs >> 1;
		SCC_READA(3, isource);		/* get IP bits */
		while (isource == 0) {
                        mutex_exit(zs->zs_excl_hi);
                        if (--unit == 0) {
                                mutex_exit(&zs_curr_lock);
				return (0);	/* Must not be for us. */
			}
			while (1)  {
				zs += 2;		/* Always Channel B */
				if (zs > zslast)
					zs = &zscom[1];
				if (zs->zs_dip != NULL)	/* Device present? */
					break;
			}
                        mutex_enter(zs->zs_excl_hi);
			SCC_READA(3, isource);
		}
		if (zs != zscurr) {		/* If zs changed, */
			zscurr = zs;		/* update zscurr and */
			SCC_READ(2, istat);	/* read vector for next round */
		}
	}

	if (istat & 8)
		zs -= 1;

        mutex_exit(&zs_curr_lock);              /* we're done with zscurr */
	(zs->zs_vec[(istat >> 1) & 3])(zs);	/* call the handler */
	SCC_WRITE0(ZSWR0_CLR_INTR);		/* clear highest IUS */
        mutex_exit(zs->zs_excl_hi);
	return (1);
}

/*
 * Handle a second-stage interrupt.
 */
/*ARGSUSED*/
u_int
zsintr(caddr_t intarg)
{
	register struct zscom *zs;
        register int    rv;

        /*
         * Test and clear soft interrupt.
         */
        mutex_enter(&zs_soft_lock);
	rv = zssoftpend;
        if (rv != 0) {
            zssoftpend = 0;
        }
        mutex_exit(&zs_soft_lock);
         
        if (rv) {
                for (zs = &zscom[0]; zs <= zslast; zs++) {
			if (zs->zs_dip == NULL)		/* Device present? */
				continue;
                        mutex_enter(zs->zs_excl_hi);
                        if (zs->zs_flags & ZS_NEEDSOFT) {
                                zs->zs_flags &= ~ZS_NEEDSOFT;
                                mutex_exit(zs->zs_excl_hi);
                                (*zs->zs_ops->zsop_softint)(zs);
                        } else {
                                mutex_exit(zs->zs_excl_hi);
                        }
                }
        }
        return (rv);
}

void
setzssoft()
{
        ddi_trigger_softintr(zs_softintr_id);
	return;
}
 
/*
 * Install a new ops vector into low level vector routine addresses
 */
void
zsopinit(struct zscom *zs, struct zsops *zso)
{
	zs->zs_vec[0]	= zso->zsop_txint;
	zs->zs_vec[1]	= zso->zsop_xsint;
	zs->zs_vec[2]	= zso->zsop_rxint;
	zs->zs_vec[3]	= zso->zsop_srint;
	zs->zs_ops = zso;
	return;
}
 
/*
 * Set or get the modem control status.
 */
int
zsmctl(struct zscom *zs, int bits, int how)
{
	register int mbits, obits, now, held;

        ASSERT(mutex_owned(zs->zs_excl_hi));
        ASSERT(mutex_owned(zs->zs_excl));

again:
	mbits = zs->zs_wreg[5] & (ZSWR5_RTS|ZSWR5_DTR);
	SCC_WRITE0(ZSWR0_RESET_STATUS);
	mbits |= SCC_READ0() & (ZSRR0_CD|ZSRR0_CTS);
        ZSDELAY();
	obits = mbits;
	switch (how) {

	case DMSET:
		mbits = bits;
		break;

	case DMBIS:
		mbits |= bits;
		break;

	case DMBIC:
		mbits &= ~bits;
		break;

	case DMGET:
		return (mbits);
	}

	now = hrestime.tv_sec;
	held = now - zs->zs_dtrlow;
 
        /*
         * if DTR is going low, stash current time away
         */
	if (~mbits & obits & ZSWR5_DTR)
		zs->zs_dtrlow = now;

        /*               
         * if DTR is going high, sleep until it has been low a bit
         */
	if ((mbits & ~obits & ZSWR5_DTR) && (held < default_dtrlow)) {
                mutex_exit(zs->zs_excl_hi);
                COND_WAIT(lbolt_condp, PRISAME, (lock_t *)zs->zs_excl, ZS_PL);
                mutex_enter(zs->zs_excl_hi);
		goto again;
	}

	zs->zs_wreg[5] &= ~(ZSWR5_RTS|ZSWR5_DTR);
	SCC_BIS(5, mbits & (ZSWR5_RTS|ZSWR5_DTR));
	return (mbits);
}

/*
 * Program the Z8530 registers.
 */
void
zs_program(struct zs_prog *zspp)
{
	register struct zscom *zs = zspp->zs;
	register int	loops;
	register u_char	c;
	register u_char wr10 = 0, wr14 = 0;

        ASSERT(mutex_owned(zs->zs_excl));
        ASSERT(mutex_owned(zs->zs_excl_hi));

	/*
	 * There are some special cases to account for before reprogramming.
	 * We might be transmitting, so delay 100,000 usec (worst case at 110
	 * baud) for this to finish, then disable the receiver until later,
	 * reset the External Status Change latches and the error bits, and
	 * drain the receive FIFO.
	 * XXX: Doing any kind of reset (WR9) here causes trouble!
	 */
	if (zspp->flags & ZSP_SYNC) {
		SCC_WRITE(7, SDLCFLAG);
		wr10 = ZSWR10_PRESET_ONES;
		if (zspp->flags & ZSP_NRZI)
			wr10 |= ZSWR10_NRZI;
		SCC_WRITE(10, wr10);
	} else {
		for (loops = 1000; loops > 0; --loops) {
			SCC_READ(1, c);
			if (c & ZSRR1_ALL_SENT)
				break;
			DELAY(100);
		}
		SCC_WRITE(3, 0);
		SCC_WRITE0(ZSWR0_RESET_STATUS);
		SCC_WRITE0(ZSWR0_RESET_ERRORS);
		c = SCC_READDATA();		/* Empty the FIFO */
		c = SCC_READDATA();
		c = SCC_READDATA();
	}

	/*
	 * Programming the SCC is done in three phases.
	 * Phase one sets operating modes:
	 */
	SCC_WRITE(4, zspp->wr4);
	SCC_WRITE(11, zspp->wr11);
	SCC_WRITE(12, zspp->wr12);
	SCC_WRITE(13, zspp->wr13);
        if (zspp->flags & ZSP_PLL) {
                SCC_WRITE(14, ZSWR14_DPLL_SRC_BAUD);
                SCC_WRITE(14, ZSWR14_DPLL_NRZI);
        } else
                SCC_WRITE(14, ZSWR14_DPLL_DISABLE);

	/*
	 * Phase two enables special hardware functions:
	 */
	wr14 = ZSWR14_BAUD_FROM_PCLK | ZSWR14_BAUD_ENA;
	if (zspp->flags & ZSP_LOOP)
		wr14 |= ZSWR14_LOCAL_LOOPBACK;
	if (zspp->flags & ZSP_ECHO)
		wr14 |= ZSWR14_AUTO_ECHO;
	SCC_WRITE(14, wr14);
	SCC_WRITE(3, zspp->wr3);
	SCC_WRITE(5, zspp->wr5);

	SCC_WRITE0(ZSWR0_RESET_TXCRC);

	if (zspp->flags & ZSP_PARITY_SPECIAL) {
		SCC_WRITE(1, ZSWR1_PARITY_SPECIAL);
	} else {
		SCC_WRITE(1, 0);
	}

	/*
	 * Phase three enables interrupt sources:
	 */
	SCC_WRITE(15, zspp->wr15);
	SCC_WRITE0(ZSWR0_RESET_STATUS);
	SCC_WRITE0(ZSWR0_RESET_ERRORS);
	SCC_BIS(1, ZSWR1_INIT);

	return;
}

static void
zsnull_intr(struct zscom *zs)
{
	register short	c;

	SCC_WRITE0(ZSWR0_RESET_TXINT);
	SCC_WRITE0(ZSWR0_RESET_STATUS);
	c = SCC_READDATA();
        ZSDELAY();
#ifdef lint
        c = c;
#endif lint
	SCC_WRITE0(ZSWR0_RESET_ERRORS);
	return;
}

static int
zsnull_softint(struct zscom *zs)
{
	cmn_err(CE_WARN, "zs%d: unexpected soft int\n", zs->zs_unit);
	return (0);
}
