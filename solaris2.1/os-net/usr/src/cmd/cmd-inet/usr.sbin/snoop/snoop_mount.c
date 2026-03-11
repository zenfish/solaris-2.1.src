/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)snoop_mount.c	1.4	92/08/25 SMI"	/* SunOS	*/

#include <sys/types.h>
#include <sys/errno.h>
#include <setjmp.h>
#include <sys/tiuser.h>

#include <rpc/types.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <rpc/rpc_msg.h>
#include <nfs/nfs.h>
#include <rpcsvc/mount.h>
#include "snoop.h"

extern char *dlc_header;
extern jmp_buf xdr_err;

char *sum_mountfh();
char *sum_exports();
char *sum_mounts();

static char *procnames_short[] = {
	"Null",			/*  0 */
	"Mount",		/*  1 */
	"Get mount list",	/*  2 */
	"Unmount",		/*  3 */
	"Unmountall",		/*  4 */
	"Get export list",	/*  5 */
	"Get export list",	/*  6 */
	"PATHCONF",		/*  7 */
};

static char *procnames_long[] = {
	"Null procedure",		/*  0 */
	"Add mount entry",		/*  1 */
	"Return mount entries",		/*  2 */
	"Remove mount entry",		/*  3 */
	"Remove all mount entries",	/*  4 */
	"Return export list",		/*  5 */
	"Return export list",		/*  6 */
	"Get POSIX Pathconf info",	/*  7 */
};

interpret_mount(flags, type, xid, vers, proc, data, len)
	int flags, type, xid, vers, proc;
	char *data;
	int len;
{
	char *line;
	char buff[1024];

	if (flags & F_SUM) {
		if (setjmp(xdr_err)) {
			return;
		}

		line = get_sum_line();

		if (type == CALL) {
			(void) sprintf(line,
				"MOUNT C %s",
				procnames_short[proc]);
			line += strlen(line);
			switch (proc) {
			case MOUNTPROC_MNT:
			case MOUNTPROC_UMNT:
				(void) sprintf(line," %s",
					getxdr_string(buff, 1024));
				break;
			case MOUNTPROC_DUMP:
			case MOUNTPROC_UMNTALL:
			case MOUNTPROC_EXPORT:
			case MOUNTPROC_EXPORTALL:
#ifdef MOUNTPROC_PATHCONF
			case MOUNTPROC_PATHCONF:
#endif
				break;
			default:
				break;
			}

			check_retransmit(line, xid);
		} else {
			(void) sprintf(line, "MOUNT R %s ",
				procnames_short[proc]);
			line += strlen(line);
			switch (proc) {
			case MOUNTPROC_MNT:
				if (sum_mountstat(line) == 0) {
					line += strlen(line);
					(void) sprintf(line, sum_mountfh());
				}
				break;
			case MOUNTPROC_DUMP:
				(void) sprintf(line, sum_mounts());
				break;
			case MOUNTPROC_UMNT:
			case MOUNTPROC_UMNTALL:
				(void) sprintf(line, "reply");
				break;
			case MOUNTPROC_EXPORT:
			case MOUNTPROC_EXPORTALL:
				line += strlen(line);
				(void) sprintf(line, sum_exports());
				break;
#ifdef MOUNTPROC_PATHCONF
			case MOUNTPROC_PATHCONF:
#endif
				break;
			default:
				break;
			}
		}
	}

	if (flags & F_DTAIL) {
		show_header("MOUNT:", "NFS MOUNT", len);
		show_space();
		if (setjmp(xdr_err)) {
			return;
		}
		(void) sprintf(get_line(0, 0),
			"Proc = %d (%s)",
			proc, procnames_long[proc]);
		if (type == CALL)
			mountcall(proc);
		else
			mountreply(proc);
		show_trailer();
	}
}

/*
 *  Print out version 1 & 2 MOUNT call packets
 */
mountcall(proc)
	int proc;
{
	switch(proc) {
	case MOUNTPROC_MNT:
	case MOUNTPROC_UMNT:
		(void) showxdr_string(1024, "Directory = %s");
		break;
	case MOUNTPROC_DUMP:
	case MOUNTPROC_UMNTALL:
	case MOUNTPROC_EXPORT:
	case MOUNTPROC_EXPORTALL:
#ifdef MOUNTPROC_PATHCONF
	case MOUNTPROC_PATHCONF:
#endif
		break;
	default:
		break;
	}
}

