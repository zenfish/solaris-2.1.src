/*
 * Common DLPI Test Suite header file
 *
 */

/*
 * Maximum control/data buffer size (in long's !!) for getmsg().
 */
#define OFFADDR(a,off) (char *)((u_int)a+off)
#define		MAXDLBUF	1024

/*
 * Maximum number of seconds we'll wait for any
 * particular DLPI acknowledgment from the provider
 * after issuing a request.
 */
#define		MAXWAIT		15


/*
 * externs
 */
extern	char	*dlprim();
extern	char	*dlstate();
extern	char	*addrtostring();
extern	char	*dlerrno();
extern	char	*dlmactype();
extern	char	*dlservicemode();
extern	char	*dlstyle();

#ifdef SVR4
struct  ledladdr {
	struct  ether_addr  dl_phys;
	u_short dl_sap;
};
#endif SVR4
