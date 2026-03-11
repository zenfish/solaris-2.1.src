#include <stdio.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/errno.h>

extern	int		errno;
extern	char		*sys_errlist[];
extern	int		sys_nerr;

static	void		file_lock_error();

/*
 * This code stolen from the NSE library and changed to not depend
 * upon any NSE routines or header files.
 *
 * Simple file locking.
 * Create a symlink to a file.  The "test and set" will be
 * atomic as creating the symlink provides both functions.
 *
 * The timeout value specifies how long to wait for stale locks
 * to disappear.  If the lock is more than 'timeout' seconds old
 * then it is ok to blow it away.  This part has a small window
 * of vunerability as the operations of testing the time,
 * removing the lock and creating a new one are not atomic.
 * It would be possible for two processes to both decide to blow
 * away the lock and then have process A remove the lock and establish
 * its own, and then then have process B remove the lock which accidentily
 * removes A's lock rather than the stale one.
 *
 * A further complication is with the NFS.  If the file in question is
 * being served by an NFS server, then its time is set by that server.
 * We can not use the time on the client machine to check for a stale
 * lock.  Therefore, a temp file on the server is created to get
 * the servers current time.
 *
 * Returns an error message.  NULL return means the lock was obtained.
 *
 * 12/6/91 Added the parameter "file_locked".  Before this parameter 
 * was added, the calling procedure would have to wait for file_lock() 
 * to return before it sets the flag. If the user interrupted "make"
 * between the time the lock was acquired and the time file_lock()
 * returns, make wouldn't know that the file has been locked, and therefore
 * it wouldn' remove the lock. Setting the flag right after locking the file
 * makes this window much smaller.
 *
 */
int
file_lock(name, lockname, file_locked, timeout)
	char		*name;
	char		*lockname;
	int	        *file_locked; 
	int		timeout;
{
	int		r;
	int		fd;
	struct	stat	statb;
	static	char	msg[MAXPATHLEN+1];
	int		counter = 0;
	int             printed_warning = 0;


	*file_locked = 0;	
	if (timeout <= 0) {
		timeout = 120;
	}
	for (;;) {

		r = symlink(name, lockname);
		if (r == 0) {
			*file_locked = 1;
			return 0; /* success */
		}

		if (errno != EEXIST) {
			file_lock_error(msg, name, "symlink(%s, %s)",
			    name, lockname);
			fprintf(stderr, "%s", msg);
			return errno;
		}

		counter = 0;
		for (;;) {
			sleep(1); 
			r = lstat(lockname, &statb);
			if (r == -1) {
				/*
				 * The lock must have just gone away - try 
				 * again.
				 */
				break;
			}

			if ( (counter > timeout/2) && !printed_warning) {
#ifdef SYSV
				(void) getcwd(msg, MAXPATHLEN);
#else
				(void) getwd(msg);
#endif
				fprintf(stderr,
					"%s%s%s \n%s%s\n\n",
					"file_lock: ",
					name,
					" is already locked, waiting..",
					"Current Working Directory: ",
					msg);

				printed_warning = 1;
			}

			if (++counter > timeout ) {
				/*
				 * Waited enough - return an error..
				 */
				return EEXIST;
			}
		}
	}
	/* NOTREACHED */
}

/*
 * Format a message telling why the lock could not be created.
 */
static	void
file_lock_error(msg, file, str, arg1, arg2)
	char		*msg;
	char		*file;
	char		*str;
{
	int		len;

	sprintf(msg, "Could not lock file `%s'; ", file);
	len = strlen(msg);
	sprintf(&msg[len], str, arg1, arg2);
	strcat(msg, " failed - ");
	if (errno < sys_nerr) {
		strcat(msg, sys_errlist[errno]);
	} else {
		len = strlen(msg);
		sprintf(&msg[len], "errno %d", errno);
	}
}
