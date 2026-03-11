/*
 * @(#)errmsg.c	1.3 9/17/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc. 
 *
 *	Network test error message file.
 */


/* System error messages */
char er_open[]=		"Unable to open %s (%s)";
char er_ioctl[]=	"Bad ioctl %s (%s)";
char er_mem[]=		"Unable to allocate %d bytes of memory (%s)";
char er_syscall[]=	"System call %s returned %d (%s)";
char er_netent[]=	"Unable to map network entry for %s (%s)";
char er_rpcbc[]=	"RPC broadcast failure (%s)";

/* Test error messages */
char er_device[]=	"Interface %s not configured in system";
char er_arp[]=		"Unable to resolve %s ether address";
char er_rcvicmp[]=	"ICMP echo reply timeout from %s";
char er_rcvlen[]=	"ICMP echo reply incorrect length, exp %d obs %d";
char er_rcvdata[]=	"ICMP echo reply length %d, data mismatch at byte %d, exp 0x%02x obs 0x%02x";
char er_icmptarget[]=	"Unable to find test target using ICMP echo";
char er_target[]=	"Unable to find any test target";
char er_targets[]=	"Unable to find necessary test targets for the ethernet switch";

