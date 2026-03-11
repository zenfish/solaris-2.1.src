/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)xcreat.c	6.1"
#ident	"@(#)sccs:lib/mpwlib/xcreat.c	6.4"
# include	"../../hdr/defines.h"
# include	<errno.h>
# include	<ccstypes.h>


/*
	"Sensible" creat: write permission in directory is required in
	all cases, and created file is guaranteed to have specified mode
	and be owned by effective user.
	(It does this by first unlinking the file to be created.)
	Returns file descriptor on success,
	fatal() on failure.
*/
int
xcreat(name,mode)
char *name;
mode_t mode;
{
	register int fd;
	char d[FILESIZE];
	int	xmsg(), creat(), unlink(), fatal(), stat();
	int rt, creat_attempts = 0;
        extern int errno;
	struct stat buf;

	copy(name,d);
	if (!exists(dname(d))) {
		sprintf(Error,"directory `%s' nonexistent (ut1)",d);
		fatal(Error);
	}
	unlink(name);
	/*
	 * NFS bug work-around. SCCS fails spuriously with error (ut2)
	 * during NSE commands (preserve, reconcile) causing them to fail.
	 * When the mode of the file yields read access only, if the file
	 * is created but the NFS reply packet does not arrive, the 
	 * client retries and, since the file exists and has read access
	 * only, the second 'creat' fails with EACCES. Creating the file
	 * writeable and then chmod'ing it read-only should guarantee
	 * that any 'creat' retries made by the client will succeed. Since
	 * this has been empirically shown not to work, something is
	 * is wrong with this theory. An alternate approach, implemented
	 * below, is to retry the creat.
	 */
	/* Note that this introduces a small window in the file-locking
	 * between when the file is created and when it's chmod'd
	 * read-only.
	 * if ((fd = creat(name, mode | S_IWRITE)) >= 0) {
	 *	if ((rt = fchmod(fd, mode)) >= 0) {
	 *		return(fd);
	 *	}
	 * }
	 */
	while (creat_attempts < SCCS_CREAT_ATTEMPTS) {
		if ((fd = creat(name, mode)) >= 0) {
			return(fd);
		/* if it fails due to NFS bug, remove it and retry */
		} else if ((errno == EACCES) && ((rt = stat(name, &buf)) == 0)
			   && (buf.st_size == 0)) {
			unlink(name);
			++creat_attempts;
		/* otherwise return the error */
		} else {
			break;
		}
		
	}
	return(xmsg(name,"xcreat"));
}
