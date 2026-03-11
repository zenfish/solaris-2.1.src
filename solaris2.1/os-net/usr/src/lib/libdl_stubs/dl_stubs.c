
/*
 * Stub _dl*() routines: hardcoded for the nametoaddr libraries: straddr,
 * tcpip, switch; and switch libraries nswfiles, nswnis, nswnisplus,
 * nswcompat. This is a hack that may be retained forever, to explicitly
 * allow building commands statically, like rcp, su, sulogin, ufsrestore etc.
 * and also as an easy way to debug these zillions of shared objects without
 * using dynamic linking (i.e. for doing "static dynamic network selection"TM).
 *
 * The dlopen() call returns an integer cookie to identify the intended
 * backend in the following dlsym() calls. By default, it expects to be
 * linked with -lstraddr, -ltcpip, -lswitch, -lnswfiles, -lnswnis, -lnswnisplus,
 * -lnswcompat and, of course, -lnsl -lsocket and -lc, all
 * statically with the -dn option. If linked for additional services with
 * the appropriate -D<name>, e.g. OSI, the corresponding
 * static library should be linked with the application.
 *
 *	The library names expected are:
 *
 *	/usr/lib/straddr.so,
 *	/usr/lib/tcpip.so,
 *	/usr/lib/switch.so
 *
 *	Each of these <name>.so, must have an associated lib<name>.a that has
 *	all the <name>_netdir_*() routines defined in it and the -l<name> mus
 *	be statically linked with the application.
 *
 *	/usr/lib/nswfiles.so
 *	/usr/lib/nswnis.so
 *	/usr/lib/nswnisplus.so
 *	/usr/lib/nswcompat.so
 *
 *	Each of these <name>.so, must have an associated lib<name>.a that has
 *	<name>_getXXbyYYr_*() routines defined in it and the -l<name> must be
 *	statically linked with the application.
 */
#include <stdio.h>
#include <pwd.h>
#include <shadow.h>
#include <grp.h>
#include <netdb.h>

/* for nametoaddr libs in network selection */
#define STRFD 1001
#define TCPFD 1002
#define OSIFD 1007
#define SWITCHFD 1008

/* for libc->libnsl access */
#define NSLFD 2000
#define SOCKFD 3000

/* for the switch shared objects */
#define NSWFILESFD 4000
#define NSWNISFD 4001
#define NSWCOMPATFD 4002
#define NSWNISPLUSFD 4003

/*
 * arbitrarily high illegal fd's, only for consumption by
 * _dlsym() in libdl_stubs.a.
 */

static char libpath[256];

/* loopback routines */
extern struct nd_addrlist 	*str_netdir_getbyname();
extern struct nd_hostservlist 	*str_netdir_getbyaddr();
extern char			*str_taddr2uaddr();
extern struct netbuf		*str_uaddr2taddr();
extern int			str_netdir_options();

/* tcp routines */
extern struct nd_addrlist 	*tcp_netdir_getbyname();
extern struct nd_hostservlist 	*tcp_netdir_getbyaddr();
extern char			*tcp_taddr2uaddr();
extern struct netbuf		*tcp_uaddr2taddr();
extern int			tcp_netdir_options();

#ifdef	OSI
extern struct nd_addrlist 	*osi_netdir_getbyname();
extern struct nd_hostservlist 	*osi_netdir_getbyaddr();
extern char			*osi_taddr2uaddr();
extern struct netbuf		*osi_uaddr2taddr();
extern int			osi_netdir_options();
#endif

/* routines for the switch.so shared object that talks to switch policy */
extern struct nd_addrlist 	*switch_netdir_getbyname();
extern struct nd_hostservlist 	*switch_netdir_getbyaddr();
extern char			*switch_taddr2uaddr();
extern struct netbuf		*switch_uaddr2taddr();
extern int			switch_netdir_options();

/* NIS routines called from yp_stubs in libc */
#ifdef NSL
extern int yp_get_default_domain();
extern int yp_first();
extern int yp_next();
extern int yp_match();
#endif

/* "files" name service getXXbyYY routines for the switch */
extern struct passwd *files_getpwnam(), *files_getpwuid(), *files_getpwent();
extern void files_setpwent(), files_endpwent(); 

extern struct spwd *files_getspnam(), *files_getspent();
extern void files_setspent(), files_endspent(); 

extern struct group *files_getgrnam(), *files_getgrgid(), *files_getgrent();
extern void files_setgrent(), files_endgrent(); 

