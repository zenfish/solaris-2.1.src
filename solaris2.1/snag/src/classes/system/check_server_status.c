#ident "@(#)check_server_status.c 1.35 92/10/06 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * check_server_status
 *
 * Administrative method to check the status of a server to see if
 * it is capable of supporting the specified client.
 * Depending on the type of client and type of service requested,
 * it must have the rarpd, bootparamd.
 *
 * If server appears to be capable of supporting diskless booting,
 * this method does some housekeeping to ensure it.  In particular,
 * this method enables or starts up all required daemons.  
 * 
 */

#include <rpc/rpc.h>
#include <rpcsvc/nis.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_install_parms.h"
#include "string_op.h"
/* can't include all of <macros.h> because it defines DEBUG ! */
# define abs(x)                 ((x)>=0 ? (x) : -(x))


#define METHOD_NAME SYS_CHECK_SERVER_STATUS_MTHD
static char thishost[SYS_NMLN];	/* for error messages */
/* could be pointer rather than array if we get hostname another way */


/*
 * This subroutine makes sure that the bootparam and rarp
 * daemons are running on this system. These two
 * daemons are needed even for just standalone systems
 * in order standalone systems to boot and be able to
 * find their network configuration information
 */
static int
enable_EZ_booting(char *ifname)
{
	int err;
	int daemon_running;
	char *tempstr;
	char workbuffer[SYS_MINSTR*4];
	int bootparam_pid;

	/*
	 * Check to make sure the proper rarp daemon is running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for rarpd, ");
fflush(stdout); 
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_RARP_FULLPATH_MINUS, SYS_RARP_FULLPATH);

	daemon_running = (int) check_rarpd(ifname);
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start rarpd, ");
fflush(stdout);
#endif
		/*
		 * no rarp daemon currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_RARP_FULLPATH, ifname)) != 0) {
			tempstr = strerror(abs(err));
			if (!tempstr) {
				sprintf(workbuffer, "%d", err);
				tempstr = workbuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    METHOD_NAME, SYS_RARP_FULLPATH, tempstr);
			exit(ADM_FAILURE);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with rarpd\n");
fflush(stdout);
#endif

	/*
	 * Check to make sure the bootparam daemon is running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for bootparamd, ");
fflush(stdout);
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_BOOTPARAM_FULLPATH_MINUS, SYS_BOOTPARAM_FULLPATH);

	daemon_running = check_daemon(SYS_BOOTPARAM, &bootparam_pid);
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start bootparamd, ");
fflush(stdout);
#endif
		/*
		 * no bootparam daemon currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_BOOTPARAM_FULLPATH, (char *)NULL))
		    != 0) {
			tempstr = strerror(abs(err));
			if (!tempstr) {
				sprintf(workbuffer, "%d", err);
				tempstr = workbuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    METHOD_NAME, SYS_BOOTPARAM_FULLPATH, tempstr);
			exit(ADM_FAILURE);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with bootparamd\n");
fflush(stdout);
#endif
}


/*
 * This subroutine makes sure that the tftp daemon
 * is responding.  If it encounters an unexpected error
 * or for any other reason is unable to say for sure
 * whether or not the daemon is responding, it returns NO.
 *
 * The input parameter is the IP address of the server
 * as an ASCII string.  To check "this" machine easily
 * (e.g. without having to know its IP address), just
 * specify NULL as the input parameter.
 */

/* following includes needed only for this one subroutine */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/filio.h>

static int
tftpd_responds(char * server_ip_addr)
{
	int mysock;
	int rc;
	int pollcnt;
	struct sockaddr_in tftpd;
	struct {
		short opcode;
		char filename[4];
		char mode[9];
	} outpacket = {1, "/xx", "netascii"};
	char workbuf[10];
	int addrsize = sizeof(struct sockaddr_in);
	int on = 1;
	unsigned long destipaddr;

	if ((server_ip_addr != NULL) && (*server_ip_addr != '\0')) {
		destipaddr = inet_network(server_ip_addr);
	} else {
		destipaddr = INADDR_LOOPBACK;
	}
	tftpd.sin_family = AF_INET;
	tftpd.sin_port = htons(IPPORT_TFTP);
	tftpd.sin_addr.s_addr = htonl(destipaddr);

	mysock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
#ifdef DEBUG
	printf("in tftpd_responds(), call to socket() returned %d, "
	    "errno = %d\n", mysock, errno);
#endif
	if (mysock < 0) return(0);

	rc = ioctl(mysock, FIONBIO, &on);
#ifdef DEBUG
	printf("in tftpd_responds(), call to ioctl() to turn on NBIO "
	    "returned %d, errno = %d\n",
	    rc, errno);
#endif
	if (rc < 0) return(0);

	rc = sendto(mysock, (char *)&outpacket, sizeof(outpacket), 0,
	    (struct sockaddr *)&tftpd, sizeof(tftpd));
#ifdef DEBUG
	printf("in tftpd_responds(), call to sendto() returned %d, "
	    "errno = %d\n", rc, errno);
#endif
	if (rc < 0) return(0);

	/*
	 * wait a bit then send a second copy--
	 * this allows reasonably for UDP unreliability
	 * (UDP unreliability shouldn't be an issue since 
	 * we're only talking to loopback;
	 * but better safe than sorry)
	 */
	sleep(2);
	rc = sendto(mysock, (char *)&outpacket, sizeof(outpacket), 0,
	    (struct sockaddr *)&tftpd, sizeof(tftpd));
#ifdef DEBUG
	printf("in tftpd_responds(), second call to sendto() returned "
	    "%d, errno = %d\n", rc, errno);
#endif
	if (rc < 0) return(0);

	for (pollcnt = 0; pollcnt < 8; ++pollcnt) {
		sleep(2);

		rc = recvfrom(mysock, workbuf, 5, 0, (struct sockaddr *)&tftpd, &addrsize); 
#ifdef DEBUG
		printf("in tftpd_responds(), call %d to recvfrom() "
		    "returned %d, errno = %d, addrsize = %d\n",
		    pollcnt, rc, errno, addrsize);
		printf("in tftpd_responds(), contents of buffer after "
		    "call were:\n%s\n", workbuf);
		fflush(stdout);
#endif
		/*
		 * unexpected errors on recvfrom call are treated the
		 * same as "no answer at all" -- try again until the
		 * count is exhausted, then return NO
		 */

		if (rc > 0) {
#ifdef DEBUG
	printf("tftpd_responds() returning 1 to caller\n");
#endif
			return(1);
		}
	}
		
#ifdef DEBUG
	printf("tftpd_responds() returning 0 to caller\n");
#endif
	return(0);
}

/*
 * This subroutine makes sure that the tftp daemon
 * is enabled on this system. This daemon is needed
 * when a system is going to "boot net".
 */

static int
enable_diskless_booting()
{
	int err;
	char *bootsrc;
	int daemon_running;
	char *tempstr;
	char workbuffer[SYS_MINSTR*4];
	int inetd_pid;

	/*
	 * Enable the tftp daemon if it isn't already
	 * enable it both in the inetd.conf file
	 * and by returning the executable to its proper name
	 * if it's been renamed with a trailing minus
	 *
	 * Also if the inetd.conf file was modified
	 * or if tftpd doesn't respond, warn the user
	 * appropriately.
	 */

#ifdef DEBUG
fflush(stdout);
printf("enabling tftpd, ");
fflush(stdout);
#endif
	rename(SYS_TFTP_FULLPATH_MINUS, SYS_TFTP_FULLPATH);
	err = modify_line_in_file(SYS_INETD_CONF_FULLPATH,
	    SYS_MATCH_TFTP_LINE, MLIF_UNCOMMENT);
	if ((err != 0) && (err != -EEXIST)) {
#ifdef DEBUG
fflush(stdout);
printf("had a problem with tftpd, ");
fflush(stdout);
#endif
		tempstr = strerror(abs(err));
		if (!tempstr) {
			sprintf(workbuffer, "%d", err);
			tempstr = workbuffer;
		}
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_TRANS_DAEMON_FAILED),
		    METHOD_NAME, SYS_TFTP,
		    SYS_INETD_CONF_FULLPATH, tempstr);
		exit(ADM_FAILURE);
	}
	if (err == 0) {
		/* 
		 * inetd.conf file was modified sucessfully
		 * (if it was already modified, err would be -EEXIST)
		 */

		/*
		 * XXX - after inetd is fixed (see bugid 1098596)
		 * XXX - change the following code to conform to
		 * XXX - any new requirements of that fix,
		 * XXX - then enable it by uncommenting it
#ifdef DEBUG
fflush(stdout);
printf("signaling inetd to reread inetd.conf, ");
fflush(stdout);
#endif
		inetd_pid = -1;
		if ((check_daemon(SYS_INETD, &inetd_pid) == SYS_RET_DAEMONFOUND) &&
		    (inetd_pid > 0)) {
			if ((err = kill(inetd_pid, SIGFOO)) != 0) {
#ifdef DEBUG
fflush(stdout);
printf("problem sending SIGHUP to inetd, err = %d, errno = %d\n", err, errno);
fflush(stdout);
#endif
			}
		}
		sleep (5);
		 * XXX - end of disabled section
		 */
		/*
		 * now check and see if the in.tftpd daemon is working
		 */
		if (! tftpd_responds(NULL)) {
#ifdef DEBUG
fflush(stdout);
printf("inetd.conf was modified but tftpd still won't run, notify user\n");
fflush(stdout);
#endif
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_TRANS_DAEMON_MANUAL),
			    METHOD_NAME, SYS_INETD_CONF_FULLPATH,
			    SYS_TFTP, SYS_INETD,
			    thishost);
		}
	} else /* err == -EEXIST */ {
#ifdef DEBUG
fflush(stdout);
printf("inetd.conf was not modified, verify tftpd responds\n");
fflush(stdout);
#endif
		if (! tftpd_responds(NULL)) {
#ifdef DEBUG
fflush(stdout);
printf("tftpd does not respond, notify user\n");
fflush(stdout);
#endif
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_TRANS_DAEMON_NORESPONSE),
			    METHOD_NAME, SYS_INETD_CONF_FULLPATH,
			    SYS_TFTP, SYS_INETD,
			    thishost);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with tftpd\n");
