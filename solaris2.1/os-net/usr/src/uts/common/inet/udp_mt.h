/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_UDP_MT_
#define	_INET_UDP_MT_

#ifdef __cplusplus
extern "C" {
#endif

#define	OUTER_PERIMETER

#define	INETMT_CLOSE_LOCAL	udp_close_local
#define	INETMT_OPEN_LOCAL	udp_open_local
#define	INETMT_RPUT_LOCAL	udp_rput_local
#define	INETMT_WPUT_LOCAL	udp_wput_local

#define	INETMT_CLOSE		udp_close
#define	INETMT_OPEN		udp_open
#define	INETMT_RPUT		udp_rput
#define	INETMT_WPUT		udp_wput

#define	INETMT_RW_LOCK		udp_rw_lock
#define	INETMT_LOCK_NAME	"UDP R/W Lock"

#define	INETMT_DP_MUTEX		udp_dp_mutex
#define	INETMT_DP_LIST		udp_dp_list
#define	INETMT_DP_LAST		udp_dp_last

/* #define	INETMT_DEBUG_NAME	"udp"	*/

#include <inet/inet_mt.h>

#define	udp_close	udp_close_local
#define	udp_open	udp_open_local
#ifndef OUTER_PERIMETER
#define	udp_rput	udp_rput_local
#define	udp_wput	udp_wput_local
#endif /* ! OUTER_PERIMETER */

#if defined(_KERNEL) && defined(__STDC__)

staticf	int	udp_close(queue_t * q);
staticf	int	udp_open(queue_t * q, dev_t * devp, int flag, int sflag,
			cred_t * credp);
staticf	void	udp_rput(queue_t * q, mblk_t * mp);
staticf	void	udp_wput(queue_t * q, mblk_t * mp);

#endif	/* defined(_KERNEL) && defined(__STDC__) */

#ifdef __cplusplus
extern "C" {
#endif

#endif	/* _INET_UDP_MT_ */
