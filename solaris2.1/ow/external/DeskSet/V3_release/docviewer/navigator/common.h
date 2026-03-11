#ifndef	_COMMON_H
#define	_COMMON_H

#ident "@(#)common.h	1.41 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>


/*
 * Forward declarations for common classes
 */
class	WINMGR;
class	NOTIFY;
class	RPC_CLNT;
class	ABCLIENT;
class	CONSOLE;

/*
 * Globals
 */
extern WINMGR	*winmgr;	// UI manager
extern NOTIFY	*notify;	// message manager
extern RPC_CLNT	*rpcmgr;	// rpc interface to DocViewer
extern ABCLIENT	*answerbook;	// AnswerBook client-side interface
extern CONSOLE	console;	// where (some) error messages go to

#endif	_COMMON_H