extern struct hostent *files_gethostbyname(), *files_gethostbyaddr(), *files_gethostent();
extern void files_sethostent(), files_endhostent();

extern struct netent *files_getnetbyname(), *files_getnetbyaddr(), *files_getnetent();
extern void files_setnetent(), files_endnetent();

extern struct protoent *files_getprotobyname(), *files_getprotobynumber, *files_getprotoent();
extern void files_setprotoent(), files_endprotoent();

extern struct rpcent *files_getrpcbyname(), *files_getrpcbynumber(), *files_getrpcent();
extern void files_setrpcent(), files_endrpcent();

extern struct servent *files_getservbyname(), *files_getservbyport(), *files_getservent();
extern void files_setservent(), files_endservent();

extern int files_ether_ntohost(), files_ether_hostton();

/* "compat" name service getXXbyYY routines for the switch */
extern struct passwd *compat_getpwnam(), *compat_getpwuid(), *compat_getpwent();
extern void compat_setpwent(), compat_endpwent(); 

extern struct spwd *compat_getspnam(), *compat_getspent();
extern void compat_setspent(), compat_endspent(); 

extern struct group *compat_getgrnam(), *compat_getgrgid(), *compat_getgrent();
extern void compat_setgrent(), compat_endgrent(); 

/* "nis" name service getXXbyYY routines for the switch */
extern struct passwd *nis_getpwnam(), *nis_getpwuid(), *nis_getpwent();
extern void nis_setpwent(), nis_endpwent(); 

extern struct spwd *nis_getspnam(), *nis_getspent();
extern void nis_setspent(), nis_endspent(); 

extern struct group *nis_getgrnam(), *nis_getgrgid(), *nis_getgrent();
extern int nis_getbymember();
extern void nis_setgrent(), nis_endgrent(); 

extern struct hostent *nis_gethostbyname(), *nis_gethostbyaddr(), *nis_gethostent();
extern void nis_sethostent(), nis_endhostent();

extern struct netent *nis_getnetbyname(), *nis_getnetbyaddr(), *nis_getnetent();
extern void nis_setnetent(), nis_endnetent();

extern struct protoent *nis_getprotobyname(), *nis_getprotobynumber, *nis_getprotoent();
extern void nis_setprotoent(), nis_endprotoent();

extern struct rpcent *nis_getrpcbyname(), *nis_getrpcbynumber(), *nis_getrpcent();
extern void nis_setrpcent(), nis_endrpcent();

extern struct servent *nis_getservbyname(), *nis_getservbyport(), *nis_getservent();
extern void nis_setservent(), nis_endservent();

extern int nis_ether_ntohost(), nis_ether_hostton();

extern int nis_setnetgrent(), nis_getnetgrent(), nis_endnetgrent(), nis_multi_innetgr();

/* "nisplus" name service getXXbyYY routines for the switch */
extern struct passwd *nisplus_getpwnam(), *nisplus_getpwuid(), *nisplus_getpwent();
extern void nisplus_setpwent(), nisplus_endpwent(); 

extern struct spwd *nisplus_getspnam(), *nisplus_getspent();
extern void nisplus_setspent(), nisplus_endspent(); 

extern struct group *nisplus_getgrnam(), *nisplus_getgrgid(), *nisplus_getgrent();
extern int nisplus_getbymember();
extern void nisplus_setgrent(), nisplus_endgrent(); 

extern struct hostent *nisplus_gethostbyname(), *nisplus_gethostbyaddr(), *nisplus_gethostent();
extern void nisplus_sethostent(), nisplus_endhostent();

extern struct netent *nisplus_getnetbyname(), *nisplus_getnetbyaddr(), *nisplus_getnetent();
extern void nisplus_setnetent(), nisplus_endnetent();

extern struct protoent *nisplus_getprotobyname(), *nisplus_getprotobynumber, *nisplus_getprotoent();
extern void nisplus_setprotoent(), nisplus_endprotoent();

extern struct rpcent *nisplus_getrpcbyname(), *nisplus_getrpcbynumber(), *nisplus_getrpcent();
extern void nisplus_setrpcent(), nisplus_endrpcent();

extern struct servent *nisplus_getservbyname(), *nisplus_getservbyport(), *nisplus_getservent();
extern void nisplus_setservent(), nisplus_endservent();

extern int nisplus_ether_ntohost(), nisplus_ether_hostton();

