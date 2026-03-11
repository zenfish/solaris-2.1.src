/*
 * Copyright (C) 1987-1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)kbd.c	1.78	92/07/14 SMI"	/* SunOS-4.0 1.60	*/
/*	From:	SunOS4.0	sundev/kbd.c	*/

/*
 * Keyboard input streams module - handles conversion of up/down codes to
 * ASCII or event format.
 */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/termios.h>
#include <sys/termio.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/systm.h>
#include <sys/kmem.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/errno.h>
#include <sys/reboot.h>
#include <sys/consdev.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#include <sys/kbdreg.h>
#include <sys/vuid_event.h>
#include <sys/debug/debug.h>
#include <sys/eeprom.h>

#ifndef BUILD_STATIC    
    
/*   
 * This is the loadable module wrapper.    
 */    
#include <sys/modctl.h>

extern struct streamtab kbd_info;

static struct fmodsw fsw = {
	"kb",
	&kbd_info, 
	D_NEW
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_strmodops;

static struct modlstrmod modlstrmod = {
	&mod_strmodops, "streams module for keyboard", &fsw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlstrmod, NULL
};

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

_init()
{   
        return (mod_install(&modlinkage));    
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

/*
 * For now these are shared.
 */
extern int nkeytables;
extern struct keyboard	*keytables[];
extern char keystringtab[16][KTAB_STRLEN];
extern struct compose_sequence_t kb_compose_table[];
extern struct fltaccent_sequence_t kb_fltaccent_table[];
extern u_char kb_numlock_table[];
extern void uniqtime();

/*
 * Keyboard instance data.
 */
#define	NKBDS		4
int	kbd_downs_size = 15;	/* This value corresponds approximately to
				   max 10 fingers */
typedef	struct	key_event {
	u_char	key_station;	/* Physical key station associated with event */
	Firm_event event;	/* Event that sent out on down */
} Key_event;
struct	kbddata {
	queue_t	*kbdd_readq;
	queue_t *kbdd_writeq;
	mblk_t	*kbdd_iocpending;	/* "ioctl" awaiting buffer */
	mblk_t	*kbdd_replypending;	/* "ioctl" reply awaiting result */
	int	kbdd_flags;		/* random flags */
	int	kbdd_idleid;		/* timeout id for kbdidletimeout() */
	int	kbdd_rptid;		/* timeout id for kbdrpt() */
	int	kbdd_layoutid;		/* timeout id for kbdlayout() */
	int	kbdd_iocid;		/* ID of "ioctl" being waited for */
	int	kbdd_iocerror;		/* error return from "ioctl" */
	struct	keyboardstate kbdd_state;
					/* State of keyboard & keyboard
					   specific settings, e.g., tables */
	int	kbdd_translate;		/* Translate keycodes? */
	int	kbdd_translatable;	/* Keyboard is translatable? */
	int	kbdd_compat;		/* Generating pre-4.1 events? */
	short	kbdd_ascii_addr;	/* Vuid_id_addr for ascii events */
	short	kbdd_top_addr;		/* Vuid_id_addr for top events */
	short	kbdd_vkey_addr;		/* Vuid_id_addr for vkey events */
	struct	key_event *kbdd_downs;	/* Table of key stations currently down
					   that have firm events that need
					   to be matched with up transitions
					   when kbdd_translate is TR_*EVENT */
	int	kbdd_downs_entries;	/* # of possible entries in kbdd_downs*/
	u_int	kbdd_downs_bytes;	/* # of bytes allocated for kbdd_downs*/
	u_char	compose_key;		/* first ASCII compose key (translated) */
	u_short	fltaccent_entry;	/* floating accent keymap entry */
	char	led_state;		/* current state of LEDs */
};

#define	KBD_OPEN	0x00000001	/* keyboard is open for business */
#define	KBD_IOCWAIT	0x00000002	/* "open" waiting for "ioctl" to finish */

struct	kbddata kbddata[NKBDS];

/*
 * Constants setup during the first open of a kbd (so that they can be patched
 * for debugging purposes).
 */
int	kbd_repeatrate;
int	kbd_repeatdelay;

int	kbd_overflow_cnt;	/* Number of times kbd overflowed input q */
int	kbd_overflow_msg = 1;	/* Whether to print message on q overflow */

#ifdef	KBD_DEBUG
int	kbd_debug = 0;
int	kbd_ra_debug = 0;
int	kbd_raw_debug = 0;
int	kbd_rpt_debug = 0;
int	kbd_input_debug = 0;
#endif	KBD_DEBUG

static int	kbdopen(queue_t *, dev_t *, int, int, cred_t *);
static int	kbdclose(queue_t *, int, cred_t *);
static int	kbdwput(queue_t *, mblk_t *);
static int	kbdrput(queue_t *, mblk_t *);

static struct module_info kbdmiinfo = {
	0,
	"kb",
	0,
	INFPSZ,
	2048,
	128
};

static struct qinit kbdrinit = {
	kbdrput,
	NULL,
	kbdopen,
	kbdclose,
	NULL,
	&kbdmiinfo
};

static struct module_info kbdmoinfo = {
	0,
	"kb",
	0,
	INFPSZ,
	2048,
	128
};

static struct qinit kbdwinit = {
	kbdwput,
	NULL,
	kbdopen,
	kbdclose,
	NULL,
	&kbdmoinfo
};

struct streamtab kbd_info = {
	&kbdrinit,
	&kbdwinit,
	NULL,
	NULL,
};

static void	kbdreioctl(long);
static void	kbdioctl(queue_t *, mblk_t *);
static void	kbdflush(struct kbddata *);
static void	kbduse(struct kbddata *, u_char);
static void	kbdsetled(struct kbddata *);
static void	kbdcmd(queue_t *, char);
static void	kbdreset(struct kbddata *);
static int	kbdsetkey(struct kbddata *, struct kiockey *);
static int	kbdgetkey(struct kbddata *, struct kiockey *);
static int	kbdskey(struct kbddata *, struct kiockeymap *);
static int	kbdgkey(struct kbddata *, struct kiockeymap *);
static void	kbdidletimeout(struct kbddata *);
static void	kbdlayouttimeout(struct kbddata *);
static void	kbdinput(struct kbddata *, u_char);
static void	kbdid(struct kbddata *, int);
static struct	keymap *settable(struct kbddata *, u_int);
static void	kbdrpt(struct kbddata *);
static void	kbdcancelrpt(struct kbddata *);
static void	kbdtranslate(struct kbddata *, u_char, queue_t *);
static void	kbd_send_esc_event(char, struct kbddata *);
char		*strsetwithdecimal(char *, u_int, u_int);
static void	kbdkeypressed(struct kbddata *, u_char, Firm_event *, u_short);
static void	kbdqueuepress(struct kbddata *, u_char, Firm_event *);
static void	kbdkeyreleased(struct kbddata *, u_char);
static void	kbdreleaseall(struct kbddata *);
static void	kbdputcode(u_int, queue_t *);
static void	kbdqueueevent(struct kbddata *, Firm_event *);

/*
 * Open a keyboard.
 * Ttyopen sets line characteristics
 */
/* ARGSUSED */
static int
kbdopen(queue_t *q, dev_t *devp, int oflag, int sflag, cred_t *crp)
{
	register int i, error;
	register struct	kbddata *kbdd;
	mblk_t *mp;
	mblk_t *datap;
	dev_t	dev;
	register struct iocblk *iocb;
	register struct termios *cb;

	/*
	 * Only allow open requests to succeed for super-users.  This
	 * necessary to prevent users from pushing the "kb" module again
	 * on the stream associated with /dev/kbd.
	 */
	if (!suser(CRED()))
		return (OPENFAIL);
		
	/* Set these up only once so that they could be changed from adb */
	if (!kbd_repeatrate) {
		kbd_repeatrate = (HZ+29)/30;
		kbd_repeatdelay = HZ/2;
	}

	if (q->q_ptr != NULL)
		return (0);		/* already attached */

	dev = getminor(*devp);
	switch (sflag) {

	case MODOPEN:
		dev = (struct kbddata *)q->q_ptr - kbddata;
		break;

	case CLONEOPEN:
		return (EINVAL);	/* No Bozos! */
	}

	/*
	 * Get next free kbddata.
	 */
	for (i = 0; i < NKBDS; ++i) {
		if (kbddata[i].kbdd_readq == 0) {
			kbdd = &kbddata[i];
			goto found;
		}
	}
	ttolwp(curthread)->lwp_error = EBUSY;
	return (EBUSY);

found:
	/*
	 * Set up queue pointers, so that the "put" procedure will accept
	 * the reply to the "ioctl" message we send down.
	 */
	q->q_ptr = (caddr_t)kbdd;
	WR(q)->q_ptr = (caddr_t)kbdd;


	/*
	 * Setup tty modes.
	 */
	if ((mp = allocb((int)sizeof (struct iocblk), BPRI_HI)) == NULL) {
		if ((error = strwaitbuf((int)sizeof (struct iocblk), BPRI_HI)) != 0)
			return (error);
	}
	if ((datap = allocb((int)sizeof (struct termios), BPRI_HI)) == NULL) {
		if ((error = strwaitbuf((int)sizeof (struct termios), BPRI_HI))  != 0){
			freemsg(mp);
			return(error);
		}
	}

	iocb = (struct iocblk *)mp->b_wptr;
	iocb->ioc_cr = crp;
	iocb->ioc_cmd = TCSETSF;
	iocb->ioc_uid = 0;
	iocb->ioc_gid = 0;
	iocb->ioc_id = getiocseqno();
	iocb->ioc_count = sizeof (struct iocblk);
	iocb->ioc_error = 0;
	iocb->ioc_rval = 0;
	mp->b_wptr += (sizeof *iocb)/(sizeof *datap->b_wptr);
	mp->b_datap->db_type = M_IOCTL;
	cb = (struct termios *)datap->b_wptr;
	cb->c_iflag = 0;
	cb->c_oflag = 0;
	cb->c_cflag = CREAD|CS8|B1200;
	cb->c_lflag = 0;
	bzero((caddr_t)cb->c_cc, NCCS);
	datap->b_wptr += (sizeof *cb)/(sizeof *datap->b_wptr);
	mp->b_cont = datap;
	kbdd->kbdd_flags |= KBD_IOCWAIT;	/* indicate that we're waiting for */
	kbdd->kbdd_iocid = iocb->ioc_id;	/* this response */
	putnext(WR(q), mp);

	/*
	 * Now wait for it.  Let our read queue put routine wake us up
	 * when it arrives.
	 */
	while (kbdd->kbdd_flags & KBD_IOCWAIT) {
		if (sleep((caddr_t)&kbdd->kbdd_iocerror, STOPRI|PCATCH)) {			ttolwp(curthread)->lwp_error = EINTR;
			goto error;
		}
	}
	if (ttolwp(curthread)->lwp_error = kbdd->kbdd_iocerror)
		goto error;

	/*
	 * Set up private data.
	 */
	kbdd->kbdd_readq = q;
	kbdd->kbdd_writeq = WR(q);
	kbdd->kbdd_iocpending = NULL;
	kbdd->kbdd_translatable = TR_CAN;
	kbdd->kbdd_translate = TR_ASCII;
	kbdd->kbdd_compat = 1;
	kbdd->kbdd_ascii_addr = ASCII_FIRST;
	kbdd->kbdd_top_addr = TOP_FIRST;
	kbdd->kbdd_vkey_addr = VKEY_FIRST;
	/* Allocate dynamic memory for downs table */
	kbdd->kbdd_downs_entries = kbd_downs_size;
	kbdd->kbdd_downs_bytes = kbd_downs_size * sizeof (Key_event);
	kbdd->kbdd_downs = (Key_event *) kmem_alloc(kbdd->kbdd_downs_bytes,
	    KM_SLEEP);
	if (kbdd->kbdd_downs == NULL) {
		printf("kbd: Couldn't allocate dynamic memory for downs table\n");
		ttolwp(curthread)->lwp_error = ENOMEM;
		goto error;
	}
	kbdd->kbdd_flags = KBD_OPEN;
	kbdd->led_state = 0;

	/*
	 * Reset kbd.
	 */
	kbdreset(kbdd);

	module_keepcnt++;	/* not unloadable */
	return (0);

error:
	bzero((caddr_t)kbdd, sizeof (struct kbddata));
	return (ttolwp(curthread)->lwp_error);
}

/*
 * Close a keyboard.
 */
static int
kbdclose(register queue_t *q, int flag, cred_t *crp)
{
	register struct kbddata *kbdd = (struct kbddata *)q->q_ptr;
	register mblk_t *mp;
	int s;

	/*
	 * Since we're about to destroy our private data, turn off
	 * our open flag first, so we don't accept any more input
	 * and try to use that data.
	 */
	kbdd->kbdd_flags = 0;

	s = splstr();
	if ((mp = kbdd->kbdd_replypending) != NULL) {
		/*
		 * There was a KIOCLAYOUT pending; presumably, it timed out.
		 * Throw the reply away.
		 */
		kbdd->kbdd_replypending = NULL;
		freemsg(mp);
	}
	(void) splx(s);

	/* clear all timeouts */
	(void) untimeout(kbdd->kbdd_idleid);
	(void) untimeout(kbdd->kbdd_rptid);
	(void) untimeout(kbdd->kbdd_layoutid);
	/*
	 * Zero kbddata structure.
	 */
	kmem_free((void *)kbdd->kbdd_downs, kbdd->kbdd_downs_bytes);
	bzero((caddr_t)kbdd, sizeof (*kbdd));
	module_keepcnt--;	/* might be unloadable */
	return (0);
}

/*
 * Line discipline output queue put procedure: handles M_IOCTL
 * messages.
 * This routine should be type void, the return value is never
 * checked, but AT&T owns the qinit struct.
 * Consequently, we always return 0.
 */
static int
kbdwput(register queue_t *q, register mblk_t *mp)
{

	/*
	 * Process M_FLUSH, and some M_IOCTL, messages here; pass
	 * everything else down.
	 */
	switch (mp->b_datap->db_type) {

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW)
			flushq(q, FLUSHDATA);
		if (*mp->b_rptr & FLUSHR)
			flushq(RD(q), FLUSHDATA);

	default:
		putnext(q, mp);	/* pass it down the line */
		return;

	case M_IOCTL:
		kbdioctl(q, mp);
		break;
	}
	return (0);
}

static void
kbdreioctl(long dev)
{
	struct kbddata *kbdd = &kbddata[dev];
	register queue_t *q;
	register mblk_t *mp;

	if ((q = kbdd->kbdd_writeq) == 0)
		return;
	if ((mp = kbdd->kbdd_iocpending) != NULL) {
		kbdd->kbdd_iocpending = NULL;	/* not pending any more */
		kbdioctl(q, mp);
	}
}

static void
kbdioctl(register queue_t *q, register mblk_t *mp)
{
	register struct kbddata *kbdd = (struct kbddata *)q->q_ptr;
	register struct iocblk *iocp;
	caddr_t  data;
	register short	new_translate;
	register Vuid_addr_probe *addr_probe;
	register short	*addr_ptr;
	u_int	ioctlrespsize;
	int	pri;
	int	err = 0;

	iocp = (struct iocblk *)mp->b_rptr;
	if (mp->b_cont != NULL)
		data = (caddr_t)mp->b_cont->b_rptr;

	pri = spl5();
	switch (iocp->ioc_cmd) {

	case VUIDSFORMAT:
		new_translate = (*(int *)data == VUID_NATIVE)?
		    TR_ASCII: TR_EVENT;
		if (new_translate == kbdd->kbdd_translate)
			break;
		kbdd->kbdd_translate = new_translate;
		goto output_format_change;

	case KIOCTRANS:
		new_translate = *(int *)data;
		if (new_translate == kbdd->kbdd_translate)
			break;
		kbdd->kbdd_translate = new_translate;
		goto output_format_change;

	case KIOCCMD:
		kbdcmd(q, (char)(*(int *)data));
		break;

	case KIOCSLED:
		kbdd->led_state = *(u_char *)data;
		kbdsetled(kbdd);
		break;

	case KIOCGLED: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (u_char), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(u_char *)datap->b_wptr = kbdd->led_state;
		datap->b_wptr += sizeof (u_char);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (u_char);
		break;
	}

	case VUIDGFORMAT: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr =
		    (kbdd->kbdd_translate == TR_EVENT ||
		     kbdd->kbdd_translate == TR_UNTRANS_EVENT) ?
			VUID_FIRM_EVENT: VUID_NATIVE;
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCGTRANS: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr = kbdd->kbdd_translate;
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case VUIDSADDR:
		addr_probe = (Vuid_addr_probe *)data;
		switch (addr_probe->base) {

		case ASCII_FIRST:
			addr_ptr = &kbdd->kbdd_ascii_addr;
			break;

		case TOP_FIRST:
			addr_ptr = &kbdd->kbdd_top_addr;
			break;

		case VKEY_FIRST:
			addr_ptr = &kbdd->kbdd_vkey_addr;
			break;

		default:
			err = ENODEV;
		}
		if ((err == 0) && (*addr_ptr != addr_probe->data.next)) {
			*addr_ptr = addr_probe->data.next;
			goto output_format_change;
		}
		break;

	case VUIDGADDR:
		addr_probe = (Vuid_addr_probe *)data;
		switch (addr_probe->base) {

		case ASCII_FIRST:
			addr_probe->data.current = kbdd->kbdd_ascii_addr;
			break;

		case TOP_FIRST:
			addr_probe->data.current = kbdd->kbdd_top_addr;
			break;

		case VKEY_FIRST:
			addr_probe->data.current = kbdd->kbdd_vkey_addr;
			break;

		default:
			err = ENODEV;
		}
		break;

	case KIOCTRANSABLE:
		if (kbdd->kbdd_translatable != *(int *)data) {
			kbdd->kbdd_translatable = *(int *)data;
			goto output_format_change;
		}
		break;

	case KIOCGTRANSABLE: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr = kbdd->kbdd_translatable;
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCSCOMPAT:
		kbdd->kbdd_compat = *(int *)data;
		break;

	case KIOCGCOMPAT: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr = kbdd->kbdd_compat;
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCSETKEY:
		err = kbdsetkey(kbdd, (struct kiockey *)data);
		/*
		 * Since this only affects any subsequent key presses,
		 * don't goto output_format_change.  One might want to
		 * toggle the keytable entries dynamically.
		 */
		break;

	case KIOCGETKEY:
		err = kbdgetkey(kbdd, (struct kiockey *)data);
		break;

	case KIOCSKEY:
		err = kbdskey(kbdd, (struct kiockeymap *)data);
		/*
		 * Since this only affects any subsequent key presses,
		 * don't goto output_format_change.  One might want to
		 * toggle the keytable entries dynamically.
		 */
		break;

	case KIOCGKEY:
		err = kbdgkey(kbdd, (struct kiockeymap *)data);
		break;

	case KIOCSDIRECT:
		goto output_format_change;

	case KIOCGDIRECT: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr = 1;	/* always direct */
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCTYPE: {
		register mblk_t *datap;

		if ((datap = allocb((int)sizeof (int), BPRI_HI)) == NULL) {
			ioctlrespsize = sizeof (int);
			goto allocfailure;
		}
		*(int *)datap->b_wptr = (kbdd->kbdd_state.k_idstate == KID_OK)?
		    kbdd->kbdd_state.k_id: -1;
		datap->b_wptr += sizeof (int);
		mp->b_cont = datap;
		iocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCLAYOUT: {
		register mblk_t *datap;

		if ((datap = kbdd->kbdd_replypending) != NULL) {
			/*
			 * There was an earlier KIOCLAYOUT pending; presumably,
			 * it timed out.  Throw the reply away.
			 */
			kbdd->kbdd_replypending = NULL;
			freemsg(datap);
		}

		if (kbdd->kbdd_state.k_id == KB_SUN4) {
			if ((datap = allocb((int)sizeof (int),
			    BPRI_HI)) == NULL) {
				ioctlrespsize = sizeof (int);
				goto allocfailure;
			}
			iocp->ioc_rval = 0;
			iocp->ioc_error = 0;	/* brain rot */
			iocp->ioc_count = sizeof (int);
			mp->b_cont = datap;
			mp->b_datap->db_type = M_IOCACK;
			kbdd->kbdd_replypending = mp;
			kbdcmd(q, (char)KBD_CMD_GETLAYOUT);
			kbdd->kbdd_layoutid = timeout(kbdlayouttimeout,
			    (caddr_t)kbdd, HZ/5);
			(void) splx(pri);
			return;		/* wait for reply from keyboard */
		} else {
			/*
			 * Not a Type 4 keyboard; return an immediate error.
			 */
			err = EINVAL;
			break;
		}
	}

	default:
		(void) splx(pri);
		putnext(q, mp);	/* pass it down the line */
		return;
	}
	goto done;

output_format_change:
	kbdflush(kbdd);
	if (iocp->ioc_cmd != KIOCTRANS)
		kbdreset(kbdd);

done:
	(void) splx(pri);
	if (err != 0) {
		iocp->ioc_rval = 0;
		iocp->ioc_error = err;
		mp->b_datap->db_type = M_IOCNAK;
	} else {
		iocp->ioc_rval = 0;
		iocp->ioc_error = 0;	/* brain rot */
		mp->b_datap->db_type = M_IOCACK;
	}
	qreply(q, mp);
	return;

allocfailure:
	/*
	 * We needed to allocate something to handle this "ioctl", but
	 * couldn't; save this "ioctl" and arrange to get called back when
	 * it's more likely that we can get what we need.
	 * If there's already one being saved, throw it out, since it
	 * must have timed out.
	 */
	pri = splstr();
	if (kbdd->kbdd_iocpending != NULL)
		freemsg(kbdd->kbdd_iocpending);
	kbdd->kbdd_iocpending = mp;
	(void) splx(pri);
	(void) bufcall((int)ioctlrespsize, BPRI_HI, kbdreioctl,
	    (long)(kbdd - kbddata));
	return;
}

static void
kbdflush(register struct kbddata *kbdd)
{
	register queue_t *q;

	/* Flush pending data already sent upstream */
	if ((q = kbdd->kbdd_readq) != NULL && q->q_next != NULL)
		(void) putnextctl1(q, M_FLUSH, FLUSHR);
	/* Flush pending ups */
	bzero((caddr_t)(kbdd->kbdd_downs), kbdd->kbdd_downs_bytes);
	kbdcancelrpt(kbdd);
}

/*
 * Pass keycode upstream, either translated or untranslated.
 */
static void
kbduse(register struct kbddata *kbdd, u_char keycode)
{
	register queue_t *readq;

#ifdef	KBD_DEBUG
	if (kbd_input_debug) printf("KBD USE key=%d\n", keycode);
#endif

	if ((readq = kbdd->kbdd_readq) == NULL)
		return;
	if (!kbdd->kbdd_translatable
	    || kbdd->kbdd_translate == TR_NONE)
		kbdputcode(keycode, readq);
	else
		kbdtranslate(kbdd, keycode, readq);
}

/*
 * kbdclick is used to remember the current click value of the
 * Sun-3 keyboard.  This brain damaged keyboard will reset the
 * clicking to the "default" value after a reset command and
 * there is no way to read out the current click value.  We
 * cannot send a click command immediately after the reset
 * command or the keyboard gets screwed up.  So we wait until
 * we get the ID byte before we send back the click command.
 * Unfortunately, this means that there is a small window
 * where the keyboard can click when it really shouldn't be.
 * A value of -1 means that kbdclick has not been initialized yet.
 */
int kbdclick = -1;

/*
 * Send command byte to keyboard, if you can.
 */
static void
kbdcmd(register queue_t *q, char cmd)
{
	register mblk_t *bp;

	if (canput(q)) {
		if ((bp = allocb(1, BPRI_MED)) == NULL)
			printf("kbdcmd: can't allocate block for command\n");
		else {
			*bp->b_wptr++ = cmd;
			putnext(q, bp);
			if (cmd == KBD_CMD_NOCLICK)
				kbdclick = 0;
			else if (cmd == KBD_CMD_CLICK)
				kbdclick = 1;
		}
	}
}

/*
 * Update the keyboard LEDs to match the current keyboard state.
 * Do this only on Type 4 keyboards; other keyboards don't support the
 * KBD_CMD_SETLED command (nor, for that matter, the appropriate LEDs).
 */
static void
kbdsetled(register struct kbddata *kbdd)
{

	if (kbdd->kbdd_state.k_id == KB_SUN4) {
		kbdcmd(kbdd->kbdd_writeq, KBD_CMD_SETLED);
		kbdcmd(kbdd->kbdd_writeq, kbdd->led_state);
	}
}

/*
 * Reset the keyboard
 */
static void
kbdreset(register struct kbddata *kbdd)
{
	register struct keyboardstate *k;

	k = &kbdd->kbdd_state;
	if (kbdd->kbdd_translatable) {
		k->k_idstate = KID_NONE;
		k->k_state = NORMAL;
		kbdcmd(kbdd->kbdd_writeq, KBD_CMD_RESET);
	} else {
		bzero((caddr_t)k, sizeof (struct keyboardstate));
		k->k_id = KB_ASCII;
		k->k_idstate = KID_OK;
	}
}

/*
 * Old special codes.
 */
#define	OLD_SHIFTKEYS	0x80
#define	OLD_BUCKYBITS	0x90
#define	OLD_FUNNY	0xA0
#define OLD_FA_UMLAUT	0xA9
#define OLD_FA_CFLEX	0xAA
#define OLD_FA_TILDE	0xAB
#define OLD_FA_CEDILLA	0xAC
#define OLD_FA_ACUTE	0xAD
#define OLD_FA_GRAVE	0xAE
#define OLD_ISOCHAR	0xAF
#define	OLD_STRING	0xB0
#define	OLD_LEFTFUNC	0xC0
#define	OLD_RIGHTFUNC	0xD0
#define	OLD_TOPFUNC	0xE0
#define	OLD_BOTTOMFUNC	0xF0

/*
 * Map old special codes to new ones.
 * Indexed by ((old special code) >> 4) & 0x07; add (old special code) & 0x0F.
 */
u_short	special_old_to_new[] = {
	SHIFTKEYS,
	BUCKYBITS,
	FUNNY,
	STRING,
	LEFTFUNC,
	RIGHTFUNC,
	TOPFUNC,
	BOTTOMFUNC,
};

/*
 * Set individual keystation translation from old-style entry.
 * TODO: Have each keyboard own own translation tables.
 */
static int
kbdsetkey(register struct kbddata *kbdd, struct kiockey *key)
{
	int	strtabindex, i;
	struct	keymap *km;
	register int tablemask;
	register u_short entry;

	if (key->kio_station > 127)
		return (EINVAL);
	if (kbdd->kbdd_state.k_curkeyboard == NULL)
		return (EINVAL);
	tablemask = key->kio_tablemask;
	if (tablemask == KIOCABORT1) {
		kbdd->kbdd_state.k_curkeyboard->k_abort1 = key->kio_station;
		return (0);
	}
	if (tablemask == KIOCABORT2) {
		kbdd->kbdd_state.k_curkeyboard->k_abort2 = key->kio_station;
		return (0);
	}
	if ((tablemask & ALTGRAPHMASK)
	    || (km = settable(kbdd, (u_int)tablemask)) == NULL)
		return (EINVAL);
	if (key->kio_entry >= (u_char) OLD_STRING &&
	    key->kio_entry <= (u_char) (OLD_STRING + 15)) {
		strtabindex = key->kio_entry - OLD_STRING;
		for (i = 0;i < KTAB_STRLEN;i++)
			keystringtab[strtabindex][i] = key->kio_string[i];
		keystringtab[strtabindex][KTAB_STRLEN-1] = '\0';
	}
	entry = key->kio_entry;
	/*
	 * There's nothing we need do with OLD_ISOCHAR.
	 */
	if (entry != OLD_ISOCHAR) {
		if (entry & 0x80) {
			if (entry >= OLD_FA_UMLAUT && entry <= OLD_FA_GRAVE)
				entry = FA_CLASS + (entry & 0x0F) - 9;
			else
				entry =
				    special_old_to_new[entry >> 4 & 0x07]
				      + (entry & 0x0F);
		}
	}
	km->keymap[key->kio_station] = entry;
	return (0);
}

/*
 * Map new special codes to old ones.
 * Indexed by (new special code) >> 8; add (new special code) & 0xFF.
 */
u_char	special_new_to_old[] = {
	0,			/* normal */
	OLD_SHIFTKEYS,		/* SHIFTKEYS */
	OLD_BUCKYBITS,		/* BUCKYBITS */
	OLD_FUNNY,		/* FUNNY */
	OLD_FA_UMLAUT,		/* FA_CLASS */
	OLD_STRING,		/* STRING */
	OLD_LEFTFUNC,		/* FUNCKEYS */
};

/*
 * Get individual keystation translation as old-style entry.
 */
static int
kbdgetkey(register struct kbddata *kbdd, struct	kiockey *key)
{
	int	strtabindex, i;
	struct	keymap *km;
	register u_short entry;

	if (key->kio_station > 127)
		return (EINVAL);
	if (kbdd->kbdd_state.k_curkeyboard == NULL)
		return (EINVAL);
	if (key->kio_tablemask == KIOCABORT1) {
		key->kio_station = kbdd->kbdd_state.k_curkeyboard->k_abort1;
		return (0);
	}
	if (key->kio_tablemask == KIOCABORT2) {
		key->kio_station = kbdd->kbdd_state.k_curkeyboard->k_abort2;
		return (0);
	}
	if ((km = settable(kbdd, (u_int)key->kio_tablemask)) == NULL)
		return (EINVAL);
	entry = km->keymap[key->kio_station];
	if (entry & 0xFF00)
		key->kio_entry = 
		    special_new_to_old[(u_short)(entry & 0xFF00) >> 8]
		      + (entry & 0x00FF);
	else {
		if (entry & 0x80)
			key->kio_entry = OLD_ISOCHAR;	/* you lose */
		else
			key->kio_entry = entry;
	}
	if (entry >= STRING && entry <= (u_char)(STRING + 15)) {
		strtabindex = entry - STRING;
		for (i = 0; i < KTAB_STRLEN; i++)
			key->kio_string[i] = keystringtab[strtabindex][i];
	}
	return (0);
}

/*
 * Set individual keystation translation from new-style entry.
 * TODO: Have each keyboard own own translation tables.
 */
static int
kbdskey(register struct kbddata *kbdd, struct kiockeymap *key)
{
	int	strtabindex, i;
	struct	keymap *km;

	if (key->kio_station > 127)
		return (EINVAL);
	if (kbdd->kbdd_state.k_curkeyboard == NULL)
		return (EINVAL);
	if (key->kio_tablemask == KIOCABORT1) {
		kbdd->kbdd_state.k_curkeyboard->k_abort1 = key->kio_station;
		return (0);
	}
	if (key->kio_tablemask == KIOCABORT2) {
		kbdd->kbdd_state.k_curkeyboard->k_abort2 = key->kio_station;
		return (0);
	}
	if ((km = settable(kbdd, (u_int)key->kio_tablemask)) == NULL)
		return (EINVAL);
	if (key->kio_entry >= STRING &&
	    key->kio_entry <= (u_char)(STRING + 15)) {
		strtabindex = key->kio_entry-STRING;
		for (i = 0;i < KTAB_STRLEN;i++)
			keystringtab[strtabindex][i] = key->kio_string[i];
		keystringtab[strtabindex][KTAB_STRLEN-1] = '\0';
	}
	km->keymap[key->kio_station] = key->kio_entry;
	return (0);
}

/*
 * Get individual keystation translation as new-style entry.
 */
static int
kbdgkey(register struct kbddata *kbdd, struct	kiockeymap *key)
{
	int	strtabindex, i;
	struct	keymap *km;

	if (key->kio_station > 127)
		return (EINVAL);
	if (kbdd->kbdd_state.k_curkeyboard == NULL)
		return (EINVAL);
	if (key->kio_tablemask == KIOCABORT1) {
		key->kio_station = kbdd->kbdd_state.k_curkeyboard->k_abort1;
		return (0);
	}
	if (key->kio_tablemask == KIOCABORT2) {
		key->kio_station = kbdd->kbdd_state.k_curkeyboard->k_abort2;
		return (0);
	}
	if ((km = settable(kbdd, (u_int)key->kio_tablemask)) == NULL)
		return (EINVAL);
	key->kio_entry = km->keymap[key->kio_station];
	if (key->kio_entry >= STRING &&
	    key->kio_entry <= (u_char)(STRING + 15)) {
		strtabindex = key->kio_entry-STRING;
		for (i = 0; i < KTAB_STRLEN; i++)
			key->kio_string[i] = keystringtab[strtabindex][i];
	}
	return (0);
}

static void
kbdidletimeout(register struct kbddata *kbdd)
{
	register struct keyboardstate *k;

	(void) untimeout(kbdd->kbdd_idleid);

	/*
	 * Double check that was waiting for idle timeout.
	 */
	k = &kbdd->kbdd_state;
	if (k->k_idstate == KID_IDLE)
		kbdinput(kbdd, IDLEKEY);
}

static void
kbdlayouttimeout(register struct kbddata *kbdd)
{
	register mblk_t *mp;
	int s;

	(void) untimeout(kbdd->kbdd_layoutid);

	s = splstr();
	/*
	 * Timed out waiting for reply to "get keyboard layout" command.
	 * Return an ETIME error.
	 */
	if ((mp = kbdd->kbdd_replypending) != NULL) {
		kbdd->kbdd_replypending = NULL;
		(void) splx(s);
		mp->b_datap->db_type = M_IOCNAK;
		((struct iocblk *)mp->b_rptr)->ioc_error = ETIME;
		putnext(kbdd->kbdd_readq, mp);
	} else
		(void) splx(s);
}

queue_t *kbdq;
struct kbddata *kbdqptr;

/*
 * Put procedure for input from driver end of stream (read queue).
 * This routine should be type void, the return value is never
 * checked, but AT&T owns the qinit struct.
 * Consequently, we always return 0.
 */
static int
kbdrput(register queue_t *q, register mblk_t *mp)
{
	struct kbddata *kbdd = (struct kbddata *)q->q_ptr;
	register mblk_t *bp;
	register u_char *readp;
	struct iocblk *iocp;

	if (kbdd == 0) {
		freemsg(mp);	/* nobody's listening */
		return (0);
	}

	kbdq = q;
	kbdqptr = kbdd;

	switch (mp->b_datap->db_type) {

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW)
			flushq(WR(q), FLUSHDATA);
		if (*mp->b_rptr & FLUSHR)
			flushq(q, FLUSHDATA);

	default:
		putnext(q, mp);
		return (0);

	case M_BREAK:
		kbdreset(kbdd);
		freemsg(mp);
		return (0);

	case M_IOCACK:
	case M_IOCNAK:
		/*
		 * If we are doing an "ioctl" ourselves, check if this
		 * is the reply to that code.  If so, wake up the
		 * "open" routine, and toss the reply, otherwise just
		 * pass it up.
		 */
		iocp = (struct iocblk *)mp->b_rptr;
		if (!(kbdd->kbdd_flags & KBD_IOCWAIT)
		    || iocp->ioc_id != kbdd->kbdd_iocid) {
			/*
			 * This isn't the reply we're looking for.  Move along.
			 */
			if (kbdd->kbdd_flags & KBD_OPEN)
				putnext(q, mp);
			else
				freemsg(mp);	/* not ready to listen */
		} else {
			kbdd->kbdd_flags &= ~KBD_IOCWAIT;
			kbdd->kbdd_iocerror = iocp->ioc_error;
			wakeup((caddr_t)&kbdd->kbdd_iocerror);
			freemsg(mp);
		}
		return (0);

	case M_DATA:
		if (!(kbdd->kbdd_flags & KBD_OPEN)) {
			freemsg(mp);	/* not read to listen */
			return (0);
		}
		break;
	}

