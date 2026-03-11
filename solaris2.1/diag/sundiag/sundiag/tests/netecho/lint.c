/*
 * @(#)lint.c	1.3 9/17/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
/*LINTLIBRARY*/

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netinet/in.h>
#include <netinet/if_ether.h>


int errno;
int debug;
int verbose;
int quick_test;
int instances, which_instances;
int single_pass;
char *versionid;
char *device_name;
char *func_name;

char *errmsg(n) { return ""; }
void test_init(c, v, p, r, s) char **v; int (*p)(), (*r)(); char *s; {}
void test_end() {}
void trace_before(s) char *s; {}
void trace_after(s) char *s; {}
/*VARARGS3*/
void send_message(r, t, s, a) char *s; {}

struct ether_addr *ether_aton(a) char *a; { return (struct ether_addr *)0; }
char *ether_ntoa(n) struct ether_addr *n; { return ""; }
ether_ntohost(h, n) char *h; struct ether_addr *n; { return 0; }


