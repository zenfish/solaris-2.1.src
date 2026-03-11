/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)cmn_err.c	1.37	92/09/22 SMI"	/* from SVr4.0 1.17 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/cmn_err.h>
#include <sys/vnode.h>
#include <sys/inline.h>
#include <sys/debug.h>
#include <sys/varargs.h>
#include <sys/strlog.h>
#include <sys/debug/debug.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/cred.h>
#include <sys/session.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/consdev.h>
#include <sys/strredir.h>
#include <sys/msgbuf.h>
#include <sys/reboot.h>

#include <sys/proc.h>		/* XXX - for proc_init */

#include <sys/thread.h>		/* XXX - just for cross-CPU printfs */
#include <sys/cpuvar.h>		/* XXX - just for cross-CPU printfs */

#include <sys/fs/snode.h>


/*
 * cmn_err -- Save output in a buffer where we can look at it with a debugger
 * or with "crash" or with dmesg(8). If the message begins with a '!',
 * then only put it in the buffer, not out to the console.
 */

#define	LBUFSZ		128
#define	SKMSG_BUFSZ	4*LBUFSZ

/*
 * Circular buf for calling writekmsg via softcall.
 */
struct softkmsg {
	int rpos;
	int wpos;
	vnode_t *vp;
	int type;
	char buf[SKMSG_BUFSZ];
};

extern int	msgbufinit;
extern int	conslogging;
extern kmutex_t	prf_lock;
extern char	*panicstr;

static char	*vsprintf_len(int len, char *buf, const char *fmt, va_list ap);
static void	prf_internal(const char *, va_list, vnode_t *,
	int, int, char *, int);
static void	writekmsg(char *, int, vnode_t *, int);
static char	*printn(ulong n, register b, char *linebuf, char *lbp,
	struct vnode *vp, int width, int prt_where, int prt_type, int sbuf_len);
static char	*printc(char c, int prt_where, char *lbp, char *linebuf,
	vnode_t *vp, int prt_type, int sbuf_len);
static void	output_line(char *linep, int len, vnode_t *vp, int prt_type);
static void	extra_print(char *fmt, va_list adx, int prt_where,
	int prt_type, char *extra_string);
static void	printf_internal(int prt_where, int prt_type, char *fmt, ...);

extern void	prf(char *, va_list, vnode_t *, int);

static char	lastchar;
static struct softkmsg skmsg;

#ifdef DEBUG
int aask, aok;
/*
 * set a breakpoint here to get back to demon at regular intervals.
 */
void catchmenow() {}
#endif


#ifdef	MP
kmutex_t	framebuffer_lock;
#endif	/* MP */

/*
 * Scaled down version of C Library printf.
 * Used to print diagnostic information directly on console tty.
 * Since it is not interrupt driven, all system activities are
 * suspended.  Printf should not be used for chit-chat.
 *
 * One additional format: %b is supported to decode error registers.
 * Usage is:
 *	printf("reg=%b\n", regval, "<base><arg>*");
 * Where <base> is the output base expressed as a control character,
 * e.g. \10 gives octal; \20 gives hex.  Each arg is a sequence of
 * characters, the first of which gives the bit number to be inspected
 * (origin 1), and the next characters (up to a control character, i.e.
 * a character <= 32), give the name of the register.  Thus
 *	printf("reg=%b\n", 3, "\10\2BITTWO\1BITONE\n");
 * would produce output:
 *	reg=3<BITTWO, BITONE>
 */

/*PRINTFLIKE1*/
void
printf(char *fmt, ...)
{
	va_list adx;

	va_start(adx, fmt);
	prf(fmt, adx, (vnode_t *)NULL, PRW_CONS | PRW_BUF);
	va_end(adx);
}

/*PRINTFLIKE3*/
static void
printf_internal(int prt_where, int prt_type, char *fmt, ...)
{
	va_list adx;

	va_start(adx, fmt);
		prf_internal(fmt, adx, (vnode_t *)NULL, prt_where, prt_type,
			(char *)NULL, 0);
	va_end(adx);
}