	/*
	 * A data message, consisting of bytes from the keyboard.
	 * Ram them through our state machine.
	 */
	bp = mp;

	do {
		readp = bp->b_rptr;
		while (readp < bp->b_wptr)
			kbdinput(kbdd, *readp++);
		bp->b_rptr = readp;
	} while ((bp = bp->b_cont) != NULL);	/* next block, if any */

	freemsg(mp);
	return (0);
}

/*
 * A keypress was received (from a parallel or serial keyboard).
 * Process it through the state machine to check for aborts.
 */
struct kbddata *kbdd0;
struct kbddata *kbdd1;

static void
kbdinput(register struct kbddata *kbdd, register u_char key)
{
	register struct keyboardstate *k;
	register mblk_t *mp;
	int s;

	k = &kbdd->kbdd_state;
#ifdef	KBD_DEBUG
if (kbd_input_debug) printf("kbdinput key %X\n", key);
#endif
	switch (k->k_idstate) {

	case KID_NONE:
		if (key == IDLEKEY) {
			k->k_idstate = KID_IDLE;
			kbdd->kbdd_idleid = timeout(kbdidletimeout,
			    (caddr_t)kbdd, HZ/10);
		} else if (key == RESETKEY)
			k->k_idstate = KID_LKSUN2;
		return;

	case KID_IDLE:
		if (key == IDLEKEY)
			kbdid(kbdd, KB_KLUNK);
		else if (key == RESETKEY)
			k->k_idstate = KID_LKSUN2;
		else if (key & 0x80)
			kbdid(kbdd, (int)(KB_VT100 | (key&0x40)));
		else
			kbdreset(kbdd);
		return;

	case KID_LKSUN2:
		if (key == KB_SUN2) {	    /* Sun-2 keyboard */
			kbdid(kbdd, KB_SUN2);
			return;
		}
		if (key == KB_SUN3 || key == KB_SUN4) {
			/*
			 * Type 3 or 4 keyboard
			 */
			kbdid(kbdd, (int)key);
			/*
			 * We just did a reset command to a Type 3 or Type 4
			 * keyboard which sets the click back to the default
			 * (which is currently ON!).  We use the kbdclick
			 * variable to see if the keyboard should be turned on
			 * or off.  If it has not been set, then on a non-sun2
			 * we use the eeprom to determine if the default value
			 * is on or off.  In the sun2 case, we default to off.
			 */
			switch (kbdclick) {
			case 0:
				kbdcmd(kbdd->kbdd_writeq, KBD_CMD_NOCLICK);
				break;
			case 1:
				kbdcmd(kbdd->kbdd_writeq, KBD_CMD_CLICK);
				break;
			case -1:
			default:
				{

#ifndef sun4d
				if (EEPROM->ee_diag.eed_keyclick ==
				    EED_KEYCLICK)
					kbdcmd(kbdd->kbdd_writeq,
					    KBD_CMD_CLICK);
				else
#endif
					kbdcmd(kbdd->kbdd_writeq,
					    KBD_CMD_NOCLICK);
				}
				break;
			}
			/*
			 * A keyboard reset clears the LEDs.
			 * Restore the LEDs from the last value we set
			 * them to.
			 */
			kbdsetled(kbdd);
			return;
		}
		kbdreset(kbdd);
		return;

	case KID_OK:
		if ((key == 0 && k->k_state != LAYOUT) || key == RESETKEY) {
			kbdreset(kbdd);
			return;
		}
		break;
	}
			
	switch (k->k_state) {

	normalstate:
		k->k_state = NORMAL;
	case NORMAL:
		if (k->k_curkeyboard) {
			if (key == k->k_curkeyboard->k_abort1) {
				k->k_state = ABORT1;
				break;
			}
		}
		if (key == LAYOUTKEY)
			k->k_state = LAYOUT;
		else {
			kbduse(kbdd, key);
			if (key == IDLEKEY)
				k->k_state = IDLE1;
		}
		break;

	case IDLE1:
		if (key & 0x80)	{	/* ID byte */
			if (k->k_id == KB_VT100)
				k->k_state = IDLE2;
			else {
				if (key == LAYOUTKEY)
					k->k_state = LAYOUT;
				else
					kbdreset(kbdd);
			}
			break;
		}
		if (key != IDLEKEY) 
			goto normalstate;	/* real data */
		break;

	case IDLE2:
		if (key == IDLEKEY) k->k_state = IDLE1;
		else goto normalstate;
		break;

	case LAYOUT:
		s = splstr();
		(void) untimeout(kbdd->kbdd_layoutid);
		if ((mp = kbdd->kbdd_replypending) != NULL) {
			kbdd->kbdd_replypending = NULL;
			(void) splx(s);
			*(int *)mp->b_cont->b_wptr = key;
			mp->b_cont->b_wptr += sizeof (int);
			putnext(kbdd->kbdd_readq, mp);
		} else
			(void) splx(s);
		k->k_state = NORMAL;
		break;

	case ABORT1:
		if (k->k_curkeyboard) {
			/*
			 * Only recognize this as an abort sequence if
			 * the "hardware" console is set to be this device.
			 */
			if (key == k->k_curkeyboard->k_abort2 &&
			    rconsvp == wsconsvp) {
				DELAY(100000);
				kbdd0 = kbdd;
#ifdef C2_AUDIT
				if (audit_active)
					audit_enterprom(0);
#endif /* C2_AUDIT */
				debug_enter((char *)NULL);
#ifdef C2_AUDIT
				if (audit_active)
					audit_exitprom(0);
#endif /* C2_AUDIT */
				kbdd1 = kbdd;
				k->k_state = NORMAL;
				kbduse(kbdd, (u_char)IDLEKEY);	/* fake */
				return;
			} else {
				kbduse(kbdd, k->k_curkeyboard->k_abort1);
				goto normalstate;
			}
		}
		break;

	case COMPOSE1:
	case COMPOSE2:
	case FLTACCENT:
		if (key != IDLEKEY)
			kbduse(kbdd, key);
		break;
	}
}

