/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_IP_MT_
#define	_INET_IP_MT_

#ifdef __cplusplus
extern "C"{
#endif

#define	OUTER_PERIMETER

#define	INETMT_CLOSE_LOCAL	ip_close_local_
#define	INETMT_OPEN_LOCAL	ip_open_local_
#define	INETMT_RPUT_LOCAL	ip_rput_local_
#define	INETMT_RSRV_LOCAL	ip_rsrv_local_
#define	INETMT_WPUT_LOCAL	ip_wput_local_

#define	INETMT_CLOSE		ip_close
#define	INETMT_OPEN		ip_open
#define	INETMT_RPUT		ip_rput
#define	INETMT_RSRV		ip_rsrv
#define	INETMT_WPUT		ip_wput

#define	INETMT_RW_LOCK		ip_rw_lock
#define	INETMT_LOCK_NAME	"IP R/W Lock"

#define	INETMT_DP_MUTEX		ip_dp_mutex
#define	INETMT_DP_LIST		ip_dp_list
#define	INETMT_DP_LAST		ip_dp_last

/* #define	INETMT_DEBUG_NAME	"ip"	*/

#include <inet/inet_mt.h>

#define	ip_close	ip_close_local_
#define	ip_open		ip_open_local_
#ifndef OUTER_PERIMETER
#define	ip_rput		ip_rput_local_
#define	ip_wput		ip_wput_local_
#define	ip_rsrv		ip_rsrv_local_
#endif /* ! OUTER_PERIMETER */

#ifdef __STDC__
staticf	int	ip_close (queue_t * q);
staticf	int	ip_open (queue_t * q, dev_t * devp, int flag, int sflag,
				cred_t * credp);
staticf	void	ip_rput (queue_t * q, mblk_t * mp);
staticf	void	ip_rsrv (queue_t * q);
staticf	void	ip_wput (queue_t * q, mblk_t * mp);
#else /* __STDC__ */
staticf	int	ip_close();
staticf	int	ip_open();
staticf	void	ip_rput();
staticf	void	ip_rsrv();
staticf	void	ip_wput();
#endif /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif	/* _INET_IP_MT_ */
