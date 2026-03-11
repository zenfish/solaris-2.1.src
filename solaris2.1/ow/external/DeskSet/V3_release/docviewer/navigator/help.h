#ifndef _help_already_included_
#define _help_already_included_

#ident "@(#)help.h	1.3 91/02/19 Copyright 1990 Sun Microsystems, Inc."

// Default help RPC interface.
#define HELPREQUEST			1
#define HELPDEFAULTSERVER		"docviewer"
#define HELPDEFAULTPROG			100040
#define HELPVERS			1
#define HELPDATAMAX			1024

typedef struct STRUCT_TAG(Help_request) {
	char   *data;		// client data
	int	x,		// screen x coordinate
		y;		// screen y coordinate
	int	pid;		// requesting process (client) pid
	int	seq;		// request sequence number
} Help_request;

#endif _help_already_included_






