static void
kbdid(register struct kbddata *kbdd, int id)
{
	register struct keyboardstate *k;

	k = &kbdd->kbdd_state;

	k->k_id = id & 0xF;
	k->k_idstate = KID_OK;
	k->k_shiftmask = 0;
	if (id & 0x40)
		/* Not a transition so don't send event */
		k->k_shiftmask |= CAPSMASK;
	k->k_buckybits = 0;
	k->k_curkeyboard = keytables[k->k_id];
	k->k_rptkey = IDLEKEY;	/* Nothing happening now */
}

/*
 * This routine determines which table we should look in to decode
 * the current keycode.
 */
static struct keymap *
settable(register struct kbddata *kbdd, register u_int mask)
{
	register struct keyboard *kp;

	kp = kbdd->kbdd_state.k_curkeyboard;
	if (kp == NULL)
		return (NULL);
	if (mask & UPMASK)
		return (kp->k_up);
	if (mask & NUMLOCKMASK)
		return (kp->k_numlock);
	if (mask & CTRLMASK)
		return (kp->k_control);
	if (mask & ALTGRAPHMASK)
		return (kp->k_altgraph);
	if (mask & SHIFTMASK)
		return (kp->k_shifted);
	if (mask & CAPSMASK)
		return (kp->k_caps);
	return (kp->k_normal); 
}

