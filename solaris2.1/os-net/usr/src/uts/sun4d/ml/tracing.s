/*
 * Copyright (c) 1992 Sun Microsystems, Inc.
 */

#pragma ident	"@(#)tracing.s	1.5	92/09/23 SMI"

#include <sys/asm_linkage.h>
#include <sys/machthread.h>
#include <sys/trap.h>
#include <sys/vtrace.h>
#if !defined(lint)
#include "assym.s"
#endif

#define	GET_HRTIME_LO32(lo32, scr1, scr2)

#ifdef	TRACE

/*
 * Provide a C callable interface to the tracing traps.
 */

#if defined(lint)

#include <sys/types.h>

/* ARGSUSED */
void trace_0(u_long)
{}
/* ARGSUSED */
void trace_1(u_long, u_long)
{}
/* ARGSUSED */
void trace_2(u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_3(u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_4(u_long, u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_5(u_long, u_long, u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_kthread_id(u_long)
{}

#else	/* lint */

	ENTRY_NP(trace_0)
	ta	ST_TRACE_0; retl; nop;
	SET_SIZE(trace_0)

	ENTRY_NP(trace_1)
	ta	ST_TRACE_1; retl; nop;
	SET_SIZE(trace_1)

	ENTRY_NP(trace_2)
	ta	ST_TRACE_2; retl; nop;
	SET_SIZE(trace_2)

	ENTRY_NP(trace_3)
	ta	ST_TRACE_3; retl; nop;
	SET_SIZE(trace_3)

	ENTRY_NP(trace_4)
	ta	ST_TRACE_4; retl; nop;
	SET_SIZE(trace_4)

	ENTRY_NP(trace_5)
	ta	ST_TRACE_5; retl; nop;
	SET_SIZE(trace_5)

	ENTRY_NP(trace_kthread_id)
	ta	ST_TRACE_KTHREAD_ID; retl; nop;
	SET_SIZE(trace_kthread_id)

/*
 * Fast traps to dump trace records.  Each uses only the trap window,
 * and leaves traps disabled.  They're all very similar, so we use macros
 * to generate the code.  All trace traps are entered with %l3 = CPU,
 * and %i0 = FTT2HEAD (fac, tag, event_info).
 */

#define	TRACE_TRAP_HANDLER_HEAD \
	GET_HRTIME_LO32(%l5, %l6, %l7);		/* %l5 = new hrtime */\
	ld	[%l3 + CPU_TRACE_HEAD], %l4;	/* %l4 = buffer head address */\
	ld	[%l3 + CPU_TRACE_HRTIME], %l6;	/* %l6 = old hrtime */\
	st	%l5, [%l3 + CPU_TRACE_HRTIME];	/* store new hrtime */\
	sub	%l5, %l6, %l5;			/* %l5 = time delta */\
	srl	%l5, 16, %l6;			/* %l6 != 0 if %l5 > 16 bits */\
	tst	%l6; \
	bz	1f;				/* time delta <= 16 bits */\
	andn	%i0, 0xff, %l6;			/* %l6 = header word */\
	sethi	%hi(FTT2HEAD (TR_FAC_TRACE, TR_ELAPSED_TIME, 0)), %l7; \
	st	%l7, [%l4 + TRACE_ETIME_HEAD];	/* 32-bit time delta header */\
	st	%l5, [%l4 + TRACE_ETIME_TIME];	/* 32-bit elasped time delta */\
	clr	%l5;				/* 16-bit delta becomes zero */\
	add	%l4, TRACE_ETIME_SIZE, %l4;	/* move head pointer */\
1:	or	%l6, %l5, %l7;			/* add time to event header */\
	st	%l7, [%l4];			/* store event header */

	.global	bytes2data	/* from vtrace.c */

#define	TRACE_TRAP_STORE_STRING(mask, maskreg, bufptr, strptr, scr1, scr2) \
	andcc	maskreg, mask, %g0;		/* Is this a string? */\
	bz	3f;				/* nope. */\
	clr	scr1;				/* index into string */\
	add	bufptr, 4, bufptr;		/* where the string goes */\
1:	cmp	scr1, VT_MAX_BYTES - 5;		/* max str length */\
	blu	2f;				/* not exceeded */\
	ldub	[strptr + scr1], scr2;		/* delay: get a character */\
	clr	scr2;				/* force a NULL */\
2:	stb	scr2, [bufptr + scr1];		/* write char to buffer */\
	tst	scr2;				/* is this a NULL? */\
	bnz	1b;				/* no, keep looping */\
	inc	scr1;				/* delay: increment index */\
	sub	bufptr, 4, bufptr;		/* where the header goes */\
	set	bytes2data, scr2;		/* data record array */\
	sll	scr1, 2, scr1;			/* convert to word index */\
	add	scr2, scr1, scr2;		/* add the index */\
	ld	[scr2], scr1;			/* scr1 = header word */\
	st	scr1, [bufptr];			/* store header word */\
	ld	[scr2 + 256*4], scr1;		/* length of this data rec */\
	add	bufptr, scr1, bufptr;		/* add len to bufptr */\
3:

#define	TRACE_TRAP_HANDLER_TAIL \
	ld	[%l3 + CPU_TRACE_WRAP], %l6;	/* %l6 = buffer wrap point */\
	cmp	%l4, %l6;			/* need to wrap? */\
	blu,a	9f;				/* if not, branch */\
	st	%l4, [%l3 + CPU_TRACE_HEAD];	/* delay: store new head */\
	set	FTT2HEAD (TR_FAC_TRACE, TR_PAD, 0), %l7; \
	ld	[%l3 + CPU_TRACE_END], %l6;	/* %l6 = buffer end */\
1:	add	%l4, 4, %l4;			/* move head pointer */\
	cmp	%l4, %l6;			/* are we done padding? */\
	blu	1b;				/* if not, do some more */\
	st	%l7, [%l4 - 4];			/* delay: write pad record */\
	ld	[%l3 + CPU_TRACE_START], %l4;	/* wrap around */\
	st	%l4, [%l3 + CPU_TRACE_HEAD];	/* store new head pointer */\
9:	jmp	%l2; \
	rett	%l2+4;

#define	TRACE_TRAP_TRACE(event_reg) \
	TRACE_PTR(%l5);				/* trap trace buffer head */\
	mov	%tbr, %l4; \
	st	%l4, [%l5 + TRAP_ENT_TBR];	/* tbr */\
	mov	%psr, %l4; \
	st	%l4, [%l5 + TRAP_ENT_PSR];	/* psr */\
	st	%l1, [%l5 + TRAP_ENT_PC];	/* return PC */\
	st	%fp, [%l5 + TRAP_ENT_SP];	/* stack pointer */\
	st	%g7, [%l5 + TRAP_ENT_G7];	/* thread pointer */\
	st	%l3, [%l5 + 0x18];		/* CPU pointer */\
	st	event_reg, [%l5 + 0x1c];	/* event being traced */\
	TRACE_NEXT(%l5, %l6, %l7);		/* set new trace pointer */

	ENTRY_NP(.trace_0)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	add	%l4, 4, %l4;
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_0)

	ENTRY_NP(.trace_1)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	st	%i1, [%l4 + 4];
	add	%l4, 8, %l4;
	TRACE_TRAP_STORE_STRING (VT_STRING_1, %i0, %l4, %i1, %l5, %l7);
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_1)

	ENTRY_NP(.trace_2)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	st	%i1, [%l4 + 4];
	st	%i2, [%l4 + 8];
	andcc	%i0, VT_STRING_MASK, %l5;	/* Are there any strings? */
	bz	5f;				/* nope. */
	add	%l4, 12, %l4;
	TRACE_TRAP_STORE_STRING (VT_STRING_1, %i0, %l4, %i1, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_2, %i0, %l4, %i2, %l5, %l7);
5:
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_2)

	ENTRY_NP(.trace_3)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	st	%i1, [%l4 + 4];
	st	%i2, [%l4 + 8];
	st	%i3, [%l4 + 12];
	andcc	%i0, VT_STRING_MASK, %l5;	/* Are there any strings? */
	bz	5f;				/* nope. */
	add	%l4, 16, %l4;
	TRACE_TRAP_STORE_STRING (VT_STRING_1, %i0, %l4, %i1, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_2, %i0, %l4, %i2, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_3, %i0, %l4, %i3, %l5, %l7);
5:
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_3)

	ENTRY_NP(.trace_4)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	st	%i1, [%l4 + 4];
	st	%i2, [%l4 + 8];
	st	%i3, [%l4 + 12];
	st	%i4, [%l4 + 16];
	andcc	%i0, VT_STRING_MASK, %l5;	/* Are there any strings? */
	bz	5f;				/* nope. */
	add	%l4, 20, %l4;
	TRACE_TRAP_STORE_STRING (VT_STRING_1, %i0, %l4, %i1, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_2, %i0, %l4, %i2, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_3, %i0, %l4, %i3, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_4, %i0, %l4, %i4, %l5, %l7);
