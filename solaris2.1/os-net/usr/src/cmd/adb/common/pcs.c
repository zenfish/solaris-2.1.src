/*
 * adb - process control
 */

#ident	"@(#)pcs.c	1.22	92/09/11 SMI"

#include "adb.h"
#include <sys/ptrace.h>

/* breakpoints */
struct	bkpt *bkpthead;

int	loopcnt;
int	ndebug;
int	savdot;

/* Generalized from the stuff previously used in the ":b" case of
 * subpcs() below.  With the invention of temp breakpoints, this
 * was put to more general use.
 */
struct bkpt *
get_bkpt(where)
	addr_t where;
{
	struct bkpt *bkptr;

	/* If there is one there all ready, clobber it. */
	bkptr = bkptlookup(where);
	if (bkptr)
		bkptr->flag = 0;

	/* Look for the first free entry on the list. */
	for (bkptr = bkpthead; bkptr; bkptr = bkptr->nxtbkpt)
		if (bkptr->flag == 0)
			break;

	/* If there wasn't one, get one and link it in the list. */
	if (bkptr == 0) {
		bkptr = (struct bkpt *)malloc(sizeof *bkptr);
		if (bkptr == 0)
			error("bkpt: no memory");
		bkptr->nxtbkpt = bkpthead;
		bkpthead = bkptr;
	}
#ifdef INSTR_ALIGN_MASK
	if (where & INSTR_ALIGN_MASK ) {
		error( BPT_ALIGN_ERROR );
	}
#endif INSTR_ALIGN_MASK
	bkptr->loc = where;		/* set the location */
	(void) readproc(bkptr->loc, (char *) &(bkptr->ins), SZBPT);
	return bkptr;
}

subpcs(modif)
	int modif;
{
	register int check;
	int execsig;
	int runmode;
	struct bkpt *bkptr;
	char *comptr;
	int i, line, hitbp = 0;
	char *m;
	struct stackpos pos;

	execsig = 0;
	loopcnt = count;
	switch (modif) {

#if 0
	case 'D':
		dot = filextopc(dot);
		if (dot == 0)
			error("don't know pc for that source line");
		/* fall into ... */
#endif
	case 'd':
		bkptr = bkptlookup(dot);
		if (bkptr == 0)
			error("no breakpoint set");
		bkptr->flag = 0;
		return;

	case 'z':			/* zap all breakpoints */
		for (bkptr = bkpthead; bkptr; bkptr = bkptr->nxtbkpt) {
			bkptr->flag = 0;
		}
		ndebug = 0;
		return;

#if 0
	case 'B':
		dot = filextopc(dot);
		if (dot == 0)
			error("don't know pc for that source line");
		/* fall into ... */
#endif
	case 'b':
		bkptr = get_bkpt(dot);
		bkptr->initcnt = bkptr->count = count;
		bkptr->flag = BKPTSET;
		check = MAXCOM-1;
		comptr = bkptr->comm;
		(void) rdc(); lp--;
		do
			*comptr++ = readchar();
		while (check-- && lastc != '\n');
		*comptr = 0; lp--;
		if (check)
			return;
		error("bkpt command too long");

#ifndef KADB
	case 'i':
	case 't':
		if (!hadaddress)
			error("which signal?");
		if (expv <= 0 || expv >=NSIG)
			error("signal number out of range");
		sigpass[expv] = modif == 'i';
		return;

	case 'l':
		if (!pid)
			error("no process");
		if (!hadaddress)
			error("no lwpid specified");
		(void) set_lwp(expv, pid);
		return;

	case 'k':
		if (pid == 0)
			error("no process");
		printf("%d: killed", pid);
		endpcs();
		return;

	case 'r':
		endpcs();
		setup();
		runmode = PTRACE_CONT;
		subtty();
		break;

	case 'A':                       /* attach process */
		if (pid)
			error("process already attached");
		if (!hadaddress)
			error("specify pid in current radix");
		if (ptrace(PTRACE_ATTACH, address) == -1)
			error("can't attach process");
		pid = address;
		bpwait(0);
		printf("process %d stopped at:\n", pid);
		printpc();
		userpc = dot;
		return;

	case 'R':                       /* release (detach) process */
		if (!pid)
			error("no process");
		if (ptrace(PTRACE_DETACH, pid, readreg(Reg_PC), SIGCONT) == -1)
			error("can't detach process");
		pid = 0;
		return;

#endif !KADB

#ifdef sparc
	case 'e':			/* execute instr. or routine */
		/* Look for an npc that does not immediately follow pc.
		 * If that's the case, then look to see if the immediately
		 * preceding instruction was a call.  If so, we're in the
		 * delay slot of a pending call we that want to skip.
		 */
		if ((userpc + 4 != readreg(Reg_NPC)) &&
			/* Is the preceding instruction a CALL? */
			(((bchkget(userpc - 4, ISP) >> 6)  == SR_CALL_OP) ||
			/* Or, is the preceding instruction a JMPL? */
			(((bchkget(userpc - 4, ISP) >> 6) == SR_FMT3a_OP) &&
			((bchkget(userpc - 3, ISP) >> 2) == SR_JUMP_OP)))) {
			/* If there isn't a breakpoint there all ready */
			if (!bkptlookup(userpc + 4)) {
	       			bkptr = get_bkpt(userpc + 4);
				bkptr->flag = BKPT_TEMP;
				bkptr->count = bkptr->initcnt = 1;
				bkptr->comm[0] = '\n';
				bkptr->comm[1] = '\0';
			}
			goto colon_c;
		}
		else
			modif = 's';	/* Behave as though it's ":s" */
		/* FALL THROUGH */
#endif sparc

	case 's':
	case 'S':
		if (pid) {
			execsig = getsig(signo);
		} else {
			setup();
			loopcnt--;
		}
		runmode = PTRACE_SINGLESTEP;
#if 0
		if (modif == 's')
			break;
		if ((pctofilex(userpc), filex) == 0)
			break;
		subtty();
		for (i = loopcnt; i > 0; i--) {
			line = (pctofilex(userpc), filex);
			if (line == 0)
				break;
			do {
				loopcnt = 1;
				if (runpcs(runmode, execsig)) {
					hitbp = 1;
					break;
				}
				if (interrupted)
					break;
			} while ((pctofilex(userpc), filex) == line);
			loopcnt = 0;
		}
#endif
		break;

	case 'u':			/* Continue to end of routine */
		stacktop(&pos);
#ifdef	sparc
		savdot = pos.k_caller + 8;
#else	/* sparc */
		savdot = get(pos.k_fp + FR_SAVPC, DSP);
#endif	/* sparc */
		bkptr = get_bkpt(savdot);
		bkptr->flag = BKPT_TEMP;
		/* Associate this breakpoint with the caller's fp/sp. */
		/*bkptr->count = pos.k_fp;*/
		bkptr->initcnt = 1;
		bkptr->comm[0] = '\n';
		bkptr->comm[1] = '\0';
		/* Fall through */

	case 'c':
	colon_c:
		if (pid == 0)
			error("no process");
		runmode = PTRACE_CONT;
		execsig = getsig(signo);
		subtty();
		break;

	default:
		error("bad modifier");
	}

	if (hitbp || (loopcnt > 0 && runpcs(runmode, execsig)))
		m = "breakpoint%16t";
	else
		m = "stopped at%16t";
	adbtty();
	printf(m);
	delbp();
	printpc();
}