fflush(stdout);
#endif
	return(0);
}

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *ifname;
	char *clienttype;
	int clienttype_inx;
	char *servicetype;
	int servicetype_inx;
	char *bootname = "";
	char *daemon;
	char *parmname;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* 
	 * since this method doesn't significantly modify anything,
	 * all its exits are always clean 
	 *
	 * (actually it could start some daemons but fail to start others,
	 * but we ignore that as a situation that shouldn't happen)
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/* Get the new client's architecture - no default */

	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
		exit(ADM_FAILURE);
	}

	/*
	 * Get the flags indicating what kind of client we're 
	 * setting up for.  So far as this sub-method is concerned,
	 * the possibilities are either a run-time client (probably
	 * either true diskless or dataless), or a client that
	 * "pretends" to be diskless while performing an installation
	 * remotely off our server's CD-ROM
	 *
	 * The default for these parameters is true diskless client
	 */

	/* get whatever the invoker passed in, */
	if (adm_args_geti(SYS_CLIENTTYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clienttype = argp->valuep;
	else
		clienttype = "";

	if (adm_args_geti(SYS_SERVICETYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SERVICETYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		servicetype = argp->valuep;
	else
		servicetype = "";

	/* set whatever defaults we can */
	if ((strcmp(clienttype, "") == 0) &&
	    ((strcmp(servicetype, "") == 0) ||
	    (strcmp(servicetype, SYS_VAL_SERVICETYPE_DEF) == 0))) {
		clienttype = SYS_VAL_CLIENTTYPE_DEF;
		/* parrot changed/defaulted value back to caller */
		adm_args_set(SYS_CLIENTTYPE_PAR, ADM_STRING,
		    strlen(clienttype), clienttype);
	}

	if ((strcmp(servicetype, "") == 0) &&
	    ((strcmp(clienttype, "") == 0) ||
	    (strcmp(clienttype, SYS_VAL_CLIENTTYPE_DEF) == 0))) {
		servicetype = SYS_VAL_SERVICETYPE_DEF;
		/* parrot changed/defaulted value back to caller */
		adm_args_set(SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(servicetype), servicetype);
	}

	/* finally check that all values are meaningful */
	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKLESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DATALESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DATALESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKFULL)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKFULL;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}

	if ((strcmp(servicetype, SYS_VAL_SERVICETYPE_RUN)) == 0) {
		servicetype_inx = SYS_INX_SERVICETYPE_RUN;
	} else if ((strcmp(servicetype, SYS_VAL_SERVICETYPE_INSTALL)) == 0) {
		servicetype_inx = SYS_INX_SERVICETYPE_INSTALL;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, servicetype, SYS_SERVICETYPE_PAR);
		exit(ADM_FAILURE);
	}
	
	/*
	 * This method is only called for those clients that will boot
	 * from the network. This can be either a diskless client,
	 * or a system that will have remote install capabilities.
	 * We need to get the network interface name, the parameter
	 * name is based upon whether this is a diskless client
	 * ("RUN") or a client being set up for remote install ("INSTALL").
	 */

	if (servicetype_inx == SYS_INX_SERVICETYPE_RUN) {
		parmname = SYS_RUN_NETIF_PAR;
	} else {
		parmname = SYS_INSTALL_NETIF_PAR;
	}
	if (adm_args_geti(parmname, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, parmname);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		ifname = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"",
		    parmname);
		exit(ADM_FAILURE);
	}

	/* end of processing of input parameters */

	/*
	 * begin actions
	 *
	 * all exits from the action part of this method are considered "clean"
	 * even though the server configuration may be modified slightly,
	 * those mods never involve an "inconsistent" state or a state that
	 * it's important to undo
	 *
	 * so we just continue relying on the "failclean" call at the
	 * beginning of the input parameter processing section
	 */

	/*
	 * the type of service we're setting up will require
	 * diskless-like booting at some point, so check
	 * and/or enable the capability
	 */
	enable_EZ_booting(ifname); /* do rarp and bootparams */
	enable_diskless_booting(); /* do tftp daemon */
	/*
	 * if it fails, these routines will set the error
	 * return code and message and exit() itself,
	 * so there's no need for us to check it's return 
	 */

	exit(ADM_SUCCESS);
}