extern int nisplus_setnetgrent(), nisplus_getnetgrent(), nisplus_endnetgrent(), nisplus_multi_innetgr();

#pragma weak dlopen = _dlopen
#pragma weak dlclose = _dlclose
#pragma weak dlsym = _dlsym
#pragma weak dlerror = _dlerror

int
_dlopen(path, mode)
	char *path; int mode;
{
#ifdef	DEBUG
	fprintf(stderr, "***** STUB DLOPEN CALLED *****\n");
#endif
	memset(libpath, 0, 256);
	strcpy(libpath, path); /* cached for printing in _dlsym */
	if (strstr(path, "straddr.so"))
		return(STRFD);
	else if (strstr(path, "tcpip.so"))
		return(TCPFD);
	else if (strstr(path, "switch.so"))
		return(SWITCHFD);
	else if (strstr(path, "nswfiles.so"))
		return(NSWFILESFD);
	else if (strstr(path, "nswcompat.so"))
		return(NSWCOMPATFD);
	else if (strstr(path, "nswnis.so"))
		return(NSWNISFD);
	else if (strstr(path, "nswnisplus.so"))
		return(NSWNISPLUSFD);

#ifdef NSL
	else if (strstr(path, "libnsl.so"))
		return(NSLFD);
#endif
	else if (strstr(path, "libsocket.so"))
		return(SOCKFD); /* just to avoid dlerror, will not be used for dlsym */
#ifdef OSI
	else if (strstr(path, "osi.so"))
		return(OSIFD);
#endif
	return(0);	/* return failed */
}

