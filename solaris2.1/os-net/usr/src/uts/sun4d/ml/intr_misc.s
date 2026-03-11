/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)intr_misc.s	1.24	92/10/01 SMI"

#if defined(lint)
#include <sys/types.h>
#endif

#include <sys/asm_linkage.h>

/*
 * SBus interrupt level for corresponding SPARC level (SPARC -> SBus)
 * It's subtle; we approximate the inverse of SBus -> SPARC
 */

#if defined(lint)

/* ARGSUSED */
int
intr_sbus_level(int sparc_level)
{ return (0); }

#else	/* lint */

/*
 * int
 * intr_sbus_level(sparc_level)
 *	int sparc_level;
 * {
 *	return ((sparc_level + 1) >> 1);
 * }
 */
	ENTRY(intr_sbus_level)
	inc	%o0
	retl
	sra	%o0, 1, %o0			! delay slot
	SET_SIZE(intr_sbus_level)

#endif	/* lint */

/*
 * SPARC Trap Enable/Disable
 */
#include <sys/psw.h>
#define	PSR_DISABLE	0xA6		/* ref - locore.s */

#if defined(lint)

u_int
disable_traps(void)
{ return (0); }

/* ARGSUSED */
void
enable_traps(u_int psr_value)
{}

#else	/* lint */

	ENTRY(enable_traps)
	.volatile
	wr	%o0, %psr		/* delay slot */
	nop
	nop
	retl
	nop
	.nonvolatile
	SET_SIZE(enable_traps)

	ENTRY(disable_traps)
	rd	%psr, %o0		/* old value (maybe)		*/
	andcc	%o0, PSR_ET, %g0	/* already disabled?		*/
	bnz,a	1f			/* enabled, don't annul		*/
	.volatile
	ta	PSR_DISABLE		/* delay slot			*/
	.nonvolatile
	retl				/* fast case, already disabled	*/
	nop				/* delay slot			*/
1:	and	%o0, PSR_PS, %o2	/* old previous bit (don't lose it) */
	rd	%psr, %o0		/* new value (w/ET=0, PS=1)	*/
	or	%o0, %o2, %o0		/* restore PSR_PS from before trap */
	retl				/* slow case, traps had been enabled */
	or	%o0, PSR_ET, %o0	/* delay slot, ET=1		*/
	SET_SIZE(disable_traps)

#endif	/* lint */

/*
 * BW Timer routines
 */
#define	ASI_BW		0x2f
#define	BW_BASE		0xe0000000	/* CSR */
#define	BW_LOCALBASE	0xfff00000
#define	BW_CONTROL	0x1000

#if defined(lint)

int
intr_bw_cntrl_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bw_cntrl_get)
	set	BW_LOCALBASE+BW_CONTROL, %o0
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_bw_cntrl_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_bw_cntrl_set(int value)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bw_cntrl_set)
	set	BW_LOCALBASE+BW_CONTROL, %o1
	retl
	sta	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_bw_cntrl_set)

#endif	/* lint */

#define	BW_PRESCALER	0x10c0

#if defined(lint)

int
intr_prescaler_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_prescaler_get)
	set	BW_LOCALBASE+BW_PRESCALER, %o0
	retl
	lduha	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_prescaler_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_prescaler_set(int value)
{ return (0); }

#else	/* lint */

	ENTRY(intr_prescaler_set)
	set	BW_LOCALBASE+BW_PRESCALER, %o1
	retl
	stha	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_prescaler_set)

#endif	/* lint */

#define	PROF_LIMIT	0x2000
#define	PROF_NDLIMIT	0x2008
#define	PROF_CONTROL	0x200c

#if defined(lint)

int
intr_prof_getlimit(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_prof_getlimit)
	set	BW_LOCALBASE+PROF_LIMIT, %o0
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_prof_getlimit)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_prof_setlimit(int value)
{ return (0); }

#else	/* lint */

	ENTRY(intr_prof_setlimit)
	set	BW_LOCALBASE+PROF_LIMIT, %o1
	retl
	sta	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_prof_setlimit)

