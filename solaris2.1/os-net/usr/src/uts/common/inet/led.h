/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _INET_LED_H
#define	_INET_LED_H

#pragma ident	"@(#)led.h	1.9	92/07/14 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

#define	UNIX5_3
#define	SYS5

#ifndef BIG_ENDIAN
#define	BIG_ENDIAN
#endif

/* After a server forks, should the child or the parent go back to listen
 * for new requests ?  If this is set, the parent does the work and the child
 * listens.  This assumes that ignoring SIGCLD will allow the parent to
 * ignore the child and not need to do any waits or other cleanup.
 */
#define	PARENT_WORKS_AFTER_FORK

/* Maximum buffer size that should be placed on the stack (local variables) */
#define	MAX_STACK_BUF	512
#define	TLI_STACK_BUF_SIZE	MAX_STACK_BUF

#define	U8(x)		((unsigned char)(x))
#define	LONG_SIGN_BIT	(0x80000000L)

/* Convert milliseconds to clock ticks and vice versa.  Obviously dependent
** on the system clock rate */
#define	MS_TO_TICKS(ms)		((unsigned long)(ms) / 10)
#define	TICKS_TO_MS(ticks)	((unsigned long)(ticks) * 10)
#define	LBOLT_TO_MS(val)	TICKS_TO_MS(val)

typedef short		i16;
typedef int		i32;
typedef	unsigned char	u8;
typedef	unsigned short	u16;
typedef unsigned int	u32;

typedef	unsigned char	* DP;
typedef	char		* IDP;
typedef	struct msgb	* MBLKP;
typedef	struct msgb	** MBLKPP;
typedef int		* ERRP;
typedef	char		* USERP;

#include <sys/types.h>

/* Used only for debugging to find the caller of a function, not required */
#ifndef	RET_ADDR
#define	RET_ADDR(addr_of_first_arg)	(((pfi_t *)addr_of_first_arg)[-1])
#endif

#define	OK_16PTR(p)	(!((u32)(p) & 0x1))
#define	OK_32PTR(p)	(!((u32)(p) & 0x3))

#define	noshare

#define	stream_open	open
#define	stream_close	close
#define	stream_ioctl	ioctl
#define	stream_read	read
#define	stream_write	write
#define	stream_poll	poll

#define	T_FEEDBACK_REQ	30	/* Additional TPI request for Mentat TLI */

#ifdef	staticf
#undef	staticf
#endif
#define	staticf

#define	MI_T_CURRENT	0x100

#ifdef _KERNEL

#include <sys/param.h>

#include <sys/errno.h>

#include <sys/time.h>
#define	time_in_secs	time

#define	SVR4_STYLE	1

#define	RES_INIT(res)							\
	{ 								\
		int _res_savpri = spl5(); (res)->res_acqcnt = 0; 	\
		(res)->res_critical = spl5(); splx(_res_savpri); 	\
	}
#define	RES_ACQ(res)							\
	{ 								\
		int _res_savpri = spl5(); 				\
		if ((res)->res_acqcnt++ == 0) 				\
			(res)->res_savpri = _res_savpri; 		\
	}
#define	RES_REL(res) {if (--(res)->res_acqcnt == 0) splx((res)->res_savpri); }
#define	RES_WAS_CRITICAL(res)	((res)->res_savpri == (res)->res_critical)
#define	RES_ACQ_INLINE(res)	RES_ACQ(res)
#define	RES_REL_INLINE(res)	RES_REL(res)

typedef	struct res_s {
	int	res_acqcnt;
	int	res_savpri;
	int	res_critical;
} RES;
#define	SPLDECL		int	_savflags;
#define	SPLSTR		(_savflags = spl5())
#define	SPLX		splx(_savflags)

#define	globaldef
#define	globalref	extern

#define	NATIVE_ALLOC
#define	NATIVE_ALLOC_KMEM

/* #define	MI_HRTIMING */
#ifdef	MI_HRTIMING
#include <sys/time.h>
typedef	struct mi_hrt_s {
	hrtime_t hrt_time;	/* Local form of high res timer. */
	int	hrt_opcnt;	/* Number of operations timed. */
	int	hrt_inccnt;	/* Number of INCREMENT operations performed. */
	int	hrt_inccost;	/* Cost per INCREMENT (in usecs). */
} mi_hrt_t;
/* The _MI_HRT macros are only intended to be used here. */
#define	MI_HRT_DCL(t)			mi_hrt_t t;
#define	MI_HRT_CLEAR(t)			{ (t).hrt_time = 0;		\
					(t).hrt_opcnt = 0;		\
					(t).hrt_inccnt = 0;		\
					(t).hrt_inccost = 0; }
