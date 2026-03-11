/*
 * @(#)X11.h 24.4 91/03/13
 */

/*-
 * 	X11.h:	Stubs for X11.
 *
 *	(C) Copyright 1987 Sun Microsystems, Inc.
 * 
 */

#ifndef _X11_H
#define	_X11_H

#include <NeWS/PostScript.h>
#define MAX_REQUEST_SIZE 16384

/*
 * limit of damage rectangles we'll send individually.  with more
 * than this we send the bbox of the damage area.
 *
 * this number should probably be tuned
 */
#define	MAX_RECTS_TO_SEND	20

#define Bool int	/* from Xlib.h (!) */


/* One line funcs to macros, all from X11.c */

#ifdef DEBUG
#define InitNewClient(client) { \
				  client->requestLogIndex = 0; \
				  SendConnectionSetupInfo(client); \
				  }
#else
#define InitNewClient(client) { SendConnectionSetupInfo(client); }
#endif

#define GetHosts(data,pnHosts,pEnabled) 0

extern void SaveScreens();
#define ScreenSaverOff() SaveScreens(SCREEN_SAVER_FORCER, ScreenSaverReset)
#define ScreenSaverOn() SaveScreens(SCREEN_SAVER_FORCER, ScreenSaverActive)

#define ClientSwapped(client) ((client)->swapped)

#define ClientId(client) ((client)->index)

#define request_length(req,client) \
  ((client->swapped ? lswaps((req)->length) : (req)->length) << 2)



/*
 * I/O related functionality
 */

typedef struct _connectionBuffer {
    struct _connectionBuffer *next;	/* free list link */
    int size;				/* size of buffer */
    unsigned char *buf;			/* buffer pointer */
    int lenLastReq;			/* for ResetCurrentRequest */
} ConnectionBuffer, *ConnectionBufferPtr;


extern void (* ReplySwapVectorNoWrite[256]) ();


/*
 * Get a request buffer.
 */
#ifdef __STDC__

#define GetReply(type, rep) { \
    rep = (x##type##Reply *)_GetReply(client, SIZEOF(x##type##Reply)); \
    if (!rep) /* assume that MarkClientException has been done */ \
	return (BadAlloc); \
}

#define GetReplyWithData(type, rep, datalen, data) { \
    rep = (x##type##Reply *) _GetReply(client, \
		SIZEOF(x##type##Reply) + datalen); \
    if (!rep) /* assume that MarkClientException has been done */ \
	return (BadAlloc); \
    data = ((pointer) rep + SIZEOF(x##type##Reply)); \
}

#define UngetReply(type, datalen) \
    (void) _UngetReply(client, SIZEOF(x##type##Reply) + datalen);

#define SwapReply(type, reply) { \
    if (client->swapped) \
      (*ReplySwapVectorNoWrite[((xReq *)client->requestBuffer)->reqType]) \
           (client, SIZEOF(x##type##Reply), reply); \
}



#else

#define GetReply(type, rep) { \
    rep = (x/**/type/**/Reply *)_GetReply(client, SIZEOF(x/**/type/**/Reply)); \
    if (!rep) /* assume that MarkClientException has been done */ \
	return (BadAlloc); \
}

#define GetReplyWithData(type, rep, datalen, data) { \
    rep = (x/**/type/**/Reply *) _GetReply(client, \
		SIZEOF(x/**/type/**/Reply) + datalen); \
    if (!rep) /* assume that MarkClientException has been done */ \
	return (BadAlloc); \
    data = ((pointer) rep + SIZEOF(x/**/type/**/Reply)); \
}

#define UngetReply(type, datalen) \
    (void) _UngetReply(client, SIZEOF(x/**/type/**/Reply) + datalen);

#define SwapReply(type, reply) { \
    if (client->swapped) \
      (*ReplySwapVectorNoWrite[((xReq *)client->requestBuffer)->reqType]) \
           (client, SIZEOF(x/**/type/**/Reply), reply); \
}

#endif /* __STDC__ */


#endif	/* _X11_H */
