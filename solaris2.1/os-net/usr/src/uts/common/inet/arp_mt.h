/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_ARP_MT_
#define	_INET_ARP_MT_

#ifdef __cplusplus
extern "C" {
#endif

#define	OUTER_PERIMETER

#define	INETMT_CLOSE_LOCAL	ar_close_local
#define	INETMT_OPEN_LOCAL	ar_open_local
#define	INETMT_RPUT_LOCAL	ar_rput_local
#define	INETMT_WPUT_LOCAL	ar_wput_local
#define	INETMT_WSRV_LOCAL	ar_wsrv_local

#define	INETMT_CLOSE		ar_close
#define	INETMT_OPEN		ar_open
#define	INETMT_RPUT		ar_rput
#define	INETMT_WPUT		ar_wput
#define	INETMT_WSRV		ar_wsrv

#define	INETMT_RW_LOCK		ar_rw_lock
#define	INETMT_LOCK_NAME	"ARP R/W Lock"

#define	INETMT_DP_MUTEX		arp_dp_mutex
#define	INETMT_DP_LIST		arp_dp_list
#define	INETMT_DP_LAST		arp_dp_last

#define	INETMT_MODULE_SYNCH

/* #define	INETMT_DEBUG_NAME	"arp"	*/

#include <inet/inet_mt.h>

#define	ar_close	ar_close_local
#define	ar_open		ar_open_local
#ifndef OUTER_PERIMETER
#define	ar_rput		ar_rput_local
#define	ar_wput		ar_wput_local
#define	ar_wsrv		ar_wsrv_local
#endif /* ! OUTER_PERIMETER */

#ifdef __STDC__
staticf	int	ar_close(queue_t * q);
staticf	int	ar_open(queue_t * q, dev_t * devp, int flag, int sflag,
			cred_t * credp);
staticf	void	ar_rput(queue_t * q, mblk_t * mp);
staticf	void	ar_wput(queue_t * q, mblk_t * mp);
staticf	void	ar_wsrv(queue_t * q);
#else /* __STDC__ */
staticf	int	ar_close();
staticf	int	ar_open();
staticf	void	ar_rput();
staticf	void	ar_wput();
staticf	void	ar_wsrv();
#endif /* __STDC__ */


#ifdef __cplusplus
}
#endif

#endif	/* _INET_ARP_MT_ */
