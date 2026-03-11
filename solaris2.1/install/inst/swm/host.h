/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)host.h 1.4 92/04/04"

#ifndef SWM_HOST_H
#define	SWM_HOST_H

#ifdef SVR4
#include <netdb.h>
#else
#include <sys/param.h>
#endif

typedef enum host_type {
	unknown,		/* any of a number of error conditions */
	standalone,		/* or server (has local /, /usr, etc) */
	dataless,		/* or another server's diskless client */
	diskless		/* one of our diskless clients */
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
#define	HOST_MOUNTED	0x4	/* host has mounted pkg spool directory */
#define	HOST_LOCAL	0x8	/* host has file systems on this system */
#define	HOST_ERROR	0x10	/* encountered error during install/remove */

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
extern int host_insert(Hostlist *, char *);
extern int host_add(Hostlist *, char *);
extern void host_move(Hostlist *, Hostlist *, Hostlist *);
extern void host_remove(Hostlist *);
extern int host_select(Hostlist *);
extern int host_run_cmd(Hostlist *, char *);
extern char *host_canon(char *);
extern int host_unique(char *);
extern void host_array(int, int *, Hostlist ***);
extern char *host_string(void);
extern Hostlist *host_next(Hostlist *, int);
#else
extern void host_init();
extern int host_insert();
extern int host_add();
extern void host_move();
extern int host_select();
extern int host_run_cmd();
extern char *host_canon();
extern int host_unique();
extern void host_array();
extern char *host_string();
extern Hostlist *host_next();
#endif

#endif	/* !SWM_HOST_H */
