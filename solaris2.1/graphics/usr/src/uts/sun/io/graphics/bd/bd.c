#ident	"@(#)bd.c 1.1 92/09/23 SMI"
/*
 * Copyright (c) 1988 - 1991 Sun Microsystems, Inc.
 *
 * Buttonbox and Dialbox streams module:
 * Converts raw stream from dialbox and buttonbox into vuid events.
 */

/*-------------------------------------------------------------------*/
void printf(char *format, ...);

/* *************************
#define	DIAL_BUTTON_DEBUG 0
#define	DIAL_BUTTON_DEBUG 1
#define	DIAL_BUTTON_DEBUG 4
#define	DIAL_BUTTON_DEBUG 9
***************************/

#ifdef	DIAL_BUTTON_DEBUG
int	dial_button_debug = DIAL_BUTTON_DEBUG;
static void
bd_debug(int debug_msg_level, char *fmt, int what)
{
	if (debug_msg_level <= dial_button_debug)
	{
		(void)printf(fmt, what);
	}
}
#else	DIAL_BUTTON_DEBUG
#define	bd_debug(A, B, C)
#endif	DIAL_BUTTON_DEBUG

/*-------------------------------------------------------------------*/

#include <sys/types.h>
#include <sys/systm.h>
#include <sys/param.h>
#include <sys/termio.h>
#include <sys/termios.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/time.h>
#include <xview/win_event.h>
#include <sys/graphics/bdio.h>

/*-------------------------------------------------------------------*/

#ifndef BUILD_STATIC			/* Loadable module support. */

#include <sys/errno.h>
#include <sys/modctl.h>
#include <sys/conf.h>			/* for struct fmodsw */

extern struct streamtab bd_info;

extern struct streamtab dedumpinfo;