/*
 * vprintf is for folks who already are dealing with some varargs
 */
void
vprintf(char *fmt, va_list adx)
{
	prf(fmt, adx, (vnode_t *)NULL, PRW_CONS | PRW_BUF);
}

/*
 * uprintf prints to the current user's terminal. It may block
 * if the tty queue is overfull. No message is printed if the
 * queue does not clear in a reasonable time. Should determine
 * whether current terminal user is related to this process.
 */
/*PRINTFLIKE1*/
void
uprintf(char *fmt, ...)
{
	register vnode_t *vp;
	va_list x1;

	va_start(x1, fmt);
	if ((vp = curproc->p_sessp->s_vp) == NULL) {
		prf_internal(fmt, x1, (vnode_t *)NULL, PRW_CONS | PRW_BUF, 0,
			(char *)NULL, 0);
		/* no controlling tty - send it to the console */
	} else {
		struct vnode *cvp;

		/*
		 * XXX - If the process controlling tty is the "workstation"
		 * console or hardware console (serial port), send the output
		 * to the current console, in case it was redirected after
		 * the process was assigned its controlling tty.
		 *
		 * Note:  The common vnode pointers have to be compared
		 * since the shadow vnodes are always different.
		 */
		cvp = common_specvp(vp);
		if (cvp == common_specvp(rwsconsvp) ||
		    cvp == common_specvp(rconsvp))
			vp = NULL;
		prf_internal(fmt, x1, vp, PRW_CONS | PRW_BUF, 0,
		    (char *)NULL, 0);
	}
	va_end(x1);
}

/*
 * sprintf -- this is folded into prf_internal() and will provide
 * the same level of functionality as available for other kernel related
 * printf-style operations. This function is needed for vcmn_err() so it
 * can print notes and warnings with one call to prf_internal() and cause
 * one message to be logged as opposed to three previously.
 */
/*PRINTFLIKE2*/
char *
sprintf(char *buf, const char *fmt, ...)
{
	char *rval;
	va_list ap;

	va_start(ap, fmt);
	rval = vsprintf(buf, fmt, ap);
	va_end(ap);

	return (rval);
}

char *
vsprintf(char *buf, const char *fmt, va_list ap)
{
	return (vsprintf_len(-1, buf, fmt, ap));
}

#ifdef notdef
/*PRINTFLIKE3*/
static char *
sprintf_len(int len, char *buf, const char *fmt, ...)
{
	char *rval;
	va_list ap;

	va_start(ap, fmt);
	rval = vsprintf_len(len, buf, fmt, ap);
	va_end(ap);

	return (rval);
}
#endif /* unused code */

static char *
vsprintf_len(int len, char *buf, const char *fmt, va_list ap)
{
	if (buf == (char *) 0 || fmt == (char *) 0) {
		return ((char *) 0);
	}

	prf_internal(fmt, ap, (vnode_t *)NULL, PRW_STRING, 0, buf, len);
	return (buf);
}

/*PRINTFLIKE2*/
void
cmn_err(int level, char *fmt, ...)
{
	va_list adx;

#ifndef LOCKNEST
	va_start(adx, fmt);
	vcmn_err(level, fmt, adx);
	va_end(adx);
#endif
}

