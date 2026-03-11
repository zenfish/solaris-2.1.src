#ifndef lint
static  char sccsid[] = "@(#)probe.c 1.53 92/02/26 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include <stdio.h>
#include <rpc/rpc.h>		/* also includes rpc/types.h and sys/time.h */
#ifndef	SVR4
#include <sys/socket.h>
#endif	SVR4
#include "sundiag_rpcnums.h"
#include "probe.h"
#include "sdrtns.h"             /* sundiag standard header file */
#include "../../lib/include/probe_sundiag.h"
#include "../../lib/include/libonline.h"

#define MAXHOSTNAMELEN  64
#define TIMEOUT_SEC     70
#define TIMEOUT_USEC     0

extern char *hostname;
extern char *get_hostname();
#ifndef	SVR4
extern struct sockaddr_in *get_sockaddr();
extern CLIENT *init_udp_client();
#endif	SVR4

/*
 * parameters: -m - will make device files if missing
 *             -d - turns on debug mode
 *	       -v - turns on verbose mode
 *	       -t - turns on trace mode
 *             -h <hostname> - send RPC messages to <hostname>, otherwise
 *		    host is self
 */

main(argc, argv)
    int     argc;		/* LINT MESSAGE */
    char    **argv;
{
    char **args;
    char *progname;
    int makedevs = 0;
    struct f_devs f_dev;
    extern char *testname_list[];

    func_name = "main";
    TRACE_IN
    versionid = "1.53";
    test_name = argv[0];
    if (strncmp(test_name, "./", 2) == 0)
	test_name += 2;				/* skip the "./" */
    test_id = get_test_id(test_name, testname_list);
    version_id = get_sccs_version (versionid);
    exec_by_sundiag = TRUE;

    if (argv) {
	progname = *argv;
        for (args = ++argv;*args;args++) {
            if ((strcmp(*args, "-m") == 0))
                makedevs = 1;
	    else if ((strcmp(*args, "-d") == 0))
                debug = TRUE;
	    else if ((strcmp(*args, "-v") == 0))
		verbose = TRUE;
	    else if ((strcmp(*args, "-t") == 0))
		trace = TRUE;
            else if ((strcmp(*args, "-h") == 0) && *(args+1)) {
                hostname = *(args+1);
		args++;
	    }
        }
    }

#ifdef	SVR4
    makedevs = 0;		/* -JCH- no "-m" in SVR4 for the time being */
#endif	SVR4

    if(debug || verbose || trace) 
	exec_by_sundiag = FALSE;

    if(hostname == (char *)NULL)
    	hostname = get_hostname();

    device_name = hostname;

    sun_probe(NULL, &f_dev, makedevs);
    send_probe_msg(&f_dev, progname, hostname);
    TRACE_OUT
}

/*
 * send_probe_msg(f_dev) - sends the hardware probing struct f_dev to Sundiag,
 * used to send the probing info, is the main RPC routine for probe/Sundiag
 */
