/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)snoop_nlm.c	1.3	92/02/12 SMI"	/* SunOS	*/

#include <sys/types.h>
#include <setjmp.h>

#ifdef notdef
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/rpc_msg.h>
#endif notdef
#include <rpcsvc/nlm_prot.h>
#include "snoop.h"

extern char *dlc_header;
extern jmp_buf xdr_err;

interpret_nlm(flags, type, xid, vers, proc, data, len)
	int flags, type, xid, vers, proc;
	char *data;
	int len;
{
	switch (vers) {
	case 1:	interpret_nlm_1(flags, type, xid, vers, proc, data, len);
		break;
	case 3:	interpret_nlm_3(flags, type, xid, vers, proc, data, len);
		break;
	}
}

enum nlm_stats show_stat();
char *nameof_stat();
char *sum_netobj();
char *sum_lock();


/*------------  V E R S I O N   1  ----------------------------------*/

static char *procnames_short_1[] = {
	"Null",		/* 0 */
	"TEST",		/* 1 */
	"LOCK",		/* 2 */
	"CANCEL",	/* 3 */
	"UNLOCK",	/* 4 */
	"GRANTED",	/* 5 */
	"TEST MSG",	/* 6 */
	"LOCK MSG",	/* 7 */
	"CANCEL MSG",	/* 8 */
	"UNLOCK MSG",	/* 9 */
	"GRANTED MSG",	/* 10 */
	"TEST RES",	/* 11 */
	"LOCK RES",	/* 12 */
	"CANCEL RES",	/* 13 */
	"UNLOCK RES",	/* 14 */
	"GRANTED RES",	/* 15 */
};

static char *procnames_long_1[] = {
	"Null procedure",	/* 0 */
	"Test",			/* 1 */
	"Lock",			/* 2 */
	"Cancel",		/* 3 */
	"Unlock",		/* 4 */
	"Granted",		/* 5 */
	"Test message",		/* 6 */
	"Lock message",		/* 7 */
	"Cancel message",	/* 8 */
	"Unlock message",	/* 9 */
	"Granted message",	/* 10 */
	"Test Resource",	/* 11 */
	"Lock Resource",	/* 12 */
	"Cancel Resource",	/* 13 */
	"Unlock Resource",	/* 14 */
	"Granted Resource",	/* 15 */
};

interpret_nlm_1(flags, type, xid, vers, proc, data, len)
	int flags, type, xid, vers, proc;
	char *data;
	int len;
{
	char *line;
	int i;

	if (flags & F_SUM) {
		if (setjmp(xdr_err)) {
			return;
		}

		line = get_sum_line();

		if (type == CALL) {
			(void) sprintf(line,
				"NLM C %s",
				procnames_short_1[proc]);
			line += strlen(line);
			switch (proc) {
			case NLM_TEST:
			case NLM_GRANTED:
			case NLM_TEST_MSG:
			case NLM_GRANTED_MSG:
				/* testargs */
				(void) strcat(line, sum_netobj());
				(void) getxdr_u_long();
				(void) strcat(line, sum_lock());
				break;
			case NLM_LOCK:
			case NLM_LOCK_MSG:
				/* lockargs */
				(void) strcat(line, sum_netobj());
				(void) getxdr_u_long(); /* Block */
				(void) getxdr_u_long(); /* Excl */
				(void) strcat(line, sum_lock());
				break;
			case NLM_CANCEL:
			case NLM_CANCEL_MSG:
				/* cancargs */
				(void) strcat(line, sum_netobj());
				(void) getxdr_u_long(); /* Block */
				(void) getxdr_u_long(); /* Excl */
				(void) strcat(line, sum_lock());
				break;
			case NLM_UNLOCK:
			case NLM_UNLOCK_MSG:
				/* unlockargs */
				(void) strcat(line, sum_netobj());
				(void) strcat(line, sum_lock());
				break;
			case NLM_TEST_RES:
				/* testres */
				(void) strcat(line, sum_netobj());
				(void) strcat(line,
				   getxdr_u_long() == nlm_denied ?
					" Denied" : " OK");
				break;
			case NLM_LOCK_RES:
			case NLM_CANCEL_RES:
			case NLM_UNLOCK_RES:
			case NLM_GRANTED_RES:
				/* res */
				(void) strcat(line, sum_netobj());
				(void) strcat(line, " ");
				(void) strcat(line,
					nameof_stat(getxdr_u_long()));
				break;
			}
			check_retransmit(line, xid);
		} else {
			(void) sprintf(line, "NLM R %s ",
				procnames_short_1[proc]);
			line += strlen(line);
			switch (proc) {
			case NLM_TEST:
				/* testres */
				(void) strcat(line, sum_netobj());
				(void) strcat(line,
				   getxdr_u_long() == nlm_denied ?
					"Denied" : "OK");
				break;
			case NLM_LOCK:
			case NLM_CANCEL:
			case NLM_UNLOCK:
			case NLM_GRANTED:
				/* res */
				(void) strcat(line, sum_netobj());
				(void) strcat(line, " ");
				(void) strcat(line,
					nameof_stat(getxdr_u_long()));
				break;
			}
		}
	}

	if (flags & F_DTAIL) {
		show_header("NLM:  ", "Network Lock Manager", len);
		show_space();
		if (setjmp(xdr_err)) {
			return;
		}
		(void) sprintf(get_line(0, 0),
			"Proc = %d (%s)",
			proc, procnames_long_1[proc]);
		if (type == CALL) {
			switch (proc) {
			case NLM_TEST:
			case NLM_GRANTED:
			case NLM_TEST_MSG:
			case NLM_GRANTED_MSG:
				show_testargs();
				break;
			case NLM_LOCK:
			case NLM_LOCK_MSG:
				show_lockargs();
				break;
			case NLM_CANCEL:
			case NLM_CANCEL_MSG:
				show_cancargs();
				break;
			case NLM_UNLOCK:
			case NLM_UNLOCK_MSG:
				show_unlockargs();
				break;
			case NLM_TEST_RES:
				show_testres();
				break;
			case NLM_LOCK_RES:
			case NLM_CANCEL_RES:
			case NLM_UNLOCK_RES:
			case NLM_GRANTED_RES:
				show_res();
				break;
			}
		} else {
			switch (proc) {
			case NLM_TEST:
				show_testres();
				break;
			case NLM_LOCK:
			case NLM_CANCEL:
			case NLM_UNLOCK:
			case NLM_GRANTED:
				show_res();
				break;
			case NLM_TEST_MSG:
			case NLM_LOCK_MSG:
			case NLM_CANCEL_MSG:
			case NLM_UNLOCK_MSG:
			case NLM_GRANTED_MSG:
			case NLM_TEST_RES:
			case NLM_LOCK_RES:
			case NLM_CANCEL_RES:
			case NLM_UNLOCK_RES:
			case NLM_GRANTED_RES:
				break;
			}
		}
		show_trailer();
	}
}