void
vcmn_err(register int level, register char *fmt, va_list adx)
{
	short prt_where;
	extern int boothowto;
	static char whirl[] = "|/-\\";
	static int whirlpos;

	/*
	 * Set up to print to msgbuf, console, or both
	 * as indicated by the first character of the
	 * format.
	 */

	if (*fmt == '!') {
		prt_where = PRW_BUF;
		fmt++;
	} else if (*fmt == '^') {
		prt_where = PRW_CONS;
		fmt++;
	} else if (*fmt == '?') {
		/*
		 * This is a SunDDI extension - format strings
		 * beginning with a '?' are always logged, but
		 * CE_CONT level messages are only printed on
		 * the console if we booted with the 'verbose'
		 * flag to boot (or we ORed it into boothowto
		 * via /etc/system).  Other message priorities
		 * are unaffected.
		 *
		 * Once icode() has run, 'proc_init' is non-NULL.
		 * XXX	This should be keyed off rconsvp
		 */
		fmt++;
		prt_where = PRW_BUF;
		if (level != CE_CONT || (boothowto & RB_VERBOSE))
			prt_where |= PRW_CONS;
		else if (proc_init == (proc_t *)0) {
			/*
			 * Print an indication of progress to the console.
			 *
			 * XXX	We're somewhat casual about MT-safeness here
			 *	but 'whirlpos' -really- isn't worth a mutex.
			 */
			cnputc((int)whirl[whirlpos++ & 3], 0);
			cnputc((int)'\b', 0);
		}
	} else
		prt_where = PRW_BUF | PRW_CONS;

	switch (level) {
		case CE_CONT:
			prf_internal(fmt, adx, (vnode_t *)NULL, prt_where,
				0, (char *)NULL, 0);
			break;

		case CE_NOTE:
			extra_print(fmt, adx, prt_where, SL_NOTE, "NOTICE");
			break;

		case CE_WARN:
			extra_print(fmt, adx, prt_where, SL_WARN, "WARNING");
			break;

		case CE_PANIC:
			/*
			 * Processes logging console messages
			 * will never run.  Force message to
			 * go to console.
			 */
			conslogging = 0;

			/*
			 * XXX - dump volatiles somehow?
			 */
			do_panic(fmt, adx);
			break;

		default:
			cmn_err(CE_PANIC,
			    "unknown level in cmn_err (level=%d, msg=\"%s\")",
			    level, fmt, adx);
	}
}

/*
 * extra_print -- useful for printing an extra string before the real thing
 *
 * It is good to make this a separate function so that other functions
 * will not carry the overhead of allocating a long buffer on the stack.
 */
static void
extra_print(char *fmt, va_list adx, int prt_where, int prt_type,
	char *extra_string)
{
	char	sbuf[256];

	vsprintf_len(sizeof (sbuf), sbuf, fmt, adx);
	printf_internal(prt_where, prt_type, "%s: %s\n", extra_string, sbuf);
}

static void
softwritekmsg(struct softkmsg *skmsg)
{
	int i, len, bytes;
	char linebuf[LBUFSZ + 1];

	while (skmsg->rpos != skmsg->wpos) {
		mutex_enter(&prf_lock);
		if (skmsg->wpos > skmsg->rpos)
			len = skmsg->wpos - skmsg->rpos;
		else
			len = SKMSG_BUFSZ - skmsg->rpos + skmsg->wpos;

		if (len < LBUFSZ)
			bytes = len;
		else  /* to big for linebuf */
			bytes = LBUFSZ;

		for (i = 0; i < bytes; i++) {
			linebuf[i] = skmsg->buf[skmsg->rpos++];
			if (skmsg->rpos >= SKMSG_BUFSZ)
				skmsg->rpos = 0;
		}
		mutex_exit(&prf_lock);
		writekmsg(linebuf, bytes, skmsg->vp, skmsg->type);
	}
}

/*
 * prt_type is ultimately needed for calling strlog
 */
static void
output_line(char *linep, int len, vnode_t *vp, int prt_type)
{
	int i;

	if ((getpil() > LOCK_LEVEL) && (conslogging)) {
		mutex_enter(&prf_lock);
		for (i = 0; i < len; i++) {
			skmsg.buf[skmsg.wpos++] = linep[i];
			if (skmsg.wpos >= SKMSG_BUFSZ)
				skmsg.wpos = 0;
		}
		skmsg.vp = vp;
		skmsg.type = prt_type;
		softcall(softwritekmsg, (caddr_t)&skmsg);
		mutex_exit(&prf_lock);
	} else {
		writekmsg(linep, len, vp, prt_type);
	}
}

/*
 * printc -- print a char and return the current ptr to the buffer
 * Use PRINTC for better readability. This fits in one line.
 */