static void
kbdrpt(register struct kbddata *kbdd)
{
	register struct keyboardstate *k;
	int	pri;

	k = &kbdd->kbdd_state;
#ifdef	KBD_DEBUG
if (kbd_rpt_debug) printf("kbdrpt key %X\n", k->k_rptkey);
#endif
	/*
	 * Since timeout is at low priority (interruptable),
	 * protect code with spl's.
	 */
	pri = spl5();
	kbdkeyreleased(kbdd, KEYOF(k->k_rptkey));
	kbduse(kbdd, k->k_rptkey);
	if (k->k_rptkey != IDLEKEY)
		kbdd->kbdd_rptid = timeout(kbdrpt, (caddr_t)kbdd,
		    kbd_repeatrate);
	(void) splx(pri);
}

static void
kbdcancelrpt(register struct kbddata *kbdd)
{
	register struct keyboardstate *k;

	k = &kbdd->kbdd_state;
	if (k->k_rptkey != IDLEKEY) {
		(void) untimeout(kbdd->kbdd_rptid);
		k->k_rptkey = IDLEKEY;
	}
}

static void
kbdtranslate(register struct kbddata *kbdd, register u_char keycode,
    register queue_t *q)
{
	register u_char key, newstate;
	register u_short entry, entrytype;
	register char *cp;
	register struct keyboardstate *k;
	struct keymap *km;
	Firm_event fe;
	int i;
	char buf[10];

	k = &kbdd->kbdd_state;
	newstate = STATEOF(keycode);
	key = KEYOF(keycode);

#ifdef	KBD_DEBUG
	if (kbd_input_debug) printf("KBD TRANSLATE key=%d\n", keycode);
#endif

	if (kbdd->kbdd_translate == TR_UNTRANS_EVENT) {
		if (newstate == PRESSED) {
			bzero((caddr_t) & fe, sizeof fe);
			fe.id = key;
			fe.value = 1;
			kbdqueuepress(kbdd, key, &fe);
		} else {
			kbdkeyreleased(kbdd, key);
		}
		return;
	}
	km = settable(kbdd, (u_int)(k->k_shiftmask | newstate));
	if (km == NULL) {		/* gross error */
		kbdcancelrpt(kbdd);
		return;
	}
	entry = km->keymap[key];
	if (entry == NONL) {
		/*
		 * NONL appears only in the Num Lock table, and indicates that
		 * this key is not affected by Num Lock.  This means we should
		 * ask for the table we would have gotten had Num Lock not been
		 * down, and translate using that table.
		 */
		km = settable(kbdd,
		    (u_int)((k->k_shiftmask | newstate) & ~NUMLOCKMASK));
		if (km == NULL) {		/* gross error */
			kbdcancelrpt(kbdd);
			return;
		}
		entry = km->keymap[key];
	}
	entrytype = (u_short)(entry & 0xFF00) >> 8;

	if (entrytype == (SHIFTKEYS >> 8)) {
		/*
		 * Handle the state of toggle shifts specially.
		 * Ups should be ignored, and downs should be mapped to ups if
		 * that shift is currently on.
		 */
		if ((1 << (entry & 0x0F)) & k->k_curkeyboard->k_toggleshifts) {
			if ((1 << (entry & 0x0F)) & k->k_togglemask) {
				newstate = RELEASED;	/* toggling off */
			} else {
				newstate = PRESSED;	/* toggling on */
			}
		}
	} else {
		/*
		 * Handle Compose and floating accent key sequences
		 */
		if (k->k_state == COMPOSE1) {
			if (newstate == RELEASED)
				return;
			for (i = 0; kb_compose_table[i].first != entry; i++) {
				if (kb_compose_table[i].first == 0) {
					/*
					 * Invalid first key; ignore key and
					 * return to normal state.
					 */
					k->k_state = NORMAL;
					kbdd->led_state &= ~LED_COMPOSE;
					kbdsetled(kbdd);
					return;
				}
			}
			kbdd->compose_key = entry;
			k->k_state = COMPOSE2;
			return;
		} else if (k->k_state == COMPOSE2) {
			if (newstate == RELEASED)
				return;
			k->k_state = NORMAL;	/* next state is "normal" */
			kbdd->led_state &= ~LED_COMPOSE;
			kbdsetled(kbdd);
			for (i = 0;
			    (kb_compose_table[i].first != kbdd->compose_key) ||
			    (kb_compose_table[i].second != entry); i++) {
				if (kb_compose_table[i].second == 0)
					/* Invalid second key: ignore key */
					return;
			}
			if (kbdd->kbdd_translate == TR_EVENT) {
				fe.id = (kbdd->kbdd_compat ? ISO_FIRST : EUC_FIRST)
				    + kb_compose_table[i].iso;
				fe.value = 1;
				kbdqueueevent(kbdd, &fe);
			} else if (kbdd->kbdd_translate == TR_ASCII)
				kbdputcode(kb_compose_table[i].iso, q);
			return;
		} else if (k->k_state == FLTACCENT) {
			if (newstate == RELEASED)
				return;
			k->k_state = NORMAL;	/* next state is "normal" */
			for (i = 0;
			    (kb_fltaccent_table[i].fa_entry
			        != kbdd->fltaccent_entry) ||
			    (kb_fltaccent_table[i].ascii != entry);
			    i++) {
				if (kb_fltaccent_table[i].fa_entry == 0)
					/* Invalid second key: ignore key */
					return;
			}
			if (kbdd->kbdd_translate == TR_EVENT) {
				fe.id = (kbdd->kbdd_compat ? ISO_FIRST : EUC_FIRST)
				    + kb_fltaccent_table[i].iso;
				fe.value = 1;
				kbdqueueevent(kbdd, &fe);
			} else if (kbdd->kbdd_translate == TR_ASCII)
				kbdputcode(kb_fltaccent_table[i].iso, q);
			return;
		}
	}

	/*
	 * If the key is going down, and it's not one of the keys that doesn't
	 * auto-repeat, set up the auto-repeat timeout.
	 *
	 * The keys that don't auto-repeat are NOSCROLL, the Compose key,
	 * the shift keys, the "bucky bit" keys, the "floating accent" keys,
	 * and the function keys when in TR_EVENT mode.
	 * We might need to add the RESET/IDLE/ERROR entries here.  FIXME?
	 */
	if (newstate == PRESSED && entry != NOSCROLL && entry != COMPOSE &&
	    entrytype != (SHIFTKEYS >> 8) && entrytype != (BUCKYBITS >> 8) &&
	    entrytype != (FA_CLASS >> 8) &&
	    !((entrytype == (FUNCKEYS >> 8) || entrytype == (PADKEYS >> 8)) &&
	    kbdd->kbdd_translate == TR_EVENT)) {
		if (k->k_rptkey != keycode) {
			kbdcancelrpt(kbdd);
			kbdd->kbdd_rptid = timeout(kbdrpt, (caddr_t)kbdd,
			    kbd_repeatdelay);
			k->k_rptkey = keycode;
		}
	} else if (key == KEYOF(k->k_rptkey))		/* key going up */
		kbdcancelrpt(kbdd);
	if ((newstate == RELEASED) && (kbdd->kbdd_translate == TR_EVENT))
		kbdkeyreleased(kbdd, key);

	/*
	 * We assume here that keys other than shift keys and bucky keys have
	 * entries in the "up" table that cause nothing to be done, and thus we
	 * don't have to check for newstate == RELEASED.
	 */
	switch (entrytype) {

	case 0x0:		/* regular key */
		switch (kbdd->kbdd_translate) {

		case TR_EVENT:
			fe.id = entry | k->k_buckybits;
			fe.value = 1;
			kbdkeypressed(kbdd, key, &fe, entry);
			break;

		case TR_ASCII:
			kbdputcode(entry | k->k_buckybits, q);
			break;
		}
		break;

	case SHIFTKEYS >> 8: {
		u_int shiftbit = 1 << (entry & 0x0F);

		/* Modify toggle state (see toggle processing above) */
		if (shiftbit & k->k_curkeyboard->k_toggleshifts) {
			if (newstate == RELEASED) {
				if (shiftbit == CAPSMASK) {
					kbdd->led_state &= ~LED_CAPS_LOCK;
					kbdsetled(kbdd);
				} else if (shiftbit == NUMLOCKMASK) {
					kbdd->led_state &= ~LED_NUM_LOCK;
					kbdsetled(kbdd);
				}
				k->k_togglemask &= ~shiftbit;
				k->k_shiftmask &= ~shiftbit;
			} else {
				if (shiftbit == CAPSMASK) {
					kbdd->led_state |= LED_CAPS_LOCK;
					kbdsetled(kbdd);
				} else if (shiftbit == NUMLOCKMASK) {
					kbdd->led_state |= LED_NUM_LOCK;
					kbdsetled(kbdd);
				}
				k->k_togglemask |= shiftbit;
				k->k_shiftmask |= shiftbit;
			}
		} else
			k->k_shiftmask ^= shiftbit;
		if (kbdd->kbdd_translate == TR_EVENT && newstate == PRESSED){
			/*
			 * Relying on ordinal correspondence between
			 * vuid_event.h SHIFT_CAPSLOCK-SHIFT_RIGHTCTRL &
			 * kbd.h CAPSLOCK-RIGHTCTRL in order to
			 * correctly translate entry into fe.id.
			 */
			fe.id = SHIFT_CAPSLOCK + (entry & 0x0F);
			fe.value = 1;
			kbdkeypressed(kbdd, key, &fe, fe.id);
		}
		break;
		}

	case BUCKYBITS >> 8:
		k->k_buckybits ^= 1 << (7 + (entry & 0x0F));
		if (kbdd->kbdd_translate == TR_EVENT && newstate == PRESSED){
			/*
			 * Relying on ordinal correspondence between
			 * vuid_event.h SHIFT_META-SHIFT_TOP &
			 * kbd.h METABIT-SYSTEMBIT in order to
			 * correctly translate entry into fe.id.
			 */
			fe.id = SHIFT_META + (entry & 0x0F);
			fe.value = 1;
			kbdkeypressed(kbdd, key, &fe, fe.id);
		}
		break;

	case FUNNY >> 8:
		switch (entry) {
		case NOP:
			break;

		/*
		 * NOSCROLL/CTRLS/CTRLQ exist so that these keys, on keyboards
		 * with NOSCROLL, interact smoothly.  If a user changes
		 * his tty output control keys to be something other than those
		 * in keytables for CTRLS & CTRLQ then he effectively disables
		 * his NOSCROLL key.  However, 1) this is also what happens
		 * on a VT100, 2) users should't change their stop and start
		 * characters anyway, and 3) there's nothing we can do about
		 * it.
		 */
		case NOSCROLL:
			if (k->k_shiftmask & CTLSMASK)	goto sendcq;
			else				goto sendcs;

		case CTRLS:
		sendcs:
			/* A CTLSMASK change is not a vuid transition */
			k->k_shiftmask |= CTLSMASK;
			switch (kbdd->kbdd_translate) {

			case TR_EVENT:
				fe.id = ('S'-0x40) | k->k_buckybits;
				fe.value = 1;
				kbdkeypressed(kbdd, key, &fe,
				    (u_short)('S'-0x40));
				break;

			case TR_ASCII:
				kbdputcode(('S'-0x40) | k->k_buckybits, q);
				break;
			}
			break;

		case CTRLQ:
		sendcq:
			/* A CTLSMASK change is not a vuid transition */
			switch (kbdd->kbdd_translate) {

			case TR_EVENT:
				fe.id = ('Q'-0x40) | k->k_buckybits;
				fe.value = 1;
				kbdkeypressed(kbdd, key, &fe,
				    (u_short)('Q'-0x40));
				break;

			case TR_ASCII:
				kbdputcode(('Q'-0x40) | k->k_buckybits, q);
				break;
			}
			k->k_shiftmask &= ~CTLSMASK;
			break;

		case IDLE:
			/*
			 * Minor hack to prevent keyboards unplugged
			 * in caps lock from retaining their capslock
			 * state when replugged.  This should be
			 * solved by using the capslock info in the 
			 * KBDID byte.
			 */
			if (keycode == NOTPRESENT)
				k->k_shiftmask = 0;
			/* Fall thru into RESET code */

		case RESET:
		gotreset:
			k->k_shiftmask &= k->k_curkeyboard->k_idleshifts;
			k->k_shiftmask |= k->k_togglemask;
			k->k_buckybits &= k->k_curkeyboard->k_idlebuckys;
			kbdcancelrpt(kbdd);
			kbdreleaseall(kbdd);
			break;

		case ERROR:
			printf("kbd: Error detected\n");
			goto gotreset;

		case COMPOSE:
			k->k_state = COMPOSE1;
			kbdd->led_state |= LED_COMPOSE;
			kbdsetled(kbdd);
			break;
		/*
		 * Remember when adding new entries that,
		 * if they should NOT auto-repeat,
		 * they should be put into the IF statement
		 * just above this switch block.
		 */
		default:
			goto badentry;
		}
		break;

	case FA_CLASS >> 8:
		if (k->k_state == NORMAL) {
			kbdd->fltaccent_entry = entry;
			k->k_state = FLTACCENT;
		}
		return;

	case STRING >> 8:
		cp = &keystringtab[entry & 0x0F][0];
		while (*cp != '\0') {
			switch (kbdd->kbdd_translate) {

			case TR_EVENT:
				kbd_send_esc_event(*cp, kbdd);
				break;

			case TR_ASCII:
				kbdputcode((u_char)*cp, q);
				break;
			}
			cp++;
		}
		break;

	case FUNCKEYS >> 8:
		switch (kbdd->kbdd_translate) {

		case TR_ASCII:
			cp = strsetwithdecimal(&buf[0],
			    (u_int) ((entry & 0x003F) + 192),
			    sizeof (buf) - 1);
			kbdputcode('\033', q); /* Escape */
			kbdputcode('[', q);
			while (*cp != '\0') {
				kbdputcode((u_char)*cp, q);
				cp++;
			}
			kbdputcode('z', q);
			break;

		case TR_EVENT:
			/*
			 * Take advantage of the similar
			 * ordering of kbd.h function keys and
			 * vuid_event.h function keys to do a
			 * simple translation to achieve a
			 * mapping between the 2 different
			 * address spaces.
			 */
			fe.id = (entry & 0x003F) + KEY_LEFTFIRST;
			fe.value = 1;
			/*
			 * Assume "up" table only generates
			 * shift changes.
			 */
			kbdkeypressed(kbdd, key, &fe, fe.id);
			/*
			 * Function key events can be expanded
			 * by terminal emulator software to
			 * produce the standard escape sequence
			 * generated by the TR_ASCII case above
			 * if a function key event is not used
			 * by terminal emulator software
			 * directly.
			 */
			break;
		}
		break;

	/*
	 * Remember when adding new entries that,
	 * if they should NOT auto-repeat,
	 * they should be put into the IF statement
	 * just above this switch block.
	 */
	case PADKEYS >> 8:
		switch (kbdd->kbdd_translate) {

		case TR_ASCII:
			kbdputcode(kb_numlock_table[entry&0x1F], q);
			break;

		case TR_EVENT:
			/*
			 * Take advantage of the similar
			 * ordering of kbd.h keypad keys and
			 * vuid_event.h keypad keys to do a
			 * simple translation to achieve a
			 * mapping between the 2 different
			 * address spaces.
			 */
			fe.id = (entry & 0x001F) + VKEY_FIRSTPAD;
			fe.value = 1;
			/*
			 * Assume "up" table only generates
			 * shift changes.
			 */
			kbdkeypressed(kbdd, key, &fe, fe.id);
			/*
			 * Keypad key events can be expanded
			 * by terminal emulator software to
			 * produce the standard ascii character
			 * generated by the TR_ASCII case above
			 * if a keypad key event is not used
			 * by terminal emulator software
			 * directly.
			 */
			break;
		}

	badentry:
		break;
	}
}