#endif	/* lint */

#if defined(lint)

int
intr_prof_getndlimit(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_prof_getndlimit)
	set	BW_LOCALBASE+PROF_NDLIMIT, %o0
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_prof_getndlimit)

#endif	/* lint */

#define	BWB_LOCALBASE	(BW_LOCALBASE + (1 << 8))

#if defined(lint)

int
intr_bwb_cntrl_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bwb_cntrl_get)
	set	BWB_LOCALBASE+BW_CONTROL, %o0	/* temporary - xdbus #1 */
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_bwb_cntrl_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_bwb_cntrl_set(int value)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bwb_cntrl_set)
	set	BWB_LOCALBASE+BW_CONTROL, %o1	/* temporary - xdbus #1 */
	retl
	sta	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_bwb_cntrl_set)

#endif	/* lint */

#if defined(lint)

longlong_t
intr_usertimer_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_usertimer_get)
	set	BWB_LOCALBASE+PROF_LIMIT, %o0	/* temporary - xdbus #1 */
	retl
	ldda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_usertimer_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_usertimer_set(longlong_t count)
{}

#else	/* lint */

	ENTRY(intr_usertimer_set)
	set	BWB_LOCALBASE+PROF_LIMIT, %o2	/* temporary - xdbus #1 */
	retl
	stda	%o0, [%o2]ASI_BW		! delay slot
	SET_SIZE(intr_usertimer_set)

#endif	/* lint */

#if defined(lint)

u_int
intr_usercntrl_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_usercntrl_get)
	set	BWB_LOCALBASE+PROF_CONTROL, %o0	/* temporary - xdbus #1 */
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_usercntrl_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_usercntrl_set(int cntrl)
{}

#else	/* lint */

	ENTRY(intr_usercntrl_set)
	set	BWB_LOCALBASE+PROF_CONTROL, %o1	/* temporary - xdbus #1 */
	retl
	sta	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_usercntrl_set)

#endif	/* lint */

#define	TICK_LIMIT	0x3000
#define	TICK_NDLIMIT	0x3008

#if defined(lint)

int
intr_tick_getlimit(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_tick_getlimit)
	set	BW_LOCALBASE+TICK_LIMIT, %o0
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_tick_getlimit)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_tick_setlimit(int value)
{ return (0); }

#else	/* lint */

	ENTRY(intr_tick_setlimit)
	set	BW_LOCALBASE+TICK_LIMIT, %o1
	retl
	sta	%o0, [%o1]ASI_BW		! delay slot
	SET_SIZE(intr_tick_setlimit)

#endif	/* lint */

#if defined(lint)

int
intr_tick_getndlimit(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_tick_getndlimit)
	set	BW_LOCALBASE+TICK_NDLIMIT, %o0
	retl
	lda	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_tick_getndlimit)

#endif	/* lint */

/*
 * BW Interrupt Table routines
 * Set of SBusses requesting service at this level.
 */
#define	INTR_TABLE	0x1040
#define	INTR_TBL_CLEAR	0x1080

#if defined(lint)

/* ARGSUSED */
int
intr_clear_table(int sbus_level, int mask)
{ return (0); }

#else	/* lint */

	ENTRY(intr_clear_table)
	set	BW_LOCALBASE+INTR_TBL_CLEAR, %o2	! %o2 = temporary
	sll	%o0, 3, %o0			! table[sbus_level].low
	or	%o2, %o0, %o0			! add/or either will do
	retl
	stha	%o1, [%o0]ASI_BW		! delay slot
	SET_SIZE(intr_clear_table)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_get_table(int sbus_level)
{ return (0); }

#else	/* lint */

	ENTRY(intr_get_table)
	set	BW_LOCALBASE+INTR_TABLE, %o1	! %o1 = temporary
	sll	%o0, 3, %o0			! table[sbus_level].low
	or	%o1, %o0, %o0			! add/or either will do
	retl
	lduha	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_get_table)

#endif	/* lint */