#define	MI_HRT_SET(t)			(t).hrt_time = gethrtime();
#define	_MI_HRT_ASSIGN(to, from)	(to).hrt_time = (from).hrt_time
#define	_MI_HRT_ADD(res, a1, a2)	hrtadd(&((res).hrt_time),	\
						&((a1).hrt_time),	\
						&((a2).hrt_time))
#define	_MI_HRT_SUB(res, a1, a2)	hrtsub(&((res).hrt_time),	\
						&((a1).hrt_time),	\
						&((a2).hrt_time))
#define	MI_HRT_IS_SET(t)		((int)(t).hrt_time != 0)
/*
 * Store the average number of usecs per operation in u based on the time
 * accumulated in t.  Calibrate the cost per increment if it hasn't already
 * been done.
 */
#define	MI_HRT_TO_USECS(t, u)						\
		{							\
		if ((t).hrt_inccost == 0) {				\
			int	_i1;					\
			MI_HRT_DCL(_tmp)				\
			MI_HRT_DCL(_cost)				\
			MI_HRT_CLEAR(_tmp);				\
			MI_HRT_CLEAR(_cost);				\
			MI_HRT_SET(_cost);				\
/*CSTYLED*/								\
			for (_i1 = 1000; --_i1; ) {			\
				MI_HRT_SET(_tmp);			\
				MI_HRT_INCREMENT(_tmp, _cost, 0);	\
			}						\
			MI_HRT_SET(_tmp);				\
			MI_HRT_CLEAR(_tmp);				\
			MI_HRT_INCREMENT(_tmp, _cost, 0);		\
			(t).hrt_inccost = (int)_tmp.hrt_time / 1000;	\
		}							\
		u = (t).hrt_opcnt ?					\
			(((int)((t).hrt_time) - ((t).hrt_inccost *	\
				(t).hrt_inccnt)) / ((t).hrt_opcnt))	\
			: 0;						\
		}
#define	MI_HRT_OPS(t)			(t).hrt_opcnt
#define	MI_HRT_OHD(t)			((t).hrt_inccnt * (t).hrt_inccost)
/* Accumulate statistics from a finished timer into a global one. */
#define	MI_HRT_ACCUMULATE(into, from)				\
		{ MI_HRT_DCL(_tmptime)				\
		_MI_HRT_ADD(_tmptime, into, from);		\
		_MI_HRT_ASSIGN(into, _tmptime);			\
		(into).hrt_opcnt += (from).hrt_opcnt;		\
		(into).hrt_inccnt += (from).hrt_inccnt; }
/* Increment a local timer by the current time minus the start time. */
#define	MI_HRT_INCREMENT(into, start, inc)			\
		{ MI_HRT_DCL(_tmp1) MI_HRT_DCL(_tmp2)		\
		MI_HRT_SET(_tmp1);				\
		_MI_HRT_SUB(_tmp2, _tmp1, start);		\
		_MI_HRT_ADD(_tmp1, into, _tmp2);		\
		_MI_HRT_ASSIGN(into, _tmp1);			\
		(into).hrt_opcnt += inc;			\
		(into).hrt_inccnt += 1; }
#else	/* MI_HRTIMING */
#define	MI_HRT_DCL(t)			/* */
#define	MI_HRT_CLEAR(t)			/* */
#define	MI_HRT_SET(t)			/* */
#define	MI_HRT_IS_SET(t)		false
#define	MI_HRT_ACCUMULATE(into, from)	/* */
#define	MI_HRT_INCREMENT(to, from, inc)	/* */
#endif	/* MI_HRTIMING */

/* #define	SYNC_CHK	*/
#ifdef	SYNC_CHK
#define	SYNC_CHK_DCL		boolean_t _sync_chk;
#define	SYNC_CHK_IN(ptr, str)						\
	if (ptr->_sync_chk)						\
		mi_panic("Sync Chk: %s: not alone! 0x%x\n", str, ptr);	\
	ptr->_sync_chk = true;
#define	SYNC_CHK_OUT(ptr, str)						\
	if (ptr) {							\
		if (!ptr->_sync_chk)					\
			mi_panic("Sync Chk: %s: not in! 0x%x\n", str, ptr); \
		ptr->_sync_chk = false;				\
	}
#else
#define	SYNC_CHK_DCL			/* */
#define	SYNC_CHK_IN(ptr, str)		/* */
#define	SYNC_CHK_OUT(ptr, str)		/* */
#endif	/* SYNC_CHK */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _INET_LED_H */