#define	PRINTC(c)		\
		printc((c), prt_where, lbp, linebuf, vp, prt_type, sbuf_len)

static char *
printc(
	char c,
	int prt_where,
	char *lbp,
	char *linebuf,
	vnode_t *vp,		/* needed for output_line */
	int prt_type, 		/* needed for output_line */
	int sbuf_len)		/* length of the sprintf buffer */
{
	lastchar = c;
	if (prt_where & PRW_STRING) {
		if ((lbp - linebuf) == sbuf_len)
			/*
			 * Buffer overflow condition:
			 * make sure we get the last char, a null
			 */
			*(lbp - 1) = c;
		else
			*lbp++ = c;
	}
	if (prt_where & PRW_CONS) {
		if ((lbp - linebuf) == LBUFSZ) {
			output_line(linebuf, LBUFSZ, vp, prt_type);
			lbp = linebuf;
		}
		*lbp++ = c;
	}
	if (prt_where & PRW_BUF) {
		/*
		 * Do nothing if (prt_where & PRW_CONS) above
		 * put c in msgbuf indirectly through strlog().
		 */
		if (!((prt_where & PRW_CONS) && conslogging)) {
			mutex_enter(&prf_lock);
			if (msgbufinit && c != '\r' && c != 0177) {
				if (msgbuf.msg_magic != MSG_MAGIC ||
					msgbuf.msg_size != MSG_BSIZE) {
					register int i;

					msgbuf.msg_magic = MSG_MAGIC;
					msgbuf.msg_size = MSG_BSIZE;
					msgbuf.msg_bufx = 0;
					msgbuf.msg_bufr = 0;
					for (i = 0; i < MSG_BSIZE; i++)
						msgbuf.msg_bufc[i] = 0;
				}
				msgbuf.msg_bufc[msgbuf.msg_bufx++] = c;
				if (msgbuf.msg_bufx < 0 ||
					msgbuf.msg_bufx >= MSG_BSIZE)
					msgbuf.msg_bufx = 0;
			}
			mutex_exit(&prf_lock);
		}
	}
	return (lbp);
}

/*
 * prt_where directs the output according to:
 *	PRW_STRING -- output to sprintf_buf
 * 		the caller is responsible for providing a large enough buffer
 *	PRW_BUF -- output to system buffer
 *	PRW_CONS -- output to console
 *
 * If PRW_STRING is on, PRW_CONS is not allowed simultaneously.
 *
 * prt_type is ultimately needed for calling strlog
 */