/*
 * Interrupt Table routines for Bus Watcher on XDBus 1
 * Only MHQ's on XDBus register interrupts here
 */

#if defined(lint)

/* ARGSUSED */
int
intr_clear_table_bwb(int sbus_level, int mask)
{ return (0); }

#else	/* lint */

	ENTRY(intr_clear_table_bwb)
	set	BWB_LOCALBASE+INTR_TBL_CLEAR, %o2	! %o2 = temporary
	sll	%o0, 3, %o0			! table[sbus_level].low
	or	%o2, %o0, %o0			! add/or either will do
	retl
	stha	%o1, [%o0]ASI_BW		! delay slot
	SET_SIZE(intr_clear_table_bwb)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
intr_get_table_bwb(int sbus_level)
{ return (0); }

#else	/* lint */

	ENTRY(intr_get_table_bwb)
	set	BWB_LOCALBASE+INTR_TABLE, %o1	! %o1 = temporary
	sll	%o0, 3, %o0			! table[sbus_level].low
	or	%o1, %o0, %o0			! add/or either will do
	retl
	lduha	[%o0]ASI_BW, %o0		! delay slot
	SET_SIZE(intr_get_table_bwb)

#endif	/* lint */

/*
 * CC Interrupt Mask routines
 */
#define	ASI_CC		0x02
#define	CC_BASE		0x01f00000	/* ASI-02 */
#define	INTR_MASK	0x506		/* card16 - OFF_CC_INTR_MASK */

#if defined(lint)

/* ARGSUSED */
void
intr_set_mask(int mask)
{}

#else	/* lint */

	ENTRY(intr_set_mask)
	set	CC_BASE+INTR_MASK, %o1		! %o1 = temporary
	retl
	stha	%o0, [%o1]ASI_CC		! delay slot
	SET_SIZE(intr_set_mask)

#endif	/* lint */

#if defined(lint)

int
intr_get_mask(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_get_mask)
	set	CC_BASE+INTR_MASK, %o0
	retl
	lduha	[%o0]ASI_CC, %o0		! delay slot
	SET_SIZE(intr_get_mask)

#endif	/* lint */

/*
 * CC Interrupt Pending/Clear routines
 */
#define	INTR_PEND	0x406	/* card16 - OFF_CC_INTR_PENDING */
#define	INTR_CLEAR	0x606	/* card16 - OFF_CC_INTR_PENDING_CLEAR */

#if defined(lint)

/* ARGSUSED */
int
intr_clear_pend(int level)
{ return (0); }

#else	/* lint */

	ENTRY(intr_clear_pend)
	set	1, %o1				! %o1 = temporary
	sll	%o1, %o0, %o0			! set bit[level]
	set	CC_BASE+INTR_CLEAR, %o1		! %o1 = temporary
	retl
	stha	%o0, [%o1]ASI_CC		! delay slot
	SET_SIZE(intr_clear_pend)

#endif	/* lint */

#if defined(lint)

int
intr_get_pend(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_get_pend)
	set	CC_BASE+INTR_PEND, %o0		! %o0 = temporary
	retl
	lduha	[%o0]ASI_CC, %o0		! delay slot
	SET_SIZE(intr_get_pend)

#endif	/* lint */

/*
 * Interprocessor interrupts
 */
#define	INTR_GEN	0x704	/* card32 - OFF_CC_INTR_GEN_ASI2 */

#if defined(lint)

/* ARGSUSED */
void
intr_igr_set(u_int value)
{}

#else	/* lint */

	ENTRY(intr_igr_set)
	set	CC_BASE+INTR_GEN, %o1		! %o1 = temporary
	retl
	sta	%o0, [%o1]ASI_CC		! delay slot
	SET_SIZE(intr_igr_set)

#endif	/* lint */

/*
 * Cache Controller Control
 */
#define	CC_CNTRL	0xa04	/* card32 - OFF_CC_ERROR */

#if defined(lint)

