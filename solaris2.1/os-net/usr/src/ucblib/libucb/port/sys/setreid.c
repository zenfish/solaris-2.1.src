/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)setreid.c	1.3	91/12/04 SMI"	/* SVr4.0 1.2	*/

/*******************************************************************

		PROPRIETARY NOTICE (Combined)

This source code is unpublished proprietary information
constituting, or derived under license from AT&T's UNIX(r) System V.
In addition, portions of such source code were derived from Berkeley
4.3 BSD under license from the Regents of the University of
California.



		Copyright Notice 

Notice of copyright on this source code product does not indicate 
publication.

	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
	          All rights reserved.
********************************************************************/ 
#include <errno.h>

/*
 *  This routine emulates the BSD setreuid.  However, exact BSD
 *  semantics are not maintained.  For non-root, the real_uid can never
 *  be changed.  If this routine detects that the application is swapping
 *  its ruid and euid, to change its euid and then restore it, then
 *  it will call seteuid() to change the euid.  If this routine is
 *  executed by root, there are cases where ruid, euid and saved-uid
 *  should all be changed to the new uid; in these cases, this routine
 *  will call setuid().  Otherwise, there are cases which this
 *  routine cannot implement (such as changing just the ruid for
 *  non-root);  it will return error in those cases.
 */
setreuid(ruid, euid)
	int	ruid;
	int	euid;
{
	int	error = 0;
	int 	cur_ruid, cur_euid;

	if ((cur_ruid = getuid()) == -1)
		return (-1);

	if ((cur_euid = geteuid()) == -1)
		return (-1);

	/*
	 * Special cases - check if root is changing both
	 * ruid and euid, or if root is changing ruid to euid
	 */
	if (cur_euid == 0) {
		if ((ruid == euid && ruid != -1) ||
			(ruid == cur_euid && euid == -1)) {
			error = setuid(ruid);
			return (error);
		}
	}

	if (ruid == -1) {
		ruid = cur_ruid;
	}
	if (euid == -1) {
		euid = cur_euid;
	}

	/*
	 * heuristic to determine if we are switching euid's,
	 * or changing just euid (note we do not change ruid).
	 *
	 * Privilege access checking is done by the system call
	 * If seteuid fails, it returns with -1.
	 */
	if ((ruid == cur_euid && euid == cur_ruid) || ruid == cur_ruid) {
		error = seteuid(euid);
	} else {
		/* A case that can't be handled - return error */
		errno = EPERM;
		error = -1;
	}
	return (error);
}


/*
 *  This routine emulates the BSD setregid.  However, exact BSD
 *  semantics are not maintained.  For non-root, the real_gid can never
 *  be changed.  If this routine detects that the application is swapping
 *  its rgid and egid, to change its egid and then restore it, then
 *  it will call setegid() to change the egid.  If this routine is
 *  executed by root, there are cases where rgid, egid and saved-gid
 *  should all be changed to the new gid; in these cases, this routine
 *  will call setgid().  Otherwise, there are cases which this
 *  routine cannot implement (such as changing just the rgid for
 *  non-root);  it will return error in those cases.
 */
setregid(rgid, egid)
	int	rgid;
	int	egid;
{
	int	error = 0;
	int 	cur_euid;
	int 	cur_rgid, cur_egid;

	if ((cur_euid = geteuid()) == -1)
		return (-1);

	if ((cur_rgid = getgid()) == -1)
		return (-1);

	if ((cur_egid = getegid()) == -1)
		return (-1);

	if (rgid == -1) {
		rgid = cur_rgid;
	}
	if (egid == -1) {
		egid = cur_egid;
	}

	/*
 	 * Special cases - root can set rgid, egid, or both.
	 * If root is only changing egid, call setegid.
	 * Otherwise call setgid to set real, effective,
	 * saved gid's to rgid.  Then call setegid to change
	 * effective gid to egid.  Note: this changes the saved
	 * gid to rgid.
 	 */
	if (cur_euid == 0) {
		if (rgid == cur_rgid) {
			error = setegid(egid);
			return(error);
		} else {
			if ((error = setgid(rgid)) == -1)
				return(error);
			if ((error = setegid(egid)) == -1) {
				/* Restore old gid's */
				setgid(cur_rgid);
				setegid(cur_egid);
			}
			return(error);
		}
	}

	/*
	 * heuristic to determine if we are switching egid's,
	 * or changing just egid (note we do not change rgid).
	 *
	 * Privilege access checking is done by the system call
	 * If setegid fails, it returns with -1.
	 */
	if ((rgid == cur_egid && egid == cur_rgid) || rgid == cur_rgid) {
		error = setegid(egid);
	} else {
		/* A case that can't be handled - return error */
		errno = EPERM;
		error = -1;
	}
	return (error);
}