send_probe_msg(f_dev, progname, hostname)
    struct f_devs *f_dev;
    char   *progname, *hostname;
{
    int i;
    struct found_dev *pf;

    func_name = "send_probe_msg";
    TRACE_IN
    if (verbose) {
    	(void) printf("f_dev->cpuname = %s\n", f_dev->cpuname);
    	(void) printf("f_dev->num = %d\n", f_dev->num);
        pf = f_dev->found_dev;
        for (i = 0; i < f_dev->num; i++) {
            (void) printf("found[%d].device_name = %s\n", i, pf->device_name);
            (void) printf("found[%d].unit = %d\n", i, pf->unit);
            (void) printf("found[%d].u_tag.utype = %d\n", i, pf->u_tag.utype);
            switch(pf->u_tag.utype) {
            case GENERAL_DEV:
                (void) printf("found[%d].u_tag.uval.devinfo.status = %d\n", i,
                    pf->u_tag.uval.devinfo.status);
            	break;
            case MEM_DEV:
                (void) printf("found[%d].u_tag.uval.meminfo.amt = %d\n", i,
                    pf->u_tag.uval.meminfo.amt);
            	break;
            case TAPE_DEV:
                (void) printf("found[%d].u_tag.uval.tapeinfo.status = %d\n", i,
                    pf->u_tag.uval.tapeinfo.status);
                (void) printf("found[%d].u_tag.uval.tapeinfo.ctlr = %s\n", i,
                    pf->u_tag.uval.tapeinfo.ctlr);
                (void) printf("found[%d].u_tag.uval.tapeinfo.ctlr_num = %d\n", 
		    i, pf->u_tag.uval.tapeinfo.ctlr_num);
                (void) printf("found[%d].u_tag.uval.tapeinfo.t_type = %d\n", i,
                    pf->u_tag.uval.tapeinfo.t_type);
                break;
            case DISK_DEV:
                (void) printf("found[%d].u_tag.uval.diskinfo.amt = %d\n", i,
                    pf->u_tag.uval.diskinfo.amt);
#ifdef SVR4
            	(void) printf("found[%d].u_tag.uval.diskinfo.logical = %s\n", i,
                    pf->u_tag.uval.diskinfo.logical);
#endif SVR4
            	(void) printf("found[%d].u_tag.uval.diskinfo.status = %d\n", i,
                    pf->u_tag.uval.diskinfo.status);
                (void) printf("found[%d].u_tag.uval.diskinfo.ctlr = %s\n", i,
                    pf->u_tag.uval.diskinfo.ctlr);
                (void) printf("found[%d].u_tag.uval.diskinfo.ctlr_num = %d\n",
		    i, pf->u_tag.uval.diskinfo.ctlr_num);
                break;
            }
        *pf++;
	}
    }    
    if (exec_by_sundiag && !verbose)
	if (send_dev_info(f_dev, hostname)) {
	 	TRACE_OUT
		return;
	}
	else {
	     (void) fprintf(stderr, "%s: RPC msg not sent.\n", progname);
	     exit(1);
        }
  
    TRACE_OUT
}

/******************************************************************************
 * handles client rpc for probe device array data.                            *
 *   return 1 for success, 0 for failure.
 *****************************************************************************/
static  int send_dev_info(f_dev, hostname)
struct f_devs *f_dev;
char   *hostname;
{
#ifdef	SVR4
    struct netconfig	*nconf;
#else	SVR4
    struct sockaddr_in	*server;
#endif	SVR4
    struct timeval timeout;
    enum clnt_stat clnt_stat;
    register CLIENT *client;

    func_name = "send_dev_info";
    TRACE_IN

#ifdef	SVR4
    if ((nconf=getnetconfigent("udp")) == NULL)
    {
      perror("getnetconfigent(udp)");
      TRACE_OUT
      return (0);
    }

    client = clnt_tp_create(hostname, SUNDIAG_PROG, SUNDIAG_VERS, nconf);
    if (client == (CLIENT *)NULL)
    {
      clnt_pcreateerror("clnt_tp_create");
      TRACE_OUT
      return (0);
    }
#else	SVR4
    server = get_sockaddr(hostname, AF_INET, 0);
    if ((client=init_udp_client(server, (u_long)SUNDIAG_PROG,
                                 (u_long)SUNDIAG_VERS)) == NULL)
    {
      TRACE_OUT
      return (0);
    }
#endif	SVR4

    timeout.tv_sec = TIMEOUT_SEC;
    timeout.tv_usec = TIMEOUT_USEC;

    clnt_stat = clnt_call(client, (u_long)PROBE_DEVS, xdr_f_devs,
                (char *)f_dev, xdr_void, (char *)NULL, timeout);

    if (clnt_stat != RPC_SUCCESS) {
        clnt_perror (client, "clnt_call");
	TRACE_OUT
        return(0);
    }

    clnt_destroy(client);
    TRACE_OUT
    return(1);
}

/* dummy routine to to satisfy sundiag test code requirement. */
int
clean_up()
{
    func_name = "clean_up";
    TRACE_IN
    TRACE_OUT
}