char *
sum_netobj()
{
	int i, l, sz;
	int sum = 0;
	static char buff[32];

	sz = getxdr_u_long();
	for (i = 0 ; i < sz ; i += 4) {
		l =  getxdr_long();
		sum ^= (l >> 16) ^ l;
	}
	(void) sprintf(buff, " F=%04X", sum & 0xFFFF);
	return (buff);
}

show_netobj(s)
	char *s;
{
	int sz, chunk;
	char *p;
	char buff[64];
	int needspace;

	sz = getxdr_u_long();
	needspace = sz > 16;
	(void) strcpy(buff, s);

	while (sz > 0) {
		chunk = sz > 16 ? 16 : sz;
		sz -= 16;
		(void) showxdr_hex(chunk, buff);
		for (p = buff ; *p != '%' ; p++)
			*p = ' ';
	}
	if (needspace)
		show_space();
}

char *
sum_lock()
{
	static char buff[LM_MAXSTRLEN + 1];
	int sz, id, off, len;

	(void) getxdr_string(buff, LM_MAXSTRLEN); /* Caller */
	sz = getxdr_u_long();	/* Fh */
	xdr_skip(sz);
	sz = getxdr_u_long();	/* Owner */
	xdr_skip(sz);
	id  = getxdr_u_long();
	off = getxdr_u_long();
	len = getxdr_u_long();
	(void) sprintf(buff, " PID=%d Region=%d:%d", id, off, len);
	return (buff);
}

show_lock()
{
	showxdr_string(LM_MAXSTRLEN, "Caller = %s");
	show_netobj("Filehandle = %s");
	show_netobj("Lock owner = %s");
	showxdr_u_long("Svid = %d (process id)");
	showxdr_u_long("Offset = %d bytes");
	showxdr_u_long("Length = %d bytes");
}

show_cancargs()
{
	show_netobj("Cookie = %s");
	showxdr_u_long("Block = %d");
	showxdr_u_long("Exclusive = %d");
	show_lock();
}

show_lockargs()
{
	show_netobj("Cookie = %s");
	showxdr_u_long("Block = %d");
	showxdr_u_long("Exclusive = %d");
	show_lock();
	showxdr_u_long("Reclaim = %d");
	showxdr_u_long("State = %d");
}

show_unlockargs()
{
	show_netobj("Cookie = %s");
	show_lock();
}

show_testargs()
{
	show_netobj("Cookie = %s");
	showxdr_u_long("Exclusive = %d");
	show_lock();
}

show_res()
{
	show_netobj("Cookie = %s");
	(void) show_stat();
}

char *
nameof_stat(s)
	u_int s;
{
	switch ((enum nlm_stats) s) {
	case nlm_granted:	return ("granted");	
	case nlm_denied:	return ("denied");	
	case nlm_denied_nolocks:return ("denied (no locks)");	
	case nlm_blocked:	return ("blocked");	
	case nlm_denied_grace_period: return ("denied (grace period)");	
	case nlm_deadlck:	return("deadlock");
	default:		return ("?");
	}
}

