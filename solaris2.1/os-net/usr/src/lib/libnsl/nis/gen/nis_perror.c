/*
 *	nis_perror.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_perror.c	1.8	92/07/14 SMI"

/*
 * sccsid[] = "@(#)nis_perror.c 1.11 91/03/14 Copyr 1990 Sun Micro";
 *
 * nis_perror.c
 *
 * This module returns a string based on the NIS status that is passed.
 */

#include <stdio.h>
#include <syslog.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>


char *
nis_sperrno(stat)
	nis_error	stat;
{
	char	*res;

	switch (stat) {
		case NIS_SUCCESS :
			res = "Success";
			break;
		case NIS_S_SUCCESS :
			res = "Probable Success";
			break;
		case NIS_NOTFOUND :
			res = "Not Found";
			break;
		case NIS_S_NOTFOUND :
			res = "Probably Not Found";
			break;
		case NIS_CACHEEXPIRED :
			res = "Cache Expired";
			break;
		case NIS_NAMEUNREACHABLE :
			res = "Name Unreachable";
			break;
		case NIS_UNKNOWNOBJ :
			res = "Unknown Object";
			break;
		case NIS_TRYAGAIN :
			res = "Server busy, Try Again";
			break;
		case NIS_SYSTEMERROR :
			res = "Generic System Error";
			break;
		case NIS_CHAINBROKEN :
			res = "First/Next Chain Broken";
			break;
		case NIS_PERMISSION :
			res = "Permission Denied";
			break;
		case NIS_NOTOWNER :
			res = "Not owner";
			break;
		case NIS_NOT_ME :
			res = "Name not served by this server";
			break;
		case NIS_NOMEMORY :
			res = "Server out of memory";
			break;
		case NIS_NAMEEXISTS :
			res = "Object with same name exists";
			break;
		case NIS_NOTMASTER :
			res = "Not master server for this domain";
			break;
		case NIS_INVALIDOBJ :
			res = "Invalid Object for operation";
			break;
		case NIS_BADNAME :
			res = "Malformed Name, or illegal name";
			break;
		case NIS_NOCALLBACK :
			res = "Unable to create callback";
			break;
		case NIS_CBRESULTS :
			res = "Results Sent to Callback proc";
			break;
		case NIS_NOSUCHNAME :
			res = "Not Found, no such name";
			break;
		case NIS_NOTUNIQUE :
			res = "Name/entry isn't unique";
			break;
		case NIS_IBMODERROR :
			res = "Modification failed";
			break;
		case NIS_NOSUCHTABLE :
			res = "Database for table does not exist";
			break;
		case NIS_TYPEMISMATCH :
			res = "Entry/Table Type mismatch";
			break;
		case NIS_LINKNAMEERROR :
			res = "Link Points to illegal name";
			break;
		case NIS_PARTIAL :
			res = "Partial Success";
			break;
		case NIS_TOOMANYATTRS :
			res = "Too Many Attributes";
			break;
		case NIS_RPCERROR :
			res = "Error in RPC subsystem";
			break;
		case NIS_BADATTRIBUTE :
			res = "Missing or malformed attribute";
			break;
		case NIS_NOTSEARCHABLE :
			res = "Named object is not searchable";
			break;
		case NIS_CBERROR :
			res = "Error while talking to Callback proc";
			break;
		case NIS_FOREIGNNS :
			res = "Non NIS+ namespace encountered";
			break;
		case NIS_BADOBJECT :
			res = "Illegal object type for operation";
			break;
		case NIS_NOTSAMEOBJ :
			res = "Passed object is not the same object on server";
			break;
		case NIS_MODFAIL :
			res = "Modify operation failed";
			break;
		case NIS_BADREQUEST :
			res = "Query illegal for named table";
			break;
		case NIS_NOTEMPTY :
			res = "Attempt to remove a non-empty table";
			break;
		case NIS_COLDSTART_ERR :
			res = "Error in accesing NIS+ cold start file, is NIS+ installed?";
			break;
		case NIS_RESYNC :
			res = "Full resync required for directory";
			break;
		case NIS_FAIL :
			res = "NIS+ operation failed";
			break;
		case NIS_UNAVAIL :
			res = "NIS+ service is unavailable or not installed";
			break;
		case NIS_SRVAUTH :
			res = "Unable to authenticate NIS+ server";
			break;
		case NIS_CLNTAUTH :
			res = "Unable to authenticate NIS+ client";
			break;
		case NIS_NOFILESPACE :
			res = "No file space on server";
			break;
		case NIS_NOPROC :
			res = "Unable to create process on server";
			break;
		case NIS_DUMPLATER :
			res = "Master server busy, full dump rescheduled.";
			break;
		default :
			res = "?";
			break;
	}
	return (res);
}

void
nis_perror(stat, str)
	nis_error	stat;
	char		*str;
{
	char	*err;

	err = nis_sperrno(stat);
	if (*err != '?')
		fprintf(stderr, "%s: %s.\n", str, err);
	else 
		fprintf(stderr, "%s: unknown error %d\n", str, stat);
	return;
}

char *
nis_sperror(stat, str)
	nis_error	stat;
	char		*str;
{
	static char 	buf[128];
	char		*err;

	err = nis_sperrno(stat);
	if (*err != '?')
		sprintf(buf, "%s: %s.", str, err);
	else
		sprintf(buf, "%s: unknown error %d.", str, stat);
	return (buf);
}

void
nis_lerror(stat, str)
	nis_error	stat;
	char		*str;
{
	char	*err;

	err = nis_sperrno(stat);
	if (*err != '?')
		syslog(LOG_ERR, "%s: %s.", str, err);
	else
		syslog(LOG_ERR, "%s: unknown error %d.", str, stat);
	return;
}
