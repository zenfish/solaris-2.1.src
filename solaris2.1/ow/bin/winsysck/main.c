#ident "@(#)main.c	1.6 90/11/02 winsysck SMI"

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * winsysck - determine which window system protocols are available
 *
 * usage: winsysck [ -va ] [ -display display_name ] protocol [...]
 *
 * options:
 *   -a  check every protocol listed, rather than stopping after
 *       the first one.
 *   -v  print the first available protocol (or every available
 *       protocol, with the -a option) to stdout.
 *   -display display_name
 *       use the display display_name for X11 connections instead of
 *	 the one specified by the $DISPLAY environment variable.
 *
 * protocols:
 *   x11
 *       The X11 protocol.
 *   news
 *       The NeWS protocol.
 *   x11news
 *       Both the X11 and the NeWS protocols, and both connect to
 *       the same server.
 *   sunview
 *       The SunView protocol.
 * 
 * exit status:
 *    0  if any listed protocols are available
 *    1  if no listed protocols are available
 *    2  usage error
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/time.h>
#include "news-procs.h"

char* cmdname;
void
usage () {
    fprintf(stderr, "usage: %s %s\n\t%s\n", cmdname,
	    "[-va] [-display display_name] protocol [...]",
	    "protocol can be one of: x11 news x11news sunview");
    exit(2);
}

/*
 * Keep track of what protocols we're checking, and in what order.
 */

#define PROTO_NONE	0
#define PROTO_X11	1
#define PROTO_NeWS	2
#define PROTO_X11NeWS	3
#define PROTO_SunView	4
#define N_PROTO		4

int proto_list[N_PROTO], n_proto;

void
AddProto(proto)
int proto;
{
    int i;
    for (i=0; i<N_PROTO; i++) {
	if (proto_list[i]==proto) {
	    return;
	}
    }
    proto_list[n_proto++]=proto;
}

/*
 * Keep track of the options specified.
 */
int verbose, showall;

char* display_name=NULL;

/*
 * Parse the options.
 */

void
Parse (argc,argv)
int argc;
char* argv[];
{
    for (;argc > 1; argv++, argc--) {
	if (argv[1][0] == '-') {
	    if (!strcmp(argv[1], "-display")) {
		display_name=argv[2];
		argv++;
		argc--;
		continue;
	    }
	    for (; argv[1][1]; argv[1]++) {
	        switch (argv[1][1]) {
	        case 'a':
		    showall++;
		    break;
		case 'v':
		    verbose++;
		    break;
		default:
		    fprintf(stderr, "%s: -%c: unknown option\n",
			    cmdname,argv[1][1]);
		    usage();
	        }
	    }
	}
	else {
	    if (!strcmp(argv[1], "x11")) {
		AddProto(PROTO_X11);
	    } else if (!strcmp(argv[1], "news")) {
		AddProto(PROTO_NeWS);
	    } else if (!strcmp(argv[1], "x11news")) {
		AddProto(PROTO_X11NeWS);
	    } else if (!strcmp(argv[1], "sunview")) {
		AddProto(PROTO_SunView);
	    } else {
		fprintf(stderr, "%s: %s: unknown protocol\n",
			cmdname,argv[1]);
		usage();
	    }
	}
    }
    if (!n_proto) {
	fprintf(stderr, "%s: no protocols specified\n",
		cmdname);
	usage();
    }
}

/*
 * Try connecting via the specified protocols.
 */
void
Probe(){
    int i, found=0;
    for(i=0; (i < N_PROTO) && (proto_list[i] != PROTO_NONE); i++) {
	switch (proto_list[i]) {
	case PROTO_X11:
	    if (ConnectToX(display_name)) {
		found++;
		if (verbose) printf("%s\n","x11");
	        DisconnectFromX();
		if (!showall) exit(0);
	    }
	    break;
	case PROTO_NeWS:
	    if (ConnectToNeWS()) {
		found++;
		if (verbose) printf("%s\n","news");
	        DisconnectFromNeWS();
		if (!showall) exit(0);
	    }
	    break;
	case PROTO_X11NeWS:
	    if (ConnectToX(display_name)) {
	        if (ConnectToNeWS()) {
		    if (CheckXNeWS()) {
		        found++;
			if (verbose) printf("%s\n","x11news");
			if (!showall) {
			    DisconnectFromNeWS();
			    DisconnectFromX();
			    exit(0);
			}
		    }
	            DisconnectFromNeWS();
	        }
	        DisconnectFromX();
	    }
	    break;
	case PROTO_SunView:
	    if (ConnectToSunView()) {
		found++;
		if (verbose) printf("%s\n","sunview");
	        DisconnectFromSunView();
		if (!showall) exit(0);
	    }
	    break;
	default:
	    fprintf(stderr, "%s: WSGO: proto_list[%d]==%d\n",
		    cmdname,i,proto_list[i]);
	}
    }
    exit(!found);
}

/*
 * Verify that the X11 connection and the NeWS connection are
 * connected to the same server:
 *
 *	- write a property to the root window via X11
 *	- read the property from the root window via NeWS
 *	- compare the values to make sure they match
 *
 * The name of the property uses this process's PID, and the
 * value written is a timestamp, so the odds of collision are
 * pretty low.
 */

int
CheckXNeWS () {
    struct timeval ts_original,*ts_return;
    char str[(sizeof(struct timeval))+1];	/* need room for null byte */
    int result;
    char prop_name[100];

    ts_return=(struct timeval *)str;		/* ts_return aliases str */

    gettimeofday(&ts_original,NULL);
    sprintf(prop_name,"_SUN_WINSYSCK_IDENT_%d",getpid());

    x_write_prop(&ts_original,prop_name);

    ps_read_prop(str, sizeof(struct timeval), prop_name, &result);
    if (!result) {
	return(0);
    }

    result=((ts_original.tv_sec  == ts_return->tv_sec) &&
	    (ts_original.tv_usec == ts_return->tv_usec));
    x_remove_prop(prop_name);
    return(result);
}

void
main (argc,argv)
int argc;
char* argv[];
{
    cmdname=argv[0];
    Parse(argc,argv);
    Probe();
    exit(0);
}