static void
kbd_send_esc_event(char c, register struct kbddata *kbdd)
{
	Firm_event fe;

	fe.id = c;
	fe.value = 1;
	fe.pair_type = FE_PAIR_NONE;
	fe.pair = 0;
	/*
	 * Pretend as if each cp pushed and released
	 * Calling kbdqueueevent avoids addr translation
	 * and pair base determination of kbdkeypressed.
	 */
	kbdqueueevent(kbdd, &fe);
	fe.value = 0;
	kbdqueueevent(kbdd, &fe);
}

char *
strsetwithdecimal(char *buf, u_int val, u_int maxdigs)
{
	int	hradix = 5;
	char	*bp;
	int	lowbit;
	char	*tab = "0123456789abcdef";

	bp = buf + maxdigs;
	*(--bp) = '\0';
	while (val) {
		lowbit = val & 1;
		val = (val >> 1);
		*(--bp) = tab[val % hradix * 2 + lowbit];
		val /= hradix;
	}
	return (bp);
}

static void
kbdkeypressed(register struct kbddata *kbdd, u_char key_station, Firm_event *fe,
		register u_short base)
{
	register struct keyboardstate *k;
	register short id_addr;

	/* Set pair values */
	if (fe->id < (u_short)VKEY_FIRST) {
		/*
		 * If CTRLed, find the ID that would have been used had it
		 * not been CTRLed.
		 */
		k = &kbdd->kbdd_state;
		if (k->k_shiftmask & (CTRLMASK | CTLSMASK)) {
			struct keymap *km;

			km = settable(kbdd,
			    k->k_shiftmask & ~(CTRLMASK | CTLSMASK | UPMASK));
			if (km == NULL)
				return;
			base = km->keymap[key_station];
		}
		if (base != fe->id) {
			fe->pair_type = FE_PAIR_SET;
			fe->pair = base;
			goto send;
		}
	}
	fe->pair_type = FE_PAIR_NONE;
	fe->pair = 0;
send:
	/* Adjust event id address for multiple keyboard/workstation support */
	switch (vuid_id_addr(fe->id)) {
	case ASCII_FIRST:
		id_addr = kbdd->kbdd_ascii_addr;
		break;
	case TOP_FIRST:
		id_addr = kbdd->kbdd_top_addr;
		break;
	case VKEY_FIRST:
		id_addr = kbdd->kbdd_vkey_addr;
		break;
	default:
		id_addr = vuid_id_addr(fe->id);
	}
	fe->id = vuid_id_offset(fe->id) | id_addr;
	kbdqueuepress(kbdd, key_station, fe);
}