u_int
intr_mxcc_cntrl_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_mxcc_cntrl_get)
	set	CC_BASE+CC_CNTRL, %o0
	retl
	lda	[%o0]ASI_CC, %o0		! delay slot
	SET_SIZE(intr_mxcc_cntrl_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_mxcc_cntrl_set(u_int value)
{}

#else	/* lint */

	ENTRY(intr_mxcc_cntrl_set)
	set	CC_BASE+CC_CNTRL, %o1		! %o1 = temporary
	retl
	sta	%o0, [%o1]ASI_CC		! delay slot
	SET_SIZE(intr_mxcc_cntrl_set)

#endif	/* lint */

/*
 * Cache Controller Error routines
 */
#define	CC_ERROR	0xe00	/* card64 - OFF_CC_ERROR */

#if defined(lint)

longlong_t
intr_get_error(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_get_error)
	set	CC_BASE+CC_ERROR, %o0
	retl
	ldda	[%o0]ASI_CC, %o0		! delay slot
	SET_SIZE(intr_get_error)

#endif	/* lint */

/*
 * SuperSPARC MMU Control
 */
#define	ASI_VIK		0x04
#define	VIK_MCNTL	(0x00 << 8)

#if defined(lint)

u_int
intr_vik_mcntl_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_vik_mcntl_get)
	set	VIK_MCNTL, %o0
	retl
	lda	[%o0]ASI_VIK, %o0		! delay slot
	SET_SIZE(intr_vik_mcntl_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_vik_mcntl_set(u_int value)
{}

#else	/* lint */

	ENTRY(intr_vik_mcntl_set)
	set	VIK_MCNTL, %o1		! %o1 = temporary
	retl
	sta	%o0, [%o1]ASI_VIK		! delay slot
	SET_SIZE(intr_vik_mcntl_set)

#endif	/* lint */

/*
 * SuperSPARC Breakpoint ACTION
 */
#define	ASI_BKPT	0x4c
#define	VIK_ACTION	(0x00 << 8)

#if defined(lint)

u_int
intr_vik_action_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_vik_action_get)
	set	VIK_ACTION, %o0
	retl
	lda	[%o0]ASI_BKPT, %o0		! delay slot
	SET_SIZE(intr_vik_action_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_vik_action_set(u_int value)
{}

#else	/* lint */

	ENTRY(intr_vik_action_set)
	set	VIK_ACTION, %o1		! %o1 = temporary
	retl
	sta	%o0, [%o1]ASI_BKPT		! delay slot
	SET_SIZE(intr_vik_action_set)

#endif	/* lint */

/*
 * BootBus routines
 */
#define	ASI_BB		0x2f
#define	BB_BASE		0x00000000	/* ECSR */
#define	BB_LOCALBASE	0xf0000000

#if	(BOARD_VERSION == 0x00)
#define	XOFF_SLOWBUS_LED	0x18
#endif

#if	(BOARD_VERSION == 0x04)
#define	XOFF_SLOWBUS_LED	0x2e
#endif

#if defined(lint)

int
intr_bb_led_get(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bb_led_get)
	set	BB_LOCALBASE+(XOFF_SLOWBUS_LED << 16), %o0
	retl
	lduba	[%o0]ASI_BB, %o0		! delay slot
	SET_SIZE(intr_bb_led_get)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_bb_led_set(int value)
{}

#else	/* lint */

	ENTRY(intr_bb_led_set)
	set	BB_LOCALBASE+(XOFF_SLOWBUS_LED << 16), %o1
	retl
	stba	%o0, [%o1]ASI_BB		! delay slot
	SET_SIZE(intr_bb_led_set)

#endif	/* lint */

#define	XOFF_FASTBUS_SEMA	0x1a
#define	SEMA_0_STATUS		0x04

#if defined(lint)

int
intr_bb_sema_status(void)
{ return (0); }

#else	/* lint */

	ENTRY(intr_bb_sema_status)
	set	BB_LOCALBASE+(XOFF_FASTBUS_SEMA<< 16)+SEMA_0_STATUS, %o0
	retl
	lduba	[%o0]ASI_BB, %o0		! delay slot
	SET_SIZE(intr_bb_sema_status)

#endif	/* lint */

/*
 * Service SBusses which have interrupt requests pending
 */
#define	ECSR_SHIFT	24
#define	SBI_BASE	0x02800000	/* ECSR (0x[0-d]2) */

#if defined(lint)

/*
 * WARNING - This function depends upon POST's definition of device_id's.
 *	Perhaps we should have OBP/autoconf define this?
 *	We can't do something simple - we need swap & want performance
 */

/* ARGSUSED */
int
intr_sbusses_devicebase(table_bit_number)
{ return (0); }

#else	/* lint */

	ENTRY(intr_sbusses_devicebase)
	sll	%o0, 28, %o0		! allow for unit#
	sethi	%hi(SBI_BASE), %o1	! need to or-in device_id
	retl				!
	or	%o0, %o1, %o0		! delay slot
	SET_SIZE(intr_sbusses_devicebase)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_sbusses_scan(mask)
{}

#else	/* lint */

	ENTRY(intr_sbusses_scan)
	! %l5 - temporary, about to get smashed by SBINTR
	mov	%o7, %l5		! leaf routine (almost)
	mov	%o0, %o1		! we smash this device list
!	mov	0xf, %o0		! take mask - all slots,
!	sll	%o0, (LEVEL << 2), %o0	! for this level only.
!	call	intr_sbi_take		! atomicly take responsibility
!	clr	%o1			! delay slot - device
	call	intr_sbi_release	! squelch all levels, slots
	clr	%o1			! delay slot - device
	mov	%l5, %o7		! leaf routine (almost)
	retl				!
	nop				! delay slot
	SET_SIZE(intr_sbusses_scan)

#endif	/* lint */

/*
 * SBI Interrupt State routines
 */
#define	ASI_SBI 0x2f
#define	INTR_STATE	0x30

#if defined(lint)

/* ARGSUSED */
int
intr_sbi_take(mask, device_id)
{ return (0); }

#else	/* lint */

	ENTRY(intr_sbi_take)
	set	SBI_BASE+INTR_STATE, %o2
	sll	%o1, ECSR_SHIFT, %o1		! device_id qualifier
	or	%o1, %o2, %o1			! ECSR address
	retl
	swapa	[%o1]ASI_SBI, %o0		! delay slot
	SET_SIZE(intr_sbi_take)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_sbi_release(mask, device_id)
{}

#else	/* lint */

	ENTRY(intr_sbi_release)
	set	SBI_BASE+INTR_STATE, %o2
	sll	%o1, ECSR_SHIFT, %o1		! device_id qualifier
	or	%o1, %o2, %o1			! ECSR address
	retl
	sta	%o0, [%o1]ASI_SBI		! delay slot
	SET_SIZE(intr_sbi_release)

#endif	/* lint */

/*
 * SBI Interrupt Target routines
 */
#define	INTR_TARGET	0x34

#if defined(lint)

/* ARGSUSED */
void
intr_set_target(device_id, target_id)
{}

#else	/* lint */

	ENTRY(intr_set_target)
	set	SBI_BASE+INTR_TARGET, %o2	! %o2 = temporary
	sll	%o0, ECSR_SHIFT, %o0		! device_id qualifier
	or	%o0, %o2, %o0			! ECSR address
	retl
	sta	%o1, [%o0]ASI_SBI		! delay slot
	SET_SIZE(intr_set_target)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
intr_backdoor_set(u_int *addr, u_int value)
{}

#else	/* lint */

	ENTRY(intr_backdoor_set)
	retl
	sta	%o1, [%o0]0x2f
	SET_SIZE(intr_backdoor_set)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
u_int
intr_backdoor_get(u_int *addr)
{ return (0); }

#else	/* lint */

	ENTRY(intr_backdoor_get)
	retl
	lda	[%o0]0x2f, %o0
	SET_SIZE(intr_backdoor_get)

#endif	/* lint */
