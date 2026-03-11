/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_ICMP_MT_
#define	_INET_ICMP_MT_

#ifdef __cplusplus
extern "C" {
#endif

#define	OUTER_PERIMETER

#define	INETMT_CLOSE_LOCAL	icmp_close_local
#define	INETMT_OPEN_LOCAL	icmp_open_local
#define	INETMT_RPUT_LOCAL	icmp_rput_local
#define	INETMT_WPUT_LOCAL	icmp_wput_local

#define	INETMT_CLOSE		icmp_close
#define	INETMT_OPEN		icmp_open
#define	INETMT_RPUT		icmp_rput
#define	INETMT_WPUT		icmp_wput

#define	INETMT_RW_LOCK		icmp_rw_lock
#define	INETMT_LOCK_NAME	"ICMP R/W Lock"

#define	INETMT_DP_MUTEX		icmp_dp_mutex
#define	INETMT_DP_LIST		icmp_dp_list
#define	INETMT_DP_LAST		icmp_dp_last

/* #define	INETMT_DEBUG_NAME	"icmp"	*/

#include <inet/inet_mt.h>

#define	icmp_close	icmp_close_local
#define	icmp_open	icmp_open_local
#ifndef OUTER_PERIMETER
#define	icmp_rput	icmp_rput_local
#define	icmp_wput	icmp_wput_local
#endif /* ! OUTER_PERIMETER */

#ifdef __STDC__
staticf	int	icmp_close(queue_t * q);
staticf	int	icmp_open(queue_t * q, dev_t * devp, int flag, int sflag,
			cred_t * credp);
staticf	void	icmp_rput(queue_t * q, mblk_t * mp);
staticf	void	icmp_wput(queue_t * q, mblk_t * mp);
#else /* __STDC__ */
staticf	int	icmp_close();
staticf	int	icmp_open();
staticf	void	icmp_rput();
staticf	void	icmp_wput();
#endif /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif	/* _INET_ICMP_MT_ */