static void
kbdqueuepress(register struct kbddata *kbdd, u_char key_station, Firm_event *fe)
{
	register struct key_event *ke;
	register int i;

	if (key_station == IDLEKEY)
		return;
#ifdef	KBD_DEBUG
	if (kbd_input_debug) printf("KBD PRESSED key=%d\n", key_station);
#endif
	/* Scan table of down key stations */
	if (kbdd->kbdd_translate == TR_EVENT ||
	    kbdd->kbdd_translate == TR_UNTRANS_EVENT) {
		for (i = 0, ke = kbdd->kbdd_downs;
		     i < kbdd->kbdd_downs_entries;
		     i++, ke++) {
			/* Keycode already down? */
			if (ke->key_station == key_station) {
#ifdef	KBD_DEBUG
	printf("kbd: Double entry in downs table (%d,%d)!\n", key_station, i);
#endif	KBD_DEBUG
				goto add_event;
			}
			if (ke->key_station == 0)
				goto add_event;
		}
		printf("kbd: Too many keys down!\n");
		ke = kbdd->kbdd_downs;
	}
add_event:
	ke->key_station = key_station;
	ke->event = *fe;
	kbdqueueevent(kbdd, fe);
}

static void
kbdkeyreleased(register struct kbddata *kbdd, u_char key_station)
{
	register struct key_event *ke;
	register int i;

	if (key_station == IDLEKEY)
		return;
#ifdef	KBD_DEBUG
	if (kbd_input_debug)
		printf("KBD RELEASE key=%d\n", key_station);
#endif
	if (kbdd->kbdd_translate != TR_EVENT &&
	    kbdd->kbdd_translate != TR_UNTRANS_EVENT)
		return;
	/* Scan table of down key stations */
	for (i = 0, ke = kbdd->kbdd_downs;
	     i < kbdd->kbdd_downs_entries;
	     i++, ke++) {
		/* Found? */
		if (ke->key_station == key_station) {
			ke->key_station = 0;
			ke->event.value = 0;
			kbdqueueevent(kbdd, &ke->event);
		}
	}

	/*
	 * Ignore if couldn't find because may be called twice
	 * for the same key station in the case of the kbdrpt 
	 * routine being called unnecessarily. 
	 */
	return;
}

