#ident	"@(#)hunt.c	1.12	92/07/14 SMI"	/* from UCB 4.7 6/25/83 */

#include "tip.h"

extern char *getremote();
extern int errno;

static	sigjmp_buf deadline;
static	int deadfl;

void
dead()
{

	deadfl = 1;
	siglongjmp(deadline, 1);
}

hunt(name)
	char *name;
{
	register char *cp;
	void (*f)();

	f = signal(SIGALRM, (sig_handler_t)dead);
	while (cp = getremote(name)) {
		deadfl = 0;
		uucplock = cp;
		if (mlock(uucplock) < 0) {
			delock(uucplock);
			continue;
		}
		/*
		 * Straight through call units, such as the BIZCOMP,
		 * VADIC and the DF, must indicate they're hardwired in
		 *  order to get an open file descriptor placed in FD.
		 * Otherwise, as for a DN-11, the open will have to
		 *  be done in the "open" routine.
		 */
		if (!HW)
			break;
		if (sigsetjmp(deadline, 1) == 0) {
			alarm(10);
			errno = 0;
			if ((FD = open(cp, O_RDWR)) < 0 && errno != EBUSY) {
				fprintf(stderr, "tip: ");
				perror(cp);
			}
		}
		alarm(0);
		if (!deadfl && FD >= 0) {
			ioctl(FD, TIOCEXCL, 0);
			ioctl(FD, TIOCHPCL, 0);
			signal(SIGALRM, f);
			return ((int)cp);
		}
		delock(uucplock);
	}
	signal(SIGALRM, f);
	return (deadfl ? -1 : (int)cp);
}