static void
prf_internal(
	register const char *fmt,
	register va_list adx,
	vnode_t *vp,
	int prt_where,
	int prt_type,
	char *sprintf_buf,
	int sbuf_len)
{
	register int b, c, i;
	register char *s;
	int any;
	char consbuf[LBUFSZ+1];	/* extra char to NULL terminate for strlog() */
	char *linebuf;		/* ptr to beginning of output buf */
	register char *lbp;	/* current buffer pointer */
	int width = 0;

	if (prt_where & PRW_STRING) {
		/*
		 * Make sure that PRW_CONS is off, both cannot work at the
		 * same time. Built in protection.
		 */
		prt_where &= ~PRW_CONS;
		lbp = sprintf_buf;
		linebuf = sprintf_buf;
	} else {
		lbp = consbuf;
		linebuf = consbuf;
	}

loop:
	while ((c = *fmt++) != '%') {
		if (c == '\0') {
			if ((prt_where & PRW_CONS) && lbp != &linebuf[0])
				output_line(linebuf, lbp - linebuf, vp,
					prt_type);
			if (prt_where & PRW_STRING)
				PRINTC(c);		/* null terminate */
			return;
		}
		lbp = PRINTC(c);
	}
again:
	c = *fmt++;
	if (c >= '2' && c <= '9') {
		width = c - '0';
		c = *fmt++;
	}
	switch (c) {

	case 'l':
		/*
		 * Peek at the next character to see whether we
		 * have a long long construct. We don't really
		 * support printing long long numbers in the kernel
		 * yet, but if someone specifies one, we want to try
		 * and do something moderately intelligent.
		 */
		if (*fmt == 'l') {
			long long l;
			unsigned long long ul;

			ul = va_arg(adx, unsigned long long);
			if ((l = (long long) ul) < 0) {
				l = -l;
			}
			if (l & ~((1LL << 32)-1)) {
				PRINTC('*');
			}
			switch (fmt[1]) {
			case 'x': case 'X':
				b = 16;
				break;
			case 'd': case 'D': case 'u':
				b = 10;
				break;
			case 'o': case 'O':
				b = 8;
				break;
			default:
				goto loop;
			}
			fmt += 2;
			lbp = printn((u_long) ul, b, &linebuf[0], lbp,
			    vp, width, prt_where, prt_type, sbuf_len);
		}
		break;
	case 'x': case 'X':
		b = 16;
		goto number;
	case 'd': case 'D':
	case 'u':		/* what a joke */
		b = 10;
		goto number;
	case 'o': case 'O':
		b = 8;
number:
		lbp = printn(va_arg(adx, u_long), b, linebuf, lbp,
		    vp, width, prt_where, prt_type, sbuf_len);
		break;

	case 'c':
		b = va_arg(adx, int);
		for (i = 24; i >= 0; i -= 8)
			if ((c = ((b >> i) & 0x7f)) != 0) {
				if (c == '\n')
					lbp = PRINTC('\r');
				lbp = PRINTC(c);
			}
		break;

	case 'b':
		b = va_arg(adx, int);
		s = va_arg(adx, char*);
		lbp = printn((u_long)b, *s++, linebuf, lbp,
		    vp, 0, prt_where, prt_type, sbuf_len);
		any = 0;
		if (b) {
			while ((i = *s++) != 0) {
				if (b & (1 << (i-1))) {
					lbp = PRINTC(any? ',' : '<');
					any = 1;
					for (; (c = *s) > 32; s++)
						lbp = PRINTC(c);
				} else
					for (; *s > 32; s++)
						;
			}
			if (any)
				lbp = PRINTC('>');
		}
		break;

	case 's':
		s = va_arg(adx, char*);
		if (!s) {
			/* null string, be polite about it */
			s = "<null string>";
		}
		while ((c = *s++) != 0) {
			if (c == '\n')
				lbp = PRINTC('\r');
			lbp = PRINTC(c);
		}
		break;

	case '%':
		lbp = PRINTC('%');
		break;
	}
	goto loop;
}

void
prf(register char *fmt, register va_list adx, vnode_t *vp, int prt_where)
{
	prf_internal(fmt, adx, vp, prt_where, 0, (char *)NULL, 0);
}

/*
 * Printn prints a number n in base b.
 * We don't use recursion to avoid deep kernel stacks.
 */
static char *
printn(
	ulong n,
	register b,
	char *linebuf,
	char *lbp,
	struct vnode *vp,
	int width,
	int prt_where,
	int prt_type,
	int sbuf_len)
{
	char prbuf[11];
	register char *cp;

	if (b == 10 && (int)n < 0) {
		lbp = PRINTC('-');
		n = (unsigned)(-(int)n);
	}
	cp = prbuf;
	do {
		*cp++ = "0123456789abcdef"[n%b];
		n /= b;
		width--;
	} while (n);
	while (width-- > 0)
		*cp++ = '0';
	do {
		lbp = PRINTC(*--cp);
	} while (cp > prbuf);
	return (lbp);
}

/*
 * Called by the ASSERT macro in debug.h when an assertion fails.
 */
int
assfail(
	register char *a,
	register char *f,
	int l)
{
#ifndef LOCKNEST

	/*
	 * Again, force message to go to console, not processes.
	 */
	conslogging = 0;

#ifdef DEBUG
	if (aask)  {
		cmn_err(CE_NOTE, "ASSERTION CAUGHT: %s, file: %s, line: %d",
		a, f, l);
		debug_enter((char *)NULL);
	}
	if (aok)
		return (0);
#endif

	cmn_err(CE_PANIC, "assertion failed: %s, file: %s, line: %d", a, f, l);
	/*NOTREACHED*/
#endif	/* LOCKNEST */
}