static void
kbdreleaseall(struct kbddata *kbdd)
{
	register struct key_event *ke;
	register int i;

#ifdef	KBD_DEBUG
	if (kbd_debug && kbd_ra_debug) printf("KBD RELEASE ALL\n");
#endif
	/* Scan table of down key stations */
	for (i = 0, ke = kbdd->kbdd_downs;
	    i < kbdd->kbdd_downs_entries; i++, ke++) {
		/* Key station not zero */
		if (ke->key_station)
			kbdkeyreleased(kbdd, ke->key_station);
			/* kbdkeyreleased resets kbdd_downs entry */
	}
}

/*
 * Pass a keycode up the stream, if you can, otherwise throw it away.
 */
static void
kbdputcode(u_int code, register queue_t *q)
{
	register mblk_t *bp;

	if (!canput(q))
		printf("kbdputcode: can't put block for keycode\n");
	else {
		if ((bp = allocb((int)sizeof (u_int), BPRI_HI)) == NULL)
			printf("kbdputcode: can't allocate block for keycode\n");
		else {
			*bp->b_wptr++ = code;
			putnext(q, bp);
		}
	}
}

/*
 * Pass a VUID "firm event" up the stream, if you can.
 */
static void
kbdqueueevent(register struct kbddata *kbdd, Firm_event *fe)
{
	register queue_t *q;
	register mblk_t *bp;

	if ((q = kbdd->kbdd_readq) == NULL)
		return;
	if (!canput(q)) {
		if (kbd_overflow_msg)
			printf("kbd: Buffer flushed when overflowed.\n");
		kbdflush(kbdd);
		kbd_overflow_cnt++;
	} else {
		if ((bp = allocb((int)sizeof (Firm_event), BPRI_HI)) == NULL)
			printf("kbdqueueevent: can't allocate block for event\n");
		else {
			uniqtime(&fe->time);
			*(Firm_event *)bp->b_wptr = *fe;
			bp->b_wptr += sizeof (Firm_event);
			putnext(q, bp);
		}
	}
}