/*
 *  Print out version 1 & 2 MOUNT reply packets
 */
mountreply(proc)
	int proc;
{
	switch(proc) {
	case MOUNTPROC_MNT:
		if (detail_mountstat() == 0) {
			detail_mountfh();
		}
		break;
	case MOUNTPROC_DUMP:
		detail_mounts();
		break;
	case MOUNTPROC_UMNT:
	case MOUNTPROC_UMNTALL:
		(void) detail_mountstat();
		break;
	case MOUNTPROC_EXPORT:
	case MOUNTPROC_EXPORTALL:
		detail_exports();
		break;
#ifdef MOUNTPROC_PATHCONF
	case MOUNTPROC_PATHCONF:
#endif
		break;
	default:
		break;
	}
}

int
sum_mountstat(line)
	char *line;
{
	u_long status;
	extern int sys_nerr;
	extern char *sys_errlist[];
	char *str;

	status = getxdr_u_long();
	if (status == 0)
		str = "OK";
	else if (status < sys_nerr)
		str = sys_errlist[status];
	else
		str = "";
	(void) strcpy(line, str);
	return ((int) status);
}

detail_mountstat()
{
	u_long status;
	extern int sys_nerr;
	extern char *sys_errlist[];
	char *str;

	status = getxdr_u_long();
	if (status == 0)
		str = "OK";
	else if (status < sys_nerr)
		str = sys_errlist[status];
	else
		str = "";

	(void) sprintf(get_line(0, 0), "Status = %d (%s)", status, str);
		
	return ((int) status);
}

char *
sum_mountfh()
{
	int i, l;
	int fh = 0;
	static char buff[8];

	for (i = 0 ; i < NFS_FHSIZE ; i += 4) {
		l =  getxdr_long();
		fh ^= (l >> 16) ^ l;
	}
	(void) sprintf(buff, " FH=%04X", fh & 0xFFFF);
	return (buff);
}

detail_mountfh()
{
	(void) showxdr_hex(NFS_FHSIZE / 2, "File handle = %s");
	(void) showxdr_hex(NFS_FHSIZE / 2, "              %s");
}

char *
sum_exports()
{
	static char buff[1024];
	int entries = 0;

	if (setjmp(xdr_err)) {
		(void) sprintf(buff, "%d+ entries", entries);
		return (buff);
	}

	while (getxdr_long()) {
		(void) getxdr_string(buff, 1024);
		while (getxdr_long()) {
			(void) getxdr_string(buff, 255);
		}
		entries++;
	}

	(void) sprintf(buff, "%d entries", entries);
	return (buff);
}

detail_exports()
{
	int entries = 0;
	char *dirpath, *grpname;
	char buff[1024];

	if (setjmp(xdr_err)) {
		(void) sprintf(get_line(0, 0),
			" %d+ entries. (Frame is incomplete)",
			entries);
		return;
	}

	while (getxdr_long()) {
		dirpath = (char *) getxdr_string(buff, 1024);
		(void) sprintf(get_line(0, 0), "Directory = %s", dirpath);
		entries++;
		while (getxdr_long()) {
			grpname = (char *) getxdr_string(buff, 255);
			(void) sprintf(get_line(0, 0), " Group = %s", grpname);
		}
	}
	return;
}

char *
sum_mounts()
{
	int entries = 0;
	char buff[1024];

	if (setjmp(xdr_err)) {
		(void) sprintf(buff, "%d+ entries", entries);
		return (buff);
	}

	while (getxdr_long()) {
		(void) getxdr_string(buff, 255);
		(void) getxdr_string(buff, 1024);
		entries++;
	}

	(void) sprintf(buff, "%d entries", entries);
	return (buff);
}

detail_mounts()
{
	int entries = 0;
	char *hostname, *directory;
	char buff1[1024], buff2[1024];

	if (setjmp(xdr_err)) {
		(void) sprintf(get_line(0, 0),
			" %d+ entries. (Frame is incomplete)",
			entries);
		return;
	}

	(void) sprintf(get_line(0, 0), "Mount list");

	while (getxdr_long()) {
		hostname  = (char *) getxdr_string(buff1, 255);
		directory = (char *) getxdr_string(buff2, 1024);
		(void) sprintf(get_line(0, 0), "   %s:%s", hostname, directory);
		entries++;
	}
	return;
}