/*
 * Write a block of characters either to the real console or, if console output
 * is redirected elsewhere (pseudo-tty), to wherever else it is redirected.
 * We don't want to do this one character at a time because we don't want
 * to chew up all the stream buffers with one-character writes.
 *
 * XXX - What we *want* is a streams pipe or something like that; some program
 * would run in the console window and read from the streams pipe.  *All*
 * "frame buffer" character output would get sent to that streams pipe instead.
 */
static void
writekmsg(
	register char *msgp,
	int count,
	register vnode_t *vp,
	int prt_type)
{
	register int c;
	register int prton_frame_buffer = 1; /* send output to frame buffer */
	struct stdata *stp;
	vnode_t *redirecteevp = NULL;
	extern int cn_conf, in_modprintf;
	int wait = 0;
	int driver_mutex = 0;

	/*
	 * If "vp" is non NULL, wait until the message can be sent to
	 * the stream associated with it (uprintf case).
	 */
	if (vp != NULL)
		wait = 1;

	/*
	 * If the "unsafe_driver" mutex was held by the thread
	 * on entry, release it so that this message can be sent
	 * downstream regardless of whether there are any unsafe
	 * stream modules or drivers.  I must drop it before
	 * acquiring the iwscons lock to prevent a deadlock with
	 * iwscn_ioctl.
	 */
	if (UNSAFE_DRIVER_LOCK_HELD()) {
		driver_mutex = 1;
		mutex_exit(&unsafe_driver);
	}

	/*
	 * If vp == NULL and this isn't a "panic" message, the output
	 * is automatically directed to the current console window.
	 * Also, if we are printing from within the module loading code
	 * then don't use the re-directed console as we may recursively
	 * try to load the iwscn driver and get a watchdog reset. In
	 * addition, if we are in the iwscn driver (specifically the
	 * iwscnioctl routine) and we call into the module code to
	 * load a module and we want to do a printf, the iwscn_lock will
	 * be held by the iwscn_ioctl code so in srredirecteevp_lookup we
	 * do a rw_tryenter rather than a rw_enter so that we will
	 * get back a NULL vp if we are already locked.
	 */
	if ((vp == NULL) && (panicstr == NULL) && in_modprintf == 0) {
		/*
		 * If the "hardware" console is identical to the indirect
		 * "workstation" console, obtain the vnode associated
		 * with the topmost entry on the redirection stack.
		 *
		 * "rconsvp" and "wsconsvp" will both be NULL if output
		 * is generated before the console is configured and hence
		 * it will be directed to the frame buffer.
		 */
		if ((cn_conf == 0) && (rconsvp != NULL) &&
		    (rconsvp == wsconsvp)) {

			/*
			 * NOTE:  This lookup operation also acquires
			 * the "readers" lock on the workstation console
			 * "redirection" driver, if a "vp" is returned.
			 *
			 * This is necessary to ensure that the redirection
			 * stack doesn't change (i.e., the current console
			 * window is not changed by either a "push" or "pop").
			 *
			 * The lock must be released only after the message
			 * is put on the associated stream.
			 */
			vp = redirecteevp = srredirecteevp_lookup();
		} else {
			/*
			 * XXX - "rconsvp" will be NULL if output is
			 * being generated as a result of a halt, reboot
			 * or a panic.
			 */
			if ((rconsvp != NULL) && (rconsvp->v_stream != NULL) &&
			    (cn_conf == 0))
				vp = rconsvp;
			else
				vp = NULL;
		}
	}

	if (vp != NULL && (stp = vp->v_stream)) {
		enterq(stp->sd_wrq);

		/*
		 * Check if the stream is full due to flow control
		 * before sending messages down stream.
		 */
		if (strcheckoutq(stp, wait) &&
		    stroutput(stp, msgp, count, wait))
			prton_frame_buffer = 0;

		leaveq(stp->sd_wrq);
	}

	/*
	 * Now, release the lock on the redirection driver.
	 */
	if (redirecteevp != NULL)
		srredirecteevp_rele();
	/*
	 * Now, re-acquire the "unsafe_driver" mutex if we had
	 * it on entry.
	 */
	if (driver_mutex)
		mutex_enter(&unsafe_driver);

	if (count && conslogging) {
		/* Need to NULL terminate msgp for strlog() */
		msgp[count] = '\0';
		strlog(0, 0, 0, SL_CONSOLE|prt_type, msgp, 0);
	}

	/*
	 * The output is sent to the frame buffer for all panic
	 * messages or as a result of flow control problems on the
	 * stream associated with the console.
	 */
	if (prton_frame_buffer) {
#ifdef	MP
		/*
		 * The framebuffer_lock is only required when running
		 * on machine with more than one CPU.
		 *
		 * XXX	How does it help?  The PROM provides it's own mutex.
		 */
		mutex_enter(&framebuffer_lock);

		/*
		 * Here's the nasty stuff used to avoid another cpu
		 * touching the framebuffer hardware at the same time
		 * as the kernel is asking the PROM to render characters.
		 */
		if (fbvp) {
			struct snode *csp = VTOS(VTOS(fbvp)->s_commonvp);

			/*
			 * Holding this mutex prevents other cpus from adding
			 * mappings while we're in the PROM on this cpu.
			 */
			mutex_enter(&csp->s_lock);
			while (count > 0) {
				count--;
				if ((c = *msgp++) != '\0') {
					/* don't print NULs */
					cnputc(c, csp->s_mapcnt != 0);
				}
			}
			mutex_exit(&csp->s_lock);
		} else {
#endif	/* MP */
			while (count > 0) {
				count--;
				if ((c = *msgp++) != '\0') {
					/* don't print NULs */
					cnputc(c, 0);
				}
			}
#ifdef	MP
		} /* fi */
		mutex_exit(&framebuffer_lock);
#endif	MP
	}
}

