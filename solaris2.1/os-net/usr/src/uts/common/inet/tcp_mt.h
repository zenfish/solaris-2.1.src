/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_TCP_MT_
#define	_INET_TCP_MT_

#ifdef __cplusplus
extern "C" {
#endif

#define	OUTER_PERIMETER

#define	INETMT_CLOSE_LOCAL	tcp_close_local
#define	INETMT_OPEN_LOCAL	tcp_open_local
#define	INETMT_RPUT_LOCAL	tcp_rput_local
#define	INETMT_RSRV_LOCAL	tcp_rsrv_local
#define	INETMT_WPUT_LOCAL	tcp_wput_local
#define	INETMT_WSRV_LOCAL	tcp_wsrv_local

#define	INETMT_CLOSE		tcp_close
#define	INETMT_OPEN		tcp_open
#define	INETMT_RPUT		tcp_rput
#define	INETMT_RSRV		tcp_rsrv
#define	INETMT_WPUT		tcp_wput
#define	INETMT_WSRV		tcp_wsrv

#define	INETMT_RW_LOCK		tcp_rw_lock
#define	INETMT_LOCK_NAME	"TCP R/W Lock"

#define	INETMT_DP_MUTEX		tcp_dp_mutex
#define	INETMT_DP_LIST		tcp_dp_list
#define	INETMT_DP_LAST		tcp_dp_last

/* #define	INETMT_DEBUG_NAME	"tcp"	*/

#include <inet/inet_mt.h>

#define	tcp_close	tcp_close_local
#define	tcp_open	tcp_open_local
#ifndef OUTER_PERIMETER
#define	tcp_rput	tcp_rput_local
#define	tcp_wput	tcp_wput_local
#define	tcp_rsrv	tcp_rsrv_local
#define	tcp_wsrv	tcp_wsrv_local
#endif /* ! OUTER_PERIMETER */

#if defined(_KERNEL) && defined(__STDC__)

staticf	int	tcp_close(queue_t * q);
staticf	int	tcp_open(queue_t * q, dev_t * devp, int flag, int sflag,
			cred_t * credp);
staticf	void	tcp_rput(queue_t * q, mblk_t * mp);
staticf	void	tcp_rsrv(queue_t * q);
staticf	void	tcp_wput(queue_t * q, mblk_t * mp);
staticf	void	tcp_wsrv(queue_t * q);

#endif	/* defined(_KERNEL) && defined(__STDC__) */

#ifdef __cplusplus
}
#endif

#endif	/* _INET_TCP_MT_ */