static struct fmodsw fsw = {
	"bd",			/* module name (max 8 char + NULL) */
	&bd_info, 		/* pointer to streamtab for this mod.*/
	D_OLD,			/* old style driver */
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_strmodops;	/* this is a streams module */

static struct modlstrmod modlstrmod = {
	&mod_strmodops,		/* pointer to modules ops structure */
	"streams mod: buttons and dials",
	&fsw			/* pointer to fmodsw structure */
};

static struct modlinkage modlinkage = {
	MODREV_1,		/* rev of loadable modules system */
	(void *)&modlstrmod,	/* /// NULL terminated list of */
	NULL			/* \\\ linkage structures */
};

/*
 * When open_keepcnt == 0,  the module is unloadable.
 */
static int open_keepcnt = 0;

_init()
{
	bd_debug(9, "\nbd: _init: entering.\n", 0);
	return (mod_install(&modlinkage));
}

_fini()
{
	bd_debug(9, "\nbd: _fini: entering.\n", 0);
	if (open_keepcnt != 0)
	{
		bd_debug(2, "bd: _fini: open_keepcnt %d (EBUSY).\n",
			open_keepcnt);
		return (EBUSY);
	}
	else
	{
		bd_debug(2,
			"bd: _fini: open_keepcnt %d (UNLOAD OK).\n",
			open_keepcnt);
		return (mod_remove(&modlinkage));
	}

}

_info(struct modinfo *modinfop)
{
	bd_debug(9, "\nbd: _info: entering.", 0);
	return (mod_info(&modlinkage, modinfop));
}
#endif BUILD_STATIC

/*-------------------------------------------------------------------*/

/*
 * States of the input routine
 */
#define SYNC		0
#define MSB		6
#define LSB		7
#define NDIALS		8

/*
 * convert  device units to 1/64th degrees
 */
#define	DIAL_SCALE(n) ((n) * 90)

static struct module_info rminfo = {0, "bd", 0, INFPSZ, 0, 0};
static struct module_info wminfo = {0, "bd", 0, INFPSZ, 0, 0};

int putnext(queue_t *q, mblk_t *mp);

static void bdinit(queue_t *q);
static void button_init(queue_t *q);
static void bdioctl(queue_t *q,	mblk_t	*mp);
static void send_event(struct firm_event *bd_ev, queue_t *q);
static void bdinput(register unsigned int c, queue_t *q);

static int bdopen(queue_t *q, dev_t dev, int flag, int	sflag);
static int bdrput(queue_t *q, mblk_t *mp);
static int bdwput(queue_t *q, mblk_t *mp);
static int bdclose(queue_t *q, int flag);

static struct qinit rinit = {
	bdrput, NULL, bdopen, bdclose, NULL, &rminfo, NULL };


static struct qinit winit = {
	bdwput, NULL, NULL, NULL, NULL, &wminfo, NULL };


struct streamtab bd_info = {&rinit, &winit, NULL, NULL};


/* 
 * Local state information of devices (only one instance supported)
 */
static struct bd_softc {
	int	read_mode;	/* read mode */
	int	ioctl_wait_id;	/* waiting for a reply to this ioctl */
	int	ioctl_error;    /* error return from ioctl*/
	int	delta[NDIALS];	/* Accum. deltas since last read */
	/* The following variables are used for raw input processing */
	/* together they determine the state of the input stream */
	int	in_state;	/* Current state of input processing */
	int	in_dial;	/* current dial being read */
	int	in_sign;	/* direction of delta */
	int	in_delta;	/* and its delta so far */
} bd_softc;

static struct bd_softc *bd_softc_p = &bd_softc;

/*
 * Send downstream ioctls to setup the port hardware to talk to the 
 * buttonbox or dialbox. Called by bdopen().
 * Returns 0 on success, errno on error. 
 */
static int
bd_setup_port(
	queue_t	*q)			    /* pointer to read queue  */
{
	struct iocblk	*iocb_p;
	mblk_t		*mblk_ioctl_p;	    /* ioctl msg blk pointer  */
	mblk_t		*mblk_ioctl_data_p; /* ioctl data blk pointer */
	struct termios	*termios_p;	    /* seen as a struct termio*/
	int		*modem_bits_p;	    /* seen as array of bits  */
#ifndef _STYPES
	cred_t		*cred_p;
#endif

	/*
	 * Send the ioctls only during the first open:
	 */
	if (open_keepcnt > 0)
	{
		bd_debug(3, "bd_setup_port: skipping ioctls.\n", 0);
		return 0;
	}

	/*
	 * Allocate resources to send a downstream termio ioctl:
	 */
	while ((mblk_ioctl_p = allocb(sizeof (struct iocblk), BPRI_HI))
								== NULL)
	{
		if (strwaitbuf(sizeof (struct iocblk), BPRI_HI))
		{
			return(ENOMEM);
		}
	}

	while ((mblk_ioctl_data_p = allocb(sizeof (struct termios),
						BPRI_HI)) == NULL)
	{
		if (strwaitbuf(sizeof (struct termios), BPRI_HI))
		{
			freemsg(mblk_ioctl_p);
			return(ENOMEM);
		}
	}

	iocb_p = (struct iocblk *)mblk_ioctl_p->b_wptr;
#ifndef _STYPES
	iocb_p->ioc_cr = cred_p = crget();
#endif
	iocb_p->ioc_cmd = TCSETS;
	iocb_p->ioc_uid = 0;
	iocb_p->ioc_gid = 0;
	iocb_p->ioc_id = getiocseqno();
	iocb_p->ioc_count = sizeof (struct iocblk);
	iocb_p->ioc_error = 0;
	iocb_p->ioc_rval = 0;
	mblk_ioctl_p->b_wptr +=
		(sizeof *iocb_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_p->b_datap->db_type = M_IOCTL;
	termios_p = (struct termios *)mblk_ioctl_data_p->b_wptr;
	termios_p->c_iflag = 0;
	termios_p->c_oflag = 0;
	termios_p->c_cflag = CREAD|CS8|B9600;
	termios_p->c_lflag = 0;
	bzero((caddr_t)termios_p->c_cc, NCCS);
	mblk_ioctl_data_p->b_wptr +=
		(sizeof *termios_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_data_p->b_datap->db_type = M_DATA;
	mblk_ioctl_p->b_cont = mblk_ioctl_data_p;

	/*
	 * Send it off:
	 */
	bd_debug(3, "bd_setup_port: sending TCSETS ioctl.\n", 0);
	bd_softc_p->ioctl_wait_id = iocb_p->ioc_id;
	putnext(WR(q), mblk_ioctl_p);

	/*
	 * Now wait for it.  Our read put routine will
	 * wake us up when it arrives.
	 */
	while (bd_softc_p->ioctl_wait_id)
	{
		bd_debug(3,
		    "bd_setup_port: waiting for TCSETS ioctl.\n", 0);
		if (sleep((caddr_t)&bd_softc_p->ioctl_wait_id,
						STOPRI | PCATCH ))
		{
			ttolwp(curthread)->lwp_error = EINTR;
			goto handle_ioctl_error;
		}
	}

	if (ttolwp(curthread)->lwp_error = bd_softc_p->ioctl_error)
	{
		goto handle_ioctl_error;
	}

#ifndef _STYPES
	crfree(cred_p);
#endif

#ifdef NOTDEF
/* <<<<<<<<<<<<<<<<<<<<<<<<<<<WORK HERE>>>>>>>>>>>>>>>>>>>>>>>>>>>> */
see the modem bits

	/*
	 * Allocate resources to send a downstream modem bits ioctl:
	 */
	while ((mblk_ioctl_p = allocb(sizeof (struct iocblk), BPRI_HI))
								== NULL)
	{
		if (strwaitbuf(sizeof (struct iocblk), BPRI_HI))
		{
			return(ENOMEM);
		}
	}

	while ((mblk_ioctl_data_p = allocb(sizeof (*modem_bits_p),
						BPRI_HI)) == NULL)
	{
		if (strwaitbuf(sizeof (*modem_bits_p), BPRI_HI))
		{
			freemsg(mblk_ioctl_p);
			return(ENOMEM);
		}
	}

	iocb_p = (struct iocblk *)mblk_ioctl_p->b_wptr;
#ifndef _STYPES
	iocb_p->ioc_cr = cred_p = crget();
#endif
	iocb_p->ioc_cmd = TIOCMGET;
	iocb_p->ioc_uid = 0;
	iocb_p->ioc_gid = 0;
	iocb_p->ioc_id = getiocseqno();
	iocb_p->ioc_count = sizeof (struct iocblk);
	iocb_p->ioc_error = 0;
	iocb_p->ioc_rval = 0;
	mblk_ioctl_p->b_wptr +=
		(sizeof *iocb_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_p->b_datap->db_type = M_IOCTL;
	modem_bits_p = (int *)mblk_ioctl_data_p->b_wptr;
	*modem_bits_p = 0;
	mblk_ioctl_data_p->b_wptr +=
	    (sizeof *modem_bits_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_data_p->b_datap->db_type = M_DATA;
	mblk_ioctl_p->b_cont = mblk_ioctl_data_p;

	/*
	 * Send it off:
	 */
	bd_softc_p->ioctl_wait_id = iocb_p->ioc_id;
	putnext(WR(q), mblk_ioctl_p);

	/*
	 * Now wait for it.  Our read put routine will
	 * wake us up when it arrives.
	 */
	while (bd_softc_p->ioctl_wait_id)
	{
		if (sleep((caddr_t)&bd_softc_p->ioctl_wait_id,
						STOPRI | PCATCH ))
		{
			ttolwp(curthread)->lwp_error = EINTR;
			goto handle_ioctl_error;
		}
	}

	if (ttolwp(curthread)->lwp_error = bd_softc_p->ioctl_error)
	{
		goto handle_ioctl_error;
	}

#ifndef _STYPES
	crfree(cred_p);
#endif
	return 0;

/* <<<<<<<<<<<<<<<<<<<<<<<<<<<WORK HERE>>>>>>>>>>>>>>>>>>>>>>>>>>>> */
#endif NOTDEF
/* <<<<<<<<<<<<<<<<<<<<<<<<<<<WORK HERE>>>>>>>>>>>>>>>>>>>>>>>>>>>> */

	/*
	 * Allocate resources to send a downstream modem bits ioctl:
	 */
	while ((mblk_ioctl_p = allocb(sizeof (struct iocblk), BPRI_HI))
								== NULL)
	{
		if (strwaitbuf(sizeof (struct iocblk), BPRI_HI))
		{
			return(ENOMEM);
		}
	}

	while ((mblk_ioctl_data_p = allocb(sizeof (*modem_bits_p),
						BPRI_HI)) == NULL)
	{
		if (strwaitbuf(sizeof (*modem_bits_p), BPRI_HI))
		{
			freemsg(mblk_ioctl_p);
			return(ENOMEM);
		}
	}

	iocb_p = (struct iocblk *)mblk_ioctl_p->b_wptr;
#ifndef _STYPES
	iocb_p->ioc_cr = cred_p = crget();
#endif
	iocb_p->ioc_cmd = TIOCMSET;
	iocb_p->ioc_uid = 0;
	iocb_p->ioc_gid = 0;
	iocb_p->ioc_id = getiocseqno();
	iocb_p->ioc_count = sizeof (struct iocblk);
	iocb_p->ioc_error = 0;
	iocb_p->ioc_rval = 0;
	mblk_ioctl_p->b_wptr +=
		(sizeof *iocb_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_p->b_datap->db_type = M_IOCTL;
	modem_bits_p = (int *)mblk_ioctl_data_p->b_wptr;
	*modem_bits_p = TIOCM_DTR;
	mblk_ioctl_data_p->b_wptr +=
	    (sizeof *modem_bits_p)/(sizeof *mblk_ioctl_data_p->b_wptr);
	mblk_ioctl_data_p->b_datap->db_type = M_DATA;
	mblk_ioctl_p->b_cont = mblk_ioctl_data_p;

	/*
	 * Send it off:
	 */
	bd_debug(3, "bd_setup_port: sending TIOCMSET ioctl.\n", 0);
	bd_softc_p->ioctl_wait_id = iocb_p->ioc_id;
	putnext(WR(q), mblk_ioctl_p);

	/*
	 * Now wait for it.  Our read put routine will
	 * wake us up when it arrives.
	 */
	while (bd_softc_p->ioctl_wait_id)
	{
		bd_debug(3,
		    "bd_setup_port: waiting for TIOCMSET ioctl.\n", 0);
		if (sleep((caddr_t)&bd_softc_p->ioctl_wait_id,
						STOPRI | PCATCH ))
		{
			ttolwp(curthread)->lwp_error = EINTR;
			goto handle_ioctl_error;
		}
	}

	if (ttolwp(curthread)->lwp_error = bd_softc_p->ioctl_error)
	{
		goto handle_ioctl_error;
	}

#ifndef _STYPES
	crfree(cred_p);
#endif
	return 0;

/* <<<<<<<<<<<<<<<<<<<<<<<<<<<WORK HERE>>>>>>>>>>>>>>>>>>>>>>>>>>>> */

handle_ioctl_error:

	bd_debug(3, "bd_setup_port: ioctl TCSETS failed: errno: %d\n",
				ttolwp(curthread)->lwp_error);
#ifndef _STYPES
	crfree(cred_p);
#endif
	return (EIO);
}

/* ARGSUSED q */
static int
bdopen(
	queue_t	*q,		/* pointer to read queue */
	dev_t	dev,		/* Major/minor device number */
				/*	(0 for a streams module) */
	int	open_flag,	/* file open flag (0 for module) */
	int	sflag)		/* stream open flag */
{
	bd_debug(9, "bdopen: entering.\n", 0);

	/*
	 * Set up queue pointers, so that the "put" procedure will
	 * accept replies to the "ioctl" messages we send down.
	 */
	q->q_ptr = (caddr_t) bd_softc_p;
	WR(q)->q_ptr = (caddr_t) bd_softc_p;

	/*
	 * Set up communications parameters:
	 */
	if (bd_setup_port(q) != 0)
	{
		return OPENFAIL;
	}

	bd_softc_p->read_mode = VUID_FIRM_EVENT;
	bd_softc_p->in_state = SYNC;
	bdinit(WR(q));
	button_init(WR(q));
	open_keepcnt++;
	bd_debug(2, "bdopen: open_keepcnt incremented to %d\n",
		open_keepcnt);
	bd_debug(9, "bdopen: leaving.\n", 0);
	return (0);		/* OK */
}


static int
bdwput(				/* Write put procedure */
	queue_t *q,		/* pointer to write queue */
	mblk_t  *mp)		/* message pointer */
{

	bd_debug(9, "bdwput: entering.\n", 0);
	switch (mp->b_datap->db_type)
	{
	case M_IOCTL:
		bd_debug(9, "bdwput %X\n", *(mp->b_wptr));
		bdioctl(q, mp);
		break;
	default:
		bd_debug(9, "bdwput %X\n", *(mp->b_wptr));
		putnext(q, mp);	/* just pass the message through */
		break;
	}
	bd_debug(9, "bdwput: leaving.\n", 0);
	return (0);
}


static int
bdrput(					/* read put procedure */
	queue_t		*q,		/* pointer to read queue */
	mblk_t 		*mp)		/* message pointer */
{
	struct iocblk   *iocb_p;	/* ioctl control block ptr */

	bd_debug(9, "bdrput: entering.\n", 0);
	switch (mp->b_datap->db_type) 
	{

	case M_IOCACK:
	case M_IOCNAK:
		/*
		 * If we are doing an ioctl, check if this
		 * is the reply. If so, the open routine is 
		 * awaiting the reply. If it is not our reply,
		 * pass it upstream.
		 */
		iocb_p = (struct iocblk *)mp->b_rptr;
		if (bd_softc_p->ioctl_wait_id == iocb_p->ioc_id)
		{
			bd_debug(3,
			  "bdrput: caught ioctl reply, ioc_error: %d\n",
						iocb_p->ioc_error);
			bd_softc_p->ioctl_wait_id = 0;
			bd_softc_p->ioctl_error = iocb_p->ioc_error;
			wakeup((caddr_t)&bd_softc_p->ioctl_wait_id);
			freemsg(mp);
			break;
		}

		/*
		 * If we got here, this is not our ioctl reply.
		 */
		bd_debug(3,
			"bdrput: passing ioctl reply through.\n", 0);
		putnext(q, mp);
		break;
	
	case M_DATA:
		switch (bd_softc_p->read_mode) 
		{

		case VUID_NATIVE:	/* unfiltered */
			bd_debug(9, "VUID_NATIVE: %X\n", *(mp->b_rptr));
			putnext(q, mp);	/* just pass message through */
			break;

		case VUID_FIRM_EVENT:
		    {	/* read everything and output events */
			register mblk_t *bp;
			mblk_t	* nmp = NULL,
			    *nbp = NULL;
			register int	i,
			n_events;
			static Firm_event bd_event;

			/*
			 * Process all of our messages and accumulate
			 * deltas
			 */
			for (bp = mp; bp != NULL; bp = bp->b_cont)
			{
				while (bp->b_rptr < bp->b_wptr)
				{
					bd_debug(8,
						"VUID_FIRM_EVENT: %X\n",
						 *(bp->b_rptr));
					/*
					 * 'process' this  character
					 */
					bdinput(*bp->b_rptr, q);
					bp->b_rptr++;
				}
			}

			/*
			 * free up old message, we are done with it
			 */
			freemsg(mp);

			/*
			 * now we have read all of our data.
			 * Count events
			 */
			n_events = 0;
			for (i = 0; i < NDIALS; i++)
			{
				/* count how many dials have changed */
				if (bd_softc_p->delta[i])
				{
					n_events++;
				}
			}
			/*
			 * if we have any events, get a message
			 * block to put them in. if allocation
			 * fails, it doesn't matter since we
			 * still have the deltas (however, time
			 * info may be lost)
			 */
			if ((n_events != 0) &&
			    ((nmp = (mblk_t *) allocb(n_events
			    * sizeof (Firm_event), BPRI_MED)) != NULL))
			{
			    nbp = nmp;
			    for (i = 0; i < NDIALS; i++)
			    {
				    /*
				     * put the events into output
				     * buffer
				     */
				    if (bd_softc_p->delta[i])
				    {
					bd_event.id =
					vuid_id_addr(
					      vuid_first(DIAL_DEVID))
					      | vuid_id_offset(i);

					bd_event.pair_type =
							FE_PAIR_NONE;

					bd_event.pair = 0;

					bd_event.value =
					     DIAL_SCALE(bd_softc_p->delta[i]);

					/* clear out delta */
					bd_softc_p->delta[i] = 0;

					/* get time */
					uniqtime(&bd_event.time);

					/* Copy Event struct */
					/* to new data block */
					bcopy((char *) & bd_event,
						(char *) nbp->b_wptr,
						sizeof (Firm_event));

					nbp->b_wptr += 
						sizeof (Firm_event);

				    }	/* end: "if (bd_softc_p->delta[i])" */

				}	/* end: "for i < NDIALS" */

				/* Now we have a single message blk */
				putnext(q, nmp);      /* pass it on */

			}	/* end: "if we have any events" */
			break;

		    }		/* end: "case VUID_FIRM_EVENT" */

		default:	/* "switch (bd_softc_p->read_mode)" */
			bd_debug(2,
				"bdrput: read_mode == default?: %X\n",
						bd_softc_p->read_mode);
			break;

		}		/* end: "switch (bd_softc_p->read_mode)" */
		break;		/* part of "case M_DATA" */

	default:		/* "switch (mp->b_datap->db_type)" */
		bd_debug(2, "bdrput: passing thru default type: %X\n",
						mp->b_datap->db_type);
		putnext(q, mp);	/* pass them through */
		break;

	}			/*end:"switch (mp->b_datap->db_type)"*/

	bd_debug(9, "bdrput: leaving.\n", 0);
	return (0);
}


/* ARGSUSED */
static int
bdclose(
	queue_t	*q,		/* pointer to read queue */
	int	flag)		/* file open flags, 0 for read queue */
{
	bd_debug(2, "bdclose: entering: open_keepcnt is: %d\n",
							open_keepcnt);
	open_keepcnt = 0;
	bd_debug(2, "bdclose: reset open_keepcnt to %d.\n",
							open_keepcnt);
	bd_debug(9, "bdclose: leaving.\n", 0);
	return (0);
}

/*
 * bdinput() processes a single character from the dialbox.
 * It accumulates deltas in the local structure referneced 
 * by the bd_softc_p pointer. Instead of putting the events into an
 * intermediate queue, it simply keeps track of the deltas
 * since the last read. This may need to change if timing
 * information becomes important. It does keep the buffer 
 * requirements small though.
 */
static void
bdinput(
	register unsigned int	c,	/* The input character */
		 queue_t    *q)	/* pointer to read queue from */
				/* which the input character came */ 
{
	static int	map[] = { 25, 26, 27, 28, 29, 30, 31, 32,
				  17, 18, 19, 20, 21, 22, 23, 24,
				   9, 10, 11, 12, 13, 14, 15, 16,
				   1,  2,  3,  4,  5,  6,  7,  8};
	Firm_event	bd_e;

	bd_debug(9, "bdinput: entering.\n", 0);
	switch (bd_softc_p->in_state)
	{

	case SYNC:	/* awaiting lead byte */
		if ((c >= 0x80) && (c <= 0x87))
		{	/* 
			 * Input is from a button box
			 */
			bd_softc_p->in_state = MSB;
			bd_softc_p->in_dial = c & 7;
		}

		else if ((c >= 0xc0) && (c <= 0xdf))
		{
			bd_e.id =
				vuid_id_addr(vuid_first(BUTTON_DEVID))
				| map[c - 0xc0];
			bd_e.pair_type = FE_PAIR_NONE;
			bd_e.pair = 0;
			bd_e.value = 1;			/* down */
			uniqtime(&bd_e.time);		/* get time */
			/*
			 * send this event off to the queue
			 */
			send_event(&bd_e, q);
		}

		else if ((c >= 0xe0) && (c <= 0xff)) 
		{
			bd_e.id =
				vuid_id_addr(vuid_first(BUTTON_DEVID))
				| map[c - 0xe0];
			bd_e.pair_type = FE_PAIR_NONE;
			bd_e.pair = 0;
			bd_e.value = 0;			/* Up */
			uniqtime(&bd_e.time);		/* get time */
			/*
			 * send this event off to the queue
			 */
			send_event(&bd_e, q);
		}

		else 
		{
			/*
			 * Re-initialize, maybe box has been
			 * plugged back in 
			 */
			if (c != 0x20)
			{	/* Response from last init ? */
				bdinit(WR(q));
			}
		}
		break;

	case MSB:	/* Most significant byte, includes sign */
		/*
		 * There is a possibility that when twisting the dials
		 * really really fast that data bytes will be dropped.
		 * The data very seldom falls in the range 0x80 through
		 * 0x87 so we ignore the chance that we are throwing 
		 * away valid data. The consequences of not doing this
		 * is that button events are generated, if there is a
		 * drop out that is not taken care of this way...
		 */
		if ((c >= 0x80) && (c <= 0x87))
		{
			bd_softc_p->in_state = MSB;
			bd_softc_p->in_dial = c & 7;
		}
		else
		{
			bd_softc_p->in_delta = (unsigned int) c;
			bd_softc_p->in_state = LSB;
		}
		break;

	case LSB:
		if ((c >= 0x80) && (c <= 0x87))
		{
			bd_softc_p->in_state = MSB;
			bd_softc_p->in_dial = c & 7;
		}
		else
		{
			bd_softc_p->delta[bd_softc_p->in_dial] +=
			    (short) ((bd_softc_p->in_delta << 8) | (c));
			bd_softc_p->in_state = SYNC;
		}
		break;

	default:
		bd_softc_p->in_state = SYNC;
		break;

	}		/* end: "switch (bd_softc_p->in_state)" */

	bd_debug(9, "bdinput: leaving.\n", 0);
}


static void
bdinit(
	queue_t    	*q)	/* Write queue */
{
	mblk_t		* mb;	/* Message Block */
	static uchar_t	init_cmd[] = { 0x90, 0, 0x0A };

	bd_debug(9, "bdinit: entering.\n", 0);
	/*
	 * 0x20 is reset command for button box.
	 * Limits transmission to 30 per second for dials.
	 *
	 * Initialise the dialbox and button box.
	 */
	if ((mb = (mblk_t *) allocb(sizeof (init_cmd), BPRI_MED))
							!= NULL)
	{
		bcopy((char *)init_cmd, (char *)mb->b_wptr,
			sizeof (init_cmd));
		mb->b_wptr += sizeof (init_cmd);
		putnext(q, mb);		/* put it on the write queue */
	}

	bd_debug(9, "bdinit: leaving.\n", 0);
}


static void
button_init(
	queue_t    *q)	/* Write queue */
{
	mblk_t	* mb;	/* Message Block */
	/*
	 * 0x20 is reset command for button box.
	 * Initialise the button box.
	 */
	static char	init_cmd[] = { 0x20 };

	bd_debug(9, "button_init: entering.\n", 0);
	if ((mb = (mblk_t *) allocb(sizeof (init_cmd), BPRI_MED))
							!= NULL)
	{
		bcopy(init_cmd, (char *) mb->b_wptr, sizeof(init_cmd));
		mb->b_wptr += sizeof (init_cmd);
		putnext(q, mb);		/* put it on the write queue */

	}

	bd_debug(9, "button_init: leaving.\n", 0);
}

/*
 * ioctl routine, called from write put routine.
 */
static void
bdioctl(
	queue_t	*q,	/* pointer to write queue */
	mblk_t	*mp)	/* message pointer */
{
	struct iocblk		*iocp;
	static unsigned char	led_data[5];
	mblk_t			*mb;		/* Message Block */
	static int		in_data;
	int			err = 0;

	bd_debug(9, "bdioctl: entering.\n", 0);

	/*
	 * Dump struct msgb (mblk_t):
	 */
	bd_debug(5, "b_next:	0x%x\n", (int)mp->b_next);
	bd_debug(5, "b_prev:	0x%x\n", (int)mp->b_prev);
	bd_debug(5, "b_cont:	0x%x\n", (int)mp->b_cont);
	bd_debug(5, "b_rptr:	0x%x\n", (int)mp->b_rptr);
	bd_debug(5, "b_wptr:	0x%x\n", (int)mp->b_wptr);
	bd_debug(5, "b_datap:	0x%x\n", (int)mp->b_datap);

	/* Ioctl is in first block */
	iocp = (struct iocblk *) mp->b_rptr;

	/*
	 * Dump struct iocblk:
	 */
	bd_debug(5, "ioc_cmd:	0x%x\n", iocp->ioc_cmd);
	bd_debug(5, "ioc_count:	0x%x\n", iocp->ioc_count);
	bd_debug(5, "ioc_error:	0x%x\n", iocp->ioc_error);

	/*
	 * Dump the incomming ioctl data if possible:
	 */
	if (mp->b_cont != NULL)
	{
		bd_debug(5, "mp->b_cont->b_rptr: 0x%x\n",
					(int)mp->b_cont->b_rptr);
		if (mp->b_cont->b_rptr != NULL)
		{
			bd_debug(5,
				"*((int *)mp->b_cont->b_rptr): 0x%x\n",
				*((int *)mp->b_cont->b_rptr) );
		}
	}

	/*
	 * Depending on which VERSION of the include file you
	 * happen to have, there may be encoded ioctls, or
	 * the two byte type. Both look the same in the lower
	 * two bytes.
	 */
	bd_debug(5, "iocp->ioc_cmd: 0x%x\n", iocp->ioc_cmd);
	bd_debug(5, "(iocp->ioc_cmd & 0xffff): 0x%x\n",
				(iocp->ioc_cmd & 0xffff));
	switch (iocp->ioc_cmd & 0xffff)
	{
	case (VUIDGFORMAT & 0xffff):
		bd_debug(5, "case VUIDGFORMAT entering.\n", 0);
		{	/* Get Read mode */
			register mblk_t *datap;

			if ((datap = (mblk_t *)allocb(sizeof (int),
				BPRI_HI)) == NULL)
			{
				/* We could do something smarter here*/
				err = -1;
			}
			else
			{
				*(int *) datap->b_wptr =
						bd_softc_p->read_mode;
				datap->b_wptr += sizeof (int);
				mp->b_cont = datap;
				iocp->ioc_count = sizeof (int);
				bd_debug(2, "VUIDGFORMAT: %X\n",
						*(datap->b_wptr));
			}
		}
		break;

	case (VUIDSFORMAT & 0xffff):
		bd_debug(5, "case VUIDSFORMAT entering.\n", 0);
		{	/* Set Read Mode */
			if ((iocp->ioc_count != sizeof (int)) ||
					(mp->b_cont == NULL) ||
					(mp->b_cont->b_rptr == NULL))
			{
				err = -2;
			}
			else
			{
				bd_softc_p->read_mode =
					*(int *) mp->b_cont->b_rptr;
				bd_debug(2, "VUIDSFORMAT: %X\n",
					*(int *) mp->b_cont->b_rptr);
			}
		}
		break;

	case (BDIOBUTLITE & 0xffff):
		bd_debug(5, "case BDIOBUTLITE entering.\n", 0);
		{	/* Turn the specified leds of/off */
			if (iocp->ioc_count != sizeof (int))
			{
				bd_debug(2, "iocp->ioc_count: is %d ",
					iocp->ioc_count);
				bd_debug(2, "should be %d\n",
					sizeof (int));
				err = -3;
			}
			else
			{
				in_data = (*(int *)mp->b_cont->b_rptr);

				/*
				 * Create the buffer.
				 */
				led_data[0] = 0x75;
				led_data[4] = ((in_data >> 24) & 0xff);
				led_data[3] = ((in_data >> 16) & 0xff);
				led_data[2] = ((in_data >> 8) & 0xff);
				led_data[1] = ((in_data) & 0xff);

				iocp->ioc_count = 0;

				/* 
				 * Copy this to a message block.
				 */
				if ((mb = (mblk_t *)
					allocb(sizeof(led_data),
					BPRI_MED)) != NULL)
				{
					bcopy((char *)led_data,
						(char *) mb->b_wptr,
						sizeof (led_data));
					mb->b_wptr += sizeof(led_data);
					/*
					 * put it on the write queue.
					 */
					putnext(q, mb);
				}
			}
			break;

		}	/* end: "case BDIOBUTLITE" */

	default:
		bd_debug(4, "bdioctl: passing on default: cmd: 0x%x\n",
			(iocp->ioc_cmd & 0xffff));
		putnext(q, mp);		/* pass it down the line */
		return;

	}	/* end: "switch (iocp->ioc_cmd & 0xffff)" */

	if (err)
	{
		mp->b_datap->db_type = M_IOCNAK;
	}
	else
	{
		mp->b_datap->db_type = M_IOCACK;
	}
	qreply(q, mp);

	bd_debug(9, "bdioctl: leaving.\n", 0);
}

static void
send_event(
	struct firm_event	*bd_ev,
	queue_t			*q)	/* pointer to dest. queue */
{
	mblk_t	*nmp = NULL;

	bd_debug(9, "send_event: entering.\n", 0);

	if ((nmp = (mblk_t *) allocb(sizeof (Firm_event), BPRI_MED))
							!= NULL)
	{
		/*
		 * Copy Event struct to new data block.
		 */
		bcopy((char *) bd_ev, (char *) nmp->b_wptr,
					sizeof (struct firm_event));
		nmp->b_wptr += sizeof (struct firm_event);

		/*
		 * Now we have a single message block. Pass it on.
		 */
		putnext(q, nmp);
	} 
	else
	{
		bd_debug(1, "bd: allocation failed.\n", 0);
	}

	bd_debug(9, "send_event: leaving.\n", 0);
}
