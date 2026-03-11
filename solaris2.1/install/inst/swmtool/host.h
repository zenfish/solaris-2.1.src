/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)host.h 1.1 92/06/23"

#ifndef SWM_HOST_H
#define	SWM_HOST_H

#ifdef SVR4
#include <netdb.h>
#else
#include <sys/param.h>
#endif

#ifdef XVIEW
#include <xview/xview.h>
#endif

typedef enum host_type {
	unknown,		/* don't known anything about host */
	standalone,		/* or server (has local /, /usr, etc) */
	dataless,		/* or another server's diskless client */
	diskless,		/* one of our diskless clients */
	error			/* any of a number of error conditions */
} host_t;

typedef struct host_list {
	char	*h_name;		/* name of host */
	char	*h_passwd;		/* root password for host */
	char	*h_rootdir;		/* its root directory (if diskless) */
	host_t	h_type;			/* standalone, dataless, diskless... */
	int	h_status;		/* up/down, selected */
	struct host_list *h_next;	/* doubly linked for easy... */
	struct host_list *h_prev;	/* ...removal and reorganization */
} Hostlist;

/*
 * Host status bits
 */
#define	HOST_SELECTED	0x1	/* selected for install/remove */
#define	HOST_UP		0x2	/* host is up and reachable */
#define	HOST_MOUNTED	0x4	/* host has mounted the pkg spool directory */
#define	HOST_LOCAL	0x8	/* host file systems on this [local] system */

#define	HOST_ERROR	0x10	/* encountered error during install/remove */

/*
 * NB:  if status has been checked, one or
 * the other of PWDNONE or PWDREQ will be set
 */
#define	HOST_PWDNONE	0x100	/* no password required */
#define	HOST_PWDREQ	0x200	/* host requires password */
#define	HOST_PWDBAD	0x400	/* password is bad */
#define	HOST_PWDOK	0x800	/* password is ok */

#define	HOST_PWDBITS	(HOST_PWDNONE|HOST_PWDREQ|HOST_PWDBAD|HOST_PWDOK)

/*
 * Op-codes for host_next
 */
#define	NEXT_LOCAL	0
#define	NEXT_REMOTE	1

#define	GETMNTTAB	"cat /etc/mnttab 2>&1"
#define	CLIENTROOT	"/export/root"

extern Hostlist hostlist;
extern int	hosts_selected;

/*
 * function declarations
 */
#ifdef __STDC__
extern void host_init(char *);
extern Hostlist *host_alloc(char *);
extern void host_remove(Hostlist *);
extern Hostlist *host_insert(Hostlist *, char *);
extern Hostlist *host_add(Hostlist *, char *);
extern void host_move(Hostlist *, Hostlist *, Hostlist *);
extern void host_remove(Hostlist *);
extern void host_clear(Hostlist *);
extern void host_select(Hostlist *);
extern int host_run_cmd(Hostlist *, char *);
extern char *host_canon(char *);
extern int host_unique(Hostlist *, char *);
extern void host_array(int, int *, Hostlist ***);
extern char *host_string(Hostlist *);
extern Hostlist *host_next(Hostlist *, int);
extern void check_host_passwd(Hostlist *);
extern void check_host_info(Hostlist *);

#ifdef XVIEW
/*
 * Routine in UI code
 */
extern void HostSelectMode(void);
extern void HostEditMode(void);
extern void GetHosts(void);
extern void SetHosts(void);
extern void AddHost(void);
extern void DeleteHost(void);
extern void ChangeHost(void);
#endif	/* XVIEW */

#else	/* !__STDC__ */
extern void host_init();
extern Hostlist *host_alloc();
extern void host_remove();
extern Hostlist *host_insert();
extern Hostlist *host_add();
extern void host_move();
extern void host_clear();
extern void host_select();
extern int host_run_cmd();
extern char *host_canon();
extern int host_unique();
extern void host_array();
extern char *host_string();
extern Hostlist *host_next();
extern void check_host_passwd();
extern void check_host_info();

#ifdef XVIEW
/*
 * Routine in UI code
 */
extern void HostSelectMode();
extern void HostEditMode();
extern void GetHosts();
extern void SetHosts();
extern void AddHost();
extern void DeleteHost();
extern void ChangeHost();
#endif	/* XVIEW */
#endif	/* __STDC__ */

#endif	/* !SWM_HOST_H */