5:
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_4)

	ENTRY_NP(.trace_5)
#ifdef	TRAPTRACE
	TRACE_TRAP_TRACE(%i0);
#endif	/* TRAPTRACE */
	TRACE_TRAP_HANDLER_HEAD;
	st	%i1, [%l4 + 4];
	st	%i2, [%l4 + 8];
	st	%i3, [%l4 + 12];
	st	%i4, [%l4 + 16];
	st	%i5, [%l4 + 20];
	andcc	%i0, VT_STRING_MASK, %l5;	/* Are there any strings? */
	bz	5f;				/* nope. */
	add	%l4, 24, %l4;
	TRACE_TRAP_STORE_STRING (VT_STRING_1, %i0, %l4, %i1, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_2, %i0, %l4, %i2, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_3, %i0, %l4, %i3, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_4, %i0, %l4, %i4, %l5, %l7);
	TRACE_TRAP_STORE_STRING (VT_STRING_5, %i0, %l4, %i5, %l5, %l7);
5:
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_5)

	ENTRY_NP(.trace_kthread_id)
#ifdef	TRAPTRACE
	set	FT2EVENT(TR_FAC_TRACE, TR_KTHREAD_ID), %l7;
	TRACE_TRAP_TRACE(%l7);
#endif	/* TRAPTRACE */
	ld	[%l3 + CPU_TRACE_EVENT_MAP], %l4;
	ldub	[%l4], %l4;
	tst	%l4;				/* is tracing active? */
	bz	9f;				/* no, exit */
	ld	[%l3 + CPU_TRACE_HEAD], %l4;	/* %l4 = buffer head address */
	set	FTT2HEAD (TR_FAC_TRACE, TR_KTHREAD_ID, 0), %l5;
	st	%l5, [%l4 + TRACE_KTHREAD_ID_HEAD];	/* kthread_id header */
	ld	[THREAD_REG + T_TID], %l5;
	st	%l5, [%l4 + TRACE_KTHREAD_ID_TID];	/* tid */
	ld	[THREAD_REG + T_PROCP], %l5;
	ld	[%l5 + P_PIDP], %l5;
	ld	[%l5 + PID_PIDID], %l5;
	st	%l5, [%l4 + TRACE_KTHREAD_ID_PID];	/* pid */
	add	%l4, TRACE_KTHREAD_ID_SIZE, %l4;
	TRACE_TRAP_HANDLER_TAIL;
	SET_SIZE(.trace_kthread_id)

#endif	/* lint */

#endif	/* TRACE */
