/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _SYS_PCB_H
#define	_SYS_PCB_H

#pragma ident	"@(#)pcb.h	1.15	92/07/14 SMI"

#include <sys/reg.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Sun software process control block
 */

#define	MAXWIN	12	/* max # of windows currently supported */
#define	MAXFPQ	16	/* max # of fpu queue entries currently supported */

/*
 * The system actually supports one more than the above number.
 * There is always one window reserved for trap handlers that
 * never has to be saved into the pcb struct.
 */

#ifndef _ASM
typedef struct pcb {
	struct	rwindow pcb_wbuf[MAXWIN]; /* user window save buffer */
	char	*pcb_spbuf[MAXWIN]; /* sp's for each wbuf */
	int	pcb_uwm;	/* user window mask */
	int	pcb_wbcnt;	/* number of saved windows in pcb_wbuf */
	struct	fpu pcb_fpu;	/* fpu state */
	struct	fq pcb_fpu_q[MAXFPQ]; /* fpu exception queue */
	int	pcb_flags;	/* various state flags */
	int	pcb_wocnt;	/* window overflow count */
	int	pcb_wucnt;	/* window underflow count */
	struct	rwindow pcb_xregs; /* locals+ins fetched/set via /proc */
	enum { XREGNONE = 0, XREGPRESENT, XREGMODIFIED }
		pcb_xregstat;		/* state of contents of pcb_xregs */
	enum { STEP_NONE = 0, STEP_REQUESTED, STEP_ACTIVE, STEP_WASACTIVE }
		pcb_step;		/* used while single-stepping */
	caddr_t	pcb_tracepc;		/* used while single-stepping */
	long	pcb_instr;		/* /proc: instruction at stop */
} pcb_t;
#endif /* ! _ASM */

/* pcb_flags */
#define	CLEAN_WINDOWS	0x1		/* keep user regs clean */
#define	FIX_ALIGNMENT	0x2		/* fix unaligned references */
#define	FP_TRAPPED	0x4		/* fp_traps call caused by fp queue */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_PCB_H */