void *
_dlsym(fd, symbol)
	int fd; char *symbol;
{
	/* fd is the dummy one returned by _dlopen above */
#ifdef	DEBUG
	fprintf(stderr, "***** STUB DLSYM CALLED *****%s \n", name);
#endif

	if (strcmp(symbol, "_netdir_getbyname") == 0) {
		switch(fd) {
		case STRFD:
			return((void *) str_netdir_getbyname);
		case TCPFD:
			return((void *) tcp_netdir_getbyname);
		case SWITCHFD:
			return((void *) switch_netdir_getbyname);
#ifdef OSI
		case OSIFD:
			return((void *) osi_netdir_getbyname);
#endif
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_netdir_getbyaddr") == 0) {
		switch(fd) {
		case STRFD:
			return((void *) str_netdir_getbyaddr);
		case TCPFD:
			return((void *) tcp_netdir_getbyaddr);
		case SWITCHFD:
			return((void *) switch_netdir_getbyaddr);
#ifdef OSI
		case OSIFD:
			return((void *) osi_netdir_getbyaddr);
#endif
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_netdir_options") == 0) {
		switch(fd) {
		case STRFD:
			return((void *) str_netdir_options);
		case TCPFD:
			return((void *) tcp_netdir_options);
		case SWITCHFD:
			return((void *) switch_netdir_options);
#ifdef OSI
		case OSIFD:
			return((void *) osi_netdir_options);
#endif
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_taddr2uaddr") == 0) {
		switch(fd) {
		case STRFD:
			return((void *) str_taddr2uaddr);
		case TCPFD:
			return((void *) tcp_taddr2uaddr);
		case SWITCHFD:
			return((void *) switch_taddr2uaddr);
#ifdef OSI
		case OSIFD:
			return((void *) osi_taddr2uaddr);
#endif
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_uaddr2taddr") == 0) {
		switch(fd) {
		case STRFD:
			return((void *) str_uaddr2taddr);
		case TCPFD:
			return((void *) tcp_uaddr2taddr);
		case SWITCHFD:
			return((void *) switch_uaddr2taddr);
#ifdef OSI
		case OSIFD:
			return((void *) osi_uaddr2taddr);
#endif
		default:
			return(NULL);
		}
	}
#ifdef NSL
	else if (strcmp(symbol, "yp_get_default_domain") == 0) 
		return((void *) yp_get_default_domain);
	else if (strcmp(symbol, "yp_first") == 0) 
		return((void *) yp_first);
	else if (strcmp(symbol, "yp_next") == 0) 
		return((void *) yp_next);
	else if (strcmp(symbol, "yp_match") == 0) 
		return((void *) yp_match);
#endif
	else if (strcmp(symbol, "_getpwnam") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getpwnam);
		case NSWCOMPATFD:
			return((void *) compat_getpwnam);
		case NSWNISFD:
			return((void *) nis_getpwnam);
		case NSWNISPLUSFD:
			return((void *) nisplus_getpwnam);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getpwuid") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getpwuid);
		case NSWCOMPATFD:
			return((void *) compat_getpwuid);
		case NSWNISFD:
			return((void *) nis_getpwuid);
		case NSWNISPLUSFD:
			return((void *) nisplus_getpwuid);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getpwent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getpwent);
		case NSWCOMPATFD:
			return((void *) compat_getpwent);
		case NSWNISFD:
			return((void *) nis_getpwent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getpwent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setpwent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setpwent);
		case NSWCOMPATFD:
			return((void *) compat_setpwent);
		case NSWNISFD:
			return((void *) nis_setpwent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setpwent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endpwent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endpwent);
		case NSWCOMPATFD:
			return((void *) compat_endpwent);
		case NSWNISFD:
			return((void *) nis_endpwent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endpwent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getgrnam") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getgrnam);
		case NSWCOMPATFD:
			return((void *) compat_getgrnam);
		case NSWNISFD:
			return((void *) nis_getgrnam);
		case NSWNISPLUSFD:
			return((void *) nisplus_getgrnam);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getgrgid") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getgrgid);
		case NSWCOMPATFD:
			return((void *) compat_getgrgid);
		case NSWNISFD:
			return((void *) nis_getgrgid);
		case NSWNISPLUSFD:
			return((void *) nisplus_getgrgid);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getgrent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getgrent);
		case NSWCOMPATFD:
			return((void *) compat_getgrent);
		case NSWNISFD:
			return((void *) nis_getgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getgrent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getbymember") == 0) {
		switch(fd) {
		case NSWNISFD:
			return((void *) nis_getbymember);
		case NSWNISPLUSFD:
			return((void *) nisplus_getbymember);
		case NSWFILESFD:	/* No backend for 'files' at present */
		case NSWCOMPATFD:	/* Nor one for 'compat'		     */
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setgrent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setgrent);
		case NSWCOMPATFD:
			return((void *) compat_setgrent);
		case NSWNISFD:
			return((void *) nis_setgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setgrent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endgrent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endgrent);
		case NSWCOMPATFD:
			return((void *) compat_endgrent);
		case NSWNISFD:
			return((void *) nis_endgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endgrent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getspnam") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getspnam);
		case NSWCOMPATFD:
			return((void *) compat_getspnam);
		case NSWNISFD:
			return((void *) nis_getspnam);
		case NSWNISPLUSFD:
			return((void *) nisplus_getspnam);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getspent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getspent);
		case NSWCOMPATFD:
			return((void *) compat_getspent);
		case NSWNISFD:
			return((void *) nis_getspent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getspent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setspent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setspent);
		case NSWCOMPATFD:
			return((void *) compat_setspent);
		case NSWNISFD:
			return((void *) nis_setspent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setspent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endspent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endspent);
		case NSWCOMPATFD:
			return((void *) compat_endspent);
		case NSWNISFD:
			return((void *) nis_endspent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endspent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_setnetgrent") == 0) {
		switch(fd) {
		case NSWNISFD:
			return((void *) nis_setnetgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setnetgrent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getnetgrent") == 0) {
		switch(fd) {
		case NSWNISFD:
			return((void *) nis_getnetgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getnetgrent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endnetgrent") == 0) {
		switch(fd) {
		case NSWNISFD:
			return((void *) nis_endnetgrent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endnetgrent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_multi_innetgr") == 0) {
		switch(fd) {
		case NSWNISFD:
			return((void *) nis_multi_innetgr);
		case NSWNISPLUSFD:
			return((void *) nisplus_multi_innetgr);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getnetbyname") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getnetbyname);
		case NSWNISFD:
			return((void *) nis_getnetbyname);
		case NSWNISPLUSFD:
			return((void *) nisplus_getnetbyname);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getnetbyaddr") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getnetbyaddr);
		case NSWNISFD:
			return((void *) nis_getnetbyaddr);
		case NSWNISPLUSFD:
			return((void *) nisplus_getnetbyaddr);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getnetent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getnetent);
		case NSWNISFD:
			return((void *) nis_getnetent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getnetent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setnetent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setnetent);
		case NSWNISFD:
			return((void *) nis_setnetent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setnetent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endnetent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endnetent);
		case NSWNISFD:
			return((void *) nis_endnetent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endnetent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getprotobyname") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getprotobyname);
		case NSWNISFD:
			return((void *) nis_getprotobyname);
		case NSWNISPLUSFD:
			return((void *) nisplus_getprotobyname);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getprotobynumber") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getprotobynumber);
		case NSWNISFD:
			return((void *) nis_getprotobynumber);
		case NSWNISPLUSFD:
			return((void *) nisplus_getprotobynumber);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getprotoent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getprotoent);
		case NSWNISFD:
			return((void *) nis_getprotoent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getprotoent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setprotoent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setprotoent);
		case NSWNISFD:
			return((void *) nis_setprotoent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setprotoent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endprotoent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endprotoent);
		case NSWNISFD:
			return((void *) nis_endprotoent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endprotoent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getrpcbyname") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getrpcbyname);
		case NSWNISFD:
			return((void *) nis_getrpcbyname);
		case NSWNISPLUSFD:
			return((void *) nisplus_getrpcbyname);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getrpcbynumber") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getrpcbynumber);
		case NSWNISFD:
			return((void *) nis_getrpcbynumber);
		case NSWNISPLUSFD:
			return((void *) nisplus_getrpcbynumber);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getrpcent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getrpcent);
		case NSWNISFD:
			return((void *) nis_getrpcent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getrpcent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setrpcent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setrpcent);
		case NSWNISFD:
			return((void *) nis_setrpcent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setrpcent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endrpcent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endrpcent);
		case NSWNISFD:
			return((void *) nis_endrpcent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endrpcent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_getservbyname") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getservbyname);
		case NSWNISFD:
			return((void *) nis_getservbyname);
		case NSWNISPLUSFD:
			return((void *) nisplus_getservbyname);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getservbyport") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getservbyport);
		case NSWNISFD:
			return((void *) nis_getservbyport);
		case NSWNISPLUSFD:
			return((void *) nisplus_getservbyport);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_getservent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_getservent);
		case NSWNISFD:
			return((void *) nis_getservent);
		case NSWNISPLUSFD:
			return((void *) nisplus_getservent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_setservent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_setservent);
		case NSWNISFD:
			return((void *) nis_setservent);
		case NSWNISPLUSFD:
			return((void *) nisplus_setservent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endservent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endservent);
		case NSWNISFD:
			return((void *) nis_endservent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endservent);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_ether_hostton") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_ether_hostton);
		case NSWNISFD:
			return((void *) nis_ether_hostton);
		case NSWNISPLUSFD:
			return((void *) nisplus_ether_hostton);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_ether_ntohost") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_ether_ntohost);
		case NSWNISFD:
			return((void *) nis_ether_ntohost);
		case NSWNISPLUSFD:
			return((void *) nisplus_ether_ntohost);
		default:
			return(NULL);
		}

	} else if (strcmp(symbol, "_gethostbyname") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_gethostbyname);
		case NSWNISFD:
			return((void *) nis_gethostbyname);
		case NSWNISPLUSFD:
			return((void *) nisplus_gethostbyname);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_gethostbyaddr") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_gethostbyaddr);
		case NSWNISFD:
			return((void *) nis_gethostbyaddr);
		case NSWNISPLUSFD:
			return((void *) nisplus_gethostbyaddr);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_gethostent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_gethostent);
		case NSWNISFD:
			return((void *) nis_gethostent);
		case NSWNISPLUSFD:
			return((void *) nisplus_gethostent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_sethostent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_sethostent);
		case NSWNISFD:
			return((void *) nis_sethostent);
		case NSWNISPLUSFD:
			return((void *) nisplus_sethostent);
		default:
			return(NULL);
		}
	} else if (strcmp(symbol, "_endhostent") == 0) {
		switch(fd) {
		case NSWFILESFD:
			return((void *) files_endhostent);
		case NSWNISFD:
			return((void *) nis_endhostent);
		case NSWNISPLUSFD:
			return((void *) nisplus_endhostent);
		default:
			return(NULL);
		}
	}
	return((void *) NULL);
}

char *
_dlerror()
{
#ifdef	DEBUG
	fprintf(stderr, "***** STUB DLERROR CALLED *****\n");
#endif
	return("DLERROR STUB ERROR");
}

int
_dlclose(handle)
	void *handle;
{
#ifdef	DEBUG
	fprintf(stderr, "***** STUB DLCLOSE CALLED *****\n");
#endif
	return(0);	/* successful close */
}