#ifdef notdef
void
nomemmsg(
	register char	*func,
	register int	count,
	register int	contflg,
	register int	lockflg)
{
	cmn_err(CE_NOTE,
		"%s - Insufficient memory to%s %d%s page%s - %s",
		func, (lockflg ? " lock" : " allocate"),
		count, (contflg ? " contiguous" : ""),
		(count == 1 ? "" : "s"),
		"system call failed");
}
#endif	/* unused code */

#ifdef notdef
/*
 * Warn that a system table is full.
 */
void
tablefull(char *tab)
{
	printf("%s: table is full\n", tab);
}
#endif 	/* unused code */

#ifdef notdef
/*
 * Hard error is the preface to plaintive error messages
 * about failing disk transfers.
 * XXX - dependent on BSD-style partition naming; should somehow arrange to use
 * d_print for this, or some other better way of handling this.
 */
void
harderr(struct buf *bp, char *cp)
{
	printf("%s%d%c: hard error sn%d ", cp,
	    dkunit(bp), 'a'+(getminor(bp->b_dev)&07), bp->b_blkno);
}
#endif	/* unused code */

#ifdef notdef
/*
 * prdev prints a warning message.
 * dev is a block special device argument.
 */
void
prdev(char *str, dev_t dev)
{
	register major_t maj;

	maj = getmajor(dev);
	if (maj >= devcnt) {
		cmn_err(CE_WARN, "%s on bad dev 0x%x\n", str, dev);
		return;
	}
	bdev_print(dev, str);
}
#endif	/* unused code */

#ifdef notdef
/*
 * Old-style drivers only
 * prcom prints a diagnostic from a device driver.
 * prt is device dependent print routine.
 */
void
prcom(int (*prt)(), register struct buf *bp, int er1, int er2)
{
	(*prt)(bp->b_dev, "\nDevice error");
	cmn_err(CE_NOTE, "bn = %D er = %o,%o\n", bp->b_blkno, er1, er2);
}
#endif	/* unused code */
