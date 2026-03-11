/*
 *
 * tt_options.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _TT_OPTIONS_H
#define _TT_OPTIONS_H
/* 
 * This file controls any compilation-time options. The current set of
 * options is:
 * 
 * OPT_UNIX_SOCKET_RPC -- if defined then code to do rpc over unix
 *                        sockets is enabled (speeds up intra-system rpcs). 
 * 
 * OPT_TLI -- if defined then rpc code is compiled for the new
 *            transport-independent rpc
 * 
 * OPT_DLOPEN_X11 -- if defined then any code that would use libX11 will
 *                   attempt to dlopen it at runtime rather than require
 *                   the application to link with the library.
 *
 * OPT_DLOPEN_CE -- if defined then any code that would use libce will
 *                   attempt to dlopen it at runtime rather than require
 *                   the application to link with the library.
 *
 * OPT_ADDMSG_DIRECT -- if defined then messages are sent directly
 *			down a client's signalling fd rather than
 *			incurring an additional rpc. 
 *
 * OPT_SECURE_RPC -- if defined then code for implementing DES authorization
 *	             is included.
 *
 * OPT_CLASSING_ENGINE -- if defined, code is included to store and
 *			  retrieve type data in the OpenWindows Classing
 *	          	  Engine.  If not defined, type data is stored
 *			  only in XDR format files.
 *
 * OPT_PATCH -- if defined, build patch info into objects
 */

/* 
 * WARNING: This file isn't universally included. Adding a new option
 * entails ensuring that this file is properly included in all the files
 * that depend on that option. This is done to minimize re-compile time
 * every time options are changed.
 */

#if defined(sun) && !defined(SVR4) /* i.e. SunOS 4.x */

#define OPT_UNIX_SOCKET_RPC 
#undef  OPT_TLI 
        /* for 4.1.1 systems turning on any dlopen features on the    */
	/* client side would break clients with ld errors unless they */
	/* linked with -ldl. OPT_DLOPEN_CE is ok since clients don't  */
	/* ever execute ce_* functions.				      */
#undef  OPT_DLOPEN_X11 
#define OPT_DLOPEN_CE 
#undef  OPT_ADDMSG_DIRECT 
#define OPT_SECURE_RPC 
#define OPT_CLASSING_ENGINE 
#undef	OPT_PATCH

#elif defined(sun) && defined(SVR4) /* i.e. SunOS 5.x and subsequent */

#undef  OPT_UNIX_SOCKET_RPC 
#define OPT_TLI 
#define OPT_DLOPEN_X11 
#define OPT_DLOPEN_CE 
#undef  OPT_ADDMSG_DIRECT 
#define OPT_SECURE_RPC 
#define OPT_CLASSING_ENGINE 

#elif defined(sgi)

#define OPT_UNIX_SOCKET_RPC 
#undef  OPT_TLI 
#undef  OPT_DLOPEN_X11 
#undef  OPT_DLOPEN_CE 
#undef  OPT_ADDMSG_DIRECT 
#undef  OPT_SECURE_RPC 
#undef  OPT_CLASSING_ENGINE 

#else

/* Unknown configuration, complain */
}}}} You must edit lib/tt_options.h and add a section defining the options for your configuration.

#endif

#endif				/* _TT_OPTIONS_H */