enum nlm_stats
show_stat()
{
	enum nlm_stats s;

	s = (enum nlm_stats) getxdr_u_long();
	(void) sprintf(get_line(0, 0),
		"Status = %d (%s)",
		s, nameof_stat(s));

	return (s);
}

show_testres()
{
	show_netobj("Cookie = %s");
	if (show_stat() == nlm_denied) {
		showxdr_u_long("Exclusive = %d");
		showxdr_u_long("Svid = %d (process id)");
		show_netobj("Owner handle = %s");
		showxdr_u_long("Offset = %d bytes");
		showxdr_u_long("Length = %d bytes");
	} 
}


/*------------  V E R S I O N   3  ----------------------------------*/

char *nameof_mode();
char *nameof_access();

static char *procnames_short_3[] = {
	"Null",		/* 0 */
	"SHARE",	/* 1 */
	"UNSHARE",	/* 2 */
	"LOCK",		/* 3 */
	"FREEALL",	/* 4 */
};

static char *procnames_long_3[] = {
	"Null procedure",	/* 0 */
	"Share",		/* 1 */
	"Unshare",		/* 2 */
	"Lock",			/* 3 */
	"Free all",		/* 4 */
};

interpret_nlm_3(flags, type, xid, vers, proc, data, len)
	int flags, type, xid, vers, proc;
	char *data;
	int len;
{
	char *line, *pl;
	int i;

	if (flags & F_SUM) {
		if (setjmp(xdr_err)) {
			return;
		}

		line = get_sum_line();

		if (type == CALL) {
			(void) sprintf(line,
				"NLM C %s",
				procnames_short_3[proc]);
			line += strlen(line);
			switch (proc) {
			case NLM_SHARE:
			case NLM_UNSHARE:
			case NLM_NM_LOCK:
				(void) sprintf(line,
					" %s", sum_netobj());	
				break;
			case NLM_FREE_ALL:
				break;
			}
			check_retransmit(line, xid);
		} else {
			(void) sprintf(line, "NLM R %s ",
				procnames_short_3[proc]);
			line += strlen(line);
			switch (proc) {
			case NLM_SHARE:
			case NLM_UNSHARE:
			case NLM_NM_LOCK:
				pl = sum_netobj();
				i = getxdr_u_long();
				sprintf(line, "%s %s",
					pl, nameof_stat(i));
				break;
			case NLM_FREE_ALL:
				break;
			}
		}
	}

	if (flags & F_DTAIL) {
		show_header("NLM:  ", "Network Lock Manager", len);
		show_space();
		if (setjmp(xdr_err)) {
			return;
		}
		(void) sprintf(get_line(0, 0),
			"Proc = %d (%s)",
			proc, procnames_long_3[proc]);
		if (type == CALL) {
			switch (proc) {
			case NLM_SHARE:
			case NLM_UNSHARE:
				show_shareargs();
				break;
			case NLM_NM_LOCK:
				show_lockargs();
				break;
			case NLM_FREE_ALL:
				show_notify();
				break;
			}
		} else {
			switch (proc) {
			case NLM_SHARE:
			case NLM_UNSHARE:
				show_shareres();
				break;
			case NLM_NM_LOCK:
				show_res();
				break;
			case NLM_FREE_ALL:
				break;
			}
		}
		show_trailer();
	}
}

char *
nameof_mode(m)
	u_int m;
{
	switch ((enum fsh_mode) m) {
	case fsm_DN:	return("deny none");
	case fsm_DR:	return("deny read");
	case fsm_DW:	return("deny write");
	case fsm_DRW:	return("deny read/write");
	default:	return("?");
	}
}

char *
nameof_access(a)
	u_int a;
{
	switch ((enum fsh_access) a) {
	case fsa_NONE:	return("?");
	case fsa_R:	return("read only");
	case fsa_W:	return("write only");
	case fsa_RW:	return("read/write");
	default:	return("?");
	}
}

show_nlm_mode()
{
	enum fsh_mode m;

	m = (enum fsh_mode) getxdr_u_long();
	(void) sprintf(get_line(0, 0),
		"Mode = %d (%s)",
		m, nameof_mode(m));
}

show_nlm_access()
{
	enum fsh_access a;

	a = (enum fsh_access) getxdr_u_long();
	(void) sprintf(get_line(0, 0),
		"Mode = %d (%s)",
		a, nameof_access(a));
}

show_share()
{
	showxdr_string(LM_MAXSTRLEN, "Caller = %s");
	show_netobj("Filehandle = %s");
	show_netobj("Lock owner = %s");
	show_nlm_mode();
	show_nlm_access();
}

show_shareargs()
{
	show_netobj("Cookie = %s");
	show_share();
	showxdr_u_long("Reclaim = %d");
}

show_shareres()
{
	show_netobj("Cookie = %s");
	(void) show_stat();
	showxdr_long("Sequence = %d");
}

show_notify()
{
	showxdr_string(MAXNAMELEN, "Name = %s");
	showxdr_long("State = %d");
}
