/*
 *	nis_local.h
 *
 * Manifest constants for the NIS+ client library.
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_local.h	1.3	92/07/14 SMI"

#define	MAX_LINKS	16
/* maximum number of links to follow before exiting */
#define	NIS_MAXLINKS	16
#define NIS_MAXSRCHLEN		2048
#define	NIS_MAXPATHDEPTH	128
#define NIS_MAXPATHLEN		8192
#ifndef NIS_MAXREPLICAS
#define	NIS_MAXREPLICAS		128
#endif
typedef u_char h_mask[NIS_MAXREPLICAS+1];

/* clock definitions */
#define	MAXCLOCKS 16
#define	CLOCK_SERVER 		0
#define	CLOCK_DB 		1
#define	CLOCK_CLIENT 		2
#define	CLOCK_CACHE 		3
#define	CLOCK_CACHE_SEARCH 	4
#define	CLOCK_CACHE_FINDDIR 	5
#define	CLOCK_SCRATCH		6

#ifndef TRUE
#define	TRUE 1
#define	FALSE 0
#endif

struct nis_tick_data {
	u_long	aticks,
		dticks,
		zticks,
		cticks;
};

#define UPD_TICKS(t,r) {t.aticks += r->aticks;\
			t.dticks += r->dticks;\
			t.zticks += r->zticks;\
			t.cticks += r->cticks;}
#define CLR_TICKS(t) {t.aticks = 0; \
			t.dticks = 0;\
			t.zticks = 0;\
			t.cticks = 0;}
#define RET_TICKS(t,r) {r->aticks = t.aticks; \
			r->dticks = t.dticks;\
			r->zticks = t.zticks;\
			r->cticks = t.cticks;}

/*
 * Manifest timeouts
 */

#define	SRV_IS_FREE		0
#define	SRV_TO_BE_FREED		1
#define	SRV_IN_USE		2
#define	SRV_INVALID		3

#define	NIS_PING_TIMEOUT 5		/* 5 second ping time out */
#define NIS_SEND_SIZE 2048
#define NIS_RECV_SIZE 2048
#define NIS_TCP_TIMEOUT 3600
#define NIS_UDP_TIMEOUT 120

/* timeout for dump/dumplog operations */
#define NIS_DUMPTIMEOUT	120

/* timeout of ping operations */
#define NIS_PINGTIMEOUT 1

/* timeout for finddirectory operations */
#define NIS_LOOKUP_TIMEOUT 30

/* timeout for finddirectory operations */
#define NIS_FINDTIMEOUT 30

/* timeout for statistics operations */
#define NIS_TAG_TIMEOUT 30

/* timeout for list/lookup operations */
#define NIS_READTIMEOUT 5

/* interval to sleep on during HARD_LOOKUPs */
#define NIS_HARDSLEEP 5

extern nis_result *__nis_make_binding(nis_result **, char *, directory_obj *, 
									int);
extern nis_result *__nis_core_lookup(ib_request *, u_long, int, void *,
				int (*)(nis_name, nis_object *, void *));
extern CLIENT	*__nis_get_server(directory_obj *, u_long);
extern void	 __nis_bad_server(CLIENT *);
extern enum clnt_stat __nis_cast(nis_server*, int, h_mask, int*, int);
